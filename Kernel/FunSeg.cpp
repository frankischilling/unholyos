#include "KernelB.hpp"
#include "../Adam/DolDoc/DolDoc.hpp"

static bool HasLower(const char *name)
{
  for (; *name; name++)
    if (*name >= 'a' && *name <= 'z')
      return true;
  return false;
}

static bool FunSourceRange(const CHashFun &fun,uintptr_t &first,uintptr_t &end)
{
  const auto *info=static_cast<const CDbgInfo *>(fun.cls.sym.dbg_info);
  if (!info || info->max_line<info->min_line)
    return false;
  const auto *body=reinterpret_cast<const uint32_t *>(info)+2;
  first=body[0];
  end=body[uint64_t(info->max_line)-info->min_line+1];
  return first && first<end;
}

static void HashFunSegFind(const CHashTable &table, uintptr_t addr,
                           uint64_t &offset, const CHash *&symbol)
{
  for (int64_t i = 0; i <= table.mask; i++)
    for (auto *entry = table.body[i]; entry; entry = entry->next) {
      const bool is_fun = entry->type & HTT_FUN;
      uint64_t addr0;
      if (is_fun) {
        auto *fun = reinterpret_cast<const CHashFun *>(entry);
        if (fun->cls.flags & (CF_EXTERN | FF_INTERNAL))
          continue;
        addr0 = reinterpret_cast<uintptr_t>(fun->exe_addr);
        uintptr_t first,end;
        // A native entry may dispatch to a separately compiled HolyC body.
        if (FunSourceRange(*fun,first,end) && first<=addr && addr<end)
          addr0=first;
      } else if (entry->type & HTT_EXPORT_SYS_SYM)
        addr0 = reinterpret_cast<const CHashExport *>(entry)->val;
      else
        continue;
      if (!addr0 || addr0 > addr)
        continue;
      auto delta = addr - addr0;
      if (delta < offset ||
          (delta == offset &&
           (!symbol || !HasLower(symbol->str) ||
            (is_fun && (symbol->type & HTT_EXPORT_SYS_SYM))))) {
        symbol = entry;
        offset = delta;
      }
    }
}

const CHash *FunSegFind(uintptr_t addr, uint64_t &offset)
{
  offset = 0xFFFF;
  if (!ChkCodePtr(addr))
    return nullptr;

  const CHash *symbol = nullptr;
  auto find_in_task = [&](const CTask &task) {
    for (auto *table = task.hash_table; table; table = table->next)
      HashFunSegFind(*table, addr, offset, symbol);
  };
  if (IsDbgModeCpp()) {
    if (cpu_structs)
      for (int64_t i = 0; i < mp_cnt; i++) {
        auto *first = cpu_structs[i].seth_task;
        for (auto *task = first;
             ChkPtrRange(task, sizeof(*task)) && TaskValidateCpp(task);) {
          find_in_task(*task);
          task = task->next_task;
          if (task == first)
            break;
        }
      }
  } else if (auto *task = CurrentTask())
    find_in_task(*task);
  return symbol;
}

extern "C" const CHash *FunSegFindCpp(uintptr_t addr, uint64_t *offset)
{
  uint64_t unused;
  return FunSegFind(addr, offset ? *offset : unused);
}

static void FunSegCacheAdd(const CHash *sym,uintptr_t addr)
{
  if (!dbg.fun_seg_cache || !sym || !(sym->type&HTT_FUN))
    return;
  const auto &fun=*reinterpret_cast<const CHashFun *>(sym);
  uintptr_t first,end;
  if (!FunSourceRange(fun,first,end))
    return;
  if (first!=reinterpret_cast<uintptr_t>(fun.exe_addr) &&
      (addr<first || addr>=end))
    return;

  auto *index=reinterpret_cast<int64_t *>(
      reinterpret_cast<uint8_t *>(&dbg)+offsetof(CDbgGlbls,fun_seg_cache_index));
  auto i=__atomic_fetch_add(index,1,__ATOMIC_SEQ_CST);
  auto &entry=dbg.fun_seg_cache[i&(FUN_SEG_CACHE_SIZE-1)];
  entry.base=addr<first?addr:first;
  entry.limit=addr>=end?addr+1:end;
  size_t len=StrLen(sym->str);
  if (len>=sizeof(entry.str))
    len=sizeof(entry.str)-1;
  MemCpy(entry.str,sym->str,len);
  entry.str[len]=0;
  entry.time_stamp=tSCpp();
}

static const char *FunSegCacheFind(uintptr_t addr,uint64_t &offset)
{
  if (addr==reinterpret_cast<uintptr_t>(SYS_IDLE_PT)) {
    offset=0;
    return "SYS_IDLE_PT";
  }
  if (!dbg.fun_seg_cache)
    return nullptr;
  // FunSeg.HC tests for a timestamp more than eight seconds ahead.
  const auto timeout=F64AddBits(tSCpp(),__builtin_bit_cast(uint64_t,8.0));
  for (unsigned i=0;i<FUN_SEG_CACHE_SIZE;i++) {
    const auto &entry=dbg.fun_seg_cache[i];
    if (entry.base<=addr && addr<entry.limit &&
        F64CompareBits(entry.time_stamp,timeout)>0) {
      offset=addr-entry.base;
      return entry.str;
    }
  }
  return nullptr;
}

char *StrPrintFunSeg(uintptr_t addr,int64_t field_len,unsigned flags)
{
  if (!(flags&PRTF_TRUNCATE))
    field_len=0;
  const bool short_name=flags&PRTF_COMMA;
  uint64_t offset=0;
  const char *str=nullptr;
  bool is_fun=false;
  if (addr) {
    str=FunSegCacheFind(addr,offset);
    if (str)
      is_fun=addr!=reinterpret_cast<uintptr_t>(SYS_IDLE_PT);
    else if (const auto *sym=FunSegFind(addr,offset)) {
      FunSegCacheAdd(sym,addr);
      str=sym->str;
      is_fun=sym->type&HTT_FUN;
    }
  }
  if (!str) {
    if (short_name)
      return StrNew(".",MemTaskHeap(nullptr));
    const uint64_t args[]{uint64_t(field_len),addr};
    return field_len?MStrPrintCpp("%*tX",2,args)
                    :MStrPrintCpp("%X",1,args+1);
  }

  char *fun_name=nullptr;
  if (is_fun) {
    const uint64_t arg=reinterpret_cast<uintptr_t>(str);
    fun_name=MStrPrintCpp("&%s",1,&arg);
    if (!fun_name)
      return nullptr;
    str=fun_name;
  }
  if (!short_name)
    field_len=field_len>7?field_len-7:0;
  if ((flags&PRTF_LEFT_JUSTIFY) && field_len>0 &&
      StrLen(str)<uint64_t(field_len))
    field_len=0;
  const uint64_t args[]{uint64_t(field_len),reinterpret_cast<uintptr_t>(str),
                        offset>0xFFFF?0xFFFF:offset};
  const char *fmt=short_name?(field_len?"%*ts":"%s")
                            :(field_len?"%*ts+0x%04X":"%s+0x%04X");
  auto *result=MStrPrintCpp(fmt,(short_name?1:2)+bool(field_len),
                            args+!field_len);
  Free(fun_name);
  return result;
}

static int64_t LineFromMap(const CDbgInfo &dbg_info, uintptr_t addr,
                           int64_t count)
{
  if (dbg_info.max_line < dbg_info.min_line || count <= 0)
    return -1;
  uint64_t entries = uint64_t(dbg_info.max_line) - dbg_info.min_line + 1;
  const auto *body = reinterpret_cast<const uint32_t *>(&dbg_info) + 2;
  uint64_t first = 0, last = entries - 1;
  while (first < entries && !body[first])
    first++;
  if (first == entries)
    return -1;
  while (last > first && !body[last])
    last--;
  uint64_t line = first;
  if (addr >= body[last]) {
    line = last;
  } else if (addr >= body[first] && body[last] >= body[first]) {
    line = (addr - body[first]) * (last - first + 1) /
           (uint64_t(body[last]) - body[first] + 1);
    if (line < first)
      line = first;
    if (line > last)
      line = last;
  }
  while (line > first && (!body[line] || body[line] >= addr))
    line--;
  while (line < last && (!body[line] || body[line] < addr))
    line++;
  return addr < uint64_t(body[line]) + uint64_t(count)
             ? dbg_info.min_line + line
             : -1;
}

static bool HasMappedSource(const CDbgInfo &info, uintptr_t addr, int64_t count)
{
  if (info.max_line < info.min_line || count <= 0)
    return false;
  uint64_t lines = uint64_t(info.max_line) - info.min_line + 1;
  const auto *body = reinterpret_cast<const uint32_t *>(&info) + 2;
  for (uint64_t i = 0; i < lines; i++) {
    if (!body[i] || addr < body[i] || addr - body[i] >= uint64_t(count))
      continue;
    uint64_t next = i + 1;
    while (next <= lines && !body[next])
      next++;
    if (next > lines || addr < body[next])
      return true;
  }
  return false;
}

const CHashSrcSym *HashSourceSymbol(const CHash *entry)
{
  if (!entry || !(entry->type & HTG_SRC_SYM))
    return nullptr;
  const auto *sym = reinterpret_cast<const CHashSrcSym *>(entry);
  if (sym->src_link || sym->dbg_info || !(entry->type & HTT_FUN))
    return sym;
  const auto &fun = *reinterpret_cast<const CHashFun *>(entry);
  if (!(fun.cls.flags & FF__EXTERN))
    return sym;
  const auto *exported = reinterpret_cast<const CHashExport *>(
      HashFind(entry->str, CurrentTask()->hash_table, HTT_EXPORT_SYS_SYM));
  if (exported && exported->val == reinterpret_cast<uintptr_t>(fun.exe_addr))
    return &exported->sym;
  return sym;
}

static uintptr_t SourceMapAddress(const CHashSrcSym &sym, uintptr_t addr)
{
  // Adam keeps the HolyC line table when it binds a native entry. Only
  // the entry itself corresponds to the start of the original function.
  if (sym.hash.type & HTT_FUN) {
    const auto &fun = reinterpret_cast<const CHashFun &>(sym);
    uintptr_t first, end;
    if (addr == reinterpret_cast<uintptr_t>(fun.exe_addr) &&
        FunSourceRange(fun, first, end) && (addr < first || addr >= end))
      return first;
  }
  return addr;
}

extern "C" int64_t SrcLineNumCpp(uintptr_t addr, int64_t count)
{
  uint64_t offset;
  auto *sym = HashSourceSymbol(FunSegFind(addr, offset));
  if (!sym)
    return -1;
  if (auto *map = static_cast<const CDbgInfo *>(sym->dbg_info))
    return LineFromMap(*map, SourceMapAddress(*sym, addr), count);
  if (!sym->src_link)
    return -1;
  const char *line = sym->src_link;
  for (const char *ptr = line; *ptr; ptr++)
    if (*ptr == ',')
      line = ptr + 1;
  return Str2I64Cpp(line, 10, nullptr);
}

extern "C" char *SrcFileNameCpp(uintptr_t addr, int64_t count, CTask *mem_task)
{
  uint64_t offset;
  auto *sym = HashSourceSymbol(FunSegFind(addr, offset));
  if (!sym || !sym->src_link)
    return nullptr;
  if (auto *map = static_cast<const CDbgInfo *>(sym->dbg_info))
    if (!HasMappedSource(*map, SourceMapAddress(*sym, addr), count))
      return nullptr;
  auto *file = StrNew(sym->src_link, MemTaskHeap(mem_task));
  if (file) {
    StrFirstRemCpp(file, reinterpret_cast<const uint8_t *>(":"), nullptr);
    StrLastRemCpp(file, reinterpret_cast<const uint8_t *>(","), nullptr);
  }
  return file;
}

extern "C" char *SrcEdLink(uintptr_t addr, int64_t count, CTask *mem_task)
{
  auto *file = SrcFileNameCpp(addr, count, nullptr);
  if (!file)
    return nullptr;
  auto line = SrcLineNumCpp(addr, count);
  const uint64_t args[]{reinterpret_cast<uintptr_t>(file),
                        line > 0 ? uint64_t(line) : 1};
  auto *link = MStrPrintCpp("FL:%s,%d", 2, args);
  Free(file);
  if (link && mem_task) {
    auto *copy = StrNew(link, MemTaskHeap(mem_task));
    Free(link);
    link = copy;
  }
  return link;
}

extern "C" uint64_t PutSrcLinkCpp(uintptr_t addr, int64_t count, char *buf)
{
  auto *src = SrcEdLink(addr, count);
  if (!src) {
    if (buf)
      *buf = 0;
    return 0;
  }
  uint64_t args[]{addr, reinterpret_cast<uintptr_t>(src)};
  auto *link = StrPrintJoin(buf, "$LK,\"%p\",A=\"%s\"$", 2, args);
  Free(src);
  if (!buf) {
    PutS(link);
    Free(link);
  }
  return 1;
}

extern "C" bool ECpp(uintptr_t addr, int64_t cnt, int64_t edf_dof_flags)
{
  auto *st = SrcEdLink(addr, cnt);
  if (!st)
    return false;
  const bool res = IsRawCpp() ? EdLiteFileLine(st, edf_dof_flags)
                              : EdCpp(st, edf_dof_flags);
  Free(st);
  return res;
}

extern "C" bool ManCpp(const char *st, int64_t edf_dof_flags)
{
  if (!st)
    return false;
  if (IsRawCpp()) {
    auto *sym = HashSourceSymbol(HashFind(st, CurrentTask()->hash_table, HTG_SRC_SYM));
    return sym && sym->src_link && EdLiteFileLine(sym->src_link, edf_dof_flags);
  }
  const uint64_t arg = reinterpret_cast<uintptr_t>(st);
  auto *st2 = MStrPrintCpp("MN:%s", 1, &arg);
  const bool res = st2 && EdCpp(st2, edf_dof_flags);
  Free(st2);
  return res;
}
