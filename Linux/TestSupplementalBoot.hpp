#pragma once

#include "../Adam/Opt/Boot/DskISORedSea.UHPP"
#include "TestSupplementalRaw.hpp"

static uint64_t BootCodeDigest(std::span<const uint8_t> code)
{
  uint64_t hash=14695981039346656037ULL;
  for (uint8_t ch:code)
    hash=(hash^ch)*1099511628211ULL;
  return hash;
}

static void VerifyDbg16Boot(const char *qemu,const fs::path &dir,const Bytes &module)
{
  // Cmp records the absolute fixups and four exports after the asm block.
  // DS points at the block in real mode, so use its original offsets.
  constexpr size_t end=0xA6;
  Check(module.size()==272 && ReadLE(module,offsetof(CBinFile,org),8)==BOOT_RAM_BASE &&
        ReadLE(module,offsetof(CBinFile,patch_table_offset),8)==end &&
        BootCodeDigest(module)==0x371B1A35B0926598ULL,
        "Dbg16 code or patch records differ from TempleOS");
  const auto run=dir/"dbg16",image=dir/"Dbg16.iso";
  fs::create_directories(run);
  Bytes dvd(32*DVD_BLK_SIZE);
  RedSeaISO9660(dvd.data(),dvd.size()/DVD_BLK_SIZE,0);
  std::copy(module.begin()+BIN_HEADER_SIZE,module.begin()+end,
            dvd.begin()+ISO_LOADER_LBA*DVD_BLK_SIZE);
  WriteDVDImage(image,dvd);
  CMonitor bios(qemu,image,run,"pc","512",false);
  bios.Connect();
  const auto until=Clock::now()+15s;
  constexpr std::string_view message="Dbg16 ready";
  for (;;) {
    const auto cells=ReadPhysical<message.size()>(bios,0x500,'h');
    bool ready=true;
    for (size_t i=0;i<message.size();i++)
      if (cells[i]!=(0x0700U|uint8_t(message[i]))) ready=false;
    if (ready) {
      Check(ReadPhysical<message.size()>(bios,0xB8000,'h')==cells,
            "Dbg16 saved cells differ from the VGA page");
      break;
    }
    Check(Clock::now()<until,"Dbg16 did not print the BIOS message");
    std::this_thread::sleep_for(50ms);
  }
  bios.Quit();
  std::cout<<"Dbg16 printed all eleven characters through INT 10h\n";
}

static void VerifyNewOSBoot(const char *qemu,const fs::path &dir,const Bytes &disk)
{
  constexpr size_t first=offsetof(CFAT32Boot,code),second=0x33*BLK_SIZE;
  const std::span<const uint8_t> bytes(disk);
  Check(disk.size()==1024*BLK_SIZE && ReadLE(disk,0,2)==0x58EB &&
        ReadLE(disk,510,2)==0xAA55 && ReadLE(disk,first+0x4B,2)==1 &&
        ReadLE(disk,first+0x51,8)==0x33 &&
        BootCodeDigest(bytes.subspan(first,0x59))==0x7AEA18B8DFF62B94ULL &&
        BootCodeDigest(bytes.subspan(second,0x1F))==0xB9A0CEA9399FD501ULL,
        "NewOS FAT32 boot record, disk address packet or second stage differs");
  const auto run=dir/"new-os",image=dir/"NewOS.img";
  fs::create_directories(run);
  CMonitor bios(qemu,{},run,"pc","512",false,image);
  bios.Connect();
  const auto until=Clock::now()+15s;
  while (ReadPhysical<1>(bios,0xB8008,'w')[0]!=0x2053204F) {
    Check(Clock::now()<until,"NewOS did not reach the second stage");
    std::this_thread::sleep_for(50ms);
  }
  Check(ReadPhysical<1>(bios,0xB8000,'w')[0]==0x20522042,
        "Missing NewOS first-stage VGA cells");
  const auto code=CaptureCompilerMemory(bios,run/"stage1.bin",BOOT_RAM_BASE+first,0x59);
  Check(std::equal(code.begin(),code.end(),disk.begin()+first),
        "BIOS did not load the original NewOS first stage");
  const auto loaded=CaptureCompilerMemory(bios,run/"stage2.bin",0x10000,0x1F);
  Check(std::equal(loaded.begin(),loaded.end(),disk.begin()+second),
        "INT 13h did not load NewOS from the recorded sector");
  bios.Quit();
  std::cout<<"NewOS wrote BR, loaded the recorded FAT32 sector and wrote OS\n";
}

static int VerifySupplementalBoot(CCharacterGraphicsTest &test,const char *qemu)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  if (test.reference)
    test.setup_ram_disk("boot16bd",'B',1023);
  else
    test.prompt_command("U8 *boot16_path;",true);
  for (const char *path:{"Sup1CodeScraps/Dbg16.HC","Sup1Videos/NewOS.HC"}) {
    const auto source=fs::path("Home/Supplemental")/path;
    const auto name="B:/"+source.filename().string();
    if (test.reference)
      test.upload_file(fs::absolute(source),name);
    else {
      test.prompt_command("boot16_path=\"::/"+source.generic_string()+".Z\";",true);
      const auto marker=source.stem().string()+" copy ";
      test.prompt_command("\""+marker+"%d\\n\",Copy(boot16_path,\""+name+"\");");
      test.wait_text_at_column(marker+"1",1);
    }
  }
  test.upload_file(fs::absolute("Linux/Fixtures/Dbg16Boot.HC"),"B:/Dbg16Boot.HC");
  test.upload_file(fs::absolute("Linux/Fixtures/SupplementalBoot.HC"),"B:/BootTest.HC");
  test.cmd(R"(DocClear(,1);ExeFile("B:/BootTest.HC");)");
  const auto [code,size,disk]=test.addresses("Supplemental boot ",{272,8,1024*BLK_SIZE},1000);
  Check(ReadPhysical<1>(test.vm,size)[0]==272,"Wrong Dbg16 module size");
  test.vm.Command(R"({"execute":"stop"})");
  const auto module=CaptureCompilerMemory(test.vm,test.dir/"Dbg16Boot.BIN.C",code,272);
  const auto volume=CaptureCompilerMemory(test.vm,test.dir/"NewOS.img",disk,1024*BLK_SIZE);
  test.vm.Quit();
  VerifyDbg16Boot(qemu,test.dir,module);
  VerifyNewOSBoot(qemu,test.dir,volume);
  return 0;
}
