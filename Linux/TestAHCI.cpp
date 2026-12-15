#include "../Kernel/BlkDev/DskAHCI.UHPP"
#include <cassert>
#include <cstdio>

int main()
{
  uint16_t id[256]{};
  assert(!AHCISectors(id));
  id[49]=0x300;
  id[83]=0x7400;
  constexpr uint32_t size=312581808;
  id[100]=uint16_t(size);
  id[101]=size>>16;
  assert(AHCISectors(id)==size);
  id[106]=0x5000;
  id[117]=2048;
  assert(!AHCISectors(id));
  id[117]=256;
  assert(AHCISectors(id)==size);
  id[102]=1;
  assert(!AHCISectors(id));
  id[102]=0;
  id[83]=0x7000;
  assert(!AHCISectors(id));

  CAHCIHeader h{};
  CAHCITable t{};
  auto command=[&](uint8_t cmd,uint32_t lba,uint8_t cnt) {
    return AHCICommand(h,t,0x8000,0x10000,cmd,lba,cnt,size);
  };
  assert(command(AHCI_ID,0,1) && h.flags==0x10005 && t.fis[2]==0xEC);
  assert(t.bytes_minus_one==511 && !t.fis[12]);
  assert(command(AHCI_READ,0x11020304,128));
  assert(t.fis[0]==0x27 && t.fis[1]==128 && t.fis[2]==0x25);
  assert(t.fis[4]==4 && t.fis[5]==3 && t.fis[6]==2 && t.fis[7]==64 && t.fis[8]==17);
  assert(h.table==0x8000 && t.base==0x10000 && t.bytes_minus_one==65535 && t.fis[12]==128);
  assert(command(AHCI_WRITE,size-1,1) && h.flags==0x10045 && t.fis[2]==0x35);
  assert(!command(AHCI_WRITE,size-1,2) && !command(AHCI_WRITE,0xFFFFFFFF,2));
  assert(!command(AHCI_READ,1,0) && !command(AHCI_READ,0,129));
  assert(command(AHCI_FLUSH,0,0) && h.flags==5 && t.fis[2]==0xEA);
  assert(!t.base && !t.fis[12] && !t.fis[4] && !command(0,0,0));
  CAHCIWindow w{2048,4096};
  assert(w.Contains(2048*512,2048*512));
  assert(!w.Contains(0,512) && !w.Contains(2048*512-1,2));
  assert(!w.Contains(4096*512-4,5) && !w.Contains(4096*512,1));
  assert(!w.Contains(2048*512,SIZE_MAX) && !CAHCIWindow{}.Contains(0,512));
  std::puts("AHCI capacity, DMA commands, flush and partition bounds passed");
}
