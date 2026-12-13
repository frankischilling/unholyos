#include "../Compress.hpp"
#include "../KernelB.hpp"

extern "C" void PrintErrCpp(const char *,int64_t,const uint64_t *,const uintptr_t *);

bool FsFileFind(const CDrv &dv,uint64_t dir,const char *name,
                CRedSeaDirEntry &entry,uint64_t flags)
{
  if (dv.fs_type==FSt_ISO9660)
    return ISO1FileFind(dv,dir,name,entry,flags);
  return dv.fs_type==FSt_FAT32?FAT32FileFind(dv,dir,name,entry,flags):
                              RedSeaFileFind(dv,dir,name,entry,flags);
}

bool RedSeaDirClus(const CDrv &dv,const char *path,size_t count,uint64_t &dir)
{
  return dv.fs_type==FSt_REDSEA && Name2DirClus(dv,path,count,dir);
}

bool FsIsDir(const CDrv &dv,const char *path)
{
  uint64_t dir;
  return Name2DirClus(dv,path,StrLen(path),dir);
}

bool RedSeaIsDir(const CDrv &dv, const char *path)
{
  uint64_t dir;
  return RedSeaDirClus(dv, path, StrLen(path), dir);
}

static size_t PathFileOffset(const char *path)
{
  size_t prefix = 0;
  for (size_t i = 0; path[i]; i++)
    if (path[i] == '/')
      prefix = i + 1;
  return prefix;
}

struct CFileLookupErrors
{
  const char *alt_name;
  bool name_in_dir=false,alt_in_dir=false;
  size_t name_in_parents=0,alt_in_parents=0;
  size_t missing_dir=0;
};

static bool FindInParents(const CDrv &dv, const char *path, const char *name,
                           size_t &prefix, CRedSeaDirEntry &entry,
                           size_t *invalid)
{
  size_t parent = prefix;
  while (parent > 1) {
    do {
      parent--;
    } while (parent > 1 && path[parent - 1] != '/');
    uint64_t dir;
    if (Name2DirClus(dv, path, parent, dir)) {
      if (invalid)
        ++*invalid;
      else if (FsFileFind(dv, dir, name, entry, FUF_JUST_FILES)) {
        prefix = parent;
        return true;
      }
    }
  }
  return false;
}

static bool FileLookup(const CDrv &dv,const char *path,bool alternate,
                        bool scan_parents,CRedSeaDirEntry &entry,size_t &prefix,
                        CFileLookupErrors *errors)
{
  prefix = PathFileOffset(path);
  auto *name = path + prefix;
  size_t len = StrLen(name);
  uint64_t dir;
  if (!len && !errors)
    return false;
  if (!Name2DirClus(dv,path,prefix,dir)) {
    if (errors && ReadableFS(dv)) {
      size_t valid=Name2DirPrefix(dv,path);
      size_t missing=valid>1?valid+1:1;
      if (missing<prefix) errors->missing_dir=missing;
    }
    return false;
  }
  bool exact = len < CDIR_FILENAME_LEN && (!errors || FileNameChk(name));
  if (exact && FsFileFind(dv, dir, name, entry, FUF_JUST_FILES))
    return true;
  if (errors) errors->name_in_dir=!exact;

  char alt[CDIR_FILENAME_LEN]{};
  auto *alt_name=errors?errors->alt_name:nullptr;
  if (alternate && !alt_name) {
    if (IsDotExt(path, 'Z')) {
      if (len - 2 < sizeof(alt))
        MemCpy(alt, name, len - 2);
    } else if (len + 2 < sizeof(alt)) {
      MemCpy(alt, name, len);
      alt[len] = '.';
      alt[len + 1] = 'Z';
    }
    if (*alt) alt_name=alt;
  }
  bool other=alt_name && (!errors || FileNameChk(alt_name));
  if (other && FsFileFind(dv,dir,alt_name,entry,FUF_JUST_FILES))
    return true;
  if (errors) errors->alt_in_dir=errors->alt_name && !other;
  if (!scan_parents) return false;
  if ((exact || errors) && FindInParents(dv,path,name,prefix,entry,
                                          exact?nullptr:&errors->name_in_parents))
    return true;
  return (other || (errors && errors->alt_name)) &&
      FindInParents(dv,path,alt_name,prefix,entry,
                     other?nullptr:&errors->alt_in_parents);
}

bool FsFileLookup(const CDrv &dv,const char *path,bool alternate,
                   bool scan_parents,CRedSeaDirEntry &entry,size_t &prefix)
{
  return FileLookup(dv,path,alternate,scan_parents,entry,prefix,nullptr);
}

bool RedSeaFileLookup(const CDrv &dv,const char *path,bool alternate,
                      bool scan_parents,CRedSeaDirEntry &entry,size_t &prefix)
{
  return dv.fs_type==FSt_REDSEA && FsFileLookup(dv,path,alternate,scan_parents,entry,prefix);
}

static uint8_t *FileReadFound(const CDrv &dv, const CRedSeaDirEntry &entry,
                                CHeapCtrl *hc, bool block_storage)
{
  if (entry.size > SIZE_MAX - BLK_SIZE ||
      entry.size > uint64_t(dv.size) * BLK_SIZE)
    return nullptr;
  size_t storage = entry.size;
  if (block_storage)
    storage = (storage + BLK_SIZE - 1) & ~(BLK_SIZE - 1);
  auto *data = MAlloc(storage + 1, hc);
  if (!data)
    return nullptr;
  // The guest reads complete sectors and then terminates at the logical size.
  auto extent = entry;
  extent.size = storage;
  bool okay;
  if (dv.fs_type == FSt_ISO9660)
    okay = ISO1FileRead(dv, extent, 0, data, storage);
  else if (dv.fs_type == FSt_FAT32)
    okay = FAT32FileRead(dv, extent, 0, data, storage, block_storage);
  else
    okay = RedSeaFileRead(dv, extent, 0, data, storage);
  if (!okay) {
    Free(data);
    return nullptr;
  }
  data[entry.size] = 0;
  return data;
}

static bool RawFileDrive(CDrv *dv,int64_t fs_type)
{
  DrvChkCpp(dv,true);
  if (dv->fs_type==fs_type)
    return true;
  PrintErrCpp(fs_type==FSt_REDSEA?"Not RedSea Drv\n":
              fs_type==FSt_FAT32?"Not FAT32 Drv\n":"Not ISO9660 Drv\n",0,nullptr,nullptr);
  return false;
}

// These internal HolyC entries operate on an explicit directory and exact
// leaf name. They do not expand archives, search parents or cache payloads.
uint64_t FsRawFileFind(CDrv *dv, int64_t dir, const char *name, CDirEntry *res,
                       uint64_t flags, int64_t fs_type)
{
  if (flags & ~FUG_FILE_FIND)
    RaiseHolyC(0x465546); // FUF
  if (!res)
    return false;
  MemSet(res, 0, sizeof(*res));
  if (!RawFileDrive(dv, fs_type) || !name)
    return false;
  if (!FileNameChk(name)) {
    FileNameError(name);
    return false;
  }
  CRedSeaDirEntry entry;
  if (!FsFileFind(*dv, dir, name, entry, flags))
    return false;
  MemCpy(&res->attr, &entry, sizeof(entry));
  return true;
}

uint8_t *FsRawFileRead(CDrv *dv,const char *cur_dir,const char *name,
                       size_t *size,uint64_t *attr,int64_t fs_type)
{
  if (size) *size=0;
  if (attr) *attr=0;
  if (!RawFileDrive(dv,fs_type) || !cur_dir || !name)
    return nullptr;
  CDiskLock lock(*dv,CDiskLock::Mode::Ownership);
  auto dir=Name2DirClusCpp(dv,cur_dir);
  if (fs_type!=FSt_ISO9660 && !FileNameChk(name)) {
    FileNameError(name);
    return nullptr;
  }
  CRedSeaDirEntry entry;
  if (!dir || !FsFileFind(*dv,dir,name,entry,FUF_JUST_FILES))
    return nullptr;
  auto *buf=FileReadFound(*dv,entry,CurrentTask()->data_heap,true);
  if (buf) {
    if (size) *size=entry.size;
    if (attr) *attr=FileAttrCpp(entry.name,entry.attr);
  }
  return buf;
}

uint64_t FsRawFileWrite(CDrv *dv,const char *cur_dir,const char *name,
                        const uint8_t *buf,int64_t size,uint64_t date,
                        uint64_t attr,int64_t fs_type)
{
  if (!RawFileDrive(dv,fs_type) || !cur_dir)
    return 0;
  if (!FileNameChk(name)) {
    FileNameError(name);
    return 0;
  }
  if (!WritableFS(*dv) || (size>0 && !buf))
    return 0;
  CDiskLock lock(*dv,CDiskLock::Mode::Ownership);
  if (!Name2DirClusCpp(dv,cur_dir))
    return 0;
  auto *dir=*cur_dir=='/'?nullptr:DirEntryFullName("/",cur_dir);
  if (*cur_dir!='/' && !dir)
    return 0;
  auto *path=DirEntryFullName(dir?dir:cur_dir,name);
  Free(dir);
  if (!path) return 0;
  const auto c=fs_type==FSt_FAT32?
      FAT32FileWrite(*dv,path,buf,size>0?size:0,date,attr):
      RedSeaFileWrite(*dv,path,buf,size>0?size:0,date,attr);
  Free(path);
  return c;
}

static uint8_t *FileReadDisk(const CDrv &dv,const char *path,
                            CRedSeaDirEntry &entry,CHeapCtrl *hc,
                            bool scan_parents,bool block_storage,bool &found,
                            CFileLookupErrors *errors=nullptr)
{
  CDiskLock lock(const_cast<CDrv &>(dv),CDiskLock::Mode::Ownership);
  size_t prefix;
  found=FileLookup(dv,path,true,scan_parents,entry,prefix,errors);
  return found?FileReadFound(dv,entry,hc,block_storage):nullptr;
}

static void FileReadNameErrors(char *path,const char *name,const CFileLookupErrors &errors)
{
  if (errors.missing_dir) {
    auto *part=path+errors.missing_dir,*end=part;
    while (*end && *end!='/') end++;
    auto saved=*end;
    *end=0;
    // Both the direct and parent-search passes try the name and its alternate.
    for (int i=0;i<(errors.alt_name?4:2);i++) {
      if (!FileNameChk(part)) FileNameError(part);
      FileNotFoundError(part);
    }
    *end=saved;
    return;
  }
  if (errors.name_in_dir) FileNameError(name);
  if (errors.alt_in_dir) FileNameError(errors.alt_name);
  for (size_t i=0;i<errors.name_in_parents;i++) FileNameError(name);
  for (size_t i=0;i<errors.alt_in_parents;i++) FileNameError(errors.alt_name);
}

static uint8_t *FileExpand(uint8_t *data, size_t &size, uint64_t attr,
                           CHeapCtrl *hc,bool *bad_archive=nullptr)
{
  if (!(attr & RS_ATTR_COMPRESSED))
    return data;
  // ExpandBuf in the reference raises Compress for these header fields.
  // Inspect only bytes present in the logical file.
  if (bad_archive && size>=sizeof(CArcCompress)) {
    CArcCompress arc;
    MemCpy(&arc,data,sizeof(arc));
    *bad_archive=arc.compression_type<CT_NONE ||
        arc.compression_type>CT_8_BIT || arc.expanded_size>MEM_MAPPED_SPACE;
  }
  size_t expanded = 0;
  auto *res = ExpandBuf(data, size, expanded, hc);
  Free(data);
  size = expanded;
  return res;
}

uint8_t *FileRead(const CDrv &dv, const char *path, size_t &size, CHeapCtrl *hc)
{
  size = 0;
  CRedSeaDirEntry entry;
  bool found;
  auto *data = FileReadDisk(dv,path,entry,hc,false,false,found);
  if (!data)
    return nullptr;
  size = entry.size;
  return FileExpand(data, size, FileAttrCpp(entry.name, entry.attr), hc);
}

// Protect resident payloads while they are copied, replaced or removed.
// The disk owner is acquired first when a disk operation is also needed.
static uint64_t resident_lock_flags;

static bool ReadResidentFile(const char *name,const char *alt,CHeapCtrl *hc,
                             uint8_t *&data,size_t &size,uint64_t &attr)
{
  CMemLock lock(resident_lock_flags);
  auto *table = adam_task->hash_table;
  auto *entry = HashFind(name, table, HTT_FILE);
  if (!entry && alt)
    entry = HashFind(alt, table, HTT_FILE);
  if (!entry) return false;
  auto *cached=reinterpret_cast<CHashGeneric *>(entry);
  size=cached->user_data1;
  if (size<SIZE_MAX) data=MAlloc(size+1,hc);
  if (data) {
    MemCpy(data,reinterpret_cast<void *>(cached->user_data0),size);
    data[size]=0;
    attr=FileAttrCpp(cached->hash.str,0);
  } else size=0;
  return true;
}

static bool CacheResidentFile(const char *name, const uint8_t *data,
                              size_t size, size_t storage, size_t copy_size,
                              CHashGeneric *entry = nullptr)
{
  auto *hc = adam_task->data_heap;
  auto *copy = MAlloc(storage, hc);
  if (!copy)
    return false;
  MemCpy(copy, data, copy_size);
  copy[size] = 0;
  if (entry) {
    Free(reinterpret_cast<void *>(entry->user_data0));
    entry->user_data0 = reinterpret_cast<uintptr_t>(copy);
    entry->user_data1 = size;
    return true;
  }
  size_t len = StrLen(name) + 1;
  entry =
      reinterpret_cast<CHashGeneric *>(CAlloc(sizeof(CHashGeneric), hc));
  auto *key = MAlloc(len, hc);
  if (!entry || !key) {
    Free(entry);
    Free(copy);
    Free(key);
    return false;
  }
  MemCpy(key, name, len);
  entry->hash.str = reinterpret_cast<char *>(key);
  entry->hash.type = HTT_FILE;
  entry->user_data0 = reinterpret_cast<uintptr_t>(copy);
  entry->user_data1 = size;
  HashAdd(&entry->hash, adam_task->hash_table);
  return true;
}

static void RemoveResidentFile(CHash *hash, CHashTable *table)
{
  HashRemove(hash, table);
  HashDel(hash);
}

void ResidentDriveClear(char letter)
{
  CMemLock lock(resident_lock_flags);
  auto *table = adam_task->hash_table;
  for (int64_t i = 0; i <= table->mask; i++) {
    for (auto *entry = table->body[i]; entry;) {
      auto *next = entry->next;
      if ((entry->type & HTT_FILE) && *entry->str && entry->str[1] == ':' &&
          (*entry->str == letter || *entry->str == letter + ('a' - 'A')))
        RemoveResidentFile(entry, table);
      entry = next;
    }
  }
}

static uint8_t *FileRead2(const char *filename,size_t *out_size,
                          uint64_t *out_attr,bool *bad_archive,bool *bad_drive)
{
  auto &task = *CurrentTask();
  auto *hc = task.data_heap;
  auto *path = FileNameAbs(filename, task);
  auto *alt = path ? ToggleZorNotZ(path, hc) : nullptr;
  uint8_t *data = nullptr;
  size_t size = 0;
  uint64_t attr = 0;
  if (path && !ReadResidentFile(path,alt,hc,data,size,attr) &&
      *path && path[1]==':') {
    auto *dv=DrvChkCpp(PathDrive(task,path[0]),false);
    if (!dv && bad_drive)
      *bad_drive=true;
    CRedSeaDirEntry entry;
    bool found=false;
    const auto offset=PathFileOffset(path);
    const auto *leaf=path+offset;
    CFileLookupErrors errors{alt?alt+offset:nullptr};
    if (dv) {
      CDiskLock lock(*dv,CDiskLock::Mode::Ownership);
      // A writer may have published the entry since the initial lookup.
      if (ReadResidentFile(path,alt,hc,data,size,attr)) found=true;
      else {
        data=FileReadDisk(*dv,path+2,entry,hc,true,true,found,
                           dv->fs_type==FSt_ISO9660?nullptr:&errors);
        if (data) {
          size=entry.size;
          attr=FileAttrCpp(entry.name,entry.attr);
          if (alt && (attr&RS_ATTR_RESIDENT)) {
            size_t len=StrLen(leaf);
            bool exact=len==StrLen(entry.name);
            for (size_t i=0;exact && i<len;i++) exact=leaf[i]==entry.name[i];
            CMemLock cache_lock(resident_lock_flags);
            size_t extent=dv->fs_type==FSt_ISO9660?size:
                (size+BLK_SIZE-1)&~(BLK_SIZE-1);
            CacheResidentFile(exact?path:alt,data,size,MSize(data),extent);
          }
        }
      }
    }
    if (dv) FileReadNameErrors(path+2,leaf,errors);
    if (dv && !found) FileNotFoundError(filename);
  }
  if (data)
    data = FileExpand(data, size, attr, hc,bad_archive);
  Free(alt);
  Free(path);
  if ((bad_archive && *bad_archive) || (bad_drive && *bad_drive))
    return data;
  if (out_size)
    *out_size = size;
  if (out_attr)
    *out_attr = attr;
  return data;
}

extern "C" uint8_t *FileReadCpp(const char *filename,size_t *out_size,
                                uint64_t *out_attr)
{
  return FileRead2(filename,out_size,out_attr,nullptr,nullptr);
}

extern "C" uint8_t *FileReadGuestCpp(const char *filename,size_t *out_size,
                                     uint64_t *out_attr)
{
  bool bad_archive=false,bad_drive=false;
  auto *data=FileRead2(filename,out_size,out_attr,&bad_archive,&bad_drive);
  if (bad_drive)
    RaiseHolyC(0x767244); // Drv
  if (bad_archive)
    RaiseHolyC(0x73736572706D6F43); // Compress
  return data;
}

static uint64_t FileWriteChecked(const char *filename,const uint8_t *data,
                                 uint64_t count,uint64_t date,uint64_t attr,
                                 bool *bad_drive)
{
  auto &task = *CurrentTask();
  auto *absname = FileNameAbs(filename, task);
  if (!absname)
    return 0;
  auto *dirc = DirContextNewChecked(filename,false,true,false,bad_drive);
  auto *dv = dirc ? task.cur_dv : nullptr;
  char *path = nullptr;
  if (dv && WritableFS(*dv)) {
    if (!FileNameChk(dirc->mask))
      FileNameError(dirc->mask);
    else if (task.cur_dir)
      path = DirEntryFullName(task.cur_dir, dirc->mask);
  }
  if (!path) {
    DirContextDelCpp(dirc, true);
    Free(absname);
    return 0;
  }

  size_t size = static_cast<int64_t>(count) >= 0 ? count : 0;
  attr = FileAttrCpp(dirc->mask, attr);
  uint8_t *encoded = nullptr;
  if (attr & RS_ATTR_COMPRESSED) {
    auto *hc = task.data_heap;
    if (size <= SIZE_MAX / 8 - ARC_WRITE_OVERHEAD)
      encoded = MAlloc(size + ARC_WRITE_OVERHEAD, hc);
    auto *ctrl =
        reinterpret_cast<CArcEncodeCtrl *>(MAlloc(sizeof(CArcEncodeCtrl), hc));
    size = encoded && ctrl ? ArcCompressBuf(data, size, encoded,
                                            size + ARC_WRITE_OVERHEAD, *ctrl)
                           : 0;
    Free(ctrl);
    data = encoded;
  }

  uint64_t cluster = 0;
  if (!(attr & RS_ATTR_COMPRESSED) || size) {
    CDiskLock lock(*dv,CDiskLock::Mode::Ownership);
    cluster = dv->fs_type==FSt_FAT32?
        FAT32FileWrite(*dv,path,data,size,date?date:Now(),attr):
        RedSeaFileWrite(*dv,path,data,size,date?date:Now(),attr);
    if (cluster) {
      CMemLock cache_lock(resident_lock_flags);
      auto *table=adam_task->hash_table;
      auto *hash=HashFind(absname,table,HTT_FILE);
      if (!(attr&RS_ATTR_RESIDENT) ||
          !CacheResidentFile(absname,data,size,size+1,size,
                             reinterpret_cast<CHashGeneric *>(hash)))
        if (hash)
          HashRemDelCpp(hash,table,1);
    }
  }
  Free(encoded);
  Free(path);
  DirContextDelCpp(dirc, true);
  Free(absname);
  return cluster;
}

extern "C" uint64_t FileWriteCpp(const char *filename,const uint8_t *data,
                                 uint64_t count,uint64_t date,uint64_t attr)
{
  return FileWriteChecked(filename,data,count,date,attr,nullptr);
}

extern "C" uint64_t FileWriteGuestCpp(const char *filename,const uint8_t *data,
                                      uint64_t count,uint64_t date,uint64_t attr)
{
  bool bad_drive=false;
  auto res=FileWriteChecked(filename,data,count,date,attr,&bad_drive);
  if (bad_drive)
    RaiseHolyC(0x767244); // Drv
  return res;
}
