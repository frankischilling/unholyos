#include "../../Kernel/KernelB.hpp"
#include "../../Kernel/Compress.hpp"
#include "AutoComplete.hpp"

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" int64_t ToUpperCpp(uint8_t ch);
extern "C" void ACProgressTaskHC(), MoveHC();

uint8_t *ACDWordNext(uint8_t *record)
{
  auto *end = acd.word_lst + acd.word_lst_size;
  const auto step = StrLen(reinterpret_cast<char *>(record + 1)) + 4;
  return step < size_t(end - record) ? record + step : end - 1;
}

static void ACDWordsClear()
{
  auto *words = acd.word_lst;
  acd = {};
  Free(words);
}

extern "C" void ACDWordsLoadCpp()
{
  auto *table = ac.hash_table;
  if (!table)
    return;
  size_t size;
  auto *data = FileReadCpp(ACD_WORD_FILENAME, &size, nullptr);
  if (!data)
    return;
  auto *heap = adam_task->data_heap;
  auto *words = size && !data[size - 1] ? MAlloc(size, heap) : nullptr;
  if (words)
    MemCpy(words, data, size);
  Free(data);
  CHash *pending = nullptr;
  auto **tail = &pending;
  int64_t count = 0;
  auto *in = words;
  auto *end = words ? words + size : nullptr;
  bool valid = words;
  while (in != end) {
    if (*in == ACD_WORD_CHAR)
      in++;
    if (!*in) {
      if (end - in <= 3)
        break;
      in += 3;
      continue;
    }
    const auto length = StrLen(reinterpret_cast<char *>(in));
    const auto *block = in + length + 1;
    if (end - block <= 2) {
      valid = false;
      break;
    }
    auto *entry = reinterpret_cast<CHashGeneric *>(
        CAlloc(sizeof(CHashGeneric) + length + 1, heap));
    if (!entry) {
      valid = false;
      break;
    }
    auto *name = reinterpret_cast<char *>(entry + 1);
    for (size_t j = 0; j < length; j++)
      name[j] = ToUpperCpp(in[j]);
    entry->user_data0 = uint64_t(block[0]) | uint64_t(block[1]) << 8;
    entry->hash.str = name;
    entry->hash.type = HTT_DICT_WORD;
    entry->hash.use_cnt = 1;
    *tail = &entry->hash;
    tail = &entry->hash.next;
    in += length + 3;
    count++;
  }
  if (!valid || ac.hash_table != table) {
    while (pending) {
      auto *entry = pending;
      pending = entry->next;
      HashDel(entry);
    }
    Free(words);
    return;
  }

  for (int64_t bucket = 0; bucket <= table->mask; bucket++) {
    auto **slot = &table->body[bucket];
    while (auto *entry = *slot) {
      if (entry->type & HTT_DICT_WORD) {
        *slot = entry->next;
        HashDel(entry);
      } else {
        slot = &entry->next;
      }
    }
  }
  while (pending) {
    auto *entry = pending;
    pending = entry->next;
    HashAdd(entry, table);
  }
  ACDWordsClear();
  acd.word_lst = words;
  acd.word_lst_size = size;
  acd.num_words = count;
  acd.has_words = true;
  acd.has_defs = FileFindCpp(ACD_DEF_FILENAME, nullptr, FUF_JUST_FILES) ||
                 FileFindCpp(ACD_DEF_FILENAME_Z, nullptr, FUF_JUST_FILES);
}

// Keep the public 2048-bucket table and its insertion order. The scan's
// bounded cache avoids repeatedly walking long chains for common words.
constexpr size_t AC_SCAN_CACHE_SIZE = 16384;

static CHashAC *ACHashAdd(const char *word, CHashAC **cache)
{
  CHashAC **slot = nullptr;
  if (cache) {
    uint64_t hash = 14695981039346656037ULL;
    for (auto *p = reinterpret_cast<const uint8_t *>(word); *p; p++)
      hash = (hash ^ *p) * 1099511628211ULL;
    slot = &cache[hash & (AC_SCAN_CACHE_SIZE - 1)];
    if (auto *entry = *slot;
        entry && !StrCmpCpp(reinterpret_cast<const uint8_t *>(word),
                            reinterpret_cast<const uint8_t *>(entry->hash.str))) {
      entry->hash.use_cnt++;
      entry->hits++;
      return entry;
    }
  }
  auto *entry =
      reinterpret_cast<CHashAC *>(HashFind(word, ac.hash_table, HTT_WORD));
  if (entry) {
    entry->hits++;
    if (slot)
      *slot = entry;
    return entry;
  }
  auto *heap = adam_task->data_heap;
  entry = reinterpret_cast<CHashAC *>(CAlloc(sizeof(CHashAC), heap));
  if (!entry)
    return nullptr;
  entry->hash.str = StrNew(word, heap);
  if (!entry->hash.str) {
    Free(entry);
    return nullptr;
  }
  entry->hash.type = HTT_WORD;
  entry->hash.use_cnt = 1;
  entry->hits = 1;
  HashAdd(&entry->hash, ac.hash_table);
  ac.num_words++;
  if (slot)
    *slot = entry;
  return entry;
}

bool ACWordChar(uint8_t ch)
{
  return char_bmp_alpha_numeric[ch / 32] & (1u << (ch % 32));
}

static void ACSingleFileAdd(uint8_t *ptr, CHashAC **cache)
{
  while (*ptr) {
    while (*ptr && !ACWordChar(*ptr))
      ptr++;
    if (!*ptr)
      return;
    auto *word = ptr++;
    auto *end = ptr;
    while (*ptr && (ACWordChar(*ptr) || *ptr == CH_CURSOR)) {
      if (*ptr != CH_CURSOR)
        *end++ = *ptr;
      ptr++;
    }
    if (*ptr)
      ptr++;
    *end = 0;
    ACHashAdd(reinterpret_cast<char *>(word), cache);
  }
}

static void ACMainFileLstTraverse(const char *mask)
{
  auto **cache = reinterpret_cast<CHashAC **>(
      CAlloc(AC_SCAN_CACHE_SIZE * sizeof(CHashAC *), adam_task->data_heap));
  auto *files = FilesFindCpp(mask, FUF_RECURSE | FUF_JUST_TXT | FUF_JUST_FILES |
                                       FUF_CLUS_ORDER);
  for (auto *entry = files; entry; entry = entry->next) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(entry->full_name)};
    PrintCpp("%s\n", 1, args);
    if (auto *buf = FileReadCpp(entry->full_name, nullptr, nullptr)) {
      ACSingleFileAdd(buf, cache);
      Free(buf);
    }
  }
  DirTreeDelCpp(files);
  Free(cache);
}

// ACInit serializes the worker handshake.
static bool ac_progress_started, ac_progress_stop;

extern "C" void ACProgressTaskCpp(int64_t blocks)
{
  auto &progress = sys_progresses[0];
  progress.val = 0;
  progress.max = blocks;
  StrCpyCpp(progress.desc, "Uncompressing Dictionary");
  auto start = __atomic_load_n(&blkdev.write_cnt, __ATOMIC_RELAXED);
  __atomic_store_n(&ac_progress_started, true, __ATOMIC_RELEASE);
  while (progress.val < progress.max &&
         !__atomic_load_n(&ac_progress_stop, __ATOMIC_ACQUIRE)) {
    progress.val = __atomic_load_n(&blkdev.write_cnt, __ATOMIC_RELAXED) - start;
    SleepCpp(10);
  }
  progress.max = progress.val = 0;
  progress.desc[0] = 0;
}

static int64_t ACDDefBlocks()
{
  auto *file = FOpenCpp(ACD_DEF_FILENAME_Z, "r", 0);
  if (!file)
    return 0;
  uint8_t buf[BLK_SIZE];
  CArcCompress arc{};
  if (FSizeCpp(file) >= int64_t(sizeof(arc)) && FBlkReadCpp(file, buf, 0, 1))
    MemCpy(&arc, buf, sizeof(arc));
  FCloseCpp(file);
  return arc.expanded_size / BLK_SIZE + (arc.expanded_size % BLK_SIZE != 0);
}

extern "C" void ACInitCpp(const char *mask)
{
  SYS_RUN_LEVEL &= ~RLF_AUTO_COMPLETE;
  AutoCompleteCpp(false);
  while (__atomic_fetch_or(&ac.flags, ACF_INIT_IN_PROGRESS, __ATOMIC_ACQUIRE) &
         ACF_INIT_IN_PROGRESS)
    _YIELD();
  if (auto *bd = DrvIsWritableCpp(0, false);
      bd && FileFindCpp(ACD_DEF_FILENAME_Z, nullptr, FUF_JUST_FILES) &&
      !FileFindCpp(ACD_DEF_FILENAME, nullptr, FUF_JUST_FILES)) {
    CTask *task = nullptr;
    int64_t task_num = 0;
    if (bd->type != BDT_RAM) {
      auto blocks = ACDDefBlocks();
      if (blocks) {
        __atomic_store_n(&ac_progress_started, false, __ATOMIC_RELAXED);
        __atomic_store_n(&ac_progress_stop, false, __ATOMIC_RELAXED);
        task = SpawnCpp(reinterpret_cast<uintptr_t>(ACProgressTaskHC),
                        reinterpret_cast<uint8_t *>(blocks), nullptr, -1,
                        nullptr, 0, JOBF_ADD_TO_QUE);
        if (task) {
          task_num = task->task_num;
          while (!__atomic_load_n(&ac_progress_started, __ATOMIC_ACQUIRE) &&
                 TaskValidateCpp(task) && task->task_num == task_num)
            _YIELD();
        }
      }
    }
    uint64_t moved;
    auto returned = CallHolyC2Checked(
        reinterpret_cast<uintptr_t>(MoveHC),
        reinterpret_cast<uintptr_t>(ACD_DEF_FILENAME_Z),
        reinterpret_cast<uintptr_t>(ACD_DEF_FILENAME), &moved);
    if (task) {
      __atomic_store_n(&ac_progress_stop, true, __ATOMIC_RELEASE);
      while (TaskValidateCpp(task) && task->task_num == task_num)
        _YIELD();
    }
    if (!returned) {
      __atomic_fetch_and(&ac.flags, ~ACF_INIT_IN_PROGRESS, __ATOMIC_RELEASE);
      RethrowHolyC();
    }
  }
  HashTableDelCpp(ac.hash_table);
  ACDWordsClear();
  ac.hash_table = HashTableNew(2048, adam_task->data_heap);
  ac.num_words = 0;
  ac.partial_len = ac.num_fillins = 0;
  Free(ac.cur_word);
  ac.cur_word = nullptr;
  if (ac.hash_table) {
    if (mask)
      ACMainFileLstTraverse(mask);
    ACDWordsLoadCpp();
    SYS_RUN_LEVEL |= RLF_AUTO_COMPLETE;
  }
  __atomic_fetch_and(&ac.flags, ~ACF_INIT_IN_PROGRESS, __ATOMIC_RELEASE);
  AutoCompleteCpp(true);
}

extern "C" int64_t AutoCompleteSizeCpp()
{
  if (!ac.hash_table)
    return 0;
  const auto *size=reinterpret_cast<const CHashExport *>(
      HashFind("HashTableSize2",adam_task->hash_table,HTT_EXPORT_SYS_SYM));
  return size ? CallHolyC1(size->val,reinterpret_cast<uintptr_t>(ac.hash_table))+
                    MSize2(acd.word_lst) : 0;
}
