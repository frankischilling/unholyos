#pragma once

namespace TaskHeaders {
struct CTaskBinding {
  const char *name,*symbol,*source;
  uint32_t type;
  uint16_t flags;
};
constexpr CTaskBinding task_bindings[]{
  {"adam_task","adam_task","KGlbls.HC.Z,8",HTT_GLBL_VAR,GVF_ALIAS},
  {"sys_num_spawned_tasks","sys_num_spawned_tasks","KGlbls.HC.Z,9",HTT_GLBL_VAR,GVF_ALIAS},
  {"cpu_structs","SYS_CPU_STRUCTS","KernelB.HH,238",HTT_GLBL_VAR,GVF_ALIAS},
  {"mp_cnt","SYS_MP_CNT","KernelB.HH,239",HTT_GLBL_VAR,GVF_ALIAS},
  {"mp_cnt_initial","SYS_MP_CNT_INITIAL","KernelB.HH,240",HTT_GLBL_VAR,GVF_ALIAS},
  {"mp_cnt_lock","SYS_MP_CNT_LOCK","KernelB.HH,241",HTT_GLBL_VAR,GVF_ALIAS},
  {"sys_semas","SYS_SEMAS","KernelB.HH,242",HTT_GLBL_VAR,GVF_ALIAS|GVF_ARRAY},
  {"TaskContextRestore","_TASK_CONTEXT_RESTORE","Sched.HC.Z,283",HTT_FUN,FF__EXTERN},
  {"TaskEndNow","_TASK_END_NOW","Sched.HC.Z,285",HTT_FUN,FF__EXTERN},
  {"InputFilterTask","InputFilterTask","SerialDev/Message.HC.Z,1",HTT_FUN,0},
  {"SysSymImportsResolve","SysSymImportsResolve","KLoad.HC.Z,55",HTT_FUN,FF_RET1},
  {"TSSBusy","TSSBusy","MultiProc.HC.Z,71",HTT_FUN,FF_RET1},
  {"MPInt","MPInt","MultiProc.HC.Z,132",HTT_FUN,FF_RET1},
  {"MPIntAll","MPIntAll","MultiProc.HC.Z,149",HTT_FUN,FF_RET1},
  {"MPNMInt","MPNMInt","MultiProc.HC.Z,159",HTT_FUN,0},
  {"MPHalt","MPHalt","MultiProc.HC.Z,164",HTT_FUN,0},
  {"CoreAPSethTask","CoreAPSethTask","MultiProc.HC.Z,194",HTT_FUN,0},
  {"JobQue","JobQue","MultiProc.HC.Z,213",HTT_FUN,FF_RET1},
  {"SpawnQue","SpawnQue","MultiProc.HC.Z,247",HTT_FUN,FF_RET1},
  {"Core0StartMP","Core0StartMP","MultiProc.HC.Z,283",HTT_FUN,0},
  {"TaskKillDying","TaskKillDying","KTask.HC.Z,528",HTT_FUN,0},
  {"JobDel","JobDel","Job.HC.Z,1",HTT_FUN,FF_RET1},
  {"JobResScan","JobResScan","Job.HC.Z,164",HTT_FUN,FF_RET1},
  {"JobResGet","JobResGet","Job.HC.Z,199",HTT_FUN,FF_RET1},
  {"TaskWait","TaskWait","Job.HC.Z,221",HTT_FUN,FF_RET1},
};

static bool Match(CMonitor &vm,const CBootSymbols &symbols,std::set<std::string> &found,
                  const std::string &name,uint32_t type,uint64_t source,
                  uint64_t address,uint64_t flags,uint64_t import_name)
{
  for (const auto &binding:task_bindings)
    if (name==binding.name && type==binding.type) {
      const std::string root=std::string_view(binding.source).starts_with("KernelB.")
                                 ? "FL:::/Kernel/" : "FL:::/Doc/Source/Kernel/";
      Check(source && ReadGuestName(vm,source)==root+binding.source &&
                address==symbols.exports.at(binding.symbol) &&
                flags==binding.flags && !import_name && found.insert(name).second,
            ("Invalid task binding "+name).c_str());
      return true;
    }
  return false;
}
}
