// Use the guest's internal byte reader on MakeFAT32's disposable image.
// Only the disk and the FAT sector cache are supplied by this host test.
#include "../Kernel/BlkDev/FileSysFAT.UHPP"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>

static std::ifstream disk;
static std::array<uint32_t,BLK_SIZE/4> fat;
static size_t transfers;

static void Check(bool okay,const char *what)
{
  if (okay) return;
  std::fprintf(stderr,"FAT32 byte read failed for %s\n",what);
  std::exit(1);
}

static bool Read(void *buf,uint64_t pos,size_t bytes)
{
  disk.seekg(pos);
  return bool(disk.read(static_cast<char *>(buf),bytes));
}

bool DrvFATRead(const CDrv &,uint64_t index,void *buf,size_t offset,size_t bytes)
{
  if (index || offset>BLK_SIZE || bytes>BLK_SIZE-offset) return false;
  std::memcpy(buf,reinterpret_cast<const uint8_t *>(fat.data())+offset,bytes);
  return true;
}

bool DrvFATInspect(const CDrv &dv,uint64_t index,uint32_t *buf)
{
  return DrvFATRead(dv,index,buf,0,BLK_SIZE);
}

bool DrvReadBytes(const CDrv &,uint8_t *buf,uint64_t pos,size_t bytes)
{
  transfers++;
  return Read(buf,pos,bytes);
}

int main(int argc,char **argv)
{
  if (argc!=2) return 2;
  disk.open(argv[1],std::ios::binary);
  CFAT32Boot br;
  CDrv dv{};
  CBlkDev bd{};
  dv.bd=&bd;
  dv.drv_offset=2048;
  Check(Read(&br,dv.drv_offset*BLK_SIZE,sizeof(br)) && br.sects_per_clus==2,"boot record");
  dv.spc=br.sects_per_clus;
  dv.size=br.sects;
  dv.fat1=dv.drv_offset+br.reserved_sects;
  dv.fat2=dv.fat1+br.sects_per_fat;
  dv.data_area=dv.fat2+br.sects_per_fat-2*dv.spc;
  bd.max_blk=dv.drv_offset+dv.size-1;
  Check(Read(fat.data(),dv.fat1*BLK_SIZE,BLK_SIZE),"first FAT sector");
  Check(fat[16]==16 && fat[17]==1 && fat[18]>=FAT32_EOC,"fixture links");
  for (bool held:{false,true}) {
    dv.owning_task=held?CurrentTask():nullptr;
    std::array<uint8_t,2501> buf{};
    Check(FAT32ReadChain(dv,5,0,buf.data(),buf.size()),"fragmented FRAG.BIN");
    for (size_t i=0;i<buf.size();i++)
      Check(buf[i]==uint8_t(i*37+(i>>8)+1),"fragmented bytes");
    transfers=0;
    Check(!FAT32ReadChain(dv,16,0,buf.data(),1500),"loop");
    Check(!FAT32ReadChain(dv,17,0,buf.data(),100),"reserved cluster");
    const auto saved=fat[18];
    for (uint32_t link:{saved,0U,1U,0x0FFFFFF7U}) {
      fat[18]=link;
      Check(!FAT32ReadChain(dv,18,0,buf.data(),1500),"short or invalid chain");
    }
    fat[18]=saved;
    Check(!transfers,"data transfer on a rejected extent");
  }
  std::puts("Native FAT32 byte reads checked both lock states and rejected malformed chains.");
}
