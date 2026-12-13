#include "../KernelB.hpp"

extern "C" int64_t FSizeCpp(CFile *f)
{
  return f ? f->de.size : 0;
}

static bool FFlag(const char *flags, char ch)
{
  for (; *flags; flags++)
    if (*flags == ch)
      return true;
  return false;
}

static void FDel(CFile *f)
{
  Free(f->clus_buf);
  Free(f->de.full_name);
  Free(f);
}

// Mounted image handles are owned by the device, not by the mounting task.
static bool FImageMounted(const CFile *f)
{
  if (blkdev.blkdevs)
    for (size_t i=0;i<BLKDEVS_NUM;i++)
      if (blkdev.blkdevs[i].bd_signature==BD_SIGNATURE_VAL &&
          blkdev.blkdevs[i].file_dsk==f)
        return true;
  return false;
}

bool BlkDevSameBacking(const CBlkDev &a,const CBlkDev &b)
{
  if (&a==&b) return true;
  if (a.type==BDT_RAM && b.type==BDT_RAM)
    return a.RAM_dsk && a.RAM_dsk==b.RAM_dsk;
  return a.type==b.type && (a.type==BDT_ATA || a.type==BDT_ATAPI) &&
         a.base0==b.base0 && a.unit==b.unit &&
         (a.type==BDT_ATAPI || a.base1==b.base1);
}

static bool ImageType(const CBlkDev &bd)
{
  return bd.type==BDT_ISO_FILE_READ || bd.type==BDT_ISO_FILE_WRITE;
}

static bool ImageBackingDrive(const CDrv *dv)
{
  if (blkdev.drvs)
    for (size_t i=0;i<DRVS_NUM;i++)
      if (dv==&blkdev.drvs[i])
        return dv->dv_signature==DRV_SIGNATURE_VAL &&
               BlkDevRegistered(dv->bd);
  return false;
}

bool BlkDevImageDependsOn(const CBlkDev &image,const CBlkDev &parent)
{
  return image.bd_signature==BD_SIGNATURE_VAL && ImageType(image) &&
         ((BlkDevRegistered(image.lock_fwding) &&
           BlkDevSameBacking(*image.lock_fwding,parent)) ||
          (image.file_dsk && ImageBackingDrive(image.file_dsk->dv) &&
           BlkDevSameBacking(*image.file_dsk->dv->bd,parent)));
}

bool BlkDevImageBacking(const CBlkDev *bd)
{
  if (bd && blkdev.blkdevs)
    for (size_t i=0;i<BLKDEVS_NUM;i++) {
      const auto &image=blkdev.blkdevs[i];
      if (BlkDevImageDependsOn(image,*bd))
        return true;
    }
  return false;
}

bool DrvHasImageDependents(const CDrv &dv)
{
  return BlkDevImageBacking(dv.bd);
}

// A validated contiguous image is a bounded byte extent in its backing
// drive. The backing filesystem is kept immutable while the image is mounted.
bool FImageByteRange(const CFile &f,uint64_t pos,size_t bytes,uint64_t &physical)
{
  const auto *dv=f.dv;
  if (!ImageBackingDrive(dv) || !ReadableFS(*dv) || dv->fs_type==FSt_ISO9660 ||
      !(f.flags&FF_CONTIGUOUS) || (f.de.attr&(RS_ATTR_DIR|RS_ATTR_DELETED)) ||
      f.de.size<int64_t(BLK_SIZE) ||
      f.de.clus<0 || f.max_blk<0 || dv->drv_offset<0 || dv->size<=0 ||
      dv->data_area<0 || dv->spc<=0 || dv->bd->max_blk<0 ||
      (dv->fs_type==FSt_REDSEA && dv->spc!=1) || dv->spc>128 ||
      (dv->bd->type!=BDT_RAM && dv->bd->type!=BDT_ATA &&
       dv->bd->type!=BDT_ATAPI && !ImageType(*dv->bd)))
    return false;
  uint64_t blocks=uint64_t(f.de.size)/BLK_SIZE;
  if (uint64_t(f.max_blk)+1!=blocks)
    return false;
  uint64_t size=blocks*BLK_SIZE;
  if (pos>size || bytes>size-pos)
    return false;
  uint64_t end=uint64_t(dv->drv_offset)+dv->size;
  if (end>uint64_t(dv->bd->max_blk)+1 || end>UINT64_MAX/BLK_SIZE)
    return false;
  uint64_t start=f.de.clus;
  if (dv->fs_type==FSt_FAT32) {
    if (start<2 || start>=0x0FFFFFF0 || start>(UINT64_MAX-dv->data_area)/dv->spc)
      return false;
    start=uint64_t(dv->data_area)+start*dv->spc;
  } else if (start<uint64_t(dv->data_area))
    return false;
  if (start<uint64_t(dv->drv_offset) || start>=end || blocks>end-start)
    return false;
  physical=start*BLK_SIZE+pos;
  return true;
}

// Every image edge must describe a complete contiguous extent on its
// immediate parent. Validate before following either the I/O or lock chain.
bool BlkDevImageChain(const CBlkDev &device,bool write)
{
  const CBlkDev *seen[BLKDEVS_NUM];
  size_t depth=0;
  auto *bd=&device;
  while (ImageType(*bd)) {
    if (depth==BLKDEVS_NUM || bd->bd_signature!=BD_SIGNATURE_VAL ||
        bd->blk_size!=BLK_SIZE || bd->drv_offset<0 ||
        bd->max_blk<bd->drv_offset || !bd->file_dsk ||
        (write && (bd->type!=BDT_ISO_FILE_WRITE ||
                   (bd->flags&(BDF_READ_ONLY|BDF_REMOVABLE)))))
      return false;
    for (size_t i=0;i<depth;i++)
      if (seen[i]==bd) return false;
    seen[depth++]=bd;
    const auto &f=*bd->file_dsk;
    uint64_t physical;
    if (f.flags&(FF_BUF_DIRTY|FF_NEEDS_WRITE|FF_NEW_FILE) ||
        bool(f.flags&FF_WRITE)!=(bd->type==BDT_ISO_FILE_WRITE) ||
        bd->max_blk!=f.max_blk || !FImageByteRange(f,0,0,physical) ||
        bd->lock_fwding!=f.dv->bd)
      return false;
    bd=f.dv->bd;
  }
  if (depth && !BlkDevRegistered(bd))
    return false;
  if (bd->type==BDT_ATAPI)
    return !write && (!depth || BlkDevMediaPinned(*bd));
  return (bd->type==BDT_RAM || bd->type==BDT_ATA) &&
         !(depth && (bd->flags&BDF_REMOVABLE)) &&
         (!write || !(bd->flags&(BDF_READ_ONLY|BDF_REMOVABLE))) &&
         (bd->type!=BDT_RAM || bd->RAM_dsk);
}

bool BlkDevImageCanWrite(const CBlkDev *bd)
{
  return bd && BlkDevImageChain(*bd,true) &&
         (!ImageType(*bd) || BlkDevLockTarget(const_cast<CBlkDev *>(bd)));
}

static bool FImageRedSeaAllocated(const CFile &f)
{
  const auto &dv=*f.dv;
  uint64_t first=f.de.clus;
  uint64_t count=uint64_t(f.de.size)/BLK_SIZE+
                 (uint64_t(f.de.size)%BLK_SIZE!=0);
  if (first<=uint64_t(dv.data_area) ||
      count>uint64_t(dv.drv_offset)+dv.size-first ||
      (uint64_t(dv.root_clus)>=first && uint64_t(dv.root_clus)-first<count))
    return false;
  uint64_t bit=first-dv.data_area;
  uint8_t map[BLK_SIZE];
  while (count) {
    uint64_t off=bit%(BLK_SIZE*8);
    uint64_t n=BLK_SIZE*8-off;
    if (n>count) n=count;
    if (!DrvFATRead(dv,bit/(BLK_SIZE*8),map,0,sizeof(map)))
      return false;
    for (uint64_t i=off;i<off+n;i++)
      if (!(map[i/8]&(1u<<(i%8)))) return false;
    bit+=n;
    count-=n;
  }
  return true;
}

static CFile *FImageNew(const char *absolute,CDrv *backing)
{
  if (!absolute || !adam_task || !ImageBackingDrive(backing) || !ReadableFS(*backing) ||
      !BlkDevImageChain(*backing->bd) || backing->spc<=0 ||
      backing->spc>128 || !absolute[0] || absolute[1]!=':' ||
      absolute[2]!='/' || (backing->fat_blk_dirty&1))
    return nullptr;
  auto *hc=adam_task->data_heap;
  auto *f=reinterpret_cast<CFile *>(CAlloc(sizeof(CFile),hc));
  if (!f) return nullptr;
  f->dv=backing;
  f->flags=FF_CONTIGUOUS;
  f->clus=f->file_clus_num=INVALID_CLUS;
  f->de.full_name=StrNew(absolute,hc);
  f->clus_buf=CAlloc(backing->spc*BLK_SIZE,hc);
  if (!f->de.full_name || !f->clus_buf) {
    FDel(f);
    return nullptr;
  }
  return f;
}

static bool FImageValidate(CFile &f)
{
  uint64_t physical;
  return FImageByteRange(f,0,0,physical) &&
      (f.dv->fs_type!=FSt_REDSEA || FImageRedSeaAllocated(f)) &&
      (f.dv->fs_type!=FSt_FAT32 ||
       FAT32StreamEnsure(f,uint64_t(f.max_blk)+1,false));
}

CFile *FOpenImageRead(const char *absolute,CDrv *backing)
{
  auto *f=FImageNew(absolute,backing);
  if (!f) return nullptr;
  CRedSeaDirEntry de;
  size_t prefix;
  if (!FsFileLookup(*backing,absolute+2,false,false,de,prefix) ||
      de.size<BLK_SIZE || de.size>INT64_MAX || de.clus>INT64_MAX ||
      (FileAttrCpp(de.name,de.attr)&RS_ATTR_COMPRESSED) ||
      (backing->fs_type==FSt_FAT32 &&
       !(FileAttrCpp(de.name,de.attr)&RS_ATTR_CONTIGUOUS))) {
    FDel(f);
    return nullptr;
  }
  f->max_blk=de.size/BLK_SIZE-1;
  f->de.attr=de.attr;
  MemCpy(f->de.name,de.name,sizeof(de.name));
  f->de.clus=de.clus;
  f->de.size=de.size;
  f->de.datetime=DateFromBits(de.datetime);
  if (!FImageValidate(*f)) {
    FDel(f);
    return nullptr;
  }
  return f;
}

static bool FImagePath(const char *path,size_t &prefix)
{
  if (!path || *path!='/') return false;
  prefix=1;
  for (size_t i=1;path[i];i++)
    if (path[i]=='/') prefix=i+1;
  const auto *name=path+prefix;
  if (!FileNameChk(name) || *name=='!')
    return false;
  for (const auto *p=name;*p;p++)
    if (*p=='*' || *p=='?' || *p==';') return false;
  return true;
}

static void FImageResidentClear(CDrv &dv)
{
  if (adam_task && adam_task->hash_table)
    for (size_t i=0;i<DRVS_NUM;i++) {
      auto *other=blkdev.let_to_drv[i];
      if (other && other->dv_signature==DRV_SIGNATURE_VAL && other->bd &&
          BlkDevSameBacking(*other->bd,*dv.bd))
        ResidentDriveClear('A'+i);
    }
}

bool FDiscardImageWrite(CFile *f,CImageMountUndo &undo)
{
  if (!f || !f->dv || !f->de.full_name)
    return false;
  auto &dv=*f->dv;
  auto *path=f->de.full_name+2;
  size_t prefix;
  if (!FImagePath(path,prefix))
    return false;
  CRedSeaDirEntry current{};
  size_t ignored;
  bool exists=FsFileLookup(dv,path,false,false,current,ignored);
  if (!undo.prepared && !undo.existed)
    return true;
  if (!undo.prepared && undo.existed && exists &&
      current.clus==undo.old.clus && current.size==undo.old.size &&
      current.datetime==undo.old.datetime && current.attr==undo.old.attr)
    return true;
  if (exists) {
    // The mount holds the backing lock. Remove only the literal new
    // image entry so its extent is available for restoring old contents.
    char *parent=StrNew(path,CurrentTask()->data_heap);
    if (!parent) return false;
    parent[prefix]=0;
    const auto *name=current.name;
    int64_t deleted=dv.fs_type==FSt_FAT32?
        FAT32FilesDel(dv,parent,name,0,false,false):
        RedSeaFilesDel(dv,parent,name,0,false,false);
    Free(parent);
    if (deleted!=1)
      return false;
  }
  if (!undo.existed)
    return true;
  if (undo.old.size && !undo.data)
    return false;
  uint64_t restored=dv.fs_type==FSt_FAT32?
      FAT32FileWrite(dv,path,undo.data,undo.old.size,undo.old.datetime,undo.old.attr):
      RedSeaFileWrite(dv,path,undo.data,undo.old.size,undo.old.datetime,undo.old.attr);
  if (restored)
    FImageResidentClear(dv);
  return restored!=0;
}

CFile *FOpenImageWrite(const char *absolute,CDrv *backing,int64_t cnt,
                       CImageMountUndo &undo)
{
  size_t prefix;
  if (!absolute || !backing || !WritableFS(*backing) || cnt<=0 ||
      cnt>backing->size || cnt>int64_t(INT64_MAX/BLK_SIZE) ||
      !absolute[0] || absolute[1]!=':' || !FImagePath(absolute+2,prefix) ||
      (FileAttrCpp(absolute,0)&RS_ATTR_COMPRESSED) ||
      (backing->fs_type==FSt_FAT32 &&
       !(FileAttrCpp(absolute,0)&RS_ATTR_CONTIGUOUS)))
    return nullptr;
  auto *f=FImageNew(absolute,backing);
  if (!f) return nullptr;
  uint64_t dir;
  if (!Name2DirClus(*backing,absolute+2,prefix,dir)) {
    FDel(f);
    return nullptr;
  }
  undo.existed=FsFileFind(*backing,dir,absolute+2+prefix,undo.old,FUF_JUST_FILES);
  // A failed format must not destroy the existing file. If we cannot
  // retain its contents in memory, decline the replacement before writing.
  if (undo.existed && undo.old.size) {
    undo.data=MAlloc(undo.old.size,CurrentTask()->data_heap);
    bool saved=undo.data &&
        (backing->fs_type==FSt_FAT32?
         FAT32FileRead(*backing,undo.old,0,undo.data,undo.old.size):
         RedSeaFileRead(*backing,undo.old,0,undo.data,undo.old.size));
    if (!saved) {
      FDel(f);
      return nullptr;
    }
  }
  f->flags|=FF_WRITE;
  f->max_blk=cnt-1;
  bool okay=backing->fs_type==FSt_FAT32?
      FAT32StreamPrepare(*f,absolute+2,cnt):
      RedSeaStreamPrepare(*backing,absolute+2,f->de,cnt);
  undo.prepared=okay;
  if (okay)
    FImageResidentClear(*backing);
  if (okay) {
    f->de.datetime=DateFromBits(Now());
    okay=(backing->fs_type==FSt_FAT32?
          FAT32StreamCommit(*f,absolute+2):
          RedSeaStreamCommit(*backing,absolute+2,f->de,false)) &&
         FImageValidate(*f);
  }
  if (!okay) {
    undo.rollback_failed=!FDiscardImageWrite(f,undo);
    FDel(f);
    return nullptr;
  }
  return f;
}

void FCloseImage(CFile *f)
{
  // The fixed-size extent was committed before publication. Device I/O
  // writes through to it without dirty stream buffers or deferred metadata.
  if (f) FDel(f);
}

bool FImageReadBytes(CFile *f,uint8_t *buf,uint64_t pos,size_t bytes)
{
  uint64_t physical;
  if (!f || (bytes && !buf) || !FImageByteRange(*f,pos,bytes,physical))
    return false;
  if (!bytes) return true;
  if (!DrvReadBytes(*f->dv,buf,physical,bytes)) return false;
  f->fblk_num=(pos+bytes+BLK_SIZE-1)/BLK_SIZE;
  return true;
}

static constexpr int64_t FF_IMAGE_PREFIX=64;

// The DVD installer writes the loader to the open ISO after filling RedSea.
// Match the live file extent under its backing lock before issuing that I/O.
static CBlkDev *FImagePrefixDevice(const CFile &f)
{
  if (!(f.flags&FF_CONTIGUOUS) || !f.de.full_name || !blkdev.blkdevs)
    return nullptr;
  for (size_t i=0;i<BLKDEVS_NUM;i++) {
    auto &bd=blkdev.blkdevs[i];
    if (bd.bd_signature!=BD_SIGNATURE_VAL || bd.type!=BDT_ISO_FILE_WRITE)
      continue;
    const auto *owner=bd.file_dsk;
    if (owner && owner->dv==f.dv && owner->de.clus==f.de.clus &&
        owner->de.size==f.de.size && owner->de.full_name &&
        !StrICmpCpp(owner->de.full_name,f.de.full_name) &&
        BlkDevImageCanWrite(&bd))
      return &bd;
  }
  return nullptr;
}

static CFile *FOpen2(const char *filename,const char *flags,int64_t cnt,
                    bool dvd_align,uint64_t &error)
{
  if (!filename || !flags)
    return nullptr;
  auto &task = *CurrentTask();
  auto *f = reinterpret_cast<CFile *>(CAlloc(sizeof(CFile), task.data_heap));
  if (!f)
    return nullptr;
  f->clus = f->file_clus_num = INVALID_CLUS;
  f->max_blk = cnt > 0 ? cnt - 1 : INT64_MAX;
  auto *full_name = FileNameAbs(filename, task);
  if (full_name && *full_name && full_name[1] == ':')
    f->dv = PathDrive(task, *full_name);
  f->dv=DrvChkCpp(f->dv,false);
  if (full_name && !f->dv)
    error=0x767244; // Drv
  if (!f->dv || !ReadableFS(*f->dv) || f->dv->spc<=0) {
    Free(full_name);
    FDel(f);
    return nullptr;
  }
  if (f->dv->fs_type==FSt_REDSEA || f->dv->fs_type==FSt_ISO9660 || FFlag(flags,'c'))
    f->flags=FF_CONTIGUOUS;
  if (f->dv->fs_type==FSt_FAT32 && (f->flags&FF_CONTIGUOUS) &&
      !(FileAttrCpp(filename,0)&RS_ATTR_CONTIGUOUS)) {
    error=0x656C6946; // File
    Free(full_name);
    FDel(f);
    return nullptr;
  }
  f->clus_buf = CAlloc(f->dv->spc*BLK_SIZE, task.data_heap);
  if (!f->clus_buf) {
    Free(full_name);
    FDel(f);
    return nullptr;
  }

  bool write = FFlag(flags, 'w');
  // FileFind may restore a directory on a different drive. Check the
  // live image extent under the backing lock after that lookup.
  if (write && DrvHasImageDependents(*f->dv) && FFlag(flags,'+') &&
      FileFindCpp(full_name,&f->de,FUF_JUST_FILES)) {
    CDiskLock lock(*f->dv);
    if (FImagePrefixDevice(*f)) {
      f->flags|=FF_WRITE|FF_IMAGE_PREFIX;
      f->max_blk=f->de.size/BLK_SIZE-1;
      Free(full_name);
      return f;
    }
  }
  if (write && (!WritableFS(*f->dv) || DrvHasImageDependents(*f->dv) ||
                f->de.full_name)) {
    Free(full_name);
    FDel(f);
    return nullptr;
  }
  if (write)
    f->flags |= FF_WRITE | FF_NEEDS_WRITE;
  if ((!write || FFlag(flags, '+')) &&
      FileFindCpp(full_name, &f->de, FUF_JUST_FILES)) {
    Free(full_name);
    if (f->de.size < 0 || (write && f->dv->fs_type==FSt_FAT32 &&
        !FAT32StreamEnsure(*f,0,false))) {
      FDel(f);
      return nullptr;
    }
    if (!write || (f->flags&FF_CONTIGUOUS))
      f->max_blk = f->de.size / int64_t(BLK_SIZE) +
                   (f->de.size % BLK_SIZE != 0) - 1;
    return f;
  }
  f->de.full_name = full_name;
  if (write && (f->dv->fs_type==FSt_FAT32?
      FAT32StreamPrepare(*f,full_name+2,cnt):
      RedSeaStreamPrepare(*f->dv,full_name+2,f->de,cnt,dvd_align))) {
    if (cnt <= 0)
      f->flags |= FF_NEW_FILE;
    return f;
  }
  FDel(f);
  return nullptr;
}

CFile *FOpen(const char *filename,const char *flags,int64_t cnt,bool dvd_align)
{
  uint64_t error=0;
  return FOpen2(filename,flags,cnt,dvd_align,error);
}

extern "C" CFile *FOpenCpp(const char *filename,const char *flags,int64_t cnt)
{
  return FOpen(filename,flags,cnt,false);
}

extern "C" CFile *FOpenGuestCpp(const char *filename,const char *flags,int64_t cnt)
{
  // DskCFile.HC raises after selecting the drive or checking contiguity.
  // Native callers need a failure result so they can release their resources.
  uint64_t error=0;
  auto *f=FOpen2(filename,flags,cnt,false,error);
  if (error)
    RaiseHolyC(error);
  return f;
}

static int64_t FClusBlocks(const CFile *f, int64_t index)
{
  const auto spc = f->dv->spc;
  if (f->max_blk == INT64_MAX)
    return spc;
  const auto remaining = f->max_blk + 1 - index * spc;
  return remaining < spc ? remaining : spc;
}

static bool FFlush(CFile *f, bool closing)
{
  if (!(f->flags & FF_BUF_DIRTY))
    return true;
  // FClose writes the entire cluster. FSetClus limits a change of clusters.
  const auto blocks = closing ? f->dv->spc : FClusBlocks(f, f->file_clus_num);
  if (blocks <= 0 || f->clus < 0 ||
      !FAT32ClusWrite(*f->dv, f->clus, f->clus_buf, blocks))
    return false;
  f->flags &= ~FF_BUF_DIRTY;
  return true;
}

static uint64_t FSetClus(CFile *f, int64_t &c, int64_t blk, bool read)
{
  if (f->clus == c)
    return 0;
  if (!FFlush(f, false))
    return 0x656C6946; // File
  f->clus = c;
  f->file_clus_num = blk / f->dv->spc;
  if (!read)
    return 0;
  // FSetClus leaves the previous buffer bytes past the finite block limit.
  const auto blocks = FClusBlocks(f, f->file_clus_num);
  if (blocks <= 0)
    return 0x767244; // Drv
  return FAT32ClusRead(*f->dv, c, f->clus_buf, blocks);
}

extern "C" void FCloseCpp(CFile *f)
{
  if (!f)
    return;
  if (FImageMounted(f))
    RaiseHolyC(0x656C6946); // File: the block device owns this handle.
  if (f->flags&FF_IMAGE_PREFIX) {
    FDel(f);
    return;
  }
  if (f->dv && (f->flags&(FF_WRITE|FF_BUF_DIRTY|FF_NEEDS_WRITE)) &&
      DrvHasImageDependents(*f->dv))
    RaiseHolyC(0x656C6946); // File: preserve the handle until unmount.
  bool okay = FFlush(f,true);
  if (okay && (f->flags & FF_NEEDS_WRITE)) {
    if (!(f->flags & FF_USE_OLD_DATETIME)) {
      auto date = Now();
      MemCpy(&f->de.datetime, &date, sizeof(date));
    }
    okay = f->dv->fs_type==FSt_FAT32?
        FAT32StreamCommit(*f,f->de.full_name+2):
        RedSeaStreamCommit(*f->dv,f->de.full_name+2,f->de,f->flags&FF_NEW_FILE);
  }
  FDel(f);
  if (!okay)
    RaiseHolyC(0x656C6946); //File
}

static bool FBlkRange(CFile *f, int64_t &blk, int64_t cnt)
{
  if (!f || !f->dv || !ReadableFS(*f->dv))
    return false;
  if (blk == FFB_NEXT_BLK)
    blk = f->fblk_num;
  return blk >= 0 && __int128(blk) + cnt - 1 <= f->max_blk;
}

static bool FBlkExtent(CFile *f, int64_t blk, int64_t cnt)
{
  return f->de.clus >= f->dv->data_area &&
         __int128(f->de.clus) + blk + cnt <=
             __int128(f->dv->drv_offset) + f->dv->size;
}

static uint64_t FReadBuffered(CFile *f, uint8_t *buf, int64_t blk, int64_t cnt,
                              bool guest)
{
  const int64_t spc = f->dv->spc;
  if (spc <= 0 || spc > 128)
    return 0x767244; // Drv
  int64_t c;
  if (auto error = FAT32StreamCluster(*f, blk / spc, c, true))
    return error;
  while (cnt) {
    // Native copies must fail on a short chain. The HolyC entry compares
    // even INVALID_CLUS against the previous cluster in FSetClus.
    if (!guest && c == int64_t(INVALID_CLUS))
      return 0x767244; // Drv
    const int64_t offset = blk % spc;
    // FSetClus leaves c unchanged on a hit, even across a boundary.
    if (c >= 2 && c != f->clus && !(f->flags & (FF_WRITE | FF_BUF_DIRTY)) &&
        !offset && cnt >= 2 * spc) {
      const auto read = FAT32StreamReadRun(*f->dv, c, buf, cnt);
      if (read < 0)
        return 0x767244; // Drv
      if (read) {
        buf += read * BLK_SIZE;
        blk += read;
        cnt -= read;
        c += read / spc;
        // The skipped loads would have displaced the old cluster.
        f->clus = f->file_clus_num = INVALID_CLUS;
      }
    }
    if (auto error = FSetClus(f, c, blk, true))
      return error;
    const auto n = cnt < spc - offset ? cnt : spc - offset;
    MemCpy(buf, f->clus_buf + offset * BLK_SIZE, n * BLK_SIZE);
    buf += n * BLK_SIZE;
    blk += n;
    cnt -= n;
  }
  return 0;
}

static uint64_t FBlkRead2(CFile *f, uint8_t *buf, int64_t blk, int64_t cnt,
                          bool guest)
{
  if (!FBlkRange(f, blk, cnt))
    return false;
  if (cnt <= 0)
    return true;
  if (!buf) return false;
  if (f->flags&FF_IMAGE_PREFIX) {
    CDiskLock lock(*f->dv);
    auto *bd=FImagePrefixDevice(*f);
    if (!bd || !BlkDevReadBytes(*bd,buf,uint64_t(blk)*BLK_SIZE,size_t(cnt)*BLK_SIZE))
      return false;
  } else if (f->dv->fs_type==FSt_FAT32) {
    const auto end=__int128(blk)+cnt;
    if (f->de.size<0 || end>(uint64_t(UINT32_MAX)+BLK_SIZE-1)/BLK_SIZE ||
        (!(f->flags&FF_WRITE) && end>(__int128(f->de.size)+BLK_SIZE-1)/BLK_SIZE))
      return false;
    if (f->flags&FF_CONTIGUOUS) {
      if (!FAT32StreamEnsure(*f,blk+cnt,false) ||
          !FAT32ReadBlocks(*f,buf,blk,cnt)) return false;
    } else if (auto error = FReadBuffered(f, buf, blk, cnt, guest)) {
      if (guest)
        RaiseHolyC(error);
      return false;
    }
  } else if (f->dv->fs_type==FSt_ISO9660) {
    if (f->de.clus<0 || f->de.clus>UINT32_MAX)
      return false;
    const auto start=f->de.clus*int64_t(DVD_BLK_SIZE/BLK_SIZE);
    if (__int128(start)+blk+cnt>f->dv->size ||
        !BlkReadCpp(f->dv,buf,start+blk,cnt))
      return false;
  } else if (!FBlkExtent(f,blk,cnt) || !BlkReadCpp(f->dv,buf,f->de.clus+blk,cnt))
    return false;
  f->fblk_num = blk + cnt;
  return true;
}

extern "C" uint64_t FBlkReadCpp(CFile *f, uint8_t *buf, int64_t blk,
                                int64_t cnt)
{
  return FBlkRead2(f, buf, blk, cnt, false);
}

extern "C" uint64_t FBlkReadGuestCpp(CFile *f, uint8_t *buf, int64_t blk,
                                     int64_t cnt)
{
  return FBlkRead2(f, buf, blk, cnt, true);
}

extern "C" uint64_t BlkWriteGuestCpp(CDrv *dv,const uint8_t *buf,int64_t blk,
                                     int64_t cnt);

static uint64_t FBlkWrite2(CFile *f,const uint8_t *buf,int64_t blk,int64_t cnt,
                          bool guest)
{
  if (!FBlkRange(f, blk, cnt) || !(f->flags & FF_WRITE) ||
      (!(f->flags&FF_IMAGE_PREFIX) && DrvHasImageDependents(*f->dv)))
    return false;
  if (cnt <= 0)
    return true;
  if (!buf) return false;
  if (f->flags&FF_IMAGE_PREFIX) {
    CDiskLock lock(*f->dv);
    auto *bd=FImagePrefixDevice(*f);
    if (!bd || blk>=bd->drv_offset || cnt>bd->drv_offset-blk ||
        !BlkDevWriteBytes(*bd,buf,uint64_t(blk)*BLK_SIZE,size_t(cnt)*BLK_SIZE))
      return false;
  } else if (f->dv->fs_type==FSt_FAT32) {
    if (!WritableFS(*f->dv) || __int128(blk)+cnt>UINT32_MAX/BLK_SIZE)
      return false;
    if (f->flags&FF_CONTIGUOUS) {
      const auto size=f->de.size;
      const int64_t blocks=size/int64_t(BLK_SIZE)+(size%int64_t(BLK_SIZE)!=0);
      if (size<0 || blk+cnt>blocks ||
          !FAT32WriteBlocks(*f,buf,blk,cnt)) return false;
    } else {
      if (!FAT32StreamEnsure(*f,uint64_t(blk)+cnt,true)) return false;
      int64_t spc=f->dv->spc;
      for (int64_t pos=blk,left=cnt;left;) {
        int64_t c, offset = pos % spc, n = spc - offset;
        if (n>left) n=left;
        if (FAT32StreamCluster(*f, pos / spc, c, false))
          return false;
        if (!offset && left>=2*spc && f->clus!=c) {
          if (!FFlush(f,false)) return false;
          const auto written=FAT32StreamWriteRun(*f->dv,c,buf,left);
          if (written<0) return false;
          buf+=written*BLK_SIZE;pos+=written;left-=written;
          c+=written/spc;
        }
        if (FSetClus(f, c, pos, n != spc))
          return false;
        MemCpy(f->clus_buf+offset*BLK_SIZE,buf,n*BLK_SIZE);
        f->flags|=FF_BUF_DIRTY;
        buf+=n*BLK_SIZE;pos+=n;left-=n;
        if (pos*int64_t(BLK_SIZE)>f->de.size) f->de.size=pos*BLK_SIZE;
      }
    }
  } else {
    if (!FBlkExtent(f,blk,cnt)) return false;
    // DskCFile.HC calls BlkWrite directly for contiguous streams.
    if (!(guest ? BlkWriteGuestCpp(f->dv,buf,f->de.clus+blk,cnt)
                : BlkWriteCpp(f->dv,buf,f->de.clus+blk,cnt))) return false;
  }
  f->fblk_num = blk + cnt;
  return true;
}

extern "C" uint64_t FBlkWriteCpp(CFile *f,const uint8_t *buf,int64_t blk,int64_t cnt)
{
  return FBlkWrite2(f,buf,blk,cnt,false);
}

extern "C" uint64_t FBlkWriteGuestCpp(CFile *f,const uint8_t *buf,int64_t blk,int64_t cnt)
{
  return FBlkWrite2(f,buf,blk,cnt,true);
}
