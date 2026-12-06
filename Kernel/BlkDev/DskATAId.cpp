#include "../KernelB.hpp"

extern "C" void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);
extern "C" int64_t GetCharCpp(int64_t *scan_code,uint8_t echo,uint8_t raw_cursor);

bool BootDVDProbe(const CBlkDev &bd)
{
  const uint64_t ports[]={bd.base0,bd.base1,bd.unit};
  PrintCpp("Port: %04X,%04X Unit: %02X  ",3,ports);
  if (ATAProbe(bd)==BDT_ATAPI) {
    PutS(" ATAPI");
    if (ATAPIStartStop(bd,true)) {
      PutS(" Started");
      uint8_t sector[DVD_BLK_SIZE];
      size_t offset=(SYS_BOOT_SRC>>16)*BLK_SIZE;
      uintptr_t image=reinterpret_cast<uintptr_t>(SYS_KERNEL)-BIN_HEADER_SIZE;
      size_t date_offset=reinterpret_cast<uintptr_t>(SYS_COMPILE_TIME)-image;
      uint64_t expected;
      __builtin_memcpy(&expected,SYS_COMPILE_TIME,sizeof(expected));
      if (offset<DVD_BLK_SIZE)
        for (unsigned retry=0;retry<2;retry++) {
          if (ATAPIReadBlks2(bd,sector,SYS_BOOT_BLK,1)) {
            uint64_t compile_time;
            __builtin_memcpy(&compile_time,sector+offset+date_offset,sizeof(compile_time));
            if (compile_time==expected) {
              PutS(" Found\n");
              return true;
            }
            PutS(" Read");
          } else
            PutS(" NoRead");
        }
    }
  }
  PutS(" Nope\n");
  return false;
}

static bool BootDVDProbeChannel(CBlkDev &bd, uint16_t base0)
{
  bd.base0 = base0;
  for (bd.unit = 0; bd.unit < 2; bd.unit++)
    if (BootDVDProbe(bd))
      return true;
  return false;
}

bool BootDVDProbeAll(CBlkDev &bd)
{
  bd.base1=0;
  for (unsigned subclass = 0; subclass < 256; subclass++) {
    for (unsigned i = 0; i <= UINT16_MAX; i++) {
      int32_t pci = PCIClassFind(0x010100 | subclass, i);
      if (pci < 0)
        break;
      uint8_t bus = pci >> 16, device = pci >> 8, function = pci;
      const uint64_t address[]={subclass,bus,device,function};
      PrintCpp("Subcode:0x%X Bus:0x%X Dev:0x%X Fun:0x%X\n",4,address);
      constexpr uint8_t bars[]{0x10, 0x18};
      for (uint8_t reg : bars) {
        uint32_t cmd = PCIReadU32(bus, device, function, reg);
        uint32_t ctrl = PCIReadU32(bus, device, function, reg + 4);
        if ((cmd & 1) && (ctrl & 1) && (cmd & ~7U) && cmd <= UINT16_MAX &&
            ctrl <= UINT16_MAX &&
            BootDVDProbeChannel(bd, cmd & ~7U))
          return true;
      }
    }
  }
  return BootDVDProbeChannel(bd, 0x1F0) || BootDVDProbeChannel(bd, 0x170);
}

static void ATARepEntry(uint16_t base0,uint16_t base1,uint8_t unit,
                        const char *msg,CATARep **_head,int64_t &num_hints)
{
  CBlkDev bd{};
  bd.base0=base0&~7;
  bd.base1=base1&~3;
  bd.unit=unit;
  uint32_t type=ATAProbe(bd);
  if (!type)
    return;
  const uint64_t num[]={uint64_t(++num_hints),uint64_t(num_hints)};
  PrintCpp("\n$PURPLE$ $BT+X,\"%d\",LM=\"%d\\n\"$$FG$$LM,4$",2,num);
  PutS(type==BDT_ATA?"$RED$Hard Drive   $LTBLUE$ATA   ":
                     "$RED$CD/DVD Drive $LTBLUE$ATAPI ");
  const uint64_t label[]={reinterpret_cast<uintptr_t>(msg)};
  PrintCpp("%s$FG$\n",1,label);
  if (bd.base0==blkdev.ins_base0 && unit==blkdev.ins_unit)
    PutS("$PURPLE$(Drive originally installed from.)$FG$\n");
  const uint64_t ports[]={bd.base0,bd.base1,unit};
  PrintCpp("Base0:0x%04X Base1:0x%04X Unit:%d$LM,0$\n",3,ports);
  if (_head) {
    auto *tmpha=reinterpret_cast<CATARep *>(CAlloc(sizeof(CATARep),CurrentTask()->data_heap));
    if (tmpha) {
      tmpha->next=*_head;
      *_head=tmpha;
      tmpha->num=num_hints;
      tmpha->type=type;
      tmpha->base0=bd.base0;
      tmpha->base1=bd.base1;
      tmpha->unit=unit;
    }
  }
}

static bool ATARepExitAllApplications()
{
  PutS("\nWe're going to probe hardware.\n"
       "$RED$Exit all other applications.$FG$\n"
       "Press '$PURPLE$p$FG$' to probe or '$PURPLE$s$FG$' to skip.\n");
  auto ch=GetCharCpp(nullptr,false,false);
  return ch=='s' || ch=='S';
}

// Port of the ATA report in Kernel/BlkDev/DskATAId.HC by Terry A. Davis.
extern "C" int64_t ATARepCpp(uint8_t pmt,uint8_t just_ide,CATARep **_head)
{
  static_assert(BLKDEVS_NUM<=64);
  if (_head) *_head=nullptr;
  if (pmt && ATARepExitAllApplications())
    return 0;

  uint64_t unlock_flags=0;
  for (size_t i=0;i<BLKDEVS_NUM;i++)
    if (blkdev.blkdevs[i].bd_signature==BD_SIGNATURE_VAL &&
        BlkDevLockCpp(&blkdev.blkdevs[i]))
      unlock_flags|=uint64_t(1)<<i;

  int64_t cnt=0,num_hints=0;
  auto report=[&](uint32_t base0,uint32_t base1,const char *name) {
    ATARepEntry(base0,base1,0,name,_head,num_hints);
    ATARepEntry(base0,base1,1,name,_head,num_hints);
  };
  if (!just_ide)
    for (uint64_t k=0;k<256;k++) {
      for (uint32_t i=0;i<=UINT16_MAX;i++) {
        int32_t pci=PCIClassFind(0x010100+k,i);
        if (pci<0)
          break;
        uint8_t bus=pci>>16,dev=pci>>8,fun=pci;
        const uint64_t args[]={k,bus,dev,fun};
        PrintCpp("\nSubcode:0x%X Bus:0x%X Dev:0x%X Fun:0x%X\n",4,args);
        cnt++;
        uint32_t d1=PCIReadU32(bus,dev,fun,0x10);
        uint32_t d2=PCIReadU32(bus,dev,fun,0x14);
        if ((d1&1) && (d2&1) && (d1&~7U) && d1<=UINT16_MAX && d2<=UINT16_MAX)
          report(d1,d2,"Primary IDE");
        else
          report(0x1F0,0x3F6,"Primary IDE");
        d1=PCIReadU32(bus,dev,fun,0x18);
        d2=PCIReadU32(bus,dev,fun,0x1C);
        if ((d1&1) && (d2&1) && (d1&~7U) && d1<=UINT16_MAX && d2<=UINT16_MAX)
          report(d1,d2,"Secondary IDE");
        else
          report(0x170,0x376,"Secondary IDE");
      }
    }
  if (!cnt) {
    report(0x1F0,0x3F6,"Primary IDE");
    report(0x170,0x376,"Secondary IDE");
  }
  PutS("\n\n");
  for (size_t i=0;i<BLKDEVS_NUM;i++)
    if (unlock_flags&(uint64_t(1)<<i))
      BlkDevUnlockCpp(&blkdev.blkdevs[i],false);
  return num_hints;
}

extern "C" CATARep *ATARepFindCpp(CATARep *head,int64_t needle_num)
{
  while (head) {
    if (head->num==needle_num)
      return head;
    head=head->next;
  }
  return nullptr;
}

extern "C" CATARep *ATAIDDrvsCpp(CATARep *head,CATARep **_ata_drv,
                                CATARep **_atapi_drv)
{
  CATARep *res=nullptr,*ata_drv=nullptr,*atapi_drv=nullptr;
  auto *bd=Let2BlkDevCpp(':',false);
  bool ins_found=false;
  for (auto *tmpha=head;tmpha;tmpha=tmpha->next) {
    if (!res && bd && bd->type==tmpha->type &&
        bd->base0==tmpha->base0 && bd->unit==tmpha->unit) {
      if (bd->type==BDT_ATAPI)
        res=atapi_drv=tmpha;
      else if (bd->type==BDT_ATA && bd->base1==tmpha->base1)
        res=ata_drv=tmpha;
    }
    if (!res || res->type!=tmpha->type) {
      if (tmpha->type==BDT_ATA) {
        if (!ata_drv || tmpha->unit<ata_drv->unit ||
            (tmpha->unit==ata_drv->unit && tmpha->num<ata_drv->num))
          ata_drv=tmpha;
      } else if (tmpha->type==BDT_ATAPI) {
        if (!atapi_drv || (!ins_found && (tmpha->unit<atapi_drv->unit ||
            (tmpha->unit==atapi_drv->unit && tmpha->num<atapi_drv->num))))
          atapi_drv=tmpha;
      }
    }
    if (tmpha->type==BDT_ATAPI && bd && bd->type==BDT_ATA &&
        tmpha->base0==blkdev.ins_base0 && tmpha->unit==blkdev.ins_unit &&
        !ins_found) {
      atapi_drv=tmpha;
      ins_found=true;
    }
  }
  if (_ata_drv) *_ata_drv=ata_drv;
  if (_atapi_drv) *_atapi_drv=atapi_drv;
  return res;
}

extern "C" CBlkDev *ATAMountCpp(uint8_t first_drv_let,int64_t type,int64_t base0,
                               int64_t base1,int64_t unit)
{
  if (first_drv_let<'A' || first_drv_let>='A'+DRVS_NUM ||
      (type!=BDT_ATA && type!=BDT_ATAPI) || unit<0 || unit>1)
    return nullptr;
  auto *res=BlkDevNextFreeSlot(first_drv_let,type);
  if (!res)
    return nullptr;
  res->unit=unit;
  res->base0=base0;
  res->base1=base1;
  return BlkDevAddCpp(res,INT64_MIN,false,false)?res:nullptr;
}

extern "C" int64_t MountIDEAutoCpp()
{
  int64_t res=0;
  CATARep *head=nullptr,*ata_drv=nullptr,*atapi_drv=nullptr;
  ATARepCpp(false,true,&head);
  ATAIDDrvsCpp(head,&ata_drv,&atapi_drv);
  if (ata_drv && ATAMountCpp(blkdev.first_hd_drv_let,BDT_ATA,
                             ata_drv->base0,ata_drv->base1,ata_drv->unit))
    res++;
  if (atapi_drv && ATAMountCpp(blkdev.first_dvd_drv_let,BDT_ATAPI,
                               atapi_drv->base0,atapi_drv->base1,atapi_drv->unit))
    res++;
  for (auto *tmpha=head;tmpha;tmpha=tmpha->next)
    if (tmpha!=ata_drv && tmpha!=atapi_drv) {
      if (tmpha->type==BDT_ATA && ATAMountCpp(blkdev.first_hd_drv_let,BDT_ATA,
                                              tmpha->base0,tmpha->base1,tmpha->unit))
        res++;
      else if (tmpha->type==BDT_ATAPI && ATAMountCpp(blkdev.first_dvd_drv_let,
               BDT_ATAPI,tmpha->base0,tmpha->base1,tmpha->unit))
        res++;
    }
  LinkedLstDelCpp(head);
  blkdev.mount_ide_auto_cnt=res;
  return res;
}
