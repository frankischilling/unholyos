#pragma once

#include <charconv>

// The fixture puts ACDefs.DATA at LBA 27078. Each ATA write uses
// max_writes=1, even when the new file occupies consecutive clusters.
constexpr uint64_t DICT_FIRST=27078,DICT_FAULT=DICT_FIRST+8948736/BLK_SIZE;

static void CheckDictionaryWrites(const fs::path &log,bool permanent)
{
  std::ifstream trace(log);
  const uint64_t blocks=(fs::file_size("Adam/AutoComplete/ACDefs.DATA")+BLK_SIZE-1)/BLK_SIZE;
  const uint64_t end=DICT_FIRST+blocks;
  uint64_t next=DICT_FIRST;
  unsigned attempts=0;
  constexpr std::string_view key="ide_sector_write sector=";
  for (std::string line;std::getline(trace,line);) {
    auto pos=line.find(key);
    if (pos==line.npos) continue;
    uint64_t sector;
    auto [stop,err]=std::from_chars(line.data()+pos+key.size(),line.data()+line.size(),sector);
    Check(err==std::errc{},"Invalid ATA sector in the dictionary trace");
    if (sector<DICT_FIRST || sector>=end) continue;
    if (sector!=next || std::string_view(stop)!=" nsectors=1")
      throw std::runtime_error("Unexpected dictionary write at "+line);
    if (sector==DICT_FAULT && (++attempts==1 || permanent)) continue;
    next++;
  }
  if (!trace.eof() || next!=(permanent?DICT_FAULT:end) || attempts!=(permanent?4U:2U))
    throw std::runtime_error("Dictionary write stopped at "+std::to_string(next)+" after "+
                             std::to_string(attempts)+" attempts at the failed sector");
  std::cout<<"Dictionary sector "<<DICT_FAULT<<" took "<<attempts<<" attempts. "
           <<next-DICT_FIRST<<" blocks written\n";
}

static int TestDictionaryInstall(int argc,char **argv,std::string_view mode)
{
  const bool reference = mode.ends_with("-reference");
  const bool write_failure = mode == "--dictionary-write-failure";
  char path[] = "/tmp/unholyos-dictionary-install-XXXXXX";
  if (argc == 5 && !mkdtemp(path))
    return 1;
  const auto dir = argc == 6 ? fs::absolute(argv[5]) : fs::path(path);
  try {
    fs::create_directories(dir);
    const auto original = FileRead(argv[4]);
    const auto disk = dir / "owned.img";
    fs::copy_file(argv[4], disk);
    fs::path fault;
    if (write_failure || mode == "--dictionary-retry") {
      fault=dir/"ata-error.conf";
      WriteQemuDiskFault(fault,"write_aio",DICT_FAULT,!write_failure);
    }
    CMonitor vm(argv[2], argv[3], dir, "pc", "512", false, disk, true, reference,
                false, fault);
    vm.Connect();
    if (!fault.empty())
      vm.Command(R"({"execute":"trace-event-set-state","arguments":{"name":"ide_sector_write","enable":true}})");
    DriveCharacterGraphics(vm, dir, reference ? "" : vm.Boot(dir / "serial.log"),
                           reference, false, false, false, false, false,
                           false, false, false, {}, {}, 0x20000000, {},
                           CStockStartup::None, write_failure
                               ? CDesktopTest::DictionaryWriteFailure
                               : CDesktopTest::DictionaryInstall);
    vm.Quit();
    if (!fault.empty()) CheckDictionaryWrites(dir/"qemu.log",write_failure);
    const auto written = FileRead(disk);
    constexpr size_t fat1 = 2080 * 512, fat2 = 2593 * 512, fat_bytes = 513 * 512;
    Check(written.size() == original.size() && written != original,
          "The dictionary did not reach the scratch disk");
    Check(written.size() >= fat2 + fat_bytes &&
              std::equal(written.begin() + fat1, written.begin() + fat2,
                         written.begin() + fat2),
          "The dictionary disk FAT mirrors differ");
    if (write_failure) {
      Check(std::equal(written.begin() + fat1, written.begin() + fat2 + fat_bytes,
                       original.begin() + fat1),
            "The failed dictionary write left allocated clusters");
      std::cout << "Both FAT copies match the original after the failed dictionary write\n";
    }
    Check(FileRead(argv[4]) == original, "The dictionary disk fixture was modified");
    if (argc == 5)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
