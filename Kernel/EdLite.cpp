#include "KernelB.hpp"
#include "../Adam/DolDoc/DolDoc.hpp"

struct CLine
{
  CLine *next, *last;
  char *line;
};

static_assert(sizeof(CLine) == 24 && offsetof(CLine, line) == 16);

static void EdLiteUpdate(CLine &head, CLine *cur_line, int64_t cur_col,
                         int64_t line_start_col)
{
  auto *tmpl = cur_line;
  int64_t cursor_col = 0, cursor_row = -1;
  bool done_eof = false;
  text.raw_col = 0;
  for (int64_t i = 0; i < text.rows / 2 && tmpl->last != &head; i++)
    tmpl = tmpl->last;
  for (int64_t i = 0; i < text.rows; i++) {
    if (cursor_row < 0 && tmpl == cur_line) {
      for (int64_t j = 0; j < cur_col; j++)
        cursor_col = tmpl->line[j] == '\t' ? (cursor_col + 8) & ~7 : cursor_col + 1;
      cursor_row = i;
    }
    if (tmpl != &head) {
      int64_t k = 0, j = 0;
      for (auto *st = reinterpret_cast<const uint8_t *>(tmpl->line); *st; st++) {
        const auto k2 = *st == '\t' ? (k + 8) & ~7 : k + 1;
        if (line_start_col <= k && k < line_start_col + text.cols) {
          RawPutChar(*st);
          j = k2 - line_start_col;
        }
        k = k2;
      }
      if (j < text.cols)
        RawPutChar('\n');
      tmpl = tmpl->next;
    } else {
      if (!done_eof) {
        for (auto *st = "<EOF>"; *st; st++)
          RawPutChar(*st);
        done_eof = true;
      }
      RawPutChar('\n');
    }
  }
  text.raw_col = text.cols * cursor_row + cursor_col - line_start_col;
  RawPutChar(0x7F);
}

static CLine *EdLiteLineNew(CLine &last, const char *src, size_t size)
{
  auto *heap = CurrentTask()->data_heap;
  auto *line = reinterpret_cast<char *>(MAlloc(size + 1, heap));
  auto *tmpl = reinterpret_cast<CLine *>(MAlloc(sizeof(CLine), heap));
  if (!line || !tmpl) {
    Free(line);
    Free(tmpl);
    return nullptr;
  }
  MemCpy(line, src, size);
  line[size] = 0;
  tmpl->line = line;
  QueIns(*tmpl, last);
  return tmpl;
}

static void EdLiteLineDel(CLine &line)
{
  QueRem(line);
  Free(line.line);
  Free(&line);
}

static bool EdLiteJoin(CLine &line, CLine &next)
{
  const uint64_t args[]{reinterpret_cast<uintptr_t>(line.line),
                        reinterpret_cast<uintptr_t>(next.line)};
  auto *src = MStrPrintCpp("%s%s", 2, args);
  if (!src)
    return false;
  Free(line.line);
  line.line = src;
  EdLiteLineDel(next);
  return true;
}

extern "C" bool EdLiteCpp(const char *filename, int64_t num, int64_t edf_dof_flags)
{
  const auto old_raw_flags = text.raw_flags;
  const bool old_raw = RawCpp(true), old_debug = DbgModeCpp(true),
             old_single = SingleUserCpp(true);
  if (!filename)
    filename = blkdev.tmp_filename;
  size_t size = 0;
  auto *buf = FileReadCpp(filename, &size, nullptr);

  const auto rflags = GetRFlags();
  asm volatile("cli" : : : "memory");
  text.raw_flags = (text.raw_flags & ~RWF_SCROLL) | RWF_SHOW_DOLLAR;
  kbd.scan_code = 0;

  char empty[] = "";
  CLine head{&head, &head, empty};
  uint8_t *bin_data = nullptr;
  size_t bin_size = 0;
  int64_t cnt = 0;
  bool okay = text.cols > 0 && text.rows > 0;
  if (buf) {
    auto *src = reinterpret_cast<const char *>(buf);
    while (okay && *src) {
      const auto *start = src;
      while (*src && *src != '\n' && *src != '\r')
        src++;
      auto *tmpl = EdLiteLineNew(*head.last, start, src - start);
      if (!tmpl) {
        okay = false;
        break;
      }
      auto *dst = tmpl->line;
      for (auto *p = dst; *p; p++)
        if (*p != CH_CURSOR)
          *dst++ = *p;
      *dst = 0;
      cnt++;
      if (*src) {
        const char ch = *src++;
        while ((ch == '\r' && *src == '\n') || *src == CH_CURSOR)
          src++;
      }
    }
    const size_t offset = reinterpret_cast<const uint8_t *>(src) - buf;
    if (offset < size && size - offset > 1) {
      bin_size = size - offset;
      bin_data = MAlloc(bin_size, CurrentTask()->data_heap);
      if (bin_data)
        MemCpy(bin_data, src, bin_size);
      else
        okay = false;
    }
  }

  bool res = buf && num > 0 && num - 1 <= cnt;
  Free(buf);
  auto *cur_line = num > 0 && num - 1 > cnt ? &head : head.next;
  for (int64_t i = 1; i < num && cur_line != &head; i++)
    cur_line = cur_line->next;

  int64_t cur_col = 0, line_start_col = 0, ch = 0;
  auto clamp_col = [&] {
    if (const int64_t len = StrLen(cur_line->line); cur_col > len)
      cur_col = len;
  };
  while (okay && ch != CH_SHIFT_ESC && ch != CH_ESC) {
    if (cur_line == &head)
      cur_col = 0;
    while (cur_col < line_start_col)
      line_start_col -= 8;
    while (cur_col - line_start_col >= text.cols)
      line_start_col += 8;
    EdLiteUpdate(head, cur_line, cur_col, line_start_col);
    int64_t sc;
    switch (ch = GetKeyCpp(&sc, false, true)) {
    case 0:
      switch (uint8_t(sc)) {
      case SC_CURSOR_UP:
      case SC_PAGE_UP:
        for (int64_t i = 0; i < (uint8_t(sc) == SC_PAGE_UP ? text.rows - 1 : 1); i++) {
          if (cur_line->last != &head)
            cur_line = cur_line->last;
          clamp_col();
        }
        break;
      case SC_CURSOR_DOWN:
      case SC_PAGE_DOWN:
        for (int64_t i = 0; i < (uint8_t(sc) == SC_PAGE_DOWN ? text.rows - 1 : 1); i++) {
          if (cur_line != &head)
            cur_line = cur_line->next;
          clamp_col();
        }
        break;
      case SC_CURSOR_RIGHT:
        if (++cur_col > int64_t(StrLen(cur_line->line))) {
          if (cur_line->next != &head) {
            cur_col = 0;
            cur_line = cur_line->next;
          } else
            clamp_col();
        }
        break;
      case SC_CURSOR_LEFT:
        if (cur_col)
          cur_col--;
        else if (cur_line->last != &head) {
          cur_line = cur_line->last;
          cur_col = StrLen(cur_line->line);
        }
        break;
      case SC_DELETE: {
        const auto len = StrLen(cur_line->line);
        if (cur_col < int64_t(len))
          MemCpy(cur_line->line + cur_col, cur_line->line + cur_col + 1,
                 len - cur_col);
        else if (cur_line != &head && cur_line->next != &head)
          okay = EdLiteJoin(*cur_line, *cur_line->next);
        break;
      }
      }
      break;
    case '\n':
    case '\r':
      if (auto *tmpl = EdLiteLineNew(*cur_line, cur_line->line + cur_col,
                                    StrLen(cur_line->line + cur_col))) {
        cur_line->line[cur_col] = 0;
        cur_line = tmpl;
        cur_col = 0;
      } else
        okay = false;
      break;
    case CH_BACKSPACE:
      if (cur_col) {
        MemCpy(cur_line->line + cur_col - 1, cur_line->line + cur_col,
               StrLen(cur_line->line + cur_col) + 1);
        cur_col--;
      } else if (cur_line != &head && cur_line->last != &head) {
        auto *tmpl = cur_line->last;
        cur_col = StrLen(tmpl->line);
        okay = EdLiteJoin(*tmpl, *cur_line);
        cur_line = tmpl;
      }
      break;
    case 'Y' - '@':
      if (cur_line != &head) {
        auto *tmpl = cur_line;
        cur_line = cur_line->next;
        EdLiteLineDel(*tmpl);
        cur_col = 0;
      }
      break;
    default:
      if (uint64_t(ch) < sizeof(char_bmp_printable) * 8 &&
          (char_bmp_printable[ch / 32] & (uint32_t{1} << (ch % 32)))) {
        if (cur_line == &head)
          cur_line = EdLiteLineNew(*head.last, "", 0);
        if (!cur_line) {
          okay = false;
          break;
        }
        const auto len = StrLen(cur_line->line);
        if (auto *src = reinterpret_cast<char *>(MAlloc(len + 2, CurrentTask()->data_heap))) {
          MemCpy(src, cur_line->line, cur_col);
          src[cur_col] = ch;
          MemCpy(src + cur_col + 1, cur_line->line + cur_col, len - cur_col + 1);
          Free(cur_line->line);
          cur_line->line = src;
          cur_col++;
        } else
          okay = false;
      }
    }
  }

  if (okay && ch == CH_ESC) {
    size = bin_size;
    for (auto *tmpl = head.next; tmpl != &head; tmpl = tmpl->next)
      size += StrLen(tmpl->line) + 1;
    if (auto *dst = MAlloc(size, CurrentTask()->data_heap)) {
      auto *p = dst;
      for (auto *tmpl = head.next; tmpl != &head; tmpl = tmpl->next) {
        const auto len = StrLen(tmpl->line);
        MemCpy(p, tmpl->line, len);
        p += len;
        *p++ = '\n';
      }
      if (bin_data)
        MemCpy(p, bin_data, bin_size);
      FileWriteCpp(filename, dst, size, 0, 0);
      Free(dst);
      if (edf_dof_flags & EDF_WAS_WRITE)
        res = true;
    } else
      res = false;
  } else if (!okay || (edf_dof_flags & EDF_WAS_WRITE))
    res = false;

  while (head.next != &head)
    EdLiteLineDel(*head.next);
  Free(bin_data);
  RawCpp(old_raw);
  DbgModeCpp(old_debug);
  SingleUserCpp(old_single);
  text.raw_flags = (text.raw_flags & ~RWF_SHOW_DOLLAR) |
                   (old_raw_flags & RWF_SHOW_DOLLAR);
  SetRFlags(rflags);
  return res;
}

char *ToFileLine(const char *fl_file_line, int64_t &line)
{
  auto *filename = fl_file_line ? StrNew(fl_file_line, CurrentTask()->data_heap) : nullptr;
  if (filename) {
    StrFirstRemCpp(filename, reinterpret_cast<const uint8_t *>(":"), nullptr);
    const char *st = filename;
    if (auto *comma = StrLastOccCpp(filename, reinterpret_cast<const uint8_t *>(","))) {
      *comma = 0;
      st = comma + 1;
    }
    line = Str2I64Cpp(st, 10, nullptr);
    if (st == filename)
      *filename = 0;
  }
  return filename;
}

extern "C" void ToFileLineCpp(const char *fl_file_line, char **filename,
                              int64_t *line)
{
  *line = 0;
  *filename = ToFileLine(fl_file_line ? fl_file_line : "", *line);
}

extern "C" bool EdLiteFileLine(const char *fl_file_line, int64_t edf_dof_flags)
{
  int64_t line;
  auto *filename = ToFileLine(fl_file_line, line);
  if (!filename)
    return false;
  const auto res = EdLiteCpp(filename, line, edf_dof_flags);
  Free(filename);
  return res;
}

extern "C" void FixSetCpp(const char *filename, int64_t line)
{
  uint64_t args[]{reinterpret_cast<uintptr_t>(filename), uint64_t(line)};
  auto *link = MStrPrintCpp("FL:%s,%d", 2, args);
  if (!link)
    return;
  if (CurrentTask()->data_heap != adam_task->data_heap) {
    auto *copy = StrNew(link, adam_task->data_heap);
    Free(link);
    if (!copy)
      return;
    link = copy;
  }
  CMemLock lock(sys_semas[SEMA_FIX].flags);
  Free(dbg.fix_file_line);
  dbg.fix_file_line = link;
}

extern "C" bool FixCpp(int64_t edf_dof_flags)
{
  auto *st = [&] {
    CMemLock lock(sys_semas[SEMA_FIX].flags);
    return dbg.fix_file_line ? StrNew(dbg.fix_file_line, CurrentTask()->data_heap)
                            : nullptr;
  }();
  if (!st)
    return false;
  const bool res = IsRawCpp() ? EdLiteFileLine(st, edf_dof_flags)
                              : EdCpp(st, edf_dof_flags);
  Free(st);
  return res;
}
