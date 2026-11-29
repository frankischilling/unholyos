#include "DolDoc.hpp"

bool ClipBoardInit()
{
  sys_clip_doc = DocNewCpp(nullptr, adam_task);
  return sys_clip_doc != nullptr;
}

extern "C" void ClipDelCpp()
{
  if (sys_clip_doc)
    DocRst(*sys_clip_doc, true);
}

static bool ClipData(const CDocEntryBase &entry)
{
  return entry.Type() == DOCT_DATA || entry.Type() == DOCT_HEX_ED ||
         entry.Type() == DOCT_CHECK_BOX;
}

static void ClipCopySel(CDoc &doc, CDoc &clip, bool cut)
{
  CDocLock lock(doc);
  CDocLock lock_clip(clip);
  auto *copy = DocNewCpp(nullptr, clip.mem_task);
  if (!copy)
    return;
  for (auto *entry = doc.head.next; entry != &doc.head; entry = entry->next) {
    if (!(entry->type & ATTRF_SEL) || ClipData(*entry))
      continue;
    auto *selected = DocEntryCopy(*copy, *entry);
    if (!selected) {
      DocDelCpp(copy);
      return;
    }
    selected->type &= ~ATTRF_SEL;
    DocEntryInsert(*selected, copy->head);
  }
  DocRst(clip, true);
  while (copy->head.next != &copy->head) {
    auto &entry = *copy->head.next;
    QueRem(entry);
    DocEntryInsert(entry, clip.head);
  }
  while (copy->bin_head.next != &copy->bin_head) {
    auto &bin = *copy->bin_head.next;
    QueRem(bin);
    QueIns(bin, *clip.bin_head.last);
  }
  clip.cur_bin_num = copy->cur_bin_num;
  DocDelCpp(copy);

  for (auto *entry = doc.head.next; entry != &doc.head;) {
    auto *next = entry->next;
    if (entry->type & ATTRF_SEL) {
      entry->type &= ~ATTRF_SEL;
      if (cut) {
        if (doc.cur_entry == entry) {
          doc.cur_entry = next;
          doc.cur_col = next->min_col;
        }
        DocEntryDel(doc, *entry);
      }
    }
    entry = next;
  }
  if (cut)
    DocRemSoftNewLines(doc);
}

extern "C" void ClipCopyCpp(CDoc *doc)
{
  auto *clip = sys_clip_doc;
  if (doc && clip && doc != clip && doc->doc_signature == DOC_SIGNATURE_VAL)
    ClipCopySel(*doc, *clip, false);
}

extern "C" void ClipCutCpp(CDoc *doc)
{
  auto *clip = sys_clip_doc;
  if (doc && clip && doc != clip && doc->doc_signature == DOC_SIGNATURE_VAL)
    ClipCopySel(*doc, *clip, true);
}

extern "C" void ClipPasteCpp(CDoc *doc)
{
  auto *clip = sys_clip_doc;
  if (!doc || !clip || doc == clip || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  CDocLock lock(*doc);
  CDocLock lock_clip(*clip);
  if (doc->cur_entry->Type() == DOCT_DATA) {
    for (auto *entry = clip->head.next; entry != &clip->head;
         entry = entry->next)
      if ((entry->de_flags & DOCEF_TAG) && entry->tag)
        DocPrintPartialData(*doc, entry->tag);
  } else {
    DocInsDoc(*doc, *clip);
  }
}

// Copy and cut include both endpoints. The document head is the end sentinel.
extern "C" void DocCutCpp(CDoc *doc, CDocEntryBase *start, CDocEntryBase *end)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL || !start || !end)
    return;
  CDocLock lock(*doc);
  auto *head = &doc->head;
  if (start != head && (start->last != end || end == head)) {
    do {
      auto *next = start->next;
      if (doc->cur_entry == start) {
        doc->cur_entry = next;
        doc->cur_col = next->min_col;
      }
      DocEntryDel(*doc, *start);
      if (start == end)
        break;
      start = next;
    } while (start != head);
  }
  DocRemSoftNewLines(*doc);
}

extern "C" CDoc *DocCopyCpp(CDoc *doc, CDocEntryBase *start, CDocEntryBase *end)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL || !start || !end)
    return nullptr;
  auto *copy = DocNewCpp(nullptr, nullptr);
  if (!copy)
    return nullptr;
  CDocLock lock(*doc);
  auto *head = &doc->head;
  if (start != head && (start->last != end || end == head)) {
    do {
      if (!ClipData(*start)) {
        auto *entry = DocEntryCopy(*copy, *start);
        if (!entry) {
          DocDelCpp(copy);
          return nullptr;
        }
        DocEntryInsert(*entry, copy->head);
      }
      if (start == end)
        break;
      start = start->next;
    } while (start != head);
  }
  return copy;
}
