#pragma once

// TS executes this registry branch once per stage. A host poll can miss
// short reports and several applications clear the shared progress bars.
static void VerifyOSTestDisk(CCharacterGraphicsTest &test)
{
  test.enter_setup(R"(U8 *load_bin="::/Compiler/Compiler.BIN.Z";)");
  test.cmd(R"hc("Suite disk %d %d %d\n",mp_cnt,!!DrvIsWritable(':'),!!FileFind(load_bin);)hc");
  test.wait_text("Suite disk 4 1 0");
  test.cmd(R"(RegWrite("TempleOS/XCaliber","I64 best_score=0;\nI64 msg_flags=3;\n");)");
  // Report LoadTest's output in the calling task. Typing another command
  // after the last stage can race the terminal's return to the prompt.
  test.enter_setup("U0 TSFinish(I64 n){I64 size;");
  test.enter_setup("U8 *p=FileRead(load_bin,&size);");
  test.enter_setup(R"("LOADBIN %X %X %X\n",p,size,Fs;"TS calls %d DONE\n",n;})");
  test.enter_setup("I64 tsc=0,tslog[172];");
  test.enter_setup(R"(U8 *tskey="TempleOS/OSTestSuite";)");
  test.enter_setup(R"(RegWrite(tskey,"if(tsc<172)tslog[tsc++]=ts_i;\n");)");
  test.cmd(R"("TSLOG %X %X %X\n",&tsc,tslog,Fs;)");
  constexpr uint64_t stages=171;
  const auto [count,entries,owner]=test.addresses("TSLOG ",{8,8*(stages+1),sizeof(CTask)});
  Check(ReadPhysical<1>(test.vm,owner)[0]==owner,"Missing OSTestSuite owner");
  test.vm.ResetDeadline(1200s);
  test.enter_setup(R"(ExeFile("::/Misc/OSTestSuite.HC");TSFinish(ts_i);)");
  uint64_t seen=0;
  auto changed=Clock::now();
  while (Clock::now()-changed<120s) {
    const auto n=ReadPhysical<1>(test.vm,count)[0];
    Check(n>=seen && n<=stages,"Invalid OSTestSuite registry count");
    if (n!=seen) {
      seen=n;
      changed=Clock::now();
      std::cout<<"OSTestSuite entered stage "<<n-1<<std::endl;
    }
    if (n==stages) {
      const auto screen=test.visible(test.capture());
      if (screen.find("TS calls 171 DONE")!=screen.npos) {
        Check(screen.find("Elapsed Time:")!=screen.npos &&
              ReadPhysical<1>(test.vm,count)[0]==stages,
              "Missing final elapsed report or extra registry entry");
        const auto bytes=CaptureCompilerMemory(test.vm,test.dir/"stages.bin",entries,8*stages);
        for (uint64_t i=0;i<stages;i++)
          if (ReadLE(bytes,8*i,8)!=i+1)
            throw std::runtime_error("Wrong OSTestSuite entry at stage "+std::to_string(i));
        const auto log=ReadText(test.dir/"serial.log");
        Check(log.find("Except:OutMem")==log.npos && log.find("Bin Not Found")==log.npos,
              "Allocation or attachment failure during OSTestSuite");
        // GlblVars has a syntax error on the stock DVD as well.
        const auto error=log.find("Except:Compiler:");
        Check(error!=log.npos && log.find("Except:Compiler:",error+1)==log.npos,
              "Unexpected number of compiler exceptions during OSTestSuite");
        test.snapshot("ostest-disk-completed");
        CheckLoadTestModule(test,owner);
        std::cout<<"Original OSTestSuite returned after all 171 registry entries\n";
        return;
      }
    }
    std::this_thread::sleep_for(100ms);
  }
  test.capture();
  test.snapshot("ostest-disk-stalled");
  std::ofstream(test.dir/"registers.txt")<<test.vm.Hmp("info cpus")<<'\n'
                                        <<test.vm.Hmp("info registers")<<'\n';
  throw std::runtime_error("OSTestSuite stalled after "+std::to_string(seen)+" registry entries");
}
