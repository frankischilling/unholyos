#include "DolDoc.hpp"

extern "C" int64_t EdCurU8Cpp(CDoc *doc)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return -1;
  CDocLock lock(*doc);
  const auto &entry = *doc->cur_entry;
  if (entry.Type() == DOCT_TEXT && entry.tag &&
      doc->cur_col >= int64_t(entry.min_col) && doc->cur_col < int64_t(entry.max_col))
    return uint8_t(entry.tag[doc->cur_col]);
  if (entry.Type() == DOCT_TAB)
    return '\t';
  if (entry.Type() == DOCT_NEW_LINE || entry.Type() == DOCT_SOFT_NEW_LINE)
    return '\n';
  return -1;
}

static bool IsEditableText(const CDocEntryBase &entry)
{
  return entry.Type() == DOCT_TEXT && entry.tag &&
         !(entry.de_flags & DOCEG_DONT_EDIT);
}

static CDocEntryBase *EdSplitTag(CDoc &doc, CDocEntryBase &entry, uint32_t col)
{
  auto *suffix = DocEntryNewBase(doc, entry.type, entry.de_flags);
  if (!suffix)
    return nullptr;
  suffix->tag = StrNew(entry.tag + col, MemTaskHeap(doc.mem_task));
  if (!suffix->tag) {
    Free(suffix);
    return nullptr;
  }
  suffix->x = entry.x;
  suffix->y = entry.y;
  suffix->page_line_num = entry.page_line_num;
  suffix->settings = entry.settings;
  suffix->max_col = entry.max_col - col;
  entry.tag[col] = 0;
  entry.max_col = col;
  DocEntryInsert(*suffix, *entry.next);
  return suffix;
}

extern "C" void EdCursorLeftCpp(CDoc *doc, int64_t sc)
{
  if (doc && doc->doc_signature == DOC_SIGNATURE_VAL) {
    CDocLock lock(*doc);
    EdCursorLeft(*doc, sc);
  }
}

extern "C" void EdCursorRightCpp(CDoc *doc, int64_t sc)
{
  if (doc && doc->doc_signature == DOC_SIGNATURE_VAL) {
    CDocLock lock(*doc);
    EdCursorRight(*doc, sc);
  }
}

static void EdSelect(CDocEntryBase &entry, int64_t sc)
{
  if (sc >= 0)
    entry.type = (entry.type & ~ATTRF_SEL) | (sc & SCF_SHIFT ? ATTRF_SEL : 0);
}

void EdCursorLeft(CDoc &doc, int64_t sc)
{
  auto *entry = doc.cur_entry;
  if (sc&SCF_CTRL) {
    const auto y=entry->y;
    while (entry->last!=&doc.head &&
           (entry->last->y==y || entry->de_flags&(DOCEF_SKIP|DOCEF_FILTER_SKIP)))
      entry=entry->last;
    const bool moved=entry!=doc.cur_entry;
    doc.cur_entry=entry;
    doc.cur_col=entry->min_col;
    if (moved)
      DocFormBwd(doc);
    return;
  }
  if ((sc & SCF_SHIFT) || ((entry->type | entry->last->type) & ATTRF_SEL)) {
    auto col = doc.cur_col;
    if (col > int64_t(entry->min_col)) {
      if (IsEditableText(*entry) && col < int64_t(entry->max_col) &&
          !EdSplitTag(doc, *entry, col))
        return;
      --col;
    } else {
      while (entry->last != &doc.head &&
             (entry->last->Type() == DOCT_SOFT_NEW_LINE ||
              entry->last->Type() == DOCT_INDENT ||
              (entry->last->de_flags & (DOCEF_SKIP | DOCEF_FILTER_SKIP)))) {
        entry = entry->last;
        EdSelect(*entry, sc);
      }
      if (entry->last == &doc.head || entry->last->Type() == DOCT_PMT)
        return;
      entry = entry->last;
      col =
          entry->max_col > entry->min_col ? entry->max_col - 1 : entry->min_col;
    }
    if (IsEditableText(*entry) && col > int64_t(entry->min_col)) {
      auto *suffix = EdSplitTag(doc, *entry, col);
      if (!suffix)
        return;
      entry = suffix;
      col = entry->min_col;
    }
    EdSelect(*entry, sc);
    doc.cur_entry = entry;
    doc.cur_col = col;
    DocFormBwd(doc);
    return;
  }
  if (doc.cur_col > int64_t(entry->min_col)) {
    --doc.cur_col;
    return;
  }
  do {
    auto *prev = entry->last;
    if (prev == &doc.head || prev->Type() == DOCT_PMT)
      return;
    entry = prev;
    if (!(entry->de_flags & (DOCEF_SKIP | DOCEF_FILTER_SKIP)) &&
        (entry->Type() == DOCT_TEXT || entry->Type() == DOCT_NEW_LINE ||
         entry->Type() == DOCT_TAB || entry->Type() == DOCT_HEX_ED ||
         (entry->de_flags & DOCEF_TAG))) {
      doc.cur_entry = entry;
      doc.cur_col = entry->min_col;
      if (entry->max_col > entry->min_col)
        doc.cur_col = entry->max_col - 1;
      return;
    }
  } while (entry != &doc.head);
}

void EdCursorRight(CDoc &doc, int64_t sc)
{
  auto *entry = doc.cur_entry;
  if (sc&SCF_CTRL) {
    const auto y=entry->y;
    while (entry!=&doc.head) {
      auto *next=entry->next;
      if (!(entry->de_flags&(DOCEF_SKIP|DOCEF_FILTER_SKIP)) &&
          (next==&doc.head || next->y!=y || next->Type()==DOCT_SOFT_NEW_LINE ||
           (next->Type()==DOCT_NEW_LINE && doc.flags&DOCF_FORM)))
        break;
      entry=next;
    }
    const bool moved=entry!=doc.cur_entry;
    doc.cur_entry=entry;
    doc.cur_col=entry->max_col>entry->min_col ? entry->max_col-1 : entry->min_col;
    if (moved)
      DocFormFwd(doc);
    return;
  }
  if (entry != &doc.head && ((sc & SCF_SHIFT) || (entry->type & ATTRF_SEL))) {
    auto col = doc.cur_col;
    if (col < int64_t(entry->max_col)) {
      if (IsEditableText(*entry) && col > int64_t(entry->min_col)) {
        auto *suffix = EdSplitTag(doc, *entry, col);
        if (!suffix)
          return;
        entry = suffix;
        col = entry->min_col;
      }
      ++col;
      auto *next = entry->next;
      if (IsEditableText(*entry) && col < int64_t(entry->max_col)) {
        next = EdSplitTag(doc, *entry, col);
        if (!next)
          return;
      } else if (col < int64_t(entry->max_col)) {
        next = entry;
      }
      EdSelect(*entry, sc);
      if (next != entry)
        col = next->min_col;
      entry = next;
    } else {
      if (col <= int64_t(entry->min_col))
        EdSelect(*entry, sc);
      entry = entry->next;
      while (entry != &doc.head &&
             (entry->de_flags & (DOCEF_SKIP | DOCEF_FILTER_SKIP))) {
        EdSelect(*entry, sc);
        entry = entry->next;
      }
      if (entry->Type() == DOCT_SOFT_NEW_LINE) {
        EdSelect(*entry, sc);
        entry = entry->next;
      }
      col = entry->min_col;
    }
    doc.cur_entry = entry;
    doc.cur_col = col;
    DocFormFwd(doc);
    return;
  }
  if (doc.cur_col + 1 < int64_t(entry->max_col)) {
    ++doc.cur_col;
    return;
  }
  while (entry != &doc.head) {
    entry = entry->next;
    if (entry->de_flags & (DOCEF_SKIP | DOCEF_FILTER_SKIP))
      continue;
    if (entry == &doc.head || entry->Type() == DOCT_NEW_LINE ||
        (entry->de_flags & DOCEF_TAG) || entry->Type() == DOCT_TAB ||
        entry->Type() == DOCT_HEX_ED) {
      doc.cur_entry = entry;
      doc.cur_col = entry->min_col;
      return;
    }
  }
}

void EdLineUp(CDoc &doc,int64_t sc)
{
  CDocLock lock(doc);
  if (sc!=INT64_MIN)
    sc=uint32_t(sc);
  auto *head=&doc.head,*entry=doc.cur_entry;
  if (entry->Type()==DOCT_HEX_ED) {
    const auto &hex=*reinterpret_cast<CDocEntry *>(entry);
    doc.cur_col-=hex.hex_ed_width*3;
    if (doc.cur_col>=0)
      return;
    doc.cur_col=0;
  }

  const int64_t x=doc.x,y=doc.y;
  if (IsEditableText(*entry)) {
    const int64_t col=doc.cur_col;
    if (entry->min_col<col && col+1<entry->max_col) {
      auto *suffix=EdSplitTag(doc,*entry,col);
      if (!suffix)
        return;
      suffix->x+=col;
    } else if (col==entry->min_col && entry->last!=head)
      entry=entry->last;
  } else if (entry->last!=head)
    entry=entry->last;
  EdSelect(*entry,sc);
  doc.cur_entry=entry;
  DocFormBwd(doc);
  entry=doc.cur_entry;

  constexpr auto skipped=DOCEF_SKIP|DOCEF_FILTER_SKIP;
  while (entry->last!=head && (entry->y>=y || entry->de_flags&skipped)) {
    entry=entry->last;
    EdSelect(*entry,sc);
  }
  doc.y=entry->y;
  while (entry!=head &&
         ((entry->y>=doc.y && entry->x>=x) || entry->de_flags&skipped)) {
    EdSelect(*entry,sc);
    entry=entry->last;
  }
  if (entry==head || entry->y<doc.y)
    entry=entry->next;
  else if (!IsEditableText(*entry))
    EdSelect(*entry,sc);
  else if (entry->next->x==x) {
    entry=entry->next;
    if (doc.flags&DOCF_FORM)
      while (entry!=head && entry->next->x==x && !DocFormEntry(*entry))
        entry=entry->next;
  }

  int64_t col=entry->min_col;
  if (entry->de_flags&DOCEF_TAG) {
    const int64_t max_col=int64_t(entry->max_col)-!IsEditableText(*entry);
    col=x-entry->x;
    if (col>max_col)
      col=max_col;
    if (col<entry->min_col)
      col=entry->min_col;
  } else if (entry->Type()==DOCT_HEX_ED) {
    const auto &hex=*reinterpret_cast<CDocEntry *>(entry);
    if (hex.len>0 && hex.hex_ed_width>0) {
      const auto width=hex.hex_ed_width*3;
      col=(hex.len-1)*3/width*width;
    }
  }
  if (IsEditableText(*entry) && entry->x<x && col+1<entry->max_col) {
    if (auto *suffix=EdSplitTag(doc,*entry,col)) {
      EdSelect(*suffix,sc);
      suffix->x+=col;
      entry=suffix;
      col=entry->min_col;
    }
  }
  doc.cur_entry=entry;
  doc.cur_col=col;
  DocFormFwd(doc);
  doc.x=doc.cur_entry->x+doc.cur_col;
}

extern "C" void EdLineUpCpp(CDoc *doc,int64_t sc)
{
  if (doc && doc->doc_signature==DOC_SIGNATURE_VAL)
    EdLineUp(*doc,sc);
}

void EdLineDown(CDoc &doc, int64_t sc)
{
  CDocLock lock(doc);
  if (sc != INT64_MIN)
    sc = uint32_t(sc);
  auto *entry = doc.cur_entry;
  if (entry->Type() == DOCT_HEX_ED) {
    const auto &hex = *reinterpret_cast<CDocEntry *>(entry);
    doc.cur_col += hex.hex_ed_width * 3;
    if (doc.cur_col >= hex.len * 3) {
      doc.cur_entry = entry = entry->next;
      doc.cur_col = entry->min_col;
      doc.x = entry->x + doc.cur_col;
      doc.y = entry->y;
    }
    return;
  }
  const auto x = doc.x;
  auto y = doc.y;
  if (IsEditableText(*entry) && doc.cur_col > int64_t(entry->min_col) &&
      doc.cur_col + 1 < int64_t(entry->max_col)) {
    auto *suffix = EdSplitTag(doc, *entry, doc.cur_col);
    if (!suffix)
      return;
    EdSelect(*suffix, sc);
    suffix->x += doc.cur_col;
    entry = suffix;
    doc.cur_col = entry->min_col;
  }
  auto *start = entry;
  constexpr auto skipped = DOCEF_SKIP | DOCEF_FILTER_SKIP;
  while (entry != &doc.head && (entry->y <= y || (entry->de_flags & skipped)))
    entry = entry->next;
  doc.y = y = entry->y;
  uint64_t old_flags = 0;
  uint32_t old_type = entry->type;
  while (entry != &doc.head &&
         ((entry->y <= y && entry->x <= x) || (entry->de_flags & skipped))) {
    old_flags = entry->de_flags;
    old_type = entry->type;
    entry = entry->next;
  }
  if (entry->last != &doc.head &&
      ((entry->x > x && entry->last->y >= y) || entry->y > y)) {
    doc.cur_entry = entry = entry->last;
    const auto line_break = [](const CDocEntryBase &e) {
      return e.Type() == DOCT_NEW_LINE || e.Type() == DOCT_SOFT_NEW_LINE ||
             e.Type() == DOCT_INDENT;
    };
    if (!(line_break(*entry) && line_break(*entry->last)))
      DocFormBwd(doc);
    entry = doc.cur_entry;
  }
  constexpr uint64_t invisible =
      (1ull << DOCT_PMT) | (1ull << DOCT_PAGE_LEN) |
      (1ull << DOCT_LEFT_MARGIN) | (1ull << DOCT_RIGHT_MARGIN) |
      (1ull << DOCT_HEADER) | (1ull << DOCT_FOOTER) | (1ull << DOCT_INDENT) |
      (1ull << DOCT_FOREGROUND) | (1ull << DOCT_BACKGROUND) |
      (1ull << DOCT_DFT_FOREGROUND) | (1ull << DOCT_DFT_BACKGROUND) |
      (1ull << DOCT_WORD_WRAP) | (1ull << DOCT_HIGHLIGHT) |
      (1ull << DOCT_BLINK) | (1ull << DOCT_INVERT) | (1ull << DOCT_UNDERLINE) |
      (1ull << DOCT_SHIFTED_X) | (1ull << DOCT_SHIFTED_Y) |
      (1ull << DOCT_SPRITE);
  while (start != &doc.head && (start != entry || IsEditableText(*entry))) {
    if (start->y < y || start->x < x || (start->de_flags & skipped) ||
        (start->x == x && !start->max_col && start->Type() < 64 &&
         (invisible & (1ull << start->Type()))))
      EdSelect(*start, sc);
    if (start == entry)
      break;
    start = start->next;
  }
  int64_t col = entry->min_col;
  if (entry->de_flags & DOCEF_TAG) {
    col = int64_t(x) - entry->x;
    const int64_t max_col = int64_t(entry->max_col) - !IsEditableText(*entry);
    if (col > max_col)
      col = max_col;
    if (col < int64_t(entry->min_col))
      col = entry->min_col;
  }
  if (IsEditableText(*entry) && col > int64_t(entry->min_col) &&
      col + 1 < int64_t(entry->max_col)) {
    if (auto *suffix = EdSplitTag(doc, *entry, col)) {
      suffix->type = DOCT_TEXT | (old_type & 0xFFFFFF00);
      suffix->de_flags = old_flags | DOCEF_TAG;
      suffix->x += col;
      entry = suffix;
      col = entry->min_col;
    }
  }
  doc.cur_entry = entry;
  doc.cur_col = col;
  DocFormFwd(doc);
  if (!(doc.flags & DOCF_FORM))
    for (; entry != &doc.head && entry != doc.cur_entry; entry = entry->next)
      EdSelect(*entry, sc);
  doc.x = doc.cur_entry->x + doc.cur_col;
}

extern "C" void EdLineDownCpp(CDoc *doc, int64_t sc)
{
  if (doc && doc->doc_signature == DOC_SIGNATURE_VAL)
    EdLineDown(*doc, sc);
}

void EdCharDel(CDoc &doc)
{
  auto *entry = doc.cur_entry;
  if (entry == &doc.head || entry->Type() == DOCT_PMT ||
      (entry->de_flags & DOCEF_FILTER_SKIP))
    return;
  if (entry->Type() == DOCT_DATA && entry->tag &&
      (entry->de_flags & DOCEF_UPDATE_DATA)) {
    size_t len = StrLen(entry->tag);
    if (doc.cur_col >= int64_t(entry->min_col) &&
        size_t(doc.cur_col) < len) {
      for (size_t i = doc.cur_col; i < len; i++)
        entry->tag[i] = entry->tag[i + 1];
      entry->max_col = len - 1;
      DocDataScan(doc, *reinterpret_cast<CDocEntry *>(entry));
    }
    return;
  }
  if (entry->Type() == DOCT_TEXT && entry->tag &&
      !(entry->de_flags & ~DOCG_PLAIN_ENTRY)) {
    size_t len = StrLen(entry->tag);
    if (doc.cur_col >= 0 && size_t(doc.cur_col) < len) {
      for (size_t i = doc.cur_col; i < len; ++i)
        entry->tag[i] = entry->tag[i + 1];
      entry->max_col = --len;
      if (len) {
        if (size_t(doc.cur_col) >= len) {
          doc.cur_entry = entry->next;
          doc.cur_col = doc.cur_entry->min_col;
        }
        return;
      }
    } else if (len)
      return;
  }
  doc.cur_entry = entry->next;
  doc.cur_col = doc.cur_entry->min_col;
  DocEntryDel(doc, *entry);
}

static bool ChkDollarBufSize(CDoc &doc)
{
  if (doc.dollar_buf_ptr < doc.dollar_buf_size - 2)
    return true;
  if (doc.dollar_buf_size > INT32_MAX / 2)
    return false;
  auto *buf = reinterpret_cast<char *>(
      MAlloc(doc.dollar_buf_size * 2, MemTaskHeap(doc.mem_task)));
  if (!buf)
    return false;
  MemCpy(buf, doc.dollar_buf, doc.dollar_buf_ptr);
  Free(doc.dollar_buf);
  doc.dollar_buf = buf;
  doc.dollar_buf_size *= 2;
  return true;
}

bool EdCharIns(CDoc &doc, int64_t ch, int64_t sc)
{
  if (!(doc.flags & DOCF_IN_DOLLAR) && doc.cur_entry != &doc.head &&
      doc.cur_entry->Type() == DOCT_DATA && ch >= ' ' &&
      !(sc & (SCF_ALT | SCF_CTRL | SCF_KEY_DESC))) {
    auto &entry = *reinterpret_cast<CDocEntry *>(doc.cur_entry);
    auto &base = entry.base;
    if (base.tag && (base.de_flags & DOCEF_UPDATE_DATA)) {
      size_t len = StrLen(base.tag);
      if (doc.cur_col >= int64_t(base.min_col) && size_t(doc.cur_col) <= len &&
          len < size_t(entry.len) + base.min_col && len + 2 <= MSize(base.tag)) {
        for (size_t i = len + 1; i > size_t(doc.cur_col); i--)
          base.tag[i] = base.tag[i - 1];
        base.tag[doc.cur_col++] = ch;
        base.max_col = len + 1;
        DocDataScan(doc, entry);
      }
    }
    return true;
  }
  if ((doc.flags & DOCF_IN_DOLLAR) ||
      (ch == '$' && !(doc.flags & DOCG_PLAIN))) {
    if (ch < 0 || ch > UINT8_MAX ||
        !(char_bmp_printable[ch/32] & (1U << (ch%32))) ||
        !ChkDollarBufSize(doc))
      return true;
    doc.flags |= DOCF_IN_DOLLAR;
    doc.dollar_buf[doc.dollar_buf_ptr++] = ch;
    if (ch == '$' && doc.dollar_buf_ptr > 1) {
      doc.flags &= ~DOCF_IN_DOLLAR;
      DocPutS(doc, doc.dollar_buf, doc.dollar_buf_ptr);
      doc.dollar_buf_ptr = 0;
    }
    return true;
  }
  auto *entry = doc.cur_entry;
  constexpr auto actions = DOCEF_LEFT_EXP | DOCEF_RIGHT_EXP | DOCEF_LEFT_CB |
                           DOCEF_RIGHT_CB | DOCEF_LEFT_MACRO | DOCEF_RIGHT_MACRO |
                           DOCEF_LEFT_IN_STR | DOCEF_RIGHT_IN_STR | DOCEF_LINK |
                           DOCEF_CHECK_COLLAPSABLE;
  if ((ch==' ' || ch=='\n') && !(sc&(SCF_ALT|SCF_CTRL|SCF_SHIFT|SCF_KEY_DESC)) &&
      entry!=&doc.head && (entry->de_flags&actions)) {
    doc.cmd_U8=ch;
    DocEntryRunCpp(&doc,entry,false,nullptr);
    DocLock(doc);
    return true;
  }
  if (entry->Type()==DOCT_HEX_ED && !(sc&(SCF_ALT|SCF_KEY_DESC)) &&
      (!(sc&SCF_CTRL) || ch=='\n')) {
    EdHexInsCpp(&doc,ch);
    return true;
  }
  if (ch=='\n') {
    if (doc.flags&DOCF_OVERSTRIKE) {
      const auto y=entry->y;
      while (entry->next!=&doc.head && entry->y==y)
        entry=entry->next;
      doc.cur_entry=entry;
      doc.cur_col=entry->min_col;
    } else {
      const auto type=(sc&(SCF_CTRL|SCF_SHIFT))==SCF_CTRL
          ? DOCT_PAGE_BREAK : DOCT_NEW_LINE;
      auto *newline=DocEntryNewBase(doc,type|(doc.settings_head.dft_text_attr<<8));
      if (newline && !DocInsEntry(doc,*newline))
        Free(newline);
    }
    DocRemSoftNewLines(doc,doc.cur_entry);
    return true;
  }
  return false;
}

void EdLineDel(CDoc &doc)
{
  auto *entry=doc.cur_entry;
  auto *head=&doc.head;
  const auto y=doc.y;
  while (entry!=head && entry->y==y)
    entry=entry->next;
  doc.cur_entry=entry;
  doc.cur_col=entry->min_col;
  entry=entry->last;
  while (entry!=head && entry->y==y) {
    auto *last=entry->last;
    if (!(entry->de_flags&DOCEF_FILTER_SKIP))
      DocEntryDel(doc,*entry);
    entry=last;
  }
}
