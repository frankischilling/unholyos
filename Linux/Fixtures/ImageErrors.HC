// DskBlk.HC locks one drive at a time as FBlkRead or FBlkWrite descends.
// Use only the disposable RAM disk and images from ImageTransfers.
I64 image_errors,image_error,image_swaps,image_callers;

Bool ImageCaller(U8 *pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && off>0 && !StrCmp(h->str,name);
}

Bool ImageStack(I64 level,Bool write,Bool disabled=FALSE)
{
  U8 **pc=Fs->except_callers;
  if (disabled) {
    if (!ImageCaller(*pc++,"Clus2Blk")) return FALSE;
    if (write) {
      if (!ImageCaller(*pc++,"FBlkWrite")) return FALSE;
    } else if (!ImageCaller(*pc++,"FBlkRead")) return FALSE;
  }
  while (level--) {
    if (write) {
      if (!ImageCaller(*pc++,"BlkWrite") || !ImageCaller(*pc++,"FBlkWrite")) return FALSE;
    } else if (!ImageCaller(*pc++,"BlkRead") || !ImageCaller(*pc++,"FBlkRead")) return FALSE;
  }
  if (write) {
    if (!ImageCaller(*pc++,"BlkWrite")) return FALSE;
  } else if (!ImageCaller(*pc++,"BlkRead")) return FALSE;
  return ImageCaller(*pc++,"ImageRequest") && ImageCaller(*pc,"ImageErrors");
}

Bool ImageRequest(CDrv *dv,U8 *buf,Bool write)
{
  Bool res=FALSE,restore=FALSE;
  CDoc *doc;
  I64 n;
  // AdamLog calls DocPutKey for the newline and then finishes
  // DocPrintPartial. Exclude those two display yields from the count.
  if (Fs==adam_task && (doc=DocPut))
    restore=!LBts(&doc->flags,DOCf_DONT_SWAP_OUT);
  image_error=0;
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  try {
    if (write) res=BlkWrite(dv,buf,170,2);
    else res=BlkRead(dv,buf,170,2);
  } catch {
    image_error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  image_swaps=Fs->swap_cnter-n;
  POPFD
  if (restore) LBtr(&doc->flags,DOCf_DONT_SWAP_OUT);
  return res;
}

Bool ImageErrors(CDrv *inner,CDrv *outer,U8 *buf,U8 *out)
{
  CDrv *base=outer->bd->file_dsk->dv,*dv;
  CBlkDev *a=outer->bd,*b=inner->bd,*bd=base->bd;
  I64 level,mode,flags,size,bit=0,at,bits=0,expect;
  // A user terminal schedules Adam to log the throw. Adam prints it directly.
  I64 log_swap=Fs!=adam_task && !IsSingleUser;
  Bool ok;
  at=Clus2Blk(outer,b->file_dsk->de.clus)+172;
  a->flags&=~BDF_READ_CACHE;
  for (level=0;level<3;level++) {
    if (!level) dv=inner;
    if (level==1) dv=outer;
    if (level==2) dv=base;
    flags=dv->bd->flags;
    size=dv->size;
    for (mode=0;mode<5;mode++,bit++) {
      *buf=bit+1;
      a->file_dsk->fblk_num=b->file_dsk->fblk_num=1;
      a->last_time=b->last_time=bd->last_time=0;
      expect=0;
      switch (mode) {
        case 0:
          dv->bd->flags|=BDF_READ_ONLY;
          expect='BlkDev';
          break;
        case 1:
          dv->bd->flags|=BDF_READ_ONLY|BDF_READ_ONLY_OVERRIDE;
          break;
        case 2:
        case 3:
          dv->size=8;
          expect='Drv';
          break;
      }
      ok=ImageRequest(inner,buf,mode!=3);
      dv->bd->flags=flags;
      dv->size=size;
      if (image_error==expect && !ImageOwners(inner,outer,base)) {
        if (expect) {
          image_callers=(image_callers<<1)+ImageStack(level,mode!=3);
          if (!ok && image_swaps==level+2+log_swap && !a->last_time && !b->last_time &&
              !bd->last_time && a->file_dsk->fblk_num==1 && b->file_dsk->fblk_num==1)
            bits|=1<<bit;
        } else if (ok && image_swaps==4 && a->last_time && b->last_time && bd->last_time &&
                   a->file_dsk->fblk_num==at && b->file_dsk->fblk_num==172 &&
                   BlkRead(inner,out,170,2) && !MemCmp(buf,out,1024))
          bits|=1<<bit;
      }
    }
  }
  // A hit on the outer drive never reaches the shortened RAM drive.
  a->flags|=BDF_READ_CACHE;
  *buf=73;
  if (!BlkWrite(inner,buf,170,2)) return FALSE;
  size=base->size;
  base->size=8;
  a->file_dsk->fblk_num=1;
  if (ImageRequest(inner,out,FALSE) && !image_error && image_swaps==3 &&
      a->file_dsk->fblk_num==1 && !MemCmp(buf,out,1024)) bits|=1<<15;
  a->flags&=~BDF_READ_CACHE;
  if (!ImageRequest(inner,out,FALSE) && image_error=='Drv' && image_swaps==4+log_swap &&
      !ImageOwners(inner,outer,base)) bits|=1<<16;
  if (image_error=='Drv' && ImageStack(2,FALSE)) image_callers|=1<<9;
  base->size=size;
  // Clus2Blk checks the filesystem before taking the parent drive.
  for (level=0;level<2;level++) {
    if (level) dv=base;
    else dv=outer;
    DrvEnable(dv->drv_let,FALSE);
    for (mode=0;mode<2;mode++) {
      bit=2*level+mode;
      if (!ImageRequest(inner,buf,mode) && image_error=='Drv') {
        if (image_swaps==level+2+log_swap && !ImageOwners(inner,outer,base))
          bits|=1<<(17+bit);
        if (ImageStack(level,mode,TRUE)) image_callers|=1<<(10+bit);
      }
    }
    DrvEnable(dv->drv_let,TRUE);
  }
  // A catch must leave previously owned drives locked.
  flags=bd->flags;
  bd->flags|=BDF_READ_ONLY;
  DrvLock(outer);
  if (!ImageRequest(inner,buf,TRUE) && image_error=='BlkDev') {
    if (image_swaps==3+log_swap && ImageOwners(inner,outer,base)==2) bits|=1<<21;
    if (ImageStack(2,TRUE)) image_callers|=1<<14;
  }
  DrvLock(inner);
  DrvLock(base);
  if (!ImageRequest(inner,buf,TRUE) && image_error=='BlkDev') {
    if (image_swaps==log_swap && ImageOwners(inner,outer,base)==15) bits|=1<<22;
    if (ImageStack(2,TRUE)) image_callers|=1<<15;
  }
  bd->flags=flags;
  DrvUnlock(base);
  DrvUnlock(outer);
  DrvUnlock(inner);
  image_errors=bits;
  return TRUE;
}

image_errors=image_callers=0;
ImageTransfers(&ImageErrors);
"Image errors %X %X DONE\n",image_errors,image_callers;
