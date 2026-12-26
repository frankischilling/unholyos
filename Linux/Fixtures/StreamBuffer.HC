// Terry A. Davis's Kernel/BlkDev/DskCFile.HC checks the open CFile on each call.
I64 StreamBuffer(Bool fat)
{
  I64 letter=DrvNextFreeLet('A'),flags,bits=0,c,n,i,error=0;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  CFile *f;
  U8 *saved=DirCur,*ram,*disk,*name="BUF.BIN.C",*out;
  U8 *buf=MAlloc(4*BLK_SIZE),*tmp=MAlloc(4*BLK_SIZE);
  U0 (*fmt)(U8,Bool);
  fmt=&FAT32Fmt;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
  dv=Fs->cur_dv;
  if (dv->bd!=bd || bd->type!=BDT_RAM) throw('Drv');
  if (fat) (*fmt)(letter,TRUE);
  flags=bd->flags;
  for (i=0;i<4;i++) MemSet(buf+i*BLK_SIZE,0x11*(i+1),BLK_SIZE);
  f=FOpen(name,"wc",4);
  if (!f || dv->spc!=1) throw('File');
  if (FBlkWrite(f,buf,0,4) && !(f->flags&FF_BUF_DIRTY) &&
        f->file_clus_num==INVALID_CLUS) bits|=1;
  FClose(f);
  f=FOpen(name,"w+");
  if (!f) throw('File');
  c=f->de.clus;
  disk=ram+Clus2Blk(dv,c)*BLK_SIZE;
  if (!MemCmp(disk,buf,4*BLK_SIZE)) bits|=2;
  f->flags&=~FF_CONTIGUOUS;
  f->max_blk=3;
  f->de.size=1;
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  try {
    if (FBlkWrite(f,buf+BLK_SIZE)) bits|=4;
    if (f->clus==c && !f->file_clus_num && f->fblk_num==1 &&
          FSize(f)==BLK_SIZE) bits|=8;
    if (f->flags&FF_BUF_DIRTY && !MemCmp(buf+BLK_SIZE,f->clus_buf,BLK_SIZE) &&
          !MemCmp(buf,disk,BLK_SIZE)) bits|=16;
    if (FBlkRead(f,tmp,0) && !MemCmp(tmp,buf+BLK_SIZE,BLK_SIZE) &&
          f->fblk_num==1 && f->flags&FF_BUF_DIRTY) bits|=32;
    FBlkWrite(f,buf+2*BLK_SIZE);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  bd->flags=flags;
  if (error=='BlkDev' && !dv->owning_task && !bd->owning_task) bits|=64;
  if (f->clus==c && !f->file_clus_num && f->flags&FF_BUF_DIRTY &&
        f->fblk_num==1 && FSize(f)==BLK_SIZE && *disk==0x11) bits|=128;
  if (FBlkWrite(f,buf+2*BLK_SIZE,1,2) && f->fblk_num==3 &&
        f->file_clus_num==2 && f->clus==c+2) bits|=256;
  if (*disk==0x22 && disk[BLK_SIZE]==0x33 && disk[2*BLK_SIZE]==0x33 &&
        disk[3*BLK_SIZE]==0x44) bits|=512;
  if (*f->clus_buf==0x44 && f->flags&FF_BUF_DIRTY &&
        FSize(f)==3*BLK_SIZE) bits|=1024;
  if (!FBlkWrite(f,buf,3,2) && FBlkWrite(f,buf,4,0) &&
        !FBlkWrite(f,buf,5,0) && f->fblk_num==3) bits|=2048;
  if (FBlkRead(f,tmp,1) && *tmp==0x33 && disk[2*BLK_SIZE]==0x44 &&
        !(f->flags&FF_BUF_DIRTY) && f->clus==c+1) bits|=4096;
  if (FBlkWrite(f,buf,3) && f->flags&FF_BUF_DIRTY &&
        f->file_clus_num==3 && FSize(f)==4*BLK_SIZE) bits|=8192;
  error=0;
  bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  try {
    FClose(f);
    f=NULL;
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  bd->flags=flags;
  if (f && error=='BlkDev' && f->flags&FF_BUF_DIRTY &&
        f->clus==c+3 && *f->clus_buf==0x11 && disk[3*BLK_SIZE]==0x44 &&
        !dv->owning_task && !bd->owning_task) bits|=16384;
  FClose(f);
  if (disk[3*BLK_SIZE]==0x11) bits|=32768;

  f=FOpen(name,"r");
  if (!f) throw('File');
  f->flags&=~FF_CONTIGUOUS;
  if (f->max_blk==3 && FSize(f)==4*BLK_SIZE) bits|=65536;
  f->de.size=0;
  if (FBlkRead(f,tmp,1,2) && f->fblk_num==3 && f->file_clus_num==2 &&
        f->clus==c+2) bits|=1<<17;
  if (*tmp==0x33 && tmp[BLK_SIZE]==0x44 && !FSize(f)) bits|=1<<18;
  if (FBlkRead(f,tmp) && f->fblk_num==4 && *tmp==0x11) bits|=1<<19;
  if (!FBlkRead(f,tmp) && FBlkRead(f,tmp,4,0) && !FBlkRead(f,tmp,5,0) &&
        !FBlkWrite(f,tmp,0,0) && f->fblk_num==4) bits|=1<<20;
  if (FBlkRead(f,tmp,0,2) && f->clus==c+1 && f->file_clus_num==1 &&
        *tmp==0x22 && tmp[BLK_SIZE]==0x33) bits|=1<<21;
  // On a hit FSetClus returns the current cluster again.
  if (FBlkRead(f,tmp,1,3) && f->clus==c+1 && f->file_clus_num==1 &&
        *tmp==0x33 && tmp[BLK_SIZE]==0x33 && tmp[2*BLK_SIZE]==0x33) bits|=1<<22;
  f->flags|=FF_CONTIGUOUS;
  if (FBlkRead(f,tmp,0,4) && !MemCmp(disk,tmp,4*BLK_SIZE) &&
        f->fblk_num==4 && f->clus==c+1) bits|=1<<23;
  FClose(f);

  f=FOpen("FIRST.BIN","w");
  if (!f) throw('File');
  f->flags&=~FF_CONTIGUOUS;
  if (!f->de.clus && f->max_blk==I64_MAX) bits|=1<<24;
  if (FBlkWrite(f,buf) && f->de.clus>0 && f->clus==f->de.clus &&
        !f->file_clus_num && f->fblk_num==1) bits|=1<<25;
  if (f->flags&FF_BUF_DIRTY && f->flags&FF_NEW_FILE &&
        f->flags&FF_NEEDS_WRITE && FSize(f)==BLK_SIZE) bits|=1<<26;
  if (FBlkWrite(f,buf+BLK_SIZE,0) && !MemCmp(f->clus_buf,buf+BLK_SIZE,BLK_SIZE) &&
        f->flags&FF_BUF_DIRTY && f->fblk_num==1) bits|=1<<27;
  FClose(f);
  out=FileRead("FIRST.BIN",&n);
  if (out && n==BLK_SIZE && !MemCmp(out,buf+BLK_SIZE,BLK_SIZE)) bits|=1<<28;
  Free(out);
  out=FileRead(name,&n);
  if (out && n==4*BLK_SIZE && !MemCmp(out,disk,n)) bits|=1<<29;
  Free(out);
  if (Del("FIRST.BIN",,,FALSE)==1 && Del(name,,,FALSE)==1) bits|=1<<30;
  if (!dv->owning_task && !bd->owning_task && bd->flags==flags) bits|=1<<31;
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(saved);
  Free(buf);
  Free(tmp);
  return bits;
}

"Stream buffer %X %X DONE\n",StreamBuffer(FALSE),StreamBuffer(TRUE);
