#include "DolDoc.hpp"
#include "../AHash.hpp"
#include "../AutoComplete/AutoComplete.hpp"

extern "C" void ViewHC();
extern "C" int64_t PopUpCpp(const char *src, CTask *parent, CTask **popup);

extern "C" uint64_t ViewCpp()
{
  int64_t ch;
  do
    ch = DocGetKeyCpp(nullptr);
  while (ch != CH_ESC && ch != CH_SHIFT_ESC);
  return ch == CH_ESC;
}

static char *EdStatusChar(CTask *mem_task, unsigned char ch)
{
  auto *st = reinterpret_cast<char *>(MAlloc(8, MemTaskHeap(mem_task)));
  if (st) {
    st[0] = ch;
    st[1] = 0;
  }
  return st;
}

extern "C" char *EdOverStrikeCBCpp(CDoc *, CDocEntryBase *doc_e,
                                   CTask *mem_task)
{
  auto *doc = reinterpret_cast<CDoc *>(doc_e->user_data);
  return EdStatusChar(mem_task, doc->flags & DOCF_OVERSTRIKE ? 'O' : 0xC4);
}

extern "C" char *EdAutoSaveCBCpp(CDoc *, CDocEntryBase *doc_e, CTask *mem_task)
{
  auto *doc = reinterpret_cast<CDoc *>(doc_e->user_data);
  return EdStatusChar(mem_task, doc->flags & DOCF_AUTO_SAVE ? 'S' : 0xC4);
}

extern "C" char *EdFilterCBCpp(CDoc *, CDocEntryBase *doc_e, CTask *mem_task)
{
  auto *doc = reinterpret_cast<CDoc *>(doc_e->user_data);
  return EdStatusChar(mem_task, doc->find_replace->filter_lines ? 'F' : 0xC4);
}

extern "C" char *EdDollarCBCpp(CDoc *, CDocEntryBase *doc_e, CTask *mem_task)
{
  auto *doc = reinterpret_cast<CDoc *>(doc_e->user_data);
  return EdStatusChar(mem_task, doc->flags & DOCF_IN_DOLLAR ? '$' : 0xC4);
}

extern "C" char *EdMoreCBCpp(CDoc *, CDocEntryBase *doc_e, CTask *mem_task)
{
  auto *doc = reinterpret_cast<CDoc *>(doc_e->user_data);
  return StrNew(doc->flags & DOCF_MORE ? "More\xC4" : "\xC4\xC4\xC4\xC4\xC4",
                MemTaskHeap(mem_task));
}

extern "C" char *EdDollarTypeCBCpp(CDoc *, CDocEntryBase *doc_e,
                                   CTask *mem_task)
{
  auto *doc = reinterpret_cast<CDoc *>(doc_e->user_data);
  auto *src = DefineSubCpp(doc->cur_entry->Type(), "ST_DOC_CMDS");
  if (doc->cur_entry == &doc->head)
    src = "EOF";
  else if (!src)
    src = "ERR";
  auto *st = reinterpret_cast<char *>(CAlloc(8, MemTaskHeap(mem_task)));
  if (st) {
    const uint64_t arg = reinterpret_cast<uintptr_t>(src);
    StrPrintJoin(st, "%-3ts", 1, &arg);
  }
  return st;
}

extern "C" uint64_t DocEdCpp(CDoc *doc, int64_t dof_flags)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return false;
  auto *task = CurrentTask();
  auto *border = DocNewCpp(nullptr, task);
  if (!border)
    return false;
  border->flags |= DOCF_BORDER_DOC;
  constexpr char controls[] = "$CM+TY+LX+NC,0,-1$$TX+RX+BD,\"[X]\"$"
                              "$BK,1$$TX+LX+BD,\"MENU\"$$BK,0$";
  DocPutS(*border, controls, sizeof(controls) - 1);
  auto *old_put = task->put_doc;
  auto *old_display = task->display_doc;
  auto *old_border = task->border_doc;
  auto old_attr = task->text_attr, old_title_src = task->title_src;
  auto old_display_flags = task->display_flags;
  uint8_t old_title[sizeof(task->task_title)];
  MemCpy(old_title, task->task_title, sizeof(old_title));
  auto old_left = task->win_left, old_right = task->win_right;
  auto old_top = task->win_top, old_bottom = task->win_bottom;
  if (dof_flags & DOF_WIN_MAX)
    WinMaxCpp(task);
  bool unlock = DocLock(*doc);
  doc->win_task = task;
  if (task->title_src != 1) { // TTS_LOCKED_CONST
    task->title_src = TTS_ED_FILENAME;
    MemCpy(task->task_title, doc->filename.name, sizeof(task->task_title) - 1);
    task->task_title[sizeof(task->task_title) - 1] = 0;
  }
  DocBorderTitle(*border, *task, 16, false);
  if (doc->flags & DOCF_ALLOW_UNDO) {
    auto *base = DocPrintCpp(border,
        "$CM+BY+LX+NC,1,1$$DA+BD+RD-TRM,RT=U32,A=\"Undo:%%03d\"$\n",
        0, nullptr);
    if (base && base->Type() == DOCT_DATA) {
      auto &entry = *reinterpret_cast<CDocEntry *>(base);
      entry.data = reinterpret_cast<uint8_t *>(&doc->undo_cnt);
      DocDataFmt(*border, entry);
    }
  }
  constexpr char bottom[] = "$CM+BY+RX+NC,-31,1$";
  constexpr char status[] = "$TX+BD+TC,\" \"$";
  constexpr char more[] = "$TX+BD+TC,\"     \"$";
  DocPutS(*border, bottom, sizeof(bottom) - 1);
  DocBorderStatus(*border, *doc, EdMoreCBHC, more);
  DocBorderStatus(*border, *doc, EdDollarTypeCBHC, status);
  DocBorderStatus(*border, *doc, EdFilterCBHC, status);
  DocBorderStatus(*border, *doc, EdOverStrikeCBHC, status);
  DocBorderStatus(*border, *doc, EdAutoSaveCBHC, status);
  DocBorderStatus(*border, *doc, EdDollarCBHC, status);
  auto bind = [&](const char *markup, int64_t &field) {
    if (auto *base = DocPrintCpp(border, markup, 0, nullptr);
        base && base->Type() == DOCT_DATA) {
      auto &entry = *reinterpret_cast<CDocEntry *>(base);
      entry.data = reinterpret_cast<uint8_t *>(&field);
      DocDataFmt(*border, entry);
    }
  };
  bind("$DA+BD+RD-TRM,A=\"Line:%%04d \"$", doc->line);
  bind("$DA+BD+RD-TRM,A=\"Col:%%04d\"$", doc->col);
  DocPutS(*border, "\n", 1);
  if (!(dof_flags & DOF_DONT_HOME)) {
    doc->cur_entry = doc->head.next;
    doc->cur_col = doc->cur_entry->min_col;
    doc->top_line_num = doc->line_start_col = 0;
    DocFormFwd(*doc);
  }
  task->border_doc = border;
  if (doc != old_display)
    doc->parent_doc = old_display;
  task->put_doc = task->display_doc = doc;
  if (!(dof_flags & DOF_DONT_TEXT_ATTR))
    task->text_attr = 0xF0;
  task->display_flags |= DISPLAYF_NOT_RAW;
  if (!(dof_flags & DOF_DONT_SHOW))
    task->display_flags |= DISPLAYF_SHOW;
  if (dof_flags & DOF_SIZE_MIN)
    doc->flags |= DOCF_SIZE_MIN;
  DocRecalc(*doc);
  if (doc->flags & DOCF_SIZE_MIN) {
    auto right = task->win_left + doc->max_x - doc->min_x + 1;
    auto bottom = task->win_top + doc->max_y - doc->min_y + 1;
    if (right < task->win_right)
      WinHorzCpp(task->win_left, right, task);
    if (bottom < task->win_bottom)
      WinVertCpp(task->win_top, bottom, task);
  }
  doc->flags |= DOCF_DO_FULL_REFRESH;
  DocUnlock(*doc);
  WinZBufUpdateCpp();
  if (!(dof_flags & DOF_DONT_WINMGR_SYNC))
    RefreshCpp(2, true);
  uint64_t accepted;
  const bool okay = CallHolyC0Checked(
      reinterpret_cast<const uint8_t *>(ViewHC), &accepted);
  const bool res = okay && accepted;
  DocLock(*doc);
  if (res)
    for (auto *entry = doc->head.next; entry != &doc->head; entry = entry->next)
      if (entry->Type() == DOCT_DATA || entry->Type() == DOCT_CHECK_BOX)
        DocDataScan(*doc, *reinterpret_cast<CDocEntry *>(entry));
  task->border_doc = old_border;
  task->display_doc = old_display;
  task->put_doc = old_put;
  task->text_attr = old_attr;
  task->display_flags = (task->display_flags & ~DISPLAYF_NOT_RAW) |
                        (old_display_flags & DISPLAYF_NOT_RAW);
  if (task->title_src != 1) {
    task->title_src = old_title_src;
    MemCpy(task->task_title, old_title, sizeof(old_title));
  }
  if (doc->flags & DOCF_SIZE_MIN) {
    WinHorzCpp(old_left, old_right, task);
    WinVertCpp(old_top, old_bottom, task);
  }
  if (unlock)
    DocUnlock(*doc);
  DocDelCpp(border);
  WinZBufUpdateCpp();
  if (!okay)
    RethrowHolyC();
  return res;
}

extern "C" bool EdCpp(const char *link_st, int64_t edf_dof_flags)
{
  char *filename, *needle_str;
  int64_t num;
  const int64_t type = EdLinkCvtCpp(link_st, &filename, &needle_str, &num,
                                    edf_dof_flags);
  bool res = false;
  if ((type == LK_DEF || type == LK_HELP_INDEX) && filename) {
    res = !(edf_dof_flags & EDF_WAS_WRITE);
    if (!(edf_dof_flags & EDF_BAIL)) {
      auto *doc = DocNewCpp(nullptr, nullptr);
      if (doc) {
        if (type == LK_DEF) {
          doc->desc = 0x0066654474636944; // DictDef
          ACDDefsPutCpp(doc, filename, num);
        } else {
          doc->desc = 0x78646E49706C6548; // HelpIndx
          DocHelpIdxCpp(doc, filename);
        }
        DocEdCpp(doc, 0);
        DocDelCpp(doc);
      } else {
        res = false;
      }
    }
  } else if (type >= 0 && filename && !IsRawCpp()) {
    const bool in_memory = LK_DOC <= type && type <= LK_DOC_LINE;
    if ((edf_dof_flags & EDF_BAIL) || in_memory || DocNativeSource(filename) ||
        FilesFindMatch(filename, FILEMASK_TXT) ||
        PopUpCancelOkCpp("$RED$$BK,1$WARNING:$FG$$BK,0$ Not Text File\n\n", nullptr))
      res = DocFileEd(type, filename, needle_str, &num, edf_dof_flags);
  }
  Free(filename);
  Free(needle_str);
  return res;
}

extern "C" bool PlainCpp(const char *filename, int64_t edf_dof_flags)
{
  const uint64_t arg = reinterpret_cast<uintptr_t>(filename);
  auto *link = MStrPrintCpp("PI:%s", 1, &arg);
  const bool res = link && EdCpp(link, edf_dof_flags);
  Free(link);
  return res;
}

extern "C" int64_t PopUpEdCpp(const char *filename, CTask *parent,
                              CTask **popup)
{
  const uint64_t arg = reinterpret_cast<uintptr_t>(filename);
  auto *src = MStrPrintCpp("Ed(\"%Q\");", 1, &arg);
  if (!src)
    return 0;
  const int64_t res = PopUpCpp(src, parent, popup);
  Free(src);
  return res;
}
