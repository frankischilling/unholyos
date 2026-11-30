#include "DolDoc.hpp"

extern "C" bool DocGoToLineCpp(CDoc *doc, int64_t line_num)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return false;
  CDocLock lock(*doc);
  doc->x = 0;
  doc->y = uint64_t(line_num) - 1;
  DocRecalc(*doc, RECALCt_FIND_CURSOR);
  DocCenterCpp(doc, RECALCt_NORMAL);
  return uint64_t(doc->cur_entry->y) == uint64_t(line_num) - 1;
}

extern "C" bool DocFindCpp(CDoc *doc, int64_t start_line_num, const char *needle,
                           int64_t match)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return false;
  CDocLock lock(*doc);
  auto *entry = doc->head.next;
  bool res = false;
  if (start_line_num != INT64_MIN) {
    if (DocGoToLineCpp(doc, start_line_num))
      entry = doc->cur_entry;
    else
      entry = &doc->head;
  }
  if (needle && match > 0)
    for (; entry != &doc->head; entry = entry->next)
      if ((entry->de_flags & DOCEF_TAG) && entry->tag) {
        auto *ptr = StrFindCpp(needle, entry->tag, SFF_IGNORE_CASE);
        if (ptr && !--match) {
          doc->cur_entry = entry;
          auto col = ptr - entry->tag;
          if (col < entry->min_col)
            col = entry->min_col;
          if (col > entry->max_col)
            col = entry->max_col;
          doc->cur_col = col;
          res = true;
          break;
        }
      }
  if (!res)
    DocBottomCpp(doc);
  DocCenterCpp(doc, RECALCt_NORMAL);
  return res;
}

extern "C" bool DocAnchorFindCpp(CDoc *doc, const char *needle)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return false;
  CDocLock lock(*doc);
  bool res = false;
  if (needle)
    for (auto *entry = doc->head.next; entry != &doc->head; entry = entry->next)
      if (entry->Type() == DOCT_ANCHOR && (entry->de_flags & DOCEF_AUX_STR)) {
        auto *tag = reinterpret_cast<CDocEntry *>(entry)->aux_str;
        if (tag && !StrCmpCpp(reinterpret_cast<const uint8_t *>(tag),
                              reinterpret_cast<const uint8_t *>(needle))) {
          doc->cur_entry = entry;
          doc->cur_col = entry->min_col;
          res = true;
          break;
        }
      }
  if (!res)
    DocBottomCpp(doc);
  DocCenterCpp(doc, RECALCt_NORMAL);
  return res;
}

static int64_t EdFindFlags(const CEdFindText &find, bool local_var = false)
{
  return (find.match_case || local_var ? 0 : SFF_IGNORE_CASE) |
         (find.whole_labels || local_var ? SFG_WHOLE_LABELS : 0);
}

extern "C" void EdFindNextCpp(CDoc *doc)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  CDocLock lock(*doc);
  const auto &find = *doc->find_replace;
  auto *doc_ce = doc->cur_entry, *doc_e = doc_ce;
  const auto sf_flags = EdFindFlags(find);
  do {
    if (doc_e != &doc->head && (doc_e->de_flags & DOCEF_TAG) && doc_e->tag &&
        !(doc_e->de_flags & (DOCEG_DONT_EDIT | DOCEF_FILTER_SKIP)) &&
        ((doc_e->type & ATTRF_SEL) || !find.scan_sel_text)) {
      const char *ptr = nullptr;
      if (find.scan_fwd) {
        int64_t col = doc_e == doc_ce ? int64_t(doc->cur_col) + 1 : 0;
        if (doc_e != doc_ce || col < doc_e->max_col) {
          if (doc_e == doc_ce && col < doc_e->min_col)
            col = doc_e->min_col;
          ptr = StrFindCpp(find.find_text, doc_e->tag + col, sf_flags);
        }
      } else {
        auto *end = doc_e->tag + (doc_e == doc_ce ? doc->cur_col : doc_e->max_col);
        const char *scan = doc_e->tag + doc_e->min_col;
        while ((scan = StrFindCpp(find.find_text, scan, sf_flags)) && scan < end)
          ptr = scan++;
      }
      if (ptr) {
        auto col = ptr - doc_e->tag;
        if (col >= doc_e->max_col)
          col = int64_t(doc_e->max_col) - 1;
        doc->cur_entry = doc_e;
        doc->cur_col = col < doc_e->min_col ? doc_e->min_col : col;
        DocCenterCpp(doc, RECALCt_NORMAL);
        return;
      }
    }
    doc_e = find.scan_fwd ? doc_e->next : doc_e->last;
  } while (doc_e != doc_ce);
}

extern "C" void EdSelAllCpp(CDoc *doc, bool sel)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  CDocLock lock(*doc);
  for (auto *doc_e = doc->head.next; doc_e != &doc->head; doc_e = doc_e->next)
    doc_e->type = (doc_e->type & ~ATTRF_SEL) | (sel ? ATTRF_SEL : 0);
}

extern "C" bool EdFindPairedCpp(CDoc *doc, uint8_t plus, uint8_t minus,
                               bool fwd, bool abort_on_dbl_colon)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return false;
  CDocLock lock(*doc);
  bool res = false;
  int64_t levels = 0, colons = abort_on_dbl_colon && EdCurU8Cpp(doc) == ':';
  const auto original_col = doc->cur_col;
  auto *doc_ce = doc->cur_entry, *doc_e = doc_ce;
  do {
    if (doc_e != &doc->head && (doc_e->de_flags & DOCEF_TAG) && doc_e->tag &&
        !(doc_e->de_flags & DOCEF_FILTER_SKIP)) {
      const int64_t min_col = doc_e->min_col, max_col = doc_e->max_col;
      int64_t col;
      if (fwd) {
        col = doc_e == doc_ce ? int64_t(original_col) + 1 : 0;
        if (col < min_col)
          col = min_col;
        if (col >= max_col)
          goto pa_skip;
      } else {
        col = max_col - 1;
        if (doc_e == doc_ce && original_col <= col)
          col = int64_t(original_col) - 1;
      }
      for (; fwd ? doc_e->tag[col] != 0 : col >= min_col; col += fwd ? 1 : -1) {
        const uint8_t ch = doc_e->tag[col];
        if (abort_on_dbl_colon && ch == ':') {
          if (++colons == 2) {
            doc->cur_entry = doc_e;
            doc->cur_col = col;
            if (fwd)
              EdCursorLeft(*doc, INT64_MIN);
            goto pa_done;
          }
        } else {
          colons = 0;
          if (ch == plus)
            levels++;
          else if (ch == minus && !levels--) {
            doc->cur_entry = doc_e;
            doc->cur_col = col;
            res = doc_e != doc_ce || col != original_col;
            goto pa_done;
          }
        }
      }
    }
pa_skip:
    doc_e = fwd ? doc_e->next : doc_e->last;
  } while (doc_e != doc_ce);
pa_done:
  DocRecalc(*doc);
  DocCenterCpp(doc, RECALCt_NORMAL);
  return res;
}

extern "C" bool EdGoToFunCpp(CDoc *doc, bool fwd, bool abort_on_dbl_colon)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return false;
  CDocLock lock(*doc);
  if (fwd) {
    int64_t levels = 0, colons = 0;
    while (doc->cur_entry != &doc->head) {
      const int64_t ch = EdCurU8Cpp(doc);
      if (abort_on_dbl_colon && ch == ':') {
        if (++colons == 2) {
          EdCursorLeft(*doc, INT64_MIN);
          break;
        }
      } else {
        colons = 0;
        if (ch == '{')
          levels++;
        else if (ch == '}' && !levels--)
          break;
      }
      EdCursorRight(*doc, INT64_MIN);
    }
    DocRecalc(*doc);
    return doc->cur_entry != &doc->head;
  }
  while (EdFindPairedCpp(doc, '}', '{', false, abort_on_dbl_colon)) {
  }
  const int64_t ch = EdCurU8Cpp(doc);
  return ch == '{' || (abort_on_dbl_colon && ch == ':');
}

extern "C" void EdSelFunCpp(CDoc *doc, bool abort_on_dbl_colon)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  CDocLock lock(*doc);
  int64_t levels = 0, colons = 0;
  EdSelAllCpp(doc, false);
  EdGoToFunCpp(doc, false, abort_on_dbl_colon);
  const int64_t ch = EdCurU8Cpp(doc);
  if (ch == '{')
    levels--;
  else if (abort_on_dbl_colon && ch == ':') {
    EdCursorRight(*doc, INT64_MIN);
    if (EdCurU8Cpp(doc) == ':')
      EdCursorRight(*doc, INT64_MIN);
  }
  for (auto *doc_e = doc->cur_entry; doc_e != &doc->head; doc_e = doc_e->next) {
    doc_e->type |= ATTRF_SEL;
    if ((doc_e->de_flags & DOCEF_TAG) && doc_e->tag) {
      auto *ptr = doc_e->tag + (doc_e == doc->cur_entry ? doc->cur_col : 0);
      while (*ptr) {
        const uint8_t c = *ptr++;
        if (abort_on_dbl_colon && c == ':') {
          if (++colons == 2)
            goto sf_done;
        } else {
          colons = 0;
          if (c == '{')
            levels++;
          else if (c == '}' && !levels--)
            goto sf_done;
        }
      }
    }
  }
sf_done:
  DocRecalc(*doc);
}

enum : int64_t
{
  RSAC_REPLACE,
  RSAC_SKIP,
  RSAC_ALL
};

static int64_t PopUpReplaceSkipAllCancel()
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  constexpr char buttons[] =
      "$CM+LX,1,4$$BT,\"REPLACE\",LE=0$"
      "$CM+LX,17,0$$BT,\"SKIP\",LE=1$"
      "$CM+LX,1,3$$BT,\"ALL\",LE=2$"
      "$CM+LX,17,0$$BT,\"CANCEL\",LE=DOCM_CANCEL$\n";
  DocPutS(*doc, buttons, sizeof(buttons) - 1);
  const auto cmd = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return cmd;
}

static int64_t EdFilterLines(CDoc &doc, int64_t lines, int64_t sf_flags)
{
  int64_t matched = 0;
  for (auto *doc_ce = doc.head.next; doc_ce != &doc.head; doc_ce = doc_ce->next) {
    if ((doc_ce->de_flags & DOCEF_TAG) && doc_ce->tag &&
        !(doc_ce->de_flags & DOCEF_FILTER_SKIP) &&
        StrFindCpp(doc.find_replace->find_text, doc_ce->tag, sf_flags)) {
      doc_ce->type |= ATTRF_SEL;
      matched++;
    } else
      doc_ce->type &= ~ATTRF_SEL;
  }

  for (auto *doc_ce = doc.head.next; doc_ce != &doc.head; doc_ce = doc_ce->next) {
    if (doc_ce->de_flags & DOCEF_FILTER_SKIP)
      continue;
    bool found = false;
    for (auto *doc_e = doc_ce; doc_e != &doc.head &&
         int64_t(doc_ce->y) - doc_e->y < lines; doc_e = doc_e->last)
      if ((found = doc_e->type & ATTRF_SEL))
        break;
    if (!found)
      for (auto *doc_e = doc_ce; doc_e != &doc.head &&
           int64_t(doc_e->y) - doc_ce->y < lines; doc_e = doc_e->next)
        if ((found = doc_e->type & ATTRF_SEL))
          break;
    if (!found)
      doc_ce->de_flags |= DOCEF_FILTER_SKIP;
  }
  EdSelAllCpp(&doc, false);
  return matched;
}

static int64_t EdFindReplaceTags(CDoc &doc, int64_t cmd, int64_t sf_flags)
{
  const auto &find = *doc.find_replace;
  const auto plen = StrLen(find.find_text), rlen = StrLen(find.replace_text);
  if (!plen || doc.head.next == &doc.head)
    return 0;
  auto *doc_marker = DocSplitTag(doc, *doc.cur_entry, doc.cur_col, DOCT_MARKER);
  if (!doc_marker)
    return 0;
  int64_t res = 0;
  bool done = false;
  auto *doc_e = doc_marker;
  do {
    if (doc_e->Type() == DOCT_TEXT && doc_e->tag &&
        !(doc_e->de_flags & (DOCEG_DONT_EDIT | DOCEF_FILTER_SKIP)) &&
        ((doc_e->type & ATTRF_SEL) || (!find.scan_sel_text && !find.local_var))) {
      const char *src = doc_e->tag;
      while ((src = StrFindCpp(find.find_text, src, sf_flags))) {
        doc.cur_col = src - doc_e->tag;
        doc.cur_entry = doc_e;
        if (cmd != RSAC_ALL) {
          DocCenterCpp(&doc, RECALCt_NORMAL);
          DocUnlock(doc);
          cmd = PopUpReplaceSkipAllCancel();
          DocLock(doc);
          if (cmd < 0) {
            done = true;
            break;
          }
        }
        doc_e = doc.cur_entry;
        if (doc_e == doc_marker || doc_e->Type() != DOCT_TEXT || !doc_e->tag) {
          done = true;
          break;
        }
        src = doc_e->tag + doc.cur_col;
        if (cmd == RSAC_SKIP) {
          src++;
          continue;
        }

        const size_t col = doc.cur_col, dlen = StrLen(doc_e->tag);
        if (col > dlen || plen > dlen - col)
          break;
        auto *dst = reinterpret_cast<char *>(
            MAlloc(dlen + rlen - plen + 1, MemTaskHeap(doc.mem_task)));
        if (!dst) {
          done = true;
          break;
        }
        MemCpy(dst, doc_e->tag, col);
        MemCpy(dst + col, find.replace_text, rlen);
        MemCpy(dst + col + rlen, doc_e->tag + col + plen, dlen - col - plen + 1);
        Free(doc_e->tag);
        doc_e->tag = dst;
        doc_e->max_col = dlen + rlen - plen;
        doc.cur_col = col + rlen;
        res++;
        if (cmd != RSAC_ALL) {
          DocRemSoftNewLines(doc, doc_e);
          DocRecalc(doc);
          doc_e = doc.cur_entry;
          if (doc_e == doc_marker || doc_e == &doc.head) {
            done = true;
            break;
          }
          if (doc_e->Type() != DOCT_TEXT || !doc_e->tag)
            break;
        }
        src = doc_e->tag + doc.cur_col;
      }
    }
    doc_e = find.scan_fwd ? doc_e->next : doc_e->last;
  } while (!done && doc_e != doc_marker);
  DocEntryDel(doc, *doc_marker);
  return res;
}

int64_t EdFindReplace(CDoc &doc)
{
  auto &find = *doc.find_replace;
  const int64_t cmd = find.pmt ? RSAC_REPLACE : RSAC_ALL;
  if (find.pmt) {
    const bool unlock = DocUnlock(doc);
    const bool okay = DocFormCpp(reinterpret_cast<uint8_t *>(&find),
                                 "CEdFindText", 0, nullptr, nullptr);
    if (unlock)
      DocLock(doc);
    if (!okay)
      return -1;
  }
  CDocLock lock(doc);
  const auto sf_flags = EdFindFlags(find, find.local_var);
  int64_t res = 0;
  if (find.filter_lines)
    res = EdFilterLines(doc, find.filter_lines, sf_flags);
  else {
    if (find.local_var)
      EdSelFunCpp(&doc, false);
    if (!find.replace && !find.local_var)
      EdFindNextCpp(&doc);
    else
      res = EdFindReplaceTags(doc, cmd, sf_flags);
  }
  DocRemSoftNewLines(doc);
  DocRecalc(doc);
  DocCenterCpp(&doc, RECALCt_NORMAL);
  return res;
}

extern "C" int64_t EdReplaceCpp(CDoc *doc, const char *find, const char *replace,
                                bool sel, bool match_case, bool whole_labels)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL || !find || !replace)
    return -1;
  CDocLock lock(*doc);
  auto &settings = *doc->find_replace;
  const auto plen = StrLen(find), rlen = StrLen(replace);
  if (plen >= sizeof(settings.find_text) || rlen >= sizeof(settings.replace_text))
    return -1;
  const auto old_find_replace = settings;
  CEdFindText replacement{};
  MemCpy(replacement.find_text, find, plen + 1);
  MemCpy(replacement.replace_text, replace, rlen + 1);
  replacement.replace = true;
  replacement.scan_sel_text = sel;
  replacement.match_case = match_case;
  replacement.whole_labels = whole_labels;
  settings = replacement;
  const auto res = EdFindReplace(*doc);
  settings = old_find_replace;
  return res;
}

void EdGoToLine(CDoc &doc)
{
  CEdLineGoTo gtl{1};
  if (DocFormCpp(reinterpret_cast<uint8_t *>(&gtl),
                 "CEdLineGoTo", 0, nullptr, nullptr))
    DocGoToLineCpp(&doc, gtl.line);
}
