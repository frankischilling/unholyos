#pragma once

#include "TestDistroMaps.hpp"

static fs::path CaptureDistroFile(CCharacterGraphicsTest &test,const std::string &screen,
                                 const char *tag,const char *name)
{
  const std::regex pattern(std::string(tag)+" ([0-9A-Fa-f]+) ([0-9A-Fa-f]+) ");
  std::smatch match;
  if (!std::regex_search(screen,match,pattern))
    throw std::runtime_error(std::string("Missing distribution capture extent for ")+name);
  const auto address=std::stoull(match[1].str(),nullptr,16);
  const auto size=std::stoull(match[2].str(),nullptr,16);
  Check(size && test.in_memory(address,size),"Invalid distribution capture buffer");
  return CaptureGuestFile(test.vm,test.dir/name,address,size);
}

static fs::path BuildOriginalDistro(const char *qemu,const fs::path &seed,
                                    const fs::path &dir,bool reference)
{
  fs::create_directories(dir);
  CMonitor vm(qemu,seed,dir,"pc","512",false,{},false,true);
  vm.Connect();
  const auto boot=reference?std::string{}:vm.Boot(dir/"serial.log");
  auto test=OriginalKernelTerminal(vm,dir,boot,reference);
  WaitDistroDesktop(test,"T:/Home>");
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  if (reference) {
    test.upload("Linux/Fixtures/OriginalDistroProbe.HC",true);
    test.upload("Misc/DoDistro.HC",false,false);
  } else {
    test.cmd(R"(ExeFile2("::/OriginalDistroProbe.HC");)");
    test.cmd(R"("Distro mount %C\n",MountFile("::/Stock.ISO.C");)");
    test.wait_text("Distro mount M");
  }
  test.cmd(reference?R"(OriginalDistroRun("::/",cgprobe);)":
                     R"(OriginalDistroRun("M:/");)");
  const auto result=test.visible(test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    return screen.find("Distro outcome 1 DONE")!=std::string::npos ||
           screen.find("Distro outcome 0 DONE")!=std::string::npos;
  },"The original distribution script did not finish",4000));
  test.snapshot("distro-finished");
  if (result.find("Distro outcome 1 DONE")==std::string::npos)
    throw std::runtime_error("The original distribution script failed to build its DVD\n"+
                             result);
  vm.Command(R"({"execute":"stop"})");
  const auto script=CaptureDistroFile(test,result,"DSTSCRIPT","DoDistro.HC");
  const auto kernel=CaptureDistroFile(test,result,"DSTKERNEL","Kernel.BIN.C");
  const auto compiler=CaptureDistroFile(test,result,"DSTCOMP","Compiler.BIN.Z");
  const auto image=CaptureDistroFile(test,result,"DSTIMAGE","MyDistro.ISO.C");
  const auto disc=FileRead(image);
  Check(disc.size()>88*BLK_SIZE+BLK_SIZE && disc.size()%DVD_BLK_SIZE==0 &&
        HasBytes(disc,16*DVD_BLK_SIZE+1,"CD001") && disc[88*BLK_SIZE+3]==0x88,
        "Invalid guest-built distribution DVD");
  const auto root=ReadLE(disc,88*BLK_SIZE+24,8);
  Check(FileRead(script)==FileRead("Misc/DoDistro.HC"),"The executed DoDistro.HC changed");
  VerifyOriginalProjectFile(disc,root,"0000Boot","0000Kernel.BIN.C",kernel);
  VerifyOriginalProjectFile(disc,root,"Compiler","Compiler.BIN.Z",compiler);
  Check(!FindRedSeaEntryOrZero(disc,root,"Kernel.BIN.C"),
        "The installed-disk kernel leaked onto the DVD");
  vm.Quit();
  std::cout<<(reference?"TempleOS":"UnholyOS")<<" ran original DoDistro.HC and built "
           <<image<<std::endl;
  return image;
}

static int TestOriginalDistro(const char *qemu,const fs::path &seed,
                               const fs::path &stock,const fs::path &dir)
{
  try {
    const auto native=BuildOriginalDistro(qemu,seed,dir/"native-build",false);
    if (const int result=TestDistroBoot(qemu,native,dir/"native-dvd",false,true,
                                       "--distro-boot-reference"))
      return result;
    const auto reference=BuildOriginalDistro(qemu,stock,dir/"stock-build",true);
    if (const int result=TestDistroBoot(qemu,reference,dir/"stock-dvd",false,true,
                                       "--distro-boot-reference"))
      return result;
    VerifyDistroMaps(FileRead(reference),FileRead(native));
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
