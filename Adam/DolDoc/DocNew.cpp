#include "DolDoc.hpp"

static_assert(offsetof(CDocEntry,base)==0);

extern "C" void EdLeftClickLinkHC();

bool DocCanLock(const CDoc &doc)
{
  return !(__atomic_load_n(&doc.locked_flags, __ATOMIC_ACQUIRE) & 1) ||
         __atomic_load_n(&doc.owning_task, __ATOMIC_ACQUIRE) == CurrentTask();
}

static bool DocLock(CDoc &doc,bool wait)
{
  auto *task = CurrentTask();
  if (__atomic_load_n(&doc.owning_task, __ATOMIC_ACQUIRE) == task)
    return false;
  while (__atomic_fetch_or(&doc.locked_flags, 1, __ATOMIC_ACQUIRE) & 1) {
    if (!wait)
      return false;
    _YIELD();
  }
  constexpr uint32_t break_locked = 1 << 10;
  bool was_locked =
      __atomic_fetch_or(&task->task_flags, break_locked, __ATOMIC_RELAXED) &
      break_locked;
  if (was_locked)
    doc.flags &= ~DOCF_BREAK_UNLOCKED;
  else
    doc.flags |= DOCF_BREAK_UNLOCKED;
  __atomic_store_n(&doc.owning_task, task, __ATOMIC_RELEASE);
  return true;
}

bool DocLock(CDoc &doc)
{
  return DocLock(doc,true);
}

bool DocTryLock(CDoc &doc)
{
  return DocLock(doc,false);
}

bool DocUnlock(CDoc &doc)
{
  auto *task = CurrentTask();
  if (__atomic_load_n(&doc.owning_task, __ATOMIC_ACQUIRE) != task)
    return false;
  bool unlock_break = doc.flags & DOCF_BREAK_UNLOCKED;
  __atomic_store_n(&doc.owning_task, nullptr, __ATOMIC_RELAXED);
  __atomic_fetch_and(&doc.locked_flags, ~uint64_t{1}, __ATOMIC_RELEASE);
  if (unlock_break)
    __atomic_fetch_and(&task->task_flags, ~(1u << 10), __ATOMIC_RELAXED);
  return true;
}

extern "C" uint64_t DocLockCpp(CDoc *doc)
{
  return doc && DocLock(*doc);
}

extern "C" uint64_t DocUnlockCpp(CDoc *doc)
{
  return doc && DocUnlock(*doc);
}

CDocLock::CDocLock(CDoc &doc) : locked(DocLock(doc) ? &doc : nullptr)
{
}

static bool DocLockForRefresh(CDoc &doc, bool &ready)
{
  if (DocTryLock(doc))
    return true;
  if (__atomic_load_n(&doc.owning_task, __ATOMIC_ACQUIRE) == CurrentTask())
    return false;

  const uint64_t start = __atomic_load_n(&cnts.jiffies, __ATOMIC_RELAXED);
  do {
    _YIELD();
    if (__atomic_load_n(&doc.doc_signature, __ATOMIC_ACQUIRE) != DOC_SIGNATURE_VAL)
      break;
    if (DocCanLock(doc) && DocTryLock(doc))
      return true;
  } while (uint64_t(__atomic_load_n(&cnts.jiffies, __ATOMIC_RELAXED)) - start <
           JIFFY_FREQ / 250);
  ready = false;
  return false;
}

CDocLock::CDocLock(CDoc &doc, bool screen, bool &ready) : locked(nullptr)
{
  ready = true;
  if (screen ? DocLockForRefresh(doc,ready) : DocLock(doc))
    locked = &doc;
}

CDocLock::~CDocLock()
{
  if (locked)
    DocUnlock(*locked);
}

CDocEntryBase *DocEntryNewBase(CDoc &doc, uint32_t type, uint64_t flags)
{
  auto *entry = reinterpret_cast<CDocEntryBase *>(
      CAlloc(sizeof(CDocEntryBase), MemTaskHeap(doc.mem_task)));
  if (entry) {
    entry->type = type;
    entry->de_flags = flags | (entry->Type() == DOCT_TEXT ? DOCEF_TAG : 0);
  }
  return entry;
}

CDocEntryBase *DocEntryNewTag(CDoc &doc,const CDocEntryBase &entry,const char *tag)
{
  // Action and resource flags can refer to fields beyond the base record.
  constexpr uint64_t extended=DOCEF_LEFT_EXP|DOCEF_RIGHT_EXP|DOCEF_LEFT_CB|
      DOCEF_RIGHT_CB|DOCEF_LEFT_MACRO|DOCEF_RIGHT_MACRO|DOCEF_AUX_STR|
      DOCEF_DEFINE|DOCEF_HTML_LINK|DOCEF_BIN_PTR_LINK|DOCEF_HAS_BIN|
      DOCEF_REMALLOC_DATA|DOCEF_TAG_CB|DOCEF_SCROLLING_X;
  const size_t size=entry.de_flags&extended ? sizeof(CDocEntry) : sizeof(CDocEntryBase);
  auto *heap=MemTaskHeap(doc.mem_task);
  auto *res=reinterpret_cast<CDocEntryBase *>(CAlloc(size,heap));
  if (!res)
    return nullptr;
  const auto len=StrLen(tag);
  res->tag=reinterpret_cast<char *>(MAlloc(len+1,heap));
  if (!res->tag) {
    Free(res);
    return nullptr;
  }
  MemCpy(res->tag,tag,len+1);
  res->type=entry.type;
  res->de_flags=entry.de_flags;
  res->x=entry.x;
  res->y=entry.y;
  res->page_line_num=entry.page_line_num;
  res->settings=entry.settings;
  res->max_col=len;
  return res;
}

static size_t DocEntryPayload(CDocEntryBase &base, bool discard)
{
  const auto *entry = reinterpret_cast<CDocEntry *>(&base);
  size_t bytes = 0;
  auto payload = [&](void *ptr) {
    if (discard)
      Free(ptr);
    else
      bytes += MSize2(ptr);
  };
  if (base.de_flags & DOCEF_TAG)
    payload(base.tag);
  if (base.de_flags & DOCEF_AUX_STR)
    payload(entry->aux_str);
  if (base.de_flags & DOCEF_DEFINE)
    payload(entry->define_str);
  if (base.de_flags & DOCEF_HTML_LINK)
    payload(entry->html_link);
  if (base.de_flags & DOCEF_LEFT_MACRO)
    payload(entry->left_macro);
  if (base.de_flags & DOCEF_RIGHT_MACRO)
    payload(entry->right_macro);
  if (base.de_flags & DOCEF_BIN_PTR_LINK)
    payload(entry->bin_ptr_link);
  if (base.de_flags & DOCEF_REMALLOC_DATA)
    payload(entry->data);
  return bytes;
}

void DocUndoDel(CDocUndo *undo)
{
  Free(undo->body);
  Free(undo);
}

void DocUndoCntSet(CDoc &doc)
{
  CDocLock lock(doc);
  doc.undo_cnt = 0;
  for (auto *undo = doc.undo_head.next; undo != &doc.undo_head; undo = undo->next)
    doc.undo_cnt++;
}

CDocEntryBase *DocEntryCopy(CDoc &doc, const CDocEntryBase &entry)
{
  auto *copy =
      reinterpret_cast<CDocEntry *>(MAllocIdentCpp(&entry, doc.mem_task));
  if (!copy)
    return nullptr;
  copy->base.next = copy->base.last = &copy->base;
  copy->base.de_flags = 0;
  auto dup = [&]<class T>(uint64_t flag, T *&field) {
    if (!(entry.de_flags & flag))
      return true;
    if (field) {
      field = reinterpret_cast<T *>(MAllocIdentCpp(field, doc.mem_task));
      if (!field)
        return false;
    }
    copy->base.de_flags |= flag;
    return true;
  };
  bool okay = dup(DOCEF_TAG, copy->base.tag);
  if (okay && MSize(&entry) >= sizeof(CDocEntry)) {
    okay = dup(DOCEF_AUX_STR, copy->aux_str) &&
           dup(DOCEF_DEFINE, copy->define_str) &&
           dup(DOCEF_HTML_LINK, copy->html_link) &&
           dup(DOCEF_LEFT_MACRO, copy->left_macro) &&
           dup(DOCEF_RIGHT_MACRO, copy->right_macro) &&
           dup(DOCEF_BIN_PTR_LINK, copy->bin_ptr_link) &&
           dup(DOCEF_REMALLOC_DATA, copy->data);
    if (okay && (entry.de_flags & DOCEF_HAS_BIN)) {
      auto *old = copy->bin_data;
      const auto *title =
          (entry.de_flags & DOCEF_TAG) ? copy->base.tag : nullptr;
      auto *bin = old && doc.cur_bin_num < INT32_MAX
                      ? DocBinCopy(doc, *old, title)
                      : nullptr;
      okay = bin != nullptr;
      if (bin) {
        bin->num = doc.cur_bin_num++;
        bin->use_cnt = 1;
        QueIns(*bin, *doc.bin_head.last);
        copy->bin_data = bin;
        copy->bin_num = bin->num;
      }
    }
  }
  if (!okay) {
    DocEntryPayload(copy->base, true);
    Free(copy);
    return nullptr;
  }
  copy->base.de_flags = entry.de_flags;
  return &copy->base;
}

void DocEntryError(CDocEntry &entry)
{
  DocEntryPayload(entry.base, true);
  entry.base.tag = nullptr;
  entry.base.type = DOCT_ERROR;
  entry.base.de_flags = 0;
}

void DocEntryDel(CDoc &doc, CDocEntryBase &entry)
{
  if (&entry == &doc.head)
    return;
  if (doc.cur_entry == &entry)
    doc.cur_entry = entry.next;
  entry.last->next = entry.next;
  entry.next->last = entry.last;
  DocEntryPayload(entry, true);
  if (entry.de_flags & DOCEF_HAS_BIN)
    DocBinDel(&doc, reinterpret_cast<CDocEntry *>(&entry)->bin_data);
  Free(&entry);
}

void DocEntryInsert(CDocEntryBase &entry, CDocEntryBase &before)
{
  entry.last = before.last;
  entry.next = &before;
  before.last->next = &entry;
  before.last = &entry;
}

void DocRemSoftNewLines(CDoc &doc, CDocEntryBase *start)
{
  CDocLock lock(doc);
  for (auto *entry = start ? start : doc.head.next; entry != &doc.head;) {
    auto *next = entry->next;
    if (entry->Type() == DOCT_SOFT_NEW_LINE) {
      if (doc.cur_entry == entry) {
        doc.cur_entry = next;
        doc.cur_col = next->min_col;
      }
      DocEntryDel(doc, *entry);
    } else if (start && entry->Type() == DOCT_NEW_LINE) {
      break;
    }
    entry = next;
  }
}

bool DocInsEntry(CDoc &doc, CDocEntryBase &entry)
{
  CDocLock lock(doc);
  auto *position = doc.cur_entry;
  entry.x = position->x;
  entry.y = position->y;
  entry.page_line_num = position->page_line_num;
  MemCpy(&entry.settings, &position->settings, sizeof(entry.settings));
  if (position->Type() == DOCT_TEXT && doc.cur_col >= 0) {
    const auto column = uint32_t(doc.cur_col);
    if (column >= position->max_col) {
      position = position->next;
    } else if (column && position->tag &&
               !(position->de_flags & (DOCEF_TAG_CB | DOCEF_DEFINE | DOCEF_AUX_STR |
                                       DOCEF_HTML_LINK | DOCEF_BIN_PTR_LINK))) {
      auto *suffix = DocEntryNewTag(doc,*position,position->tag+column);
      if (!suffix)
        return false;
      position->tag[column] = 0;
      position->max_col = column;
      DocEntryInsert(*suffix, *position->next);
      position = suffix;
    }
  }
  DocEntryInsert(entry, *position);
  doc.cur_entry = position;
  doc.cur_col = position->min_col;
  if (position != &doc.head)
    DocRemSoftNewLines(doc,position);
  return true;
}

void DocRst(CDoc &doc, bool is_old)
{
  CDocLock lock(doc);
  if (is_old) {
    while (doc.head.next != &doc.head)
      DocEntryDel(doc, *doc.head.next);
    for (auto *undo = doc.undo_head.next; undo != &doc.undo_head;) {
      auto *next = undo->next;
      DocUndoDel(undo);
      undo = next;
    }
    while (doc.bin_head.next != &doc.bin_head)
      DocBinFree(*doc.bin_head.next);
  }
  doc.flags &= DOCF_BREAK_UNLOCKED;
  doc.head.next = doc.head.last = &doc.head;
  QueInit(doc.bin_head.next, doc.bin_head.last);
  QueInit(doc.undo_head.next, doc.undo_head.last);
  doc.undo_head.time_stamp = doc.undo_cnt = 0;
  doc.cur_bin_num = 1;
  doc.dollar_buf_ptr = 0;
  doc.cmd_U8 = ' ';
  doc.page_line_num = 0;
  doc.best_d = INT64_MAX;

  const auto saved_attr = doc.settings_head.final_u32_attr;
  doc.settings_head = {};
  doc.settings_head.final_u32_attr = saved_attr;
  doc.settings_head.page_len = 66;
  doc.settings_head.cur_text_attr = doc.settings_head.dft_text_attr = 0xF0;
  doc.head.type = DOCT_ERROR;
  doc.head.de_flags = 0;
  doc.head.x = doc.head.y = doc.head.page_line_num = 0;
  doc.head.min_col = doc.head.max_col = 0;
  doc.head.settings = doc.settings_head;
  doc.cur_entry = &doc.head;
  doc.cur_col = doc.x = doc.y = doc.line_start_col = doc.top_line_num = 0;
  DocRecalc(doc);
}

extern "C" void DocRstCpp(CDoc *doc, uint8_t is_old)
{
  if (!doc)
    doc = DocPut();
  if (doc && doc->doc_signature == DOC_SIGNATURE_VAL)
    DocRst(*doc, is_old);
}

extern "C" CDoc *DocNewCpp(const char *filename, CTask *task)
{
  if (!task)
    task = CurrentTask();
  auto *hc = MemTaskHeap(task);
  auto *doc = reinterpret_cast<CDoc *>(CAlloc(sizeof(CDoc), hc));
  if (!doc)
    return nullptr;
  doc->find_replace =
      reinterpret_cast<CEdFindText *>(CAlloc(sizeof(CEdFindText), hc));
  doc->dollar_buf_size = 84;
  doc->dollar_buf = reinterpret_cast<char *>(MAlloc(doc->dollar_buf_size, hc));
  if (!doc->find_replace || !doc->dollar_buf) {
    Free(doc->find_replace);
    Free(doc->dollar_buf);
    Free(doc);
    return nullptr;
  }
  if (!filename)
    filename = blkdev.tmp_filename ? blkdev.tmp_filename : DFT_TMP_FILENAME;
  size_t len = StrLen(filename);
  if (len >= sizeof(doc->filename.name))
    len = sizeof(doc->filename.name) - 1;
  MemCpy(doc->filename.name, filename, len);
  doc->find_replace->scan_fwd = doc->find_replace->match_case =
      doc->find_replace->pmt = true;
  doc->mem_task = doc->win_task = task;
  doc->left_click_link = reinterpret_cast<uintptr_t>(EdLeftClickLinkHC);
  doc->max_entries = INT64_MAX;
  DocRst(*doc, false);
  doc->doc_signature = DOC_SIGNATURE_VAL;
  return doc;
}

extern "C" void DocDelCpp(CDoc *doc)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  DocLock(*doc);
  __atomic_store_n(&doc->doc_signature,0,__ATOMIC_RELEASE);
  WinDocReleaseForget(doc,nullptr);
  DocRst(*doc, true);
  Free(doc->find_replace);
  Free(doc->dollar_buf);
  DocUnlock(*doc);
  Free(doc);
}

extern "C" size_t DocSizeCpp(CDoc *doc)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return 0;
  CDocLock lock(*doc);
  size_t size =
      MSize2(doc) + MSize2(doc->find_replace) + MSize2(doc->dollar_buf);
  for (auto *entry = doc->head.next; entry != &doc->head; entry = entry->next)
    size += MSize2(entry) + DocEntryPayload(*entry, false);
  for (auto *undo = doc->undo_head.next; undo != &doc->undo_head;
       undo = undo->next)
    size += MSize2(undo) + MSize2(undo->body);
  for (auto *bin = doc->bin_head.next; bin != &doc->bin_head; bin = bin->next)
    size += MSize2(bin) + MSize2(bin->data);
  return size;
}
