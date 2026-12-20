#pragma once

static uint32_t ReadRAMBootEntry(CMonitor &vm,const fs::path &run)
{
  const auto entry=run/"ram-entry.bin";
  // Native CRAMBoot.entry is 5284 bytes into the image loaded at 0x7C00.
  vm.Command(R"({"execute":"pmemsave","arguments":{"val":37028,"size":4,"filename":")"+
             entry.string()+R"("}})");
  const auto bytes=FileRead(entry);
  Check(bytes.size()==4,"Missing native RAM boot entry");
  return ReadLE(bytes,0,4);
}

static Bytes WaitRAMBootHandoff(CMonitor &vm,const fs::path &handoff,size_t size=8)
{
  vm.ResetDeadline(15s);
  for (unsigned attempt=0;attempt<120;attempt++) {
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":31780,"size":)"+
               std::to_string(size)+R"(,"filename":")"+handoff.string()+R"("}})");
    auto bytes=FileRead(handoff);
    if (bytes.size()==size && ReadLE(bytes,0,4)==2 && !ReadLE(bytes,4,4))
      return bytes;
    std::this_thread::sleep_for(100ms);
  }
  throw std::runtime_error("The kernel did not enter with RAM boot source and block zero");
}

static int TestBootRAM(char **argv,std::string_view mode)
{
  const fs::path dir=fs::absolute(argv[4]);
  const bool hd=mode=="--boot-ram-hd";
  const bool reference=mode=="--boot-ram-reference";
  const std::string_view prompt=hd?"D:/Home>":"T:/Home>";
  try {
    for (const char *cpus : {"1","4"}) {
      const auto run=dir/cpus,serial=run/"serial.log";
      fs::create_directories(run);
      const fs::path media=argv[3];
      CMonitor vm(argv[2],hd?fs::path{}:media,run,"pc","512",false,
                  hd?media:fs::path{},false,reference,false,{},cpus);
      vm.Connect();
      if (hd)
        ChooseHDBoot(vm,run);
      std::string boot=reference?"":vm.Boot(serial);
      if (!reference)
        VerifyNativeBootStorage(boot);
      CCharacterGraphicsTest test{vm,run,boot,reference,false,false,false,
                                  false,false,false,false,false,{}, {},
                                  0x20000000,{},CStockStartup::None,
                                  CDesktopTest::None};
      test.WaitDesktop(prompt);
      test.cmd("WinMax;DocClear(,1);");
      test.cmd(R"(BootRAM("::/MissingKernel.BIN.C");)");
      if (!reference) {
        test.cmd(R"(BootRAM("::/Compiler/OpCodes.DD");)");
        test.enter_setup(R"(BootRAM("::/Compiler/Compiler.BIN");"Rejected module %d\n",42;)");
        test.wait_text("Rejected module 42");
      }
      test.enter_setup(R"("Kernel source %d\n",sys_boot_src.u16[0];)");
      test.wait_text(hd?"source 3":"source 4");
      test.snapshot("before");
      if (hd) {
        test.cmd(R"(Once("Print(\"RAM Once passed\\n\");");)");
        test.cmd(R"(ExeFile("::/Demo/OnceDemo.HC");)");
        test.wait_text("Reboot");
      }
      const auto offset=reference?0:fs::file_size(serial);
      if (hd)
        test.key("y");
      else
        test.cmd(R"(BootRAM("::/0000Boot/0000Kernel.BIN.C");)");
      if (reference) {
        WaitRAMBootHandoff(vm,run/"boot-source.bin");
        vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
                   (run/"after.ppm").string()+R"("}})");
        std::cout<<"TempleOS entered RAM boot with "<<cpus<<" vCPU(s)\n";
        vm.Quit();
        continue;
      }
      vm.ResetDeadline(80s);
      boot=vm.Boot(serial,offset);
      VerifyNativeBootStorage(boot);
      Check(boot.find("source 0x0000000000000002, shift 0x0000000000000000")!=
            std::string::npos,"Incorrect RAM boot handoff");
      test.WaitDesktop(prompt);
      if (hd)
        test.wait_text("RAM Once passed");
      test.cmd(R"("RAM complete %d %d %d\n",sys_boot_src.u16[0],mp_cnt,6*7;)");
      test.wait_text(std::string("RAM complete 2 ")+cpus+" 42");
      test.snapshot("after");
      if (!hd) {
        const auto old_entry=ReadRAMBootEntry(vm,run);
        const auto second_offset=fs::file_size(serial);
        test.cmd(R"(BootRAM("::/WarmKernel.BIN.C");)");
        vm.ResetDeadline(80s);
        boot=vm.Boot(serial,second_offset);
        VerifyNativeBootStorage(boot);
        test.WaitDesktop(prompt);
        Check(old_entry+16==ReadRAMBootEntry(vm,run),
              "Replacement kernel did not skip the old entry address");
        const auto traps=ReadPhysical<2>(vm,old_entry);
        Check(traps[0]==0xCCCCCCCCCCCCCCCC && traps[1]==traps[0],
              "Replacement kernel did not trap the old entry address");
        test.cmd(R"("RAM again %d %d\n",sys_boot_src.u16[0],Bt(&sys_run_level,RLf_VGA);)");
        test.wait_text("RAM again 2 1");
      }
      vm.Quit();
      std::cout<<"BootRAM regained "<<prompt<<" with "<<cpus<<" vCPU(s)\n";
    }
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
