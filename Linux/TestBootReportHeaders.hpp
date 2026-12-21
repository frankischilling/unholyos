#pragma once

namespace ReportHeaders {
struct CReportSymbol {
  const char *name;
  unsigned line,argc;
  bool is_public;
  const char *help;
};
static constexpr const char *processor="Info;Time/CPU Cycles;Processor",
                            *symbols="Info;Hash/System;Cmd Line (Typically)";
static constexpr CReportSymbol reports[]{
    {"CCPURep",2,0,false,processor}, {"MPCPURep",10,1,false,processor},
    {"CPURep",26,1,true,processor}, {"CWho",2,0,false,symbols},
    {"HashEntriesCompare",8,2,false,symbols}, {"HashEntriesCompare2",18,2,false,symbols},
    {"HelpIndexCnt",31,2,false,symbols}, {"HelpIndexStr",46,2,false,symbols},
    {"HelpComment",70,3,false,symbols},
    {"HashEntriesCompare3",130,2,false,symbols}, {"Who",149,4,true,symbols},
    {"HashDepthRep",328,1,true,"Info;Hash;Cmd Line (Typically)"},
    {"DocHelpIdx",358,2,true,"Help System"}, {"PopUpHelpIndex",363,2,true,"Help System"},
    {"MapFileLoad",372,1,true,"Hash/System"}};

static void Declaration(CMonitor &vm,std::set<std::string> &report_symbols,
                        const std::string &name,const std::string &link,
                        uint64_t index,uint32_t type,uint32_t argc)
{
  for (const auto &entry:reports)
    if (name==entry.name) {
      const auto path=name.ends_with("CPURep") ? "CPURep" : "AHash";
      Check(link==std::string("FL:::/Doc/Source/Adam/")+path+".HC.Z,"+
                      std::to_string(entry.line) &&
                index && ReadGuestName(vm,index)==entry.help &&
                type==((entry.argc ? HTT_FUN : HTT_CLASS)|(entry.is_public ? HTF_PUBLIC : 0)) &&
                argc==entry.argc && report_symbols.insert(name).second,
            ("Invalid report declaration "+name).c_str());
      return;
    }
  Check(false,("Unexpected report declaration "+name).c_str());
}

constexpr char profiler[]="Debugging/Profiler;Profiler;Cmd Line (Typically)/Profiler";
constexpr char profile_source[]="FL:::/Adam/Opt/Utils/Profiler.HC,";
constexpr struct {
  const char *name;
  int line;
} globals[]{
    {"pf_jiffy_start",5}, {"pf_jiffy_end",5}, {"pf_array",6}, {"pf_cpu",7},
    {"pf_buf_in_ptr",8}, {"pf_depth",8}, {"pf_prof_active",9}};

static bool ProfileAlias(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                         const std::array<uint64_t,17> &var,std::set<std::string> &seen)
{
  for (const auto &entry:globals)
    if (name==entry.name) {
      Check(uint32_t(var[2])==HTT_GLBL_VAR && var[3] &&
                ReadGuestName(vm,var[3])==profile_source+std::to_string(entry.line) &&
                var[4] && ReadGuestName(vm,var[4])==profiler && !var[5] &&
                var[6] && ReadGuestName(vm,var[6])==name && var[8]==8 &&
                var[9]==(GVF_ALIAS|GVF_IMPORT) && var[15]==symbols.exports.at(name) &&
                seen.insert(name).second,
            ("Invalid profiler global "+name).c_str());
      return true;
    }
  return false;
}
}
