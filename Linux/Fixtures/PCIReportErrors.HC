// Use a temporary PCI_DEV_FILE for Terry A. Davis's Adam/DevInfo.HC.
U0 PCIReportErrors()
{
  I64 letter=DrvNextFreeLet('A'),boot=blkdev.boot_drv_let,bits=0,error=0;
  I64 vendor=PCIReadU16(0,0,0,0),id=PCIReadU16(0,0,0,2);
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U8 *disk=CAlloc(256*BLK_SIZE),*saved=DirCur,*text,storage[BLK_SIZE];
  CArcCompress *arc=storage;
  CDrv *dv;
  CPCIDev *head=&dev.pci_head,*next=head->next,*last=head->last,*p;
  CDoc *old=Fs->put_doc,*doc=DocNew;
  Bool old_raw=Raw(FALSE);
  U64 page=mem_page_size;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  write=&RedSeaFileWrite;
  bd->max_blk=255;
  bd->RAM_dsk=disk;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
  dv=Fs->cur_dv;
  if (dv->bd!=bd || bd->type!=BDT_RAM) throw('Drv');
  if (!DirMk("Misc") || !Cd("Misc")) throw('File');
  doc->flags|=DOCF_NO_CURSOR;
  Fs->put_doc=doc;
  QueInit(head);
  blkdev.boot_drv_let=letter;
  try {
    PCIRep;
    text=DocSave(doc);
    if (StrMatch("You don't have the PCI device file.",text) &&
          head->next==head && head->last==head) bits|=1;
    Free(text);
    DocClear(doc);
    MemSet(storage,0,sizeof(storage));
    arc->compressed_size=sizeof(CArcCompress);
    arc->compression_type=255;
    if ((*write)(dv,Fs->cur_dir,"PCIDevices.DD.Z",storage,
          sizeof(CArcCompress),Now,RS_ATTR_COMPRESSED)) {
      try {
        PCIRep;
      } catch {
        error=Fs->except_ch;
        Fs->catch_except=TRUE;
      }
      if (error=='Compress') bits|=2;
      if (head->next==head && head->last==head &&
            !dv->owning_task && !bd->owning_task) bits|=4;
      Del("PCIDevices.DD.Z",,,FALSE);
    }
    DocClear(doc);
    text=MStrPrint(";test\n%04X\tFirst\n\t%04X\tChip\n%04X\tLater\n"
                   "\t%04X\tOther\n",vendor,id,vendor,id);
    FileWrite("PCIDevices.DD.Z",text,StrLen(text));
    Free(text);
    PCIRep;
    text=DocSave(doc);
    p=head->next;
    if (p!=head && p->last==head && head->last->next==head &&
          p->vendor==vendor && p->dev_id==id) bits|=8;
    if (p!=head && !StrCmp(p->vendor_str,"First") &&
          !StrCmp(p->dev_id_str,"Chip")) bits|=16;
    if (StrMatch("First",text) && StrMatch("Chip",text) &&
          !StrMatch("Later",text)) bits|=32;
    Free(text);
    DocClear(doc);
    Del("PCIDevices.DD.Z",,,FALSE);
    PCIRep;
    text=DocSave(doc);
    if (StrMatch("You don't have the PCI device file.",text) &&
          head->next==p) bits|=64;
    Free(text);
    DocClear(doc);
    FileWrite("PCIDevices.DD.Z","",0);
    PCIRep;
    text=DocSave(doc);
    if (StrMatch("First",text) && StrMatch("Chip",text) &&
          head->next==p && !dv->owning_task && !bd->owning_task) bits|=128;
    Free(text);
    DocClear(doc);
    mem_page_size=1<<30;
    MemPageRep;
    mem_page_size=page;
    text=DocSave(doc);
    if (StrMatch("1GIG$$FG$$ pages",text)) bits|=256;
    Free(text);
    DocClear(doc);
    mem_page_size=1<<21;
    MemPageRep;
    mem_page_size=page;
    text=DocSave(doc);
    if (StrMatch("2MEG$$FG$$ pages",text)) bits|=512;
    Free(text);
  } catch {
    Fs->catch_except=TRUE;
  }
  mem_page_size=page;
  blkdev.boot_drv_let=boot;
  Fs->put_doc=old;
  Raw(old_raw);
  DocDel(doc);
  while ((p=head->next)!=head) {
    QueRem(p);
    Free(p->vendor_str);
    Free(p->dev_id_str);
    Free(p);
  }
  head->next=next;
  head->last=last;
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(disk);
  "PCI reports %X DONE\n",bits;
}

PCIReportErrors;
