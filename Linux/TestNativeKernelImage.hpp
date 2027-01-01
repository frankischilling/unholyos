#pragma once

#include "TestKCfgSizes.hpp"

static int TestDebugDistro(char **argv)
{
  const bool embedded=std::string_view(argv[1])=="--debug-embedded";
  const auto dir=fs::absolute(argv[4]),serial=dir/"serial.log";
  try {
    fs::create_directories(dir);
    const char *accel=embedded?std::getenv("FRAME_ACCEL"):nullptr;
    CMonitor vm(argv[2],argv[3],dir,FrameMachine(accel),"512",false,{},false,true);
    vm.ResetDeadline(90s);
    vm.Connect(accel);
    const auto prompt=vm.WaitSerial(serial,"A:/>");
    const auto fault=prompt.find("Fault:0x32 Dbg");
    const auto ip=prompt.find("RIP:",fault);
    Check(ip!=prompt.npos && prompt.find("!!! Welcome to the Debug Distro !!!",ip)!=prompt.npos,
          "Missing supplemental debugger startup");
    const auto rip=std::stoull(prompt.substr(ip+4,8),nullptr,16);
    const auto trap=ReadPhysical<3>(vm,rip-2,'b');
    Check(prompt.compare(ip+12,10,":&Panic+0x")==0 &&
          trap[0]==0xCD && trap[1]==I_DBG && trap[2]==0x9D,
          "The debugger did not stop at the flag restore inside Panic");
    const auto regs=vm.WaitSerial(serial,"RIP:00000000"+prompt.substr(ip+4,8),ip+4);
    const auto sp=prompt.find("RSP:",ip);
    Check(sp!=prompt.npos && regs.find("RSP:00000000"+prompt.substr(sp+4,8))!=regs.npos,
          "The debugger lost the interrupted stack");
    const auto globals=ReadBootExport(vm,"blkdev");
    const auto drives=ReadPhysical<20>(vm,globals+offsetof(CBlkDevGlbls,let_to_drv));
    const auto source=ReadPhysical<1>(vm,ReadBootExport(vm,"SYS_BOOT_SRC"),'w')[0];
    Check(uint16_t(source)==(embedded?BOOT_SRC_DVD:BOOT_SRC_RAM) &&
          ReadPhysical<1>(vm,globals+offsetof(CBlkDevGlbls,boot_drv_let),'b')[0]=='A',
          "Unexpected debug boot source or letter");
    auto device=[&](char letter) {
      const auto drive=drives[letter-'A'];
      return drive ? ReadPhysical<1>(vm,drive+offsetof(CDrv,bd))[0] : 0;
    };
    Check(device('B') && !device('T'),"Expected drive B without a mounted DVD");
    const auto a=device('A');
    const auto base=embedded?SYS_16MEG_AREA_LIMIT:0x4000000;
    Check(a && ReadPhysical<1>(vm,a+offsetof(CBlkDev,RAM_dsk))[0]==base &&
          ReadPhysical<1>(vm,a+offsetof(CBlkDev,max_blk))[0]==4095,
          "Debug RAM drive moved or changed size");
    if (embedded)
      Check(ReadPhysical<1>(vm,ReadBootExport(vm,"SYS_BOOT_PATCH_TABLE_BASE"),'w')[0]==
            base+4096*BLK_SIZE,"Debug exports did not follow the RAM drive");
    TypeGuestLine(vm,"6*7;");
    auto answer=vm.WaitSerial(serial,"A:/>",prompt.size());
    Check(answer.find("ans=0x0000002A=42")!=answer.npos,"Wrong debugger result");
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
               (dir/"debug.ppm").string()+R"("}})");
    TypeGuestLine(vm,"G;");
    const auto boot=vm.Boot(serial,prompt.size()+answer.size());
    Check(boot.find("Exit Dbg")!=boot.npos &&
          boot.find("Original StartOS.HC returned")!=boot.npos,"G did not resume StartOS");
    vm.Quit();
    std::cout<<(embedded?"DVD":"BootRAM")<<" ran DbgStartOS from A, evaluated 6*7 and resumed with G\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}

static void TestAccountDriveOrder(const char *qemu,const fs::path &dir)
{
  const auto run=dir/"empty-primary";
  fs::create_directories(run);
  auto vm=CMonitor::EmptyPrimaryDVD(qemu,dir/"Account.ISO.C",run);
  vm.Connect();
  const auto log=vm.WaitSerial(run/"serial.log","Could not mount the configured boot drive");
  Check(log.find("Could not load compiler")==log.npos && log.find(BOOT_MARKER)==log.npos,
        "Startup continued after a failed account drive mount");
  const auto level=ReadBootExport(vm,"SYS_RUN_LEVEL");
  Check(ReadPhysical<1>(vm,level,'w')[0]==0x3FF,"Failed mount claimed a later run level");
  const auto slots=ReadBootExport(vm,"blkdev")+offsetof(CBlkDevGlbls,let_to_drv);
  auto port=[&](char letter) {
    const auto dv=ReadPhysical<1>(vm,slots+8*(letter-'A'))[0];
    const auto bd=ReadPhysical<1>(vm,dv+offsetof(CDrv,bd))[0];
    Check(dv && bd,"Automatic IDE drive missing");
    return ReadPhysical<1>(vm,bd+offsetof(CBlkDev,base0),'w')[0];
  };
  Check(port('T')==0x1F0 && port('U')==0x170,"Automatic IDE drive order differs");
  vm.Quit();
}

static void TestAccountDVD(const char *qemu,const fs::path &dir,const std::string &name,
                           unsigned mib,const char *ram)
{
  const auto memory=std::to_string(mib);
  const auto run=dir/(name+"-"+memory);
  fs::create_directories(run);
  const char *accel=std::getenv("FRAME_ACCEL");
  CMonitor vm(qemu,dir/(name+".ISO.C"),run,FrameMachine(accel),memory.c_str(),
              false,{},false,true);
  vm.Connect(accel);
  const auto boot=vm.Boot(run/"serial.log");
  auto test=OriginalKernelTerminal(vm,run,boot,false);
  test.memory_limit=uint64_t(mib)<<20;
  test.base=ReadPhysical<1>(vm,ReadBootExport(vm,"gr")+offsetof(CGrGlbls,text_base))[0];
  Check(test.in_memory(test.base,sizeof(CCharacterGraphicsTest::Cells)),
        "Invalid account text buffer");
  test.wait_text("T:/Home>");
  test.cmd(R"("Account index %d %d DONE\n",TaskValidate(ac.task)!=NULL,ac.num_words>0;)");
  test.wait_text("Account index 1 1 DONE");
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd(R"("Account options %d %d %X %d DONE\n",sys_staff_mode_flag,blkdev.mount_ide_auto_cnt,Let2BlkDev('T')->base0,blkdev.cache_size>0;)");
  test.wait_text("Account options 1 1 170 1 DONE");
  test.cmd(R"("Account RAM %X DONE\n",Let2BlkDev('B')->max_blk;)");
  test.wait_text(std::string("Account RAM ")+ram+" DONE");
  test.snapshot("account-kernel");
  vm.Quit();
}

static void CheckKernelConfigFile(CMonitor &guest,CCharacterGraphicsTest &term,
                                  const fs::path &run,char drive)
{
  term.cmd(std::string("I64 cfg_len;U8 *cfg_bytes=FileRead(\"")+drive+
           ":/TOSCfg.HC\",&cfg_len);");
  term.cmd(R"("KCFGFILE %X %X %X\n",cfg_bytes,&cfg_len,&cfg_bytes;)");
  const auto file=term.addresses("KCFGFILE ",{1,8,8});
  const auto size=ReadPhysical<1>(guest,file[1])[0];
  const auto original=FileRead("Demo/AcctExample/TOS/TOSCfg.HC");
  Check(size==original.size() && term.in_memory(file[0],size) &&
        FileRead(CaptureGuestFile(guest,run/"TOSCfg.HC",file[0],size))==original,
        "Mounted TOSCfg.HC differs from the original");
}

static void TestPackedKernelSizes(const char *qemu,const fs::path &dir,
                                  std::string_view image={})
{
  bool tested=false;
  for (const std::string name:{"Distro","Numbers","Mount"}) {
    if (!image.empty() && image!=name)
      continue;
    tested=true;
    for (bool large:{false,true}) {
      auto folder=name;
      folder[0]+='a'-'A';
      const auto run=dir/(folder+(large?"-1024":""));
      fs::create_directories(run);
      const auto dvd=dir/(name+".ISO.C");
      const char *accel=std::getenv("FRAME_ACCEL");
      CMonitor debug(qemu,dvd,run,FrameMachine(accel),large?"1024":"512",false,{},false,true);
      debug.Connect(accel);
      debug.Boot(run/"serial.log");
      const auto end=ReadBootExport(debug,"SYS_KERNEL_END");
      const auto patch=ReadBootExport(debug,"SYS_BOOT_PATCH_TABLE_BASE");
      Check(ReadPhysical<1>(debug,patch,'w')[0]==end+25 &&
            ReadPhysical<1>(debug,end+16)[0]==0x6775626564534F54 &&
            ReadPhysical<1>(debug,end+24,'b')[0]=='!',
            "Debug payload or relocated BIOS patch table differs");
      CheckBootSizes(ReadBootExport(debug,"blkdev"),large,[&](uint64_t addr) {
        return ReadPhysical<1>(debug,addr)[0];
      },name=="Mount");
      debug.Quit();
      std::cout<<"Booted "<<dvd.filename()<<" at "<<(large?1024:512)
               <<" MiB and checked its RAM drives, cache, payload and relocated exports\n";
    }
  }
  Check(tested,"Unknown packed kernel image");
}

static void TestConfiguredKernel(const char *qemu,const fs::path &dir)
{
  const auto configured=dir/"Configured.ISO.C",third=dir/"configured";
  fs::create_directories(third);
  const char *accel=std::getenv("FRAME_ACCEL");
  CMonitor next(qemu,configured,third,FrameMachine(accel),"512",false,{},false,true);
  next.Connect(accel);
  const auto log=next.Boot(third/"serial.log");
  auto live=OriginalKernelTerminal(next,third,log,false);
  live.base=ReadPhysical<1>(next,ReadBootExport(next,"gr")+offsetof(CGrGlbls,text_base))[0];
  Check(live.in_memory(live.base,sizeof(CCharacterGraphicsTest::Cells)),
        "Invalid configured text buffer");
  live.wait_text("T:/Account>");
  live.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  live.cmd(R"("Config fills %d %d %d DONE\n",sys_mem_init_flag && !sys_mem_init_val,sys_heap_init_flag && sys_heap_init_val==165,sys_var_init_flag && sys_var_init_val==90;)");
  live.wait_text("Config fills 1 1 1 DONE");
  // BlkDevInit uses the usable allocation size after rounding the 0x10000-block request.
  live.cmd(R"("Config devices %X %X %X DONE\n",Let2BlkDev('B')->max_blk,Let2BlkDev('T')->base0,blkdev.cache_size;)");
  live.wait_text("Config devices 10000 170 0 DONE");
  live.cmd(R"("Config image %d %d DONE\n",Let2BlkDev('M')->type,DrvIsWritable('M',FALSE);)");
  live.wait_text("Config image 3 0 DONE");
  CheckBootDevices(ReadBootExport(next,"blkdev"),[&](uint64_t a) {return ReadPhysical<1>(next,a)[0];});
  CheckKernelConfigFile(next,live,third,'M');
  live.cmd(R"(I64 len,i,hits=0;U8 *bytes,*letters="NOPTUV",*path=StrNew("N:/TOSCfg.HC");)");
  live.cmd(R"(for (i=0;i<6;i++) { *path=letters[i];bytes=FileRead(path,&len);if (bytes && len==cfg_len && !MemCmp(bytes,cfg_bytes,len)) hits++;Free(bytes); })");
  live.cmd(R"("Config copies %d DONE\n",hits;Free(path);Free(cfg_bytes);)");
  live.wait_text("Config copies 6 DONE");
  live.cmd(R"(FileWrite("A:/Check","First",5);FileWrite("B:/Check","Last",4);)");
  live.cmd(R"(path=FileRead("A:/Check");bytes=FileRead("B:/Check");)");
  live.cmd(R"("Config RAM %s %s DONE\n",path,bytes;Free(path);Free(bytes);)");
  live.wait_text("Config RAM First Last DONE");
  live.snapshot("configured-kernel");
  next.Quit();
  std::cout<<"KCfgNew selected T:/Account, nine devices, zero cache and three initialization bytes\n";
}

static void TestPackedAccounts(const char *qemu,const fs::path &dir)
{
  TestAccountDVD(qemu,dir,"Account",512,"40000");
  TestAccountDVD(qemu,dir,"Account",1024,"80000");
  TestAccountDVD(qemu,dir,"Staff",512,"20000");
  TestAccountDriveOrder(qemu,dir);
  std::cout<<"TOS_CFG scaled drive B at 512 and 1024 MiB and TOS_DVD_CFG used fixed blocks\n";
}

static bool IsPackedKernelMode(std::string_view mode)
{
  return mode=="--packed-kernel-sizes" || mode=="--packed-kernel-config" ||
         mode=="--packed-kernel-accounts";
}

static int TestNativeKernelImage(int argc,char **argv)
{
  const std::string_view mode=argv[1];
  const fs::path dir=fs::absolute(argv[argc-1]);
  try {
    if (IsPackedKernelMode(mode)) {
      if (mode=="--packed-kernel-sizes")
        TestPackedKernelSizes(argv[2],dir,argc==5?argv[3]:"");
      else if (mode=="--packed-kernel-config")
        TestConfiguredKernel(argv[2],dir);
      else
        TestPackedAccounts(argv[2],dir);
      return 0;
    }
    const char *accel=std::getenv("FRAME_ACCEL");
    const auto first=dir/"first",second=dir/"second";
    const auto image=dir/"KernelBuild.ISO.C";
    fs::create_directories(first);
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeKernelImageProbe.HC","NativeKernelImageProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/DocLinkSources/Kernel/KCfg.HC","KCfg.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeKernelConfigProbe.HC","NativeKernelConfigProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeDistroProbe.HC","NativeDistroProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/KCfgLayouts.HC","KCfgLayouts.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/KCfgNumbers.HC","KCfgNumbers.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/KCfgNumberPack.HC","KCfgNumberPack.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/KCfgMountPack.HC","KCfgMountPack.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/KCfgLayoutPack.HC","KCfgLayoutPack.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/KernelProjectRAMCfg.HC","KernelProjectRAMCfg.HC");
    VerifyHostModuleMedia(argv[3],"Demo/AcctExample/TOS/TOSCfg.HC","TOSCfg.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeLinkProbe.HC","NativeLinkProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeLinkMultiProbe.HC","NativeLinkMultiProbe.HC");
    {
      CMonitor vm(argv[2],argv[3],first,FrameMachine(accel),"512",false,{},false,true);
      vm.Connect(accel);
      const auto boot=vm.Boot(first/"serial.log");
      auto test=OriginalKernelTerminal(vm,first,boot,false);
      test.WaitDesktop("T:/Home>");
      vm.ResetDeadline(180s);
      test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
      test.cmd(R"(ExeFile2("::/NativeLinkProbe.HC");)");
      test.wait_text("Native link FF DONE");
      test.cmd(R"(ExeFile2("::/NativeLinkMultiProbe.HC");)");
      test.wait_text("Native multi link FF DONE");
      test.cmd(R"(ExeFile2("::/NativeKernelImageProbe.HC");)");
      test.wait_text("Native kernel image 1F DONE");
      test.cmd(R"("Kernel modules %d DONE\n",NativeKernelLinkModules;)");
      test.wait_text("Kernel modules 1 DONE");
      test.cmd(R"("Kernel packer %d DONE\n",NativeKernelRebuildPacker;)");
      test.wait_text("Kernel packer 1 DONE");
      test.cmd(R"(NativeKernelImageProbe("B:/RebuiltPacker.BIN","Rebuilt kernel image");)");
      test.wait_text("Rebuilt kernel image 1F DONE");
      test.cmd(R"("Kernel DVD %d DONE\n",NativeKernelBuildDVD;)");
      // This command copies the whole tree and packs a new DVD in the guest.
      test.wait_text("Kernel DVD 1 DONE", 1000);
      test.cmd(R"("KPACKISO %X %X %X\n",kernel_dvd,&kernel_dvd_size,kernel_image;)");
      const auto dvd=test.addresses("KPACKISO ",{1,8,1});
      test.cmd(R"("KPACKMOD %X %X %X\n",kernel_compiler,kernel_linker,&kernel_linker_size;)");
      const auto modules=test.addresses("KPACKMOD ",{1,1,8});
      test.cmd(R"("KPACKSIZE %X %X %X\n",&kernel_image_size,&kernel_compiler_size,&kernel_linker_size;)");
      const auto sizes=test.addresses("KPACKSIZE ",{8,8,8});
      test.cmd(R"("KPACKTOOL %X %X %X\n",kernel_packer,&kernel_packer_size,&kernel_dvd_size;)");
      const auto tool=test.addresses("KPACKTOOL ",{1,8,8});
      Check(tool[2]==dvd[1],"Inconsistent native kernel capture addresses");
      const auto dvd_size=ReadPhysical<1>(vm,dvd[1])[0];
      const auto kernel_size=ReadPhysical<1>(vm,sizes[0])[0];
      const auto compiler_size=ReadPhysical<1>(vm,sizes[1])[0];
      const auto linker_size=ReadPhysical<1>(vm,modules[2])[0];
      const auto packer_size=ReadPhysical<1>(vm,tool[1])[0];
      Check(test.in_memory(dvd[0],dvd_size) && test.in_memory(dvd[2],kernel_size) &&
            test.in_memory(modules[0],compiler_size) && test.in_memory(modules[1],linker_size) &&
            test.in_memory(tool[0],packer_size),
            "Invalid native kernel capture extent");
      vm.Command(R"({"execute":"stop"})");
      CaptureGuestFile(vm,image,dvd[0],dvd_size);
      const auto kernel=CaptureGuestFile(vm,dir/"0000Kernel.BIN.C",dvd[2],kernel_size);
      const auto compiler=CaptureGuestFile(vm,dir/"Compiler.BIN",modules[0],compiler_size);
      const auto linker=CaptureGuestFile(vm,dir/"NativeLink.BIN",modules[1],linker_size);
      const auto packer=CaptureGuestFile(vm,dir/"NativeKernelImage.BIN",tool[0],packer_size);
      const auto disc=FileRead(image);
      constexpr size_t redsea=88*512,dvd_block=2048;
      Check(disc.size()>redsea+512 && disc.size()%dvd_block==0 &&
            HasBytes(disc,16*dvd_block+1,"CD001") && disc[redsea+3]==0x88,
            "Invalid guest-packed kernel DVD");
      const auto root=ReadLE(disc,redsea+24,8);
      VerifyOriginalProjectFile(disc,root,"0000Boot","0000Kernel.BIN.C",kernel);
      VerifyOriginalProjectFile(disc,root,"Compiler","Compiler.BIN",compiler);
      VerifyOriginalProjectFile(disc,root,"Compiler/Native","NativeLink.BIN",linker);
      VerifyOriginalProjectFile(disc,root,"Compiler/Native","NativeKernelImage.BIN",packer);
      VerifyHostModuleMedia(argv[3],kernel,"ExpectedKernel.BIN.C");
      VerifyHostModuleMedia(argv[3],compiler,"Compiler.BIN","Compiler");
      vm.Quit();
    }
    fs::create_directories(second);
    CMonitor vm(argv[2],image,second,FrameMachine(accel),"512",false,{},false,true);
    vm.Connect(accel);
    const auto boot=vm.Boot(second/"serial.log");
    auto test=OriginalKernelTerminal(vm,second,boot,false);
    // Production kernels omit the test-only serial text-buffer address.
    test.base=ReadPhysical<1>(vm,ReadBootExport(vm,"gr")+
                             offsetof(CGrGlbls,text_base))[0];
    Check(test.in_memory(test.base,sizeof(CCharacterGraphicsTest::Cells)),
          "Invalid production text buffer");
    test.wait_text("T:/Home>");
    vm.ResetDeadline(180s);
    test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
    test.cmd(R"(ExeFile2("::/NativeLinkProbe.HC");)");
    test.wait_text("Native link FF DONE");
    test.cmd(R"(ExeFile2("::/NativeLinkMultiProbe.HC");)");
    test.wait_text("Native multi link FF DONE");
    test.cmd(R"("Installed linker %d DONE\n",LinkBytesMatch("B:/MultiLink.BIN","T:/Compiler/Native/NativeLink.BIN");)");
    test.wait_text("Installed linker 1 DONE");
    test.cmd(R"(ExeFile2("::/NativeKernelImageProbe.HC");)");
    test.wait_text("Native kernel image 1F DONE");
    test.cmd(R"("Kernel modules %d DONE\n",NativeKernelLinkModules;)");
    test.wait_text("Kernel modules 1 DONE");
    test.cmd(R"("Kernel packer %d DONE\n",NativeKernelRebuildPacker;)");
    test.wait_text("Kernel packer 1 DONE");
    test.cmd(R"("Installed packer %d DONE\n",KernelBytesMatch("B:/RebuiltPacker.BIN","T:/Compiler/Native/NativeKernelImage.BIN");)");
    test.wait_text("Installed packer 1 DONE");
    test.cmd(R"(NativeKernelImageProbe("T:/Compiler/Native/NativeKernelImage.BIN","Installed kernel image");)");
    test.wait_text("Installed kernel image 1F DONE");
    test.cmd(R"(NativeKernelImageProbe("B:/RebuiltPacker.BIN","Rebuilt kernel image");)");
    test.wait_text("Rebuilt kernel image 1F DONE");
    test.cmd(R"("Guest-packed kernel %d DONE\n",6*7;)");
    test.wait_text("Guest-packed kernel 42 DONE");
    test.snapshot("native-kernel-image");
    vm.ResetDeadline(120s);
    test.cmd(R"(ExeFile2("::/NativeKernelConfigProbe.HC");)");
    test.wait_text("Configured DVD 1 DONE",1000);
    auto capture=[&](const fs::path &file) {
      test.cmd(R"("KCFGISO %X %X %X\n",kernel_dvd,&kernel_dvd_size,kernel_image;)");
      const auto cfg=test.addresses("KCFGISO ",{1,8,1});
      const auto count=ReadPhysical<1>(vm,cfg[1])[0];
      Check(test.in_memory(cfg[0],count),"Invalid configured DVD extent");
      vm.Command(R"({"execute":"stop"})");
      CaptureGuestFile(vm,file,cfg[0],count);
    };
    capture(dir/"Configured.ISO.C");
    vm.Command(R"({"execute":"cont"})");
    test.cmd("DocClear(,1);");
    test.cmd(R"("Account DVD %d DONE\n",NativeAccountDVD(TOS_CFG);)");
    test.wait_text("Account DVD 1 DONE",1000);
    capture(dir/"Account.ISO.C");
    vm.Command(R"({"execute":"cont"})");
    test.cmd("DocClear(,1);");
    test.cmd(R"("Staff DVD %d DONE\n",NativeAccountDVD(TOS_DVD_CFG);)");
    test.wait_text("Staff DVD 1 DONE",1000);
    capture(dir/"Staff.ISO.C");
    vm.Command(R"({"execute":"cont"})");
    test.cmd("DocClear(,1);");
    test.cmd(R"(#include "::/KernelProjectRAMCfg.HC")");
    test.cmd(R"("Drives DVD %d DONE\n",NativeAccountDVD(KERNEL_PROJECT_INPUT);)");
    test.wait_text("Drives DVD 1 DONE",1000);
    capture(dir/"Drives.ISO.C");
    vm.Command(R"({"execute":"cont"})");
    test.cmd("DocClear(,1);");
    test.cmd(R"(ExeFile2("::/NativeDistroProbe.HC");)");
    test.cmd(R"(ExeFile2("::/ConfigPorts.HC");)");
    test.cmd(R"("Config ports %X DONE\n",ConfigPorts;)");
    test.wait_text("Config ports 1FF DONE",1000);
    vm.ResetDeadline(120s);
    test.cmd("DocClear(,1);");
    test.cmd(R"(ExeFile2("::/KCfgLayouts.HC");)");
    test.wait_text("Boot layouts 1FFF DONE",1000);
    test.cmd(R"(ExeFile2("::/KCfgNumbers.HC");)");
    test.wait_text("Boot numbers FF DONE",1000);
    test.cmd(R"(DocClear(,1);ExeFile2("::/KCfgLayoutPack.HC");)");
    test.wait_text("Packed layouts FFFF DONE",1000);
    test.cmd(R"(ExeFile2("::/KCfgNumberPack.HC");)");
    test.wait_text("Packed numbers FF DONE",1000);
    vm.ResetDeadline(120s);
    test.cmd("DocClear(,1);");
    test.cmd(R"(ExeFile2("::/KCfgMountPack.HC");)");
    test.wait_text("Packed mounts 1FF DONE",1000);
    test.cmd(R"("Mount DVD %d DONE\n",MountDVD;)");
    test.wait_text("Mount DVD 1 DONE",1000);
    capture(dir/"Mount.ISO.C");
    vm.Command(R"({"execute":"cont"})");
    for (bool iso:{false,true}) {
      vm.ResetDeadline(120s);
      test.cmd("DocClear(,1);");
      test.cmd(iso?R"("Embedded DVD %d DONE\n",EmbeddedDebugDVD(TRUE);)":
                   R"("Embedded DVD %d DONE\n",EmbeddedDebugDVD(FALSE);)");
      test.wait_text("Embedded DVD 1 DONE",1000);
      capture(dir/(iso?"Debug.ISO":"Debug.ISO.C"));
      vm.Command(R"({"execute":"cont"})");
    }
    test.cmd("DocClear(,1);");
    // Force an AOT function in each of the three sizes. The same input
    // goes through the ELF packer and the installed kernel patcher.
    vm.ResetDeadline(120s);
    test.cmd(R"("Numbers DVD %d DONE\n",NativeDistroDVD("TB\n)"
             R"(REAL_DISK<<LAYOUT_LARGE\nA0B1<<DRVS_NUM\nREAL_PAGES\nTsLAYOUT_PORT\n0\n)"
             R"(REAL_CACHE*LAYOUT_LARGE\n\n");)");
    test.wait_text("Numbers DVD 1 DONE",1000);
    capture(dir/"Numbers.ISO.C");
    vm.Command(R"({"execute":"cont"})");
    test.cmd("DocClear(,1);");
    // The same DVD must size B and the cache on the boot machine.
    test.cmd(R"("Distro DVD %d DONE\n",NativeDistroDVD("TB\n)"
             R"(CeilU64(Scale2Mem(1<<Bsf(0x20000),+AOT_BIN_BLK_SIZE,1),BLK_SIZE)<<LAYOUT_LARGE\nA0B1<<DRVS_NUM\n)"
             R"((LAYOUT_GUARD>=BLK_SIZE_BITS>1)*BCnt(255)*sizeof(CKernel.sys_gdt.tr)/8\nTsLAYOUT_PORT\n0\n)"
             R"(LAYOUT_CACHE*(BIOSTotalMem()(U32)>LAYOUT_LIMIT)+BLK_SIZE*(Scale2Mem(-3,-3)/2+2)+(!TRUE||U64_MAX>>63!=1||EndianU16(2)!=BLK_SIZE)\n\n");)");
    test.wait_text("Distro DVD 1 DONE",1000);
    capture(dir/"Distro.ISO.C");
    // Keep the captured DVD intact. The guest mounts its RAM copy and
    // frees space for the registry. T stays out of the boot configuration.
    vm.Command(R"({"execute":"cont"})");
    vm.ResetDeadline(100s);
    test.cmd("DocClear(,1);");
    test.cmd(R"("RAM volume %d DONE\n",NativeRAMVolume;)");
    test.wait_text("RAM volume 1 DONE",1000);
    test.cmd(R"(U8 *ram_cfg=MStrPrint("AA0x%X\nCeilU64(0x%X,BLK_SIZE)/(offset(CRedSeaBoot.signature2)+sizeof(CRedSeaBoot.signature2))\n\n0\n\n",kernel_dvd,kernel_dvd_size);)");
    test.cmd(R"("RAM config %d DONE\n",NativeKernelConfigProbe(ram_cfg);)");
    test.wait_text("RAM config 1 DONE",1000);
    const auto serial=second/"serial.log";
    const auto offset=fs::file_size(serial);
    test.cmd(R"(BootRAM("B:/Configured.BIN.C");)");
    vm.ResetDeadline(90s);
    const auto warm=vm.Boot(serial,offset);
    auto ram=OriginalKernelTerminal(vm,second,warm,false);
    ram.base=ReadPhysical<1>(vm,ReadBootExport(vm,"gr")+offsetof(CGrGlbls,text_base))[0];
    Check(ram.in_memory(ram.base,sizeof(CCharacterGraphicsTest::Cells)),
          "Invalid RAM boot text buffer");
    ram.wait_text("A:/Home>");
    ram.cmd("WinMax;AutoComplete(0);DocClear(,1);");
    ram.cmd(R"("RAM boot %d %d %d DONE\n",sys_boot_src.u16[0],Let2BlkDev(':')->type,!Let2Drv('T',FALSE);)");
    ram.wait_text("RAM boot 2 1 1 DONE");
    ram.cmd(R"("RAM registry %d %d DONE\n",!!FileFind("A:/Home/Registry.HC.Z"),!FileFind("A:/Probe.ISO.C");)");
    ram.wait_text("RAM registry 1 1 DONE");
    CheckKernelConfigFile(vm,ram,second,':');
    ram.snapshot("ram-boot");
    vm.Quit();
    std::cout<<"BootRAM loaded Adam and read TOSCfg.HC from A without a DVD drive\n";
    std::cout<<"Guest-packed native kernel and compiler match host images; "
                "separately linked linker and packer installed on DVD, cold boot and "
                "second-generation kernel packing and module linking passed\n";
    if (mode=="--native-kernel-image") {
      TestPackedKernelSizes(argv[2],dir);
      TestConfiguredKernel(argv[2],dir);
      TestPackedAccounts(argv[2],dir);
    }
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
