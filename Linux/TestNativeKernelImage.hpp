#pragma once

static int TestNativeKernelImage(char **argv)
{
  const fs::path dir=fs::absolute(argv[4]);
  const auto first=dir/"first",second=dir/"second";
  const auto image=dir/"KernelBuild.ISO.C";
  try {
    fs::create_directories(first);
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeKernelImageProbe.HC","NativeKernelImageProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/DocLinkSources/Kernel/KCfg.HC","KCfg.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeKernelConfigProbe.HC","NativeKernelConfigProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeLinkProbe.HC","NativeLinkProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeLinkMultiProbe.HC","NativeLinkMultiProbe.HC");
    {
      CMonitor vm(argv[2],argv[3],first,"pc","512",false,{},false,true);
      vm.Connect();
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
    CMonitor vm(argv[2],image,second,"pc","512",false,{},false,true);
    vm.Connect();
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
    test.cmd(R"("KCFGISO %X %X %X\n",kernel_dvd,&kernel_dvd_size,kernel_image;)");
    const auto cfg=test.addresses("KCFGISO ",{1,8,1});
    const auto count=ReadPhysical<1>(vm,cfg[1])[0];
    Check(test.in_memory(cfg[0],count),"Invalid configured DVD extent");
    const auto configured=dir/"Configured.ISO.C",third=dir/"configured";
    vm.Command(R"({"execute":"stop"})");
    CaptureGuestFile(vm,configured,cfg[0],count);
    vm.Quit();
    fs::create_directories(third);
    CMonitor next(argv[2],configured,third,"pc","512",false,{},false,true);
    next.Connect();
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
    live.snapshot("configured-kernel");
    next.Quit();
    std::cout<<"KCfgNew selected T:/Account, RAM drive B, secondary IDE, zero cache and three initialization bytes\n";
    std::cout<<"Guest-packed native kernel and compiler match host images; "
                "separately linked linker and packer installed on DVD, cold boot and "
                "second-generation kernel packing and module linking passed\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
