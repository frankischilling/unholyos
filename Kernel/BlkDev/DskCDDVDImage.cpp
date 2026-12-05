#include "../KernelB.hpp"
#include "DskCDDVDImage.hpp"

extern "C" void PrintErrCpp(const char *fmt,int64_t argc,const uint64_t *argv,
                            const uintptr_t *frame);
extern "C" void DVDImageWriteTaskHC();
extern "C" void DVDImageYield();

namespace {

constexpr int64_t COPY_BUF_BLKS=0x80;
constexpr uint64_t BLK_DEV_EXCEPTION=0x7665446B6C42, DRV_EXCEPTION=0x767244,
                   FILE_EXCEPTION=0x656C6946;

// Port of Kernel/BlkDev/DskCDDVD.HC by Terry A. Davis.
struct CDualBuf
{
  uint8_t *buf[2]{};
  int64_t in_buf=0,out_buf=0,cnt=0,max_blks=0;
  CFile *file=nullptr;
  bool stop=false,done=false,okay=true;
  ~CDualBuf()
  {
    if (file)
      FCloseCpp(file);
    Free(buf[0]);
    Free(buf[1]);
  }
};

class CDiscWriteLock
{
public:
  explicit CDiscWriteLock(CBlkDev &device) :
      bd(device),target(BlkDevLockTarget(&bd)),
      unlock(target && BlkDevLockOwner(target)),flags(bd.flags)
  {
    bd.flags|=BDF_READ_ONLY_OVERRIDE;
  }
  ~CDiscWriteLock()
  {
    if (!(flags&BDF_READ_ONLY_OVERRIDE))
      bd.flags&=~BDF_READ_ONLY_OVERRIDE;
    if (unlock)
      BlkDevUnlockOwner(target,wrote);
  }
  CBlkDev &bd;
  CBlkDev *target;
  bool unlock;
  uint64_t flags;
  bool wrote=false;
};

class CDiscProgress
{
public:
  CDiscProgress(int64_t count) {Start(count,"Writing");}
  ~CDiscProgress() {Start(0,"");}
  void Start(int64_t count,const char *name)
  {
    progress.val=0;
    progress.max=count;
    MemCpy(progress.desc,name,StrLen(name)+1);
  }
  CProgress &progress=sys_progresses[0];
};

bool DVDImageReadBytes(CBlkDev &bd,uint8_t *buf,uint64_t pos,size_t bytes)
{
  auto *target=BlkDevLockTarget(&bd);
  if (!target)
    return false;
  bool unlock=BlkDevLockOwner(target);
  bool okay=ATAPIReadBytes(bd,buf,pos,bytes);
  if (unlock)
    BlkDevUnlockOwner(target,false);
  return okay;
}

uint64_t DVDImageReadSize(CDrv &dv)
{
  auto &bd=*dv.bd;
  if (BlkDevInitCpp(&bd))
    return dv.size>0?dv.size:0;
  // Some original discs count more RedSea blocks than follow the ISO
  // prefix. Their raw copy still fits because it starts at physical LBA 0.
  if (dv.drv_offset<=0 || dv.drv_offset!=bd.drv_offset)
    return 0;
  CRedSeaBoot boot;
  if (!DVDImageReadBytes(bd,reinterpret_cast<uint8_t *>(&boot),
                         uint64_t(dv.drv_offset)*BLK_SIZE,sizeof(boot)) ||
      boot.signature!=MBR_PT_REDSEA || boot.signature2!=0xAA55)
    return 0;
  return boot.sects;
}

}

extern "C" void DVDImageReadCpp(uint8_t dvd_drv_let,const char *out_name)
{
  auto *dv=Let2DrvCpp(dvd_drv_let,true);
  auto *bd=dv->bd;
  if (!bd || bd->type!=BDT_ATAPI)
    RaiseHolyC(BLK_DEV_EXCEPTION);
  constexpr int64_t spc=DVD_BLK_SIZE/BLK_SIZE;
  uint64_t size=DVDImageReadSize(*dv),capacity=uint64_t(bd->max_blk)+1;
  if (!size || size>capacity || bd->blk_size!=DVD_BLK_SIZE)
    RaiseHolyC(BLK_DEV_EXCEPTION);
  // The reference rounds the logical drive size and starts at physical LBA 0.
  int64_t cnt=(size+spc-1)/spc*spc, max_blks=bd->max_reads;
  if (max_blks>COPY_BUF_BLKS)
    max_blks=COPY_BUF_BLKS;
  max_blks-=max_blks%spc;
  if (max_blks<=0)
    RaiseHolyC(BLK_DEV_EXCEPTION);
  auto *buf=MAlloc(max_blks*BLK_SIZE,CurrentTask()->data_heap);
  if (!buf)
    RaiseHolyC(FILE_EXCEPTION);
  auto *name=ExtDftCpp(out_name?out_name:blkdev.dft_iso_filename,"ISO");
  auto *f=FOpenCpp(name,"w",cnt);
  Free(name);
  uint64_t error=f?0:FILE_EXCEPTION;
  for (int64_t blk=0;!error && blk<cnt;) {
    int64_t n=cnt-blk;
    if (n>max_blks)
      n=max_blks;
    if (!DVDImageReadBytes(*bd,buf,blk*BLK_SIZE,n*BLK_SIZE))
      error=BLK_DEV_EXCEPTION;
    else if (!FBlkWriteCpp(f,buf,blk,n))
      error=FILE_EXCEPTION;
    blk+=n;
  }
  Free(buf);
  FCloseCpp(f);
  if (error)
    RaiseHolyC(error);
}

extern "C" void DVDImageWriteTaskCpp(CDualBuf *d)
{
  for (int64_t blk=0;blk<d->cnt;) {
    while (d->in_buf>d->out_buf+1 && !d->stop)
      DVDImageYield();
    if (d->stop)
      break;
    int64_t n=d->cnt-blk;
    if (n>d->max_blks)
      n=d->max_blks;
    auto *buf=d->buf[d->in_buf&1];
    if (!FBlkReadCpp(d->file,buf,blk,n)) {
      d->okay=false;
      break;
    }
    int64_t valid=d->file->de.size-blk*BLK_SIZE;
    if (valid<n*int64_t(BLK_SIZE))
      MemSet(buf+valid,0,n*BLK_SIZE-valid);
    MemSet(buf+n*BLK_SIZE,0,(DVD_BLK_SIZE-n*BLK_SIZE%DVD_BLK_SIZE)%DVD_BLK_SIZE);
    d->in_buf++;
    blk+=n;
  }
  d->done=true;
}

uint64_t DVDImageWrite(uint8_t dvd_drv_let,const char *in_name,int64_t media_type)
{
  auto *dv=Let2DrvCpp(dvd_drv_let,false);
  if (!dv)
    return DRV_EXCEPTION;
  auto *name=ExtDftCpp(in_name?in_name:blkdev.dft_iso_filename,"ISO");
  CDualBuf d;
  d.file=FOpenCpp(name,"r",0);
  if (d.file && (FileAttrCpp(name,0)&RS_ATTR_CONTIGUOUS) &&
      !(d.file->flags&FF_CONTIGUOUS)) {
    FCloseCpp(d.file);
    d.file=FOpenCpp(name,"rc",0);
  }
  Free(name);
  if (!d.file)
    return 0;
  auto *bd=dv->bd;
  if (!bd || bd->type!=BDT_ATAPI)
    return BLK_DEV_EXCEPTION;
  auto *source_bd=BlkDevLockTarget(d.file->dv->bd);
  if (!source_bd)
    return BLK_DEV_EXCEPTION;
  if ((source_bd->type==BDT_ATA || source_bd->type==BDT_ATAPI) &&
      source_bd->base0==bd->base0) {
    PrintErrCpp("Can't burn CD/DVD on same ATA controller as file.\n\n",0,
                nullptr,nullptr);
    return BLK_DEV_EXCEPTION;
  }

  CDiscWriteLock lock(*bd);
  if (!lock.target || BlkDevMediaPinned(*bd))
    return BLK_DEV_EXCEPTION;
  auto packet=[&](const uint16_t (&cmd)[6],void *buf,int64_t bytes,uint64_t ms) {
    return ATAPIDiscPacketCpp(*bd,cmd,buf,bytes,ms);
  };
  constexpr int64_t spc=DVD_BLK_SIZE/BLK_SIZE;
  // A blank disc may lack a filesystem and a usable READ CAPACITY result.
  int64_t size=d.file->de.size;
  d.cnt=size/BLK_SIZE+(size%BLK_SIZE!=0);
  d.max_blks=bd->max_writes<COPY_BUF_BLKS?bd->max_writes:COPY_BUF_BLKS;
  d.max_blks-=d.max_blks%spc;
  if (!ATAPIWritableProfile(packet) || d.max_blks<=0 ||
      d.cnt<=0 || (d.cnt-1)/spc>UINT32_MAX ||
      (bd->blk_size && bd->blk_size!=DVD_BLK_SIZE) ||
      packet({0x1B00,0,0x0100,0,0,0},nullptr,0,5000)<0)
    return BLK_DEV_EXCEPTION;
  d.buf[0]=MAlloc(d.max_blks*BLK_SIZE,CurrentTask()->data_heap);
  d.buf[1]=MAlloc(d.max_blks*BLK_SIZE,CurrentTask()->data_heap);
  if (!d.buf[0] || !d.buf[1] ||
      !SpawnCpp(reinterpret_cast<uintptr_t>(DVDImageWriteTaskHC),
                reinterpret_cast<uint8_t *>(&d),"Write CD/DVD",-1,
                CurrentTask(),0,JOBF_ADD_TO_QUE))
    return FILE_EXCEPTION;

  CDiscProgress progress(d.cnt);
  uint64_t error=0;
  for (int64_t blk=0;blk<d.cnt;) {
    while (d.in_buf<=d.out_buf && !d.done)
      DVDImageYield();
    if (d.in_buf<=d.out_buf) {
      error=FILE_EXCEPTION;
      break;
    }
    int64_t n=d.cnt-blk;
    if (n>d.max_blks)
      n=d.max_blks;
    uint32_t sectors=(n+spc-1)/spc;
    lock.wrote=true;
    bd->flags|=BDF_LAST_WAS_WRITE;
    if (!ATAPIWriteBlks(packet,d.buf[d.out_buf&1],blk/spc,sectors,
                        size_t(sectors)*DVD_BLK_SIZE)) {
      error=BLK_DEV_EXCEPTION;
      break;
    }
    d.out_buf++;
    blk+=n;
    progress.progress.val=blk;
  }
  d.stop=true;
  while (!d.done)
    DVDImageYield();
  if (!error) {
    progress.Start(2,"Closing");
    if (!ATAPICloseDisc(packet,media_type,[&] {progress.progress.val++;}))
      error=BLK_DEV_EXCEPTION;
    else if (dv->size<d.cnt)
      dv->size=d.cnt;
  }
  return error;
}

extern "C" void DVDImageWriteCpp(uint8_t dvd_drv_let,const char *in_name,
                                  int64_t media_type)
{
  if (auto error=DVDImageWrite(dvd_drv_let,in_name,media_type))
    RaiseHolyC(error);
}
