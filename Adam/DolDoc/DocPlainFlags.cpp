#include "DolDoc.hpp"

static void DocEntryMergeText(CDoc &doc, CDocEntryBase &entry, bool before)
{
  auto *other = before ? entry.last : entry.next;
  for (int64_t k = 0; k < 20 && other != &doc.head; k++) {
    auto *next = before ? other->last : other->next;
    if (other->Type() == DOCT_TEXT && other->tag &&
        entry.de_flags == other->de_flags && entry.type == other->type) {
      const char *first = before ? other->tag : entry.tag;
      const char *last = before ? entry.tag : other->tag;
      const auto i = StrLen(first), j = StrLen(last);
      auto *tag = reinterpret_cast<char *>(MAlloc(i + j + 1, MemTaskHeap(doc.mem_task)));
      if (!tag)
        break;
      MemCpy(tag, first, i);
      MemCpy(tag + i, last, j + 1);
      Free(entry.tag);
      entry.tag = tag;
      entry.max_col = i + j;
      if (before)
        doc.cur_col += i;
    } else if (other->Type() != DOCT_SOFT_NEW_LINE) {
      break;
    }
    DocEntryDel(doc, *other);
    other = next;
  }
}

static void DocEntryToggle(CDoc &doc)
{
  const bool unlocked = DocLock(doc);
  auto *entry = doc.cur_entry;
  if (entry != &doc.head && !(doc.flags & DOCG_PLAIN)) {
    if (entry->Type() == DOCT_TEXT && entry->tag &&
        !(entry->de_flags & ~DOCG_PLAIN_ENTRY) && !(entry->type & DOCG_BL_IV_UL)) {
      DocEntryMergeText(doc, *entry, true);
      DocEntryMergeText(doc, *entry, false);
      auto *tag = entry->tag;
      const auto len = StrLen(tag);
      const auto max_col = entry->max_col < len ? entry->max_col : len;
      const auto min_col = entry->min_col;
      if (doc.cur_col >= 0 && uint32_t(doc.cur_col) < max_col) {
        auto i = uint32_t(doc.cur_col);
        size_t j = i + 1;
        while (i > min_col && tag[i] != '$')
          i--;
        while (j < max_col && tag[j] != '$')
          j++;
        if (i >= min_col && i + 1 < j && j < max_col && tag[i] == '$') {
          const char ch = tag[j + 1];
          tag[j + 1] = 0;
          const uint64_t arg = reinterpret_cast<uintptr_t>(tag + i);
          auto *text = MStrPrintCpp("%q", 1, &arg);
          tag[j + 1] = ch;
          if (text) {
            MemCpy(tag + i, tag + j + 1, len - j);
            entry->max_col = len - (j + 1 - i);
            doc.cur_col = i;
            if (auto *inserted = DocPutS(doc, text, StrLen(text))) {
              doc.cur_entry = inserted;
              doc.cur_col = inserted->min_col;
              if (!*tag)
                DocEntryDel(doc, *entry);
            }
            Free(text);
          }
        }
      }
    } else {
      const auto old_flags = doc.flags;
      doc.flags |= DOCF_COLOR_NAMES;
      auto *plain = Doc2PlainTextCpp(&doc, entry);
      doc.flags = old_flags;
      if (plain) {
        const uint64_t arg = reinterpret_cast<uintptr_t>(plain);
        auto *text = MStrPrintCpp("$$%$Q$$", 1, &arg);
        Free(plain);
        if (text) {
          DocEntryDel(doc, *entry);
          DocPutS(doc, text, StrLen(text));
          Free(text);
        }
      }
    }
    DocRecalc(doc);
  }
  if (unlocked)
    DocUnlock(doc);
}

void DocFlagsToggle(CDoc &doc, uint64_t tog_flags)
{
  const bool unlocked = DocLock(doc);
  const auto old_flags = doc.flags;
  const auto flags = old_flags ^ tog_flags;
  doc.flags = (old_flags & ~DOCF_NO_CURSOR) | DOCF_COLOR_NAMES;
  size_t size;
  auto *saved = DocSaveCpp(&doc, &size);
  if (saved) {
    auto *next = doc.undo_head.next, *last = doc.undo_head.last;
    doc.undo_head.next = doc.undo_head.last = &doc.undo_head;
    DocRst(doc, true);
    doc.undo_head.next = next;
    doc.undo_head.last = last;
    DocUndoCntSet(doc);
    doc.flags = flags & ~(DOCF_NO_CURSOR | DOCG_BL_IV_UL | DOCEF_WORD_WRAP);
    DocLoadCpp(&doc, saved, size);
    doc.flags |= flags & DOCF_NO_CURSOR;
    DocCenterCpp(&doc, RECALCt_NORMAL);
    Free(saved);
  } else {
    doc.flags = old_flags;
  }
  if (unlocked)
    DocUnlock(doc);
}

extern "C" void DocPlainToggleCpp(CDoc *doc, bool entry)
{
  if (!(doc->flags & DOCF_FORM)) {
    if (entry)
      DocEntryToggle(*doc);
    else
      DocFlagsToggle(*doc, DOCF_PLAIN_TEXT);
  }
}
