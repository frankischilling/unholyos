#assert sizeof(CATARep)==56
#assert offset(CATARep.irq)==48

I64 ATAReportList(Bool just_ide)
{
  CATARep *head=NULL,*ata,*atapi,*next,*hd,*dvd,extra;
  I64 cnt=ATARep(FALSE,just_ide,&head),res=0;
  if (cnt==2) res|=1;
  ata=ATARepFind(head,1);
  atapi=ATARepFind(head,2);
  if (ata && ata->type==BDT_ATA && ata->base0==0x1F0 &&
      ata->base1==0x3F4 && !ata->unit && !ata->irq) res|=2;
  if (atapi && atapi->type==BDT_ATAPI && atapi->base0==0x170 &&
      atapi->base1==0x374 && !atapi->unit && !atapi->irq) res|=4;
  if (ata && atapi && head==atapi && atapi->next==ata && !ata->next &&
      !ATARepFind(head,3)) res|=8;
  if (ata && atapi && ATAIDDrvs(head,&hd,&dvd)==atapi && hd==ata && dvd==atapi)
    res|=16;
  MemSet(&extra,0,sizeof(CATARep));
  extra.next=head;
  extra.type=BDT_ATAPI;
  extra.base0=0x1E8;
  if (atapi && ATAIDDrvs(&extra,NULL,&dvd)==atapi && dvd==atapi)
    res|=32;
  extra.type=BDT_ATA;
  extra.unit=1;
  if (ata && ATAIDDrvs(&extra,&hd,NULL)==atapi && hd==ata)
    res|=64;
  extra.unit=0;
  if (ATAIDDrvs(&extra,&hd,&dvd)==atapi && hd==&extra && dvd==atapi)
    res|=128;
  while (head) {
    next=head->next;
    Free(head);
    head=next;
  }
  return res;
}

I64 ATAReportCommands(CBlkDev *dvd)
{
  I64 bits=0;
  CDrv *dv=Let2Drv('T',FALSE);
  U8 before[BLK_SIZE],after[BLK_SIZE];
  F64 stopped;
  if (ATAProbe(0x1F0,0x3F4,0)==BDT_ATA &&
      ATAProbe(0x170,0x374,0)==BDT_ATAPI)
    bits|=1;
  if (ATAProbe(0x1F0,0x3F4,1)==BDT_NULL &&
      ATAProbe(0x170,0x374,1)==BDT_NULL)
    bits|=2;
  if (dvd && dv && BlkRead(dv,before,dv->drv_offset,1)) {
    if (ATAPIStartStop(dvd,tS+5.0,FALSE))
      bits|=4;
    stopped=dvd->last_time;
    Sleep(20);
    if (ATAPIStartStop(dvd,0,TRUE) && stopped>0 &&
        dvd->last_time>stopped && dvd->last_time<=tS &&
        BlkRead(dv,after,dv->drv_offset,1) && !MemCmp(before,after,BLK_SIZE))
      bits|=8;
  }
  return bits;
}

U0 ATAReportProbe()
{
  CBlkDev *dvd=Let2BlkDev('T',FALSE);
  I64 ide,pci,res=0;
  if (dvd && BlkDevLock(dvd)) res|=1;
  ide=ATAReportList(TRUE);
  pci=ATAReportList(FALSE);
  if (res&1) {
    if (!BlkDevLock(dvd)) res|=2;
    BlkDevUnlock(dvd);
  }
  "ATA report %02X %02X %02X %02X DONE\n",ide,pci,res,ATAReportCommands(dvd);
}
ATAReportProbe;
