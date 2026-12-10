#include "../KernelB.hpp"

namespace {

struct CISO1DirEntry
{
  uint8_t len,ext_attr_len;
  CPalindromeU32 loc,size;
  uint8_t date[7],flags,interleave,gap;
  CPalindromeU16 vol_seq_num;
  uint8_t name_len;
};

static_assert(sizeof(CISO1DirEntry)==33 && offsetof(CISO1DirEntry,name_len)==32);

constexpr uint8_t ISO1_ATTR_DIR=2,ISO1_ATTR_MULTI_EXTENT=0x80;
constexpr size_t iso_spc=DVD_BLK_SIZE/BLK_SIZE;

static CDate ISO1DateStruct2CDate(const uint8_t *date)
{
  if (!date[1] || !date[2] || date[2]>31 ||
      date[3]>23 || date[4]>59 || date[5]>59)
    return {};
  CDateStruct ds{};
  ds.year=1900+date[0];
  ds.mon=date[1];
  ds.day_of_mon=date[2];
  ds.hour=date[3];
  ds.min=date[4];
  ds.sec=date[5];
  return Struct2Date(ds);
}

static bool ISO1FromName(char *dst,const uint8_t *src,size_t len)
{
  if (len==1 && src[0]<=1) {
    dst[0]='.';
    if (src[0])
      dst[1]='.';
    return true;
  }
  if (len&1)
    return false;
  size_t out=0;
  for (size_t i=0;i<len;i+=2) {
    if (src[i] || !src[i+1])
      return false;
    if (src[i+1]==';')
      break;
    if (out==CDIR_FILENAME_LEN-1)
      return false;
    dst[out++]=src[i+1];
  }
  // Only the single-byte identifiers supported by TempleOS are exposed.
  if (dst[0]=='.' && (!dst[1] || (dst[1]=='.' && !dst[2])))
    return false;
  return FileNameChk(dst);
}

static uint64_t ISO1VolumeBytes(const CDrv &dv)
{
  return dv.fs_type==FSt_ISO9660 && ReadableFS(dv) && dv.spc==iso_spc
      ? uint64_t(dv.size)*BLK_SIZE:0;
}

static uint64_t ISO1Extent(const CISO1DirEntry &record)
{
  return uint64_t(record.loc.little)+record.ext_attr_len;
}

static bool ISO1RecordValid(const CISO1DirEntry &record,size_t left,uint64_t volume)
{
  if (!record.name_len || record.len>left ||
      record.len<sizeof(record)+record.name_len+!(record.name_len&1) ||
      record.loc.little!=__builtin_bswap32(record.loc.big) ||
      record.size.little!=__builtin_bswap32(record.size.big) ||
      record.vol_seq_num.little!=1 || record.vol_seq_num.big!=0x0100)
    return false;
  const auto start=ISO1Extent(record)*DVD_BLK_SIZE;
  return start<=volume && record.size.little<=volume-start;
}

static bool ISO1CDirFill(CRedSeaDirEntry &de,const CISO1DirEntry &record,
                          const uint8_t *name)
{
  de={};
  if ((record.flags&ISO1_ATTR_MULTI_EXTENT) || record.interleave || record.gap ||
      !ISO1FromName(de.name,name,record.name_len))
    return false;
  de.attr=FileAttrCpp(de.name,record.flags&ISO1_ATTR_DIR?RS_ATTR_DIR:0);
  de.clus=ISO1Extent(record);
  de.size=record.size.little;
  de.datetime=DateBits(ISO1DateStruct2CDate(record.date));
  return true;
}

struct CISO1DirCursor
{
  const CDrv &dv;
  uint8_t *buf=nullptr;
  uint64_t volume=0,next=0,left=0;
  size_t pos=0;
  bool okay=false;

  ~CISO1DirCursor() { Free(buf); }
};

static bool ISO1DirOpen(CISO1DirCursor &cursor,uint64_t clus)
{
  cursor.volume=ISO1VolumeBytes(cursor.dv);
  if (clus>=cursor.volume/DVD_BLK_SIZE)
    return false;
  cursor.buf=MAlloc(DVD_BLK_SIZE,CurrentTask()->data_heap);
  if (!cursor.buf || !DrvReadBytes(cursor.dv,cursor.buf,clus*DVD_BLK_SIZE,DVD_BLK_SIZE))
    return false;
  CISO1DirEntry self;
  MemCpy(&self,cursor.buf,sizeof(self));
  if (!ISO1RecordValid(self,DVD_BLK_SIZE,cursor.volume) ||
      self.name_len!=1 || cursor.buf[sizeof(self)] ||
      !(self.flags&ISO1_ATTR_DIR) || ISO1Extent(self)!=clus ||
      !self.size.little || self.size.little%DVD_BLK_SIZE)
    return false;
  cursor.next=clus+1;
  cursor.left=self.size.little/DVD_BLK_SIZE-1;
  cursor.okay=true;
  return true;
}

static bool ISO1DirNext(CISO1DirCursor &cursor,CRedSeaDirEntry &entry)
{
  while (cursor.okay) {
    if (cursor.pos==DVD_BLK_SIZE || !cursor.buf[cursor.pos]) {
      if (!cursor.left)
        return false;
      cursor.okay=DrvReadBytes(cursor.dv,cursor.buf,cursor.next*DVD_BLK_SIZE,DVD_BLK_SIZE);
      cursor.next++;
      cursor.left--;
      cursor.pos=0;
      continue;
    }
    const auto left=DVD_BLK_SIZE-cursor.pos;
    const auto *data=cursor.buf+cursor.pos;
    CISO1DirEntry record;
    if (left<sizeof(record)) {
      cursor.okay=false;
      return false;
    }
    MemCpy(&record,data,sizeof(record));
    if (!ISO1RecordValid(record,left,cursor.volume)) {
      cursor.okay=false;
      return false;
    }
    cursor.pos+=record.len;
    if (ISO1CDirFill(entry,record,data+sizeof(record)))
      return true;
  }
  return false;
}

static bool ISO1FilesFind(CDrv &dv,uint64_t clus,const char *directory,const char *mask,
                           uint64_t flags,CDirEntry *parent,CDirEntry *&res,size_t depth)
{
  if (depth==128)
    return false;
  CISO1DirCursor cursor{dv};
  if (!ISO1DirOpen(cursor,clus))
    return false;
  CRedSeaDirEntry de;
  while (ISO1DirNext(cursor,de)) {
    const bool dir=de.attr&RS_ATTR_DIR;
    const bool recurse=dir && (flags&FUF_RECURSE);
    if ((recurse && de.name[0]=='.') || (!dir && (flags&FUF_JUST_DIRS)))
      continue;
    auto *name=DirEntryFullName(directory,de.name);
    if (!name)
      return false;
    if (!recurse && !FilesFindMatch(name,mask,flags)) {
      Free(name);
      continue;
    }
    auto *entry=reinterpret_cast<CDirEntry *>(CAlloc(sizeof(CDirEntry),CurrentTask()->data_heap));
    if (!entry) {
      Free(name);
      return false;
    }
    MemCpy(&entry->attr,&de,sizeof(de));
    entry->full_name=name;
    entry->parent=parent;
    entry->next=res;
    res=entry;
    if (recurse) {
      if (de.clus==clus || de.clus==uint64_t(dv.root_clus))
        return false;
      for (auto *p=parent;p;p=p->parent)
        if (uint64_t(p->clus)==de.clus)
          return false;
      if (!ISO1FilesFind(dv,de.clus,name,mask,flags,entry,entry->sub,depth+1))
        return false;
    }
  }
  return cursor.okay;
}

} // namespace

bool ISO1FileFind(const CDrv &dv,uint64_t dir,const char *name,
                  CRedSeaDirEntry &entry,uint64_t flags)
{
  CDiskLock lock(const_cast<CDrv &>(dv));
  CISO1DirCursor cursor{dv};
  if (!ISO1DirOpen(cursor,dir))
    return false;
  CRedSeaDirEntry de;
  while (ISO1DirNext(cursor,de))
    if (FileFindAttr(de.attr,flags) &&
        !StrCmpCpp(reinterpret_cast<const uint8_t *>(de.name),
                   reinterpret_cast<const uint8_t *>(name))) {
      entry=de;
      return true;
    }
  return false;
}

bool ISO1FileRead(const CDrv &dv,const CRedSeaDirEntry &entry,uint64_t pos,
                  uint8_t *buf,size_t bytes)
{
  const auto volume=ISO1VolumeBytes(dv);
  if (!volume || entry.clus>volume/DVD_BLK_SIZE || pos>entry.size ||
      bytes>entry.size-pos)
    return false;
  const auto start=entry.clus*DVD_BLK_SIZE;
  if (entry.size>volume-start)
    return false;
  return DrvReadBytes(dv,buf,start+pos,bytes);
}

extern "C" uint8_t *ISO1FileReadCpp(CDrv *dv,const char *cur_dir,const char *name,
                                   size_t *size,uint64_t *attr)
{
  return FsRawFileRead(dv,cur_dir,name,size,attr,FSt_ISO9660);
}

bool ISO1FilesFind(CDrv &dv,uint64_t clus,const char *directory,const char *mask,
                   uint64_t flags,CDirEntry *&res)
{
  CDiskLock lock(dv);
  return ISO1FilesFind(dv,clus,directory,mask,flags,nullptr,res,0);
}
