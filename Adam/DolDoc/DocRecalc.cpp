#include "DocSource.hpp"
#include "../ASnd.hpp"
#include "../Gr/Gr.hpp"
#include "../Gr/GrExt.hpp"
#include "../Gr/GrGlbls.hpp"
#include "../Menu.hpp"
#include <bit>

extern "C" void DCRstCpp(CDC *dc);

static constexpr uint64_t DOCF_WORD_WRAP = DOCEF_WORD_WRAP;
static constexpr uint64_t DOCF_HIGHLIGHT = DOCEF_HIGHLIGHT;

static size_t DocReadTagLen(const char *tag)
{
  size_t len;
  // The leaf scanner preserves the other registers used by the layout loop.
  asm("call DocTagLen" : "=a"(len), "+D"(tag) : : "rcx", "rdx", "r8", "r9",
      "cc", "memory");
  return len;
}

static int64_t DocTagLength(const CDocEntryBase &entry)
{
  return entry.tag && (entry.de_flags & DOCEF_TAG) ? DocReadTagLen(entry.tag) : 0;
}

[[gnu::noinline]]
static int64_t DocWordWrapDel(CDoc &doc, CDocEntryBase &entry, int64_t len,
                              int64_t limit, bool same_win,
                              CDocEntryBase *&best_entry, uint32_t &best_col)
{
  while (entry.next != &doc.head) {
    auto *next = entry.next;
    auto *best_replacement = &entry;
    const bool remove_wrap = !same_win && next->Type() == DOCT_SOFT_NEW_LINE;
    if (remove_wrap) {
      best_replacement = next->next;
      if (doc.cur_entry == next) {
        doc.cur_entry = best_replacement;
        doc.cur_col = doc.cur_entry->min_col;
      }
    } else {
      if (!IsEditableText(entry) || !(entry.de_flags & DOCEF_TAG) ||
          entry.de_flags != next->de_flags || entry.type != next->type ||
          !next->tag)
        break;
      const auto extra = DocReadTagLen(next->tag);
      auto *both = reinterpret_cast<char *>(
          MAlloc(len + extra + 1, MemTaskHeap(doc.mem_task)));
      if (!both)
        break;
      MemCpy(both, entry.tag, len);
      MemCpy(both + len, next->tag, extra + 1);
      Free(entry.tag);
      entry.tag = both;
      if (doc.cur_entry == next) {
        doc.cur_entry = &entry;
        doc.cur_col += len;
      }
      len += extra;
    }
    if (best_entry == next) {
      best_entry = best_replacement;
      best_col = 0;
    }
    DocEntryDel(doc, *next);
    if (!remove_wrap && len > limit)
      break;
  }
  return len;
}

CDocEntryBase *DocSplitTag(CDoc &doc, CDocEntryBase &entry, int64_t col,
                           uint32_t type)
{
  const bool text = entry.Type() == DOCT_TEXT && entry.tag && col > 0;
  auto &prev = text ? entry : *entry.last;
  // A wrap carries the text's layout flags in a base entry with no payload.
  constexpr auto payload_flags = DOCEF_TAG | DOCEF_LEN | DOCEF_AUX_STR |
      DOCEF_DEFINE | DOCEF_HTML_LINK | DOCEF_LEFT_EXP | DOCEF_LEFT_MACRO |
      DOCEF_RIGHT_EXP | DOCEF_RIGHT_MACRO | DOCEF_HAS_BIN | DOCEF_BIN_PTR_LINK |
      DOCEF_RAW_TYPE | DOCEF_SCROLLING_X | DOCEF_LEFT_CB | DOCEF_RIGHT_CB |
      DOCEF_TAG_CB | DOCEF_REMALLOC_DATA;
  const auto flags = type == DOCT_SOFT_NEW_LINE
      ? prev.de_flags & ~payload_flags
      : prev.de_flags & (DOCG_PLAIN_ENTRY & ~DOCEF_TAG);
  auto *split = DocEntryNewBase(doc, type | (prev.type & 0xFFFFFF00), flags);
  if (!split)
    return nullptr;
  if (text && uint64_t(col) < StrLen(entry.tag)) {
    auto *suffix = DocEntryCopy(doc, entry);
    if (!suffix) {
      Free(split);
      return nullptr;
    }
    for (size_t i = 0; (suffix->tag[i] = suffix->tag[i + col]); i++) {
    }
    suffix->min_col = 0;
    suffix->max_col = StrLen(suffix->tag);
    entry.tag[col] = 0;
    entry.max_col = col;
    DocEntryInsert(*suffix, *entry.next);
    if (doc.cur_entry == &entry && doc.cur_col >= col) {
      doc.cur_entry = suffix;
      doc.cur_col -= col;
    }
  }
  split->x = entry.x + col;
  split->y = entry.y;
  split->page_line_num = prev.page_line_num;
  split->settings = prev.settings;
  DocEntryInsert(*split, *prev.next);
  return split;
}

static CDocEntryBase *DocWordWrapAdd(CDoc &doc, CDocEntryBase &entry,
                                    int64_t &len, int64_t right_margin,
                                    int64_t x, int64_t left_margin)
{
  int64_t i = right_margin + 1 - x;
  // Keep the last column free for the cursor at the end of editable text.
  if (IsEditableText(entry) && (entry.de_flags & DOCEF_TAG)) {
    if ((doc.cur_entry == entry.next &&
         doc.cur_col == int64_t(entry.next->min_col)) ||
        (doc.cur_entry == &entry && doc.cur_col == i))
      --i;
    if (len > i) {
      for (int64_t j = i; j > 8 - (x + 1 - left_margin) && j >= 0; --j)
        if (entry.tag[j] == ' ' || entry.tag[j] == CH_SHIFT_SPACE) {
          i = j + 1;
          break;
        }
      if (i > 0 && i < len && DocSplitTag(doc, entry, i, DOCT_SOFT_NEW_LINE)) {
        len = i;
        return nullptr;
      }
    }
    if (len == i)
      return nullptr;
  }
  if (len >= i && entry.last != &doc.head &&
      entry.last->Type() != DOCT_SOFT_NEW_LINE &&
      entry.last->Type() != DOCT_NEW_LINE &&
      entry.last->Type() != DOCT_CURSOR_MOVEMENT) {
    const auto flags = entry.de_flags & (DOCEF_HIGHLIGHT | DOCG_BL_IV_UL |
                                         DOCEF_SKIP | DOCEF_FILTER_SKIP);
    auto *newline = DocEntryNewBase(
        doc, DOCT_SOFT_NEW_LINE | (entry.type & 0xFFFFFF00), DOCEF_WORD_WRAP | flags);
    if (newline)
      DocEntryInsert(*newline, entry);
    return newline;
  }
  return nullptr;
}

static uint8_t DocSetColor(CDocSettings &settings, uint8_t cur_u8_attr,
                           int64_t attr, uint8_t type)
{
  bool background = type == DOCT_BACKGROUND || type == DOCT_DFT_BACKGROUND;
  unsigned shift = background ? 4 : 0;
  unsigned mask = 0xF << shift;
  unsigned bits = attr == DOC_DFT ? settings.dft_text_attr & mask
                                  : uint8_t(uint64_t(attr) << shift);
  settings.cur_text_attr = (cur_u8_attr & ~mask) | bits;
  if (type == DOCT_DFT_FOREGROUND || type == DOCT_DFT_BACKGROUND)
    settings.dft_text_attr = (settings.dft_text_attr & ~mask) | (bits & mask);
  return settings.cur_text_attr;
}

[[gnu::noinline]] static uint8_t DocColor(const CDocEntryBase &entry, uint8_t text)
{
  uint8_t ink = text & 15;
  if ((entry.de_flags & DOCEF_HAS_BIN) && entry.tag && *entry.tag == '<')
    ink = 10;
  else {
    switch (entry.Type()) {
    case DOCT_LINK:
      ink = 4;
      break;
    case DOCT_MACRO:
      ink = 9;
      break;
    case DOCT_ANCHOR:
      ink = 8;
      break;
    case DOCT_TREE:
    case DOCT_LST:
      ink = 5;
      break;
    case DOCT_HTML_CODE:
      ink = 10;
      break;
    case DOCT_SPRITE:
      if (entry.de_flags & DOCEF_LEFT_EXP)
        break;
      if (entry.de_flags & DOCEF_LINK)
        ink = 4;
      else if (entry.de_flags & DOCEF_LEFT_MACRO)
        ink = 9;
      else if (entry.de_flags & (DOCEF_TREE | DOCEF_LST))
        ink = 5;
      else
        ink = 10;
      break;
    default:
      break;
    }
  }
  return (text & 0xF0) | ink;
}

[[gnu::noinline]] static int64_t DocCursorOrigin(int64_t origin, int64_t cursor,
                                                 int64_t min, int64_t max,
                                                 int64_t width, int64_t scroll)
{
  scroll /= 8;
  origin -= scroll;
  const auto last_origin = max - width + 1;
  if (origin > last_origin)
    origin = last_origin;
  if (origin < min)
    origin = min;
  const auto cursor_origin = cursor - width + 1;
  if (origin < cursor_origin)
    origin = cursor_origin;
  if (cursor < origin)
    origin = cursor;
  return origin + scroll;
}

static void DocRecalcCursor(CDoc &doc, const CTask &task, bool screen)
{
  doc.line_start_col =
      DocCursorOrigin(doc.line_start_col, doc.x, doc.min_x, doc.max_x,
                      task.win_width, screen ? 0 : task.scroll_x);
  doc.top_line_num =
      DocCursorOrigin(doc.top_line_num, doc.y, doc.min_y, doc.max_y,
                      task.win_height, screen ? 0 : task.scroll_y);
}

static void DocScreenCursor(const CDoc &doc, const CTask &task)
{
  auto x =
      doc.x - int64_t(doc.line_start_col) + task.win_left + task.scroll_x / 8;
  auto y = doc.y - int64_t(doc.top_line_num) + task.win_top + task.scroll_y / 8;
  if (!(doc.flags & DOCF_HIDE_CURSOR) && x >= 0 && x < TEXT_COLS && y >= 0 &&
      y < GrTextRows() && x <= task.win_right && y <= task.win_bottom) {
    auto &cell = gr.text_base[y * TEXT_COLS + x];
    cell = (cell | ATTRF_BLINK) ^ 0xFF00;
  }
}

static bool DocAdjustPage(const CDocSettings &settings,int32_t &y,
                          int32_t &page_line)
{
  const int32_t len=settings.page_len;
  if (!len) {
    page_line=0;
    return false;
  }
  if (page_line<0)
    page_line=len+page_line%len;
  else if (page_line>=len) {
    page_line-=len;
    if (page_line>=len)
      page_line%=len;
  }
  if (settings.header+settings.footer>=len)
    return false;
  if (page_line<settings.header) {
    y+=settings.header-page_line;
    page_line=settings.header;
    return true;
  }
  if (page_line>=len-settings.footer) {
    y+=settings.footer+settings.header;
    page_line=settings.header;
    return true;
  }
  return false;
}

static void DocRecalcXY(CDoc &doc, const CTask &task, const CDocEntryBase &entry,
                        int64_t len, int64_t margin_right,
                        const CDocSettings &settings, int32_t &x, int32_t &y,
                        int32_t &page_line)
{
  const auto flags = entry.de_flags;
  const int64_t x0 = doc.line_start_col, y0 = doc.top_line_num;
  const auto width = task.win_width, height = task.win_height;
  const auto margin_left = settings.left_margin;
  if (flags & DOCEF_LEFT_X)
    x = flags & DOCEF_MARGIN_REL_X ? margin_left : x0;
  else if (flags & DOCEF_RIGHT_X)
    x = flags & DOCEF_MARGIN_REL_X ? margin_right - (len - 1)
                                   : width + x0 - len;
  else if (flags & DOCEF_CENTER_X)
    x = flags & DOCEF_MARGIN_REL_X
            ? ((margin_left + margin_right) >> 1) - (len >> 1)
            : (width + x0 - len) >> 1;

  auto old_y = y;
  doc.flags |= DOCF_BWD_MOVEMENT;
  if (flags & DOCEF_PAGE_REL_Y) {
    const auto line = uint32_t(entry.page_line_num);
    if (flags & DOCEF_TOP_Y)
      y = int32_t(uint32_t(y) - line);
    else if (flags & DOCEF_BOTTOM_Y)
      y = int32_t(uint32_t(y) + settings.page_len - line);
    else if (flags & DOCEF_CENTER_Y)
      y = int32_t(uint32_t(y) + (settings.page_len >> 1) - line);
  } else if (flags & DOCEF_TOP_Y)
    y = y0;
  else if (flags & DOCEF_BOTTOM_Y)
    y = height - 1 + y0;
  else if (flags & DOCEF_CENTER_Y)
    y = (height >> 1) + y0;

  if (y!=old_y) {
    page_line=int32_t(uint32_t(page_line)+uint32_t(y)-uint32_t(old_y));
    DocAdjustPage(settings,y,page_line);
  }
}

[[gnu::noinline]] static void DocRefreshTag(CDoc &doc, CDocEntryBase &entry)
{
  auto &full = reinterpret_cast<CDocEntry &>(entry);
  auto *heap = MemTaskHeap(doc.mem_task);
  Free(entry.tag);
  entry.tag = nullptr;
  if (entry.de_flags & DOCEF_TAG_CB) {
    uint64_t result;
    if (full.tag_cb &&
        CallHolyC3Checked(full.tag_cb, reinterpret_cast<uintptr_t>(&doc),
                          reinterpret_cast<uintptr_t>(&entry),
                          reinterpret_cast<uintptr_t>(doc.mem_task), &result))
      entry.tag = reinterpret_cast<char *>(result);
  } else if (full.define_str && doc.win_task) {
    if (auto *value =
            HashFind(full.define_str, doc.win_task->hash_table, HTT_DEFINE_STR))
      entry.tag = StrNew(reinterpret_cast<CHashDefineStr *>(value)->data, heap);
  }
  if (!entry.tag)
    entry.tag = StrNew("", heap);
  entry.max_col = entry.tag ? DocReadTagLen(entry.tag) : 0;
  if (doc.cur_entry == &entry && doc.cur_col >= int64_t(entry.max_col))
    doc.cur_col = entry.max_col ? entry.max_col - 1 : 0;
}

[[gnu::cold, gnu::noinline]] static int64_t DocRecalcTag(CDoc &doc, CDocEntryBase &entry,
                                              int64_t len, bool full_refresh)
{
  auto *tag = entry.tag;
  auto *full = reinterpret_cast<CDocEntry *>(&entry);
  const auto flags = entry.de_flags;
  if (flags & DOCEF_TREE) {
    if (len >= 2) {
      tag[0] = flags & DOCEF_CHECKED_COLLAPSED ? '+' : '-';
      tag[1] = ']';
    }
  } else if (flags & DOCEF_HAS_BIN) {
    if (full_refresh && len >= 2 && tag[0] == '<' &&
        static_cast<unsigned>(tag[1] - '0') <= 9) {
      char number[14];
      const uint64_t id = full->bin_num;
      StrPrintJoin(number, "<%d>", 1, &id);
      if (auto *replacement = StrNew(number, MemTaskHeap(doc.mem_task))) {
        Free(tag);
        entry.tag = tag = replacement;
        len = StrLen(replacement);
      }
    }
  } else if (entry.Type() == DOCT_CHECK_BOX && len >= 3) {
    tag[0] = '[';
    tag[1] = flags & DOCEF_CHECKED_COLLAPSED ? 'X' : ' ';
    tag[2] = ']';
  }
  if (len && entry.Type() == DOCT_SPRITE && full->bin_data && !full->bin_data->tag)
    full->bin_data->tag = StrNew(tag, MemTaskHeap(doc.mem_task));
  return len;
}

static uint32_t DocMaxCol(const CDocEntryBase &entry, uint8_t type,
                          uint32_t cols)
{
  switch (type) {
    case DOCT_CHECK_BOX:
      return 2;
    case DOCT_LST:
    case DOCT_TREE:
    case DOCT_BTTN:
    case DOCT_LINK:
    case DOCT_MENU_VAL:
    case DOCT_MACRO:
      return 1;
    default:
      return entry.de_flags & (DOCEF_TREE | DOCEF_LST) ? 1 : cols;
  }
}

static uint64_t DocCharDist(const CDoc &doc,int64_t x,int64_t y)
{
  const int64_t dx = doc.x - x, dy = doc.y - y;
  constexpr uint64_t limit = INT32_MAX;
  // Distances beyond best_d's initial value cannot win the search.
  if (uint64_t(dx) + limit > 2 * limit || uint64_t(dy) + limit > 2 * limit)
    return UINT64_MAX;
  const auto cells = dx * dx + dy * dy;
  return cells <= INT64_MAX / 64 ? uint64_t(cells) * 64 : UINT64_MAX;
}

[[gnu::noinline]] static CDocEntryBase *DocAddCursor(CDoc &doc, CDocEntryBase &entry,
                                                   int64_t &len)
{
  const bool after = entry.Type() == DOCT_TEXT && doc.cur_col >= len;
  if (entry.Type() == DOCT_TEXT && 0 < doc.cur_col && doc.cur_col < len &&
      !(entry.de_flags & ~DOCG_PLAIN_ENTRY) && !(entry.type & DOCG_BL_IV_UL)) {
    auto *cursor = DocSplitTag(doc, entry, doc.cur_col, DOCT_CURSOR);
    if (cursor)
      len = StrLen(entry.tag);
    return cursor;
  }
  auto *cursor = DocEntryNewBase(doc, DOCT_CURSOR | (entry.type & 0xFFFFFF00));
  if (cursor) {
    cursor->x = entry.x;
    cursor->y = entry.y;
    cursor->page_line_num = entry.page_line_num;
    cursor->settings = entry.settings;
    DocEntryInsert(*cursor, *(after ? entry.next : &entry));
  }
  return cursor;
}

[[gnu::cold, gnu::noinline]]
static void DocPruneEmptyText(CDoc &doc, CDocEntryBase &entry,
                              CDocEntryBase *&best_entry, uint32_t &best_col)
{
  constexpr auto keep_empty = DOCEF_HOLD | DOCEF_TREE | DOCEF_LST |
                              DOCEF_TAG_CB | DOCEF_DEFINE | DOCEF_AUX_STR |
                              DOCEF_HTML_LINK | DOCEF_BIN_PTR_LINK;
  if (entry.de_flags & keep_empty)
    return;
  if (doc.cur_entry == &entry || best_entry == &entry) {
    auto *next = entry.next;
    while (next != &doc.head &&
           (next->de_flags & (DOCEF_SKIP | DOCEF_FILTER_SKIP)))
      next = next->next;
    if (doc.cur_entry == &entry) {
      doc.cur_entry = next;
      doc.cur_col = next->min_col;
    }
    if (best_entry == &entry) {
      best_entry = next;
      best_col = next->min_col;
    }
  }
  DocEntryDel(doc, entry);
}

struct CDocLayoutPrefix
{
  CDocEntryBase *entry;
  int64_t entries;
  int32_t x,y,page_line;
};

[[gnu::noinline]] static CDocLayoutPrefix DocRecalcOrdinary(
    CDoc &doc, CDocSettings &settings, bool same_win,
    int64_t y_plot_top, int64_t partial_bottom)
{
  const bool full_refresh = partial_bottom < 0;
  int64_t entries=0;
  auto *entry = doc.head.next;
  auto *cursor = doc.cur_entry;
  int32_t x = 0, y = 0, page_line = 0;
  const int32_t left = settings.left_margin + settings.indent;
  const int32_t page_len = settings.page_len;
  const bool page_gaps = settings.header || settings.footer;
  const uint32_t color = uint32_t(settings.cur_text_attr) << 8;
  const uint32_t shift = ((uint32_t(settings.shifted_x) & 31) << 16) |
                        ((uint32_t(settings.shifted_y) & 31) << 21);
  while (entry != &doc.head && entry != cursor) {
    // Leave drawing and the partial stopping entry to the general loop.
    if (y >= y_plot_top || (!full_refresh && entry->y > partial_bottom))
      break;
    auto *next = entry->next;
    if (!same_win && next->Type() == DOCT_SOFT_NEW_LINE)
      break;
    int64_t len=0;
    if (entry->Type() == DOCT_TEXT) {
      const auto *tag=entry->tag;
      if (entry->de_flags != DOCEF_TAG || !tag || entry->type == next->type)
        break;
      len=DocReadTagLen(tag);
      if (!len)
        break;
    } else if (entry->Type() != DOCT_NEW_LINE || entry->de_flags)
      break;
    if (full_refresh) {
      ++entries;
      entry->x = x;
      entry->y = y;
      entry->page_line_num = page_line;
      entry->max_col = len;
      if (x < doc.min_x)
        doc.min_x = x;
    }
    entry->type = (entry->type & ~0xFF00u) | color;
    settings.final_u32_attr = (entry->type & 0xFFFFFF00u) | shift;
#if defined(__GNUC__) && !defined(__clang__)
    // GCC uses REP MOVSD for the aggregate assignment.
    static_assert(sizeof(settings) == 3 * sizeof(uint64_t));
    auto *dst = reinterpret_cast<uint8_t *>(&entry->settings);
    auto *src = reinterpret_cast<const uint8_t *>(&settings);
    __builtin_memcpy(dst,src,8);
    __builtin_memcpy(dst+8,src+8,8);
    __builtin_memcpy(dst+16,src+16,8);
#else
    entry->settings = settings;
#endif
    if (!len) {
      x = left;
      y++;
      page_line++;
      if (page_gaps)
        DocAdjustPage(settings,y,page_line);
      else if (page_line >= page_len)
        page_line = 0;
    } else
      x += len;
    if (full_refresh && x > doc.max_x)
      doc.max_x = x;
    entry = next;
  }
  if (entries) {
    // The prefix starts at row zero and only advances.
    doc.min_y=0;
    doc.max_y=y;
  }
  return {entry,entries,x,y,page_line};
}

bool DocRecalc(CDoc &doc, uint64_t recalc_flags)
{
  if (__atomic_load_n(&doc.doc_signature, __ATOMIC_ACQUIRE) != DOC_SIGNATURE_VAL)
    return false;
  const auto cur_time = tSCpp();
  const auto mode = recalc_flags & RECALCG_MASK;
  const bool screen = mode == RECALCt_TO_SCRN;
  bool find_cursor = mode == RECALCt_FIND_CURSOR;
  bool ready;
  CDocLock lock(doc,screen,ready);
  if (!ready || __atomic_load_n(&doc.doc_signature, __ATOMIC_ACQUIRE) != DOC_SIGNATURE_VAL)
    return false;
  auto *task = doc.win_task;
  if (screen && (!gr.text_base || !task))
    return false;
  bool full_refresh = true;
  if (screen) {
    auto fps_10 =
        F64ToI64(F64DivBits(winmgr.fps, std::bit_cast<uint64_t>(10.0)), 0x0C00);
    uint64_t updates_cnt = doc.updates_cnt;
    doc.updates_cnt = updates_cnt + 1;
    full_refresh = updates_cnt % (fps_10 + 1) == 0 ||
                   (doc.flags & (DOCF_DO_FULL_REFRESH | DOCF_BWD_MOVEMENT));
  }
  const bool border_doc = doc.flags & DOCF_BORDER_DOC;
  const bool has_cursor = !border_doc && (recalc_flags & RECALCF_HAS_CURSOR);
  const bool scroll_bars = has_cursor && !(doc.flags & DOCF_NO_SCROLL_BARS);
  if (full_refresh && has_cursor && task &&
      ((task->horz_scroll.flags | task->vert_scroll.flags) & WSSF_SET_TO_POS)) {
    if (scroll_bars && (task->horz_scroll.flags & WSSF_SET_TO_POS)) {
      doc.line_start_col = task->horz_scroll.pos;
      task->horz_scroll.flags &= ~WSSF_SET_TO_POS;
    }
    if (scroll_bars && (task->vert_scroll.flags & WSSF_SET_TO_POS)) {
      doc.top_line_num = task->vert_scroll.pos;
      task->vert_scroll.flags &= ~WSSF_SET_TO_POS;
    }
    doc.x = doc.line_start_col + task->win_width / 2;
    doc.y = doc.top_line_num + task->win_height / 2;
    find_cursor = true;
  }
  if (screen) {
    if (full_refresh)
      doc.flags &= ~DOCF_HAS_SONG;
    if (border_doc)
      doc.line_start_col = doc.top_line_num = 0;
    doc.settings_head.cur_text_attr = doc.settings_head.dft_text_attr =
        border_doc ? task->border_attr : task->text_attr;
    if (!border_doc && !(task->display_flags & DISPLAYF_NO_BORDER))
      DocBorderLstDraw(doc);
  }
  const int64_t x0 = doc.line_start_col, y0 = doc.top_line_num;
  const int64_t y_plot_top =
      y0 - (screen && !border_doc ? task->scroll_y / FONT_HEIGHT : 0);
  const int64_t y_plot_bottom = screen ? y_plot_top + task->win_height - 1 : 0;
  CDC *sprite_dc = nullptr;
  int32_t *depth_buf = nullptr;
  auto &head = doc.head;
  auto *best_entry = &head;
  CDocEntryBase *clear_entry = nullptr;
  CDocEntryBase *added_cursor = nullptr;
  uint32_t best_col = 0;
  uint64_t best_d = INT64_MAX;
  CDocSettings settings;
  MemCpy(&settings, &doc.settings_head, sizeof(settings));
  uint8_t cur_u8_attr = settings.cur_text_attr;
  int32_t x = 0, y = 0, page_line = 0;
  const auto adjust_page=[&] {
    const auto left=settings.left_margin+settings.indent;
    if (DocAdjustPage(settings,y,page_line) || x<left)
      x=left;
  };
  int64_t cursor_y=INT64_MIN;
  int64_t num_entries = 0;
  bool more = false;
  int64_t left_margin = 0;
  int64_t right_margin = task ? task->win_width - 1 : 0;
  const int64_t win_left = task ? task->win_left : 0;
  const int64_t win_right = task ? task->win_right : 0;
  const int64_t win_top = task ? task->win_top : 0;
  const int64_t win_bottom = task ? task->win_bottom : 0;
  const bool same_win = task && doc.old_win_left == win_left &&
                        doc.old_win_right == win_right &&
                        doc.old_win_top == win_top &&
                        doc.old_win_bottom == win_bottom &&
                        doc.old_cur_entry == doc.cur_entry &&
                        doc.old_cur_col == doc.cur_col;
  constexpr auto layout_flags = DOCG_BL_IV_UL | DOCEF_WORD_WRAP | DOCEF_HIGHLIGHT;
  auto *entry = head.next;
  entry->de_flags &= ~layout_flags;
  doc.flags &= ~(DOCF_BWD_MOVEMENT | DOCF_WORD_WRAP | DOCG_BL_IV_UL);
  const auto source=DocSourceMode(doc.filename.name);
  if (source!=DocSource::Default ||
      (!(doc.flags & DOCG_PLAIN) && FilesFindMatch(doc.filename.name, FILEMASK_SRC)))
    doc.flags |= DOCF_HIGHLIGHT;
  else
    doc.flags &= ~DOCF_HIGHLIGHT;
  if (full_refresh) {
    doc.min_x = doc.min_y = INT32_MAX;
    doc.max_x = doc.max_y = INT32_MIN;
  }
  constexpr auto skip_flags = DOCEF_SKIP | DOCEF_FILTER_SKIP;
  const bool offscreen = screen && !find_cursor && y_plot_top > 0 &&
                         y_plot_bottom >= y_plot_top;
  if (!(doc.flags & layout_flags) && (recalc_flags == RECALCt_NORMAL || offscreen)) {
    const auto prefix=DocRecalcOrdinary(doc,settings,same_win,
                                       offscreen ? y_plot_top : INT64_MAX,
                                       full_refresh ? -1 : y_plot_bottom);
    entry=prefix.entry;
    num_entries=prefix.entries;
    x=prefix.x;
    y=prefix.y;
    page_line=prefix.page_line;
  }
  for (; entry != &head;) {
    if (entry->de_flags & skip_flags) {
      if (!num_entries)
        ++num_entries;
      if (doc.cur_entry == entry) {
        doc.cur_entry = entry->next;
        doc.cur_col = doc.cur_entry->min_col;
      }
      if (full_refresh) {
        entry->x = x;
        entry->y = y;
        entry->page_line_num = page_line;
        MemCpy(&entry->settings, &settings, sizeof(settings));
        entry->type = (entry->type & ~0xFF00u) | (uint32_t(cur_u8_attr) << 8);
        entry->de_flags = (entry->de_flags & ~layout_flags) | (doc.flags & layout_flags);
      }
      entry = entry->next;
      continue;
    }
    if (entry->Type() == DOCT_CURSOR) {
      ++num_entries;
      if (full_refresh) {
        if (x < doc.min_x)
          doc.min_x = x;
        if (x > doc.max_x)
          doc.max_x = x;
        if (y < doc.min_y)
          doc.min_y = y;
        if (y > doc.max_y)
          doc.max_y = y;
      }
      if (!find_cursor && !(doc.flags & DOCF_NO_CURSOR)) {
        doc.cur_entry = entry->next;
        doc.cur_col = doc.cur_entry->min_col;
      }
      auto *next = entry->next;
      if (full_refresh && entry != added_cursor)
        DocEntryDel(doc, *entry);
      else if (entry->y > y_plot_bottom)
        break;
      entry = next;
      continue;
    }
    auto type = entry->Type();
    // Publish the inherited settings before a callback or word-wrap split.
    static_assert(sizeof(settings) == 3 * sizeof(uint64_t));
    auto *dst = &entry->settings;
    auto *src = &settings;
    size_t qwords = sizeof(settings) / sizeof(uint64_t);
    asm volatile("rep movsq"
                 : "=m"(entry->settings), "+D"(dst), "+S"(src), "+c"(qwords)
                 : "m"(settings));
    if ((entry->de_flags & (DOCEF_TAG_CB | DOCEF_DEFINE)) &&
        !(entry->de_flags & (DOCEF_LST | DOCEF_SKIP | DOCEF_FILTER_SKIP))) {
      DocRefreshTag(doc, *entry);
      settings = entry->settings;
      type = entry->Type();
    }
    auto tag_len = DocTagLength(*entry);
    if (full_refresh &&
        ((type == DOCT_TEXT && entry->type == entry->next->type) ||
         (!same_win && entry->next->Type() == DOCT_SOFT_NEW_LINE)))
      tag_len = DocWordWrapDel(
          doc, *entry, tag_len,
          int64_t(2 * (uint64_t(right_margin) - left_margin + 1)), same_win,
          best_entry, best_col);
    if ((entry->de_flags & DOCEF_REFRESH_DATA) &&
        (type == DOCT_DATA || type == DOCT_CHECK_BOX ||
         (entry->de_flags & DOCEF_LST))) {
      DocDataFmt(doc, *reinterpret_cast<CDocEntry *>(entry));
      tag_len = DocTagLength(*entry);
    }
    const bool scrolling_x =
        (entry->de_flags & (DOCEF_SCROLLING_X | DOCEF_TAG)) ==
        (DOCEF_SCROLLING_X | DOCEF_TAG);
    int64_t len = scrolling_x
                      ? reinterpret_cast<const CDocEntry *>(entry)->scroll_len
                      : tag_len;
    constexpr auto position = DOCEF_LEFT_X | DOCEF_CENTER_X | DOCEF_RIGHT_X |
                              DOCEF_TOP_Y | DOCEF_CENTER_Y | DOCEF_BOTTOM_Y;
    if (task && (entry->de_flags & position))
      DocRecalcXY(doc, *task, *entry, len, right_margin, settings, x,
                  y, page_line);
    if (full_refresh && task && len > 0 && (doc.flags & DOCF_WORD_WRAP)) {
      if (auto *newline = DocWordWrapAdd(doc, *entry, len, right_margin, x,
                                         settings.left_margin)) {
        entry = newline;
        entry->settings = settings;
        type = DOCT_SOFT_NEW_LINE;
        len = tag_len = 0;
      }
    }
    auto *full = reinterpret_cast<CDocEntry *>(entry);
    ++num_entries;
    entry->de_flags = (entry->de_flags & ~layout_flags) | (doc.flags & layout_flags);
    if (full_refresh) {
      entry->x = x;
      entry->y = y;
      entry->page_line_num = page_line;
      if (x < doc.min_x)
        doc.min_x = x;
      if (y < doc.min_y)
        doc.min_y = y;
    }
    uint32_t color = uint32_t(DocColor(*entry, cur_u8_attr)) << 8;
    entry->type = (entry->type & ~0xFF00u) | color;
    auto attr =
        (entry->type & 0xFFFFFF00u) | (uint32_t(doc.flags) & DOCG_BL_IV_UL) |
        ((uint32_t(settings.shifted_x) & 31) << 16) |
        ((uint32_t(settings.shifted_y) & 31) << 21);
    const bool newline = type == DOCT_NEW_LINE || type == DOCT_SOFT_NEW_LINE;
    const bool draw_entry = screen && !(entry->de_flags & DOCEF_DONT_DRAW);
    const bool find_entry =
        find_cursor && !(entry->de_flags & DOCEF_NO_CLICK_ON) &&
        (!(doc.flags & DOCF_FORM) || DocFormEntry(*entry));
    const bool sprite = type == DOCT_SPRITE;
    const bool border = task && (entry->de_flags & DOCEF_BORDER_PLOT) &&
                        !(task->display_flags & DISPLAYF_NO_BORDER);
    const bool at_cursor = doc.cur_entry == entry;
    if (at_cursor && type != DOCT_TEXT && !(doc.flags & DOCF_DONT_HIGHLIGHT_CURSOR))
      attr ^= 0xFF00;
    entry->settings.final_u32_attr = settings.final_u32_attr = attr;
    if (at_cursor) {
      cursor_y=entry->y;
      if ((recalc_flags & RECALCF_ADD_CURSOR) && !added_cursor)
        added_cursor = DocAddCursor(doc, *entry, len);
    }
    if (tag_len && (entry->de_flags & (DOCEF_TREE | DOCEF_HAS_BIN) ||
                    type == DOCT_CHECK_BOX || sprite)) {
      tag_len = DocRecalcTag(doc, *entry, scrolling_x ? tag_len : len, full_refresh);
      if (!scrolling_x)
        len = tag_len;
    }
    uint32_t *hl = nullptr;
    if (type == DOCT_TEXT && len && !border && !scrolling_x &&
        (entry->de_flags & DOCEF_HIGHLIGHT)) {
      hl = source==DocSource::Default ? DocHighlight(*entry, entry->tag, len, attr)
          : DocSourceHighlight(source,entry->settings,entry->tag,len,attr);
      settings.state = entry->settings.state;
      settings.comment_depth = entry->settings.comment_depth;
      settings.paren_depth = entry->settings.paren_depth;
      settings.brace_depth = entry->settings.brace_depth;
    }
    uint64_t sprite_dist = INT64_MAX;
    if (sprite && full->bin_data && task && gr.dc2 &&
        (draw_entry || find_entry) && (SYS_RUN_LEVEL & RLF_VGA)) {
      if (!sprite_dc) {
        sprite_dc = DCAliasCpp(gr.dc2, task);
        if (sprite_dc)
          sprite_dc->depth_buf = nullptr;
      }
      if (sprite_dc) {
        DCRstCpp(sprite_dc);
        sprite_dc->flags &= ~(DCF_DONT_DRAW | DCF_LOCATE_NEAREST);
        if (!draw_entry)
          sprite_dc->flags |= DCF_DONT_DRAW;
        if (find_entry)
          sprite_dc->flags |= DCF_LOCATE_NEAREST;
        sprite_dc->cur_x =
            (doc.x - x0) * 8 + task->pix_left + (border_doc ? 0 : task->scroll_x);
        sprite_dc->cur_y =
            (doc.y - y0) * 8 + task->pix_top + (border_doc ? 0 : task->scroll_y);
        sprite_dc->cur_z = 0;
        sprite_dc->color.c0.color =
            ((attr >> 12) & 15) ^ (task->text_attr >> 4);
        sprite_dc->bkcolor = sprite_dc->color;
        auto sprite_x = x - x0;
        if (entry->de_flags & DOCEF_TAG) {
          if (!(entry->de_flags & DOCEF_FROM_START))
            sprite_x += len;
          else if (find_cursor && !draw_entry && !border)
            // DocRecalc.HC subtracts the exhausted tag counter, which is -1.
            sprite_x += int64_t(len) + 1;
        }
        auto xx = sprite_x * 8, yy = (y - y0) * 8;
        auto *elems = full->bin_data->data;
        size_t size = full->bin_data->size;
        auto types = SpriteTypeMask(elems, size);
        if (types & (1U << SPT_TYPES_NUM)) {
          elems = gr.empty_sprite;
          size = SpriteSize(elems, INT64_MAX);
          types = SpriteTypeMask(elems, size);
        }
        if (types & ((1U << SPT_MESH) | (1U << SPT_SHIFTABLE_MESH))) {
          if (!depth_buf)
            depth_buf = DCDepthBufAllocCpp(sprite_dc);
          else
            sprite_dc->depth_buf = depth_buf;
          Mat4x4RotZCpp(sprite_dc->r,
                        F64MulBits(cur_time, std::bit_cast<uint64_t>(3.1)));
          Mat4x4RotYCpp(sprite_dc->r,
                        F64MulBits(cur_time, std::bit_cast<uint64_t>(1.9)));
          Mat4x4RotXCpp(sprite_dc->r, cur_time);
          sprite_dc->flags |= DCF_TRANSFORMATION;
          sprite_dc->x = xx;
          sprite_dc->y = yy;
          sprite_dc->z = GR_Z_ALL;
          xx = yy = 0;
        }
        if (Sprite3(*sprite_dc, xx, yy, 0, elems, size) && find_entry)
          sprite_dist = sprite_dc->nearest_dist;
        sprite_dc->depth_buf = nullptr;
      }
    }
    if (find_entry && ((entry->de_flags & DOCEF_TAG) || newline ||
                       type == DOCT_TAB || sprite)) {
      int64_t width = type == DOCT_TAB ? 8 - (x & 7) : len;
      // The screen pass draws visible entries as a range. Its cursor search
      // sees their starting cell, while the explicit find pass sees each cell.
      int64_t text_col = draw_entry || scrolling_x ? 0 : int64_t(doc.x) - x;
      if (text_col < 0)
        text_col = 0;
      if (text_col >= width)
        text_col = width ? width - 1 : 0;
      if (text_col < int64_t(entry->min_col))
        text_col = entry->min_col;
      auto distance = DocCharDist(doc,x + text_col,y);
      if (sprite && sprite_dist <= distance)
        distance = sprite_dist;
      if (distance <= best_d) {
        best_entry = entry;
        best_d = distance;
        best_col =
            type == DOCT_TEXT || type == DOCT_DATA ? text_col : entry->min_col;
      }
    }
    if (draw_entry) {
      const auto col = x - x0, row = y - y0;
      const bool visible_row = y_plot_top <= y && y <= y_plot_bottom;
      if (newline) {
        if (visible_row)
          TextLenAttrCpp(task, col, row, task->win_width - col,
                         uint32_t(cur_u8_attr) << 8);
      } else if (type == DOCT_TAB) {
        auto count = 8 - (x & 7);
        if (border) {
          for (int64_t i = 0; i < count; ++i)
            TextCharCpp(task, true, col + i, row, attr | ' ');
        } else if (visible_row)
          TextLenStrCpp(task, col, row, count, attr, "        ");
      } else if (len && (entry->de_flags & DOCEF_TAG)) {
        if (scrolling_x) {
          if (tag_len && len > 0) {
            auto pixels =
                F64MulBits(cur_time, F64FromI64(FONT_WIDTH * DOC_SCROLL_SPEED));
            const auto span = tag_len * FONT_WIDTH;
            auto i = F64ToI64(pixels, 0x0C00) % span;
            if (i < 0)
              i += span;
            auto scroll_attr =
                (attr & 0xFFE0FF00) |
                (uint32_t((FONT_WIDTH - 1 - i) & (FONT_WIDTH - 1)) << 16);
            const auto *ch_ptr = entry->tag + i / FONT_WIDTH;
            const auto *end = entry->tag + tag_len;
            for (int64_t k = 0; k < len; k++) {
              auto ch = uint8_t(*ch_ptr++);
              if (ch_ptr == end)
                ch_ptr = entry->tag;
              if (!(char_bmp_displayable[ch / 32] & (uint32_t{1} << (ch & 31))))
                ch = '.';
              TextCharCpp(task, border, col + k, row, scroll_attr | ch);
            }
          }
        } else if (border) {
          for (int64_t i = 0; i < len; ++i)
            TextCharCpp(task, true, col + i, row,
                        attr | static_cast<uint8_t>(entry->tag[i]));
        } else if (y > y_plot_bottom)
          more = true;
        else if (y >= y_plot_top) {
          if (hl)
            TextLenAttrStrCpp(task, col, row, len, hl);
          else
            TextLenStrCpp(task, col, row, len, attr, entry->tag);
        }
      }
      if (len && (entry->de_flags & DOCEF_HAS_BORDER))
        TextBorderCpp(task, col, col + len - 1, row, row,
                      static_cast<uint8_t>(attr >> 8),
                      (entry->de_flags & DOCEF_SOLID_BORDER) != 0);
    }
    if (hl)
      Free(hl);
    uint32_t cols = len;
    if (newline) {
      if ((entry->de_flags & DOCEF_HIGHLIGHT) && settings.state == DOCSS_CPP_Z_COMMENT)
        entry->settings.state = settings.state = DOCSS_NORMAL;
      x = settings.left_margin + settings.indent;
      y++;
      page_line++;
      adjust_page();
    } else if (type == DOCT_HEX_ED) {
      const auto hex=DocRecalcHexCpp(&doc,full,x,y,attr,draw_entry,find_entry);
      if (find_entry && hex.rows && hex.distance<=best_d) {
        best_entry=entry;
        best_col=hex.col;
        best_d=hex.distance;
      }
      y+=hex.rows;
      if (full_refresh && hex.rows) {
        const auto hex_cols = uint64_t(cols) + uint64_t(full->len) * 3;
        cols = hex_cols > UINT32_MAX ? UINT32_MAX : hex_cols;
      }
    } else if (type == DOCT_PAGE_BREAK) {
      doc.flags |= DOCF_BWD_MOVEMENT;
      x = settings.left_margin + settings.indent;
      y += settings.page_len - page_line;
      page_line = 0;
      adjust_page();
    } else if (type == DOCT_TAB) {
      x = (x + 8) & ~7;
    } else if (type == DOCT_PMT) {
      cur_u8_attr = (cur_u8_attr & 0xF0) | GREEN;
      if (y==cursor_y) {
        doc.cur_entry=entry->next;
        doc.cur_col=doc.cur_entry->min_col;
      }
    } else if (type == DOCT_CLEAR &&
               !(entry->de_flags & (DOCEF_SKIP | DOCEF_FILTER_SKIP))) {
      clear_entry = entry;
    } else if (type == DOCT_PAGE_LEN) {
      const auto height=entry->de_flags&DOCEF_WIN_REL && task ? task->win_height : 0;
      if (full->attr>-height && full->attr<=UINT16_MAX-height)
        entry->settings.page_len=settings.page_len=full->attr+height;
      adjust_page();
    } else if (type == DOCT_LEFT_MARGIN) {
      left_margin = full->attr;
      entry->settings.left_margin = settings.left_margin = left_margin;
      x = settings.left_margin + settings.indent;
      adjust_page();
    } else if (type == DOCT_RIGHT_MARGIN) {
      right_margin=entry->de_flags&DOCEF_WIN_REL && task
          ? int64_t(uint64_t(task->win_width-1)-uint64_t(full->attr)) : full->attr;
      entry->settings.right_margin = settings.right_margin = right_margin;
      adjust_page();
    } else if (type == DOCT_HEADER) {
      entry->settings.header=settings.header=full->attr;
      adjust_page();
    } else if (type == DOCT_FOOTER) {
      entry->settings.footer=settings.footer=full->attr;
      adjust_page();
    } else if (type == DOCT_INDENT) {
      entry->settings.indent = settings.indent =
          full->attr + ((entry->de_flags & DOCEF_LEFT_X) ? 0 : settings.indent);
      x = settings.left_margin + settings.indent;
      adjust_page();
    } else if (type >= DOCT_FOREGROUND && type <= DOCT_DFT_BACKGROUND) {
      cur_u8_attr=DocSetColor(settings,cur_u8_attr,full->attr,type);
      entry->settings.cur_text_attr=settings.cur_text_attr;
      entry->settings.dft_text_attr=settings.dft_text_attr;
    } else if (type == DOCT_WORD_WRAP) {
      if (full->attr)
        doc.flags |= DOCF_WORD_WRAP;
      else
        doc.flags &= ~DOCF_WORD_WRAP;
    } else if (type == DOCT_HIGHLIGHT) {
      if (full->attr)
        doc.flags |= DOCF_HIGHLIGHT;
      else
        doc.flags &= ~DOCF_HIGHLIGHT;
    } else if (type >= DOCT_BLINK && type <= DOCT_UNDERLINE) {
      constexpr uint32_t masks[]{ATTRF_BLINK, ATTRF_INVERT, ATTRF_UNDERLINE};
      const uint64_t mask = masks[type - DOCT_BLINK];
      if (full->attr)
        doc.flags |= mask;
      else
        doc.flags &= ~mask;
    } else if (type == DOCT_CURSOR_MOVEMENT) {
      doc.flags |= DOCF_BWD_MOVEMENT;
      x=int32_t(uint32_t(x)+uint32_t(full->attr));
      if (entry->de_flags&DOCEF_PAGE_REL_Y) {
        auto line=page_line;
        if (entry->de_flags&DOCEF_TOP_Y)
          line=0;
        else if (entry->de_flags&DOCEF_BOTTOM_Y)
          line=settings.page_len-1;
        else if (entry->de_flags&DOCEF_CENTER_Y)
          line=settings.page_len>>1;
        y+=line-page_line;
        page_line=line;
      }
      y=int32_t(uint32_t(y)+uint32_t(full->right_exp));
      page_line=int32_t(uint32_t(page_line)+uint32_t(full->right_exp));
      adjust_page();
    } else if (type == DOCT_SONG) {
      if (screen && sys_focus_task == task &&
          !(entry->de_flags & DOCEF_DONT_DRAW) && full->aux_str &&
          (!music.cur_song ||
           StrCmpCpp(reinterpret_cast<const uint8_t *>(music.cur_song),
                     reinterpret_cast<const uint8_t *>(full->aux_str)))) {
        if (auto *song = StrNew(full->aux_str, adam_task->data_heap)) {
          Free(music.cur_song);
          MusicSettingsRstCpp();
          music.cur_song = song;
        }
      }
      doc.flags |= DOCF_HAS_SONG;
      x += len;
    } else if (type == DOCT_SHIFTED_X) {
      entry->settings.shifted_x = settings.shifted_x = full->attr;
    } else if (type == DOCT_SHIFTED_Y) {
      entry->settings.shifted_y = settings.shifted_y = full->attr;
    } else {
      if (!scrolling_x || (tag_len && len > 0))
        x += len;
      if (type==DOCT_HTML_CODE && (recalc_flags&RECALCF_TO_HTML) &&
          (entry->de_flags&DOCEF_TAG))
        x-=tag_len;
    }
    if (full_refresh) {
      entry->max_col = DocMaxCol(*entry, type, cols);
      if (x > doc.max_x)
        doc.max_x = x;
      if (y > doc.max_y)
        doc.max_y = y;
      if (entry->de_flags & DOCEF_TREE) {
        auto *child = entry->next;
        while (child != &head && child->Type() != DOCT_INDENT &&
               !(child->de_flags & DOCEF_TREE))
          child = child->next;
        if (child != &head && child->Type() == DOCT_INDENT) {
          int64_t level = settings.indent;
          do {
            if (entry->de_flags & DOCEF_CHECKED_COLLAPSED)
              child->de_flags |= DOCEF_SKIP;
            else
              child->de_flags &= ~DOCEF_SKIP;
            if (child->Type() == DOCT_INDENT) {
              auto &indent = *reinterpret_cast<CDocEntry *>(child);
              level = child->de_flags & DOCEF_LEFT_X ? indent.attr : level + indent.attr;
            }
            child = child->next;
          } while (child != &head && level > settings.indent);
        }
      }
      if (type == DOCT_TEXT && !len) {
        auto *next = entry->next;
        DocPruneEmptyText(doc, *entry, best_entry, best_col);
        entry = next;
        continue;
      }
    } else if (entry->y > y_plot_bottom)
      break;
    entry = entry->next;
  }
  if (task && (doc.flags & DOCF_HAS_SONG))
    __atomic_fetch_or(&task->task_flags, TASKF_HAS_SONG, __ATOMIC_RELAXED);
  if (sprite_dc)
    DCDelCpp(sprite_dc);
  Free(depth_buf);
  if (full_refresh) {
    if (clear_entry) {
      DocDelToEntry(doc, clear_entry,
                    (clear_entry->de_flags & DOCEF_HOLD) != 0);
      return DocRecalc(doc, recalc_flags);
    }
    if (doc.min_x > doc.max_x)
      doc.min_x = doc.max_x = 0;
    if (doc.min_y > doc.max_y)
      doc.min_y = doc.max_y = 0;
    head.x = x;
    head.y = y;
    head.page_line_num = page_line;
    MemCpy(&head.settings, &settings, sizeof(settings));
    head.type = (head.type & ~0xFF00u) | (uint32_t(cur_u8_attr) << 8);
    if (find_cursor && !(head.de_flags & DOCEF_NO_CLICK_ON)) {
      const auto distance = DocCharDist(doc,x,y);
      if (distance < best_d) {
        best_entry = &head;
        best_d = distance;
        best_col = 0;
      }
    }
    if (doc.cur_entry == &head && (recalc_flags & RECALCF_ADD_CURSOR)) {
      // Visiting a cursor inserted after the final tag moves the caret to the head.
      int64_t len = 0;
      DocAddCursor(doc, head, len);
    }
    if (task && (doc.flags & DOCF_SIZE_MIN)) {
      const int64_t border = !(task->display_flags & DISPLAYF_NO_BORDER);
      const int64_t left = win_left < border ? border : win_left;
      const int64_t top = win_top < border ? border : win_top;
      const int64_t right = left + doc.max_x - doc.min_x;
      const int64_t bottom = top + doc.max_y - doc.min_y;
      const int64_t max_right = TEXT_COLS - 1 - border;
      const int64_t max_bottom = GrTextRows() - 1 - border;
      WinHorzCpp(left, right < max_right ? right : max_right, task);
      WinVertCpp(top, bottom < max_bottom ? bottom : max_bottom, task);
    }
    if (find_cursor) {
      doc.cur_entry = best_entry;
      doc.cur_col = best_col;
      doc.best_d = best_d < 8 ? 0 : best_d;
    }
    if (doc.cur_entry->Type()==DOCT_HEX_ED)
      DocHexXYCpp(&doc);
    else {
      doc.x=doc.cur_entry->x+doc.cur_col;
      doc.y=doc.cur_entry->y;
    }
    doc.line = int64_t(doc.y) + 1;
    doc.col = int64_t(doc.x) + 1;
    if (has_cursor && task)
      DocRecalcCursor(doc, *task, screen);
    if (task) {
      doc.old_win_left = win_left;
      doc.old_win_right = win_right;
      doc.old_win_top = win_top;
      doc.old_win_bottom = win_bottom;
      doc.old_cur_entry = doc.cur_entry;
      doc.old_cur_col = doc.cur_col;
    }
  }
  doc.page_line_num=page_line;
  if (screen && has_cursor) {
    DocScreenCursor(doc, *task);
    if (full_refresh) {
      if (more)
        __atomic_fetch_or(&doc.flags, DOCF_MORE, __ATOMIC_RELAXED);
      else
        __atomic_fetch_and(&doc.flags, ~DOCF_MORE, __ATOMIC_RELAXED);
    }
    if (full_refresh && scroll_bars) {
      auto range = [](CWinScroll &s, int64_t min, int64_t max, int64_t pos) {
        if (!(s.flags & WSSF_SET_TO_POS)) {
          s.min = min;
          s.max = max < min ? min : max;
          s.pos = pos;
        }
      };
      range(task->horz_scroll, doc.min_x, doc.max_x - task->win_width + 1,
            doc.line_start_col);
      range(task->vert_scroll, doc.min_y, doc.max_y - task->win_height + 1,
            doc.top_line_num);
    }
  }
  if (full_refresh) {
    const auto excess = int64_t(uint64_t(num_entries) - uint64_t(doc.max_entries));
    if (excess > 1024 && DocDelToNum(doc, excess))
      return DocRecalc(doc, recalc_flags);
  }
  return true;
}

extern "C" uint64_t DocRecalcCpp(CDoc *doc, uint64_t recalc_flags)
{
  return doc && DocRecalc(*doc, recalc_flags);
}
