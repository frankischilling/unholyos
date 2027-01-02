#pragma once

static int TestNativeRawCompiler(char **argv)
{
  const auto dir=fs::absolute(argv[4]);
  const auto image=dir/"RawBuild.ISO.C";
  try {
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeRawCompilerProbe.HC","NativeRawCompilerProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeRawExecution.HC","NativeRawExecution.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeRawKernelProbe.HC","NativeRawKernelProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/SpawnCallers.HC","SpawnCallers.HC");
    const auto *accel=std::getenv("FRAME_ACCEL");
    for (unsigned generation=0;generation<2;generation++) {
      const auto capture=dir/(generation?"second":"first");
      fs::create_directories(capture);
      CMonitor vm(argv[2],generation?image:fs::path(argv[3]),capture,FrameMachine(accel),"512",false,{},false,true);
      vm.Connect(accel);
      const auto boot=vm.Boot(capture/"serial.log");
      auto test=OriginalKernelTerminal(vm,capture,boot,false);
      test.base=ReadPhysical<1>(vm,ReadBootExport(vm,"gr")+
                               offsetof(CGrGlbls,text_base))[0];
      Check(test.in_memory(test.base,sizeof(CCharacterGraphicsTest::Cells)),
            "Invalid production text buffer");
      test.wait_text("T:/Home>");
      vm.ResetDeadline(360s);
      auto done=[&](std::string_view wanted,unsigned attempts=1800) {
        const auto error="Missing raw build result "+std::string(wanted);
        test.wait([&](const CCharacterGraphicsTest::Cells &cells) {
          const auto screen=test.visible(cells);
          const auto found=screen.rfind(wanted);
          return found!=std::string::npos &&
              screen.find("T:/Home>",found+wanted.size())!=std::string::npos;
        },error.c_str(),attempts);
      };
      test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
      test.cmd(R"(ExeFile2("::/NativeRawCompilerProbe.HC");"Raw setup %d DONE\n",1;)");
      done("Raw setup 1 DONE");
      test.cmd(R"("Raw compiler %d DONE\n",RawCompilerLink;)");
      done("Raw compiler 1 DONE");
      test.cmd(R"(ExeFile2("::/NativeRawKernelProbe.HC");"Kernel setup %d DONE\n",1;)");
      done("Kernel setup 1 DONE");
      test.cmd(R"("Raw kernel %d DONE\n",RawKernelLink;)");
      done("Raw kernel 1 DONE");
      if (generation) {
        test.cmd(R"("Installed raw %d DONE\n",RawBytesMatch("B:/RawCompiler.BIN","T:/Compiler/Compiler.BIN");)");
        done("Installed raw 1 DONE");
        test.cmd(R"("Installed linker %d DONE\n",RawBytesMatch("B:/RawLinker.BIN","T:/Compiler/Native/NativeLink.BIN");)");
        done("Installed linker 1 DONE");
        test.cmd(R"("Installed kernel %d DONE\n",RawBytesMatch("B:/RawKernel.BIN.C","T:/0000Boot/0000Kernel.BIN.C");)");
        done("Installed kernel 1 DONE");
        test.cmd(R"("Installed packer %d DONE\n",RawBytesMatch("B:/RawPacker.BIN","T:/Compiler/Native/NativeKernelImage.BIN");)");
        done("Installed packer 1 DONE");
      }
      test.cmd(R"(DocClear(,1);ExeFile2("::/SpawnCallers.HC");)");
      done("Spawn callers 7 0 DONE");
      test.cmd(R"(DocClear(,1);ExeFile2("::/NativeRawExecution.HC");)");
      done("Raw compiler result 285 DONE");
      test.cmd(R"("Raw copy %d DONE\n",Copy("T:/NativeRawExecution.HC","B:/RAW.HC");)");
      done("Raw copy 1 DONE");
      test.cmd(R"("Raw AOT %d DONE\n",Cmp("T:/NativeRawExecution.PRJ",,"B:/RAW.BIN");)");
      done("Raw AOT 0 DONE");
      test.cmd(R"(DocClear(,1);Load("B:/RAW.BIN",LDF_SILENT);)");
      done("Raw compiler result 285 DONE");
      if (generation) {
        test.snapshot("raw-compiler");
        vm.Quit();
        break;
      }
      test.cmd(R"("Raw DVD %d DONE\n",RawCompilerDVD;)");
      done("Raw DVD 1 DONE",3600);
      test.cmd(R"("RAWISO %X %X %X\n",raw_dvd,&raw_dvd_size,raw_compiler;)");
      const auto dvd=test.addresses("RAWISO ",{1,8,1});
      test.cmd(R"("RAWMOD %X %X %X\n",&raw_compiler_size,raw_linker,&raw_linker_size;)");
      const auto mods=test.addresses("RAWMOD ",{8,1,8});
      test.cmd(R"("RAWKERNEL %X %X %X\n",raw_kernel,&raw_kernel_size,&raw_packer_size;)");
      const auto kernel_addrs=test.addresses("RAWKERNEL ",{1,8,8});
      test.cmd(R"("RAWPACKELF %X %X %X\n",raw_packer,raw_kernel_elf,&raw_kernel_elf_size;)");
      const auto pack_elf_addrs=test.addresses("RAWPACKELF ",{1,1,8});
      const auto dvd_size=ReadPhysical<1>(vm,dvd[1])[0];
      const auto compiler_size=ReadPhysical<1>(vm,mods[0])[0];
      const auto linker_size=ReadPhysical<1>(vm,mods[2])[0];
      const auto kernel_size=ReadPhysical<1>(vm,kernel_addrs[1])[0];
      const auto packer_size=ReadPhysical<1>(vm,kernel_addrs[2])[0];
      const auto elf_size=ReadPhysical<1>(vm,pack_elf_addrs[2])[0];
      Check(test.in_memory(dvd[0],dvd_size) && test.in_memory(dvd[2],compiler_size) &&
            test.in_memory(mods[1],linker_size) &&
            test.in_memory(kernel_addrs[0],kernel_size) &&
            test.in_memory(pack_elf_addrs[0],packer_size) &&
            test.in_memory(pack_elf_addrs[1],elf_size),"Invalid raw build capture extent");
      vm.Command(R"({"execute":"stop"})");
      CaptureGuestFile(vm,image,dvd[0],dvd_size);
      const auto compiler=CaptureGuestFile(vm,dir/"RawCompiler.BIN",dvd[2],compiler_size);
      const auto linker=CaptureGuestFile(vm,dir/"RawLinker.BIN",mods[1],linker_size);
      const auto kernel=CaptureGuestFile(vm,dir/"RawKernel.BIN.C",kernel_addrs[0],kernel_size);
      const auto packer=CaptureGuestFile(vm,dir/"RawPacker.BIN",pack_elf_addrs[0],packer_size);
      const auto elf=CaptureGuestFile(vm,dir/"RawKernel.elf",pack_elf_addrs[1],elf_size);
      VerifyHostModuleMedia(argv[3],compiler,"RawExpected.BIN");
      VerifyHostModuleMedia(argv[3],kernel,"RawKernelExpected.BIN.C");
      VerifyHostModuleMedia(argv[3],elf,"RawKernelExpected.elf");
      const auto disc=FileRead(image);
      constexpr size_t redsea=88*512,dvd_block=2048;
      Check(disc.size()>redsea+512 && disc.size()%dvd_block==0 &&
            HasBytes(disc,16*dvd_block+1,"CD001") && disc[redsea+3]==0x88,
            "Invalid raw compiler DVD");
      const auto root=ReadLE(disc,redsea+24,8);
      VerifyOriginalProjectFile(disc,root,"Compiler","Compiler.BIN",compiler);
      VerifyOriginalProjectFile(disc,root,"Compiler/Native","NativeLink.BIN",linker);
      VerifyOriginalProjectFile(disc,root,"Compiler/Native","NativeKernelImage.BIN",packer);
      VerifyOriginalProjectFile(disc,root,"0000Boot","0000Kernel.BIN.C",kernel);
      vm.Quit();
    }
    std::cout<<"Guest linked the complete compiler and kernel from raw objects, packed the kernel, "
                "installed both with the rebuilt linker and packer on DVD, cold-booted it, "
                "and repeated the link and HolyC JIT/AOT probes\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
