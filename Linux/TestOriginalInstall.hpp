#pragma once

#include "TestReferenceBoot.hpp"
#include <future>

static void WaitOriginalInstall(CMonitor &vm,const fs::path &screen,
                                std::string_view marker,std::chrono::seconds timeout,
                                std::chrono::milliseconds poll=250ms,
                                std::string_view preceding={})
{
  const auto deadline=Clock::now()+timeout;
  do {
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
               screen.string()+R"("}})");
    if (BootScreenHas(screen,marker,255,preceding.empty()?80:40,preceding)) return;
    std::this_thread::sleep_for(poll);
  } while (Clock::now()<deadline);
  throw std::runtime_error("Missing "+std::string(marker)+" in "+screen.string());
}

static void OriginalInstallClick(CMonitor &vm,int horizontal,int vertical=0)
{
  vm.Hmp("mouse_move "+std::to_string(horizontal)+' '+std::to_string(vertical));
  std::this_thread::sleep_for(150ms);
  vm.Hmp("mouse_button 1");
  std::this_thread::sleep_for(80ms);
  vm.Hmp("mouse_button 0");
}

static bool OriginalPartitionLoader(const fs::path &disk,
                                    std::span<const uint8_t> mbr, unsigned i)
{
  const size_t entry = 446 + 16 * i;
  if (mbr[entry + 4] != MBR_PT_FAT32a)
    return false;
  const auto pbr = HDDiskSector(disk, ReadLE(mbr, entry + 8, 4));
  return HasBytes(pbr, 0, "\xEB\x58\x90") && pbr[hd_code] &&
         ReadLE(pbr, hd_signature, 2) == 0xAA55;
}

// CopyTree can keep writing sectors for a long time on a software CPU.
// Check the boot records without forcing a redraw on every poll.
static void WaitInstallLoader(CMonitor &vm,const fs::path &disk,const fs::path &screen,
                              unsigned partition)
{
  const auto stop=Clock::now()+60min;
  auto last=Clock::now();
  auto written=fs::last_write_time(disk);
  while (!OriginalPartitionLoader(disk,MasterBootSector(disk),partition)) {
    const auto now=Clock::now();
    vm.CheckRunning("QEMU stopped during installation");
    const auto current=fs::last_write_time(disk);
    if (current!=written) {
      written=current;
      last=now;
    }
    if (now-last>=360s || now>=stop) {
      vm.ResetDeadline(10s);
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
                 screen.string()+R"("}})");
      throw std::runtime_error(std::string("Timed out installing the ")+
                               char('C'+partition)+" partition loader");
    }
    std::this_thread::sleep_for(250ms);
  }
}

static void VerifyOriginalInstallRecords(const fs::path &disk)
{
  const auto mbr = MasterBootSector(disk);
  Check(mbr[0] && ReadLE(mbr, 510, 2) == 0xAA55,
        "Missing installed master boot record");
  for (unsigned i = 0; i < 2; i++)
    Check(OriginalPartitionLoader(disk, mbr, i),
          "Missing installed FAT32 partition loader");
}

static void BootOriginalInstall(CMonitor &vm,const fs::path &dir,char letter,const char *accel)
{
  vm.Connect(accel);
  vm.ResetDeadline(210s);
  const auto menu=WaitHDBootMenu(vm,dir);
  Check(menu.find("TempleOS Boot Loader")!=std::string::npos &&
        menu.find("1. Drive C")!=std::string::npos &&
        menu.find("2. Drive D")!=std::string::npos &&
        menu.find("Selection:")!=std::string::npos,"Missing installed master boot menu");
  vm.Hmp(letter=='C'?"sendkey 1 150":"sendkey 2 150");
  const auto screen=dir/"desktop.ppm";
  const auto prompt=std::string(1,letter)+":/Home>";
  constexpr std::string_view tour="Take Tour(y or n)?";
  WaitOriginalInstall(vm,screen,tour,90s);
  // Focus the title bar so the click leaves the document cursor in place.
  for (unsigned i=0;i<8;i++) {
    vm.Hmp("mouse_move -120 -120");
    std::this_thread::sleep_for(30ms);
  }
  OriginalInstallClick(vm,180,22);
  CCommandInput input(vm);
  input.Tap("n");
  WaitOriginalInstall(vm,screen,prompt,45s,250ms,"Take Tour");
  input.Command(R"("Wizard boot %d\n",6*7;)");
  WaitOriginalInstall(vm,screen,"Wizard boot 42",90s);
  vm.Quit();
  std::cout<<"Cold boot from "+std::string(1,letter)+": ran HolyC (42)\n";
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
    const auto *accel=std::getenv("FRAME_ACCEL");
    CMonitorMachine machine(FrameMachine(accel));
    machine.SelectInstallIO();
    CMonitor vm(qemu,iso,live,machine,"512",false,disk,true);
    vm.Connect(accel);
    vm.ResetDeadline(150s);
    const auto screen=live/"wizard.ppm";
    WaitOriginalInstall(vm,screen,"Install onto hard drive (y or n)?",90s);
    OriginalInstallClick(vm,-220);
    vm.Hmp("sendkey y 150");
    // OSInstall.HC turns off AutoComplete. The original HomeSys.HC
    // can still be indexing the source archive and supplemental drives.
    vm.ResetDeadline(180s);
    WaitOriginalInstall(vm,screen,"machine? (y or n)?",120s);
    vm.Hmp("sendkey y 150");
    WaitOriginalInstall(vm,screen,"It's normal for this to freeze",30s);
    const auto start = Clock::now();
    vm.Hmp("sendkey spc 150");
    // VMInstallWiz runs CopyTree and BootHDIns once per partition.
    WaitInstallLoader(vm,disk,screen,0);
    const auto first=Clock::now();
    WaitInstallLoader(vm,disk,screen,1);
    vm.ResetDeadline(420s);
    WaitOriginalInstall(vm,screen,"Reboot Now (y or n)?",360s);
    const auto end = Clock::now();
    std::cout << "VMInstallWiz reached the first loader in "
              << std::chrono::duration<double>(first - start).count()
              << " s and the reboot prompt in "
              << std::chrono::duration<double>(end - start).count() << " s\n";
    vm.Quit();
    VerifyOriginalInstallRecords(disk);
    std::cout<<"The original wizard installed the master record and both FAT32 loaders\n";
    // Each cold boot has its own QEMU snapshot of the finished disk.
    // Start both processes before sending input from separate threads.
    const auto c=run/"boot-c",d=run/"boot-d";
    fs::create_directories(c);
    fs::create_directories(d);
    const auto *boot_accel=std::getenv("INSTALL_BOOT_ACCEL");
    if (!boot_accel)
      boot_accel=accel;
    const auto *boot_machine=FrameMachine(boot_accel);
    const auto cold=Clock::now();
    CMonitor drive_c(qemu,{},c,boot_machine,"512",false,disk);
    CMonitor drive_d(qemu,{},d,boot_machine,"512",false,disk);
    auto second=std::async(std::launch::async,[&] { BootOriginalInstall(drive_d,d,'D',boot_accel); });
    BootOriginalInstall(drive_c,c,'C',boot_accel);
    second.get();
    std::cout<<"Both installed drives booted in "
             <<std::chrono::duration<double>(Clock::now()-cold).count()<<" s\n";
    std::ofstream(dir/"installed-disk.txt")<<fs::absolute(disk).string()<<'\n';
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<"\nEvidence: "<<run<<'\n';
    return 1;
  }
}
