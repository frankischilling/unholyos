#include "../Kernel/BlkDev/DskAHCI.UHPP"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include "../Kernel/BlkDev/DskAHCIImage.UHPP"

static void ImageChecks()
{
  using namespace AHCIImage;
  std::vector<uint8_t> boot(35*512);
  auto *s=boot.data();
  auto *header=s+512,*entry=header+512,*bpb=s+34*512;
  auto put=[](uint8_t *p,uint32_t x) {std::memcpy(p,&x,4);};
  s[450]=0xEE;
  s[510]=0x55;
  s[511]=0xAA;
  std::memcpy(header,"EFI PART",8);
  put(header+12,92);
  put(header+24,1);
  put(header+32,79999);
  put(header+40,34);
  put(header+48,79966);
  put(header+72,2);
  put(header+80,128);
  put(header+84,128);
  put(entry,0xC12A7328);
  put(entry+4,0x11D2F81F);
  put(entry+8,0xA0004BBA);
  put(entry+12,0x3BC93EC9);
  put(entry+32,2048);
  put(entry+40,74047);
  put(header+88,~CRC(~0U,entry,128*128));
  put(header+16,~CRC(~0U,header,92));
  bpb[12]=2;
  bpb[13]=1;
  bpb[14]=32;
  bpb[16]=2;
  put(bpb+32,72000);
  put(bpb+36,600);
  put(bpb+44,2);
  bpb[510]=0x55;
  bpb[511]=0xAA;
  bool bad_copy=false,fragmented=false;
  auto read=[&](uint64_t blk,uint8_t *out) {
    if (blk<34)
      std::memcpy(out,s+512*blk,512);
    else if (blk==2048)
      std::memcpy(out,bpb,512);
    else if (blk==3280) {
      std::memset(out,0,512);
      std::memcpy(out,"UNHOLYOSIMG",11);
      out[26]=3;
      put(out+28,4096*512);
    } else if (blk>=2080 && blk<3280) {
      unsigned index=(blk-2080)%600*128;
      for (unsigned i=0;i<128;i++) {
        unsigned clus=index+i;
        put(out+i*4,clus==4098?0x0FFFFFFF:clus+1);
      }
      if (index==128 && (fragmented || (bad_copy && blk>=2680)))
        put(out,301);
    } else
      return false;
    return true;
  };
  CExtent disk{};
  assert(Find(read,80000,disk) && disk.start==3281 && disk.count==4096);
  auto seal=[&]() {
    put(header+88,~CRC(~0U,entry,128*128));
    put(header+16,0);
    put(header+16,~CRC(~0U,header,92));
  };
  auto *dedicated=entry+128;
  put(dedicated,0x588CE627);
  put(dedicated+4,0x4049F03A);
  put(dedicated+8,0xACD1C5BC);
  put(dedicated+12,0xB09418E0);
  put(dedicated+32,75000);
  put(dedicated+40,79966);
  assert(!Find(read,80000,disk));
  seal();
  assert(Find(read,80000,disk) && disk.start==75000 && disk.count==4967);
  put(dedicated+32,74047);
  seal();
  assert(!Find(read,80000,disk));
  put(dedicated+32,75000);
  dedicated[55]=16;
  seal();
  assert(!Find(read,80000,disk));
  dedicated[55]=0;
  put(dedicated+40,79967);
  seal();
  assert(!Find(read,80000,disk));
  std::memset(dedicated,0,128);
  put(s+454,1);
  put(s+458,79999);
  put(dedicated,0xEBD0A0A2);
  put(dedicated+4,0x4433B9E5);
  put(dedicated+8,0xB668C087);
  put(dedicated+12,0xC79926B7);
  put(dedicated+32,75000);
  put(dedicated+40,79966);
  CExtent esp{};
  CData data{};
  auto scan=[&]() {return Partitions(read,80000,esp,disk,&data);};
  assert(!scan());
  seal();
  assert(scan() && data.count==1 && data.index[0]==1 &&
         data.part[0].start==75000 && data.part[0].count==4967);
  s[466]=12;
  assert(!scan());
  s[466]=0;
  for (unsigned bit:{0,62,63}) {
    dedicated[48+bit/8]=1<<(bit%8);
    seal();
    assert(!scan());
    dedicated[48+bit/8]=0;
  }
  dedicated[55]=16;
  seal();
  assert(scan());
  put(dedicated+32,74047);
  seal();
  assert(!scan());
  std::memset(dedicated,0,128);
  seal();
  bad_copy=true;
  assert(!Find(read,80000,disk));
  fragmented=true;
  assert(!Find(read,80000,disk));
  bad_copy=fragmented=false;
  entry[72]=1;
  assert(!Find(read,80000,disk));
  entry[72]=0;
  header[8]=1;
  assert(!Find(read,80000,disk));
  header[8]=0;
  bpb[13]=3;
  assert(!Find(read,80000,disk));
  bpb[13]=1;
  assert(!Find(read,79999,disk));
}

static void BIOSChecks()
{
  using namespace AHCIImage;
  uint8_t mbr[512]{},boot[512]{};
  auto put=[](uint8_t *p,uint32_t x) {std::memcpy(p,&x,4);};
  constexpr uint32_t start=363802624,size=136314880;
  mbr[510]=boot[510]=0x55;
  mbr[511]=boot[511]=0xAA;
  mbr[450]=0x0B;
  put(mbr+454,2048);
  put(mbr+458,2097152);
  mbr[466]=0x83;
  put(mbr+470,2099200);
  put(mbr+474,start-2099200);
  mbr[482]=0x0C;
  put(mbr+486,start);
  put(mbr+490,size);
  boot[12]=2;
  put(boot+28,start);
  put(boot+32,size);
  std::memcpy(boot+71,"UNHOLYOS   ",11);
  auto read=[&](uint64_t blk,uint8_t *out) {
    if (blk && blk!=start)
      return false;
    std::memcpy(out,blk?boot:mbr,512);
    return true;
  };
  CExtent volume{};
  assert(BootPartition(read,start+size,start,volume)==2);
  assert(volume.start==start && volume.count==size);
  assert(BootPartition(read,start+size,2048,volume)<0);
  assert(BootPartition(read,start+size-1,start,volume)<0);
  put(mbr+474,start-2099200+1);
  assert(BootPartition(read,start+size,start,volume)<0);
  put(mbr+474,start-2099200);
  mbr[466]=0x0F;
  assert(BootPartition(read,start+size,start,volume)<0);
  mbr[466]=0x83;
  boot[71]='X';
  assert(BootPartition(read,start+size,start,volume)<0);
  boot[71]='U';
  put(boot+28,2048);
  assert(BootPartition(read,start+size,start,volume)<0);
}

static void TrayChecks()
{
  unsigned calls=0;
  auto send=[&](const uint16_t (&cmd)[6],void *buf,int64_t bytes,uint64_t) {
    assert(!buf && !bytes);
    if (!calls++)
      assert(cmd[0]==0x1E00 && !cmd[2]);
    else
      assert(cmd[0]==0x1B00 && cmd[2]==0x0200);
    return 0;
  };
  assert(AHCIDVDTray(false,send) && calls==1);
  calls=0;
  assert(AHCIDVDTray(true,send) && calls==2);
  calls=0;
  auto attention=[&](const uint16_t (&cmd)[6],void *buf,int64_t bytes,uint64_t ms) {
    if (!calls && cmd[0]==0x1E00) {
      calls++;
      return 1;
    }
    if (cmd[0]==0x0300) {
      assert(bytes==-18 && cmd[2]==0x1200 && calls==1);
      auto *s=static_cast<uint8_t *>(buf);
      s[0]=0x70;
      s[2]=6;
      s[7]=10;
      s[12]=0x28;
      calls++;
      return 0;
    }
    if (calls==2) {
      assert(cmd[0]==0x1E00);
      calls++;
      return 0;
    }
    return send(cmd,buf,bytes,ms);
  };
  assert(AHCIDVDTray(true,attention) && calls==4);
  calls=0;
  assert(!AHCIDVDTray(true,[&](const uint16_t (&cmd)[6],void *,int64_t,uint64_t) {
    assert(cmd[0]==0x1E00);
    calls++;
    return -1;
  }) && calls==1);
}

static void DVDChecks()
{
  CAHCIHeader h{};
  CAHCITable t{};
  auto command=[&](const uint16_t (&packet)[6],unsigned bytes) {
    return AHCIPacketCommand(h,t,0x8000,0x10000,packet,bytes);
  };
  assert(command({0xA800,0x0102,0x0304,0,4,0},8192));
  assert(h.flags==0x10025 && h.table==0x8000 && !h.transferred);
  assert(t.fis[0]==0x27 && t.fis[1]==128 && t.fis[2]==0xA0 && t.fis[3]==1);
  assert(!t.fis[5] && t.fis[6]==32 && t.base==0x10000 && t.bytes_minus_one==8191);
  const uint8_t read[16]{0xA8,0,1,2,3,4,0,0,0,4};
  assert(!std::memcmp(t.atapi,read,sizeof(read)));
  assert(!command({0xA800},8194) && !command({0x0300},17));
  assert(command({0x2500},8) && t.atapi[0]==0x25 && t.bytes_minus_one==7);
  assert(command({0x0300,0,0x1200},18) && t.atapi[4]==18 && t.fis[5]==18);
  assert(command({0x1E00,0,0x100},0));
  assert(h.flags==0x25 && !t.fis[3] && !t.base && !t.bytes_minus_one && t.atapi[4]==1);

  uint8_t sense[18]{0x70,0,2,0,0,0,0,10,0,0,0,0,0x3A};
  assert(AHCIDVDSense(sense)==CDVDSense::Empty);
  sense[12]=4;
  sense[13]=1;
  assert(AHCIDVDSense(sense)==CDVDSense::Starting);
  sense[2]=6;
  sense[12]=0x28;
  assert(AHCIDVDSense(sense)==CDVDSense::Changed);
  sense[12]=0x29;
  assert(AHCIDVDSense(sense)==CDVDSense::Changed);
  sense[7]=0;
  assert(AHCIDVDSense(sense)==CDVDSense::Error);
  sense[7]=10;
  sense[2]=3;
  assert(AHCIDVDSense(sense)==CDVDSense::Error);
}

int main()
{
  TrayChecks();
  DVDChecks();
  ImageChecks();
  BIOSChecks();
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
  assert(command(AHCI_PACKET_ID,0,1) && t.fis[2]==0xA1 && h.flags==0x10005);
  assert(!command(AHCI_PACKET_ID,0,2) && !command(AHCI_PACKET_ID,1,1));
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
  std::puts("AHCI disk commands, partition bounds, ATAPI packets and DVD sense checks passed");
}
