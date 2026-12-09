#include "DskISORedSea.hpp"
#include "../../../Kernel/KernelB.hpp"

extern "C" const uint8_t BDVD_START[];
extern "C" void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);

namespace {

constexpr size_t dvd_spc=DVD_BLK_SIZE/BLK_SIZE, dvd_buf_size=16*DVD_BLK_SIZE;
constexpr size_t iso_root_record=156;

struct CCDVDUserData
{
  uint32_t loc;
  uint32_t dir_blks[2];
  uint16_t path_entry_num;
};

struct CISO1DirEntry
{
  uint8_t len,ext_attr_len,loc[8],size[8],date[7],flags,interleave,gap;
  uint8_t vol_seq_num[4],name_len;
};

struct CISO1PathEntry
{
  uint8_t name_len,ext_attr_len,loc[4],parent[2];
};

static_assert(sizeof(CISO1DirEntry)==33 && offsetof(CISO1DirEntry,name_len)==32);
static_assert(sizeof(CISO1PathEntry)==8 && offsetof(CISO1PathEntry,parent)==6);

struct CISO1Layout
{
  uint64_t cur_blk;
  size_t dir_count=1,path_size[2]{10,10};
  const char *filename,*stage2_filename;
  const CDirEntry *stage2=nullptr;
  const CDrv *target_drv,*stage2_drv;
};

static void DVDPut(uint8_t *dst,uint32_t value,size_t bytes,bool big=false)
{
  for (size_t i=0;i<bytes;i++) {
    dst[big?bytes-i-1:i]=uint8_t(value);
    value>>=8;
  }
}

static void DVDPutBoth(uint8_t *dst,uint32_t value,size_t bytes)
{
  DVDPut(dst,value,bytes);
  DVDPut(dst+bytes,value,bytes,true);
}

static size_t DVDTabRecordSize(size_t name_len)
{
  return sizeof(CISO1PathEntry)+name_len+(name_len&1);
}

static size_t DVDDirRecordSize(size_t name_len)
{
  return sizeof(CISO1DirEntry)+name_len+!(name_len&1);
}

static size_t DVDDirRecordStart(size_t offset,size_t len)
{
  const auto used=offset%DVD_BLK_SIZE;
  return used+len>DVD_BLK_SIZE?offset+DVD_BLK_SIZE-used:offset;
}

static uint64_t DVDBlks(uint64_t size)
{
  return (size+DVD_BLK_SIZE-1)/DVD_BLK_SIZE;
}

static CCDVDUserData &DVDUserData(const CDirEntry &de)
{
  return *reinterpret_cast<CCDVDUserData *>(de.user_data);
}

static bool DVDPathEqual(const CDirEntry &de,const char *path,const CDrv *dv)
{
  if (!path || !dv || PathDrive(*CurrentTask(),de.full_name[0])!=dv)
    return false;
  if (dv->fs_type==FSt_FAT32)
    return !StrICmpCpp(de.full_name+2,path+2);
  return !StrCmpCpp(reinterpret_cast<const uint8_t *>(de.full_name+2),
                   reinterpret_cast<const uint8_t *>(path+2));
}

// Assign files and child directories before the two versions of their parent.
static bool DVDFileCreate2(CDirEntry &dir,CISO1Layout &layout,unsigned depth)
{
  if (depth>127)
    return false;
  size_t dir_size[2]{2*DVDDirRecordSize(1),2*DVDDirRecordSize(1)};
  for (auto *de=dir.sub;de;de=de->next) {
    size_t len=StrLen(de->name);
    if (!len || DVDDirRecordSize(len*2)>UINT8_MAX ||
        DVDPathEqual(*de,layout.filename,layout.target_drv))
      return false;
    auto *data=reinterpret_cast<CCDVDUserData *>(
        CAlloc(sizeof(CCDVDUserData),CurrentTask()->data_heap));
    if (!data)
      return false;
    de->user_data=reinterpret_cast<intptr_t>(data);
    de->parent=&dir;
    if (de->attr&RS_ATTR_DIR) {
      if (++layout.dir_count>UINT16_MAX || !DVDFileCreate2(*de,layout,depth+1))
        return false;
      layout.path_size[0]+=DVDTabRecordSize(len);
      layout.path_size[1]+=DVDTabRecordSize(len*2);
    } else {
      if (de->size<0 || uint64_t(de->size)>UINT32_MAX)
        return false;
      data->loc=layout.cur_blk;
      layout.cur_blk+=DVDBlks(de->size);
      if (DVDPathEqual(*de,layout.stage2_filename,layout.stage2_drv))
        layout.stage2=de;
    }
    for (size_t i=0;i<2;i++) {
      size_t n=DVDDirRecordSize(len<<i);
      dir_size[i]=DVDDirRecordStart(dir_size[i],n)+n;
    }
    if (layout.cur_blk>UINT32_MAX)
      return false;
  }

  auto &data=DVDUserData(dir);
  data.loc=layout.cur_blk;
  for (size_t i=0;i<2;i++) {
    const auto blocks=DVDBlks(dir_size[i]);
    if (blocks>UINT32_MAX/DVD_BLK_SIZE)
      return false;
    data.dir_blks[i]=blocks;
    layout.cur_blk+=blocks;
  }
  return layout.cur_blk<=UINT32_MAX;
}

static uint32_t DVDDirLoc(const CCDVDUserData &data,bool wide)
{
  return data.loc+(wide?data.dir_blks[0]:0);
}

static void DVDName(uint8_t *dst,const char *name,size_t len,bool wide)
{
  for (size_t i=0;i<len;i++) {
    if (wide)
      *dst++=0;
    *dst++=name[i];
  }
}

static void DVDDirRecord(uint8_t *dst,const CDirEntry &de,const char *name,
                         size_t len,bool wide,bool special)
{
  CISO1DirEntry entry{};
  CDateStruct ds;
  Date2Struct(ds,de.datetime);
  if (ds.year>=1900 && ds.year<=2155) {
    entry.date[0]=ds.year-1900;
    entry.date[1]=ds.mon;
    entry.date[2]=ds.day_of_mon;
    entry.date[3]=ds.hour;
    entry.date[4]=ds.min;
    entry.date[5]=ds.sec;
  }
  auto &data=DVDUserData(de);
  if (de.attr&RS_ATTR_DIR) {
    entry.flags=2;
    DVDPutBoth(entry.loc,DVDDirLoc(data,wide),4);
    DVDPutBoth(entry.size,data.dir_blks[wide]*DVD_BLK_SIZE,4);
  } else {
    DVDPutBoth(entry.loc,data.loc,4);
    DVDPutBoth(entry.size,de.size,4);
  }
  DVDPutBoth(entry.vol_seq_num,1,2);
  entry.name_len=len<<(wide && !special);
  entry.len=DVDDirRecordSize(entry.name_len);
  MemCpy(dst,&entry,sizeof(entry));
  DVDName(dst+sizeof(entry),name,len,wide && !special);
}

static bool DVDWrite(CFile *out,const uint8_t *buf,uint64_t lba,size_t blocks=1)
{
  return FBlkWriteCpp(out,buf,lba*dvd_spc,blocks*dvd_spc);
}

static bool DVDWriteDir(CFile *out,const CDirEntry &dir,bool wide,uint8_t *buf)
{
  uint32_t lba=DVDDirLoc(DVDUserData(dir),wide);
  MemSet(buf,0,DVD_BLK_SIZE);
  DVDDirRecord(buf,dir,"\0",1,wide,true);
  DVDDirRecord(buf+DVDDirRecordSize(1),*dir.parent,"\1",1,wide,true);
  size_t used=2*DVDDirRecordSize(1);
  for (auto *de=dir.sub;de;de=de->next) {
    size_t len=StrLen(de->name);
    size_t n=DVDDirRecordSize(len<<wide);
    if (used+n>DVD_BLK_SIZE) {
      if (!DVDWrite(out,buf,lba++))
        return false;
      MemSet(buf,0,DVD_BLK_SIZE);
      used=0;
    }
    DVDDirRecord(buf+used,*de,de->name,len,wide,false);
    used+=n;
  }
  return DVDWrite(out,buf,lba);
}

static bool DVDWriteFile(CFile *out,const CDirEntry &de,uint8_t *buf)
{
  auto *in=FOpenCpp(de.full_name,"r",0);
  if (!in)
    return false;
  bool okay=FSizeCpp(in)==de.size;
  for (int64_t pos=0;okay && pos<de.size;pos+=dvd_buf_size) {
    auto bytes=size_t(de.size-pos);
    if (bytes>dvd_buf_size)
      bytes=dvd_buf_size;
    auto sectors=DVDBlks(bytes);
    okay=FBlkReadCpp(in,buf,pos/BLK_SIZE,(bytes+BLK_SIZE-1)/BLK_SIZE);
    if (okay) {
      MemSet(buf+bytes,0,sectors*DVD_BLK_SIZE-bytes);
      okay=DVDWrite(out,buf,DVDUserData(de).loc+pos/DVD_BLK_SIZE,sectors);
    }
  }
  FCloseCpp(in);
  return okay;
}

static bool DVDWriteTree(CFile *out,const CDirEntry &dir,const CDirEntry *stage2,
                         uint8_t *buf)
{
  for (auto *de=dir.sub;de;de=de->next) {
    if (de->attr&RS_ATTR_DIR) {
      if (!DVDWriteTree(out,*de,stage2,buf))
        return false;
    } else {
      if (de==stage2)
        PrintCpp("$$RED$$!!! Boot Stage 2 !!!$$FG$$\n",0,nullptr);
      const uint64_t args[]{DVDUserData(*de).loc,
                            reinterpret_cast<uintptr_t>(de->full_name)};
      PrintCpp("%X:%s\n",2,args);
      if (!DVDWriteFile(out,*de,buf))
        return false;
    }
  }
  return DVDWriteDir(out,dir,false,buf) && DVDWriteDir(out,dir,true,buf);
}

static void DVDPathOrder(CDirEntry **dirs,CDirEntry &root,size_t count)
{
  dirs[0]=&root;
  DVDUserData(root).path_entry_num=1;
  size_t next=1;
  for (size_t i=0;i<count;i++)
    for (auto *de=dirs[i]->sub;de;de=de->next)
      if (de->attr&RS_ATTR_DIR) {
        dirs[next++]=de;
        DVDUserData(*de).path_entry_num=next;
      }
}

static void DVDFillPathTable(uint8_t *dst,CDirEntry *const *dirs,size_t count,
                             bool wide,bool big)
{
  for (size_t i=0;i<count;i++) {
    auto &dir=*dirs[i];
    auto &data=DVDUserData(dir);
    const auto *name=i?dir.name:"\0";
    const auto len=i?StrLen(name):1;
    CISO1PathEntry entry{};
    entry.name_len=len<<(i && wide);
    DVDPut(entry.loc,DVDDirLoc(data,wide),4,big);
    DVDPut(entry.parent,DVDUserData(*dir.parent).path_entry_num,2,big);
    MemCpy(dst,&entry,sizeof(entry));
    DVDName(dst+sizeof(entry),name,len,i && wide);
    dst+=DVDTabRecordSize(entry.name_len);
  }
}

static void DVDDescriptor(uint8_t *buf,uint8_t type)
{
  MemSet(buf,0,DVD_BLK_SIZE);
  buf[0]=type;
  MemCpy(buf+1,"CD001",5);
  buf[6]=1;
}

static void DVDVolumeDescriptor(uint8_t *buf,const CDirEntry &root,uint32_t total,
                                uint32_t path_size,uint32_t path_l,
                                uint32_t path_m,bool wide)
{
  DVDDescriptor(buf,wide?ISOT_SUPPLEMENTARY_DESC:ISOT_PRI_VOL_DESC);
  if (wide) {
    for (size_t i=8;i<72;i+=2)
      buf[i+1]=' ';
    for (size_t i=190;i<702;i+=2)
      buf[i+1]=' ';
    for (size_t pos=702;pos<813;pos+=37)
      for (size_t i=1;i<37;i+=2)
        buf[pos+i]=' ';
    MemCpy(buf+88,"%/E",3);
  } else {
    MemSet(buf+8,' ',64);
    MemSet(buf+190,' ',623);
  }
  DVDPutBoth(buf+80,total,4);
  DVDPutBoth(buf+120,1,2);
  DVDPutBoth(buf+124,1,2);
  DVDPutBoth(buf+128,DVD_BLK_SIZE,2);
  DVDPutBoth(buf+132,path_size,4);
  DVDPut(buf+140,path_l,4);
  DVDPut(buf+148,path_m,4,true);
  DVDDirRecord(buf+iso_root_record,root,"\0",1,wide,true);
  for (size_t i=813;i<881;i+=17)
    MemSet(buf+i,'0',16);
  buf[881]=1;
}

static void DVDPreBoot(uint8_t *buf)
{
  MemSet(buf,0,DVD_BLK_SIZE);
  buf[0]=1;
  MemCpy(buf+4,"TempleOS",8);
  DVDPut(buf+30,0xAA55,2);
  uint16_t sum=0;
  for (size_t i=0;i<32;i+=2)
    sum+=uint16_t(buf[i])+(uint16_t(buf[i+1])<<8);
  DVDPut(buf+28,uint16_t(-sum),2);
  buf[32]=0x88;
  DVDPut(buf+38,dvd_spc,2);
  DVDPut(buf+40,ISO_LOADER_LBA,4);
}

static bool DVDWriteHeader(CFile *out,const CDirEntry &root,const CISO1Layout &layout,
                           const uint32_t (&lbas)[4],uint32_t total,
                           uint8_t *buf,const uint8_t *loader)
{
  MemSet(buf,0,dvd_buf_size);
  if (!DVDWrite(out,buf,0,16))
    return false;
  DVDVolumeDescriptor(buf,root,total,layout.path_size[0],lbas[0],lbas[2],false);
  if (!DVDWrite(out,buf,16))
    return false;
  uint32_t lba=17;
  if (layout.stage2) {
    DVDDescriptor(buf,ISOT_BOOT_RECORD);
    MemCpy(buf+7,"EL TORITO SPECIFICATION",23);
    DVDPut(buf+71,ISO_CATALOG_LBA,4);
    if (!DVDWrite(out,buf,lba++))
      return false;
  }
  DVDVolumeDescriptor(buf,root,total,layout.path_size[1],lbas[1],lbas[3],true);
  if (!DVDWrite(out,buf,lba++))
    return false;
  DVDDescriptor(buf,ISOT_TERMINATOR);
  if (!DVDWrite(out,buf,lba++))
    return false;
  if (!layout.stage2) {
    MemSet(buf,0,DVD_BLK_SIZE);
    return DVDWrite(out,buf,lba);
  }
  const uint64_t catalog_arg[]{ISO_CATALOG_LBA},loader_arg[]{ISO_LOADER_LBA};
  PrintCpp("%X: Pre Boot Blk\n",1,catalog_arg);
  DVDPreBoot(buf);
  if (!DVDWrite(out,buf,ISO_CATALOG_LBA))
    return false;
  PrintCpp("%X: Boot Stage 1\n",1,loader_arg);
  return DVDWrite(out,loader,ISO_LOADER_LBA);
}

static uint32_t DVDWriteISO(CDirEntry &root,const CISO1Layout &layout)
{
  uint32_t lbas[4];
  uint64_t total=layout.cur_blk;
  for (size_t i=0;i<4;i++) {
    if (total>UINT32_MAX)
      return 0;
    lbas[i]=total;
    total+=DVDBlks(layout.path_size[i&1]);
  }
  if (total>UINT32_MAX)
    return 0;
  uint8_t loader[DVD_BLK_SIZE];
  if (layout.stage2) {
    auto &de=*layout.stage2;
    MemCpy(loader,BDVD_START,sizeof(loader));
    if (RedSeaISO9660Stage1(loader,{DVDUserData(de).loc,DVDBlks(de.size),0})!=
        DVD_EXTENT_OK)
      return 0;
  }
  auto *heap=CurrentTask()->data_heap;
  auto **dirs=reinterpret_cast<CDirEntry **>(
      MAlloc(layout.dir_count*sizeof(CDirEntry *),heap));
  auto *buf=MAlloc(dvd_buf_size,heap);
  const auto path_blocks=DVDBlks(layout.path_size[1]);
  auto *path_buf=MAlloc(path_blocks*DVD_BLK_SIZE,heap);
  if (dirs && buf && path_buf) {
    DVDPathOrder(dirs,root,layout.dir_count);
    const bool contiguous=FileAttrCpp(layout.filename,0)&RS_ATTR_CONTIGUOUS;
    if (auto *out=FOpenCpp(layout.filename,contiguous?"wc":"w",total*dvd_spc)) {
      bool okay=DVDWriteHeader(out,root,layout,lbas,total,buf,loader) &&
                DVDWriteTree(out,root,layout.stage2,buf);
      for (size_t i=0;okay && i<4;i++) {
        const auto blocks=DVDBlks(layout.path_size[i&1]);
        MemSet(path_buf,0,blocks*DVD_BLK_SIZE);
        DVDFillPathTable(path_buf,dirs,layout.dir_count,i&1,i>=2);
        const uint64_t args[]{lbas[i],i};
        PrintCpp("%X: Path Table %d\n",2,args);
        okay=DVDWrite(out,path_buf,lbas[i],blocks);
      }
      Free(path_buf);
      Free(buf);
      Free(dirs);
      FCloseCpp(out);
      if (okay && layout.stage2) {
        auto lba=DVDUserData(*layout.stage2).loc;
        const uint64_t args[]{lba,lba+DVDBlks(layout.stage2->size)-1};
        PrintCpp("$$RED$$!!! Boot Stage 2 !!! %X-%X$$FG$$\n",2,args);
      }
      return okay?total:0;
    }
  }
  Free(path_buf);
  Free(buf);
  Free(dirs);
  return 0;
}

} // namespace

extern "C" int64_t ISO9660ISOCpp(const char *filename,const char *src_files_find_mask,
                                 const char *fu_flags,const char *stage2_filename)
{
  if (!src_files_find_mask)
    return 0;
  uint64_t flags=FUF_RECURSE;
  if (fu_flags)
    ScanFlagsCpp(reinterpret_cast<uint8_t *>(&flags),
                 reinterpret_cast<const uint8_t *>(DefineCpp("ST_FILE_UTIL_FLAGS")),
                 fu_flags);

  auto &task=*CurrentTask();
  auto *name=ExtDftCpp(filename?filename:blkdev.dft_iso_filename,"ISO");
  auto *path=name?FileNameAbs(name,task):nullptr;
  Free(name);
  auto *stage2=stage2_filename?FileNameAbs(stage2_filename,task):nullptr;
  auto *target_drv=path?PathDrive(task,path[0]):nullptr;
  auto *stage2_drv=stage2?PathDrive(task,stage2[0]):nullptr;
  uint32_t total=0;
  if (target_drv && (!stage2_filename || stage2_drv)) {
    CCDVDUserData data{};
    CDirEntry root{};
    root.parent=&root;
    root.attr=RS_ATTR_DIR;
    root.datetime=DateFromBits(Now());
    root.user_data=reinterpret_cast<intptr_t>(&data);
    root.sub=FilesFindCpp(src_files_find_mask,flags);
    if ((flags&FUF_SINGLE) && root.sub) {
      root.sub->next=root.sub->parent=root.sub->sub=nullptr;
      root.sub->user_data=0;
    }

    CISO1Layout layout{stage2?ISO_LOADER_LBA+1:ISO_CATALOG_LBA,1,{10,10},
                       path,stage2,nullptr,target_drv,stage2_drv};
    if (DVDFileCreate2(root,layout,1) && (!stage2 || layout.stage2))
      total=DVDWriteISO(root,layout);
    DirTreeDel2Cpp(root.sub);
  }
  Free(stage2);
  Free(path);
  return total;
}
