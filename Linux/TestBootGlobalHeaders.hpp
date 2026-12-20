#pragma once

// Definition lines come from Terry A. Davis's Kernel/KGlbls.HC.
// Kernel/KernelC.HH sets the help index and visibility for each name.
namespace GlobalHeaders {
constexpr struct {
  const char *name;
  unsigned line;
  const char *index;
  bool published;
} imports[]{
    {"sys_macro_head",4,"Keyboard Devices/System;Char/System",false},
    {"sys_macro_task",5,"Keyboard Devices/System;Char/System",false},
    {"sys_clip_doc",6,"DolDoc/Clip",true},
    {"sys_winmgr_task",11,"Task",false},
    {"sys_task_being_scrn_updated",11,"Task",false},
    {"rev_bits_table",12,"Bit",true},
    {"set_bits_table",13,"Bit",true},
    {"local_time_offset",14,"Time/Date/CDate;Date/CDate",true},
    {"sys_os_version",16,"Misc",true},
    {"acd",18,"AutoComplete/Dictionary",true},
    {"ac",19,"AutoComplete",true},
    {"blkdev",20,"File/System",true},
    {"cnts",21,"Time/CPU Cycles;Time/HPET;Time/Jiffies",true},
    {"dbg",22,"Debugging",true},
    {"dev",23,"Devices;Memory/Page Tables",true},
    {"text",30,"Char;Debugging/Raw Output;TextBase Layer/Char",true},
    {"fp_getstr2",32,"Keyboard Devices;Char/Input;StdIn",false},
    {"fp_update_ctrls",33,"Task/Misc",false},
    {"fp_doc_put",34,"DolDoc/Task;StdOut/Task",false},
    {"fp_set_std_palette",35,"Graphics/Color",false},
};

static bool Alias(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  for (const auto &entry:imports)
    if (name==entry.name) {
      const bool callback=name.starts_with("fp_");
      Check(uint32_t(var[2])==(HTT_GLBL_VAR|(entry.published ? HTF_PUBLIC : 0)) &&
                var[3] && ReadGuestName(vm,var[3])==
                    "FL:::/Doc/Source/Kernel/KGlbls.HC.Z,"+std::to_string(entry.line) &&
                var[4] && ReadGuestName(vm,var[4])==entry.index && !var[5] &&
                var[6] && ReadGuestName(vm,var[6])==name &&
                var[9]==(GVF_ALIAS|GVF_IMPORT|(callback ? GVF_FUN : 0)) &&
                bool(var[11])==callback && var[15]==symbols.exports.at(name) &&
                seen.insert(name).second,
            ("Invalid kernel global "+name).c_str());
      return true;
    }
  return false;
}
}
