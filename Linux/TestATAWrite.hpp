#pragma once

#include "TestATACommands.hpp"

constexpr std::string_view raw_ata_exceptions[]{"BlkDev"};
constexpr CTextProbe raw_ata_probe{
    "raw-ata", "/AtaRawBlocksProbe.HC", "", "ATA raw blocks ", "ATA raw blocks ",
    "ATA raw blocks FF\n", raw_ata_exceptions};
constexpr std::string_view ata_reject_exceptions[]{"BlkDev","Drv","Drv","Drv","BlkDev"};
constexpr CTextProbe ata_reject_probe{
    "ata-reject", "/AtaWriteRejectProbe.HC", "", "ATA reject probe ", "ATA reject probe ",
    "ATA reject probe 1F\n", ata_reject_exceptions};

static int TestATAWrite(char **argv,std::string_view mode)
{
  char path[]="/tmp/unholyos-ata-XXXXXX";
  if (!mkdtemp(path)) return 1;
  fs::path dir=path,disk=dir/"owned.img";
  try {
    auto original=FileRead(argv[4]);
    constexpr size_t size=68699136,bytes=130*512,start=size-131*512;
    Check(original.size()==size,"Wrong ATA fixture geometry");
    Check(std::all_of(original.begin()+start-512,original.end(),
                     [](uint8_t b){return b==0;}),"ATA fixture scratch area is not empty");
    fs::copy_file(argv[4],disk);
    fs::path fault;
    if (mode != "--ata-write") {
      fault = dir / "ata-error.conf";
      WriteQemuDiskFault(fault, mode == "--ata-retry-read" ? "read_aio" : "write_aio",
                         (mode=="--ata-retry-read" ? start/512 : size/512-512)+70,true);
    }
    auto expected=original;
    for (size_t i=0;i<bytes;i++) expected[start+i]=i*37+(i>>8)+90;
    for (unsigned pass=0;pass<2;pass++) {
      auto run=dir/(pass?"reboot":"write");
      fs::create_directory(run);
      CMonitor vm(argv[2],argv[3],run,"pc","512",false,disk,true,false,false,
                  pass ? fs::path{} : fault);
      vm.Connect();
      if (!pass && fault.empty())
        TraceATACommands(vm);
      auto output=vm.Boot(run/"serial.log");
      CheckProgramOutput(output,"/AtaWriteProbe.HC",
          pass?"ATA persisted pattern\nATA write probe 3F\n":
               "ATA wrote pattern\nATA write probe 3F\n",'1');
      Check(TextProbeOutput(output,ata_reject_probe,ata_reject_probe.source)==ata_reject_probe.expected,
            "ATA rejection tags or block contents differed");
      CheckProgramOutput(output,"/AtaRecoveryProbe.HC","ATA recovery probe 7\n",'1');
      CheckProgramOutput(output,"/AtaWriteGroups.HC","ATA groups F DONE\n",'1');
      Check(TextProbeOutput(output,raw_ata_probe,raw_ata_probe.source)==raw_ata_probe.expected,
            "The raw ATA source probe did not verify its transfers and bounds");
      Check(output.find("UnholyOS: ATA partial sectors 0x0000000000000001\r\n")!=std::string::npos,
            "ATA partial sector write or restore failed");
      Check(TextProbeOutput(output,fat_reject_probe,fat_reject_probe.source)==fat_reject_probe.expected,
            "FAT32 protection or malformed chain handling differed after ATA writes");
      vm.Quit();
      // 130 default one-sector commands, five with explicit limits,
      // two raw commands and four partial-sector updates.
      if (!pass && fault.empty()) CheckATAWriteCommands(run/"qemu.log",141);
      Check(FileRead(disk)==expected,"ATA disk bytes differed from expected image");
    }
    Check(FileRead(argv[4])==original,"Original ATA fixture was modified");
    if (fault.empty())
      std::cout << "Verified ATA writes, protection, exact disk bytes and cold reboot\n";
    else
      std::cout << "Recovered an ATA " << (mode == "--ata-retry-read" ? "read" : "write")
                << " error and verified the disk after a cold boot\n";
    fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<ReadText(dir/"write/serial.log")<<ReadText(dir/"reboot/serial.log")
             <<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
