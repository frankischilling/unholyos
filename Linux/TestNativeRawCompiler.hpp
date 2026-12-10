#pragma once

static int TestNativeRawCompiler(char **argv)
{
  const auto dir=fs::absolute(argv[4]);
  const auto image=dir/"RawBuild.ISO.C";
  try {
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeRawCompilerProbe.HC","NativeRawCompilerProbe.HC");
    VerifyHostModuleMedia(argv[3],"Linux/Fixtures/NativeRawExecution.HC","NativeRawExecution.HC");
    for (unsigned generation=0;generation<2;generation++) {
      const auto capture=dir/(generation?"second":"first");
      fs::create_directories(capture);
      CMonitor vm(argv[2],generation?image:fs::path(argv[3]),capture,"pc","512",false,{},false,true);
      vm.Connect();
      const auto boot=vm.Boot(capture/"serial.log");
      auto test=OriginalKernelTerminal(vm,capture,boot,false);
      const auto symbols=ReadBootSymbols(vm);
      test.base=ReadPhysical<1>(vm,symbols.exports.at("gr")+
                               offsetof(CGrGlbls,text_base))[0];
      Check(test.in_memory(test.base,sizeof(CCharacterGraphicsTest::Cells)),
            "Invalid production text buffer");
      test.wait_text("T:/Home>");
      vm.ResetDeadline(240s);
      test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
      test.cmd(R"(ExeFile2("::/NativeRawCompilerProbe.HC");)");
      test.cmd(R"("Raw compiler %d DONE\n",RawCompilerLink;)");
      test.wait_text("Raw compiler 1 DONE");
      if (generation) {
        test.cmd(R"("Installed raw %d DONE\n",RawBytesMatch("B:/RawCompiler.BIN","T:/Compiler/Compiler.BIN");)");
        test.wait_text("Installed raw 1 DONE");
        test.cmd(R"("Installed linker %d DONE\n",RawBytesMatch("B:/RawLinker.BIN","T:/Compiler/NativeLink.BIN");)");
        test.wait_text("Installed linker 1 DONE");
      }
      test.cmd(R"(DocClear(,1);ExeFile2("::/NativeRawExecution.HC");)");
      test.wait_text("Raw compiler result 285 DONE");
      test.cmd(R"(Copy("T:/NativeRawExecution.HC","B:/RAW.HC");)");
      test.cmd(R"("Raw AOT %d DONE\n",Cmp("B:/RAW.HC",,"B:/RAW.BIN");)");
      test.wait_text("Raw AOT 0 DONE");
      test.cmd(R"(DocClear(,1);Load("B:/RAW.BIN",LDF_SILENT);)");
      test.wait_text("Raw compiler result 285 DONE");
      if (generation) {
        test.snapshot("raw-compiler");
        vm.Quit();
        break;
      }
      test.cmd(R"("Raw DVD %d DONE\n",RawCompilerDVD;)");
      test.wait_text("Raw DVD 1 DONE");
      test.cmd(R"("RAWISO %X %X %X\n",raw_dvd,&raw_dvd_size,raw_compiler;)");
      const auto dvd=test.addresses("RAWISO ",{1,8,1});
      test.cmd(R"("RAWMOD %X %X %X\n",&raw_compiler_size,raw_linker,&raw_linker_size;)");
      const auto mods=test.addresses("RAWMOD ",{8,1,8});
      const auto dvd_size=ReadPhysical<1>(vm,dvd[1])[0];
      const auto compiler_size=ReadPhysical<1>(vm,mods[0])[0];
      const auto linker_size=ReadPhysical<1>(vm,mods[2])[0];
      Check(test.in_memory(dvd[0],dvd_size) && test.in_memory(dvd[2],compiler_size) &&
            test.in_memory(mods[1],linker_size),"Invalid raw compiler capture extent");
      vm.Command(R"({"execute":"stop"})");
      CaptureGuestFile(vm,image,dvd[0],dvd_size);
      const auto compiler=CaptureGuestFile(vm,dir/"RawCompiler.BIN",dvd[2],compiler_size);
      const auto linker=CaptureGuestFile(vm,dir/"RawLinker.BIN",mods[1],linker_size);
      VerifyHostModuleMedia(argv[3],compiler,"RawExpected.BIN");
      const auto disc=FileRead(image);
      constexpr size_t redsea=88*512,dvd_block=2048;
      Check(disc.size()>redsea+512 && disc.size()%dvd_block==0 &&
            HasBytes(disc,16*dvd_block+1,"CD001") && disc[redsea+3]==0x88,
            "Invalid raw compiler DVD");
      const auto root=ReadLE(disc,redsea+24,8);
      VerifyOriginalProjectFile(disc,root,"Compiler","Compiler.BIN",compiler);
      VerifyOriginalProjectFile(disc,root,"Compiler","NativeLink.BIN",linker);
      vm.Quit();
    }
    std::cout<<"Guest linked the complete compiler directly from raw objects, installed it on DVD, "
                "cold-booted it, and repeated the link and HolyC JIT/AOT probes\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
