#include "DocSource.hpp"

constexpr size_t DOC_BIN_HEADER_BYTES =
    offsetof(CDocBin, data) - offsetof(CDocBin, num);

static void LoadBins(CDoc &doc, const uint8_t *src, size_t size)
{
  while (size >= DOC_BIN_HEADER_BYTES) {
    uint32_t bytes;
    MemCpy(&bytes, src + 8, sizeof(bytes));
    size_t available = size - DOC_BIN_HEADER_BYTES;
    if (bytes > available && bytes - available != 1)
      return;
    size_t stored = bytes < available ? bytes : available;
    auto *hc = MemTaskHeap(doc.mem_task);
    auto *bin = reinterpret_cast<CDocBin *>(CAlloc(sizeof(CDocBin), hc));
    if (!bin)
      return;
    bin->data = MAlloc(bytes, hc);
    if (!bin->data) {
      Free(bin);
      return;
    }
    MemCpy(&bin->num, src, DOC_BIN_HEADER_BYTES);
    src += DOC_BIN_HEADER_BYTES;
    MemCpy(bin->data, src, stored);
    if (stored < bytes)
      bin->data[stored] = 0; // FileRead supplies this byte after the file.
    src += stored;
    size -= DOC_BIN_HEADER_BYTES + stored;
    auto &head = doc.bin_head;
    bin->last = head.last;
    bin->next = &head;
    head.last->next = bin;
    head.last = bin;
    if (bin->num >= doc.cur_bin_num)
      doc.cur_bin_num = bin->num + 1;
  }
}

static void DocLoad(CDoc &doc, const uint8_t *src, size_t size,
                    const CDocReadContext *context)
{
  CDocLock lock(doc);
  doc.find_replace->filter_lines = 0;
  if (src) {
    size_t text = 0;
    while (text < size && src[text])
      text++;
    DocPutS(doc, reinterpret_cast<const char *>(src), text, context);
    if (text < size)
      LoadBins(doc, src + text + 1, size - text - 1);
  }
  if (!(doc.flags & DOCG_PLAIN))
    DocBinsValidate(doc);
  doc.cur_entry = doc.head.next;
  doc.cur_col = doc.cur_entry->min_col;
  doc.line_start_col = doc.top_line_num = 0;
  DocRecalc(doc);
}

extern "C" void DocLoadCpp(CDoc *doc, const uint8_t *src, int64_t size)
{
  if (doc && doc->doc_signature == DOC_SIGNATURE_VAL && size >= 0)
    DocLoad(*doc, src, size, nullptr);
}

CDoc *DocRead(const char *name, int64_t flags, const CDocReadContext *parent,
              CTask *task)
{
  auto *path = FileNameAbs(name ? name : blkdev.tmp_filename, *CurrentTask());
  for (auto *read = parent; path && read; read = read->parent)
    if (!StrCmpCpp(reinterpret_cast<uint8_t *>(path),
                   reinterpret_cast<const uint8_t *>(read->name))) {
      Free(path);
      return nullptr;
    }
  auto *doc = DocNewCpp(path, task);
  if (doc) {
    doc->flags |= flags;
    // Source dollars (including NASM $ and $$) are literal text.
    if (DocSourceMode(doc->filename.name)!=DocSource::Default)
      doc->flags |= DOCF_PLAIN_TEXT | DOCF_NO_CURSOR;
    size_t size = 0;
    auto *src = path ? FileReadCpp(path, &size, &doc->file_attr) : nullptr;
    if (src && size <= INT64_MAX) {
      if (DocSourceMode(doc->filename.name)!=DocSource::Default)
        for (size_t i=0;i<size;i++) {
          if (src[i]==13)
            doc->flags |= DOCF_CARRIAGE_RETURN;
          if (src[i]==10 || src[i]==13)
            break;
        }
      auto *dirc = DirContextNewCpp(path, false, false, false);
      if (dirc) {
        const CDocReadContext context{path, parent};
        DocLoad(*doc, src, size, &context);
        DirContextDelCpp(dirc, true);
      }
    }
    Free(src);
  }
  Free(path);
  return doc;
}

extern "C" CDoc *DocReadCpp(const char *name, int64_t flags)
{
  return DocRead(name, flags, nullptr);
}

static bool PlainEntry(const CDocEntryBase &entry)
{
  return entry.Type() == DOCT_TEXT && !(entry.de_flags & ~DOCG_PLAIN_ENTRY) &&
         !(entry.type & DOCG_BL_IV_UL);
}

static size_t SaveDoc(CDocOut &out, const CDoc &doc)
{
  const auto &head = doc.head;
  size_t page_break_extra=0;
  bool escape_dollars =
      !(doc.flags & DOCG_PLAIN) || (doc.flags & DOCF_DBL_DOLLARS);
  for (auto *entry = head.next; entry != &head; entry = entry->next) {
    if (DocDataEntry(*entry))
      continue;
    switch (entry->Type()) {
    case DOCT_CURSOR:
      out.Put(CH_CURSOR);
      break;
    case DOCT_TAB:
      out.Put('\t');
      break;
    case DOCT_NEW_LINE:
      if (doc.flags & DOCF_CARRIAGE_RETURN)
        out.Put('\r');
      out.Put('\n');
      break;
    case DOCT_SOFT_NEW_LINE:
      break;
    case DOCT_TEXT:
      if (PlainEntry(*entry)) {
        auto *src=entry->tag;
        if (!escape_dollars) {
          out.Put(src);
        } else if (src) {
          auto *start=src;
          for (;*src;src++)
            if (*src=='$') {
              out.Put(start,src-start+1);
              out.Put('$');
              start=src+1;
            }
          out.Put(start,src-start);
        }
        break;
      }
      [[fallthrough]];
    default: {
      const auto start=out.len;
      out.Put('$');
      Doc2PlainText(out, doc, *entry);
      out.Put('$');
      if (entry->Type()==DOCT_PAGE_BREAK)
        page_break_extra+=out.len-start-1;
      break;
    }
    }
  }
  out.Put(char{0});
  for (auto *bin = doc.bin_head.next; bin != &doc.bin_head; bin = bin->next) {
    if (bin->use_cnt > uint32_t(bin->tmp_use_cnt)) {
      out.Put(&bin->num, DOC_BIN_HEADER_BYTES);
      out.Put(bin->data, bin->size);
    }
  }
  // TempleOS DocSave counts each page break as one byte.
  return out.len-page_break_extra-(doc.bin_head.next==&doc.bin_head);
}

uint8_t *DocSave(CDoc &doc, size_t *size)
{
  CDocLock lock(doc);
  if (!(doc.flags & DOCG_PLAIN))
    DocBinsValidate(doc);
  const auto recalc_flags = doc.flags & DOCF_NO_CURSOR ? RECALCt_NORMAL : RECALCF_ADD_CURSOR;
  DocRecalc(doc, recalc_flags);
  if (doc.head.next->Type() == DOCT_CURSOR)
    DocEntryDel(doc, *doc.head.next);
  CDocOut measure;
  SaveDoc(measure, doc);
  auto *data = MAlloc(measure.len, CurrentTask()->data_heap);
  if (data) {
    CDocOut out(data);
    const auto reported=SaveDoc(out, doc);
    if (size)
      *size=reported;
  }
  if (recalc_flags)
    for (auto *entry = doc.head.next; entry != &doc.head;) {
      auto *next = entry->next;
      if (entry->Type() == DOCT_CURSOR)
        DocEntryDel(doc, *entry);
      entry = next;
    }
  return data;
}

extern "C" uint8_t *DocSaveCpp(CDoc *doc, size_t *size)
{
  return doc && doc->doc_signature == DOC_SIGNATURE_VAL ? DocSave(*doc, size)
                                                        : nullptr;
}

extern "C" uint8_t *DocSaveNoCursorCpp(CDoc *doc)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return nullptr;
  CDocLock lock(*doc);
  auto flags = doc->flags;
  doc->flags |= DOCF_NO_CURSOR;
  auto *data = DocSave(*doc, nullptr);
  doc->flags = flags;
  return data;
}

extern "C" uint64_t FileWriteCpp(const char *filename, const uint8_t *data,
                                 uint64_t size, uint64_t datetime,
                                 uint64_t attr);

extern "C" uint64_t DocWriteCpp(CDoc *doc, uint8_t prompt)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return 0;
  if ((prompt && !DocFileNameForm(doc->filename)) ||
      (doc->filename.name[0] == 'A' && doc->filename.name[2] == ':'))
    return 0;
  size_t size = 0;
  auto *data = DocSave(*doc, &size);
  if (!data)
    return 0;
  FileWriteCpp(doc->filename.name, data, size, 0, doc->file_attr);
  Free(data);
  return 1;
}

bool DocInsDoc(CDoc &doc, CDoc &source)
{
  CDocLock lock_source(source);
  CDocLock lock(doc);
  const auto bin_num = doc.cur_bin_num;
  CDocEntryBase staged{};
  staged.next = staged.last = &staged;
  auto discard = [&] {
    while (staged.next != &staged)
      DocEntryDel(doc, *staged.next);
    doc.cur_bin_num = bin_num;
    return false;
  };
  for (auto *entry = source.head.next; entry != &source.head;
       entry = entry->next) {
    if (entry->Type() == DOCT_SOFT_NEW_LINE)
      continue;
    auto *copy = DocEntryCopy(doc, *entry);
    if (!copy)
      return discard();
    DocEntryInsert(*copy, staged);
  }
  DocRemSoftNewLines(doc);
  if (staged.next != &staged) {
    auto *first = staged.next;
    auto *next = first->next;
    if (!DocInsEntry(doc, *first))
      return discard();
    while (next != &staged) {
      auto *entry = next;
      next = entry->next;
      DocEntryInsert(*entry, *doc.cur_entry);
    }
  }
  DocRecalc(doc);
  return true;
}

extern "C" void DocInsDocCpp(CDoc *doc, CDoc *source)
{
  if (!doc)
    doc = DocPut();
  if (doc && source && doc->doc_signature == DOC_SIGNATURE_VAL &&
      source->doc_signature == DOC_SIGNATURE_VAL)
    DocInsDoc(*doc, *source);
}

bool DocCaptureUndo(CDoc &doc, bool force)
{
  CDocLock lock(doc);
  if (!(doc.flags & DOCF_ALLOW_UNDO))
    return false;
  const auto time_stamp = int64_t(GetTSC());
  const auto interval = uint64_t(cnts.time_stamp_freq) << 4;
  // TempleOS compares signed I64 timestamps after adding the interval.
  if (!force && (!(doc.flags & DOCF_UNDO_DIRTY) ||
                 time_stamp <= int64_t(uint64_t(doc.undo_head.last->time_stamp) + interval)))
    return false;

  auto *undo = reinterpret_cast<CDocUndo *>(CAlloc(sizeof(CDocUndo), MemTaskHeap(doc.mem_task)));
  if (!undo)
    return false;
  const auto flags = doc.flags;
  doc.flags &= ~DOCF_NO_CURSOR;
  size_t size;
  undo->body = DocSave(doc, &size);
  doc.flags = flags;
  if (!undo->body) {
    DocUndoDel(undo);
    return false;
  }
  undo->time_stamp = time_stamp;
  undo->size = size;
  QueIns(*undo, *doc.undo_head.last);
  doc.flags &= ~DOCF_UNDO_DIRTY;
  doc.undo_cnt++;
  undo->doc_flags = doc.flags;
  if (doc.flags & DOCF_AUTO_SAVE)
    DocWriteCpp(&doc, false);
  return true;
}

void DocUndoRestore(CDoc &doc)
{
  CDocLock lock(doc);
  auto *undo = doc.undo_head.last;
  if (undo != &doc.undo_head) {
    QueRem(*undo);
    auto *next = doc.undo_head.next, *last = doc.undo_head.last;
    QueInit(doc.undo_head.next, doc.undo_head.last);
    const auto flags = (undo->doc_flags & ~DOCF_BREAK_UNLOCKED) |
                       (doc.flags & DOCF_BREAK_UNLOCKED);
    DocRst(doc, true);
    doc.flags = flags & ~DOCF_NO_CURSOR;
    DocLoadCpp(&doc, undo->body, undo->size);
    doc.flags = flags;
    DocUndoDel(undo);
    doc.undo_head.next = next;
    doc.undo_head.last = last;
  }
  DocUndoCntSet(doc);
  doc.flags &= ~DOCF_UNDO_DIRTY;
}

extern "C" void DocGRCpp(CDoc *doc,const char *filename);

static void DocTypeTrailingNewLines(CDoc &doc,int64_t count)
{
  for (int64_t i=0;i<count;i++)
    DocPutS(doc,"\n",1);
}

extern "C" uint64_t DocTypeCpp(CDoc *doc, const char *name,
                               int64_t trailing_new_lines)
{
  if (!doc)
    doc = DocPut();
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return 0;
  if (!FilesFindMatch(name,FILEMASK_TXT)) {
    if (!FilesFindMatch(name,FILEMASK_GR))
      return 0;
    DocGRCpp(doc,name);
    DocTypeTrailingNewLines(*doc,trailing_new_lines);
    return 1;
  }
  auto *source = DocReadCpp(name, 0);
  if (!source)
    return 0;
  CDocLock lock(*doc);
  bool inserted = DocInsDoc(*doc, *source);
  if (inserted && IsRawCpp())
    DocDump(source, 100000);
  DocDelCpp(source);
  if (inserted)
    DocTypeTrailingNewLines(*doc,trailing_new_lines);
  return inserted;
}

extern "C" uint64_t TypeCpp(const char *name, int64_t trailing_new_lines)
{
  return DocTypeCpp(nullptr, name, trailing_new_lines);
}
