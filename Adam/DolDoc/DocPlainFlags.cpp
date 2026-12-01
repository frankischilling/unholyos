#include "DolDoc.hpp"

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
