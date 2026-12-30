#pragma once

// Terry A. Davis's KernelB.HH, KernelC.HH and Kernel/Mem declarations and KDataTypes.HC definitions.
namespace MemoryHeaders {
enum CSource { MemoryHeader, MemoryPools, MemoryInfo, PoolFunctions, PageFunctions,
               PageTables, HeapCtrl, HeapFunctions, AdamHeap, HeapStr, AdamHeapStr,
               LinkedList, CircularQueue, QueueVector, Fifo };
struct CLocation {
  const char *path,*index;
};
constexpr CLocation locations[]{
    {"FL:::/Kernel/KernelB.HH,","Memory"},
    {"FL:::/Kernel/KernelB.HH,","Memory/BlkPool"},
    {"FL:::/Kernel/KernelB.HH,","Memory/Info"},
    {"FL:::/Kernel/Mem/BlkPool.HC.Z,","Memory/BlkPool"},
    {"FL:::/Kernel/Mem/MemPag.HC.Z,","Memory/BlkPool"},
    {"FL:::/Kernel/Mem/PageTables.HC.Z,","Memory/Page Tables"},
    {"FL:::/Kernel/Mem/HeapCtrl.HC.Z,","Memory/HeapCtrl"},
    {"FL:::/Kernel/Mem/MAllocFree.HC.Z,","Memory/Heap"},
    {"FL:::/Kernel/Mem/MAllocFree.HC.Z,","Memory/Adam Heap"},
    {"FL:::/Kernel/Mem/MAllocFree.HC.Z,","Char/Operations;Memory/Heap"},
    {"FL:::/Kernel/Mem/MAllocFree.HC.Z,","Char/Operations;Memory/Adam Heap"},
    {"FL:::/Kernel/KDataTypes.HC.Z,","Data Types/Linked List"},
    {"FL:::/Kernel/KDataTypes.HC.Z,","Data Types/Circular Queue"},
    {"FL:::/Kernel/KDataTypes.HC.Z,","Data Types/Queue Vector"},
    {"FL:::/Kernel/KDataTypes.HC.Z,","Data Types/Fifo"},
};

struct CFunction {
  const char *name;
  unsigned line,argc;
  CSource source;
  const char *label;
};
constexpr CFunction functions[]{
    {"MemCmp",167,3,MemoryHeader,"_MEMCMP"},
    {"MemCpy",169,3,MemoryHeader,"_MEMCPY"},
    {"MemSet",171,3,MemoryHeader,"_MEMSET"},
    {"MemSetI64",173,3,MemoryHeader,"_MEMSET_I64"},
    {"MemSetU16",175,3,MemoryHeader,"_MEMSET_U16"},
    {"MemSetU32",177,3,MemoryHeader,"_MEMSET_U32"},
    {"MemSetU8",179,3,MemoryHeader,"_MEMSET"},
    {"BlkPoolAdd",1,3,PoolFunctions,nullptr},
    {"BlkPoolInit",18,2,PoolFunctions,nullptr},
    {"MemPagAlloc",11,2,PageFunctions,nullptr},
    {"MemPagFree",83,2,PageFunctions,nullptr},
    {"MemPageTable",199,1,PageTables,nullptr},
    {"HeapCtrlInit",1,3,HeapCtrl,nullptr},
    {"HeapCtrlDel",15,1,HeapCtrl,nullptr},
    {"Free",383,1,HeapFunctions,"_FREE"},
    {"MSize",384,1,HeapFunctions,"_MSIZE"},
    {"MSize2",385,1,HeapFunctions,"_MSIZE2"},
    {"MHeapCtrl",386,1,HeapFunctions,"_MHEAP_CTRL"},
    {"MAlloc",387,2,HeapFunctions,"_MALLOC"},
    {"AMAlloc",390,1,AdamHeap,nullptr},
    {"CAlloc",395,2,HeapFunctions,nullptr},
    {"ACAlloc",402,1,AdamHeap,nullptr},
    {"MAllocIdent",407,2,HeapFunctions,nullptr},
    {"AMAllocIdent",418,1,AdamHeap,nullptr},
    {"MAllocAligned",423,4,HeapFunctions,nullptr},
    {"CAllocAligned",434,4,HeapFunctions,nullptr},
    {"StrNew",446,2,HeapStr,nullptr},
    {"AStrNew",461,1,AdamHeapStr,nullptr},
    {"LinkedLstDel",1,1,LinkedList,nullptr},
    {"LinkedLstCopy",11,2,LinkedList,nullptr},
    {"LinkedLstCnt",21,1,LinkedList,nullptr},
    {"LinkedLstSize",31,1,LinkedList,nullptr},
    {"QueDel",41,2,CircularQueue,nullptr},
    {"QueCopy",53,2,CircularQueue,nullptr},
    {"QueCnt",65,1,CircularQueue,nullptr},
    {"QueSize",76,1,CircularQueue,nullptr},
    {"QueVectU8New",87,1,QueueVector,nullptr},
    {"QueVectU8Put",96,3,QueueVector,nullptr},
    {"QueVectU8Del",132,1,QueueVector,nullptr},
    {"QueVectU8Get",140,2,QueueVector,nullptr},
    {"FifoU8New",155,2,Fifo,nullptr},
    {"FifoU8Del",167,1,Fifo,nullptr},
    {"FifoU8Ins",173,2,Fifo,nullptr},
    {"FifoU8Rem",190,2,Fifo,nullptr},
    {"FifoU8Peek",205,2,Fifo,nullptr},
    {"FifoU8Flush",219,1,Fifo,nullptr},
    {"FifoU8Cnt",227,1,Fifo,nullptr},
    {"FifoI64New",240,2,Fifo,nullptr},
    {"FifoI64Del",252,1,Fifo,nullptr},
    {"FifoI64Ins",258,2,Fifo,nullptr},
    {"FifoI64Rem",275,2,Fifo,nullptr},
    {"FifoI64Peek",290,2,Fifo,nullptr},
    {"FifoI64Flush",304,1,Fifo,nullptr},
    {"FifoI64Cnt",312,1,Fifo,nullptr},
};

struct CAlias {
  const char *name,*label;
  unsigned line;
  CSource source;
  bool published;
};
constexpr CAlias aliases[]{
    {"sys_heap_dbg","SYS_HEAP_DBG_FLAG",180,MemoryHeader,false},
    {"sys_heap_init_flag","SYS_HEAP_INIT_FLAG",181,MemoryHeader,false},
    {"sys_heap_init_val","SYS_HEAP_INIT_VAL",182,MemoryHeader,false},
    {"sys_mem_init_flag","SYS_MEM_INIT_FLAG",183,MemoryHeader,false},
    {"sys_mem_init_val","SYS_MEM_INIT_VAL",184,MemoryHeader,false},
    {"sys_staff_mode_flag","SYS_STAFF_MODE_FLAG",185,MemoryHeader,false},
    {"sys_var_init_flag","SYS_VAR_INIT_FLAG",186,MemoryHeader,false},
    {"sys_var_init_val","SYS_VAR_INIT_VAL",187,MemoryHeader,false},
    {"sys_code_bp","SYS_CODE_BP",190,MemoryPools,true},
    {"sys_data_bp","SYS_DATA_BP",191,MemoryPools,true},
    {"mem_heap_base","MEM_HEAP_BASE",194,MemoryInfo,false},
    {"mem_heap_limit","MEM_HEAP_LIMIT",195,MemoryInfo,false},
    {"mem_mapped_space","MEM_MAPPED_SPACE",196,MemoryInfo,false},
    {"mem_physical_space","MEM_PHYSICAL_SPACE",197,MemoryInfo,false},
};

static bool Source(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                   unsigned flags,CSource source,unsigned line,uint64_t link,uint64_t index)
{
  const auto &location=locations[source];
  const auto path=symbols.HeaderLink(name,flags,location.path+std::to_string(line));
  return link && ReadGuestName(vm,link)==path &&
         index && ReadGuestName(vm,index)==location.index;
}

static bool Match(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,21> &fun,std::set<std::string> &seen)
{
  for (const auto &entry:functions) {
    if (name!=entry.name)
      continue;
    const unsigned flags=FF_RET1|(entry.label ? FF__EXTERN : 0);
    Check(uint32_t(fun[2])==(HTT_FUN|HTF_PUBLIC) && !fun[5] && !fun[6] &&
              Source(vm,symbols,name,flags,entry.source,entry.line,fun[3],fun[4]) &&
              (fun[10]>>48)==flags && uint32_t(fun[17])==entry.argc &&
              fun[19]==symbols.exports.at(entry.label ? entry.label : entry.name) &&
              seen.insert(name).second,
          ("Invalid memory function "+name).c_str());
    return true;
  }
  return false;
}

static bool Alias(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  for (const auto &entry:aliases) {
    if (name!=entry.name)
      continue;
    Check(uint32_t(var[2])==(HTT_GLBL_VAR|(entry.published ? HTF_PUBLIC : 0)) &&
              Source(vm,symbols,name,0,entry.source,entry.line,var[3],var[4]) && !var[5] && !var[6] &&
              var[9]==GVF_ALIAS && var[15]==symbols.exports.at(entry.label) &&
              seen.insert(name).second,
          ("Invalid memory alias "+name).c_str());
    return true;
  }
  return false;
}
}
