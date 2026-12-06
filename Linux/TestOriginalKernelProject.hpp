#pragma once

static void VerifyOriginalProjectFile(const Bytes &disc, uint64_t root,
                                      const char *directory, const char *name,
                                      const fs::path &path)
{
  constexpr uint64_t block=512;
  const auto parent=FindRedSeaEntry(disc,root,directory);
  const auto entry=FindRedSeaEntry(disc,ReadLE(disc,parent+40,8),name);
  const auto start=ReadLE(disc,entry+40,8);
  const auto bytes=ReadLE(disc,entry+48,8);
  const auto file=FileRead(path);
  if (file.empty() || bytes!=file.size() || start>=disc.size()/block ||
      bytes>disc.size()-start*block ||
      !std::equal(file.begin(),file.end(),disc.begin()+start*block))
    throw std::runtime_error(std::string("Rebuilt DVD differs from the compiled ")+name);
}

static int TestOriginalKernelProject(const char *qemu, const fs::path &seed,
                                     const fs::path &stock, const fs::path &dir)
{
  const auto build=dir/"guest-build", image=build/"Rebuilt.ISO.C";
  try {
    fs::create_directories(build);
    CMonitor vm(qemu,seed,build,"pc","512",false);
    vm.Connect();
    vm.ResetDeadline(150s);
    const auto output=vm.WaitSerial(build/"serial.log","Kernel project finished\n");
    Check(output.find("Kernel project result 1\n")!=std::string::npos &&
              output.find("Kernel project compiler errors 0\n")!=std::string::npos &&
              output.find("Kernel project kernel errors 0\n")!=std::string::npos,
          "Original Compiler.PRJ, Kernel.PRJ or RedSeaISO failed");
    constexpr std::string_view clean="Errs:0 Warns:0 Code:";
    const auto compiler=output.find(clean);
    Check(compiler!=std::string::npos &&
              output.find(clean,compiler+clean.size())!=std::string::npos,
          "The original projects did not both compile without warnings");
    vm.Command(R"({"execute":"stop"})");
    const auto kernel=CaptureGuestFile(vm,build,output,"Kernel.BIN.C");
    const auto compiler_file=CaptureGuestFile(vm,build,output,"Compiler.BIN.Z");
    CaptureGuestFile(vm,build,output,"Rebuilt.ISO.C");
    vm.Quit();

    constexpr size_t dvd=2048, redsea=88*512;
    const auto disc=FileRead(image);
    Check(disc.size()>redsea+512 && disc.size()%dvd==0 &&
              HasBytes(disc,16*dvd+1,"CD001") && disc[redsea+3]==0x88,
          "Invalid guest-built RedSea DVD");
    const auto root=ReadLE(disc,redsea+24,8);
    VerifyOriginalProjectFile(disc,root,"0000Boot","0000Kernel.BIN.C",kernel);
    VerifyOriginalProjectFile(disc,root,"Compiler","Compiler.BIN.Z",compiler_file);
    std::cout<<"Verified both guest-built binaries in "<<image<<std::endl;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<build<<'\n';
    return 1;
  }

  if (const int result=TestDistroBoot(qemu,stock,dir/"stock-boot",false,true,
                                      "--distro-boot-reference"))
    return result;
  return TestDistroBoot(qemu,image,dir/"rebuilt-boot",false,true,
                        "--distro-boot-reference");
}
