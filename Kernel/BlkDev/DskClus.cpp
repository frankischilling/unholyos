#include "../KernelB.hpp"

namespace {
constexpr uint64_t DRV_EXCEPT = 0x767244;
constexpr uint64_t FILE_EXCEPT = 0x656C6946;
constexpr int64_t FAT32_EOC = 0x0FFFFFF8;
}

static bool FAT32ClusNumNext(const CDrv &dv,int64_t &c,int64_t cnt)
{
  while (cnt-->0 && 0<c && c<FAT32_EOC) {
    uint32_t next;
    if (!FAT32GetClusLink(dv,c,next))
      return false;
    c=next;
  }
  if (!(0<c && c<FAT32_EOC))
    c=INVALID_CLUS;
  return true;
}

static void ClusUnlock(CDrv *dv,bool unlock,bool okay)
{
  if (unlock)
    DrvUnlockCpp(dv,false);
  if (!okay)
    RaiseHolyC(DRV_EXCEPT);
}

extern "C" int64_t ClusNumNextCpp(CDrv *dv,int64_t c,int64_t cnt)
{
  DrvChkCpp(dv,true);
  if (cnt<=0) return c;
  const bool unlock=DrvLockCpp(dv);
  bool okay=true;
  switch (dv->fs_type) {
    case FSt_REDSEA:
      c=int64_t(uint64_t(c)+uint64_t(cnt));
      break;
    case FSt_FAT32:
      okay=FAT32ClusNumNext(*dv,c,cnt);
      break;
    default:
      okay=false;
  }
  ClusUnlock(dv,unlock,okay);
  return c;
}

extern "C" int64_t Clus2BlkCpp(CDrv *dv,int64_t c)
{
  DrvChkCpp(dv,true);
  switch (dv->fs_type) {
    case FSt_REDSEA:
      return c;
    case FSt_FAT32:
      return int64_t(uint64_t(dv->data_area)+uint64_t(c)*dv->spc);
    default:
      RaiseHolyC(DRV_EXCEPT);
  }
}

extern "C" int64_t ClusBlkReadCpp(CDrv *dv,uint8_t *buf,int64_t c,int64_t blks)
{
  DrvChkCpp(dv,true);
  if (blks<=0) return c;
  const bool unlock=DrvLockCpp(dv);
  bool okay=true;
  switch (dv->fs_type) {
    case FSt_REDSEA:
      okay=BlkReadCpp(dv,buf,c,blks);
      c=int64_t(uint64_t(c)+uint64_t(blks));
      break;
    case FSt_FAT32:
      while (blks && dv->spc>0 && 0<c && c<FAT32_EOC) {
        int64_t i=blks<dv->spc ? blks : dv->spc;
        const auto blk=int64_t(uint64_t(dv->data_area)+uint64_t(c)*dv->spc);
        if (!BlkReadCpp(dv,buf,blk,i) || !FAT32ClusNumNext(*dv,c,1))
          break;
        buf+=i*BLK_SIZE;
        blks-=i;
      }
      okay=!blks;
      break;
    default:
      okay=false;
  }
  ClusUnlock(dv,unlock,okay);
  return c;
}

extern "C" int64_t ClusReadCpp(CDrv *dv,uint8_t *buf,int64_t c,int64_t cnt)
{
  DrvChkCpp(dv,true);
  return ClusBlkReadCpp(dv,buf,c,int64_t(uint64_t(cnt)*dv->spc));
}

extern "C" int64_t ClusBlkWriteCpp(CDrv *dv,const uint8_t *buf,int64_t c,
                                   int64_t blks)
{
  DrvChkCpp(dv,true);
  if (blks<=0) return c;
  const bool unlock=DrvLockCpp(dv);
  bool okay=true;
  switch (dv->fs_type) {
    case FSt_REDSEA:
      okay=BlkWriteCpp(dv,buf,c,blks);
      c=0;
      break;
    case FSt_FAT32:
      while (blks && dv->spc>0 && 0<c && c<FAT32_EOC) {
        int64_t i=blks<dv->spc ? blks : dv->spc;
        const auto blk=int64_t(uint64_t(dv->data_area)+uint64_t(c)*dv->spc);
        if (!BlkWriteCpp(dv,buf,blk,i) || !FAT32ClusNumNext(*dv,c,1))
          break;
        buf+=i*BLK_SIZE;
        blks-=i;
      }
      okay=!blks;
      break;
    default:
      okay=false;
  }
  ClusUnlock(dv,unlock,okay);
  return c;
}

extern "C" int64_t ClusWriteCpp(CDrv *dv,const uint8_t *buf,int64_t c,
                                int64_t cnt)
{
  DrvChkCpp(dv,true);
  return ClusBlkWriteCpp(dv,buf,c,int64_t(uint64_t(cnt)*dv->spc));
}

extern "C" int64_t ClusAllocCpp(CDrv *dv,int64_t c,int64_t cnt,
                                uint8_t contiguous)
{
  DrvChkCpp(dv,true);
  if (cnt<=0) return c;
  switch (dv->fs_type) {
    case FSt_REDSEA:
      return RedSeaAllocClusCpp(dv,cnt);
    case FSt_FAT32:
      if (contiguous) {
        if (c) RaiseHolyC(FILE_EXCEPT);
        return FAT32AllocContiguousClusCpp(dv,cnt);
      }
      return FAT32AllocClusCpp(dv,c,cnt);
    default:
      RaiseHolyC(DRV_EXCEPT);
  }
}
