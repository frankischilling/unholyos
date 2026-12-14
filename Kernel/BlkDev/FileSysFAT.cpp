#include "../KernelB.hpp"

constexpr uint32_t FAT32_EOC=0x0FFFFFF8, FAT32_RESERVED=0x0FFFFFF0;
extern "C" uint64_t RandU32Cpp();
extern "C" void PrintErrCpp(const char *fmt,int64_t argc,const uint64_t *argv,
                            const uintptr_t *frame);

static uint64_t FAT32ClusLimit(const CDrv &dv)
{
  if (!dv.bd || dv.bd->max_blk<0 || dv.drv_offset<0 || dv.size<=0 ||
      dv.spc<=0 || dv.spc>128 || (dv.spc & (dv.spc-1)) ||
      dv.data_area<dv.drv_offset || dv.fat1<=dv.drv_offset ||
      dv.fat2<dv.fat1)
    return 0;
  uint64_t end=uint64_t(dv.drv_offset)+dv.size,
           data_start=uint64_t(dv.data_area)+2*dv.spc;
  if (end>uint64_t(dv.bd->max_blk)+1 || end>UINT64_MAX/BLK_SIZE ||
      data_start>=end || uint64_t(dv.fat2)>=data_start)
    return 0;
  uint64_t limit=(end-dv.data_area)/dv.spc,
           fat_sectors=data_start-dv.fat2;
  if (dv.fat1!=dv.fat2 && uint64_t(dv.fat2-dv.fat1)<fat_sectors)
    fat_sectors=dv.fat2-dv.fat1;
  if (limit>FAT32_RESERVED || (limit+BLK_SIZE/4-1)/(BLK_SIZE/4)>fat_sectors)
    return 0;
  return limit;
}

static bool FAT32ValidClus(const CDrv &dv,uint64_t c)
{
  return c>=2 && c<FAT32_RESERVED && c<FAT32ClusLimit(dv);
}

static bool FAT32Link(const CDrv &dv,uint64_t c,uint32_t &next)
{
  if (!FAT32ValidClus(dv,c) ||
      !DrvFATRead(dv,c/(BLK_SIZE/4),&next,(c%(BLK_SIZE/4))*4,4))
    return false;
  next&=0x0FFFFFFF;
  return true;
}

static bool FAT32Next(const CDrv &dv,uint64_t c,uint32_t &next)
{
  if (!FAT32Link(dv,c,next))
    return false;
  return next>=FAT32_EOC || FAT32ValidClus(dv,next);
}

bool FAT32GetClusLink(const CDrv &dv,uint64_t c,uint32_t &next)
{
  return dv.fs_type==FSt_FAT32 && FAT32Link(dv,c,next) &&
         (!next || next>=FAT32_EOC || FAT32ValidClus(dv,next));
}

static uint8_t FAT32SectsPerClus(uint32_t sects)
{
  if (sects<=500000) return 1;
  if (sects<=2000000) return 2;
  if (sects<=6000000) return 4;
  if (sects<=12000000) return 8;
  if (sects<=33000000) return 16;
  if (sects<=67000000) return 32;
  return 64;
}

static uint32_t FAT32SectsPerFat(uint32_t sects,uint8_t spc)
{
  return (sects/spc)/(BLK_SIZE/4)+1;
}

// FAT32Fmt in the reference uses this layout even below 65,525 clusters.
static bool FAT32SmallBoot(const CFAT32Boot &br)
{
  return br.sects_per_clus==FAT32SectsPerClus(br.sects) &&
         br.sects_per_fat==FAT32SectsPerFat(br.sects,br.sects_per_clus) &&
         br.reserved_sects==32 && br.copies_of_fat==2 &&
         !br.sects_per_track && !br.num_heads && !br.hidden_sects &&
         !br.backup_boot_sect && br.file_system_info_sect==1 && br.root_clus==2 &&
         br.media_desc==0xF8 && br.log_drv_num==0x80 && br.ext_signature==0x29 &&
         !StrNCmpCpp(reinterpret_cast<const char *>(br.oem_name),"MSWIN4.1",8) &&
         !StrNCmpCpp(reinterpret_cast<const char *>(br.fat_name),"FAT32   ",8);
}

static bool FAT32InfoValid(const CFAT32FileInfoSect &fis)
{
  return fis.signature1==0x41615252 && fis.signature2==0x61417272 &&
         fis.signature3==0xAA550000;
}

bool FAT32Init(CDrv &dv)
{
  CFAT32Boot br;
  if (!adam_task || !dv.bd || dv.drv_offset<0 || dv.size<=0 ||
      uint64_t(dv.drv_offset)+dv.size>uint64_t(dv.bd->max_blk)+1 ||
      !BlkDevReadBytes(*dv.bd,reinterpret_cast<uint8_t *>(&br),
                       uint64_t(dv.drv_offset)*BLK_SIZE,sizeof(br)) ||
      br.signature!=0xAA55 || br.bytes_per_sect!=BLK_SIZE ||
      !br.sects_per_clus || br.sects_per_clus>128 ||
      (br.sects_per_clus & (br.sects_per_clus-1)) ||
      !br.reserved_sects || !br.sects_per_fat ||
      (br.copies_of_fat!=1 && br.copies_of_fat!=2) ||
      br.max_root_dir_entries || br.old_sects_per_fat || br.old_sects_in_drv ||
      br.version || !br.sects || br.sects>uint64_t(dv.size) ||
      ((br.flags & 0x80) && (br.flags & 15)))
    return false;
  uint64_t first=uint64_t(br.reserved_sects)+uint64_t(br.copies_of_fat)*br.sects_per_fat;
  if (first>=br.sects || first<2*uint64_t(br.sects_per_clus))
    return false;
  uint64_t clusters=(br.sects-first)/br.sects_per_clus;
  if ((clusters<65525 && !FAT32SmallBoot(br)) || clusters>=FAT32_RESERVED-2 ||
      (clusters+2)*4>uint64_t(br.sects_per_fat)*BLK_SIZE ||
      br.root_clus<2 || br.root_clus>=clusters+2)
    return false;
  CDrv mounted=dv;
  mounted.size=br.sects;
  mounted.fat1=dv.drv_offset+br.reserved_sects;
  mounted.fat2=mounted.fat1+(br.copies_of_fat==2?br.sects_per_fat:0);
  mounted.data_area=dv.drv_offset+first-2*br.sects_per_clus;
  mounted.spc=br.sects_per_clus;
  mounted.root_clus=br.root_clus;
  mounted.file_system_info_sect=0;
  mounted.fs_type=FSt_FAT32;

  CFAT32FileInfoSect info;
  if (br.file_system_info_sect!=0xFFFF) {
    if (!br.file_system_info_sect || br.file_system_info_sect>=br.reserved_sects)
      return false;
    mounted.file_system_info_sect=dv.drv_offset+br.file_system_info_sect;
    if (!BlkDevReadBytes(*dv.bd,reinterpret_cast<uint8_t *>(&info),
        uint64_t(mounted.file_system_info_sect)*BLK_SIZE,sizeof(info)) ||
        !FAT32InfoValid(info))
      return false;
  }
  uint32_t next;
  if (!BlkDevReadBytes(*dv.bd,reinterpret_cast<uint8_t *>(&next),
                       uint64_t(mounted.fat1)*BLK_SIZE+uint64_t(mounted.root_clus)*4,4))
    return false;
  next&=0x0FFFFFFF;
  if (next<FAT32_EOC && !FAT32ValidClus(mounted,next))
    return false;

  if (!mounted.file_system_info_sect)
    mounted.fis=nullptr;
  else if (!mounted.fis) {
    mounted.fis=reinterpret_cast<CFAT32FileInfoSect *>(
        MAlloc(sizeof(info),adam_task->data_heap));
    if (!mounted.fis)
      return false;
  }
  if (!DrvFATCacheInit(mounted)) {
    if (mounted.fis && mounted.fis!=dv.fis)
      Free(mounted.fis);
    return false;
  }
  if (mounted.fis)
    *mounted.fis=info;
  else if (dv.fis)
    Free(dv.fis);
  dv=mounted;
  DrvFATCachePublish(dv);
  return true;
}

bool FAT32Fmt(CDrv &dv, bool quick)
{
  if (!dv.bd || dv.bd->type!=BDT_ATA || (dv.bd->flags&BDF_READ_ONLY) ||
      (dv.fs_type!=FSt_FAT32 && dv.fs_type!=FSt_UNKNOWN && dv.fs_type!=FSt_REDSEA) ||
      dv.drv_offset<=0 || dv.size<=0 || uint64_t(dv.size)>UINT32_MAX)
    return false;
  CDiskLock lock(dv);
  uint64_t partition_size;
  if ((dv.fat_blk_dirty&1) || !DrvFreeListValid(dv) ||
      !DrvTypeSet(dv,MBR_PT_FAT32a,false,&partition_size))
    return false;
  CFAT32Boot br{};
  CFAT32FileInfoSect fis{};
  br.jump_and_nop[0]=0xEB;
  br.jump_and_nop[1]=offsetof(CFAT32Boot,code)-2;
  br.jump_and_nop[2]=0x90;
  MemCpy(br.oem_name,"MSWIN4.1",8);
  br.bytes_per_sect=BLK_SIZE;
  br.reserved_sects=32;
  br.copies_of_fat=2;
  br.media_desc=0xF8;
  br.sects=dv.fs_type==FSt_FAT32?partition_size:dv.size;
  br.sects_per_clus=FAT32SectsPerClus(br.sects);
  br.sects_per_fat=FAT32SectsPerFat(br.sects,br.sects_per_clus);
  br.root_clus=2;
  br.file_system_info_sect=1;
  br.log_drv_num=0x80;
  br.ext_signature=0x29;
  MemCpy(br.vol_name,"NO NAME    ",11);
  MemCpy(br.fat_name,"FAT32   ",8);
  br.signature=0xAA55;
  uint64_t first=br.reserved_sects+2*uint64_t(br.sects_per_fat);
  uint64_t clear=first+4*br.sects_per_clus;
  if (clear>br.sects || (br.sects-first)/br.sects_per_clus>=FAT32_RESERVED-2)
    return false;
  uint64_t start=uint64_t(dv.drv_offset)*BLK_SIZE;
  if (!DrvFATWriteAllowed(dv.bd,start,(quick?clear:br.sects)*BLK_SIZE))
    return false;
  br.serial_num=RandU32Cpp();
  fis.signature1=0x41615252;
  fis.signature2=0x61417272;
  fis.free_clus=UINT32_MAX;
  fis.most_recently_alloced=2;
  fis.signature3=0xAA550000;

  // The pinned formatter allocates reserved cluster 1, then root cluster 2.
  // Its FAT entry zero remains zero; keep that on-disk convention.
  uint32_t fat[BLK_SIZE/4]{};
  fat[1]=fat[2]=0x0FFFFFFF;
  DrvResidentClear(dv);
  DrvFATCacheReset(dv);
  if (dv.fis)
    DrvFATInfoDrop(dv);
  dv.fs_type=FSt_UNKNOWN;
  dv.size=br.sects;
  if (!BlkWriteZero(dv,dv.drv_offset,quick?clear:br.sects) ||
      !BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(&fis),start+BLK_SIZE,sizeof(fis)) ||
      !BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(fat),
                        start+uint64_t(br.reserved_sects)*BLK_SIZE,sizeof(fat)) ||
      !BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(fat),
                        start+uint64_t(br.reserved_sects+br.sects_per_fat)*BLK_SIZE,sizeof(fat)) ||
      !BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(&br),start,sizeof(br)) ||
      !DrvTypeSet(dv,MBR_PT_FAT32a,true))
    return false;
  return FAT32Init(dv);
}

// A stream holds the drive lock while it checks these links. Keep one
// FAT sector for this walk only, so a later write can change the chain.
struct CFAT32StreamLinks
{
  uint64_t sector = UINT64_MAX;
  uint32_t table[BLK_SIZE / sizeof(uint32_t)];
};

static bool FAT32StreamNext(const CDrv &dv, CFAT32StreamLinks &links,
                            uint32_t c, uint64_t limit, uint32_t &next)
{
  constexpr uint32_t count = BLK_SIZE / sizeof(uint32_t);
  const auto sector = c / count;
  if (links.sector != sector) {
    if (!DrvFATRead(dv, sector, links.table, 0, sizeof(links.table)))
      return false;
    links.sector = sector;
  }
  next = links.table[c % count] & 0x0FFFFFFF;
  return next >= FAT32_EOC || (next >= 2 && next < limit);
}

template<bool stream=false>
static bool FAT32ChainLength(const CDrv &dv,uint64_t c,uint64_t &count,
                             uint32_t *tail=nullptr,uint64_t parent=0,
                             bool contiguous=false)
{
  count=0;
  const auto limit=FAT32ClusLimit(dv);
  if (c<2 || c>=limit)
    return false;
  CFAT32StreamLinks links;
  uint32_t checkpoint=c;
  uint64_t span=1,steps=0;
  // Check for cycles without alternating between two FAT sectors.
  while (count<limit-2) {
    count++;
    uint32_t next;
    if constexpr (stream) {
      if (c == parent || c == uint64_t(dv.root_clus) ||
          !FAT32StreamNext(dv, links, c, limit, next))
        return false;
    } else if (!FAT32Next(dv,c,next))
      return false;
    if (next>=FAT32_EOC) {
      if (tail)
        *tail=c;
      return true;
    }
    if (next==checkpoint)
      return false;
    if constexpr (stream)
      if (contiguous && next!=c+1)
        return false;
    if (++steps==span) {
      checkpoint=next;
      span*=2;
      steps=0;
    }
    c=next;
  }
  return false;
}

static bool FAT32ChainTail(const CDrv &dv,uint64_t c,uint32_t &tail,
                            uint64_t &count)
{
  tail=0;
  count=0;
  if (!c || (c>=FAT32_EOC && c<=0x0FFFFFFF))
    return true;
  return FAT32ChainLength(dv,c,count,&tail);
}

static bool FAT32Writable(const CDrv &dv)
{
  return dv.fs_type==FSt_FAT32 && WritableFS(dv) && !(dv.fat_blk_dirty&1);
}

static uint64_t FAT32ClusPos(const CDrv &dv,uint32_t c)
{
  return (uint64_t(dv.data_area)+uint64_t(c)*dv.spc)*BLK_SIZE;
}

// Update both FAT copies, retaining the reserved high four bits of each.
// The caller holds the drive lock. Preserve each mirror's reserved bits and
// write immediately; the raw-write hook keeps the cached sector coherent.
static bool FAT32SetLink(CDrv &dv,uint32_t c,uint32_t next)
{
  if ((dv.fat_blk_dirty&1) || !FAT32ValidClus(dv,c) || next>0x0FFFFFFF ||
      (next && next<FAT32_EOC && !FAT32ValidClus(dv,next)))
    return false;
  uint64_t p1=uint64_t(dv.fat1)*BLK_SIZE+c*4,p2=uint64_t(dv.fat2)*BLK_SIZE+c*4;
  uint32_t old1,old2;
  if (!DrvFATRead(dv,c/(BLK_SIZE/4),&old1,(c%(BLK_SIZE/4))*4,4))
    return false;
  old2=old1;
  if (p1!=p2 && !DrvReadBytes(dv,reinterpret_cast<uint8_t *>(&old2),p2,4))
    return false;
  uint32_t value1=(old1&0xF0000000)|next,value2=(old2&0xF0000000)|next;
  if (!BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(&value1),p1,4))
    return false;
  if (p1!=p2 && !BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(&value2),p2,4)) {
    BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(&old1),p1,4);
    return false;
  }
  return true;
}

bool FAT32FreeOrphan(CDrv &dv,uint32_t c,uint32_t expected)
{
  CDiskLock lock(dv);
  uint32_t link=expected&0x0FFFFFFF,raw;
  return FAT32Writable(dv) && FAT32ValidClus(dv,c) && c!=dv.root_clus &&
         link && (link<FAT32_RESERVED || link>=FAT32_EOC) &&
         DrvFATRead(dv,c/(BLK_SIZE/4),&raw,(c%(BLK_SIZE/4))*4,4) &&
         raw==expected && FAT32SetLink(dv,c,0);
}

// Commit the links that share a FAT sector while the drive is locked.
static uint64_t FAT32SetLinkBatch(CDrv &dv, const uint32_t *chain,
                                  uint64_t first, uint64_t count, bool clear)
{
  constexpr auto slots = BLK_SIZE / sizeof(uint32_t);
  auto block = chain[first] / slots;
  auto end = first + 1;
  while (end < count && chain[end] / slots == block)
    end++;
  if (end == first + 1) {
    auto link = clear ? 0 : end < count ? chain[end] : 0x0FFFFFFF;
    return FAT32SetLink(dv, chain[first], link) ? end : first;
  }

  uint64_t p1 = (uint64_t(dv.fat1) + block) * BLK_SIZE,
           p2 = (uint64_t(dv.fat2) + block) * BLK_SIZE;
  uint32_t old[slots], primary[slots], mirror[slots];
  if (!DrvFATRead(dv, block, old, 0, BLK_SIZE) ||
      (p1 != p2 &&
       !DrvReadBytes(dv, reinterpret_cast<uint8_t *>(mirror), p2, BLK_SIZE)))
    return first;
  MemCpy(primary, old, BLK_SIZE);
  for (auto i = first; i < end; i++) {
    auto slot = chain[i] % slots;
    auto link = clear ? 0 : i + 1 < count ? chain[i + 1] : 0x0FFFFFFF;
    primary[slot] = (primary[slot] & 0xF0000000) | link;
    if (p1 != p2)
      mirror[slot] = (mirror[slot] & 0xF0000000) | link;
  }
  if (!BlkDevWriteBytes(*dv.bd, reinterpret_cast<const uint8_t *>(primary), p1,
                        BLK_SIZE))
    return first;
  if (p1 != p2 &&
      !BlkDevWriteBytes(*dv.bd, reinterpret_cast<const uint8_t *>(mirror), p2,
                        BLK_SIZE)) {
    BlkDevWriteBytes(*dv.bd, reinterpret_cast<const uint8_t *>(old), p1,
                     BLK_SIZE);
    return first;
  }
  return end;
}

static bool FAT32InfoWrite(CDrv &dv,uint32_t recent)
{
  if (!dv.fis)
    return true;
  auto fis=*dv.fis;
  fis.free_clus=UINT32_MAX;
  fis.most_recently_alloced=recent;
  const auto pos=uint64_t(dv.file_system_info_sect)*BLK_SIZE;
  if (!BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(&fis),
                        pos,sizeof(fis),&dv)) {
    BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(dv.fis),pos,sizeof(fis));
    return false;
  }
  dv.fis->free_clus=fis.free_clus;
  dv.fis->most_recently_alloced=fis.most_recently_alloced;
  return true;
}

// Scan once, then link the selected free clusters. This avoids publishing a
// partially allocated chain on an out-of-space failure.
static uint32_t FAT32AllocClus(CDrv &dv,uint32_t tail,uint64_t count,bool contiguous)
{
  if (dv.fat_blk_dirty&1) return 0;
  uint64_t limit=FAT32ClusLimit(dv);
  if (limit<=2)
    return 0;
  if (!contiguous)
    limit--;
  if (!count || count>limit-2 || count>SIZE_MAX/sizeof(uint32_t) ||
      (contiguous && tail))
    return 0;
  uint32_t old_tail=0;
  if (tail && (!FAT32Next(dv,tail,old_tail) || old_tail<FAT32_EOC))
    return 0;
  if (!contiguous && dv.file_system_info_sect &&
      (!DrvFATInfoRefresh(dv) || !FAT32InfoValid(*dv.fis)))
    return 0;
  auto *chosen=reinterpret_cast<uint32_t *>(MAlloc(count*sizeof(uint32_t),CurrentTask()->data_heap));
  if (!chosen)
    return 0;
  uint32_t c=2,table[BLK_SIZE/4];
  if (!contiguous && dv.fis && FAT32ValidClus(dv,dv.fis->most_recently_alloced))
    c=dv.fis->most_recently_alloced+1;
  uint64_t found=0,cached=UINT64_MAX;
  for (uint64_t i=0;i<limit-2 && found<count;i++,c++) {
    if (c>=limit) {
      if (contiguous)
        break;
      c=2;
    }
    uint64_t block=c/(BLK_SIZE/4);
    if (block!=cached) {
      if (!DrvFATRead(dv,block,table,0,BLK_SIZE))
        break;
      cached=block;
    }
    if (c!=dv.root_clus && !(table[c%(BLK_SIZE/4)]&0x0FFFFFFF))
      chosen[found++]=c;
    else if (contiguous)
      found=0;
  }
  uint64_t linked=0;
  if (found==count) {
    while (linked<count) {
      auto next=FAT32SetLinkBatch(dv,chosen,linked,count,false);
      if (next==linked)
        break;
      linked=next;
    }
  }
  bool okay=linked==count;
  bool attached=false;
  if (okay && tail) {
    attached=FAT32SetLink(dv,tail,chosen[0]);
    okay=attached;
  }
  if (okay && !contiguous && dv.file_system_info_sect)
    okay=FAT32InfoWrite(dv,chosen[count-1]);
  uint32_t first=okay?chosen[0]:0;
  if (!okay && (!attached || FAT32SetLink(dv,tail,old_tail)))
    while (linked)
      FAT32SetLink(dv,chosen[--linked],0);
  Free(chosen);
  return first;
}

static bool FAT32FreeClus(CDrv &dv,uint32_t c)
{
  if (dv.fat_blk_dirty&1) return false;
  if (!c || c>=FAT32_EOC)
    return true;
  uint64_t count,root_count;
  uint32_t tail,root_tail;
  if (!FAT32ChainTail(dv,c,tail,count) ||
      !FAT32ChainTail(dv,dv.root_clus,root_tail,root_count) ||
      !root_tail || tail==root_tail)
    return false;
  // Validate the entire chain before changing either FAT.
  if (count>=SIZE_MAX/sizeof(uint32_t))
    return false;
  auto *chain=reinterpret_cast<uint32_t *>(MAlloc((count+1)*sizeof(uint32_t),
                                                  CurrentTask()->data_heap));
  if (!chain)
    return false;
  chain[0]=c;
  for (uint64_t i=0;i<count;i++)
    if (chain[i]==dv.root_clus || !FAT32Next(dv,chain[i],chain[i+1])) {
      Free(chain);
      return false;
    }
  uint64_t freed=0;
  while (freed<count) {
    auto next=FAT32SetLinkBatch(dv,chain,freed,count,true);
    if (next==freed)
      break;
    freed=next;
  }
  bool okay=freed==count;
  if (!okay) {
    while (freed) {
      freed--;
      FAT32SetLink(dv,chain[freed],chain[freed+1]);
    }
  }
  Free(chain);
  return okay;
}

extern "C" int64_t FAT32AllocClusCpp(CDrv *dv,int64_t c,int64_t cnt)
{
  if (cnt<=0)
    return 0x0FFFFFFF;
  DrvChkCpp(dv,true);
  if (!FAT32Writable(*dv) ||
      (0<c && c<FAT32_EOC && !FAT32ValidClus(*dv,c)))
    RaiseHolyC(0x767244); // Drv
  uint32_t first;
  {
    CDiskLock lock(*dv);
    first=FAT32AllocClus(*dv,0<c && c<FAT32_EOC ? c : 0,cnt,false);
  }
  if (!first)
    RaiseHolyC(0x767244);
  return first;
}

extern "C" int64_t FAT32AllocContiguousClusCpp(CDrv *dv,int64_t cnt)
{
  if (cnt<=0)
    return 0x0FFFFFFF;
  DrvChkCpp(dv,true);
  if (!FAT32Writable(*dv))
    RaiseHolyC(0x767244);
  uint32_t first;
  {
    CDiskLock lock(*dv);
    first=FAT32AllocClus(*dv,0,cnt,true);
  }
  if (!first)
    RaiseHolyC(0x767244);
  return first;
}

extern "C" void FAT32FreeClusCpp(CDrv *dv,int64_t c)
{
  DrvChkCpp(dv,true);
  if (!(0<c && c<FAT32_EOC))
    return;
  if (dv->fs_type!=FSt_FAT32) {
    PrintErrCpp("Not FAT32 Drv\n",0,nullptr,nullptr);
    return;
  }
  if (!FAT32Writable(*dv) || !FAT32ValidClus(*dv,c))
    RaiseHolyC(0x767244);
  bool okay;
  {
    CDiskLock lock(*dv);
    uint32_t next;
    okay=c!=dv->root_clus && FAT32Link(*dv,c,next) &&
         (!next || FAT32FreeClus(*dv,c));
  }
  if (!okay)
    RaiseHolyC(0x767244);
}

// Extend a transfer only over verified, physically consecutive FAT links.
[[gnu::noinline]] static size_t FAT32ChainRun(const CDrv &dv,uint32_t &last,
                                             size_t pos,size_t limit)
{
  const size_t clus_size=uint64_t(dv.spc)*BLK_SIZE;
  size_t n=clus_size-pos;
  if (n>limit) n=limit;
  while (n<limit && n+clus_size<=128*BLK_SIZE) {
    uint32_t next;
    if (!FAT32Next(dv,last,next)) return 0;
    if (next!=last+1) break;
    last=next;
    const size_t more=limit-n;
    n+=more<clus_size?more:clus_size;
  }
  return n;
}

static bool FAT32WriteChain(CDrv &dv,uint32_t c,uint64_t pos,const uint8_t *buf,size_t bytes)
{
  if (!bytes)
    return true;
  uint64_t count,clus_size=uint64_t(dv.spc)*BLK_SIZE;
  if (!FAT32ChainLength(dv,c,count) || pos>count*clus_size || bytes>count*clus_size-pos)
    return false;
  for (uint64_t skip=pos/clus_size;skip;skip--)
    if (!FAT32Next(dv,c,c))
      return false;
  pos%=clus_size;
  uint8_t zero[BLK_SIZE]{};
  size_t written=0;
  while (bytes) {
    size_t limit=bytes;
    if (!buf) {
      const auto offset=pos%BLK_SIZE;
      if (offset && limit>BLK_SIZE-offset)
        limit=BLK_SIZE-offset;
      if (!offset && limit>=BLK_SIZE)
        limit-=limit%BLK_SIZE;
    }
    uint32_t last=c;
    const size_t n=FAT32ChainRun(dv,last,pos,limit);
    if (!n) return false;
    auto dest=FAT32ClusPos(dv,c)+pos;
    bool okay=!buf && n>sizeof(zero) ?
        BlkWriteZero(dv,dest/BLK_SIZE,n/BLK_SIZE) :
        BlkDevWriteBytes(*dv.bd,buf?buf:zero,dest,n);
    if (!okay)
      return false;
    if (buf)
      buf+=n;
    bytes-=n;
    c=last;
    pos=(pos+n)%clus_size;
    if (!pos && bytes && !FAT32Next(dv,c,c))
      return false;
    // Yield between PIO transfers with the filesystem lock still held.
    written+=n;
    if (bytes && written>=128*BLK_SIZE) {
      written=0;
      _YIELD();
    }
  }
  return true;
}

static bool FAT32ReadChain(const CDrv &dv,uint32_t c,uint64_t pos,
                            uint8_t *buf,size_t bytes)
{
  if (!bytes)
    return true;
  uint64_t count,clus_size=uint64_t(dv.spc)*BLK_SIZE;
  if (!FAT32ChainLength(dv,c,count) || pos>count*clus_size ||
      bytes>count*clus_size-pos)
    return false;
  for (uint64_t skip=pos/clus_size;skip;skip--)
    if (!FAT32Next(dv,c,c))
      return false;
  pos%=clus_size;
  while (bytes) {
    uint32_t last=c;
    const size_t n=FAT32ChainRun(dv,last,pos,bytes);
    if (!n || !DrvReadBytes(dv,buf,FAT32ClusPos(dv,c)+pos,n))
      return false;
    bytes-=n;
    buf+=n;
    c=last;
    pos=0;
    if (bytes && !FAT32Next(dv,c,c))
      return false;
  }
  return true;
}

static CDate Dos2CDate(uint16_t t,uint16_t d)
{
  CDateStruct ds{};
  ds.day_of_mon=d&31;
  ds.mon=(d>>5)&15;
  ds.year=(d>>9)+1980;
  ds.sec=(t&31)*2;
  ds.min=(t>>5)&63;
  ds.hour=t>>11;
  if (!ds.day_of_mon || !ds.mon || ds.mon>12 || ds.sec>59 || ds.min>59 || ds.hour>23)
    return {};
  return Struct2Date(ds);
}

static bool FATFromName(char *dst,const uint8_t *src)
{
  int i=0,j=7,k=0;
  while (j>=0 && src[j]==' ')
    j--;
  for (;i<=j;i++)
    dst[k++]=src[i];
  j=10;
  while (j>=8 && src[j]==' ')
    j--;
  if (*src!='.' && j>=8)
    dst[k++]='.';
  for (i=8;i<=j;i++)
    dst[k++]=src[i];
  dst[k]=0;
  return FileNameChk(dst);
}

static uint8_t FATNameXSum(const uint8_t *src)
{
  uint8_t res=0;
  for (int i=0;i<11;i++)
    res=(res>>1)+(res&1?0x80:0)+src[i];
  return res;
}

// Up to 255 UTF-16 code units occupy 20 VFAT slots. DirLongNameFill
// exposes only the low bytes from the first 13 and the next 12 positions.
constexpr unsigned FAT32_LONG_SLOTS=(255+12)/13;

struct CFATLongName
{
  char name[CDIR_FILENAME_LEN]{};
  uint8_t next=0,xsum=0;
  bool valid=false;
};

static void DirLongNameFill(CFATLongName &long_name,const CFAT32DirEntryLong &de)
{
  unsigned ord=de.ord&0x3F;
  if (de.ord&0x40) {
    long_name={};
    long_name.valid=ord>=1 && ord<=FAT32_LONG_SLOTS;
    long_name.next=ord;
    long_name.xsum=de.xsum;
  }
  if (!long_name.valid || !ord || ord!=long_name.next || de.type || de.zero ||
      de.xsum!=long_name.xsum || (de.ord&0x80)) {
    long_name={};
    return;
  }
  constexpr uint8_t offsets[]{1,3,5,7,9,14,16,18,20,22,24,28,30};
  auto *p=reinterpret_cast<const uint8_t *>(&de);
  const unsigned count=ord==1?13:ord==2?12:0;
  for (unsigned i=0;i<count;i++)
    if (!(long_name.name[(ord-1)*13+i]=p[offsets[i]]))
      break;
  long_name.next--;
}

static bool FAT32CDirFill(CRedSeaDirEntry &entry, const CFAT32DirEntry &de,
                          const CFATLongName &long_name, const CDrv &dv,
                          const char *name)
{
  entry = {};
  const bool use_long = long_name.valid && !long_name.next &&
                        long_name.name[0] && FileNameChk(long_name.name);
  if (!use_long && !FATFromName(entry.name, de.name))
    return false;
  // A lookup only needs the timestamp and cluster of the matching entry.
  if (name && StrCmpCpp(reinterpret_cast<const uint8_t *>(name),
                        reinterpret_cast<const uint8_t *>(
                            use_long ? long_name.name : entry.name)))
    return false;
  if (use_long)
    MemCpy(entry.name, long_name.name, sizeof(entry.name));
  entry.clus=(uint32_t(de.clus_hi)<<16 | de.clus_lo)&0x0FFFFFFF;
  entry.size=de.size;
  entry.attr=de.attr;
  entry.datetime=DateBits(Dos2CDate(de.WrtTime,de.WrtDate))-uint64_t(dv.fat32_local_time_offset);
  return true;
}

struct CFATDirPos
{
  uint64_t short_pos=0,long_pos[FAT32_LONG_SLOTS]{};
  uint8_t long_count=0;
  CFAT32DirEntry raw{};
};

// FAT32FileFind and FAT32FileRead use ClusRead and ClusBlkRead. A load
// selects the sector of the current cluster and returns its full U32 link.
// Stop at the last requested cluster, even when it has another link.
struct CFAT32ReadLinks
{
  uint64_t limit;
  uint32_t checkpoint, span = 1, steps = 0;

  bool Next(CDrv &dv, uint32_t c, uint32_t &next)
  {
    int64_t link = c;
    if (c < 2 || c >= limit || FAT32ClusNumNext(dv, link, 1))
      return false;
    if (link == int64_t(INVALID_CLUS)) {
      next = FAT32_EOC;
      return dv.cur_fat_blk[c % (BLK_SIZE / sizeof(uint32_t))] != 0;
    }
    if (link < 2 || uint64_t(link) >= limit || link == c || link == checkpoint)
      return false;
    next = link;
    if (++steps == span) {
      checkpoint = next;
      span *= 2;
      steps = 0;
    }
    return true;
  }
};

// Directory records may cross a sector or cluster boundary in a long name.
template <class Visit>
static bool FAT32Walk(const CDrv &dv, uint32_t clus, Visit visit,
                      uint64_t &dir_size, const char *name = nullptr,
                      uint64_t flags = 0, bool selected = false)
{
  CFAT32ReadLinks links{selected ? FAT32ClusLimit(dv) : 0, clus};
  uint64_t count;
  dir_size = 0;
  if (selected) {
    if (links.limit <= 2)
      return false;
    count = links.limit - 2;
  } else if (!FAT32ChainLength(dv, clus, count))
    return false;
  CFATLongName long_name;
  CFATDirPos pos;
  CFAT32DirEntry entries[BLK_SIZE/sizeof(CFAT32DirEntry)];
  for (uint64_t i=0;i<count;i++) {
    uint32_t next = 0;
    if (selected && !links.Next(const_cast<CDrv &>(dv), clus, next))
      return false;
    dir_size+=dv.spc*BLK_SIZE;
    for (int64_t sector=0;sector<dv.spc;sector++) {
      uint64_t base=FAT32ClusPos(dv,clus)+sector*BLK_SIZE;
      if (!DrvReadBytes(dv,reinterpret_cast<uint8_t *>(entries),base,BLK_SIZE))
        return false;
      for (const auto &de:entries) {
        uint64_t offset=base+(&de-entries)*sizeof(de);
        if (!de.name[0])
          return true;
        if (de.name[0]==0xE5) {
          long_name={};
          pos.long_count=0;
          continue;
        }
        if ((de.attr&0x3F)==0x0F) {
          CFAT32DirEntryLong ld;
          MemCpy(&ld,&de,sizeof(ld));
          if (ld.ord&0x40)
            pos.long_count=0;
          DirLongNameFill(long_name,ld);
          if (long_name.valid && pos.long_count<FAT32_LONG_SLOTS)
            pos.long_pos[pos.long_count++]=offset;
          else
            pos.long_count=0;
          continue;
        }
        if (!long_name.valid || long_name.next ||
            long_name.xsum != FATNameXSum(de.name)) {
          pos.long_count = 0;
          long_name.valid = false;
        }
        CRedSeaDirEntry entry;
        bool valid = !(de.attr & 8) &&
                     (!name || FileFindAttr(de.attr, flags)) &&
                     FAT32CDirFill(entry, de, long_name, dv, name);
        long_name={};
        if (valid) {
          pos.short_pos=offset;
          pos.raw=de;
          int res=visit(entry,pos);
          if (res)
            return res>0;
        }
        pos.long_count=0;
      }
    }
    if (selected) {
      if (next == FAT32_EOC)
        break;
      clus = next;
    } else if (i + 1 < count && !FAT32Next(dv, clus, clus))
      return false;
  }
  return true;
}

static bool FAT32FindPos(const CDrv &dv, uint32_t dir, const char *name,
                         CRedSeaDirEntry &entry, CFATDirPos *pos,
                         uint64_t flags, bool selected = false)
{
  uint64_t size;
  bool found = false;
  return FAT32Walk(
             dv, dir,
             [&](const CRedSeaDirEntry &de, const CFATDirPos &p) {
               entry = de;
               if (pos)
                 *pos = p;
               found = true;
               return 1;
             },
             size, name, flags, selected) &&
         found;
}

bool FAT32FileFind(const CDrv &dv, uint64_t dir, const char *name,
                   CRedSeaDirEntry &entry, uint64_t flags)
{
  entry = {};
  if (dv.fs_type != FSt_FAT32 || !FileNameChk(name))
    return false;
  CDiskLock lock(const_cast<CDrv &>(dv), CDiskLock::Mode::Ownership);
  if (!FAT32ValidClus(dv, dir))
    return false;
  return FAT32FindPos(dv, dir, name, entry, nullptr, flags,
                      dv.cur_fat_blk != nullptr);
}

static bool FAT32ReadWhole(CDrv &dv, uint32_t c, uint8_t *buf, size_t bytes)
{
  CDiskLock lock(dv);
  CFAT32ReadLinks links{FAT32ClusLimit(dv), c};
  const uint64_t cluster = uint64_t(dv.spc) * BLK_SIZE;
  if (links.limit <= 2 || bytes > (links.limit - 2) * cluster)
    return false;
  while (bytes) {
    uint32_t first = c;
    size_t n = 0;
    do {
      uint32_t next;
      if (!links.Next(dv, c, next))
        return false;
      n += bytes - n < cluster ? bytes - n : cluster;
      const bool adjacent = next == c + 1;
      c = next;
      if (!adjacent)
        break;
    } while (n < bytes && n + cluster <= 128 * BLK_SIZE);
    if (!DrvReadBytes(dv, buf, FAT32ClusPos(dv, first), n))
      return false;
    buf += n;
    bytes -= n;
  }
  return true;
}

bool FAT32FileRead(const CDrv &dv, const CRedSeaDirEntry &entry, uint64_t pos,
                   uint8_t *buf, size_t bytes, bool whole)
{
  if (dv.fs_type != FSt_FAT32 || (entry.attr & RS_ATTR_DIR) ||
      pos > entry.size || bytes > entry.size - pos)
    return false;
  if (whole && !pos && dv.cur_fat_blk)
    return FAT32ReadWhole(const_cast<CDrv &>(dv), entry.clus, buf, bytes);
  return FAT32ReadChain(dv, entry.clus, pos, buf, bytes);
}

extern "C" uint64_t FAT32FileFindCpp(CDrv *dv, int64_t dir, const char *name,
                                     CDirEntry *res, uint64_t flags)
{
  return FsRawFileFind(dv, dir, name, res, flags, FSt_FAT32);
}

extern "C" uint8_t *FAT32FileReadCpp(CDrv *dv,const char *cur_dir,const char *name,
                                    size_t *size,uint64_t *attr)
{
  return FsRawFileRead(dv,cur_dir,name,size,attr,FSt_FAT32);
}

bool FAT32ReadBlocks(CFile &f,uint8_t *buf,uint64_t blk,uint64_t cnt)
{
  const auto &dv=*f.dv;
  return FAT32ReadChain(dv,f.de.clus,blk*BLK_SIZE,buf,cnt*BLK_SIZE);
}

static bool FAT32NameValid(const char *name)
{
  size_t len=StrLen(name);
  if (!len || len>25 || !FileNameChk(name) ||
      (name[0]=='.' && (len==1 || (len==2 && name[1]=='.'))))
    return false;
  for (size_t i=0;i<len;i++)
    if (uint8_t(name[i])>=127)
      return false;
  return true;
}

static uint8_t FATUpper(uint8_t c)
{
  return c>='a' && c<='z'?c-'a'+'A':c;
}

static void FATNameTo(uint8_t *dst,const char *src)
{
  for (unsigned i=0;i<11;i++) dst[i]=' ';
  if (src[0]=='.' && (!src[1] || (src[1]=='.' && !src[2]))) {
    dst[0]='.';
    if (src[1]) dst[1]='.';
    return;
  }
  unsigned i=0;
  while (i<8 && *src && *src!='.')
    dst[i++]=FATUpper(*src++);
  i=8;
  while (*src && i<11) {
    if (*src!='.') dst[i++]=FATUpper(*src);
    src++;
  }
}

static bool FATAliasFree(const CDrv &dv,uint32_t dir,const uint8_t *alias)
{
  uint64_t size;
  return FAT32Walk(dv,dir,[&](const CRedSeaDirEntry &,const CFATDirPos &p) {
    for (unsigned i=0;i<11;i++)
      if (alias[i]!=p.raw.name[i]) return 0;
    return -1;
  },size);
}

static void CDate2Dos(CFAT32DirEntry &de,uint64_t date,const CDrv &dv)
{
  CDateStruct ds{};
  Date2Struct(ds,DateFromBits(date+uint64_t(dv.fat32_local_time_offset)));
  uint16_t year=ds.year<1980?0:ds.year>2107?127:ds.year-1980;
  de.WrtDate=(year<<9)|(ds.mon<<5)|ds.day_of_mon;
  de.WrtTime=(ds.hour<<11)|(ds.min<<5)|(ds.sec>>1);
}

static void FAT32DirFields(CFAT32DirEntry &de,const CRedSeaDirEntry &entry,const CDrv &dv)
{
  de.attr=entry.attr;
  de.clus_lo=entry.clus;
  de.clus_hi=entry.clus>>16;
  de.size=entry.attr&RS_ATTR_DIR?0:entry.size;
  CDate2Dos(de,entry.datetime?entry.datetime:Now(),dv);
}

static unsigned FAT32DirFill(CFAT32DirEntry (&entries)[3],const CRedSeaDirEntry &entry,
                             const CDrv &dv,uint32_t dir,bool check_alias=true)
{
  CFAT32DirEntry de{};
  FATNameTo(de.name,entry.name);
  if (check_alias && !FATAliasFree(dv,dir,de.name)) {
    // The pinned writer can truncate different names to the same short alias.
    // Keep its first choice, but use a numbered alias rather than duplicate it.
    uint8_t base[11];
    MemCpy(base,de.name,11);
    bool found=false;
    for (unsigned n=1;n<1000;n++) {
      MemCpy(de.name,base,11);
      unsigned j=7,v=n;
      do { de.name[j--]='0'+v%10;v/=10; } while (v);
      de.name[j]='~';
      if (FATAliasFree(dv,dir,de.name)) { found=true;break; }
    }
    if (!found) return 0;
  }
  char short_name[CDIR_FILENAME_LEN];
  unsigned count=0;
  FATFromName(short_name,de.name);
  if (StrCmpCpp(reinterpret_cast<const uint8_t *>(short_name),
                reinterpret_cast<const uint8_t *>(entry.name))) {
    size_t len=StrLen(entry.name);
    unsigned names=(len+12)/13;
    constexpr uint8_t offsets[]{1,3,5,7,9,14,16,18,20,22,24,28,30};
    for (unsigned ord=names;ord;ord--) {
      CFAT32DirEntryLong ld{};
      ld.ord=ord|(ord==names?0x40:0);
      ld.attr=0x0F;
      ld.xsum=FATNameXSum(de.name);
      auto *p=reinterpret_cast<uint8_t *>(&ld);
      for (unsigned i=0;i<13;i++) {
        size_t j=(ord-1)*13+i;
        uint16_t ch=j<len?uint8_t(entry.name[j]):j==len?0:0xFFFF;
        p[offsets[i]]=ch;
        p[offsets[i]+1]=ch>>8;
      }
      MemCpy(&entries[count++],&ld,sizeof(ld));
    }
  }
  FAT32DirFields(de,entry,dv);
  entries[count++]=de;
  return count;
}

static uint32_t FAT32DirGrow(CDrv &dv,uint32_t tail)
{
  auto c=FAT32AllocClus(dv,0,1,false);
  if (!c) return 0;
  if (FAT32WriteChain(dv,c,0,nullptr,dv.spc*BLK_SIZE) && FAT32SetLink(dv,tail,c))
    return c;
  FAT32FreeClus(dv,c);
  return 0;
}

// A new long name fits within one sector, as in FAT32DirNew.HC. If the
// end marker must move to the next sector, publish the new sector first.
static bool FAT32DirNew(CDrv &dv,uint32_t dir,const CRedSeaDirEntry &entry)
{
  CFAT32DirEntry new_entries[3],sector[BLK_SIZE/sizeof(CFAT32DirEntry)];
  unsigned need=FAT32DirFill(new_entries,entry,dv,dir);
  constexpr unsigned slots=BLK_SIZE/sizeof(CFAT32DirEntry);
  uint64_t chain_count;
  if (!need || !FAT32ChainLength(dv,dir,chain_count)) return false;
  uint64_t pad_pos=0;
  CFAT32DirEntry pad[slots];
  bool after_end=false;
  uint32_t c=dir;
  for (uint64_t i=0;i<=chain_count;i++) {
    if (i==chain_count) {
      c=FAT32DirGrow(dv,c);
      if (!c) return false;
      after_end=true;
    }
    for (int64_t s=0;s<dv.spc;s++) {
      uint64_t pos=FAT32ClusPos(dv,c)+s*BLK_SIZE;
      if (after_end) MemSet(sector,0,sizeof(sector));
      else if (!DrvReadBytes(dv,reinterpret_cast<uint8_t *>(sector),pos,sizeof(sector)))
        return false;
      for (unsigned j=0;j<slots;) {
        if (sector[j].name[0]==0) {
          if (slots-j>need) {
            MemCpy(sector+j,new_entries,need*sizeof(CFAT32DirEntry));
            MemSet(sector+j+need,0,sizeof(CFAT32DirEntry));
            if (!BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(sector),pos,sizeof(sector)))
              return false;
            return !pad_pos || BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(pad),pad_pos,sizeof(pad));
          }
          MemCpy(pad,sector,sizeof(pad));
          for (unsigned k=j;k<slots;k++) pad[k].name[0]=0xE5;
          pad_pos=pos;
          after_end=true;
          break;
        }
        if (sector[j].name[0]==0xE5) {
          unsigned n=1;
          while (j+n<slots && sector[j+n].name[0]==0xE5) n++;
          if (n>=need) {
            MemCpy(sector+j,new_entries,need*sizeof(CFAT32DirEntry));
            return BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(sector),pos,sizeof(sector));
          }
          j+=n;
        } else j++;
      }
    }
    if (i+1<chain_count && !FAT32Next(dv,c,c)) return false;
  }
  return false;
}

static bool FAT32ChainSafe(const CDrv &dv,uint32_t c,uint32_t parent)
{
  if (!c || c>=FAT32_EOC) return true;
  uint32_t tail,parent_tail,root_tail;
  uint64_t count;
  return FAT32ChainTail(dv,c,tail,count) &&
         FAT32ChainTail(dv,parent,parent_tail,count) &&
         FAT32ChainTail(dv,dv.root_clus,root_tail,count) &&
         parent_tail && root_tail && tail!=parent_tail && tail!=root_tail;
}

static bool FAT32DirReplace(CDrv &dv,uint32_t dir,const CRedSeaDirEntry &entry,
                             bool free_old_chain)
{
  uint32_t root_tail,parent_tail,new_tail,old_tail=0;
  uint64_t count,dir_size;
  if (!FAT32ChainTail(dv,dv.root_clus,root_tail,count) || !root_tail ||
      !FAT32ChainTail(dv,dir,parent_tail,count) || !parent_tail ||
      (dir!=dv.root_clus && parent_tail==root_tail) ||
      !FAT32ChainTail(dv,entry.clus,new_tail,count) ||
      (new_tail && (new_tail==root_tail || new_tail==parent_tail)) ||
      ((entry.attr&RS_ATTR_DIR) ? !new_tail :
       entry.size>count*uint64_t(dv.spc)*BLK_SIZE))
    return false;
  CRedSeaDirEntry old{};
  CFATDirPos pos;
  bool exists=false;
  if (!FAT32Walk(dv,dir,[&](const CRedSeaDirEntry &de,const CFATDirPos &p) {
    if (StrCmpCpp(reinterpret_cast<const uint8_t *>(de.name),
                  reinterpret_cast<const uint8_t *>(entry.name)))
      return 0;
    if (exists)
      return -1;
    exists=true;
    old=de;
    pos=p;
    return 0;
  },dir_size))
    return false;
  if (exists &&
      (!FAT32ChainTail(dv,old.clus,old_tail,count) ||
       (old_tail && (old_tail==parent_tail || old_tail==root_tail ||
                     (old_tail==new_tail && old.clus!=entry.clus)))))
    return false;
  // A FAT chain has one successor per cluster. Sharing a tail means
  // sharing storage, even when the directory entries have different heads.
  if ((new_tail || (free_old_chain && old_tail)) &&
      !FAT32Walk(dv,dir,[&](const CRedSeaDirEntry &de,const CFATDirPos &p) {
        if ((exists && p.short_pos==pos.short_pos) ||
            (de.name[0]=='.' && (!de.name[1] ||
             (de.name[1]=='.' && !de.name[2]))))
          return 0;
        uint32_t tail;
        uint64_t n;
        if (!FAT32ChainTail(dv,de.clus,tail,n) ||
            (tail && (tail==new_tail || (free_old_chain && tail==old_tail))))
          return -1;
        return 0;
      },dir_size))
    return false;
  if (!exists)
    return FAT32DirNew(dv,dir,entry);
  if (free_old_chain && old_tail && old.clus!=entry.clus &&
      (old.attr&RS_ATTR_DIR)) {
    uint64_t child_size;
    if (!FAT32Walk(dv,old.clus,[&](const CRedSeaDirEntry &de,const CFATDirPos &) {
      return de.name[0]=='.' && (!de.name[1] ||
          (de.name[1]=='.' && !de.name[2])) ? 0 : -1;
    },child_size))
      return false;
  }
  CFAT32DirEntry raw{};
  MemCpy(raw.name,pos.raw.name,sizeof(raw.name));
  FAT32DirFields(raw,entry,dv);
  if (!BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(&raw),
                         pos.short_pos,sizeof(raw)))
    return false;
  if (free_old_chain && old_tail && old.clus!=entry.clus)
    return FAT32FreeClus(dv,old.clus);
  return true;
}

extern "C" uint64_t FAT32DirNewCpp(CDrv *dv,const char *cur_dir,
                                   CDirEntry *entry,uint8_t free_old_chain)
{
  DrvChkCpp(dv,true);
  if (!FAT32Writable(*dv) || !cur_dir || !entry)
    return false;
  size_t len=0;
  while (len<sizeof(entry->name) && entry->name[len])
    len++;
  if (len==sizeof(entry->name) || !FAT32NameValid(entry->name) ||
      entry->clus<0 || uint64_t(entry->clus)>0x0FFFFFFF ||
      (entry->attr&8) ||
      (!(entry->attr&RS_ATTR_DIR) &&
       (entry->size<0 || uint64_t(entry->size)>UINT32_MAX)))
    return false;
  if (!DateBits(entry->datetime))
    entry->datetime=DateFromBits(Now());
  CRedSeaDirEntry de{};
  MemCpy(de.name,entry->name,len+1);
  de.attr=entry->attr;
  de.clus=entry->clus;
  de.size=entry->attr&RS_ATTR_DIR ? 0 : entry->size;
  de.datetime=DateBits(entry->datetime);
  char *abs_dir=nullptr;
  if (*cur_dir!='/') {
    size_t n=StrLen(cur_dir);
    if (n>SIZE_MAX-2)
      return false;
    abs_dir=reinterpret_cast<char *>(MAlloc(n+2,CurrentTask()->data_heap));
    if (!abs_dir)
      return false;
    abs_dir[0]='/';
    MemCpy(abs_dir+1,cur_dir,n+1);
    cur_dir=abs_dir;
  }
  {
    CDiskLock lock(*dv);
    uint64_t dir;
    if (Name2DirClus(*dv,cur_dir,StrLen(cur_dir),dir))
      FAT32DirReplace(*dv,dir,de,free_old_chain);
  }
  Free(abs_dir);
  // The reference FAT32DirNew returns FALSE after writing the entry.
  return false;
}

static bool FAT32RemoveEntry(CDrv &dv,const CFATDirPos &pos)
{
  const uint8_t deleted=0xE5;
  if (!BlkDevWriteBytes(*dv.bd,&deleted,pos.short_pos,1)) return false;
  for (unsigned i=0;i<pos.long_count;i++)
    if (!BlkDevWriteBytes(*dv.bd,&deleted,pos.long_pos[i],1)) return false;
  return true;
}

static uint32_t FAT32MkDirAt(CDrv &dv,uint32_t dir,const char *name,int64_t entry_cnt)
{
  if (entry_cnt<0) entry_cnt=0;
  uint64_t clus_size=dv.spc*BLK_SIZE;
  if (uint64_t(entry_cnt)>uint64_t(dv.size)*BLK_SIZE/32-2) return 0;
  uint64_t count=((uint64_t(entry_cnt)+2)*32+clus_size-1)/clus_size;
  auto c=FAT32AllocClus(dv,0,count,false);
  if (!c) return 0;
  CRedSeaDirEntry de{};
  de.attr=RS_ATTR_DIR;
  de.datetime=Now();
  de.clus=c;
  CFAT32DirEntry dots[3],parent[3];
  de.name[0]='.';
  FAT32DirFill(dots,de,dv,c,false);
  de.name[1]='.';
  de.clus=dir;
  FAT32DirFill(parent,de,dv,c,false);
  dots[1]=parent[0];
  de.clus=c;
  MemCpy(de.name,name,StrLen(name)+1);
  if (FAT32WriteChain(dv,c,0,nullptr,count*clus_size) &&
      FAT32WriteChain(dv,c,0,reinterpret_cast<const uint8_t *>(dots),2*sizeof(dots[0])) &&
      FAT32DirNew(dv,dir,de))
    return c;
  FAT32FreeClus(dv,c);
  return 0;
}

static uint64_t FAT32Write(CDrv &dv,const char *path,const uint8_t *data,
                           size_t size,uint64_t date,uint16_t attr,bool directory,
                           int64_t entry_cnt=0)
{
  if (!FAT32Writable(dv) || !path || *path++!='/' || size>UINT32_MAX ||
      (size && !data) || (attr&RS_ATTR_DIR)) return 0;
  CDiskLock lock(dv);
  uint32_t dir=dv.root_clus;
  for (;;) {
    const char *part=path;
    while (*path && *path!='/') path++;
    size_t len=path-part;
    CRedSeaDirEntry entry{};
    if (!len || len>25) return 0;
    MemCpy(entry.name,part,len);
    if (!FAT32NameValid(entry.name)) return 0;
    CRedSeaDirEntry old{};
    CFATDirPos pos;
    bool exists=FAT32FindPos(dv,dir,entry.name,old,&pos,0);
    if (*path || directory) {
      if (exists) {
        if (!(old.attr&RS_ATTR_DIR)) return 0;
        dir=old.clus;
      } else {
        dir=FAT32MkDirAt(dv,dir,entry.name,*path?0:entry_cnt);
        if (!dir) return 0;
      }
      if (!*path) return dir;
      path++;
      continue;
    }
    // TempleOS treats the file's read-only bit as metadata, not as a write lock.
    if (exists && ((old.attr&RS_ATTR_DIR) || !FAT32ChainSafe(dv,old.clus,dir))) return 0;
    uint64_t clus_size=dv.spc*BLK_SIZE,count=(size+clus_size-1)/clus_size;
    uint32_t c=count?FAT32AllocClus(dv,0,count,attr&RS_ATTR_CONTIGUOUS):0x0FFFFFFF;
    if (!c) return 0;
    entry.clus=c;entry.size=size;entry.attr=attr;entry.datetime=date;
    bool okay=FAT32WriteChain(dv,c,0,data,size) &&
              FAT32WriteChain(dv,c,size,nullptr,count*clus_size-size);
    if (okay && exists) {
      FAT32DirFields(pos.raw,entry,dv);
      okay=BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(&pos.raw),pos.short_pos,sizeof(pos.raw));
    } else if (okay) okay=FAT32DirNew(dv,dir,entry);
    if (!okay) {
      FAT32FreeClus(dv,c);
      return 0;
    }
    if (exists && !FAT32FreeClus(dv,old.clus)) return 0;
    return c;
  }
}

uint64_t FAT32FileWrite(CDrv &dv,const char *path,const uint8_t *data,size_t size,
                         uint64_t date,uint16_t attr)
{
  return FAT32Write(dv,path,data,size,date,attr,false);
}

extern "C" uint64_t FAT32FileWriteCpp(CDrv *dv,const char *cur_dir,const char *name,
                                      const uint8_t *buf,int64_t size,uint64_t date,uint64_t attr)
{
  return FsRawFileWrite(dv,cur_dir,name,buf,size,date,attr,FSt_FAT32);
}

bool FAT32MkDir(CDrv &dv,const char *path,int64_t entry_cnt)
{
  return FAT32Write(dv,path,nullptr,0,Now(),0,true,entry_cnt);
}

static bool FAT32StreamDir(CDrv &dv,const char *path,uint64_t &dir,const char *&name)
{
  name=path;
  if (!path || *path!='/') return false;
  for (auto *p=path;*p;p++)
    if (*p=='/') name=p+1;
  return FAT32NameValid(name) && Name2DirClus(dv,path,name-path,dir);
}

bool FAT32StreamPrepare(CFile &f,const char *path,int64_t cnt)
{
  auto &dv=*f.dv;
  if (!FAT32Writable(dv) || cnt>int64_t(UINT32_MAX/BLK_SIZE)) return false;
  CDiskLock lock(dv);
  uint64_t dir;
  const char *name;
  if (!FAT32StreamDir(dv,path,dir,name)) return false;
  CRedSeaDirEntry old{},entry{};
  CFATDirPos pos;
  bool exists=FAT32FindPos(dv,dir,name,old,&pos,0);
  if (exists && ((old.attr&RS_ATTR_DIR) || !FAT32ChainSafe(dv,old.clus,dir)))
    return false;
  MemCpy(entry.name,name,StrLen(name)+1);
  if (cnt>0) {
    uint64_t count=(uint64_t(cnt)+dv.spc-1)/dv.spc;
    uint32_t c=FAT32AllocClus(dv,0,count,f.flags&FF_CONTIGUOUS);
    if (!c) return false;
    entry.clus=c;
    entry.size=uint64_t(cnt)*BLK_SIZE;
    entry.datetime=Now();
    bool okay=FAT32WriteChain(dv,c,0,nullptr,count*dv.spc*BLK_SIZE);
    if (okay && exists) {
      FAT32DirFields(pos.raw,entry,dv);
      okay=BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(&pos.raw),
                            pos.short_pos,sizeof(pos.raw));
    } else if (okay) okay=FAT32DirNew(dv,dir,entry);
    if (!okay) {
      FAT32FreeClus(dv,c);
      return false;
    }
  } else if (exists && !FAT32RemoveEntry(dv,pos)) return false;
  if (exists && !FAT32FreeClus(dv,old.clus)) return false;
  MemCpy(&f.de.attr,&entry,sizeof(entry));
  return true;
}

bool FAT32StreamCommit(CFile &f,const char *path)
{
  auto &dv=*f.dv;
  if (!FAT32Writable(dv) || f.de.size<0 || uint64_t(f.de.size)>UINT32_MAX ||
      (f.de.attr&(RS_ATTR_DIR|RS_ATTR_DELETED))) return false;
  CDiskLock lock(dv);
  uint64_t dir;
  const char *name;
  if (!FAT32StreamDir(dv,path,dir,name) ||
      StrCmpCpp(reinterpret_cast<const uint8_t *>(name),
                reinterpret_cast<const uint8_t *>(f.de.name)) ||
      !FAT32ChainSafe(dv,f.de.clus,dir)) return false;
  CRedSeaDirEntry entry,old{};
  MemCpy(&entry,&f.de.attr,sizeof(entry));
  uint64_t count=0;
  if (entry.size && (!FAT32ChainLength(dv,entry.clus,count) ||
                      entry.size>count*dv.spc*BLK_SIZE)) return false;
  CFATDirPos pos;
  bool exists=FAT32FindPos(dv,dir,name,old,&pos,0);
  if (f.flags&FF_NEW_FILE)
    return !exists && FAT32DirNew(dv,dir,entry);
  if (!exists || (old.attr&RS_ATTR_DIR) ||
      (old.clus!=entry.clus && (old.size || (old.clus && old.clus<FAT32_EOC))))
    return false;
  FAT32DirFields(pos.raw,entry,dv);
  return BlkDevWriteBytes(*dv.bd,reinterpret_cast<const uint8_t *>(&pos.raw),
                          pos.short_pos,sizeof(pos.raw));
}

// Validate the chain before accessing it. When extending, allocate and zero
// the entire new tail before attaching it to an existing file.
bool FAT32StreamEnsure(CFile &f,uint64_t blocks,bool grow)
{
  auto &dv=*f.dv;
  if (blocks>(uint64_t(UINT32_MAX)+!grow*(BLK_SIZE-1))/BLK_SIZE || f.de.clus<0 ||
      uint64_t(f.de.clus)>0x0FFFFFFF || f.de.size<0) return false;
  CDiskLock lock(dv);
  uint64_t parent=dv.root_clus;
  const char *name;
  if ((f.flags&FF_WRITE) && (!f.de.full_name ||
      !FAT32StreamDir(dv,f.de.full_name+2,parent,name))) return false;
  uint64_t need=(blocks+dv.spc-1)/dv.spc,count=0;
  uint32_t c=f.de.clus,tail=0;
  if (c && c<FAT32_EOC) {
    if (!FAT32ChainLength<true>(dv,c,count,&tail,parent,f.flags&FF_CONTIGUOUS))
      return false;
  } else if (f.de.size) return false;
  if (uint64_t(f.de.size)>count*dv.spc*BLK_SIZE) return false;
  if (need<=count) return true;
  if (!grow || (f.flags&FF_CONTIGUOUS) || !FAT32Writable(dv)) return false;
  c=FAT32AllocClus(dv,0,need-count,false);
  if (!c) return false;
  if (!FAT32WriteChain(dv,c,0,nullptr,(need-count)*dv.spc*BLK_SIZE) ||
      (tail && !FAT32SetLink(dv,tail,c))) {
    FAT32FreeClus(dv,c);
    return false;
  }
  if (!tail) f.de.clus=c;
  return true;
}

uint64_t FAT32StreamCluster(CFile &f, uint64_t index, int64_t &clus, bool read)
{
  constexpr uint64_t drv = 0x767244;
  auto &dv = *f.dv;
  const auto limit = FAT32ClusLimit(dv);
  if (index >= limit)
    return drv;
  clus = f.de.clus;
  if (f.file_clus_num >= 0 && uint64_t(f.file_clus_num) <= index) {
    index -= f.file_clus_num;
    clus = f.clus;
    if (read && clus == int64_t(INVALID_CLUS))
      return 0;
  }
  if (clus < 2 || uint64_t(clus) >= limit)
    return drv;
  if (!index)
    return 0;
  CDiskLock lock(dv);
  while (index--) {
    if (read) {
      if (auto error = FAT32ClusNumNext(dv, clus, 1))
        return error;
      // FSetClus records the attempted position before ClusBlkRead fails.
      if (clus == int64_t(INVALID_CLUS))
        return 0;
    } else {
      uint32_t next;
      if (!FAT32Next(dv, clus, next))
        return drv;
      clus = next;
    }
    if (clus < 2 || uint64_t(clus) >= limit)
      return drv;
  }
  return 0;
}

template <bool read>
static int64_t FAT32StreamRun(CDrv &dv, uint32_t first, int64_t blocks)
{
  const auto limit = FAT32ClusLimit(dv);
  if (first < 2 || first >= limit)
    return -1;
  CFAT32StreamLinks links;
  const int64_t spc = dv.spc, clusters = blocks / spc;
  int64_t run = 1;
  while (run < clusters && run * spc <= 128 && uint64_t(first + run) < limit) {
    if constexpr (read) {
      // Follow the selected copy, including a clean in-memory link.
      int64_t next = first + run - 1;
      if (FAT32ClusNumNext(dv, next, 1))
        break;
      if (next != first + run)
        break;
    } else {
      uint32_t next;
      if (!FAT32StreamNext(dv, links, first + run - 1, limit, next))
        return -1;
      if (next != first + run)
        break;
    }
    run++;
  }
  // The last cluster belongs in CFile's ordinary buffer.
  return (run - 1) * spc;
}

int64_t FAT32StreamReadRun(CDrv &dv,uint32_t first,uint8_t *buf,int64_t blocks)
{
  CDiskLock lock(dv);
  // A dirty sector can fail to flush. Let FSetClus expose the exact
  // cluster and bytes read before raising that error.
  if (dv.fat_blk_dirty & 1)
    return 0;
  const auto read = FAT32StreamRun<true>(dv, first, blocks);
  if (read<0 || (read && !DrvReadBytes(dv,buf,FAT32ClusPos(dv,first),read*BLK_SIZE)))
    return -1;
  return read;
}

int64_t FAT32StreamWriteRun(CDrv &dv,uint32_t first,const uint8_t *buf,int64_t blocks)
{
  CDiskLock lock(dv);
  if (!FAT32Writable(dv)) return -1;
  const auto written = FAT32StreamRun<false>(dv, first, blocks);
  if (written<0) return -1;
  if (written && !BlkDevWriteBytes(*dv.bd,buf,FAT32ClusPos(dv,first),written*BLK_SIZE))
    return -1;
  return written;
}

uint64_t FAT32ClusRead(CDrv &dv, int64_t &clus, uint8_t *buf, uint64_t blocks)
{
  CDiskLock lock(dv);
  if (!FAT32ValidClus(dv, clus) || blocks > uint64_t(dv.spc) ||
      !DrvReadBytes(dv, buf, FAT32ClusPos(dv, clus), blocks * BLK_SIZE))
    return 0x767244; // Drv
  // ClusBlkRead also selects the FAT sector for the last cluster read.
  return FAT32ClusNumNext(dv, clus, 1);
}

bool FAT32ClusWrite(CDrv &dv,uint32_t clus,const uint8_t *buf,uint64_t blocks)
{
  return FAT32Writable(dv) && FAT32ValidClus(dv,clus) && blocks<=uint64_t(dv.spc) &&
         BlkDevWriteBytes(*dv.bd,buf,FAT32ClusPos(dv,clus),blocks*BLK_SIZE);
}

bool FAT32WriteBlocks(CFile &f,const uint8_t *buf,uint64_t blk,uint64_t cnt)
{
  return FAT32Writable(*f.dv) && FAT32StreamEnsure(f,blk+cnt,false) &&
         FAT32WriteChain(*f.dv,f.de.clus,blk*BLK_SIZE,buf,cnt*BLK_SIZE);
}

extern "C" void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);

int64_t FAT32FilesDel(CDrv &dv,const char *cur_dir,const char *mask,uint64_t flags,
                      bool del_dir,bool print_msg)
{
  if (!FAT32Writable(dv)) return 0;
  CDiskLock lock(dv);
  uint64_t dir,size;
  if (!Name2DirClus(dv,cur_dir,StrLen(cur_dir),dir)) return 0;
  int64_t res=0;
  FAT32Walk(dv,dir,[&](const CRedSeaDirEntry &de,const CFATDirPos &pos) {
    bool is_dir=de.attr&RS_ATTR_DIR;
    if (de.name[0]=='.' || (!del_dir && is_dir) ||
        !FilesFindMatch(de.name,mask,flags) || !FAT32ChainSafe(dv,de.clus,dir)) return 0;
    if (is_dir) {
      // Refuse nonempty directories; recursive deletion visits children first.
      uint64_t child_size;
      if (!FAT32Walk(dv,de.clus,[&](const CRedSeaDirEntry &child,const CFATDirPos &) {
        return child.name[0]=='.' && (!child.name[1] ||
          (child.name[1]=='.' && !child.name[2]))?0:-1;
      },child_size)) return 0;
    }
    if (!FAT32RemoveEntry(dv,pos) || !FAT32FreeClus(dv,de.clus)) return -1;
    if (!is_dir) res++;
    if (print_msg) {
      uint64_t arg=reinterpret_cast<uintptr_t>(de.name);
      PrintCpp("Del %s\n",1,&arg);
    }
    return 0;
  },size);
  return res;
}

bool FAT32FilesFind(CDrv &dv,CDiskLock &lock,uint64_t clus,const char *directory,const char *mask,
                    uint64_t flags,CDirEntry *parent,CDirEntry *&res,uint64_t &dir_size)
{
  if (!FAT32ValidClus(dv,clus))
    return false;
  return FAT32Walk(dv,clus,[&](const CRedSeaDirEntry &de,const CFATDirPos &) {
    bool dir=de.attr&RS_ATTR_DIR,recurse=dir && (flags&FUF_RECURSE);
    if ((recurse && de.name[0]=='.') || (!dir && (flags&FUF_JUST_DIRS)))
      return 0;
    auto *name=DirEntryFullName(directory,de.name);
    if (!name)
      return -1;
    if (!recurse && !FilesFindMatch(name,mask,flags)) {
      Free(name);
      return 0;
    }
    auto *entry=reinterpret_cast<CDirEntry *>(CAlloc(sizeof(CDirEntry),CurrentTask()->data_heap));
    if (!entry) {
      Free(name);
      return -1;
    }
    MemCpy(&entry->attr,&de,sizeof(de));
    entry->full_name=name;
    entry->parent=parent;
    entry->next=res;
    res=entry;
    if (recurse) {
      bool valid=de.clus!=clus && de.clus!=uint64_t(dv.root_clus);
      unsigned depth=0;
      for (auto *p=parent;valid && p;p=p->parent)
        valid=uint64_t(p->clus)!=de.clus && ++depth<64;
      uint64_t size=entry->size;
      if (!valid || !lock.WithoutOwnership([&] {
        return FilesFindReadDir(dv,name,mask,flags,entry,entry->sub,size);
      }))
        return -1;
      entry->size=size;
    }
    return 0;
  },dir_size);
}
