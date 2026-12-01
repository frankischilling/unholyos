#include "DolDoc.hpp"

static constexpr int64_t ASM_RENUM_SPACING = 5;

struct CRenum
{
  CRenum *next, *last;
  char label[sizeof(CEdFindText::find_text)];
};

static int64_t EdRAGetU8(CDoc &doc)
{
  int64_t res = -1;
  while (doc.cur_entry != &doc.head && (doc.cur_entry->type & ATTRF_SEL) &&
         res < 0) {
    res = EdCurU8Cpp(&doc);
    auto *entry = doc.cur_entry;
    const auto col = doc.cur_col;
    EdCursorRight(doc, INT64_MIN);
    if (entry == doc.cur_entry && col == doc.cur_col)
      return -1;
  }
  return res;
}

static bool EdRACollect(CDoc &doc, CRenum &head)
{
  char buf[sizeof(CEdFindText::find_text)] = {'@', '@'};
  int64_t ch = EdRAGetU8(doc);
  while (ch >= 0) {
    if (ch != '@') {
      ch = EdRAGetU8(doc);
      continue;
    }
    ch = EdRAGetU8(doc);
    if (ch != '@')
      continue;
    ch = EdRAGetU8(doc);
    size_t i = 2;
    while (ch >= 0 && i < sizeof(buf) &&
           (char_bmp_alpha_numeric[ch / 32] & (1U << (ch % 32)))) {
      buf[i++] = char(ch);
      ch = EdRAGetU8(doc);
    }
    if (i < sizeof(buf)) {
      buf[i] = 0;
      while (ch >= 0 && (char_bmp_white_space[ch / 32] & (1U << (ch % 32))))
        ch = EdRAGetU8(doc);
      if (ch == ':') {
        ch = EdRAGetU8(doc);
        auto *label = reinterpret_cast<CRenum *>(
            MAlloc(sizeof(CRenum), CurrentTask()->data_heap));
        if (!label)
          return false;
        MemCpy(label->label, buf, i + 1);
        QueIns(*label, *head.last);
      }
    }
  }
  return true;
}

extern "C" void EdRenumAsmCpp(CDoc *doc)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  CDocLock lock(*doc);
  CRenum head{};
  QueInit(head.next, head.last);
  EdSelFunCpp(doc, true);
  const bool collected = EdRACollect(*doc, head);
  // Cursor movement splits text entries. Join them before searching again.
  DocRecalc(*doc);

  uint64_t num = 0;
  char buf[sizeof(CEdFindText::find_text)], buf2[sizeof(buf)];
  for (auto *label = head.next; label != &head;) {
    auto *next = label->next;
    if (collected) {
      num += ASM_RENUM_SPACING;
      StrPrintJoin(buf, "@#%02d", 1, &num);
      EdReplaceCpp(doc, label->label, buf, true, true, true);
    }
    Free(label);
    label = next;
  }
  for (; num; num -= ASM_RENUM_SPACING) {
    StrPrintJoin(buf, "@#%02d", 1, &num);
    StrPrintJoin(buf2, "@@%02d", 1, &num);
    EdReplaceCpp(doc, buf, buf2, true, true, true);
  }
  EdSelAllCpp(doc, false);
  DocRecalc(*doc);
  DocCenterCpp(doc, RECALCt_NORMAL);
}
