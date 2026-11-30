#include "../KernelB.hpp"
#include "DskAddDev.hpp"

// Resolve the exact MBR or EBR slot and retain its other bytes.
bool DrvTypeSet(CDrv &dv,uint8_t type,bool write,uint64_t *partition_size)
{
  if (!dv.bd || dv.bd->type!=BDT_ATA || (dv.bd->flags&BDF_READ_ONLY) ||
      DrvHasImageDependents(dv) ||
      dv.drv_offset<=0 || dv.size<=0)
    return false;
  CATAPartition parts[DRVS_NUM];
  size_t count;
  if (!ATAPartitions(*dv.bd,parts,count))
    return false;
  for (size_t i=0;i<count;i++) {
    const auto &part=parts[i];
    if (part.prt_num!=uint64_t(dv.prt_num))
      continue;
    if ((!MBRFAT32Type(part.type) && part.type!=MBR_PT_REDSEA && part.type!=1) ||
        part.offset!=uint64_t(dv.drv_offset) || part.size<uint64_t(dv.size))
      return false;
    if (partition_size) *partition_size=part.size;
    if (!write) return true;
    uint64_t pos=part.table*BLK_SIZE;
    uint8_t mbr[BLK_SIZE];
    if (!BlkDevReadBytes(*dv.bd,mbr,pos,sizeof(mbr)))
      return false;
    auto *p=mbr+offsetof(CMasterBoot,p)+part.slot*sizeof(CMBRPrt);
    p[offsetof(CMBRPrt,active)]=0x80;
    p[offsetof(CMBRPrt,type)]=type;
    return BlkDevWriteBytes(*dv.bd,mbr,pos,sizeof(mbr));
  }
  return false;
}

extern "C" void FmtCpp(uint8_t drv_let, uint8_t quick, uint8_t confirm, int64_t type)
{
  auto *dv=Let2DrvCpp(drv_let,false);
  if (confirm && !AreYouSureCpp())
    return;
  if (!dv || !dv->bd) {
    PutS("Invalid Drive\n");
    return;
  }
  if (dv->bd->flags&BDF_READ_ONLY || DrvHasImageDependents(*dv)) {
    PutS("Drive Read Only\n");
    return;
  }
  bool res=false;
  if (type==FSt_FAT32 && dv->bd->type==BDT_ATA)
    res=FAT32Fmt(*dv,quick);
  else if (type==FSt_REDSEA && dv->bd->type==BDT_ATA && dv->drv_offset>0)
    res=RedSeaFormatDrive(*dv,quick);
  else if ((dv->bd->type==BDT_RAM || dv->bd->type==BDT_ISO_FILE_WRITE) &&
           (type==FSt_FAT32 || type==FSt_REDSEA)) {
    if (type==FSt_FAT32) PutS("Using RedSea File System.\n");
    res=RedSeaFormatDrive(*dv,quick);
  } else {
    PutS("File System Not Supported\n");
    return;
  }
  if (!res) {
    PutS("Format Failed\n");
    return;
  }
  char dir[]{char(dv->drv_let),':','/',0};
  CdCpp(dir,false);
}
