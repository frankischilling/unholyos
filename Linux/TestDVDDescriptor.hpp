#pragma once

static void ChangeDVD(CMonitor &vm,const fs::path &media)
{
  vm.Command(R"({"execute":"blockdev-open-tray","arguments":{"device":"ide1-cd0","force":true}})");
  vm.Command(R"({"execute":"blockdev-change-medium","arguments":{"device":"ide1-cd0","filename":")"+
             fs::absolute(media).string()+R"(","format":"raw"}})");
}

static void VerifyDVDDescriptorRemount(const char *qemu,const fs::path &media,
                                      const fs::path &invalid,const fs::path &dir)
{
  fs::create_directories(dir);
  CMonitor vm(qemu,media,dir,"pc","512",false);
  vm.Connect();
  const auto boot=vm.Boot(dir/"serial.log");
  auto test=OriginalKernelTerminal(vm,dir,boot,false);
  const auto symbols=ReadBootSymbols(vm);
  test.base=ReadPhysical<1>(vm,symbols.exports.at("gr")+
                              offsetof(CGrGlbls,text_base))[0];
  Check(test.in_memory(test.base,sizeof(CCharacterGraphicsTest::Cells)),
        "Invalid DVD remount terminal text buffer");
  test.wait_text("T:/Home>");
  test.cmd("WinMax;AutoComplete(0);");

  ChangeDVD(vm,invalid);
  test.cmd(R"(Bool de=FALSE;try{DskChg('T');}catch{de=Fs->except_ch=='Drv';Fs->catch_except=TRUE;})");
  test.cmd(R"(CDrv *dd=Let2Drv('T');"DVD reject %d %d %d %d\n",de,dd->fs_type,dd->spc,dd->size|dd->data_area|dd->root_clus|dd->drv_offset;)");
  const auto rejected=test.visible(test.wait_text("DVD reject 1 3 4 0"));
  Check(rejected.find("File System Not Supported")!=std::string::npos,
        "The media change did not report the unsupported descriptor");
  test.snapshot("dvd-rejected");

  ChangeDVD(vm,media);
  test.cmd(R"(DskChg('T');"DVD restored %d %d\n",dd->fs_type,Cd("/Home");)");
  test.wait_text("DVD restored 1 1");
  test.snapshot("dvd-restored");
  vm.Quit();
  std::cout<<"DskChg cleared the rejected volume and restored the original DVD\n";
}

static int TestDVDDescriptor(const char *qemu, const fs::path &media,
                             const fs::path &dir, bool reference,
                             std::string_view id)
{
  constexpr size_t first_descriptor=16*DVD_BLK_SIZE;
  try {
    Check(id.size()==5,"DVD descriptor ID must be five characters");
    Check(fs::is_regular_file(media) &&
              fs::file_size(media)>first_descriptor+DVD_BLK_SIZE,
          "Missing DVD volume descriptor");
    fs::create_directories(dir);
    const auto image=dir/"descriptor.iso";
    fs::copy_file(media,image,fs::copy_options::overwrite_existing);
    std::fstream file(image,std::ios::in|std::ios::out|std::ios::binary);
    char primary[6];
    file.seekg(first_descriptor);
    file.read(primary,sizeof(primary));
    Check(file && primary[0]==ISOT_PRI_VOL_DESC &&
              std::string_view(primary+1,5)=="CD001",
          "Expected the primary descriptor at sector 16");
    file.seekp(first_descriptor+1);
    file.write(id.data(),id.size());
    file.close();
    Check(bool(file),"Could not write the DVD descriptor fixture");
    Check(id!="CD001","Expected an unsupported descriptor ID");
    CMonitor vm(qemu,image,dir,"pc","512",false);
    vm.Connect();
    constexpr std::string_view diagnostic="File System Not Supported";
    if (reference) {
      const auto screen=dir/"descriptor-error.ppm";
      const auto deadline=Clock::now()+20s;
      bool found=false;
      do {
        vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
                   screen.string()+R"("}})");
        found=BootScreenHas(screen,diagnostic,0);
        if (found)
          break;
        std::this_thread::sleep_for(150ms);
      } while (Clock::now()<deadline);
      Check(found,"TempleOS did not report the unsupported volume descriptor");
    } else {
      const auto output=vm.WaitSerial(dir/"serial.log","UnholyOS: Could not load compiler module");
      Check(output.find(diagnostic)!=std::string::npos &&
                output.find(BOOT_MARKER)==std::string::npos,
            "UnholyOS did not report the unsupported volume descriptor");
    }
    vm.Quit();
    std::cout<<(reference ? "TempleOS" : "UnholyOS")<<" rejected "<<id
             <<" with the optical filesystem diagnostic\n";
    if (!reference)
      VerifyDVDDescriptorRemount(qemu,media,image,dir/"remount");
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
