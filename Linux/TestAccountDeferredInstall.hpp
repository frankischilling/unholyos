#pragma once

static void QueueAccountInstall(const char *qemu,const fs::path &disk,
                                const fs::path &dir)
{
  fs::create_directory(dir);
  CMonitor vm(qemu,{},dir,"pc","512",false,disk,true);
  vm.Connect();
  ChooseHDBoot(vm,dir,'C');
  const auto boot=vm.Boot(dir/"serial.log");
  auto test=OriginalKernelTerminal(vm,dir,boot,false);
  WaitDistroDesktop(test,"Take Tour(y or n)?");
  test.key("n");
  test.wait_text("Take Tour(y or n)? NO");
  test.wait_text("C:/Home>");
  test.cmd(R"(WinMax;AutoComplete(0);"Ready %d\n",6*7;)");
  test.wait_text("Ready 42");
  test.cmd(R"("Projects %d %d\n",FileFind("/Compiler/Compiler.PRJ"),FileFind("/Kernel/Kernel.PRJ");)");
  test.wait_text("Projects 1 1");
  test.cmd(R"("Account before %d DONE\n",FileFind("~/TOS/TOSDistro.HC.Z");)");
  test.wait_text("Account before 0 DONE");
  test.cmd("ins_reg.host_vm=VM_QEMU;TOSStdIns;");
  WaitPostInstallStart(test, false, true);
  DeclinePostInstallExtras(test, true);
  test.wait_text("C:/Home>");
  test.cmd(R"("Account after %d DONE\n",FileFind("~/TOS/TOSDistro.HC.Z");)");
  test.wait_text("Account after 1 DONE");
  test.cmd(R"(U8 *queued=FileRead("~/Registry.HC");)");
  test.cmd(R"("Queued %d DONE\n",queued && StrFind("TOSBootHDIns;",queued);Free(queued);)");
  test.wait_text("Queued 1 DONE");
  test.snapshot("queued");
  vm.Quit();
}

static void RunAccountInstall(const char *qemu,const fs::path &disk,
                              const fs::path &dir)
{
  fs::create_directory(dir);
  CMonitor vm(qemu,{},dir,"pc","512",false,disk,true);
  vm.Connect();
  ChooseHDBoot(vm,dir,'C');
  const auto boot=vm.Boot(dir/"serial.log");
  auto test=OriginalKernelTerminal(vm,dir,boot,false);
  test.base=ReadPhysical<1>(vm,ReadBootExport(vm,"gr")+offsetof(CGrGlbls,text_base))[0];
  vm.ResetDeadline(180s);
  const auto cells=test.wait([&](const auto &c) {
    const auto screen=test.visible(c);
    return screen.find("C:/>")!=screen.npos ||
           screen.find("Compiler Parse Error")!=screen.npos ||
           screen.find("Exception")!=screen.npos;
  },"The queued account installer did not return to the terminal",3500);
  const auto screen=test.visible(cells);
  std::ofstream(dir/"guest.txt")<<screen;
  Check(screen.find("Errs:0 Warns:0 Code:")!=screen.npos &&
        screen.find("Modifying partition boot record.")!=screen.npos &&
        screen.find("C:/>")!=screen.npos,"The queued account installer failed");
  // The first two boots exercise the native post-install commands. The
  // guest-built TempleOS kernel needs its own startup script at the root.
  test.cmd(R"("Installed startup %d DONE\n",Copy("C:/0000Boot/StartOS.HC","C:/StartOS.HC");)");
  test.wait_text("Installed startup 1 DONE");
  test.snapshot("installed");
  vm.Quit();
}

static void BootDeferredAccount(const char *qemu,const fs::path &disk,
                                const fs::path &dir)
{
  fs::create_directory(dir);
  CMonitor vm(qemu,{},dir,"pc","512",false,disk);
  vm.Connect();
  ChooseHDBoot(vm,dir,'C');
  const auto screen=dir/"desktop.ppm";
  WaitOriginalInstall(vm,screen,"C:/Home>",90s);
  for (auto command : {R"(U8 *queued=FileRead("~/Registry.HC");)",
                       R"("Deferred boot %d %d DONE\n",6*7,queued && !StrFind("TOSBootHDIns;",queued);)",
                       R"("Registry queue %d DONE\n",RegCnt("Once/User")<=2;)"}) {
    TypeGuestText(vm,command,false);
    vm.Hmp("sendkey ret 100");
  }
  WaitOriginalInstall(vm,screen,"Deferred boot 42 1 DONE",45s);
  WaitOriginalInstall(vm,screen,"Registry queue 1 DONE",45s);
  vm.Quit();
}

static int TestAccountDeferredInstall(const char *qemu,const fs::path &image,
                                      const fs::path &root)
{
  fs::path dir=root;
  try {
    fs::create_directories(root);
    auto pattern=(root/"run-XXXXXX").string();
    Check(mkdtemp(pattern.data()),"Could not create the account install test directory");
    dir=pattern;
    const auto disk=dir/"owned.img";
    fs::copy_file(image,disk);
    const auto mbr=MasterBootSector(disk);
    const auto pbr=HDDiskSector(disk,hd_first);
    QueueAccountInstall(qemu,disk,dir/"queue");
    Check(MasterBootSector(disk)==mbr && HDDiskSector(disk,hd_first)==pbr,
          "Queuing the account install changed the boot records");
    RunAccountInstall(qemu,disk,dir/"install");
    const auto installed_mbr=MasterBootSector(disk);
    const auto installed_pbr=HDDiskSector(disk,hd_first);
    Check(installed_mbr!=mbr &&
          std::equal(mbr.begin()+446,mbr.end(),installed_mbr.begin()+446),
          "The account installer did not update the MBR or changed the partition table");
    Check(installed_pbr!=pbr &&
          std::equal(pbr.begin(),pbr.begin()+hd_code,installed_pbr.begin()) &&
          ReadLE(installed_pbr,hd_signature,2)==0xAA55,
          "The account installer did not update the PBR or changed the volume header");
    BootDeferredAccount(qemu,disk,dir/"cold");
    Check(MasterBootSector(image)==mbr && HDDiskSector(image,hd_first)==pbr,
          "The account test changed the source image boot records");
    std::ofstream(root / "installed-disk.txt") << fs::absolute(disk).string() << '\n';
    std::cout<<"The queued account install updated both boot records, cleared the queue, "
                "and cold-booted to HolyC (42)\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
