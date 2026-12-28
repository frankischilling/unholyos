#pragma once

static size_t CheckStartupReport(std::string_view serial,std::string_view prefix,bool logged)
{
  auto report=serial.find(prefix);
  Check(report!=serial.npos,"Missing startup exception");
  if (logged) {
    Check(serial.substr(report+prefix.size()).starts_with("0x"),"Missing serial caller trace");
    report=serial.find(prefix,report+prefix.size());
    Check(report!=serial.npos,"Adam did not print the exception before server startup");
  }
  const auto start=report+prefix.size();
  const auto fields=serial.substr(start,serial.find_first_of("\r\n",start)-start);
  Check(!fields.starts_with("0x") && fields.find("+0x")!=fields.npos &&
        std::count(fields.begin(),fields.end(),':')==5 &&
        serial.find(prefix,start)==serial.npos,
        "Expected one symbolic exception report with six caller slots");
  return report;
}

static void CheckStartupServer(CMonitor &vm)
{
  const auto level=ReadPhysical<1>(vm,ReadBootExport(vm,"SYS_RUN_LEVEL"),'w')[0];
  constexpr auto mask=RLF_COMPILER|RLF_HOME|RLF_ADAM_SERVER;
  Check((level&mask)==(RLF_COMPILER|RLF_ADAM_SERVER),
        "Expected Adam's server to start without Home");
}

static int TestStartupSpawn(char **argv)
{
  auto dir=fs::absolute(argv[4]);
  try {
    fs::create_directories(dir);
    CMonitor vm(argv[2],argv[3],dir,"pc","512",false,{},false,true);
    vm.ResetDeadline(90s);
    vm.Connect();
    auto boot=vm.Boot(dir/"serial.log");
    auto returned=boot.find("Original StartOS.HC returned");
    Check(returned!=boot.npos && boot.find("Local spawn FF DONE")<returned,
          "Adam did not finish its local spawn request during startup");
    Check(boot.find("Spawn callers 7 0 DONE")<returned,
          "The early task exception lost a caller before the source maps loaded");
    CheckStartupServer(vm);
    vm.Quit();
    std::cout<<"Adam queued its CPU 0 request and collected the task before server startup.\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}

static void ResumeStartupDebugger(CMonitor &vm,std::string_view command="G;")
{
  const auto level=ReadBootExport(vm,"SYS_RUN_LEVEL");
  Check(!(ReadPhysical<1>(vm,level,'w')[0]&RLF_ADAM_SERVER),
        "Adam started serving jobs before G");
  auto tap=[&](const std::string &key) { TapGuestKey(vm,key,15ms,50ms); };
  GuestTextKeys(command,tap);
  tap("ret");
}

static int TestInvalidStartupGlobal(CMonitor &vm,const fs::path &serial)
{
  const auto prompt=vm.WaitSerial(serial,"T:/>");
  const auto invalid=prompt.find("Invalid bootstrap global alias");
  const auto debug=prompt.find("TempleOS Debugger",invalid);
  Check(prompt.find("Type \"Fix;\"",debug)!=prompt.npos &&
        prompt.find("Except:Compiler:")==prompt.npos,
        "Expected the raw debugger before the first header");
  // Before KernelC.HH the bare G expression returns its export address.
  ResumeStartupDebugger(vm,"extern U0i G(I64i ip,I64i t);G(0x7FFFFFFFFFFFFFFF,0);");
  const auto output=vm.Boot(serial,prompt.size());
  const auto report=CheckStartupReport(output,"Except:Compiler:",true);
  Check(output.find("Exit Dbg")<report &&
        output.find("Original StartOS.HC returned")==output.npos,
        "StartOS did not reject the mismatched graphics record");
  CheckStartupServer(vm);
  vm.Quit();
  std::cout<<"Rejected a one-byte declaration for the shared graphics record\n";
  return 0;
}

static int TestStartupExceptions(char **argv)
{
  const auto dir=fs::absolute(argv[8]);
  try {
    constexpr const char *names[]{"break","throw","zero","panic","lex"};
    for (int i=0;i<5;i++) {
      const auto run=dir/names[i];
      fs::create_directories(run);
      const auto serial=run/"serial.log";
      CMonitor vm(argv[2],argv[3+i],run,"pc","512",false,{},false,true);
      vm.ResetDeadline(90s);
      vm.Connect();
      if (!i) {
        const auto boot=vm.Boot(serial);
        CheckStartupReport(boot,"Except:Break:",true);
        Check(boot.find("TempleOS Debugger")==boot.npos &&
              boot.find("Unreachable startup code")==boot.npos,
              "ExePutS did not catch the startup Break");
      } else if (i==4) {
        const auto prompt=vm.WaitSerial(serial,"T:/>");
        const auto phase=prompt.find("Note: Still in boot phase.");
        const auto error=prompt.find("Undefined identifier at",phase);
        const auto fix=prompt.find("Type \"Fix;\"",error);
        Check(fix!=prompt.npos && prompt.find("TempleOS Debugger")!=prompt.npos &&
              prompt.find("Except:Compiler:")==prompt.npos,
              "LexExcept did not enter the debugger before throwing");
        ResumeStartupDebugger(vm);
        const auto boot=vm.Boot(serial,prompt.size());
        const auto report=CheckStartupReport(boot,"Except:Compiler:",true);
        Check(boot.find("Except:Compiler:&LexExcept+0x",report)==report &&
              boot.find(":PrsStmt+0x0000:&LexStmt2Bin+0x0000:&ExeCmdLine+0x0000:0:0",
                        report)!=boot.npos,
              "LexExcept lost the compiler callers on the way out of Dbg");
        Check(boot.find("Exit Dbg")<boot.find("Except:Compiler:") &&
              boot.find("Original StartOS.HC returned")==boot.npos &&
              boot.find("Unreachable startup code")==boot.npos,
              "G did not resume the startup compiler exception");
      } else if (i==3) {
        const auto prompt=vm.WaitSerial(serial,"T:/Home>");
        const auto report=CheckStartupReport(prompt,"Except:Child:",false);
        Check(prompt.find("Except:Child:&StartupWorker+0x",report)==report &&
              prompt.find("Task \"Startup worker\"",report)!=prompt.npos &&
              prompt.find("Fault:0x32 Dbg",report)!=prompt.npos &&
              prompt.find("!!! Unhandled Exception !!!",report)!=prompt.npos,
              "Unhandled startup task did not enter Panic");
        ResumeStartupDebugger(vm);
        const auto boot=vm.Boot(serial,prompt.size());
        Check(boot.find("Exit Dbg")!=boot.npos &&
              boot.find("Startup worker resumed 4")!=boot.npos &&
              boot.find("Original StartOS.HC returned")!=boot.npos,
              "G did not resume the startup task and restore its console state");
      } else {
        const auto prompt=vm.WaitSerial(serial,"T:/>");
        const auto report=CheckStartupReport(prompt,i==1?"Except:BootTest:":"Except::",false);
        Check(prompt.find("Fault:0x32 Dbg",report)!=prompt.npos &&
              prompt.find("TempleOS Debugger",report)!=prompt.npos &&
              prompt.find("Unreachable startup code")==prompt.npos,
              "KMain did not report the startup exception before opening the debugger");
        const auto task=ReadPhysical<1>(vm,ReadBootExport(vm,"adam_task"))[0];
        const auto tag=ReadPhysical<1>(vm,task+offsetof(CTask,except_ch))[0];
        Check(tag==(i==1?0x74736554746F6F42ULL:0),"Wrong startup exception tag");
        const auto raw=ReadBootExport(vm,"text")+offsetof(CTextGlbls,raw_flags);
        Check(!(ReadPhysical<1>(vm,raw)[0]&RWF_IN_DOLLAR),"Startup left a dollar command open");
        ResumeStartupDebugger(vm);
        const auto boot=vm.Boot(serial,prompt.size());
        Check(boot.find("Exit Dbg")!=boot.npos && boot.find("Unreachable startup code")==boot.npos,
              "G did not resume KMain after the failed script");
        const auto flags=ReadPhysical<1>(vm,task+offsetof(CTask,display_flags),'w')[0];
        Check(!(flags&(DISPLAYF_NOT_RAW|DISPLAYF_SILENT)),"Startup lost raw console output");
      }
      CheckStartupServer(vm);
      vm.Quit();
    }
    std::cout<<"ExePutS caught Break. G resumed KMain, a startup task and LexExcept.\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
