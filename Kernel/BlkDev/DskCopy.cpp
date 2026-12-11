#include "../KernelB.hpp"

extern "C" void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);
static void CopyPrint(const char *f1,const char *f2)
{
  uint64_t args[]{reinterpret_cast<uintptr_t>(f1),
                  reinterpret_cast<uintptr_t>(f2)};
  PrintCpp("Copying %s to %s\n",2,args);
}

static bool CopySingleZ(const char *f1,const char *f2)
{
  size_t size;
  uint64_t attr=0,date;
  CDirEntry de;
  if (FileFindCpp(f1,&de,FUF_JUST_FILES)) {
    Free(de.full_name);
    auto *file_buf=FileReadCpp(f1,&size,&attr);
    attr=FileAttrCpp(f2,attr);
    if (file_buf) {
      CopyPrint(f1,f2);
      MemCpy(&date,&de.datetime,sizeof(date));
      auto c=FileWriteCpp(f2,file_buf,size,date,attr);
      Free(file_buf);
      return c!=0;
    }
  }
  FileNotFoundError(f1);
  return false;
}

constexpr int64_t COPY_BUF_BLKS=0x80;

bool CopySingle(const char *f1,const char *f2,bool dvd_align)
{
  if (!f1 || !f2)
    return false;
  auto &task=*CurrentTask();
  auto *absf1=FileNameAbs(f1,task),*absf2=FileNameAbs(f2,task);
  bool valid=absf1 && absf2 &&
      StrCmpCpp(reinterpret_cast<uint8_t *>(absf1),
                reinterpret_cast<uint8_t *>(absf2));
  Free(absf1);
  Free(absf2);
  if (!valid)
    return false;
  auto attr1=FileAttrCpp(f1,0),attr2=FileAttrCpp(f2,0);
  if (attr1!=attr2)
    return CopySingleZ(f1,f2);
  auto *buf=MAlloc(COPY_BUF_BLKS*BLK_SIZE,task.data_heap);
  if (!buf)
    return false;
  auto *in_file=FOpenCpp(f1,attr1 & RS_ATTR_CONTIGUOUS ? "rc" : "r",0);
  bool res=false;
  if (in_file) {
    auto size=FSizeCpp(in_file);
    int64_t cnt=size/BLK_SIZE+(size%BLK_SIZE!=0);
    auto *out_file=FOpen(f2,attr2 & RS_ATTR_CONTIGUOUS ? "wc" : "w",cnt,dvd_align);
    if (out_file) {
      CopyPrint(f1,f2);
      while (cnt>0) {
        auto n=cnt>COPY_BUF_BLKS ? COPY_BUF_BLKS : cnt;
        if (!FBlkReadCpp(in_file,buf,FFB_NEXT_BLK,n) ||
            !FBlkWriteCpp(out_file,buf,FFB_NEXT_BLK,n))
          break;
        cnt-=n;
      }
      res=!cnt;
      if (res) {
        out_file->flags|=FF_USE_OLD_DATETIME;
        out_file->de.datetime=in_file->de.datetime;
        out_file->de.size=size;
        out_file->de.attr=FileAttrCpp(f2,in_file->de.attr);
      }
      FCloseCpp(out_file);
    } else
      FileNotFoundError(f2);
    FCloseCpp(in_file);
  } else
    FileNotFoundError(f1);
  Free(buf);
  return res;
}

extern "C" uint64_t CopySingleCpp(const char *f1,const char *f2)
{
  return CopySingle(f1,f2,false);
}

static int64_t DelChecked(const char *mask,uint8_t make_mask,
                          uint8_t del_dir,uint8_t print_msg,bool *bad_drive)
{
  int64_t res = 0;
  if (auto *dirc = DirContextNewChecked(mask,make_mask,false,false,bad_drive)) {
    res = dirc->dv->fs_type==FSt_FAT32?
        FAT32FilesDel(*dirc->dv,CurrentTask()->cur_dir,dirc->mask,0,del_dir,print_msg):
        RedSeaFilesDel(*dirc->dv,CurrentTask()->cur_dir,dirc->mask,0,del_dir,print_msg);
    DirContextDelCpp(dirc, true);
  }
  return res;
}

extern "C" int64_t DelCpp(const char *mask,uint8_t make_mask,
                           uint8_t del_dir,uint8_t print_msg)
{
  return DelChecked(mask,make_mask,del_dir,print_msg,nullptr);
}

extern "C" int64_t DelGuestCpp(const char *mask,uint8_t make_mask,
                                uint8_t del_dir,uint8_t print_msg)
{
  bool bad_drive=false;
  auto res=DelChecked(mask,make_mask,del_dir,print_msg,&bad_drive);
  if (bad_drive)
    RaiseHolyC(0x767244); // Drv
  return res;
}
