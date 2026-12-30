#pragma once

// Inspect only the user task's own table. Adam can already have a
// definition with the same name, and HashFind would follow that link.
static uint64_t OSTestSymbol(CCharacterGraphicsTest &test,uint64_t task,
                             std::string_view name,uint64_t type)
{
  auto &vm=test.vm;
  const auto table=ReadPhysical<1>(vm,task+offsetof(CTask,hash_table))[0];
  if (!test.in_memory(table,sizeof(CHashTable)))
    return 0;
  const auto header=ReadPhysical<4>(vm,table);
  if (header[1]>=65536 || !test.in_memory(header[3],8*(header[1]+1)))
    return 0;
  auto entry=ReadPhysical<1>(vm,header[3]+8*(BootSymbolHash(name)&header[1]))[0];
  for (unsigned i=0;entry && i<256 && test.in_memory(entry,24);++i) {
    const auto hash=ReadPhysical<3>(vm,entry);
    if ((hash[2]&HTG_TYPE_MASK)==type && test.in_memory(hash[1],name.size()+1) &&
        ReadGuestName(vm,hash[1])==name)
      return entry;
    entry=hash[0];
  }
  return 0;
}

static bool OSTestHasFunction(CCharacterGraphicsTest &test,uint64_t task,std::string_view name)
{
  return OSTestSymbol(test,task,name,HTT_FUN)!=0;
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

// Strut.HC clears ode in CleanUp. SettingsPop calls Cd before it restores
// draw_it, and DrvUnlock can yield to the window manager during that call.
// Both DVDs then stop at the first mass read in DrawIt.
struct CStrutExit {};

static bool OSTestStrutExit(CCharacterGraphicsTest &test,uint64_t task,uint64_t winmgr)
{
  auto &vm=test.vm;
  if (ReadPhysical<1>(vm,task+offsetof(CTask,task_signature),'w')[0]!=TASK_SIGNATURE_VAL ||
      ReadPhysical<1>(vm,task+offsetof(CTask,next_settings))[0])
    return false;
  const auto draw=ReadPhysical<1>(vm,task+offsetof(CTask,draw_it))[0];
  const auto rip=ReadPhysical<1>(vm,winmgr+offsetof(CTask,rip))[0];
  if (!test.in_memory(draw,64) || rip!=draw+0x3F)
    return false;
  const auto head=task+offsetof(CTask,srv_ctrl)+offsetof(CJobCtrl,next_waiting);
  const auto job=ReadPhysical<1>(vm,head)[0];
  if (job==head || !test.in_memory(job,sizeof(CJob)) ||
      ReadPhysical<1>(vm,job+offsetof(CJob,job_code))[0]!=JOBT_MSG ||
      ReadPhysical<1>(vm,job+offsetof(CJob,msg_code))[0]!=MSG_KEY_UP ||
      ReadPhysical<1>(vm,job+offsetof(CJob,aux1))[0]!=CH_SHIFT_ESC ||
      ReadPhysical<1>(vm,job+offsetof(CJob,aux2))[0] ||
      !OSTestHasFunction(test,task,"Strut"))
    return false;
  const auto fn=OSTestSymbol(test,task,"DrawIt",HTT_FUN);
  const auto var=OSTestSymbol(test,task,"ode",HTT_GLBL_VAR);
  if (!test.in_memory(fn,sizeof(CHashFun)) || !test.in_memory(var,sizeof(CHashGlblVar)) ||
      ReadPhysical<1>(vm,fn+offsetof(CHashFun,exe_addr))[0]!=draw)
    return false;
  const auto data=ReadPhysical<1>(vm,var+offsetof(CHashGlblVar,data_addr))[0];
  if (!test.in_memory(data,8) || ReadPhysical<1>(vm,data)[0])
    return false;
  std::cerr<<"Strut exit with ode=NULL, Shift-Esc release pending and no saved settings. "
           <<"WinMgr RIP 0x"<<std::hex<<rip<<", DrawIt 0x"<<draw
           <<", task 0x"<<task<<std::dec<<std::endl;
  return true;
}
