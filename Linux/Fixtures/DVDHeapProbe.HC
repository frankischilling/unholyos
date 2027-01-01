// Terry A. Davis's Kernel/BlkDev/DskCDDVD.HC opens the file before
// rejecting a RAM drive. No request reaches an optical writer.
I64 DVDCharge(I64 n)
{
  U8 *p=MAlloc(n);
  I64 charged=MSize2(p);
  Free(p);
  return charged;
}

Bool DVDSite(I64 i,U8 *name)
{
  I64 off;
  CHash *sym=FunSegFind(Fs->except_callers[i],&off);
  return sym && !StrCmp(sym->str,name);
}

Bool DVDHeapCase(U8 letter,U8 *path,I64 op,I64 expect,I64 bytes)
{
  I64 noreg err=0,used;
  U8 *sp=GetRSP,*save=blkdev.dft_iso_filename;
  CDoc doc;
  CDocEntry e;
  CDirEntry de;
  Bool silent,old;

  if (op==2) {
    MemSet(&doc,0,sizeof(doc));
    MemSet(&e,0,sizeof(e));
    MemSet(&de,0,sizeof(de));
    doc.cur_entry=&e;
    e.type_u8=DOCT_TREE;
    e.user_data=&de;
    de.full_name=MStrPrint("%c:/",letter);
    blkdev.dft_iso_filename=path;
  }
  // Exclude AdamLog's document allocations. The File Manager command
  // turns on Silent itself and a throw skips the call that turns it off.
  old=Silent(op!=2);
  used=Fs->data_heap->used_u8s;
  try {
    if (op==2)
      FMBurnISO(&doc);
    else if (op)
      DVDImageWrite(letter,path);
    else
      DVDImageRead(letter,path);
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  used=Fs->data_heap->used_u8s-used;
  silent=Silent(old);
  if (op==2) {
    blkdev.dft_iso_filename=save;
    Free(de.full_name);
  }
  if (sp!=GetRSP || err!=expect || used!=bytes || !silent)
    return FALSE;
  if (err=='BlkDev') {
    if (op && !DVDSite(0,"DVDImageWrite") || !op && !DVDSite(0,"DVDImageRead"))
      return FALSE;
    if (op==2 && !DVDSite(1,"FMBurnISO"))
      return FALSE;
    if (!DVDSite(1+(op==2),"DVDHeapCase"))
      return FALSE;
  }
  return TRUE;
}

// FBlkRead in DskCFile.HC loads the drive before its null check.
// Only ask for a transfer once the file exists.
I64 DVDReaderEdges(U8 *missing,U8 *file)
{
  I64 bits=0;
  CTask *task;
  CBlkDev bd;
  CDualBuf d;
  U8 a[BLK_SIZE],b[BLK_SIZE];

  MemSet(&bd,0,sizeof(bd));
  bd.max_writes=1;
  d.filename=missing;
  d.dvd_bd=&bd;
  d.buf0=a;
  d.buf1=b;
  d.in_buf=d.out_buf=0;
  d.cnt=0;
  MemSet(a,0x51,BLK_SIZE);
  MemSet(b,0x52,BLK_SIZE);
  DVDImageWriteTask(&d);
  if (!d.in_buf && !d.out_buf && *a==0x51 && *b==0x52) bits|=1;
  d.filename=file;
  d.cnt=2;
  DVDImageWriteTask(&d);
  if (d.in_buf==2 && !d.out_buf && !MemCmp(a,"Prev",4) && *b==0x52) bits|=2;

  // The third transfer has already chosen its size when the producer
  // blocks. The new limit first takes effect on the fourth transfer.
  bd.max_writes=0;
  d.cnt=1;
  d.in_buf=0;
  MemSet(a,0x51,BLK_SIZE);
  task=Spawn(&DVDImageWriteTask,&d,"DVD limits",-1,Fs);
  if (task) {
    while (d.in_buf<2 && TaskValidate(task)) Yield;
    Yield;
    if (TaskValidate(task) && d.in_buf==2 && *a==0x51 && *b==0x52)
      bits|=4;
    bd.max_writes=1;
    d.out_buf=2;
    while (TaskValidate(task)) Yield;
    if (d.in_buf==4 && d.out_buf==2 && *a==0x51 && !MemCmp(b,"Prev",4)) bits|=8;
  }
  return bits;
}

I64 DVDHeapProbe()
{
  U8 letter=DrvNextFreeLet('A'),*path,*file,*pin,*missing;
  CBlkDev *bd;
  CDrv *dv;
  I64 bits=0,buf,f,d,name,abs_name,short_name,rd,extra=0;

  if (!letter || letter>='Z' || Let2Drv('Z',FALSE))
    return 0;
  bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  bd->max_blk=1023;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1)
    return 0;
  dv=Let2Drv(letter);
  path=MStrPrint("%c:/TestDisc",letter);
  file=ExtDft(path,"ISO");
  pin=MStrPrint("%c:/Anchor.TXT",letter);
  missing=MStrPrint("%c:/NoTestDisc",letter);
  if (dv->bd!=bd || bd->type!=BDT_RAM || dv->fs_type!=FSt_REDSEA)
    goto done;

  // COPY_BUF_BLKS and CDualBuf are private to the kernel.
  buf=DVDCharge(0x80*BLK_SIZE);
  d=DVDCharge(56);
  f=DVDCharge(sizeof(CFile));
  name=DVDCharge(StrLen(path)+5);
  abs_name=DVDCharge(StrLen(file)+2);
  short_name=DVDCharge(StrLen("Z:/X")+5);
  rd=buf+name+f+abs_name+DVDCharge(dv->spc*BLK_SIZE);
  if (!FileWrite(file,"Prev",4))
    goto done;
  if (DVDHeapCase('Z',path,0,'Drv',0) && FileFind(file)) bits|=1;
  if (DVDHeapCase(letter,path,0,'BlkDev',rd) && !FileFind(file)) bits|=2;
  if (!FileWrite(file,"Prev",4) || !FileWrite(pin,"next",4))
    goto done;
  // A hole between files needs a new free-list record on Adam's heap.
  if (Fs->data_heap==adam_task->data_heap)
    extra=DVDCharge(sizeof(CFreeLst));
  if (DVDHeapCase(letter,path,0,'BlkDev',rd+extra) && !FileFind(file) &&
      FileFind(pin) && dv->next_free && dv->next_free->next!=&dv->next_free) bits|=4;
  if (DVDHeapCase(letter,"Z:/X",0,'Drv',buf+f+2*short_name)) bits|=8;
  if (DVDHeapCase('T',"Z:/X",0,'Drv',buf+f+2*short_name)) bits|=16;
  if (!FileWrite(file,"Prev",4))
    goto done;
  if (DVDHeapCase('Z',path,1,'Drv',d)) bits|=32;
  if (DVDHeapCase(letter,path,1,'BlkDev',d+name+abs_name)) bits|=64;
  if (DVDHeapCase(letter,missing,1,0,
      DVDCharge(StrLen(missing)+5)+DVDCharge(StrLen(missing)+6))) bits|=128;
  if (DVDHeapCase(letter,"Z:/X",1,'Drv',d+f+3*short_name)) bits|=256;
  if (DVDHeapCase(letter,path,2,'BlkDev',d+name+abs_name)) bits|=512;
  bits|=DVDReaderEdges(missing,file)<<10;
done:
  Free(file);
  Free(path);
  Free(pin);
  Free(missing);
  BlkDevDel(bd);
  return bits;
}

"DVD heap %X DONE\n",DVDHeapProbe;
