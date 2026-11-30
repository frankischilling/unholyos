#include "../../Kernel/KernelB.hpp"
#include "../../Compiler/CompilerA.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "../Opt/Boot/DskISORedSea.hpp"

extern "C" int64_t GetCharCpp(int64_t *scan_code,uint8_t echo,uint8_t raw_cursor);
extern "C" int64_t GetI64Cpp(const char *msg,int64_t dft,int64_t lo,int64_t hi);
extern "C" uint64_t YorNCpp();
extern "C" int64_t ATARepCpp(uint8_t pmt,uint8_t just_ide,CATARep **head);
extern "C" CATARep *ATARepFindCpp(CATARep *head,int64_t needle_num);
extern "C" int64_t DskPrtCpp(uint8_t drv_let,int64_t argc,const uint64_t *argv);

static void MountPorts(int64_t type,uint8_t boot_drv_let,char *base0_buf,
                        char *base1_buf,int64_t &unit)
{
  CATARep *head=nullptr;
  auto num_hints=ATARepCpp(true,false,&head);
  int64_t base0;
  if (type==BDT_ATAPI && boot_drv_let)
    PutS("<ENTER> to use booted CD/DVD\n");
  do {
    if (num_hints)
      PutS("Enter dev number or\nport with $PURPLE$0x$FG$ prefix.\n"
           "I/O Port Base0:\n");
    else
      PutS("Include $PURPLE$0x$FG$ prefix.\nI/O Port Base0:\n");
    GetSCpp(base0_buf,STR_LEN,true);
    base0=Str2I64Cpp(base0_buf,10,nullptr);
  } while (!base0 && (type!=BDT_ATAPI || !boot_drv_let));

  auto *tmpha=ATARepFindCpp(head,base0);
  if (tmpha) {
    const uint64_t ports[]={uint64_t(tmpha->base0),uint64_t(tmpha->base1)};
    StrPrintJoin(base0_buf,"0x%X",1,ports);
    StrPrintJoin(base1_buf,"0x%X",1,ports+1);
    unit=tmpha->unit;
  } else if (type!=BDT_ATAPI || *base0_buf) {
    if (type==BDT_ATAPI)
      MemCpy(base1_buf,"0",2);
    else
      do {
        PutS("I/O Port Base1:\n");
        GetSCpp(base1_buf,STR_LEN,true);
      } while (!Str2I64Cpp(base1_buf,10,nullptr));
    do {
      PutS("\t$PURPLE$0$FG$=Master\n\t$PURPLE$1$FG$=Slave\nUnit:");
      unit=GetCharCpp(nullptr,true,false)-'0';
    } while (unit<0 || unit>1);
    PutS("\n");
  }
  while (head) {
    auto *next=head->next;
    Free(head);
    head=next;
  }
}

extern "C" uint64_t Mount2Cpp(uint8_t boot_drv_let,CDoc *_doc,uint8_t caller_is_prtdsk)
{
  int64_t cnt,total=0;
  uint8_t res=0;
  if (boot_drv_let)
    boot_drv_let=Let2LetCpp(boot_drv_let);
  do {
    cnt=0;
    if (!_doc)
      DrvRepCpp();
    PutS("\n****** Mount Drives ******\n"
         "$GREEN$A$FG$-$GREEN$B$FG$ are RAM drives.\n"
         "$GREEN$C$FG$-$GREEN$L$FG$ are ATA hard drives.\n"
         "$GREEN$M$FG$-$GREEN$P$FG$ are ISO file read drives.\n"
         "$GREEN$Q$FG$-$GREEN$S$FG$ are ISO file write drives.\n"
         "$GREEN$T$FG$-$GREEN$Z$FG$ are ATAPI CD/DVD drives.\n"
         "\nDrive Letter ($PURPLE$<ENTER>$FG$ to exit):");
    int64_t ch=GetCharCpp(nullptr,true,false);
    PutS("\n");
    uint8_t drv_let=ch?Let2LetCpp(ch):0;
    int64_t type=drv_let?Let2BlkDevTypeCpp(drv_let):BDT_NULL;
    if (!type)
      continue;
    auto *doc=_doc?_doc:DocNewCpp(nullptr,nullptr);
    if (!doc)
      return res;
    if (!_doc)
      DocPrintCpp(doc,"CBlkDev *bd;\n",0,nullptr);

    char blks_buf[STR_LEN]{},addr_buf[STR_LEN]{},
         base0_buf[STR_LEN]{},base1_buf[STR_LEN]{};
    char *filename=nullptr;
    int64_t unit=0,prt_num=INT64_MIN;
    bool whole_drv=false,make_free=!_doc;
    switch (type) {
      case BDT_RAM:
        PutS("Addr of RAM disk ($PURPLE$<ENTER>$FG$ to MAlloc):");
        GetSCpp(addr_buf,STR_LEN,true);
        [[fallthrough]];
      case BDT_ISO_FILE_WRITE:
        PutS("Blks of 512 bytes:");
        GetSCpp(blks_buf,STR_LEN,true);
        break;
      case BDT_ISO_FILE_READ: {
        auto *entered=GetStrCpp("File Name:",nullptr,0);
        if (entered && *entered)
          filename=FileNameAbs(entered,*CurrentTask());
        Free(entered);
        break;
      }
      case BDT_ATA:
        prt_num=GetI64Cpp("Partition Num (Default=All):",prt_num,INT64_MIN,INT64_MAX);
        [[fallthrough]];
      case BDT_ATAPI:
        MountPorts(type,boot_drv_let,base0_buf,base1_buf,unit);
        break;
    }
    if (type==BDT_ISO_FILE_READ && !filename) {
      if (!_doc)
        DocDelCpp(doc);
      return res;
    }
    const uint64_t slot[]={drv_let,uint64_t(type),uint64_t(unit)};
    DocPrintCpp(doc,"bd=BlkDevNextFreeSlot('%C',%d);bd->unit=%d;\n",3,slot);
    switch (type) {
      case BDT_RAM: {
        const uint64_t addr[]={reinterpret_cast<uintptr_t>(*addr_buf?addr_buf:"0")};
        DocPrintCpp(doc,"bd->RAM_dsk=%s;\n",1,addr);
        [[fallthrough]];
      }
      case BDT_ISO_FILE_WRITE: {
        const uint64_t blocks[]={reinterpret_cast<uintptr_t>(*blks_buf?blks_buf:"0")};
        DocPrintCpp(doc,"bd->max_blk=(%s)-1;\n",1,blocks);
        DocPrintCpp(doc,"bd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;\n",0,nullptr);
        break;
      }
      case BDT_ISO_FILE_READ: {
        const uint64_t file[]={reinterpret_cast<uintptr_t>(filename)};
        DocPrintCpp(doc,"bd->file_dsk_name=AStrNew(\"%s\");\n",1,file);
        DocPrintCpp(doc,"bd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;\n",0,nullptr);
        Free(filename);
        break;
      }
      case BDT_ATA:
      case BDT_ATAPI:
        if (type==BDT_ATAPI && !*base0_buf) {
          DocPrintCpp(doc,"GetBaseUnit(bd);\n",0,nullptr);
          if (drv_let==boot_drv_let)
            make_free=true;
        } else {
          const uint64_t ports[]={reinterpret_cast<uintptr_t>(base0_buf),
                                  reinterpret_cast<uintptr_t>(base1_buf)};
          DocPrintCpp(doc,"bd->base0=%s;bd->base1=%s;\n",2,ports);
        }
        if (type==BDT_ATA && caller_is_prtdsk) {
          PutS("\nReformat WHOLE drive!");
          whole_drv=YorNCpp();
        }
        break;
    }
    const uint64_t opts[]={uint64_t(prt_num),whole_drv,make_free};
    if (!_doc && type==BDT_ISO_FILE_READ)
      DocPrintCpp(doc,"I64 mount_cnt=BlkDevAdd(bd,%d,%d,%d);\n"
                      "if (!mount_cnt) BlkDevDel(bd);\nmount_cnt;\n",3,opts);
    else
      DocPrintCpp(doc,"BlkDevAdd(bd,%d,%d,%d);\n",3,opts);
    if (_doc)
      cnt++;
    else {
      auto result=ExeDoc(*doc);
      DocDelCpp(doc);
      cnt=DocResult(result);
      if (cnt && whole_drv) {
        auto *dv=Let2DrvCpp(drv_let,false);
        if (dv && dv->bd && dv->bd->type==BDT_ATA && dv->bd->first_drv_let==drv_let &&
            dv->fs_type==FSt_REDSEA && !dv->spc) {
          dv->bd->flags&=~BDF_READ_ONLY;
          res=drv_let;
          const uint64_t size[]={F64FromI64(1)};
          DskPrtCpp(drv_let,1,size);
        }
      }
    }
    total+=cnt;
  } while ((cnt && !caller_is_prtdsk) || (!total && _doc));
  return res;
}

// Port of Adam/ABlkDev/Mount.HC by Terry A. Davis.
extern "C" uint64_t MountCpp(uint8_t caller_is_prtdsk)
{
  return Mount2Cpp(0,nullptr,caller_is_prtdsk);
}

extern "C" void UnmountCpp(uint8_t drv_let)
{
  BlkDevDelCpp(Let2BlkDevCpp(drv_let,true));
}

extern "C" uint64_t MountFileCpp(const char *filename)
{
  if (!filename || !adam_task)
    return 0;
  auto *with_ext=ExtDftCpp(filename,"ISO.C");
  auto *absolute=with_ext?FileNameAbs(with_ext,*CurrentTask()):nullptr;
  Free(with_ext);
  auto *name=absolute?StrNew(absolute,adam_task->data_heap):nullptr;
  Free(absolute);
  if (!name)
    return 0;
  auto *bd=BlkDevNextFreeSlot('M',BDT_ISO_FILE_READ);
  if (!bd) {
    Free(name);
    return 0;
  }
  // System area, volume descriptors, boot catalog and stage-one loader.
  bd->drv_offset=ISO_DRV_OFFSET;
  bd->file_dsk_name=reinterpret_cast<uint8_t *>(name);
  if (BlkDevAddCpp(bd,INT64_MIN,true,false)==1)
    return bd->first_drv_let;
  {
    CMemLock mount(mount_flags);
    if (bd->bd_signature!=BD_SIGNATURE_VAL &&
        bd->file_dsk_name==reinterpret_cast<uint8_t *>(name))
      MemSet(bd,0,sizeof(*bd));
  }
  Free(name);
  return 0;
}
