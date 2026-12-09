#pragma once

#include "TestReferenceBoot.hpp"

static void WaitOriginalInstall(CMonitor &vm,const fs::path &screen,
                                std::string_view marker,std::chrono::seconds timeout,
                                std::chrono::milliseconds poll=250ms)
{
  const auto deadline=Clock::now()+timeout;
  do {
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
               screen.string()+R"("}})");
    if (BootScreenHas(screen,marker)) return;
    std::this_thread::sleep_for(poll);
  } while (Clock::now()<deadline);
  throw std::runtime_error("Missing "+std::string(marker)+" in "+screen.string());
}

static void OriginalInstallClick(CMonitor &vm,int horizontal)
{
  vm.Hmp("mouse_move "+std::to_string(horizontal)+" 0");
  std::this_thread::sleep_for(150ms);
  vm.Hmp("mouse_button 1");
  std::this_thread::sleep_for(80ms);
  vm.Hmp("mouse_button 0");
}

static void VerifyOriginalInstallRecords(const fs::path &disk)
{
  std::ifstream file(disk,std::ios::binary);
  const auto sector=[&](uint64_t lba) {
    Bytes data(BLK_SIZE);
    file.seekg(lba*BLK_SIZE);
    Check(bool(file.read(reinterpret_cast<char *>(data.data()),data.size())),
          "Incomplete installer disk sector");
    return data;
  };
  const auto mbr=sector(0);
  Check(mbr[0] && ReadLE(mbr,510,2)==0xAA55,"Missing installed master boot record");
  for (unsigned i=0;i<2;i++) {
    const size_t entry=446+16*i;
    Check(mbr[entry+4]==MBR_PT_FAT32a,"Expected a FAT32 partition");
    const auto pbr=sector(ReadLE(mbr,entry+8,4));
    Check(HasBytes(pbr,0,"\xEB\x58\x90") && pbr[90] && ReadLE(pbr,510,2)==0xAA55,
          "Missing installed FAT32 partition loader");
  }
}

static void BootOriginalInstall(const char *qemu,const fs::path &disk,
                                const fs::path &dir,char letter)
{
  fs::create_directories(dir);
  CMonitor vm(qemu,{},dir,"pc","512",false,disk);
  vm.Connect();
  vm.ResetDeadline(210s);
  std::string menu;
  for (unsigned i=0;i<300;i++) {
    menu=HDBootMenu(vm,dir);
    if (menu.find("Selection:")!=std::string::npos) break;
    std::this_thread::sleep_for(50ms);
  }
  std::ofstream(dir/"bios-menu.txt")<<menu;
  Check(menu.find("TempleOS Boot Loader")!=std::string::npos &&
        menu.find("1. Drive C")!=std::string::npos &&
        menu.find("2. Drive D")!=std::string::npos &&
        menu.find("Selection:")!=std::string::npos,"Missing installed master boot menu");
  vm.Hmp(letter=='C'?"sendkey 1 150":"sendkey 2 150");
  const auto screen=dir/"desktop.ppm";
  WaitOriginalInstall(vm,screen,std::string(1,letter)+":/Home>",90s);
  WaitOriginalInstall(vm,screen,"Take Tour(y or n)?",90s);
  OriginalInstallClick(vm,-220);
  vm.Hmp("sendkey n 150");
  std::this_thread::sleep_for(350ms);
  TypeGuestText(vm,R"("Wizard boot %d\n",6*7;)",false);
  vm.Hmp("sendkey ret 100");
  WaitOriginalInstall(vm,screen,"Wizard boot 42",90s);
  vm.Quit();
  std::cout<<"Cold boot from "<<letter<<": ran HolyC (42)\n";
}

static int TestOriginalInstall(const char *qemu,const fs::path &iso,const fs::path &dir)
{
  fs::path run=dir;
  try {
    fs::create_directories(dir);
    auto name=(dir/"install-XXXXXX").string();
    Check(mkdtemp(name.data()),"Could not create a scratch install directory");
    run=name;
    const auto disk=run/"owned.img";
    constexpr uint64_t blocks=32*63*255;
    std::ofstream blank(disk,std::ios::binary);
    blank.seekp(blocks*BLK_SIZE-1);
    blank.put('\0');
    blank.close();
    Check(bool(blank),"Could not create the scratch disk");

    const auto live=run/"live";
    fs::create_directories(live);
    CMonitor vm(qemu,iso,live,"pc","512",false,disk,true);
    vm.Connect();
    vm.ResetDeadline(150s);
    const auto screen=live/"wizard.ppm";
    WaitOriginalInstall(vm,screen,"Install onto hard drive (y or n)?",90s);
    OriginalInstallClick(vm,-220);
    vm.Hmp("sendkey y 150");
    WaitOriginalInstall(vm,screen,"machine? (y or n)?",30s);
    vm.Hmp("sendkey y 150");
    WaitOriginalInstall(vm,screen,"It's normal for this to freeze",30s);
    vm.Hmp("sendkey spc 150");
    vm.ResetDeadline(300s);
    WaitOriginalInstall(vm,screen,"Reboot Now (y or n)?",260s,1s);
    vm.Quit();
    VerifyOriginalInstallRecords(disk);
    std::cout<<"The original wizard installed the master record and both FAT32 loaders\n";
    BootOriginalInstall(qemu,disk,run/"boot-c",'C');
    BootOriginalInstall(qemu,disk,run/"boot-d",'D');
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<"\nEvidence: "<<run<<'\n';
    return 1;
  }
}
