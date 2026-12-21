#pragma once

// Definition lines come from Terry A. Davis's Kernel/KGlbls.HC.
// Kernel/KernelC.HH sets the help index and visibility for each name.
namespace GlobalHeaders {
// Kernel/StrA.HC defines a 512-bit table for each character class.
constexpr struct {
  const char *name;
  unsigned line;
} bitmaps[]{
    {"char_bmp_alpha",325},
    {"char_bmp_alpha_numeric",330},
    {"char_bmp_alpha_numeric_no_at",335},
    {"char_bmp_word",340},
    {"char_bmp_filename",345},
    {"char_bmp_dec_numeric",350},
    {"char_bmp_hex_numeric",353},
    {"char_bmp_white_space",356},
    {"char_bmp_non_eol_white_space",359},
    {"char_bmp_zero_cr_nl_cursor",362},
    {"char_bmp_zero_tab_cr_nl_cursor",365},
    {"char_bmp_zero_tab_cr_nl_cursor_dollar",368},
    {"char_bmp_macro",371},
    {"char_bmp_printable",376},
    {"char_bmp_displayable",381},
    {"char_bmp_safe_dollar",386},
    {"char_bmp_non_eol",391},
};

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

constexpr struct {
  const char *name,*source,*index;
  bool published,array;
} globals[]{
    {"cmp","Compiler/Compiler.PRJ.Z,16","Compiler",true,false},
    {"uasm","Compiler/Compiler.PRJ.Z,21","Debugging/Unassemble",false,false},
    {"mon_start_days1","Doc/Source/Kernel/KDate.HC.Z,3","Time/Date;Date",true,true},
    {"mon_start_days2","Doc/Source/Kernel/KDate.HC.Z,5","Time/Date;Date",true,true},
    {"old_ms","Doc/Source/Adam/Win.HC.Z,4","Windows",false,false},
    {"ext_ASCII_task","Doc/Source/Adam/Win.HC.Z,123","Windows",false,false},
    {"god","Doc/Source/Adam/God/GodExt.HC.Z,17","God",true,false},
    {"doldoc","Doc/Source/Adam/DolDoc/MakeDoc.HC.Z,31","DolDoc",true,false},
};
constexpr size_t count=std::size(imports)+std::size(bitmaps)+std::size(globals);

static bool Alias(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  for (const auto &entry:globals)
    if (name==entry.name) {
      Check(uint32_t(var[2])==(HTT_GLBL_VAR|(entry.published ? HTF_PUBLIC : 0)) &&
                var[3] && ReadGuestName(vm,var[3])=="FL:::/"+std::string(entry.source) &&
                var[4] && ReadGuestName(vm,var[4])==entry.index && !var[5] &&
                var[6] && ReadGuestName(vm,var[6])==name &&
                var[9]==(GVF_ALIAS|GVF_IMPORT|(entry.array ? GVF_ARRAY : 0)) &&
                (!entry.array || (var[8]==24 && var[14]==12)) &&
                var[15]==symbols.exports.at(name) && seen.insert(name).second,
            ("Invalid global "+name).c_str());
      return true;
    }
  if (name.starts_with("char_bmp_"))
    for (const auto &entry:bitmaps)
      if (name==entry.name) {
        Check(uint32_t(var[2])==(HTT_GLBL_VAR|HTF_PUBLIC) && var[3] &&
                  ReadGuestName(vm,var[3])=="FL:::/Doc/Source/Kernel/StrA.HC.Z,"+
                                             std::to_string(entry.line) &&
                  var[4] && ReadGuestName(vm,var[4])=="Char/BitMaps" && !var[5] && !var[6] &&
                  var[8]==64 && var[9]==(GVF_ARRAY|GVF_ALIAS) && var[10] && !var[11] &&
                  var[12] && var[14]==16 && var[15]==symbols.exports.at(name) &&
                  seen.insert(name).second,("Invalid character table "+name).c_str());
        return true;
      }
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
