#pragma once

// Inspect only the user task's own table. Adam can already have a
// definition with the same name, and HashFind would follow that link.
static bool OSTestHasFunction(CCharacterGraphicsTest &test,uint64_t task,std::string_view name)
{
  auto &vm=test.vm;
  const auto table=ReadPhysical<1>(vm,task+offsetof(CTask,hash_table))[0];
  if (!test.in_memory(table,sizeof(CHashTable)))
    return false;
  const auto header=ReadPhysical<4>(vm,table);
  if (header[1]>=65536 || !test.in_memory(header[3],8*(header[1]+1)))
    return false;
  auto entry=ReadPhysical<1>(vm,header[3]+8*(BootSymbolHash(name)&header[1]))[0];
  for (unsigned i=0;entry && i<256 && test.in_memory(entry,24);++i) {
    const auto hash=ReadPhysical<3>(vm,entry);
    if ((hash[2]&HTG_TYPE_MASK)==HTT_FUN && test.in_memory(hash[1],name.size()+1) &&
        ReadGuestName(vm,hash[1])==name)
      return true;
    entry=hash[0];
  }
  return false;
}

static std::vector<uint64_t> OSTestTasks(CCharacterGraphicsTest &test,uint64_t adam)
{
  std::vector<uint64_t> result;
  auto task=adam;
  while (result.size()<128 && test.in_memory(task,sizeof(CTask)) &&
         std::find(result.begin(),result.end(),task)==result.end()) {
    result.push_back(task);
    task=ReadPhysical<1>(test.vm,task+offsetof(CTask,next_task))[0];
  }
  return result;
}
