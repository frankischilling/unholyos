#assert sizeof(CATARep)==56
#assert offset(CATARep.irq)==48

I64 ATAReportList(Bool just_ide)
{
  CATARep *head=NULL,*ata,*atapi,*next;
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
  while (head) {
    next=head->next;
    Free(head);
    head=next;
  }
  return res;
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
  "ATA report %02X %02X %02X DONE\n",ide,pci,res;
}
ATAReportProbe;
