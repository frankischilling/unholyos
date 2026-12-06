#include "../../Kernel/KernelB.hpp"
#include "../Gr/GrExt.hpp"
#include "../Menu.hpp"

extern "C" void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);
extern "C" void PrintErrCpp(const char *fmt,int64_t argc,const uint64_t *argv,
                            const uintptr_t *frame);
extern "C" uint64_t YorNCpp();
extern "C" uint64_t ScanKeyCpp(int64_t *ch,int64_t *scan_code,uint8_t echo);
extern "C" int64_t GetCharCpp(int64_t *scan_code,uint8_t echo,uint8_t raw_cursor);
extern "C" CTaskSettings *SettingsPushCpp(CTask *task,int64_t flags);
extern "C" void SettingsPopCpp(CTask *task,int64_t flags);
extern "C" bool DocCursorCpp(bool show,CDoc *doc);
extern "C" void DocClearCpp(CDoc *doc,uint8_t clear_holds);
extern "C" bool GrCircleCpp(CDC *dc,int64_t cx,int64_t cy,int64_t radius,
                            int64_t step,uint64_t start,uint64_t length);

namespace {

constexpr uint32_t FAT32_LINK_MASK=0x0FFFFFFF, FAT32_EOC=0x0FFFFFF8;
constexpr uint64_t TAU=0x401921FB54442D18;

// Port of Adam/ABlkDev/DskChk.HC by Terry A. Davis.
bool ChkDskConfirm(bool *_fix,bool *_confirm)
{
  if (*_fix && *_confirm) {
    PrintCpp("Fix ",0,nullptr);
    if (!YorNCpp())
      *_fix=false;
    *_confirm=false;
  }
  return *_fix;
}

class CChkDskLock
{
public:
  explicit CChkDskLock(CDrv *dv) : dv(dv),bd(BlkDevLockTarget(dv->bd)),
    unlock_bd(BlkDevLockOwner(bd)),unlock_dv(DrvLockOwner(dv)) {}
  ~CChkDskLock()
  {
    if (unlock_dv)
      DrvUnlockOwner(dv);
    if (unlock_bd)
      BlkDevUnlockOwner(bd,false);
  }
  CChkDskLock(const CChkDskLock &)=delete;
  CChkDskLock &operator=(const CChkDskLock &)=delete;
private:
  CDrv *dv;
  CBlkDev *bd;
  bool unlock_bd,unlock_dv;
};

bool ChkDskBit(const uint8_t *bits,int64_t c)
{
  return bits[c>>3] & (1U<<(c&7));
}

void ChkDskSet(uint8_t *bits,int64_t c)
{
  bits[c>>3]|=1U<<(c&7);
}

void ChkDskClear(uint8_t *bits,int64_t c)
{
  bits[c>>3]&=~(1U<<(c&7));
}

void ChkDskClusErr(const char *msg,const char *name,int64_t c)
{
  const uint64_t args[]={reinterpret_cast<uintptr_t>(name),uint64_t(c)};
  PrintErrCpp(msg,2,args,nullptr);
}

int64_t ChkDskSize(const CDrv *dv)
{
  if (dv->spc<=0 || dv->spc>128 || dv->drv_offset<0 ||
      dv->data_area<dv->drv_offset || dv->size<=dv->data_area-dv->drv_offset)
    return 0;
  return (dv->size-(dv->data_area-dv->drv_offset))/dv->spc;
}

uint8_t *ChkDskReadMap(CDrv *dv,int64_t size,bool fat32)
{
  if (size<=0 || size>INT64_MAX/int64_t(BLK_SIZE) ||
      (fat32 && size>=FAT32_EOC))
    return nullptr;
  int64_t bytes=fat32 ? size*4 : (size+7)>>3;
  int64_t blocks=(bytes+BLK_SIZE-1)/BLK_SIZE;
  auto *map=CAlloc(blocks*BLK_SIZE+sizeof(uint32_t),CurrentTask()->data_heap);
  if (map && !BlkReadCpp(dv,map,dv->fat1,blocks)) {
    Free(map);
    map=nullptr;
  }
  return map;
}

bool ChkDskFiles(CDrv *dv,CDirEntry *&entries)
{
  char root[]={char(Drv2LetCpp(dv)),':','/',0};
  uint64_t dir_size;
  bool okay=dv->fs_type==FSt_FAT32 ?
    FAT32FilesFind(*dv,dv->root_clus,root,"*",FUF_RECURSE,nullptr,entries,dir_size) :
    RedSeaFilesFind(*dv,dv->root_clus,dv->root_clus,root,"*",FUF_RECURSE,nullptr,entries);
  return okay && DirFilesSort(entries,false);
}

int64_t RedSeaChkDskExtent(CDrv *dv,const char *name,int64_t c,uint64_t len,
                           uint8_t *bits,uint8_t *bits2,int64_t size,int64_t bpc)
{
  int64_t errs=0;
  uint64_t j=len/bpc+(len%bpc!=0);
  for (uint64_t i=0;i<j;i++) {
    uint64_t cluster=uint64_t(c)+i,index=cluster-dv->data_area;
    if (index>uint64_t(size)) {
      ChkDskClusErr("Invalid Clus:%s Clus:%X\n",name,cluster);
      errs++;
      break;
    }
    if (ChkDskBit(bits,index)) {
      ChkDskClusErr("Dbl Alloc:%s Clus:%X\n",name,c+i);
      errs++;
    }
    ChkDskSet(bits,index);
    if (!ChkDskBit(bits2,index)) {
      ChkDskClusErr("UnAlloc:%s Clus:%X\n",name,c+i);
      errs++;
    }
    ChkDskClear(bits2,index);
  }
  return errs;
}

int64_t RedSeaChkDskLst(CDrv *dv,CDirEntry *tmpde1,
                        uint8_t *bits,uint8_t *bits2,int64_t size,int64_t bpc)
{
  int64_t errs=0;
  while (tmpde1) {
    auto *tmpde2=tmpde1->next;
    if (tmpde1->attr&RS_ATTR_DIR && tmpde1->sub)
      errs+=RedSeaChkDskLst(dv,tmpde1->sub,bits,bits2,size,bpc);
    errs+=RedSeaChkDskExtent(dv,tmpde1->full_name,tmpde1->clus,tmpde1->size,
                            bits,bits2,size,bpc);
    DirEntryDelCpp(tmpde1);
    tmpde1=tmpde2;
  }
  return errs;
}

int64_t RedSeaChkDsk(CDrv *dv,bool *_fix,bool *_confirm)
{
  CChkDskLock lock(dv);
  PrintCpp("Scanning...\n",0,nullptr);
  int64_t size=ChkDskSize(dv),bpc=dv->spc*BLK_SIZE,errs=0;
  auto *bits2=ChkDskReadMap(dv,size,false);
  auto *bits=bits2 ? CAlloc((size>>3)+1,CurrentTask()->data_heap) : nullptr;
  CRedSeaDirEntry root[BLK_SIZE/sizeof(CRedSeaDirEntry)];
  CDirEntry *entries=nullptr;
  if (bits && BlkReadCpp(dv,reinterpret_cast<uint8_t *>(root),dv->root_clus,1) &&
      ChkDskFiles(dv,entries)) {
    errs=RedSeaChkDskExtent(dv," RootDir",dv->root_clus,root[0].size,
                           bits,bits2,size,bpc);
    errs+=RedSeaChkDskLst(dv,entries,bits,bits2,size,bpc);
    for (int64_t i=1;i<size;i++)
      if (ChkDskBit(bits2,i)) {
        const uint64_t c=i+dv->data_area;
        PrintWarnCpp("Shouldn't Alloc Clus:%0X\n",1,&c,nullptr);
        errs++;
        if (ChkDskConfirm(_fix,_confirm))
          RedSeaFreeClusCpp(dv,c,1);
      }
  } else {
    DirTreeDelCpp(entries);
    PrintErrCpp("Unable to scan drive\n",0,nullptr,nullptr);
    *_fix=false;
    errs=1;
  }
  Free(bits);
  Free(bits2);
  return errs;
}

int64_t FAT32ChkDskChain(const char *name,int64_t start,uint8_t *bits,
                          uint8_t *chain,const uint32_t *bits2,int64_t size,
                          int64_t &errs)
{
  int64_t i=0,c=start;
  while (0<c && c<FAT32_EOC) {
    if (c>size) {
      ChkDskClusErr("Invalid Clus:%s Clus:%X\n",name,c);
      errs++;
      break;
    }
    bool used=ChkDskBit(bits,c);
    if (used) {
      ChkDskClusErr("Dbl Alloc:%s Clus:%X\n",name,c);
      errs++;
    }
    if (!bits2[c] || used) {
      ChkDskClusErr("UnAlloc:%s Clus:%X\n",name,c);
      errs++;
    }
    if (ChkDskBit(chain,c))
      break;
    ChkDskSet(bits,c);
    ChkDskSet(chain,c);
    c=bits2[c]&FAT32_LINK_MASK;
    i++;
  }
  c=start;
  for (int64_t j=0;j<i;j++) {
    ChkDskClear(chain,c);
    c=bits2[c]&FAT32_LINK_MASK;
  }
  return i;
}

int64_t FAT32ChkDskLst(CDirEntry *tmpde1,uint8_t *bits,uint8_t *chain,
                       const uint32_t *bits2,int64_t size,int64_t bpc)
{
  int64_t errs=0;
  while (tmpde1) {
    auto *tmpde2=tmpde1->next;
    if (tmpde1->attr&RS_ATTR_DIR && tmpde1->sub)
      errs+=FAT32ChkDskLst(tmpde1->sub,bits,chain,bits2,size,bpc);
    int64_t i=FAT32ChkDskChain(tmpde1->full_name,tmpde1->clus,bits,chain,
                               bits2,size,errs)*bpc;
    if (!(tmpde1->attr&RS_ATTR_DIR)) {
      const uint64_t name=reinterpret_cast<uintptr_t>(tmpde1->full_name);
      if (tmpde1->size>i) {
        PrintErrCpp("Alloced File Too Short:%s\n",1,&name,nullptr);
        errs++;
      }
      if (i-bpc>=tmpde1->size) {
        PrintWarnCpp("Alloced File Too Long:%s\n",1,&name,nullptr);
        errs++;
      }
    }
    DirEntryDelCpp(tmpde1);
    tmpde1=tmpde2;
  }
  return errs;
}

int64_t FAT32ChkDsk(CDrv *dv,bool *_fix,bool *_confirm)
{
  CChkDskLock lock(dv);
  PrintCpp("Scanning...\n",0,nullptr);
  int64_t size=ChkDskSize(dv),bpc=dv->spc*BLK_SIZE,errs=0;
  auto *bits2=reinterpret_cast<uint32_t *>(ChkDskReadMap(dv,size,true));
  size_t bytes=(size>>3)+1;
  auto *bits=bits2 ? CAlloc(bytes*2,CurrentTask()->data_heap) : nullptr;
  CDirEntry *entries=nullptr;
  if (bits && ChkDskFiles(dv,entries)) {
    auto *chain=bits+bytes;
    FAT32ChkDskChain(" RootDir",dv->root_clus,bits,chain,bits2,size,errs);
    errs+=FAT32ChkDskLst(entries,bits,chain,bits2,size,bpc);
    // Entry 1 is reserved by FAT32Fmt.
    for (uint64_t i=2;i<uint64_t(size);i++)
      if (bits2[i] && !ChkDskBit(bits,i)) {
        PrintWarnCpp("Shouldn't Alloc Clus:%0X\n",1,&i,nullptr);
        errs++;
        if (ChkDskConfirm(_fix,_confirm))
          FAT32FreeOrphan(*dv,i,bits2[i]);
      }
  } else {
    DirTreeDelCpp(entries);
    PrintErrCpp("Unable to scan drive\n",0,nullptr,nullptr);
    *_fix=false;
    errs=1;
  }
  Free(bits);
  Free(bits2);
  return errs;
}

} // namespace

extern "C" int64_t DskChkCpp(uint8_t drv_let,uint8_t fix_arg,uint8_t confirm_arg)
{
  auto *dv=Let2DrvCpp(drv_let,true);
  if (dv->fs_type!=FSt_REDSEA && dv->fs_type!=FSt_FAT32) {
    PrintErrCpp("File System Not Supported\n",0,nullptr,nullptr);
    return 0;
  }
  auto *old_dir=DirCurCpp(nullptr,nullptr);
  bool fix=fix_arg,confirm=confirm_arg;
  int64_t errs=0;
  if (old_dir && DrvCpp(drv_let)) {
    if (BlkDevLockTarget(dv->bd))
      errs=dv->fs_type==FSt_REDSEA ? RedSeaChkDsk(dv,&fix,&confirm) :
                                   FAT32ChkDsk(dv,&fix,&confirm);
    CdCpp(old_dir,false);
  }
  Free(old_dir);
  if (errs) {
    if (fix)
      PrintCpp("It might be a little better.  ",0,nullptr);
    PrintCpp("Copy files to another partition or CD/DVD, "
             "reformat, and copy back.  Or, copy from a back-up.\n",0,nullptr);
  }
  return errs;
}

namespace {

int64_t RedSeaMapSize(const CDrv *dv)
{
  return ChkDskSize(dv) ? dv->size-(dv->data_area-dv->drv_offset) : 0;
}

int64_t FAT32MapSize(const CDrv *dv)
{
  if (!ChkDskSize(dv))
    return 0;
  return dv->size/dv->spc+(dv->size%dv->spc!=0)-2-
         (dv->data_area-dv->drv_offset);
}

bool DrvMapAllocated(const uint8_t *bitmap,int64_t c,bool fat32)
{
  return fat32 ? reinterpret_cast<const uint32_t *>(bitmap)[c]!=0 :
                 ChkDskBit(bitmap,c);
}

void DrvMapView(CDrv *dv,int64_t s,bool fat32)
{
  // HolyC evaluates the shift in GR_WIDTH-FONT_WIDTH<<1 before subtraction.
  constexpr int64_t h=GR_HEIGHT-3*FONT_HEIGHT,w=GR_WIDTH-(FONT_WIDTH<<1),l=w*h;
  auto *dc=DCAliasCpp(nullptr,nullptr);
  if (!dc)
    return;
  if (SettingsPushCpp(nullptr,0)) {
    WinMaxCpp(CurrentTask());
    WinBorderCpp(true,CurrentTask());
    DocCursorCpp(false,nullptr);
    DocClearCpp(nullptr,false);
    DCFillCpp(nullptr,TRANSPARENT);
    auto *bitmap=ChkDskReadMap(dv,s,fat32);
    if (bitmap) {
      int64_t i=0;
      for (int64_t y=0;y<h;y++) {
        if (ScanKeyCpp(nullptr,nullptr,false))
          break;
        for (int64_t x=0;x<w;x++,i++) {
          int64_t c1=i*(s/l)+i*(s%l)/l;
          uint8_t color=DrvMapAllocated(bitmap,c1,fat32) ? BLUE : WHITE;
          dc->color={{uint8_t(color^TRANSPARENT),ROPB_XOR},{}};
          GrPlotCpp(dc,x,y);
        }
      }
      Free(bitmap);
    }
    GetCharCpp(nullptr,true,false);
    SettingsPopCpp(nullptr,0);
    DCFillCpp(nullptr,TRANSPARENT);
  }
  DCDelCpp(dc);
}

void RedSeaDrvView(CDrv *dv)
{
  DrvMapView(dv,RedSeaMapSize(dv),false);
}

void FAT32DrvView(CDrv *dv)
{
  DrvMapView(dv,FAT32MapSize(dv),true);
}

} // namespace

extern "C" void DrvViewCpp(uint8_t drv_let)
{
  auto *dv=Let2DrvCpp(drv_let,true),*old_dv=CurrentTask()->cur_dv;
  if (DrvCpp(drv_let))
    switch (dv->fs_type) {
      case FSt_REDSEA:
        RedSeaDrvView(dv);
        break;
      case FSt_FAT32:
        FAT32DrvView(dv);
        break;
    }
  DrvCpp(Drv2LetCpp(old_dv));
}

extern "C" void DskViewCpp(uint8_t drv_let)
{
  auto *bd=Let2BlkDevCpp(drv_let,true);
  if (!blkdev.drvs || bd->max_blk<0 || bd->max_blk==INT64_MAX)
    return;
  auto *task=CurrentTask();
  int64_t h=task->pix_width,v=task->pix_height;
  int64_t radius=F64ToI64(F64MulBits(0x3FD999999999999A,
                                    F64FromI64(h<v ? h : v)),0x0C00);
  auto *dc=DCAliasCpp(nullptr,nullptr);
  if (!dc)
    return;
  if (SettingsPushCpp(task,0)) {
    DocCursorCpp(false,nullptr);
    DocClearCpp(nullptr,false);
    DCFillCpp(nullptr,TRANSPARENT);
    dc->color={{BLACK,0},{}};
    GrCircleCpp(dc,h>>1,v>>1,radius,1,0,TAU);

    auto theta=[bd](int64_t blk) {
      return F64DivBits(F64MulBits(F64FromI64(blk),TAU | (1ULL<<63)),
                        F64FromI64(bd->max_blk+1));
    };
    auto x=[h](int64_t r,uint64_t angle) {
      uint64_t offset=F64MulBits(F64FromI64(r),F64CosBits(angle));
      return F64ToI64(F64AddBits(F64FromI64(h>>1),offset),0x0C00);
    };
    auto y=[v](int64_t r,uint64_t angle) {
      uint64_t offset=F64MulBits(F64FromI64(r),F64SinBits(angle));
      return F64ToI64(F64AddBits(F64FromI64(v>>1),offset),0x0C00);
    };
    int64_t j=1;
    for (size_t i=0;i<DRVS_NUM;i++) {
      auto *dv=&blkdev.drvs[i];
      if (bd==dv->bd && dv->fs_type) {
        uint64_t sect_start=theta(dv->drv_offset),
                 sect_end=theta(dv->drv_offset+dv->size);
        dc->color={{BLACK,0},{}};
        GrLineCpp(dc,h>>1,v>>1,x(radius,sect_start),y(radius,sect_start),1,0);
        GrLineCpp(dc,h>>1,v>>1,x(radius,sect_end),y(radius,sect_end),1,0);

        uint64_t letter=Drv2LetCpp(dv),attr=DrvTextAttrGetCpp(letter);
        uint64_t args[]={letter,dv->fs_type,reinterpret_cast<uintptr_t>("ST_DRV_TYPES")};
        dc->color={{uint8_t(attr&15),0},{}};
        GrPrintCpp(dc,0,v-FONT_HEIGHT*j,"%C %-8Z",3,args);
        dc->color.c1={uint8_t(attr>>4),ROPBF_DITHER};
        uint64_t middle=F64MulBits(F64AddBits(sect_start,sect_end),0x3FE0000000000000);
        GrFloodFillCpp(dc,x(radius-4,middle),y(radius-4,middle),false,0,nullptr);
        j++;
      }
    }
    GetCharCpp(nullptr,false,false);
    SettingsPopCpp(task,0);
    DCFillCpp(nullptr,TRANSPARENT);
  }
  DCDelCpp(dc);
}

namespace {

int64_t UnusedMapSpace(CDrv *dv,int64_t l,bool fat32)
{
  int64_t res=0;
  auto *bitmap=ChkDskReadMap(dv,l,fat32);
  if (bitmap) {
    for (int64_t i=0;i<l;i++)
      if (!DrvMapAllocated(bitmap,i,fat32))
        res++;
    Free(bitmap);
  }
  return res*BLK_SIZE*dv->spc;
}

int64_t RedSeaUnusedDrvSpace(CDrv *dv)
{
  return UnusedMapSpace(dv,RedSeaMapSize(dv),false);
}

int64_t FAT32UnusedDrvSpace(CDrv *dv)
{
  return UnusedMapSpace(dv,FAT32MapSize(dv),true);
}

} // namespace

extern "C" int64_t DrvUnusedCpp(uint8_t drv_let)
{
  auto *dv=Let2DrvCpp(drv_let,true);
  auto *old_dir=DirCurCpp(nullptr,nullptr);
  int64_t res=0;
  if (old_dir) {
    bool usable=DrvCpp(drv_let);
    switch (dv->fs_type) {
      case FSt_REDSEA:
        if (usable)
          res=RedSeaUnusedDrvSpace(dv);
        break;
      case FSt_FAT32:
        if (usable)
          res=FAT32UnusedDrvSpace(dv);
        break;
      default:
        // The reference DrvUnused reports this again after Drv.
        PrintErrCpp("File System Not Supported\n",0,nullptr,nullptr);
    }
    CdCpp(old_dir,false);
    Free(old_dir);
  }
  return res;
}
