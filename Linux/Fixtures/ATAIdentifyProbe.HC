// Terry A. Davis's Kernel/BlkDev/DskATAId.HC and DskATA.HC.
Bool ATADecl(U8 *name,I64 addr,I64 cnt,Bool pub,U8 *file,I64 line,
        U8 *idx="File/System")
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *src=MStrPrint("/Kernel/BlkDev/%s.HC.Z,%d",file,line);
  I64 flags=0;
  if (cnt) flags=1<<Ff_RET1;
  Bool ok=f && f->exe_addr==addr && f->arg_cnt==cnt && !f->import_name &&
        !!(f->type&HTF_PUBLIC)==pub && f->flags==flags &&
        f->idx && !StrCmp(f->idx,idx) &&
        f->src_link && StrMatch(src,f->src_link);
  Free(src);
  return ok;
}

Bool ATARaw(U8 *name,I64 addr)
{
  CHashExport *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  return e && e->type&HTF_IMM && e->val==addr &&
        !HashFind(name,Fs->hash_table,HTT_FUN);
}

I64 ATAEntries()
{
  U0 (*entry)(I64 base0,I64 base1,I64 unit,U8 *msg,CATARep **head,I64 *cnt);
  CATARep *head=NULL,*first;
  I64 cnt=7,bits=0;
  entry=&ATARepEntry;
  (*entry)(0x1F7,0x3F6,0,"First",&head,&cnt);
  first=head;
  if (cnt==8 && head && head->num==8 && head->type==BDT_ATA &&
        head->base0==0x1F0 && head->base1==0x3F4 && !head->unit &&
        !head->irq && !head->next) bits|=1;
  (*entry)(0x177,0x377,0,"Second",&head,&cnt);
  if (cnt==9 && head && head->num==9 && head->type==BDT_ATAPI &&
        head->base0==0x170 && head->base1==0x374 && !head->unit &&
        !head->irq && head->next==first) bits|=2;
  (*entry)(0x170,0x376,1,"Absent",&head,&cnt);
  if (cnt==9 && head && head->num==9 && head->next==first) bits|=4;
  (*entry)(0x1F0,0x3F6,0,"Count",NULL,&cnt);
  if (cnt==10 && ATARepFind(head,8)==first) bits|=8;
  (*entry)(0x101F7,0x103F6,0,"Wide",&head,&cnt);
  if (cnt==11 && head && head->base0==0x101F0 &&
        head->base1==0x103F4 && head->num==11) bits|=16;
  LinkedLstDel(head);
  return bits;
}

I64 ATABootDisc()
{
  Bool (*probe)(CBlkDev *bd),(*all)(CBlkDev *bd),(*base_unit)(CBlkDev *bd);
  CBlkDev bd,*dvd=Let2BlkDev('T');
  I64 bits=0;
  probe=&BootDVDProbe;
  all=&BootDVDProbeAll;
  base_unit=&GetBaseUnit;
  MemCpy(&bd,dvd,sizeof(CBlkDev));
  if ((*probe)(&bd)) bits|=1;
  bd.base0=0x1F0;
  bd.base1=0x3F4;
  if (!(*probe)(&bd)) bits|=2;
  if ((*all)(&bd) && bd.base0==0x170 && !bd.base1 && !bd.unit) bits|=4;
  bd.base0=0x1F0;
  bd.base1=0x3F4;
  if (!(*base_unit)(&bd) && bd.base0==0x170 && !bd.base1 && !bd.unit) bits|=8;
  return bits;
}

U0 ATAIdentifyProbe()
{
  I64 bits=0,raw=0,entries,boot;
  if (ATADecl("ATARep",&ATARep,3,TRUE,"DskATAId",134,"PCI;Info;File/System;Devices")) bits|=1;
  if (ATADecl("ATARepFind",&ATARepFind,2,FALSE,"DskATAId",197,"Install")) bits|=2;
  if (ATADecl("ATAIDDrvs",&ATAIDDrvs,3,TRUE,"DskATAId",207)) bits|=4;
  if (ATADecl("ATAMount",&ATAMount,5,FALSE,"DskATAId",248)) bits|=8;
  if (ATADecl("MountIDEAuto",&MountIDEAuto,0,TRUE,"DskATAId",263)) bits|=16;
  if (ATADecl("ATAPIStartStop",&ATAPIStartStop,3,FALSE,"DskATA",144)) bits|=32;
  if (ATADecl("ATAProbe",&ATAProbe,3,FALSE,"DskATA",376)) bits|=64;
  if (ATADecl("ATAReadBlks",&ATAReadBlks,4,FALSE,"DskATA",353)) bits|=128;
  if (ATADecl("ATAWriteBlks",&ATAWriteBlks,4,FALSE,"DskATA",464)) bits|=256;
  if (ATARaw("BootDVDProbe",&BootDVDProbe)) raw|=1;
  if (ATARaw("BootDVDProbeAll",&BootDVDProbeAll)) raw|=2;
  if (ATARaw("ATARepEntry",&ATARepEntry)) raw|=4;
  if (ATARaw("ATARepExitAllApplications",&ATARepExitAllApplications)) raw|=8;
  if (ATARaw("GetBaseUnit",&GetBaseUnit)) raw|=16;
  entries=ATAEntries;
  boot=ATABootDisc;
  "ATA identify %X %X %X %X DONE\n",bits,raw,entries,boot;
}

ATAIdentifyProbe;
