// Inspect the flat RAM file of a running Workstation guest.
#include "TestMPVector.hpp"
#include "TestTaskStack.hpp"
#include "TestKCfgSizes.hpp"
#include "VMware.hpp"
#include <bit>
#include <fstream>
#include <iostream>
#include <string_view>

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

  void BootSizes()
  {
    if (size!=0x20000000 && size!=0x40000000)
      throw std::runtime_error("Use the 512 or 1024 MiB boot fixture");
    CheckBootSizes(Export("blkdev"),size==0x40000000,[&](uint64_t a) {return Word(a);});
    std::cout<<(size>>20)<<" MiB, DVD ports, RAM disks and cache match\n";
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

  // Follow Adam's CTask.hash_table chain in HashFind order. Only
  // HTT_EXPORT_SYS_SYM entries carry the kernel addresses needed here.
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
        if ((Word(p+16)&0x1FFFF)!=1)
          continue;
        char text[64]{};
        Read(Word(p+8),text,sizeof(text)-1);
        if (name==text)
          return Word(p+64);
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

  void Check(unsigned count)
  {
    const auto target=CheckMPVector([&](uint64_t address,auto &bytes) {
      Read(address,bytes.data(),bytes.size());
    });
    if (Export("COREAP_16BIT_INIT_END")!=target ||
        Export("COREAP_16BIT_INIT")+49!=target ||
        Export("SYS_GDT_PTR")!=0x800C || Export("SYS_GDT")!=0x8020)
      throw std::runtime_error("AP startup addresses differ from kernel exports");
    if (Word(Export("SYS_MP_CNT"))!=count || Word(Export("SYS_MP_CNT_INITIAL"))!=count)
      throw std::runtime_error("Unexpected processor count");
    if (!(Word(Export("SYS_MP_CNT_LOCK"))&1))
      throw std::runtime_error("AP admission is still open");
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
             <<", "<<2*count-1<<" task stacks, Adam symbols, GDT at 0x8020, AP vector ends at 0x97030, AP entry 0x"
             <<std::hex<<target<<std::dec<<'\n';
  }
};

int main(int argc,char **argv)
try {
  const bool boot=argc>1 && std::string_view(argv[1])=="--boot-sizes";
  if (boot) {argc--; argv++;}
  if (argc<3)
    throw std::runtime_error("Usage: TestVMwareMP [--boot-sizes] cpu-count memory.vmem [...]");
  const auto count=VMwareCPUCount(argv[1]);
  for (int i=2;i<argc;i++) {
    std::cout<<argv[i]<<'\n';
    CMemory memory(argv[i]);
    memory.Check(count);
    if (boot) memory.BootSizes();
  }
  return 0;
} catch (const std::exception &error) {
  std::cerr<<error.what()<<'\n';
  return 1;
}
