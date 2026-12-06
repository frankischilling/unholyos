#include "DolDoc.hpp"
#include "../../Kernel/KExts.hpp"

extern "C" int64_t PopUpCpp(const char *src, CTask *parent, CTask **popup);

extern "C" int64_t DocEntryRunCpp(CDoc *doc, CDocEntryBase *entry,
                                  uint8_t exited, int64_t *has_action)
{
  if (has_action)
    *has_action = false;
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL || !entry ||
      entry == &doc->head)
    return -1;
  DocLock(*doc);
  const auto flags = entry->de_flags;
  if (!exited && (flags & (DOCEF_ESC | DOCEF_QUIT))) {
    auto key = flags & DOCEF_ESC ? CH_ESC : CH_SHIFT_ESC;
    MsgCpp(MSG_KEY_DOWN, key, 0, JOBF_DONT_FILTER);
    if (has_action)
      *has_action = true;
    return -1;
  }

  const auto ch = doc->cmd_U8;
  auto &full = reinterpret_cast<CDocEntry &>(*entry);
  int64_t result = -1;
  bool action = false;
  if (!exited && (flags & DOCEF_CHECK_COLLAPSABLE)) {
    entry->de_flags ^= DOCEF_CHECKED_COLLAPSED;
    doc->flags |= DOCF_DO_FULL_REFRESH;
    action = true;
  }
  if (ch == ' ' || ch == '\n') {
    const bool left = ch == ' ';
    auto doc_addr = reinterpret_cast<uintptr_t>(doc);
    auto entry_addr = reinterpret_cast<uintptr_t>(entry);
    const auto exp = left ? DOCEF_LEFT_EXP : DOCEF_RIGHT_EXP;
    const auto cb = left ? DOCEF_LEFT_CB : DOCEF_RIGHT_CB;
    const auto macro = left ? DOCEF_LEFT_MACRO : DOCEF_RIGHT_MACRO;
    const auto in_str = left ? DOCEF_LEFT_IN_STR : DOCEF_RIGHT_IN_STR;
    const auto link = left ? doc->left_click_link : doc->right_click_link;
    if ((flags & DOCEF_LINK) && link) {
      uint64_t returned;
      if (!CallHolyC2Checked(link, doc_addr, entry_addr, &returned)) {
        DocBottomCpp(doc);
        RethrowHolyC();
      }
      result = returned;
      action = true;
    }
    if (entry->de_flags & exp) {
      result = left ? full.attr : full.right_exp;
      action = true;
      MsgCpp(MSG_CMD, result, 0, JOBF_DONT_FILTER);
    }
    const auto callback =
        entry->de_flags & cb ? (left ? full.attr : full.right_exp) : 0;
    if (callback) {
      DocUnlock(*doc);
      uint64_t returned;
      if (!CallHolyC2Checked(callback, doc_addr, entry_addr, &returned)) {
        DocBottomCpp(doc);
        RethrowHolyC();
      }
      result = returned;
      action = true;
      MsgCpp(MSG_CMD, result, 0, JOBF_DONT_FILTER);
    }
    const auto macro_flags = entry->de_flags;
    const auto *macro_src =
        macro_flags & macro ? (left ? full.left_macro : full.right_macro) : nullptr;
    auto *text =
        macro_src ? StrNew(macro_src, CurrentTask()->data_heap) : nullptr;
    if (text) {
      if (macro_flags & DOCEF_POPUP) {
        DocUnlock(*doc);
        PopUpCpp(text, CurrentTask(), nullptr);
        Free(text);
      } else if (macro_flags & in_str) {
        if (!InStrChecked(text)) {
          DocBottomCpp(doc);
          RethrowHolyC();
        }
      } else {
        In(text);
      }
      action = true;
    }
    if (left && !exited && (entry->de_flags & DOCEF_LST) &&
        doc_imports.PopUpPickLst) {
      if (auto *list=DocDataList(*doc,full)) {
        uint64_t selected;
        if (!CallHolyC1ResultChecked(doc_imports.PopUpPickLst,
                                     reinterpret_cast<uintptr_t>(list->data),
                                     &selected)) {
          DocBottomCpp(doc);
          RethrowHolyC();
        }
        result=selected;
        if (result!=DOCM_CANCEL) {
          DocDataFmt(*doc,full,result);
          DocDataScan(*doc,full);
          action=true;
        }
      }
    }
  }
  doc->cmd_U8 = ' ';
  if (has_action)
    *has_action = action;
  return result;
}
