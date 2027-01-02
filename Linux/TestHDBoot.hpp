#pragma once

#include "../Kernel/BlkDev/DskAddDev.UHPP"

// Keep empty extents sparse in each private installer image. The guest
// still sees every sector, including a zero-filled tail at the disk end.
static void CopyBootDisk(const fs::path &image,const fs::path &disk)
{
  std::ifstream in(image,std::ios::binary);
  Check(in && !fs::exists(disk),"Expected a new installer disk");
  std::ofstream out(disk,std::ios::binary);
  static constexpr std::array<char,64*1024> zeros{};
  std::array<char,zeros.size()> buf;
  uint64_t bytes=0;
  while (in.read(buf.data(),buf.size()) || in.gcount()) {
    auto n=in.gcount();
    if (!std::memcmp(buf.data(),zeros.data(),n))
      out.seekp(n,std::ios::cur);
    else
      out.write(buf.data(),n);
    bytes+=n;
  }
  out.close();
  Check(in.eof() && !in.bad() && out && bytes==fs::file_size(image),
        "Could not copy the installer disk");
  fs::resize_file(disk,bytes);
}

static std::string HDBootMenu(CMonitor &vm,const fs::path &dir)
{
  const auto path=dir/"bios-text.bin";
  vm.Command(R"({"execute":"pmemsave","arguments":{"val":753664,"size":4000,"filename":")"+
             path.string()+R"("}})");
  const auto data=FileRead(path);
  Check(data.size()==4000,"Incomplete BIOS text buffer");
  std::string text;
  for (size_t i=0;i<data.size();i+=2) {
    auto c=data[i];
    text+=c>=' ' && c<='~'?char(c):' ';
    if (i%160==158) text+='\n';
  }
  return text;
}

static std::string WaitHDBootMenu(CMonitor &vm,const fs::path &dir)
{
  std::string menu;
  for (unsigned attempt=0;attempt<300;attempt++) {
    menu=HDBootMenu(vm,dir);
    if (menu.find("Selection:")!=std::string::npos) break;
    std::this_thread::sleep_for(50ms);
  }
  std::ofstream(dir/"bios-menu.txt")<<menu;
  return menu;
}

void ChooseHDBoot(CMonitor &vm, const fs::path &dir,char drive)
{
  const auto menu=WaitHDBootMenu(vm,dir);
  Check(menu.find("TempleOS Boot Loader")!=std::string::npos &&
        menu.find("0. Old Boot Record")!=std::string::npos &&
        menu.find(std::string("1. Drive ")+drive)!=std::string::npos &&
        menu.find("Selection:")!=std::string::npos,"Missing hard-drive boot menu");
  vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
             (dir/"bios-menu.ppm").string()+R"("}})");
  vm.Hmp("sendkey 1 35");
  vm.ResetDeadline(120s);
}

static int TestHDBoot(const char *qemu,const fs::path &disk,const fs::path &dir,
                      unsigned fs_type=FSt_FAT32,const fs::path &floppy={})
{
  try {
    fs::create_directories(dir);
    const auto serial=dir/"serial.log";
    std::array<uint8_t,BLK_SIZE> mbr;
    std::ifstream source(disk,std::ios::binary);
    Check(bool(source.read(reinterpret_cast<char *>(mbr.data()),mbr.size())),
          "Could not read the hard-drive partition table");
    source.close();
    constexpr size_t partition=offsetof(CMasterBoot,p);
    std::ostringstream volume;
    volume<<"IDE VOLUME "<<fs_type<<' '<<std::hex<<std::uppercase
          <<ReadLE(mbr,partition+offsetof(CMBRPrt,offset),4)<<' '
          <<ReadLE(mbr,partition+offsetof(CMBRPrt,size),4)<<' ';
    const auto *accel=floppy.empty()?std::getenv("FRAME_ACCEL"):nullptr;
    auto vm=CMonitor::BootHD(qemu,disk,dir,floppy,FrameMachine(accel));
    vm.Connect(accel);
    if (floppy.empty())
      ChooseHDBoot(vm,dir);
    else
      vm.ResetDeadline(120s);
    const auto boot=vm.Boot(serial);
    Check(boot.find("hard-drive boot block 0x0000000000000000, source 0x0000000000000003, shift 0x0000000000000000")!=
          std::string::npos,"Incorrect hard-drive BIOS handoff");
    std::smatch match;
    Check(std::regex_search(boot,match,std::regex(R"(text base (0x[0-9a-f]+))")),
          "Missing hard-drive desktop text address");
    CCharacterGraphicsTest test{vm,dir,boot,false,false,false,false,false,false,
                                false,false,false,{}, {},0x20000000,{},
                                CStockStartup::None,CDesktopTest::RebootPrompt};
    test.base=std::stoull(match[1].str(),nullptr,16);
    Check(test.in_memory(test.base,19200),"Invalid hard-drive desktop text address");
    test.wait([&](const auto &cells) {
      return test.visible(cells).find("D:/Home>")!=std::string::npos;
    },"Missing hard-drive desktop prompt",1200);
    test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
    test.prompt="D:/Home>";
    test.prompt_command(R"(ExeFile("::/HDBootProbe.HC");)",true);
    const auto visible=test.visible(test.wait_text("IDE END"));
    std::ofstream(dir/"guest.txt")<<visible;
    test.snapshot("guest");
    Check(visible.find("IDE BOOT 3 D 2 1F0 3F4 0")!=std::string::npos &&
          visible.find(volume.str())!=std::string::npos &&
          visible.find("IDE INSTALL 170 0 0")!=std::string::npos,
          "Hard-drive boot state differs from TempleOS");
    test.prompt_command(R"(FileWrite("HDBootWrite.TXT","ATA",3);)",true);
    test.prompt_command(R"("IDE WRITE %s DONE\n",FileRead("HDBootWrite.TXT");)");
    std::ofstream(dir/"write.txt")<<test.visible(test.wait_text("IDE WRITE ATA DONE"));
    vm.Quit();
    std::cout<<"Cold ATA/"<<(fs_type==FSt_FAT32?"FAT32":"RedSea")
             <<" boot reached D:/Home and ran HolyC without a DVD\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<ReadText(dir/"serial.log")<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
