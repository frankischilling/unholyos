#pragma once

#include "../Kernel/KernelA.UHPP"

static_assert(sizeof(CMemBlk)==24 && offsetof(CMemBlk,mb_signature)==16 &&
              offsetof(CMemBlk,pags)==20 && offsetof(CMemUsed,hc)==0 &&
              offsetof(CMemUsed,size)+sizeof(int64_t)==sizeof(CMemUsed) &&
              offsetof(CTask,data_heap)==0x28);

// TaskStkNew uses all of the data heap allocation after its stack record.
// Check the underlying page count too. MemPagAlloc can return a larger block.
template<class ReadWord>
static bool ValidTaskStack(uint64_t task,uint64_t requested,ReadWord word)
{
  const auto heap=word(task+offsetof(CTask,data_heap));
  const auto stk=word(task+offsetof(CTask,stk));
  if (!heap || stk<sizeof(CMemBlk)+sizeof(CMemUsed))
    return false;
  const auto used=stk-sizeof(CMemUsed);
  const auto block=used-sizeof(CMemBlk);
  if (block&(MEM_PAG_SIZE-1))
    return false;
  const auto header=word(block+offsetof(CMemBlk,mb_signature));
  const auto bytes=(header>>32)*MEM_PAG_SIZE;
  constexpr auto overhead=sizeof(CMemBlk)+sizeof(CMemUsed)+sizeof(CTaskStk);
  return uint32_t(header)==MBS_USED_SIGNATURE_VAL && bytes>=requested+overhead &&
      word(used+offsetof(CMemUsed,hc))==heap &&
      word(used+offsetof(CMemUsed,size))==bytes-sizeof(CMemBlk) &&
      word(stk+offsetof(CTaskStk,stk_size))==bytes-overhead;
}
