#include "../../DolDoc/DolDoc.hpp"

extern "C" char *ExtChgCpp(const char *name, const char *ext);
extern "C" CTaskSettings *SettingsPushCpp(CTask *task, int64_t flags);
extern "C" void SettingsPopCpp(CTask *task, int64_t flags);

// Based on Terry A. Davis's Adam/Opt/Utils/ToTXT.HC.
static void TXTPutS(CDoc *doc, const char *st, int64_t &col)
{
  if (!st)
    return;
  while (const auto ch = uint8_t(*st++)) {
    const char *ptr;
    switch (ch) {
    case '\t':
      do {
        DocPutKeyCpp(doc, ' ', 0);
        col++;
      } while (col & 7);
      continue;
    case 0xE3:
      ptr = "pi";
      break;
    case 0xE9:
      ptr = "theta";
      break;
    case 0xE8:
      ptr = "phi";
      break;
    case 0xEA:
      ptr = "omega";
      break;
    case 0xEC:
      ptr = "inf";
      break;
    case 0xE6:
      ptr = "u";
      break;
    case CH_SHIFT_SPACE:
      ptr = " ";
      break;
    default:
      DocPutKeyCpp(doc, (' ' <= ch && ch < 0x7F) || ch == '\n' ? ch : '.', 0);
      col++;
      continue;
    }
    DocPrintCpp(doc, ptr, 0, nullptr);
    col += StrLen(ptr);
  }
}

extern "C" CDoc *Doc2TXTCpp(CDoc *doc_in)
{
  if (!doc_in || doc_in->doc_signature != DOC_SIGNATURE_VAL)
    return nullptr;
  auto *doc_out = DocNewCpp(nullptr, nullptr);
  if (!doc_out)
    return nullptr;
  const bool unlock_doc_in = DocLock(*doc_in);
  DocRecalc(*doc_in);
  doc_out->flags |= DOCF_PLAIN_TEXT | DOCF_NO_CURSOR;

  auto *doc_e = doc_in->head.next;
  int64_t col = doc_e->x, y = doc_e->y;
  bool line_has_html_code = false;
  for (; doc_e != &doc_in->head; doc_e = doc_e->next) {
    if (doc_e->de_flags & DOCEF_SKIP)
      continue;
    while (y < doc_e->y) {
      TXTPutS(doc_out, "\n", col);
      y++;
      col = 0;
      line_has_html_code = false;
    }
    const auto type = doc_e->Type();
    if (type == DOCT_HTML_CODE)
      line_has_html_code = true;

    bool no_bwd = true;
    for (auto *doc_e2 = doc_e->next;
         doc_e2 != &doc_in->head && doc_e2->y == doc_e->y;
         doc_e2 = doc_e2->next) {
      if (doc_e2->x < doc_e->x) {
        no_bwd = false;
        break;
      }
    }
    if (no_bwd && !(type == DOCT_NEW_LINE && line_has_html_code))
      while (col < doc_e->x)
        TXTPutS(doc_out, " ", col);

    switch (type) {
    case DOCT_TEXT:
      TXTPutS(doc_out, doc_e->tag, col);
      break;
    case DOCT_TAB:
      TXTPutS(doc_out, "\t", col);
      break;
    case DOCT_HTML_CODE:
    case DOCT_SPRITE:
      break;
    default:
      if (doc_e->de_flags & DOCEF_TAG)
        TXTPutS(doc_out, doc_e->tag, col);
    }
  }
  while (y < doc_e->y) {
    TXTPutS(doc_out, "\n", col);
    y++;
    col = 0;
  }
  doc_out->cur_entry = &doc_out->head;
  DocRecalc(*doc_out);
  if (unlock_doc_in)
    DocUnlock(*doc_in);
  return doc_out;
}

extern "C" void ToTXTCpp(const char *in_name, const char *out_name,
                         int64_t width)
{
  if (!in_name || !SettingsPushCpp(nullptr, 0))
    return;
  WinHorzCpp(0, uint64_t(width) - 1, nullptr);

  auto *in = ExtDftCpp(in_name, "DD.Z");
  auto *out = out_name ? ExtDftCpp(out_name, "TXT") : ExtChgCpp(in_name, "TXT");
  auto *doc_in = in && out ? DocReadCpp(in, 0) : nullptr;
  auto *doc_out = doc_in ? Doc2TXTCpp(doc_in) : nullptr;
  const bool fits = doc_out && StrLen(out) < sizeof(doc_out->filename.name);
  if (fits)
    StrCpyCpp(doc_out->filename.name, out);

  SettingsPopCpp(nullptr, 0);
  if (fits)
    DocWriteCpp(doc_out, false);
  DocDelCpp(doc_in);
  DocDelCpp(doc_out);
  Free(in);
  Free(out);
}
