#include "../KernelB.hpp"
#include "DskAddDev.hpp"
#include "../../Adam/Opt/Boot/DskISORedSea.hpp"

static uint8_t *ram_owned[BLKDEVS_NUM];
uint64_t mount_flags;

uint8_t *BlkDevOwnedRAM(const CBlkDev *bd)
{
  if (!blkdev.blkdevs) return nullptr;
  for (size_t i=0;i<BLKDEVS_NUM;i++)
    if (bd==&blkdev.blkdevs[i]) return ram_owned[i];
  return nullptr;
}

void BlkDevReleaseRAM(CBlkDev &bd,uint8_t *keep_ram)
{
  if (!blkdev.blkdevs) return;
  for (size_t i=0;i<BLKDEVS_NUM;i++)
    if (&bd==&blkdev.blkdevs[i]) {
      if (ram_owned[i]!=keep_ram) Free(ram_owned[i]);
      ram_owned[i]=nullptr;
      return;
    }
}

static void BlkDevShareController(CBlkDev &bd)
{
  for (size_t i=0;i<BLKDEVS_NUM;i++) {
    auto *other=&blkdev.blkdevs[i];
    if (other!=&bd && other->bd_signature==BD_SIGNATURE_VAL &&
        BlkDevSameController(bd,*other)) {
      bd.lock_fwding=BlkDevLockTarget(other);
      break;
    }
  }
}

bool BlkDevGlblsInit()
{
  char home_let=KCfgHomeDrive(kcfg_home_dir,kcfg_boot_drv_let);
  if (!home_let)
    return false;
  auto *hc = adam_task->data_heap;
  auto *devices =
      reinterpret_cast<CBlkDev *>(CAlloc(sizeof(CBlkDev) * BLKDEVS_NUM, hc));
  auto *drives = reinterpret_cast<CDrv *>(CAlloc(sizeof(CDrv) * DRVS_NUM, hc));
  auto *iso = StrNew(DFT_ISO_FILENAME, hc);
  auto *iso_c = StrNew(DFT_ISO_C_FILENAME, hc);
  auto *tmp = StrNew(DFT_TMP_FILENAME, hc);
  auto *home_dir = StrNew(kcfg_home_dir, hc);
  if (!devices || !drives || !iso || !iso_c || !tmp || !home_dir) {
    Free(devices);
    Free(drives);
    Free(iso);
    Free(iso_c);
    Free(tmp);
    Free(home_dir);
    return false;
  }
  blkdev.blkdevs = devices;
  blkdev.drvs = drives;
  blkdev.dft_iso_filename = iso;
  blkdev.dft_iso_c_filename = iso_c;
  blkdev.tmp_filename = tmp;
  home_dir[0]=home_let;
  blkdev.home_dir = home_dir;
  blkdev.boot_drv_let = kcfg_boot_drv_let;
  blkdev.first_hd_drv_let = kcfg_first_hd_drv_let;
  blkdev.first_dvd_drv_let = kcfg_first_dvd_drv_let;
  for (size_t i = 0; i < DRVS_NUM; i++)
    blkdev.let_to_drv[i] = drives + i;
  DskCacheInitCpp(Scale2Mem(kcfg_cache_min,kcfg_cache_max,kcfg_cache_limit));
  return true;
}

bool MBRFAT32Type(uint8_t type)
{
  switch (type) {
    case 0x0B: case 0x0C: case 0x1B: case 0x1C: case 0x8B: case 0x8C:
      return true;
    default:
      return false;
  }
}

static bool MBRExtendedType(uint8_t type)
{
  return type==5 || type==15;
}

static bool ATAInPartition(const CATAPartition &part,uint64_t blk)
{
  return blk>=part.offset && blk-part.offset<part.size;
}

// Follow DskAddDev.HC's order and count the nonempty links in prt_num.
// DskPrt.HC can leave the last cylinder outside the extended size field.
// Bound each actual table and partition by the disk and reject overlaps.
bool ATAPartitions(CBlkDev &bd,CATAPartition (&parts)[DRVS_NUM],size_t &count)
{
  count=0;
  if (bd.max_blk<0 || uint64_t(bd.max_blk)>=UINT64_MAX/BLK_SIZE)
    return false;
  uint64_t limit=uint64_t(bd.max_blk)+1,table=0,ext_base=0,num=0;
  uint64_t tables[DRVS_NUM];
  size_t table_count=0;
  bool valid=true;
  for (;;) {
    if (table>=limit || table_count==DRVS_NUM)
      return false;
    for (size_t i=0;i<table_count;i++)
      if (table==tables[i])
        return false;
    for (size_t i=0;i<count;i++)
      if (ATAInPartition(parts[i],table))
        return false;
    tables[table_count++]=table;

    CMasterBoot mbr;
    if (!BlkDevReadBytes(bd,reinterpret_cast<uint8_t *>(&mbr),table*BLK_SIZE,
                         sizeof(mbr)) || mbr.signature!=0xAA55)
      return false;
    uint32_t link=0;
    bool linked=false;
    for (uint8_t i=0;i<4;i++) {
      CMBRPrt entry;
      MemCpy(&entry,reinterpret_cast<const uint8_t *>(&mbr)+
                    offsetof(CMasterBoot,p)+i*sizeof(entry),sizeof(entry));
      if (!entry.type)
        continue;
      uint64_t current=num++;
      if (MBRExtendedType(entry.type)) {
        if (linked)
          return false;
        linked=true;
        link=entry.offset;
        continue;
      }
      uint64_t start=table+entry.offset;
      bool okay=entry.offset && entry.size && start<limit && entry.size<=limit-start;
      for (size_t j=0;okay && j<count;j++)
        okay=!ATAInPartition(parts[j],start) &&
             !(parts[j].offset>=start && parts[j].offset-start<entry.size);
      for (size_t j=0;okay && j<table_count;j++)
        okay=tables[j]<start || tables[j]-start>=entry.size;
      if (!okay) {
        valid=false;
        continue;
      }
      if (count==DRVS_NUM)
        return false;
      parts[count++]={table,start,current,entry.size,i,entry.type};
    }
    if (!linked)
      return valid;
    if (!link)
      return false;
    if (!table)
      ext_base=link;
    else if (ext_base>=limit || link>=limit-ext_base)
      return false;
    table=table ? ext_base+link : ext_base;
  }
}

bool ATAPartitionInit(CDrv &dv,uint16_t fs_type)
{
  if (fs_type==FSt_REDSEA) {
    if (!RedSeaInit(dv))
      return false;
  } else if (fs_type==FSt_FAT32)
    return FAT32Init(dv);
  else
    return true;
  return DrvFATCacheInit(dv);
}

static bool ATAInitPartition(CDrv &dv,uint8_t type)
{
  if (MBRFAT32Type(type)) {
    CRedSeaBoot br;
    if (!BlkDevReadBytes(*dv.bd,reinterpret_cast<uint8_t *>(&br),
                         uint64_t(dv.drv_offset)*BLK_SIZE,sizeof(br)))
      return false;
    dv.fs_type=br.signature==MBR_PT_REDSEA ? FSt_REDSEA : FSt_FAT32;
  } else if (type==MBR_PT_REDSEA)
    dv.fs_type=FSt_REDSEA;
  else
    dv.fs_type=type==0x07 ? FSt_NTFS : FSt_UNKNOWN;
  return ATAPartitionInit(dv,dv.fs_type);
}

static bool ATAInitDrive(CDrv &drive,CBlkDev &device,char letter,
                         const CATAPartition &part,bool whole_drv)
{
  drive.bd=&device;
  drive.drv_offset=part.offset;
  drive.size=part.size;
  drive.prt_num=part.prt_num;
  drive.drv_let=letter;
  if (whole_drv) {
    drive.fs_type=FSt_REDSEA;
    return true;
  }
  return ATAInitPartition(drive,part.type);
}

static void ATADrivePublish(CDrv &target,CDrv &drive,CBlkDev &bd)
{
  DrvDelete(target);
  blkdev.let_to_drv[drive.drv_let-'A']=&target;
  drive.dv_signature=DRV_SIGNATURE_VAL;
  drive.bd=&bd;
  MemCpy(&target,&drive,sizeof(drive));
}

static bool ATAReplaceReady(CBlkDev &bd,size_t first,size_t end)
{
  for (size_t i=0;i<DRVS_NUM;i++) {
    auto &dv=blkdev.drvs[i];
    bool planned=first<=i && i<end;
    auto *mounted=planned?MountedDrive('A'+i):nullptr;
    if ((planned && ((mounted && mounted!=&dv) ||
         (dv.dv_signature==DRV_SIGNATURE_VAL && dv.bd!=&bd))) ||
        ((planned || dv.bd==&bd) && !DrvDeleteReady(&dv)))
      return false;
  }
  return true;
}

static int64_t ATARemount(CBlkDev &bd,CBlkDev &device,
                         const CATAPartition *parts,size_t count,
                         int64_t prt_num,bool whole_drv)
{
  CDrv drives['L'-'C'+1]{};
  size_t first=bd.first_drv_let-'A',ready=0;
  for (size_t i=0;i<count;i++) {
    if (!whole_drv && prt_num>=0 && parts[i].prt_num!=uint64_t(prt_num))
      continue;
    char letter=bd.first_drv_let+ready;
    if (letter>'L' || !ATAInitDrive(drives[ready],device,letter,parts[i],whole_drv))
      goto failed;
    ready++;
  }
  if (!ready)
    return 0;

  {
    CMemLock lock(disk_lock_flags);
    size_t end=first+ready;
    if (!ATAReplaceReady(bd,first,end))
      goto failed;
    for (size_t i=0;i<DRVS_NUM;i++)
      if ((i<first || end<=i) && blkdev.drvs[i].bd==&bd)
        DrvDelete(blkdev.drvs[i]);
    bd.max_blk=device.max_blk;
    bd.blk_size=device.blk_size;
    bd.max_reads=device.max_reads;
    bd.max_writes=device.max_writes;
    bd.flags|=BDF_INITIALIZED;
    for (size_t i=0;i<ready;i++)
      ATADrivePublish(blkdev.drvs[first+i],drives[i],bd);
  }
  return ready;
failed:
  while (ready)
    DrvFATCacheDrop(drives[--ready]);
  return 0;
}

bool ATARepartition(CBlkDev &bd,const CATAPartitionTable *tables,
                    size_t table_count,size_t partition_count)
{
  CMasterBoot saved['L'-'C'+1];
  CMemLock mount(mount_flags);
  size_t first=bd.first_drv_let-'A',end=first+partition_count;
  if (bd.bd_signature!=BD_SIGNATURE_VAL || bd.type!=BDT_ATA ||
      (bd.flags&BDF_READ_ONLY) || first<'C'-'A' || first>'L'-'A' ||
      end>'L'-'A'+1 || !partition_count || !table_count ||
      table_count>sizeof(saved)/sizeof(*saved))
    return false;
  {
    CMemLock lock(disk_lock_flags);
    if (!ATAReplaceReady(bd,first,end))
      return false;
  }

  size_t written=0;
  {
    CDiskLock lock(bd);
    for (size_t i=0;i<table_count;i++) {
      if (tables[i].blk>uint64_t(bd.max_blk) ||
          !BlkDevReadBytes(bd,reinterpret_cast<uint8_t *>(&saved[i]),
                           tables[i].blk*BLK_SIZE,BLK_SIZE))
        return false;
    }
    do {
      const auto &table=tables[written++];
      if (!BlkDevWriteBytes(bd,reinterpret_cast<const uint8_t *>(&table.mbr),
                            table.blk*BLK_SIZE,BLK_SIZE))
        goto restore;
    } while (written<table_count);
  }

  {
    CATAPartition parts[DRVS_NUM];
    size_t count;
    if (ATAPartitions(bd,parts,count) && count==partition_count &&
        ATARemount(bd,bd,parts,count,-1,false)==int64_t(count))
      return true;
  }
restore:
  bool restored=true;
  while (written) {
    size_t i=--written;
    uint64_t pos=tables[i].blk*BLK_SIZE;
    uint8_t current[BLK_SIZE];
    auto *old=reinterpret_cast<const uint8_t *>(&saved[i]);
    if (BlkDevReadBytes(bd,current,pos,BLK_SIZE)) {
      size_t byte=0;
      while (byte<BLK_SIZE && current[byte]==old[byte])
        byte++;
      if (byte==BLK_SIZE)
        continue;
    }
    restored&=BlkDevWriteBytes(bd,old,pos,BLK_SIZE);
  }
  if (!restored)
    PutS("Partition table restore failed\n");
  return false;
}

static int64_t BlkDevAddATA(CBlkDev *bd,int64_t prt_num,bool whole_drv,bool make_free)
{
  if (bd->first_drv_let<'C' || bd->first_drv_let>'L' ||
      !bd->base0 || bd->unit>1)
    return 0;
  if (make_free && bd->bd_signature!=BD_SIGNATURE_VAL) {
    if (auto *drive=MountedDrive(bd->first_drv_let)) {
      auto *old=drive->bd;
      if (!old || old->first_drv_let!=bd->first_drv_let ||
          !BlkDevSameBacking(*old,*bd))
        return 0;
      bd=old;
    }
  }
  CBlkDev device;
  MemCpy(&device,bd,sizeof(device));
  if (ATAProbe(device)!=BDT_ATA || !ATAReadCapacity(device))
    return 0;
  device.bd_signature=BD_SIGNATURE_VAL;
  CATAPartition parts[DRVS_NUM];
  size_t count;
  if (whole_drv) {
    // The reference tests sector zero even when no MBR has been written.
    uint8_t sector[BLK_SIZE];
    if (device.drv_offset<0 || device.drv_offset>device.max_blk ||
        !ATAReadBytes(device,sector,0,sizeof(sector)))
      return 0;
    parts[0]={0,uint64_t(device.drv_offset),0,
              uint32_t(device.max_blk+1-device.drv_offset),0,MBR_PT_REDSEA};
    count=1;
  } else if (!ATAPartitions(device,parts,count) && bd->bd_signature==BD_SIGNATURE_VAL)
    return 0;
  if (bd->bd_signature==BD_SIGNATURE_VAL)
    return ATARemount(*bd,device,parts,count,prt_num,whole_drv);
  int64_t res=0;
  char letter=device.first_drv_let;
  for (size_t i=0;i<count;i++) {
    const auto &part=parts[i];
    if (!whole_drv && prt_num>=0 && part.prt_num!=uint64_t(prt_num))
      continue;
    if (!make_free)
      while (letter<='L' && (MountedDrive(letter) ||
             blkdev.drvs[letter-'A'].dv_signature==DRV_SIGNATURE_VAL))
        letter++;
    if (letter>'L')
      break;
    CDrv drive{};
    if (!ATAInitDrive(drive,device,letter,part,whole_drv))
      continue;
    auto &target=blkdev.drvs[letter-'A'];
    {
      CMemLock lock(disk_lock_flags);
      if (MountedDrive(letter) || target.dv_signature==DRV_SIGNATURE_VAL ||
          !DrvDeleteReady(&target)) {
        DrvFATCacheDrop(drive);
        if (make_free)
          break;
        continue;
      }
      ATADrivePublish(target,drive,*bd);
    }
    res++;
    letter++;
  }
  if (res) {
    device.flags|=BDF_INITIALIZED;
    BlkDevShareController(device);
    MemCpy(bd,&device,sizeof(device));
    ATAIdentifyRecord(*bd);
  }
  return res;
}

static int64_t BlkDevAddATAPI(CBlkDev *bd,bool make_free)
{
  if (bd->first_drv_let<'T' || bd->first_drv_let>'Z' ||
      !bd->base0 || bd->base0>UINT16_MAX-7 || bd->unit>1)
    return 0;
  char letter=bd->first_drv_let;
  if (!make_free)
    while (letter<='Z' && (MountedDrive(letter) ||
           blkdev.drvs[letter-'A'].dv_signature==DRV_SIGNATURE_VAL))
      letter++;
  if (letter>'Z')
    return 0;
  CMemLock lock(disk_lock_flags);
  auto &target=blkdev.drvs[letter-'A'];
  if (auto *mounted=MountedDrive(letter); mounted && mounted!=&target)
    return 0;
  if ((target.dv_signature==DRV_SIGNATURE_VAL &&
       (!make_free || !target.bd || target.bd->type!=BDT_ATAPI)) ||
      !DrvDeleteReady(&target))
    return 0;

  CDrv drive{};
  drive.drv_let=letter;
  drive.fs_type=FSt_ISO9660;
  bd->bd_signature=BD_SIGNATURE_VAL;
  bd->first_drv_let=letter;
  bd->flags=(bd->flags&~BDF_INITIALIZED)|BDF_READ_ONLY|BDF_REMOVABLE;
  bd->max_reads=128;
  bd->max_writes=0xFFFF*4;
  BlkDevShareController(*bd);
  ATADrivePublish(target,drive,*bd);
  return 1;
}

static bool BlkDevImageSlot(const CBlkDev *bd)
{
  if (!bd || !blkdev.blkdevs) return false;
  for (size_t i=0;i<BLKDEVS_NUM;i++)
    if (bd==&blkdev.blkdevs[i])
      return bd->bd_signature!=BD_SIGNATURE_VAL && !bd->file_dsk &&
             (bd->type==BDT_ISO_FILE_READ || bd->type==BDT_ISO_FILE_WRITE);
  return false;
}

static int64_t BlkDevAddImage(CBlkDev *bd,bool make_free)
{
  if (!BlkDevImageSlot(bd)) return 0;
  bool write=bd->type==BDT_ISO_FILE_WRITE;
  char first=write?'Q':'M',last=write?'S':'P';
  if ((!write && !bd->file_dsk_name) || bd->first_drv_let<first ||
      bd->first_drv_let>last || bd->drv_offset<0 ||
      (write && (bd->drv_offset!=ISO_DRV_OFFSET ||
                 bd->max_blk<bd->drv_offset+2 || bd->max_blk>=int64_t(INT64_MAX/BLK_SIZE))))
    return 0;
  if (write) {
    uint64_t blocks=uint64_t(bd->max_blk)+1-bd->drv_offset;
    uint64_t map=(blocks+8*BLK_SIZE-1)/(8*BLK_SIZE);
    uint64_t root=bd->init_root_dir_blks>0?bd->init_root_dir_blks:1;
    if (map+1>=blocks || root>blocks-map-1 ||
        uint64_t(bd->max_blk)+1>uint64_t(UINT32_MAX)*DVD_BLK_SIZE/BLK_SIZE)
      return 0;
  }
  auto *requested_name=bd->file_dsk_name;
  auto requested_letter=bd->first_drv_let;
  auto requested_offset=bd->drv_offset;
  auto requested_max=bd->max_blk;
  auto requested_root=bd->init_root_dir_blks;
  auto requested_type=bd->type;
  char default_name[]="T:/DrvQ.ISO.C";
  default_name[0]=blkdev.boot_drv_let;
  default_name[6]=requested_letter;
  auto *absolute=FileNameAbs(requested_name?reinterpret_cast<const char *>(requested_name):default_name,
                             *CurrentTask());
  if (!absolute) return 0;
  auto *backing=absolute[0] && absolute[1]==':' && absolute[2]=='/'
                ? MountedDrive(absolute[0]) : nullptr;
  int64_t res=0;
  bool rollback_failed=false;
  if (backing && ReadableFS(*backing) && BlkDevLockTarget(backing->bd) &&
      BlkDevImageChain(*backing->bd,write)) {
    auto *source_bd=backing->bd;
    auto *source_lock=BlkDevLockTarget(source_bd);
    // Acquire the potentially contended backing lock before mount_flags.
    // The staged device forwards its lock to this same backing device.
    CDiskLock backing_lock(*backing);
    CMemLock mount(mount_flags);
    if (BlkDevImageSlot(bd) && bd->file_dsk_name==requested_name &&
        bd->first_drv_let==requested_letter && bd->drv_offset==requested_offset &&
        bd->max_blk==requested_max && bd->init_root_dir_blks==requested_root &&
        bd->type==requested_type &&
        MountedDrive(absolute[0])==backing && backing->bd==source_bd &&
        BlkDevLockTarget(source_bd)==source_lock && ReadableFS(*backing) &&
        BlkDevImageChain(*source_bd,write) &&
        (!(source_bd->flags&BDF_REMOVABLE) || source_bd->type==BDT_ATAPI) &&
        BlkDevEnsureInitialized(*source_bd)) {
      bool clean=!write || WritableFS(*backing);
      for (size_t i=0;i<DRVS_NUM;i++)
        if (blkdev.drvs[i].bd &&
            BlkDevSameBacking(*blkdev.drvs[i].bd,*source_bd) &&
            (blkdev.drvs[i].fat_blk_dirty&1))
          clean=false;
      for (size_t i=0;i<BLKDEVS_NUM;i++) {
        const auto &image=blkdev.blkdevs[i];
        if ((write || image.type==BDT_ISO_FILE_WRITE) &&
            BlkDevImageDependsOn(image,*source_bd))
          clean=false;
      }
      char letter=bd->first_drv_let;
      if (!make_free)
        while (letter<=last && (MountedDrive(letter) ||
               blkdev.drvs[letter-'A'].dv_signature==DRV_SIGNATURE_VAL))
          letter++;
      if (clean && letter<=last && !MountedDrive(letter) &&
          blkdev.drvs[letter-'A'].dv_signature!=DRV_SIGNATURE_VAL &&
          (source_bd->type!=BDT_ATAPI || BlkDevMediaPin(*source_bd))) {
        auto &target=blkdev.drvs[letter-'A'];
        CImageMountUndo undo;
        auto *name=StrNew(absolute,adam_task->data_heap);
        auto *f=name?(write?FOpenImageWrite(absolute,backing,requested_max+1,undo):
                            FOpenImageRead(absolute,backing)):nullptr;
        if (f && name && bd->drv_offset<=f->max_blk) {
          CBlkDev device{};
          MemCpy(&device,bd,sizeof(device));
          device.bd_signature=BD_SIGNATURE_VAL;
          device.flags|=BDF_INITIALIZED;
          device.flags&=~(BDF_INIT_IN_PROGRESS|BDF_READ_ONLY_OVERRIDE|BDF_READ_ONLY|
                          BDF_REMOVABLE);
          if (!write) device.flags|=BDF_READ_ONLY;
          device.first_drv_let=letter;
          device.blk_size=BLK_SIZE;
          device.max_blk=f->max_blk;
          device.file_dsk=f;
          device.file_dsk_name=reinterpret_cast<uint8_t *>(name);
          device.lock_fwding=backing->bd;
          CDrv drive{};
          drive.bd=&device;
          drive.drv_offset=device.drv_offset;
          drive.size=device.max_blk+1-drive.drv_offset;
          drive.drv_let=letter;
          size_t root_blocks=bd->init_root_dir_blks>0?bd->init_root_dir_blks:1;
          if (BlkDevImageChain(device,write) &&
              (write?(RedSeaFormatRAM(drive,root_blocks) && RedSeaISO9660Write(drive)):
                     RedSeaInit(drive)) && DrvFATCacheInit(drive)) {
            CMemLock lock(disk_lock_flags);
            if (DrvDeleteReady(&target)) {
              DrvDelete(target);
              if (adam_task && adam_task->hash_table)
                ResidentDriveClear(letter);
              blkdev.let_to_drv[letter-'A']=&target;
              auto *old_name=bd->file_dsk_name;
              MemCpy(bd,&device,sizeof(device));
              drive.dv_signature=DRV_SIGNATURE_VAL;
              drive.bd=bd;
              MemCpy(&target,&drive,sizeof(drive));
              // BlkDevAdd consumes the supplied heap-owned name on success.
              Free(old_name);
              res=1;
            }
          }
          if (!res) DrvFATCacheDrop(drive);
        }
        if (!res) {
          if (write && f && !FDiscardImageWrite(f,undo))
            undo.rollback_failed=true;
          Free(name);
          FCloseImage(f);
          if (source_bd->type==BDT_ATAPI)
            BlkDevMediaUnpin(*source_bd);
        }
        rollback_failed=undo.rollback_failed;
        Free(undo.data);
      }
    }
  }
  Free(absolute);
  if (rollback_failed)
    PutS("Image mount rollback failed\n");
  return res;
}

extern "C" int64_t BlkDevAddCpp(CBlkDev *bd, int64_t prt_num, uint8_t whole_drv,
                                uint8_t make_free)
{
  if (BlkDevImageSlot(bd))
    return BlkDevAddImage(bd,make_free);
  CMemLock lock(mount_flags);
  unsigned slot = 0;
  while (slot < BLKDEVS_NUM && bd != blkdev.blkdevs + slot)
    slot++;
  if (slot!=BLKDEVS_NUM && bd->type==BDT_ATA &&
      (bd->bd_signature!=BD_SIGNATURE_VAL || make_free))
    return BlkDevAddATA(bd,prt_num,whole_drv,make_free);
  if (slot!=BLKDEVS_NUM && bd->type==BDT_ATAPI && bd->bd_signature!=BD_SIGNATURE_VAL)
    return BlkDevAddATAPI(bd,make_free);
  if (slot == BLKDEVS_NUM || bd->bd_signature == BD_SIGNATURE_VAL ||
      bd->type != BDT_RAM || bd->first_drv_let < 'A' ||
      bd->first_drv_let > 'B' || bd->drv_offset < 0 ||
      bd->max_blk < bd->drv_offset ||
      uint64_t(bd->max_blk) >= SIZE_MAX / BLK_SIZE)
    return 0;
  char letter = bd->first_drv_let;
  if (!make_free) {
    while (letter <= 'B' && (MountedDrive(letter) ||
           blkdev.drvs[letter-'A'].dv_signature==DRV_SIGNATURE_VAL))
      letter++;
    if (letter > 'B')
      return 0;
  }
  auto &target = blkdev.drvs[letter - 'A'];
  CBlkDev *old=nullptr;
  {
    CMemLock lock(disk_lock_flags);
    if (!DrvDeleteReady(&target))
      return 0;
    if (target.dv_signature==DRV_SIGNATURE_VAL) {
      old=target.bd;
      if (old->type!=BDT_RAM || !BlkDevDeleteReady(old))
        return 0;
      for (size_t i=0;i<DRVS_NUM;i++)
        if (&target!=&blkdev.drvs[i] && blkdev.drvs[i].bd==old)
          return 0;
    }
    if (bd->RAM_dsk)
      for (size_t i=0;i<BLKDEVS_NUM;i++) {
        auto *other=&blkdev.blkdevs[i];
        if (other!=old && other!=bd &&
            other->bd_signature==BD_SIGNATURE_VAL &&
            other->RAM_dsk==bd->RAM_dsk)
          return 0;
      }
  }

  CBlkDev device;
  MemCpy(&device, bd, sizeof(device));
  bool owned = !device.RAM_dsk;
  if (owned) {
    device.RAM_dsk =
        MAlloc((size_t(device.max_blk) + 1) * BLK_SIZE, adam_task->data_heap);
    if (!device.RAM_dsk)
      return 0;
    device.max_blk = MSize(device.RAM_dsk) / BLK_SIZE - 1;
  }
  device.bd_signature = BD_SIGNATURE_VAL;
  device.flags |= BDF_INITIALIZED;
  device.first_drv_let = letter;

  CDrv drive;
  MemSet(&drive, 0, sizeof(drive));
  drive.dv_signature = DRV_SIGNATURE_VAL;
  drive.drv_let = letter;
  drive.bd = &device;
  drive.drv_offset = device.drv_offset;
  drive.size = device.max_blk + 1 - device.drv_offset;
  size_t root_blocks =
      device.init_root_dir_blks > 0 ? size_t(device.init_root_dir_blks) : 1;
  if (!(owned ? RedSeaFormatRAM(drive, root_blocks)
              : RedSeaInit(drive) || RedSeaFormatRAM(drive, root_blocks)) ||
      !DrvFATCacheInit(drive)) {
    DrvFATCacheDrop(drive);
    if (owned)
      Free(device.RAM_dsk);
    return 0;
  }

  {
    CMemLock lock(disk_lock_flags);
    if (!DrvDeleteReady(&target) || (old && !BlkDevDeleteReady(old))) {
      DrvFATCacheDrop(drive);
      if (owned) Free(device.RAM_dsk);
      return 0;
    }
    if (old) {
      owned |= BlkDevOwnedRAM(old)==device.RAM_dsk;
      BlkDevDelete(*old,device.RAM_dsk);
    } else
      DrvDelete(target);
    if (adam_task && adam_task->hash_table)
      ResidentDriveClear(letter);
    blkdev.let_to_drv[letter-'A']=&target;
    MemCpy(bd, &device, sizeof(device));
    drive.bd = bd;
    MemCpy(&target, &drive, sizeof(target));
    ram_owned[slot] = owned?device.RAM_dsk:nullptr;
  }
  return 1;
}

extern "C" uint64_t DrvEnableCpp(uint8_t drv_let,uint8_t val)
{
  auto *dv=Let2DrvCpp(drv_let,false);
  if (!dv) return false;
  bool old,okay;
  {
    CMemLock mount(mount_flags);
    CMemLock lock(disk_lock_flags);
    old=!(dv->fs_type&(1u<<FStf_DISABLE));
    auto *bd=BlkDevLockTarget(dv->bd);
    okay=dv->dv_signature==DRV_SIGNATURE_VAL && bd &&
         (!(dv->locked_flags&1) || dv->owning_task==CurrentTask()) &&
         (!(bd->locked_flags&1) || bd->owning_task==CurrentTask()) &&
         (val || (!(dv->fat_blk_dirty&1) && !DrvHasImageDependents(*dv)));
    if (okay) {
      if (val)
        dv->fs_type&=FSG_TYPE_MASK;
      else {
        dv->fs_type|=1u<<FStf_DISABLE;
        if (adam_task && adam_task->hash_table)
          for (size_t i=0;i<DRVS_NUM;i++)
            if (blkdev.let_to_drv[i]==dv) ResidentDriveClear('A'+i);
      }
    }
  }
  if (!okay) RaiseHolyC(0x767244); // Drv
  return old;
}

extern "C" int64_t GetCharCpp(int64_t *scan_code,uint8_t echo,uint8_t raw_cursor);

static bool GetBaseUnitPrompt(CBlkDev &bd)
{
  // The boot prompt can open before the usual PS/2 setup.
  if (!KbdMsInit() || !KbdInit())
    return false;
  PutS("\nDon't worry.  This is not a product\n"
       "registration.\tTempleOS just needs the\n"
       "I/O port numbers for the CD/DVD.\n"
       "\nRetry the ports above or check Windows\n"
       "system information under I/O ports for\n"
       "'IDE', 'ATA' or 'SATA'.\n"
       "In Linux, use 'lspci -v' for ports.\n"
       "\n\nEnter 4-digit hex I/O Port number.\n"
       "CD/DVD I/O Port Base0: 0x");
  char st[STR_LEN];
  GetSCpp(st,STR_LEN,false);
  bd.base0=Str2I64Cpp(st,16,nullptr);
  bd.base1=0;
  bd.unit=0;
  if (!bd.base0) {
    blkdev.dvd_boot_is_good=false;
    return false;
  }
  PutS("\nUnit (0 or 1): ");
  int64_t ch;
  do
    ch=GetCharCpp(nullptr,false,false);
  while (ch<'0' || ch>'1');
  PutCharsCpp(ch);
  bd.unit=ch-'0';
  blkdev.dvd_boot_is_good=BootDVDProbe(bd);
  return true;
}

extern "C" uint64_t GetBaseUnitCpp(CBlkDev *bd)
{
  return bd && bd->type==BDT_ATAPI &&
         (kcfg_dont_probe || !BootDVDProbeAll(*bd)) && GetBaseUnitPrompt(*bd);
}

static CDrv *BootHDMount()
{
  auto let=blkdev.boot_drv_let;
  auto *drive=MountedDrive(let);
  if (!drive) {
    auto *hd=BlkDevNextFreeSlot(let,BDT_ATA);
    if (!hd)
      return nullptr;
    hd->base0=kcfg_boot_hd_base0;
    hd->base1=kcfg_boot_hd_base1;
    hd->unit=kcfg_boot_hd_unit;
    if (!BlkDevAddCpp(hd,kcfg_boot_hd_prt_num,false,false))
      return nullptr;
    drive=MountedDrive(let);
  }
  if (!drive || drive->bd->type!=BDT_ATA ||
      drive->bd->base0!=kcfg_boot_hd_base0 || drive->bd->base1!=kcfg_boot_hd_base1 ||
      drive->bd->unit!=kcfg_boot_hd_unit ||
      (kcfg_boot_hd_prt_num>=0 && drive->prt_num!=kcfg_boot_hd_prt_num) ||
      !BlkDevInitCpp(drive->bd))
    return nullptr;
  drive->bd->flags &= ~BDF_READ_ONLY;
  return drive;
}

CDrv *BlkDevsInitAll()
{
  auto source=SYS_BOOT_SRC&0xFFFF;
  if (source<BOOT_SRC_RAM || source>BOOT_SRC_DVD)
    return nullptr;
  if (kcfg_mount_ide_auto)
    MountIDEAutoCpp();
  // The B prompt in Misc/DoDistro.HC takes blocks. Misc/OSInstall.HC
  // supplies a fixed block count for a hard-drive installation.
  auto *ram = BlkDevNextFreeSlot('B', BDT_RAM);
  if (!ram)
    return nullptr;
  const int64_t blks = blkdev.boot_drv_let <= 'L'
                           ? 0x20000
                           : Scale2Mem(2048, 0x40000, 0x80000000);
  ram->max_blk = blks - 1;
  ram->drv_offset = ISO_DRV_OFFSET;
  if (!BlkDevAddCpp(ram, INT64_MIN, false, false))
    return nullptr;
  if (blkdev.boot_drv_let<='L')
    return BootHDMount();
  auto *dvd = BlkDevNextFreeSlot(blkdev.boot_drv_let, BDT_ATAPI);
  if (!dvd)
    return nullptr;
  bool probe=!kcfg_boot_dvd_base0;
  if (probe) {
    if ((kcfg_dont_probe || !BootDVDProbeAll(*dvd)) &&
        (!GetBaseUnitPrompt(*dvd) || !blkdev.dvd_boot_is_good))
      return nullptr;
  } else {
    dvd->base0=kcfg_boot_dvd_base0;
    dvd->base1=kcfg_boot_dvd_base1;
    dvd->unit=kcfg_boot_dvd_unit;
  }
  if (!BlkDevAddCpp(dvd,INT64_MIN,false,probe))
    return nullptr;
  auto *drive=MountedDrive(blkdev.boot_drv_let);
  if (!drive || !BlkDevInitCpp(drive->bd))
    return nullptr;

  blkdev.dvd_boot_is_good = true;
  // Discover the primary legacy IDE disk without touching its contents.
  if (!kcfg_mount_ide_auto && kcfg_mount_primary_hd &&
      (dvd->base0!=0x1F0 || dvd->unit!=0)) {
    if (auto *disk=BlkDevNextFreeSlot(blkdev.first_hd_drv_let,BDT_ATA)) {
      disk->base0=0x1F0;
      disk->base1=0x3F4;
      disk->unit=0;
      BlkDevAddCpp(disk,INT64_MIN,false,false);
    }
  }
  return drive;
}
