// Inspect the flat RAM file of a running Workstation guest.
#include "TestMPVector.hpp"
#include "TestTaskStack.hpp"
#include "TestKCfgSizes.hpp"
#include "VMware.hpp"
#include "../Adam/Gr/GrGlbls.UHPP"
#include <array>
#include <bit>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string_view>
#include <thread>

extern "C" void Date2StructCpp(CDateStruct *ds,uint64_t bits);

class CMemory
{
  std::ifstream file;
  uint64_t size;

  void Read(uint64_t address,void *dst,size_t bytes)
  {
    if (address>size || bytes>size-address)
      throw std::runtime_error("Address outside guest RAM");
    file.seekg(address);
    file.read(static_cast<char *>(dst),bytes);
  }

public:
  explicit CMemory(const char *path)
  {
    file.exceptions(std::ios::badbit|std::ios::failbit);
    file.open(path,std::ios::binary|std::ios::ate);
    size=file.tellg();
    if (!size || size%(1024*1024))
      throw std::runtime_error("Expected a flat Workstation RAM file");
  }

  void BootSizes(bool mount)
  {
    if (size!=0x20000000 && size!=0x40000000)
      throw std::runtime_error("Use the 512 or 1024 MiB boot fixture");
    CheckBootSizes(Export("blkdev"),size==0x40000000,[&](uint64_t a) {return Word(a);},mount);
    if (mount) std::cout<<"M reads T:/Probe.ISO.C through the DVD controller\n";
    std::cout<<(size>>20)<<" MiB, DVD ports, RAM disks and cache match\n";
  }

  void BootDevices()
  {
    CheckBootDevices(Export("blkdev"),[&](uint64_t a) {return Word(a);});
    std::cout<<"Nine boot devices on A, B, M through P and T through V match\n";
  }

  void Installed(char letter)
  {
    const auto drives=Export("blkdev");
    if ((Word(drives+offsetof(CBlkDevGlbls,boot_drv_let))&255)!=uint8_t(letter) ||
        !(Word(Export("SYS_RUN_LEVEL"))&RLF_ADAM_SERVER))
      throw std::runtime_error("Wrong boot drive or Adam server has not started");
    const auto table=drives+offsetof(CBlkDevGlbls,let_to_drv);
    for (int i=0;i<2;i++) {
      const auto dv=Word(table+('C'-'A'+i)*8);
      if (!dv || (Word(dv+offsetof(CDrv,fs_type))&0xFFFF)!=FSt_FAT32 ||
          Word(dv+offsetof(CDrv,prt_num))!=uint64_t(i))
        throw std::runtime_error("Expected both installed FAT32 partitions");
    }
    OncePrompt(letter,BOOT_SRC_HARDDRV);
  }

  void OncePrompt(char letter,unsigned source)
  {
    const auto base=Word(Export("gr")+offsetof(CGrGlbls,text_base));
    std::array<uint32_t,60*80> cells;
    const auto prompt=std::string(1,letter)+":/Home>";
    // Workstation can expose a frame while WinMgr clears the text plane.
    for (unsigned attempt=0;attempt<40;attempt++) {
      if (attempt)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
      Read(base,cells.data(),sizeof(cells));
      std::string text;
      text.reserve(cells.size());
      for (auto ch:cells)
        text+=char(ch&255);
      if (text.find(prompt)==text.npos)
        continue;
      if (source!=BOOT_SRC_HARDDRV) {
        const auto start=text.find(prompt+"Cd;#include \"Once\";");
        if (start==text.npos)
          continue;
        const auto next=text.find(prompt,(start/80+1)*80);
        const bool install=text.find("Install onto hard drive (y or n)?")!=text.npos;
        const bool rom=text.find("Continue booting hard drive (y or n)?")!=text.npos;
        if (install!=(source==BOOT_SRC_DVD) || rom!=(source==BOOT_SRC_ROM) ||
            (source==BOOT_SRC_NULL && (next==text.npos || next%80>=40 ||
                                      text.find("Take Tour")!=text.npos)))
          continue;
        std::cout<<prompt<<" source "<<source<<", "
                 <<(install ? "install question" : rom ? "hard drive question" : "terminal")<<'\n';
        return;
      } else if (text.find("Tip of the Day")!=text.npos &&
                 text.find("Take Tour(y or n)?")!=text.npos) {
        std::cout<<prompt<<" both partitions mounted, tip and tour prompt visible\n";
        return;
      }
    }
    throw std::runtime_error("Waiting for Once.HC on "+prompt);
  }

  void Live(unsigned source)
  {
    constexpr auto ready=RLF_BLKDEV|RLF_COMPILER|RLF_DOC|RLF_WINMGR|RLF_HOME|
                         RLF_AUTO_COMPLETE|RLF_ADAM_SERVER|RLF_ONCE_ADAM|RLF_ONCE_USER;
    if (uint16_t(Word(Export("sys_boot_src")))!=source ||
        (Word(Export("sys_run_level"))&ready)!=ready)
      throw std::runtime_error("Expected a running live DVD after OnceExe");
    const auto drives=Export("blkdev");
    const auto dv=Word(drives+offsetof(CBlkDevGlbls,let_to_drv)+('T'-'A')*8);
    if (uint8_t(Word(drives+offsetof(CBlkDevGlbls,boot_drv_let)))!='T' ||
        !dv || uint16_t(Word(dv+offsetof(CDrv,fs_type)))!=FSt_REDSEA)
      throw std::runtime_error("Expected the RedSea DVD on T");
    const auto table=drives+offsetof(CBlkDevGlbls,let_to_drv);
    const auto c=Word(table+('C'-'A')*8);
    if (c && Word(c+offsetof(CDrv,bd)))
      throw std::runtime_error("The standard live configuration mounted C");
    OncePrompt('T',source);

    // HomeSys.HC prints tS in Adam before sending the command to user1.
    // Read the saved line even when another window covers it.
    const auto doc=Word(0x100300+offsetof(CTask,put_doc));
    if (!doc)
      throw std::runtime_error("Missing Adam terminal document");
    const auto head=doc+offsetof(CDoc,head);
    auto entry=Word(head+offsetof(CDocEntryBase,last));
    for (unsigned i=0;entry && entry!=head && i<128;i++,entry=Word(entry+offsetof(CDocEntryBase,last))) {
      if (uint8_t(Word(entry+offsetof(CDocEntryBase,type)))!=DOCT_TEXT)
        continue;
      const auto tag=Word(entry+offsetof(CDocEntryBase,tag));
      if (!tag)
        continue;
      char buf[48]{};
      Read(tag,buf,sizeof(buf)-1);
      const std::string_view text(buf);
      if (text.starts_with("Boot Time:") && text.ends_with('s')) {
        std::cout<<text<<'\n';
        return;
      }
    }
    throw std::runtime_error("Missing StartUpTasks boot time in Adam");
  }

  void BootText(bool disk)
  {
    // Both stock and rewritten DVD profiles use the primary channel
    // for the first two probes and put the DVD on the secondary master.
    const auto text=Export("text");
    if (Word(text+offsetof(CTextGlbls,rows))!=60 || Word(text+offsetof(CTextGlbls,cols))!=80)
      throw std::runtime_error("Expected a 640 by 480 raw VGA screen");
    std::array<uint8_t,640*480/8> image;
    std::array<uint8_t,256*8> font;
    Read(Word(text+offsetof(CTextGlbls,raw_scrn_image)),image.data(),image.size());
    Read(Word(text+offsetof(CTextGlbls,font)),font.data(),font.size());
    const auto drives=Export("blkdev")+offsetof(CBlkDevGlbls,let_to_drv);
    auto range=[&](char letter) {
      const auto dv=Word(drives+(letter-'A')*8);
      if (!dv)
        throw std::runtime_error("Missing drive "+std::string(1,letter));
      const auto first=Word(dv+offsetof(CDrv,drv_offset));
      const auto last=first+Word(dv+offsetof(CDrv,size))-1;
      char line[48];
      std::snprintf(line,sizeof(line),"   %016" PRIX64 "-%016" PRIX64,first,last);
      return std::string(line);
    };
    CDateStruct ds;
    Date2StructCpp(&ds,Word(Export("sys_compile_time")));
    char banner[64];
    std::snprintf(banner,sizeof(banner),"TempleOS V5.030 %02d/%02d/%02d %02d:%02d:%02d",
                  ds.mon,ds.day_of_mon,ds.year%100,ds.hour,ds.min,ds.sec);
    const bool low=size<19*uint64_t(MEM_MIN_MEG)*0x100000/20;
    // BootDVDProbe prints the ATAPI retries only on an empty primary channel.
    const std::string probe=disk ? " Nope" : " ATAPI Started Read Read Nope";
    std::array<std::string,60> rows{
        banner,"",low?"!!! Requires 512Meg of RAM Memory !!!Enable IRQ's":"Enable IRQ's",
        "Subcode:0x8A Bus:0x0 Dev:0x7 Fun:0x1",
        "Port: 01F0,0000 Unit: 00  "+probe,
        "Port: 01F0,0000 Unit: 01  "+probe,
        "Port: 0170,0000 Unit: 00   ATAPI Started Found",
        "DskChg(':');","","Defined Drives:",
        "B REDSEA   RAM        0000 0000 00",range('B'),
        "T REDSEA   ATAPI      0170 0000 00",range('T'),
        "Home Dir:\"T:/Home\"","MultiCore Start","","Loading Compiler"};
    for (size_t row=0;row<rows.size();row++) {
      if (!rows[row].empty()) std::cout<<row<<' '<<rows[row]<<'\n';
      for (size_t col=0;col<80;col++) {
        const unsigned ch=col<rows[row].size()?rows[row][col]:' ';
        for (unsigned i=0;i<8;i++) {
          // RawPutChar reverses the bits of each scan line.
          const auto byte=font[ch*8+i];
          uint8_t reversed=0;
          for (unsigned j=0;j<8;j++)
            reversed=(reversed<<1)|((byte>>j)&1);
          if (image[(row*8+i)*80+col]!=reversed)
            throw std::runtime_error("Raw VGA mismatch at row "+std::to_string(row)+
                                     ", column "+std::to_string(col)+", line "+std::to_string(i));
        }
      }
    }
    std::cout<<image.size()<<" raw VGA bytes matched at "<<(size>>20)<<" MiB\n";
  }

  uint64_t Word(uint64_t address)
  {
    uint64_t value;
    Read(address,&value,sizeof(value));
    return value;
  }

  uint64_t TaskHash(uint64_t task)
  {
    const auto table=Word(task+0x3D0);
    if (!table)
      throw std::runtime_error("Missing task hash table");
    return table;
  }

  // After HashTablePurge a public global can replace its kernel export.
  // Follow CTask.hash_table in HashFind order and use CHashGlblVar.data_addr.
  uint64_t Export(std::string_view name)
  {
    uint64_t hash=0;
    for (unsigned char ch:name)
      hash=std::rotl(hash,1)+ch;
    hash+=(hash>>16)+((hash>>15)&1);
    auto table=TaskHash(0x100300);
    for (unsigned i=0;table && i<16;i++,table=Word(table)) {
      const auto mask=Word(table+8);
      if (mask>=65536)
        throw std::runtime_error("Invalid hash table mask");
      auto p=Word(Word(table+24)+8*(hash&mask));
      for (unsigned j=0;p && j<256;j++,p=Word(p)) {
        const auto type=Word(p+16)&0x1FFFF;
        if (type!=1 && type!=8)
          continue;
        char text[64]{};
        Read(Word(p+8),text,sizeof(text)-1);
        if (name==text)
          return Word(p+(type==1?64:120));
      }
    }
    throw std::runtime_error("Missing kernel export "+std::string(name));
  }

  void CheckTSS(uint64_t tss,unsigned cpu)
  {
    // CTSS.tr and CTSS.tr_ring3 follow the three stack pointers.
    const uint32_t tr=0x80+16*cpu,ring3=0x880+16*cpu;
    if (uint32_t(Word(tss+8320))!=(tr|(ring3<<16)) ||
        uint16_t(Word(tss+102))!=104)
      throw std::runtime_error("Invalid TSS selectors or I/O map");
    for (auto selector:{tr,ring3}) {
      const auto descriptor=0x8020+selector;
      const auto lo=Word(descriptor);
      const auto base=((lo>>16)&0xFFFFFF)|((lo>>32)&0xFF000000);
      // LTR sets the busy bit on the ring 0 descriptor.
      const uint64_t flags=selector==tr ? 0x008F8B000000FFFF : 0x008FE9000000FFFF;
      if ((lo&0x00FFFF000000FFFF)!=flags || base!=uint32_t(tss) ||
          Word(descriptor+8)!=(tss>>32))
        throw std::runtime_error("Invalid GDT descriptor for CPU "+std::to_string(cpu));
    }
  }

  void Check(unsigned count,bool no_mp)
  {
    if (Export("SYS_GDT_PTR")!=0x800C || Export("SYS_GDT")!=0x8020)
      throw std::runtime_error("Unexpected GDT addresses");
    if (no_mp) {
      // Configured.ISO.C sets NoMP. KMain skips Core0StartMP and the AP vector copy.
      if (count!=1 || (Word(Export("SYS_RUN_LEVEL"))&RLF_MP))
        throw std::runtime_error("Configured DVD started additional processors");
    } else {
      const auto target=CheckMPVector([&](uint64_t address,auto &bytes) {
        Read(address,bytes.data(),bytes.size());
      });
      if (Export("COREAP_16BIT_INIT_END")!=target || Export("COREAP_16BIT_INIT")+49!=target)
        throw std::runtime_error("AP startup addresses differ from kernel exports");
      std::cout<<"AP vector ends at 0x97030, AP entry 0x"<<std::hex<<target<<std::dec<<"\n";
    }
    if (Word(Export("SYS_MP_CNT"))!=count || Word(Export("SYS_MP_CNT_INITIAL"))!=count)
      throw std::runtime_error("Unexpected processor count");
    // Core0Init clears the lock. Only Core0StartMP claims it after the startup IPIs.
    if (Word(Export("SYS_MP_CNT_LOCK"))!=uint64_t(!no_mp))
      throw std::runtime_error("Unexpected AP admission lock");
    const auto slots=Word(Export("SYS_CPU_STRUCTS"));
    const auto adam=TaskHash(0x100300);
    for (unsigned i=0;i<count;i++) {
      const auto cpu=slots+0x100*i;
      const auto seth=Word(cpu+0x38),idle=Word(cpu+0x40);
      if (!slots || Word(cpu)!=cpu || Word(cpu+8)!=i || !seth || !idle || !Word(cpu+0x78))
        throw std::runtime_error("Invalid CCPU, Seth, idle task or TSS for CPU "+std::to_string(i));
      // Only Seth switches to the new CPU. Core 0 spawned the idle task.
      if (Word(seth)!=seth || Word(seth+0x1A8)!=cpu ||
          Word(idle)!=idle || Word(idle+0x1A8)!=slots)
        throw std::runtime_error("Invalid task or saved GS on CPU "+std::to_string(i));
      // CHashTable.next is the first word. CPU 0 runs Adam as Seth.
      if (Word(TaskHash(idle))!=adam || (i ? Word(TaskHash(seth)) : TaskHash(seth))!=adam)
        throw std::runtime_error("Missing Adam symbols on CPU "+std::to_string(i));
      auto word=[&](uint64_t addr) { return Word(addr); };
      if (!ValidTaskStack(idle,MEM_DFT_STK,word))
        throw std::runtime_error("Invalid idle stack on CPU "+std::to_string(i));
      // CPU 0 uses Adam's bootstrap stack. Only APs spawn a new Seth task.
      if (i && !ValidTaskStack(seth,MEM_SETH_STK,word))
        throw std::runtime_error("Invalid Seth stack on CPU "+std::to_string(i));
      CheckTSS(Word(cpu+0x78),i);
    }
    std::cout<<count<<(count==1 ? " CPU" : " CPUs")
             <<", "<<2*count-1<<" task stacks, Adam symbols, GDT at 0x8020\n";
  }
};

int main(int argc,char **argv)
try {
  char installed=0;
  if (argc>1 && std::string_view(argv[1])=="--installed") {
    if (argc<5 || (std::string_view(argv[2])!="C" && std::string_view(argv[2])!="D"))
      throw std::runtime_error("Usage: TestVMwareMP --installed C|D cpu-count memory.vmem");
    installed=*argv[2];
    argc-=2;
    argv+=2;
  }
  const bool boot=argc>1 && std::string_view(argv[1])=="--boot-sizes";
  const bool mount=argc>1 && std::string_view(argv[1])=="--boot-mount";
  const std::string_view mode=argc>1 ? argv[1] : "";
  const bool text=mode=="--boot-text" || mode=="--boot-text-disk";
  const bool devices=argc>1 && std::string_view(argv[1])=="--boot-devices";
  const bool live=mode=="--live" || mode=="--rom" || mode=="--null-source";
  if (boot || mount || text || devices || live) {argc--; argv++;}
  if (argc<3)
    throw std::runtime_error("Usage: TestVMwareMP [--boot-devices|--boot-sizes|--boot-mount|--boot-text|--boot-text-disk|--live|--rom|--null-source] cpu-count memory.vmem [...]");
  const auto count=VMwareCPUCount(argv[1]);
  for (int i=2;i<argc;i++) {
    std::cout<<argv[i]<<'\n';
    CMemory memory(argv[i]);
    memory.Check(count,devices);
    if (boot || mount) memory.BootSizes(mount);
    if (devices) memory.BootDevices();
    if (text) memory.BootText(mode=="--boot-text-disk");
    if (live) memory.Live(mode=="--live" ? BOOT_SRC_DVD : mode=="--rom" ? BOOT_SRC_ROM : BOOT_SRC_NULL);
    if (installed) memory.Installed(installed);
  }
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
