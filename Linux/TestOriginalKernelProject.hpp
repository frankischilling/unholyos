#pragma once

static void VerifyOriginalProjectFile(const Bytes &disc, uint64_t root,
                                      const char *directory, const char *name,
                                      const fs::path &path)
{
  constexpr uint64_t block=512;
  for (const auto &part : fs::path(directory)) {
    const auto parent=FindRedSeaEntry(disc,root,part.string());
    Check(ReadLE(disc,parent,2)==0x810,"Expected project directory");
    root=ReadLE(disc,parent+40,8);
  }
  const auto entry=FindRedSeaEntry(disc,root,name);
  const auto start=ReadLE(disc,entry+40,8);
  const auto bytes=ReadLE(disc,entry+48,8);
  const auto file=FileRead(path);
  if (file.empty() || bytes!=file.size() || start>=disc.size()/block ||
      bytes>disc.size()-start*block ||
      !std::equal(file.begin(),file.end(),disc.begin()+start*block))
    throw std::runtime_error(std::string("Rebuilt DVD differs from the compiled ")+name);
}

static CCharacterGraphicsTest OriginalKernelTerminal(CMonitor &vm,const fs::path &dir,
                                                      const std::string &boot,bool reference)
{
  return {.vm=vm,.dir=dir,.boot=boot,.reference=reference,
          .tic=false,.breaks=false,.screen_capture=false,.spline=false,
          .flood_fill=false,.blot=false,.sprite_flood=false,.music_demo=false,
          .text_probes={},.module_files={},.memory_limit=0x20000000,.startup_output={},
          .stock=CStockStartup::None,.desktop=CDesktopTest::None};
}

static void VerifyOriginalKernelRAM(CMonitor &vm,const fs::path &dir,const fs::path &kernel)
{
  const auto data=WaitRAMBootHandoff(vm,dir/"original-ram-handoff.bin",24);
  const auto file=FileRead(kernel);
  Check(ReadLE(data,16,8)==ReadLE(file,52,8),"RAM boot loaded a different kernel timestamp");
  const std::string boot;
  auto original=OriginalKernelTerminal(vm,dir,boot,true);
  original.WaitDesktop("T:/Home>",true);
  original.cmd(R"("Original RAM %d %d\n",sys_boot_src.u16[0],6*7;)");
  original.wait_text("Original RAM 2 42");
  original.snapshot("original-ram");
}

static void TestOriginalKernelRAM(CMonitor &vm,const fs::path &dir,
                                  const fs::path &image,const fs::path &kernel)
{
  vm.Command(R"({"execute":"cont"})");
  const auto boot=vm.Boot(dir/"serial.log");
  auto native=OriginalKernelTerminal(vm,dir,boot,false);
  native.WaitDesktop("T:/Home>");
  vm.Command(R"({"execute":"blockdev-open-tray","arguments":{"device":"ide1-cd0","force":true}})");
  vm.Command(R"({"execute":"blockdev-change-medium","arguments":{"device":"ide1-cd0","filename":")"+
             image.string()+R"(","format":"raw"}})");
  native.cmd(R"(BootRAM("B:/0000Boot/0000Kernel.BIN.C");)");
  VerifyOriginalKernelRAM(vm,dir,kernel);
  std::cout<<"UnholyOS RAM boot of the guest-built kernel reached HolyC (42)\n";
}

static void TestReferenceKernelRAM(const char *qemu,const fs::path &dir,
                                   const fs::path &image,const fs::path &kernel)
{
  fs::create_directories(dir);
  CMonitor vm(qemu,image,dir,"pc","512",false,{},false,true);
  vm.Connect();
  const std::string boot;
  auto original=OriginalKernelTerminal(vm,dir,boot,true);
  original.WaitDesktop("T:/Home>");
  original.cmd("DocClear(,1);");
  original.cmd(R"(BootRAM("::/0000Boot/0000Kernel.BIN.C");)");
  VerifyOriginalKernelRAM(vm,dir,kernel);
  vm.Quit();
  std::cout<<"TempleOS RAM boot of the same kernel reached HolyC (42)\n";
}

static int TestOriginalKernelProject(const char *qemu, const fs::path &seed,
                                     const fs::path &stock, const fs::path &dir)
{
  const auto build=dir/"guest-build", image=build/"Rebuilt.ISO.C";
  const auto reference=dir/"reference-ram";
  auto capture=build;
  try {
    fs::create_directories(build);
    CMonitor vm(qemu,seed,build,"pc","512",false,{},false,true);
    vm.Connect();
    vm.ResetDeadline(150s);
    const auto output=vm.WaitSerial(build/"serial.log","Kernel project finished\n");
    Check(output.find("Kernel project result 1\n")!=std::string::npos &&
              output.find("Kernel project partition boot record 1\n")!=std::string::npos,
          "BootDVDIns, BootHDIns or RedSeaISO failed");
    constexpr std::string_view clean="Errs:0 Warns:0 Code:";
    size_t pos=0;
    for (unsigned i=0;i<4;i++) {
      pos=output.find(clean,pos);
      Check(pos!=std::string::npos,"An installer project did not compile without warnings");
      pos+=clean.size();
    }
    Check(output.find("no size specified at B:/Compiler/")==std::string::npos &&
              output.find("no size specified at B:/Kernel/")==std::string::npos,
          "An original project emitted an assembler size warning");
    vm.Command(R"({"execute":"stop"})");
    const auto kernel=CaptureGuestFile(vm,build,output,"Kernel.BIN.C");
    const auto compiler_file=CaptureGuestFile(vm,build,output,"Compiler.BIN.Z");
    CaptureGuestFile(vm,build,output,"Rebuilt.ISO.C");
    constexpr size_t dvd=2048, redsea=88*512;
    const auto disc=FileRead(image);
    Check(disc.size()>redsea+512 && disc.size()%dvd==0 &&
              HasBytes(disc,16*dvd+1,"CD001") && disc[redsea+3]==0x88,
          "Invalid guest-built RedSea DVD");
    const auto root=ReadLE(disc,redsea+24,8);
    VerifyOriginalProjectFile(disc,root,"0000Boot","0000Kernel.BIN.C",kernel);
    VerifyOriginalProjectFile(disc,root,"Compiler","Compiler.BIN.Z",compiler_file);
    std::cout<<"Verified both guest-built binaries in "<<image<<std::endl;
    TestOriginalKernelRAM(vm,build,image,kernel);
    vm.Quit();
    capture=reference;
    TestReferenceKernelRAM(qemu,reference,image,kernel);
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<capture<<'\n';
    return 1;
  }

  if (const int result=TestDistroBoot(qemu,stock,dir/"stock-boot",false,true,
                                      "--distro-boot-reference"))
    return result;
  // KernelProjectCfg.HC configures T alone so the same kernel can use BootRAM.
  return TestDistroBoot(qemu,image,dir/"rebuilt-boot",false,true,
                        "--project-boot-reference");
}
