// Terry A. Davis's DskCFile.HC, DskCopy.HC and filesystem delete paths.
// Run on the RAM drive and the FAT sector test's disposable ATA snapshot.
Bool OpenPending(CDrv *dv,Bool fat)
{
  U32 sector[128],*cache=dv->cur_fat_blk;
  I64 i,changed=0,delta;
  if (!dv->fat_blk_dirty || !BlkRead(dv,sector,dv->fat1+dv->cur_fat_blk_num,1))
    return FALSE;
  for (i=0;i<128;i++) {
    if (cache[i]!=sector[i]) {
      delta=cache[i]^sector[i];
      if (fat && (sector[i] || cache[i]!=0x0FFFFFFF) ||
          !fat && (delta&(delta-1) || !(cache[i]&delta))) changed+=2;
      changed++;
    }
  }
  // Discard the failed allocation before the next operation.
  MemCpy(cache,sector,BLK_SIZE);
  dv->fat_blk_dirty&=~1;
  return changed==1;
}

I64 ProtectedStream(CDrv *dv,Bool fat)
{
  CBlkDev *bd=dv->bd;
  CFile *f;
  I64 (*del)(CDrv *,U8 *,U8 *,I64,Bool,Bool);
  U8 *saved=DirCur,*name,*empty,*mask,*buf=CAlloc(3*BLK_SIZE),*data;
  I64 flags=bd->flags,bits=0,error,size;
  if (fat)
    del=&FAT32FilesDel;
  else
    del=&RedSeaFilesDel;
  name=MStrPrint("%c:/STRM/TEST.DD",dv->drv_let);
  empty=MStrPrint("%c:/STRM/NEW.DD",dv->drv_let);
  mask=MStrPrint("%c:/STRM/T*.DD",dv->drv_let);
  bd->flags&=~(BDF_READ_ONLY|BDF_READ_ONLY_OVERRIDE);
  if (fat) {
    if (!DirMk("C:/STRM")) goto done;
  } else if (!DirMk("B:/STRM")) goto done;
  if (!FileWrite(name,"test",4)) goto done;
  bd->flags|=BDF_READ_ONLY;

  f=FOpen(name,"w+",1);
  if (f) {
    if (FSize(f)==4 && f->dv==dv && !f->max_blk &&
        f->flags==(FF_WRITE|FF_NEEDS_WRITE|(!fat*FF_CONTIGUOUS))) bits|=1;
    if (FBlkRead(f,buf) && !StrNCmp(buf,"test",4)) bits|=2;
    buf[0]='z';
    try {
      if (FBlkWrite(f,buf,0) && fat && f->flags&FF_BUF_DIRTY &&
          f->fblk_num==1 && f->clus_buf[0]=='z') bits|=4;
    } catch {
      if (!fat && Fs->except_ch=='BlkDev' && f->fblk_num==1) bits|=4;
      Fs->catch_except=TRUE;
    }
    error=0;
    try {
      FClose(f);
    } catch {
      error=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (error) {
      if (error=='BlkDev' && f->flags&FF_NEEDS_WRITE &&
          !dv->owning_task && !bd->owning_task) bits|=8;
      if (fat && f->flags&FF_BUF_DIRTY && Fs->cur_dv!=dv ||
          !fat && Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,"/STRM")) bits|=16;
      f->flags=0;
      FClose(f);
    }
  }
  Cd(saved);
  f=FOpen(name,"w+");
  if (f) {
    MemSet(buf,0x47,3*BLK_SIZE);
    if (fat) {
      try {
        FBlkWrite(f,buf,0,3);
      } catch {
        if (Fs->except_ch=='BlkDev' && !f->fblk_num && FSize(f)==4 &&
            f->flags&FF_BUF_DIRTY && f->clus==f->de.clus && !f->file_clus_num &&
            !MemCmp(f->clus_buf,buf,2*BLK_SIZE) && dv->fat_blk_dirty) bits|=262144;
        Fs->catch_except=TRUE;
      }
      if (dv->fat_blk_dirty &&
          BlkRead(dv,buf,dv->fat1+dv->cur_fat_blk_num,1)) {
        MemCpy(dv->cur_fat_blk,buf,BLK_SIZE);
        dv->fat_blk_dirty&=~1;
      }
    } else if (!FBlkWrite(f,buf,0,3) && !f->fblk_num && FSize(f)==4 &&
               !(f->flags&FF_BUF_DIRTY)) bits|=262144;
    f->flags=0;
    FClose(f);
  }
  data=FileRead(name,&size);
  if (data && size==4 && !StrCmp(data,"test")) bits|=32;
  Free(data);

  if (!Del(empty,,,FALSE) && Fs->cur_dv!=dv) bits|=64;
  try {
    Del(mask,,,FALSE);
  } catch {
    if (Fs->except_ch=='BlkDev' && Fs->cur_dv==dv &&
        !StrCmp(Fs->cur_dir,"/STRM")) bits|=128;
    Fs->catch_except=TRUE;
  }
  Cd(saved);
  try {
    (*del)(dv,"/STRM","TEST.DD",0,FALSE,FALSE);
  } catch {
    if (Fs->except_ch=='BlkDev' && Fs->cur_dv!=dv) bits|=256;
    Fs->catch_except=TRUE;
  }
  try {
    f=FOpen(name,"w");
    if (f) {
      f->flags=0;
      FClose(f);
    }
  } catch {
    if (Fs->except_ch=='BlkDev' && Fs->cur_dv==dv &&
        !StrCmp(Fs->cur_dir,"/STRM")) bits|=512;
    Fs->catch_except=TRUE;
  }
  Cd(saved);
  if (FileFind(name) && !dv->owning_task && !bd->owning_task) bits|=1024;

  f=FOpen(empty,"w");
  if (f) {
    if (f->flags&FF_NEW_FILE && !FSize(f) && !StrCmp(f->de.name,"NEW.DD") &&
        !FileFind(empty) && Fs->cur_dv!=dv) bits|=2048;
    if (fat) {
      try {
        FBlkWrite(f,buf);
      } catch {
        if (Fs->except_ch=='BlkDev' && !f->fblk_num && !f->de.clus &&
            OpenPending(dv,TRUE)) bits|=65536;
        Fs->catch_except=TRUE;
      }
    }
    error=0;
    try {
      FClose(f);
    } catch {
      error=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (error) {
      if (error=='BlkDev' && Fs->cur_dv==dv &&
          !StrCmp(Fs->cur_dir,"/STRM") && !FileFind(empty)) bits|=4096;
      bd->flags&=~BDF_READ_ONLY;
      FClose(f);
      if (FileFind(empty)) bits|=8192;
      Del(empty,,,FALSE);
      bd->flags|=BDF_READ_ONLY;
    }
  }
  Cd(saved);
  if (!fat) {
    try {
      f=FOpen(empty,"w+",dv->size+1);
      if (f) {
        f->flags=0;
        FClose(f);
      }
    } catch {
      if (Fs->except_ch=='Drv' && !dv->fat_blk_dirty && Fs->cur_dv==dv)
        bits|=65536;
      Fs->catch_except=TRUE;
    }
    Cd(saved);
  }
  try {
    f=FOpen(empty,"w+",1);
    if (f) {
      f->flags=0;
      FClose(f);
    }
  } catch {
    if (Fs->except_ch=='BlkDev' && Fs->cur_dv==dv &&
        !StrCmp(Fs->cur_dir,"/STRM")) bits|=16384;
    Fs->catch_except=TRUE;
  }
  if (OpenPending(dv,fat)) bits|=131072;
  if (!dv->owning_task && !bd->owning_task && !FileFind(empty)) bits|=32768;
done:
  Cd(saved);
  bd->flags=flags;
  Free(name);
  Free(empty);
  Free(mask);
  Free(buf);
  Free(saved);
  return bits;
}

U0 StreamOpenProbe()
{
  CDrv *b=Let2Drv('B',FALSE),*c=Let2Drv('C',FALSE);
  CBlkDev *bd;
  I64 ram=0,fat=0;
  if (!b) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=1023;
    BlkDevAdd(bd,,FALSE,TRUE);
    b=Let2Drv('B',FALSE);
  }
  if (!c) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    c=Let2Drv('C',FALSE);
  }
  if (b && b->bd->type==BDT_RAM) ram=ProtectedStream(b,FALSE);
  if (c && c->fs_type==FSt_FAT32 && c->spc==2 && c->bd->type==BDT_ATA)
    fat=ProtectedStream(c,TRUE);
  "Stream open %X %X DONE\n",ram,fat;
}
StreamOpenProbe;
