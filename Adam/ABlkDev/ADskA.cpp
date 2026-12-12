#include "ADskB.hpp"

extern "C" void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);
extern "C" void PrintErrCpp(const char *fmt,int64_t argc,const uint64_t *argv,
                            const uintptr_t *frame);
extern "C" char *StrPrintFlagsCpp(char *dst,const char *list,uint64_t flags);

extern "C" uint64_t CopyCpp(const char *src,const char *dst)
{
  auto *first=FilesFindCpp(src,FUF_CLUS_ORDER);
  if (!first)
    return false;
  if (!IsDirCpp(dst)) {
    DirTreeDelCpp(first);
    return CopySingleCpp(src,dst);
  }
  bool res=true;
  if (auto *dirc=DirContextNewCpp(dst,true,false,false)) {
    for (auto *de=first;de;de=de->next)
      if (!(de->attr & RS_ATTR_DIR)) {
        auto *st=FileNameAbs(de->name,*CurrentTask());
        if (!st || !CopySingleCpp(de->full_name,st))
          res=false;
        Free(st);
      }
    DirContextDelCpp(dirc,true);
  } else
    res=false;
  DirTreeDelCpp(first);
  return res;
}

extern "C" uint64_t MoveCpp(const char *f1,const char *f2)
{
  if (!CopyCpp(f1,f2))
    return false;
  DelCpp(f1,false,false,true);
  return true;
}

static int64_t CopyTree2(CDirEntry *de,size_t src_dir_len,size_t dst_dir_len,
                          const char *dst_dir,const char *dvd_aligned)
{
  int64_t res=1;
  auto *heap=CurrentTask()->data_heap;
  for (;de;de=de->next) {
    size_t len=StrLen(de->full_name);
    if (len<src_dir_len)
      continue;
    auto *st=reinterpret_cast<char *>(MAlloc(len+dst_dir_len+1,heap));
    if (!st)
      continue;
    MemCpy(st,dst_dir,dst_dir_len);
    MemCpy(st+dst_dir_len,de->full_name+src_dir_len,len-src_dir_len+1);
    if (de->attr & RS_ATTR_DIR) {
      int64_t cnt=0;
      for (auto *child=de->sub;child;child=child->next)
        cnt++;
      if (DirMkCpp(st,cnt) || IsDirCpp(st))
        res+=CopyTree2(de->sub,src_dir_len,dst_dir_len,dst_dir,dvd_aligned);
    } else if (CopySingle(de->full_name,st,dvd_aligned &&
                          !StrCmpCpp(reinterpret_cast<const uint8_t *>(st),
                                     reinterpret_cast<const uint8_t *>(dvd_aligned))))
      res++;
    Free(st);
  }
  return res;
}

static bool CopyTreeContains(const char *src,const char *dst)
{
  if (!src || !dst || !*src || !*dst || src[1]!=':' || dst[1]!=':')
    return false;
  auto &task=*CurrentTask();
  if (PathDrive(task,*src)!=PathDrive(task,*dst))
    return false;
  src+=2;
  dst+=2;
  while (*src && *src==*dst) {
    src++;
    dst++;
  }
  return !*src && (!*dst || *dst=='/' || dst[-1]=='/');
}

int64_t CopyTree(const char *src,const char *dst,uint8_t no_mask,
                 const char *dvd_aligned)
{
  auto &task=*CurrentTask();
  auto *st1=DirNameAbs(src,task),*st2=DirNameAbs(dst,task);
  bool valid=st1 && st2 && !CopyTreeContains(st1,st2);
  Free(st1);
  Free(st2);
  if (!valid)
    return 0;
  auto *dirc=DirContextNewCpp(src,true,false,no_mask);
  if (!dirc)
    return 0;
  auto *de=FilesFindCpp(dirc->mask,FUF_RECURSE);
  st1=DirCurCpp(nullptr,nullptr);
  DirContextDelCpp(dirc,true);
  st2=DirNameAbs(dst,task);
  valid=st1 && st2 && !CopyTreeContains(st1,st2);
  Free(st2);
  int64_t res=0;
  if (valid && (dirc=DirContextNewCpp(dst,true,true,false))) {
    st2=DirCurCpp(nullptr,nullptr);
    // CopyTree2 uses the resolved directory, even if a destination mask remains.
    if (st2 && WritableFS(*dirc->dv) && !CopyTreeContains(st1,st2)) {
      size_t i1=StrLen(st1),i2=StrLen(st2);
      res=CopyTree2(de,i1==3?2:i1,i2==3?2:i2,st2,dvd_aligned);
    }
    DirContextDelCpp(dirc,true);
    Free(st2);
  }
  DirTreeDelCpp(de);
  Free(st1);
  return res;
}

extern "C" int64_t CopyTreeCpp(const char *src,const char *dst,uint8_t no_mask)
{
  return CopyTree(src,dst,no_mask,nullptr);
}

static int64_t DelTreeDirs(CDirEntry *de)
{
  int64_t res=0;
  while (de) {
    auto *next=de->next;
    if (de->attr & RS_ATTR_DIR) {
      res+=DelTreeDirs(de->sub);
      res+=DelCpp(de->full_name,true,true,true);
    }
    DirEntryDelCpp(de);
    de=next;
  }
  return res;
}

static int64_t DelTreeFiles(CDirEntry *de)
{
  int64_t res=0;
  while (de) {
    auto *next=de->next;
    if (de->attr & RS_ATTR_DIR)
      res+=DelTreeFiles(de->sub);
    else
      res+=DelCpp(de->full_name,false,true,true);
    DirEntryDelCpp(de);
    de=next;
  }
  return res;
}

extern "C" int64_t DelTreeCpp(const char *mask,const char *fu_flags)
{
  uint64_t fuf_flags=0;
  bool defined;
  auto *list=reinterpret_cast<const uint8_t *>(DefineText("ST_FILE_UTIL_FLAGS",defined));
  if (!defined)
    UndefinedDefine("ST_FILE_UTIL_FLAGS");
  ScanFlagsCpp(reinterpret_cast<uint8_t *>(&fuf_flags),list,"+r");
  ScanFlagsCpp(reinterpret_cast<uint8_t *>(&fuf_flags),list,fu_flags);
  if (!IsDirCpp(mask))
    return DelTreeFiles(FilesFindCpp(mask,fuf_flags));
  int64_t res=DelTreeDirs(FilesFindCpp(mask,fuf_flags));
  res+=DelCpp(mask,true,true,true);
  res+=DelCpp(mask,false,true,true);
  return res;
}

static uint64_t TouchFile(const char *filename,const char *attr,const char *attr_list,
                          uint64_t cdt,bool query)
{
  CDirEntry de;
  bool found=false;
  uint64_t error=0;
  if (auto *dv=Let2DrvCpp(*filename,false)) {
    // Hold the drive through lookup and write to preserve the current extent.
    CDiskLock lock(*dv);
    found=FileFindCpp(filename,&de,FUF_JUST_FILES);
    if (found && !query) {
      uint64_t flags=de.attr;
      error=ScanFlagsError(reinterpret_cast<uint8_t *>(&flags),
                           reinterpret_cast<const uint8_t *>(attr_list),attr);
      if (!error) {
        constexpr uint8_t slash[]{'/',0};
        auto *dir=de.full_name+2;
        StrLastRemCpp(dir,slash,nullptr);
        de.attr=uint16_t(flags);
        de.datetime=DateFromBits(cdt==uint64_t(INT64_MIN) ? Now() : cdt);
        DirNewCpp(dv,*dir ? dir : "/",&de,false);
      }
    }
  }
  const uint64_t name=reinterpret_cast<uintptr_t>(filename);
  if (!found)
    PrintErrCpp("File not found: \"%s\".\n",1,&name,nullptr);
  else {
    Free(de.full_name);
    if (query) {
      char buf[STR_LEN];
      const uint64_t args[]{name,
          reinterpret_cast<uintptr_t>(StrPrintFlagsCpp(buf,attr_list,de.attr))};
      PrintCpp("%-48ts %s\n",2,args);
    }
  }
  return error;
}

extern "C" void TouchCpp(const char *files_find_mask,const char *attr,
                          const char *fu_flags,uint64_t cdt)
{
  const auto fuf_flags=FileUtilityFlags("+f+F",fu_flags);
  const auto *attr_list=DefineCpp("ST_FILE_ATTRS");
  const bool query=attr && !StrCmpCpp(reinterpret_cast<const uint8_t *>(attr),
                                     reinterpret_cast<const uint8_t *>("+?"));
  auto *tmpde1=FilesFindCpp(files_find_mask,fuf_flags);
  uint64_t error=0;
  for (auto *tmpde=tmpde1;tmpde && !error;tmpde=tmpde->next)
    error=TouchFile(tmpde->full_name,attr,attr_list,cdt,query);
  DirTreeDelCpp(tmpde1);
  if (error)
    RaiseHolyC(error);
}
