#include "../../../Kernel/KernelB.hpp"

extern "C" {
extern const uint8_t BHD_START[],BHD_TEMPLATE_END[];
void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);
void PrintErrCpp(const char *fmt,int64_t argc,const uint64_t *argv,const uintptr_t *frame);
}

namespace {

constexpr char KERNEL_BIN_C[]="/Kernel.BIN.C";
constexpr size_t BHD_CODE=offsetof(CFAT32Boot,code),BHD_END=offsetof(CFAT32Boot,signature);
static_assert(BHD_CODE>=offsetof(CRedSeaBoot,code) &&
              BHD_END==offsetof(CRedSeaBoot,signature2) && BHD_CODE-2<128);

bool BootHDExtent(CDrv &dv,const CRedSeaDirEntry &de,uint16_t limit,
                  uint16_t &count,uint64_t &blk)
{
  if (de.size<sizeof(CBinFile) || de.size>uint64_t(limit)*BLK_SIZE ||
      de.clus>INT64_MAX || dv.drv_offset<0 || dv.size<=0 ||
      dv.data_area<0 || dv.spc<=0 || de.clus==uint64_t(dv.root_clus))
    return false;
  count=(de.size+BLK_SIZE-1)/BLK_SIZE;
  if (dv.fs_type==FSt_FAT32) {
    CFile f{};
    f.dv=&dv;
    f.flags=FF_CONTIGUOUS;
    f.de.clus=de.clus;
    f.de.size=de.size;
    if (!FAT32StreamEnsure(f,count,false)) return false;
  } else if (de.clus<=uint64_t(dv.data_area) || !RedSeaAllocated(dv,de.clus,count))
    return false;
  blk=Clus2BlkCpp(&dv,de.clus);
  if (blk<uint64_t(dv.drv_offset) || count>uint64_t(dv.size) ||
      blk-uint64_t(dv.drv_offset)>uint64_t(dv.size)-count)
    return false;
  CBinFile header;
  return DrvReadBytes(dv,reinterpret_cast<uint8_t *>(&header),blk*BLK_SIZE,sizeof(header)) &&
      header.jmp==0x1EEB && header.bin_signature==BIN_SIGNATURE_VAL &&
      header.file_size==de.size;
}

bool BootHDRecord(CDrv &dv,const CRedSeaDirEntry &de)
{
  if (uintptr_t(BHD_TEMPLATE_END)-uintptr_t(BHD_START)!=BLK_SIZE+6)
    return false;
  struct {
    uint16_t count,lba,limit;
  } patch;
  uint16_t count;
  uint64_t blk;
  MemCpy(&patch,BHD_START+BLK_SIZE,sizeof(patch));
  if (patch.count<BHD_CODE || patch.count+sizeof(count)>BHD_END ||
      patch.lba<BHD_CODE || patch.lba+sizeof(blk)>BHD_END ||
      !BootHDExtent(dv,de,patch.limit,count,blk))
    return false;

  CFAT32Boot br;
  auto *sector=reinterpret_cast<uint8_t *>(&br);
  if (!BlkReadCpp(&dv,sector,dv.drv_offset,1) || br.signature!=0xAA55)
    return false;
  br.jump_and_nop[0]=0xEB;
  br.jump_and_nop[1]=BHD_CODE-2;
  br.jump_and_nop[2]=0x90;
  MemCpy(br.code,BHD_START+BHD_CODE,sizeof(br.code));
  MemCpy(sector+patch.count,&count,sizeof(count));
  MemCpy(sector+patch.lba,&blk,sizeof(blk));
  return BlkWriteCpp(&dv,sector,dv.drv_offset,1);
}

// Partition-record stage of Adam/Opt/Boot/BootHDIns.HC by Terry A. Davis.
const char *BootHDInstall(CDrv &dv)
{
  CDiskLock lock(dv);
  if ((dv.bd->type!=BDT_RAM && dv.bd->type!=BDT_ATA) || !WritableFS(dv))
    return "File System Not Supported\n";
  CRedSeaDirEntry de;
  size_t prefix;
  if (!FsFileLookup(dv,KERNEL_BIN_C,false,false,de,prefix))
    return "No Kernel.BIN.C\n";
  if (!BootHDRecord(dv,de))
    return "Could not install partition boot record\n";
  return nullptr;
}

}

extern "C" uint64_t BootHDInsRecordCpp(uint8_t drv_let)
{
  auto *dv=Let2DrvCpp(drv_let,false);
  const char *err=dv && DrvCpp(drv_let)?BootHDInstall(*dv):"Drive Not Found\n";
  if (err) PrintErrCpp(err,0,nullptr,nullptr);
  else PrintCpp("Modifying partition boot record.\n",0,nullptr);
  return !err;
}
