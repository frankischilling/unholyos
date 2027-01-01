// Exercise Terry A. Davis's Kernel/BlkDev/DskCFile.HC on private RAM drives.
// Keep two views open across a buffered write, its flush and a shorter replacement.
I64 StreamOverlap(CDrv *dv,U8 *path,U8 *buf)
{
  I64 bits=0,spc=dv->spc,c,n=spc*BLK_SIZE;
  U8 *tmp=MAlloc(n*3);
  CFile *r,*w,*p;
  w=FOpen(path,"w",spc*3);
  if (!w || !FBlkWrite(w,buf,0,spc*3)) throw('File');
  FClose(w);
  r=FOpen(path,"r");
  w=FOpen(path,"w+");
  if (!r || !w) throw('File');
  c=r->de.clus;
  if (w->de.clus==c && w->clus_buf!=r->clus_buf && FSize(w)==3*n &&
      FSize(r)==3*n && r->max_blk==spc*3-1) bits|=1;
  if (FBlkRead(r,tmp,0,spc) && !MemCmp(tmp,buf,n)) bits|=2;
  if (FBlkWrite(w,buf+2*n,0,spc) && w->fblk_num==spc &&
      r->fblk_num==spc && ((w->flags&FF_BUF_DIRTY)!=0)==(dv->fs_type==FSt_FAT32))
    bits|=4;
  p=FOpen(path,"r");
  if (p && FBlkRead(p,tmp,0,spc) &&
      !MemCmp(tmp,buf+2*n*(dv->fs_type==FSt_REDSEA),n)) bits|=8;
  FClose(p);
  if (FBlkRead(w,tmp,0,spc) && !MemCmp(tmp,buf+2*n,n)) bits|=16;
  if (FBlkRead(w,tmp,spc,spc) && !MemCmp(tmp,buf+n,n) &&
      !(w->flags&FF_BUF_DIRTY)) bits|=32;
  if (FBlkRead(r,tmp,0,spc) &&
      !MemCmp(tmp,buf+2*n*(dv->fs_type==FSt_REDSEA),n)) bits|=64;
  if (FBlkRead(r,tmp,spc,spc) && FBlkRead(r,tmp,0,spc) &&
      !MemCmp(tmp,buf+2*n,n)) bits|=128;
  FClose(w);
  w=FOpen(path,"w",spc);
  if (!w) throw('File');
  if (FSize(w)==n && w->max_blk==spc-1 &&
      FSize(r)==3*n && r->max_blk==spc*3-1 && r->de.clus==c) bits|=256;
  if (FBlkWrite(w,buf+n,0,spc) && !FBlkWrite(w,buf)) bits|=512;
  FClose(w);
  p=FOpen(path,"r");
  if (!p) throw('File');
  if (FSize(p)==n && p->max_blk==spc-1 && FBlkRead(p,tmp,0,spc) &&
      !MemCmp(tmp,buf+n,n) && !FBlkRead(p,tmp)) bits|=1024;
  if (FBlkRead(r,tmp,0,spc) && !MemCmp(tmp,buf+2*n-
      (p->de.clus==c && dv->fs_type==FSt_REDSEA)*n,n) && r->fblk_num==spc)
    bits|=2048;
  FClose(p);
  FClose(r);
  Free(tmp);
  return bits;
}

// MSize2 includes the active heap header and the allocator's size class.
I64 StreamBytes(I64 size)
{
  U8 *p=MAlloc(size);
  I64 n=MSize2(p);
  Free(p);
  return n;
}

I64 StreamContextBytes(I64 len)
{
  return StreamBytes(sizeof(CDirContext))+StreamBytes(2)+StreamBytes(len+2);
}

I64 StreamDirBytes(CDrv *dv,I64 len)
{
  I64 cnt=1+(dv->fs_type==FSt_FAT32);
  return StreamContextBytes(len)+cnt*StreamBytes(dv->spc*BLK_SIZE);
}

I64 StreamRetry(CDrv *dv,U8 *path,U8 *buf)
{
  I64 bits=0,spc=dv->spc,n=spc*BLK_SIZE,flags=dv->bd->flags;
  I64 noreg error=0,used;
  CDate before,stamp=Str2Date("2/29/24");
  CFile noreg *f;
  CDirEntry de;
  U8 *p,*where;
  I64 (*select)(CFile *,I64,I64,Bool);
  select=&FSetClus;
  f=FOpen(path,"w+");
  if (!f) throw('File');
  f->flags&=~FF_CONTIGUOUS;
  before=f->de.datetime;
  f->de.datetime=stamp;
  f->flags|=FF_USE_OLD_DATETIME;
  if (FBlkWrite(f,buf,0,spc) && f->flags&FF_BUF_DIRTY) bits|=1;
  p=dv->bd->RAM_dsk+Clus2Blk(dv,f->de.clus)*BLK_SIZE;
  where=StrNew(Fs->cur_dir);
  dv->bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  used=Fs->data_heap->used_u8s;
  try {
    FClose(f);
    f=NULL;
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  dv->bd->flags=flags;
  used=Fs->data_heap->used_u8s-used;
  if (!f) throw('File');
  if (!used && error=='BlkDev' && f->flags&FF_BUF_DIRTY && f->fblk_num==spc &&
      !MemCmp(f->clus_buf,buf,n) && !MemCmp(p,buf+n,n)) bits|=2;
  if (!dv->owning_task && !dv->bd->owning_task && !StrCmp(where,Fs->cur_dir))
    bits|=4;
  if ((*select)(f,f->clus,0,TRUE)==f->de.clus && f->flags&FF_BUF_DIRTY &&
      !MemCmp(p,buf+n,n)) bits|=8;
  (*select)(f,INVALID_CLUS,spc,FALSE);
  if (!(f->flags&FF_BUF_DIRTY) && !MemCmp(p,buf,n) && f->file_clus_num==1)
    bits|=16;
  error=0;
  dv->bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  used=Fs->data_heap->used_u8s;
  try {
    FClose(f);
    f=NULL;
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  dv->bd->flags=flags;
  used=Fs->data_heap->used_u8s-used;
  if (!f) throw('File');
  if (used==StreamDirBytes(dv,StrLen(f->de.full_name)) &&
      error=='BlkDev' && f->flags&FF_NEEDS_WRITE && !(f->flags&FF_BUF_DIRTY) &&
      f->flags&FF_USE_OLD_DATETIME && f->fblk_num==spc) bits|=32;
  if (!dv->owning_task && !dv->bd->owning_task && !StrCmp(Fs->cur_dir,"/WORK"))
    bits|=64;
  Cd(where);
  Free(where);
  if (FileFind(path,&de,FUF_JUST_FILES)) {
    if (de.datetime==before && f->de.datetime==stamp && de.clus==f->de.clus &&
        de.size==n) bits|=128;
    Free(de.full_name);
  }
  FClose(f);
  if (FileFind(path,&de,FUF_JUST_FILES)) {
    if (de.datetime==stamp && !StrCmp(Fs->cur_dir,"/") &&
        !dv->owning_task && !dv->bd->owning_task) bits|=256;
    Free(de.full_name);
  }
  p=FileRead(path,&n);
  if (p && n==spc*BLK_SIZE && !MemCmp(p,buf,n)) bits|=512;
  Free(p);
  return bits;
}

I64 StreamAbort(CDrv *dv,I64 m)
{
  I64 expected=StreamBytes(sizeof(CFile)),len=StrLen("?:/NO.TXT");
  I64 noreg used,error=0;
  CFile noreg *f=NULL;
  if (m==1) len=StrLen("A:/WORK/NO.TXT");
  if (m==2) len=StrLen("A:/WORK/NO.BIN.C");
  expected+=StreamBytes(len+1);
  if (m==2 || m==1 && dv->fs_type==FSt_REDSEA)
    expected+=StreamContextBytes(len)+StreamBytes(dv->spc*BLK_SIZE);
  used=Fs->data_heap->used_u8s;
  try {
    switch (m) {
      case 0: f=FOpen("?:/NO.TXT","r"); break;
      case 1: f=FOpen("WORK/NO.TXT","wc",2048); break;
      case 2: f=FOpen("WORK/NO.BIN.C","wc",2048); break;
    }
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  used=Fs->data_heap->used_u8s-used;
  FClose(f);
  Cd("/");
  return !f && used==expected && error && !dv->owning_task && !dv->bd->owning_task;
}

// A failed read selects the cluster before throwing. The next read sees
// the bytes already in the buffer until FSetClus moves off that cluster.
I64 StreamReadRetry(CDrv *dv,U8 *path,U8 *buf)
{
  I64 bits=0,size=dv->size,n=dv->spc*BLK_SIZE;
  I64 noreg error=0;
  CFile *f=FOpen(path,"r");
  U8 *tmp=MAlloc(n);
  I64 (*select)(CFile *,I64,I64,Bool);
  select=&FSetClus;
  if (!f) throw('File');
  f->flags&=~FF_CONTIGUOUS;
  MemSet(f->clus_buf,0x85,n);
  dv->size=2;
  try {
    FBlkRead(f,tmp,0,dv->spc);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  dv->size=size;
  if (error=='Drv' && f->clus==f->de.clus && !f->file_clus_num &&
      !f->fblk_num && !dv->owning_task && !dv->bd->owning_task) bits|=1;
  if (FBlkRead(f,tmp,0,dv->spc) && f->fblk_num==dv->spc &&
      *tmp==0x85 && tmp[n-1]==0x85) bits|=2;
  if ((*select)(f,INVALID_CLUS,dv->spc,FALSE)==INVALID_CLUS &&
      f->file_clus_num==1) bits|=4;
  if (FBlkRead(f,tmp,0,dv->spc) && !MemCmp(tmp,buf,n)) bits|=8;
  FClose(f);
  Free(tmp);
  return bits;
}

I64 StreamWriters(CDrv *dv,U8 *path,U8 *buf)
{
  I64 n=dv->spc*BLK_SIZE,bits=0;
  CFile *a=FOpen(path,"w+"),*b=FOpen(path,"w+");
  U8 *tmp=MAlloc(n),*p;
  if (!a || !b) throw('File');
  a->flags&=~FF_CONTIGUOUS;
  b->flags&=~FF_CONTIGUOUS;
  if (a->de.clus==b->de.clus && a->clus_buf!=b->clus_buf &&
      a->de.full_name!=b->de.full_name) bits|=1;
  if (FBlkWrite(a,buf+n,0,dv->spc) && FBlkWrite(b,buf+2*n,0,dv->spc) &&
      a->flags&FF_BUF_DIRTY && b->flags&FF_BUF_DIRTY) bits|=2;
  if (FBlkRead(a,tmp,0,dv->spc) && !MemCmp(tmp,buf+n,n) &&
      FBlkRead(b,tmp,0,dv->spc) && !MemCmp(tmp,buf+2*n,n)) bits|=4;
  FClose(b);
  p=FileRead(path);
  if (p && !MemCmp(p,buf+2*n,n)) bits|=8;
  Free(p);
  if (FBlkRead(a,tmp,0,dv->spc) && !MemCmp(tmp,buf+n,n) &&
      a->flags&FF_BUF_DIRTY) bits|=16;
  FClose(a);
  p=FileRead(path);
  if (p && !MemCmp(p,buf+n,n)) bits|=32;
  Free(p);
  Free(tmp);
  return bits;
}

I64 StreamTruncate(CDrv *dv,U8 *path,Bool open)
{
  I64 n=dv->spc*BLK_SIZE,bits=0,flags=dv->bd->flags;
  I64 len=StrLen(path)+3*open,expected=StreamDirBytes(dv,len);
  I64 noreg used,error=0;
  CFile noreg *f=NULL;
  CDirEntry de;
  if (open)
    expected+=StreamBytes(sizeof(CFile))+StreamBytes(len+1)+StreamBytes(n);
  dv->bd->flags=(flags|BDF_READ_ONLY)&~BDF_READ_ONLY_OVERRIDE;
  used=Fs->data_heap->used_u8s;
  try {
    if (open)
      f=FOpen(path,"w",1);
    else
      Del(path,,,FALSE);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  dv->bd->flags=flags;
  used=Fs->data_heap->used_u8s-used;
  if (!f && error=='BlkDev' && used==expected && !StrCmp(Fs->cur_dir,"/WORK")) bits|=1;
  if (!dv->owning_task && !dv->bd->owning_task &&
      !Bt(&Fs->task_flags,TASKf_BREAK_LOCKED)) bits|=2;
  Cd("/");
  if (FileFind(path,&de,FUF_JUST_FILES)) {
    if (de.size==n) bits|=4;
    Free(de.full_name);
  }
  FClose(f);
  return bits;
}

I64 StreamEmpty(CDrv *dv,U8 *path)
{
  I64 bits=0;
  CDirEntry de;
  CFile *r=FOpen(path,"r"),*w=FOpen(path,"w");
  if (!r || !w) throw('File');
  if (FSize(r)==dv->spc*BLK_SIZE && !FSize(w) && r->max_blk==dv->spc-1 &&
      w->max_blk==I64_MAX && w->flags&FF_NEW_FILE) bits|=1;
  if (!FileFind(path)) bits|=2;
  FClose(r);
  FClose(w);
  if (FileFind(path,&de,FUF_JUST_FILES)) {
    if (!de.size && !de.clus) bits|=4;
    Free(de.full_name);
  }
  r=FOpen(path,"r");
  if (r && !FSize(r) && r->max_blk==-1 && !FBlkRead(r,NULL) &&
      FBlkRead(r,NULL,0,0)) bits|=8;
  FClose(r);
  return bits;
}

I64 StreamRecovery(I64 mode)
{
  I64 letter=DrvNextFreeLet('A'),i,bits=0;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  CFAT32Boot *br;
  U8 *saved=DirCur,*ram,*buf=MAlloc(6*BLK_SIZE),*path="WORK/Pair.BIN";
  U0 (*fmt)(U8,Bool),(*init)(CDrv *);
  fmt=&FAT32Fmt;
  init=&FAT32Init;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
  dv=Fs->cur_dv;
  if (dv->bd!=bd || bd->type!=BDT_RAM || bd->RAM_dsk!=ram) throw('Drv');
  if (mode) (*fmt)(letter,TRUE);
  if (mode==2) {
    br=ram;
    br->sects_per_clus=2;
    (*init)(dv);
  }
  if (dv->spc!=1+(mode==2) || !DirMk("WORK")) throw('Drv');
  for (i=0;i<6;i++) MemSet(buf+i*BLK_SIZE,0x11*(i+1),BLK_SIZE);
  bits=StreamOverlap(dv,path,buf);
  bits|=StreamRetry(dv,path,buf)<<12;
  bits|=StreamReadRetry(dv,path,buf)<<25;
  bits|=StreamWriters(dv,path,buf)<<29;
  bits|=StreamTruncate(dv,path,FALSE)<<35;
  bits|=StreamTruncate(dv,path,TRUE)<<38;
  bits|=StreamEmpty(dv,path)<<41;
  for (i=0;i<3;i++) if (StreamAbort(dv,i)) bits|=1<<(22+i);
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(saved);
  Free(buf);
  return bits;
}

U0 StreamRecoveryProbe()
{
  // Keep the exception log out of the caller's document and heap totals.
  Bool old=Silent(TRUE);
  I64 rs=StreamRecovery(0),fat=StreamRecovery(1),two=StreamRecovery(2);
  Silent(old);
  "Stream recovery %X %X %X DONE\n",rs,fat,two;
}
StreamRecoveryProbe;
