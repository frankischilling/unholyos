#pragma once

#include "TestATACommands.hpp"

#include "../Kernel/BlkDev/DskATA.UHPP"
#include "../Kernel/PCIBIOS.UHPP"

static_assert([] {
  CPCIClassList list;
  list.Add(0x8A,0x000101);
  list.Add(0x01,0x001F00);
  list.Add(0x8A,0x010000);
  list.Add(0xFF,0x010100);
  if (list.entries[0]!=0x01001F00 || list.entries[1]!=0x8A000101 ||
      list.entries[2]!=0x8A010000 || list.entries[3]!=0xFF010100)
    return false;
  for (unsigned i=0;i<60;i++)
    if (!list.Add(0,i))
      return false;
  return !list.Add(0,60) && list.count==64 && list.entries[63]==0xFF010100;
}());

static_assert([] {
  uint16_t id[256]{};
  bool ext=true;
  id[49]=0x200;
  id[60]=1234;
  id[83]=0x4400;
  id[100]=256;
  id[102]=1;
  if (ATASectors(id,ext)!=1234 || ext) return false;
  id[86]=0x400;
  if (ATASectors(id,ext)!=0x100000100ULL || !ext) return false;
  id[103]=1;
  if (ATASectors(id,ext) || ext) return false;
  id[103]=0;
  id[106]=0x5000;
  id[117]=2048;
  return !ATASectors(id,ext) && !ext;
}());

static int TestATALBA48(int argc,char **argv,bool reference)
{
  constexpr CTextProbe native[]{
      {"ata-native-max","/ATANativeMaxProbe.HC","","ATA native ","DONE",
       "ATA native 1000000FF 100 100000100 DONE\n",{},true},
      {"ata-units","/AtaUnits.HC","","ATA release ","ATA units 1F DONE",
       "ATA release F DONE\nATA units 1F DONE\n",{},true}};
  static constexpr std::string_view exceptions[]{"BlkDev"};
  constexpr CTextProbe probe{
      "ata-lba48", "/AtaLBA48Probe.HC", "", "ATA LBA48 ",
      "ATA LBA48 ", "ATA LBA48 3F\n", exceptions};
  char path[]="/tmp/unholyos-ata-lba48-XXXXXX";
  if (argc==4 && !mkdtemp(path))
    return 1;
  auto dir=argc==5?fs::absolute(argv[4]):fs::path(path);
  try {
    if (argc==5)
      Check(fs::create_directory(dir),"ATA capture directory already exists");
    if (!reference) {
      VerifyHostModuleMedia(argv[3],"Linux/Fixtures/ATANativeMaxProbe.HC","ATANativeMaxProbe.HC");
      VerifyHostModuleMedia(argv[3],"Linux/Fixtures/AtaUnits.HC","AtaUnits.HC");
      VerifyHostModuleMedia(argv[3],"Linux/Fixtures/AtaLBA48Probe.HC","AtaLBA48Probe.HC");
    }
    constexpr uint64_t last=0x1000000FF,first=0xFFFFFFF,blk=512;
    const auto disk=dir/"owned.img";
    std::ofstream out(disk,std::ios::binary);
    out.seekp(last*blk);
    out.put(0x69);
    out.seekp((last+1)*blk-1);
    out.put(char(0x96));
    out.close();
    Check(bool(out),"Could not create sparse ATA image");
    const auto slave=dir/"unit1.img";
    Bytes expected(8192*blk);
    expected[expected.size()-blk]=0x6A;
    expected.back()=0x95;
    std::ofstream second(slave,std::ios::binary);
    second.write(reinterpret_cast<const char *>(expected.data()),expected.size());
    second.close();
    Check(bool(second),"Could not create the second ATA disk");
    auto vm=CMonitor::ATAUnits(argv[2],argv[3],dir,disk,slave,reference);
    vm.Connect();
    if (reference)
      DriveCharacterGraphics(vm,dir,"",true,false,false,false,false,
                             false,false,false,false,native);
    else {
      const auto output=vm.Boot(dir/"serial.log");
      for (const auto &test:native)
        CheckBootSourceProbe(output,test,dir);
      CheckBootSourceProbe(output,probe,dir);
    }
    vm.Quit();

    Check(fs::file_size(disk)==(last+1)*blk,"ATA disk size changed");
    std::ifstream in(disk,std::ios::binary);
    auto sector=[&](uint64_t lba,uint8_t value) {
      Bytes data(blk);
      in.seekg(lba*blk);
      in.read(reinterpret_cast<char *>(data.data()),blk);
      if (!in || data!=Bytes(blk,value))
        throw std::runtime_error("Wrong data at LBA "+std::to_string(lba));
    };
    sector(299,0);
    for (unsigned i=0;i<4;i++) {
      sector(300+i,0x31+i);
      std::fill_n(expected.begin()+(300+i)*blk,blk,0x41+i);
    }
    sector(304,0);
    Check(FileRead(slave)==expected,"Wrong bytes on IDE unit 1");
    sector(first-1,0);
    for (unsigned i=0;i<130;i++)
      sector(first+i,reference?0:i+1);
    sector(first+130,0);
    sector(last-1,0);
    if (reference) {
      in.seekg(last*blk);
      Check(in.get()==0x69 && in.seekg((last+1)*blk-1).get()==0x96,
            "Native maximum probe changed the last sector");
    } else
      sector(last,0xA5);
    // A truncated address would alias the start of the disk.
    for (unsigned i=0;i<129;i++)
      sector(i,0);
    sector(uint32_t(last),0);
    if (argc==4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}

constexpr CTextProbe ata_whole_probe{
    "ata-whole-device",  "/AtaWholeProbe.HC",     "", "Whole ATA device ",
    "Whole ATA device ", "Whole ATA device 0F\n", {}, true};

static int TestATAWhole(int argc, char **argv, bool reference)
{
  char path[] = "/tmp/unholyos-ata-whole-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  auto dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    if (argc == 5)
      Check(fs::create_directory(dir), "ATA capture directory already exists");
    constexpr size_t blk = 512, blocks = 12000;
    Bytes image(blk * blocks);
    image[3 * blk] = 0x42;
    image[4 * blk - 1] = 0x81;
    const auto disk = dir / "owned.img";
    std::ofstream out(disk, std::ios::binary);
    out.write(reinterpret_cast<const char *>(image.data()), image.size());
    out.close();
    Check(bool(out), "Could not create the blank ATA image");
    if (!reference) {
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/AtaWholeProbe.HC",
                            "AtaWholeProbe.HC");
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/AtaWriteEntryProbe.HC",
                            "AtaWriteEntryProbe.HC");
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/AtaFaultProbe.HC",
                            "AtaFaultProbe.HC");
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/AtaClusterProbe.HC",
                            "AtaClusterProbe.HC");
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/AtaStreamProbe.HC",
                            "AtaStreamProbe.HC");
      VerifyHostModuleMedia(argv[3], "Linux/Fixtures/AtaFinalWrite.HC",
                            "AtaFinalWrite.HC");
    }
    std::fill(image.end() - blk, image.end(), 0xA5);
    for (const char *phase : {"write", "reboot"}) {
      auto run = dir / phase;
      fs::create_directory(run);
      const bool read=std::string_view(phase)=="write";
      const auto fault=run/"persistent.conf";
      WriteQemuDiskFault(fault,read?"read_aio":"write_aio",read?4000:4001,false,
                         read?"read":"write");
      constexpr std::string_view errors[]{"BlkDev","BlkDev","BlkDev","BlkDev"};
      // ATAWriteBlks checks BSY after the last sector. An idle ERR can
      // return success to HolyC even though the disk kept the old bytes.
      const CTextProbe probes[]{ata_whole_probe,
          {"ata-write-entry","/AtaWriteEntryProbe.HC","","ATA write entry ","DONE",
           "ATA write entry FF DONE\n",{},true},
          {"ata-fault","/AtaFaultProbe.HC","","ATA faults ","DONE",
           read?"ATA faults 6EE state 1F DONE\n":"ATA faults 56D state 1F DONE\n",
           std::span(errors).first(read?2:0),true},
          {"ata-cluster","/AtaClusterProbe.HC","","ATA cluster ","DONE",
           read?"ATA cluster 3BA bitmap 1BE DONE\n":"ATA cluster 375 bitmap 17D DONE\n",
           std::span(errors).first(read?4:0),true},
          {"ata-stream","/AtaStreamProbe.HC","","ATA stream ","DONE",
           read?"ATA stream F 0 DONE\n":"ATA stream F F DONE\n",
           std::span(errors).first(read?4:0),true},
          {"ata-final","/AtaFinalWrite.HC","","ATA final ","DONE",
           read?"ATA final 3FF 0 DONE\n":"ATA final 3FF 1 DONE\n",{},true}};
      CMonitor vm(argv[2], argv[3], run, "pc", "512", false, disk, true,
                  reference, false, fault);
      vm.Connect();
      TraceATACommands(vm);
      if (reference)
        DriveCharacterGraphics(vm, run, "", true, false, false, false, false,
                               false, false, false, false,
                               probes);
      else {
        const auto output=vm.Boot(run/"serial.log");
        for (const auto &probe:probes)
          CheckBootSourceProbe(output,probe,run);
      }
      vm.Quit();
      // The write-fault pass also walks four placements of the
      // failing sector in a buffered stream.
      CheckATAWriteCommands(run/"qemu.log",read?20:45);
      Check(FileRead(disk) == image,
            "The whole-device write changed other sectors");
    }
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
