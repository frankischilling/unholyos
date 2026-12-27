// Trace a pair of consecutive sectors from an inner RedSea image
// through its outer file to the RAM disk. Only the outer cache is on.
I64 ImageDisabled(CDrv *dv,U8 *buf,Bool write)
{
  I64 result=0;
  try {
    if (write)
      BlkWrite(dv,buf,170,2);
    else
      BlkRead(dv,buf,170,2);
  } catch {
    result=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return result;
}

I64 ImageOwners(CDrv *inner,CDrv *outer,CDrv *base)
{
  return (inner->owning_task==Fs)+(outer->owning_task==Fs)*2+
      (base->owning_task==Fs)*4+(base->bd->owning_task==Fs)*8;
}

// Columns hold no lock, the inner, outer or base drive, the shared
// controller, or all drives. Rows select no cache, outer or inner.
I64 ImageLocks(CDrv *inner,CDrv *outer,CDrv *base,U8 *buf,U8 *out)
{
  static U8 writes[6]={4,3,3,3,4,0},owners[6]={0,1,2,4,0,15};
  static U8 reads[18]={4,3,3,3,4,0, 3,2,2,3,3,0, 2,0,2,2,2,0};
  I64 mode,i,n,bit=0,bits=0;
  Bool ok;
  for (mode=0;mode<3;mode++) {
    if (mode==1) outer->bd->flags|=BDF_READ_CACHE;
    if (mode==2) inner->bd->flags|=BDF_READ_CACHE;
    for (i=0;i<6;i++,bit++) {
      if (i==1 || i==5) DrvLock(inner);
      if (i==2 || i==5) DrvLock(outer);
      if (i==3 || i==5) DrvLock(base);
      if (i==4) BlkDevLock(base->bd);
      *buf=bit;
      PUSHFD
      CLI
      n=Fs->swap_cnter;
      ok=BlkWrite(inner,buf,170,2) && Fs->swap_cnter==n+writes[i] &&
         ImageOwners(inner,outer,base)==owners[i];
      n=Fs->swap_cnter;
      ok&=BlkRead(inner,out,170,2) && Fs->swap_cnter==n+reads[bit] &&
          ImageOwners(inner,outer,base)==owners[i]+8*(mode==2 && i==1);
      POPFD
      DrvUnlock(base);
      DrvUnlock(outer);
      DrvUnlock(inner);
      BlkDevUnlock(base->bd);
      if (ok && !MemCmp(buf,out,1024)) bits|=1<<bit;
    }
  }
  return bits;
}

class CImageWatch
{
  CTask *owner;
  CDrv *inner,*outer,*base;
  I64 phase,order,bits;
};

// DskDrv.HC releases the forwarded controller before the first drive.
// Claim it on the same CPU, then watch the reader unwind the other locks.
U0 ImageWatch(CImageWatch *w)
{
  CBlkDev *bd=w->base->bd;
  I64 mask,last=-1;
  if (w->phase) return;
  w->phase=1;
  while (w->phase==1) Yield;
  while (w->phase==2) {
    mask=(w->inner->owning_task==w->owner)+(w->outer->owning_task==w->owner)*2+
         (w->base->owning_task==w->owner)*4;
    if (mask!=last) {
      w->order=w->order<<4+mask;
      last=mask;
      if (mask==7 && !bd->owning_task && BlkDevLock(w->inner->bd) &&
          !DrvUnlock(w->inner) && bd->owning_task==Fs)
        w->bits|=1;
    }
    Yield;
  }
  if (bd->owning_task==Fs && BlkDevUnlock(w->outer->bd)) w->bits|=2;
}

I64 ImageHandoff(CDrv *inner,CDrv *outer,CDrv *base,U8 *buf,U8 *out)
{
  CImageWatch w;
  CTask *task;
  I64 i,n,bits=0;
  MemSet(&w,0,sizeof(CImageWatch));
  w.owner=Fs;
  w.inner=inner;
  w.outer=outer;
  w.base=base;
  // StartOS can still be running on the CPU's server task. Use the
  // direct current-CPU path so the server need not service SpawnQue.
  task=Spawn(&ImageWatch,&w,"Image watch",-1,Fs);
  if (!task) return 0;
  for (i=0;!w.phase && i<500;i++) Sleep(1);
  PUSHFD
  CLI
  w.phase=2;
  n=Fs->swap_cnter;
  if (BlkRead(inner,out,170,2) && Fs->swap_cnter==n+4 && !MemCmp(buf,out,1024))
    bits|=4;
  w.phase=3;
  if (w.order==0x7310) bits|=8;
  if (base->bd->owning_task==task && !inner->owning_task &&
      !outer->owning_task && !base->owning_task) bits|=16;
  POPFD
  DeathWait(&task);
  if (!base->bd->owning_task && !Bt(&base->bd->locked_flags,BDlf_LOCKED)) bits|=32;
  return bits|w.bits;
}

Bool ImageTimePair(F64 earlier,F64 later)
{
  if (earlier<=0 || later<=0) return FALSE;
  if (earlier<=later) return TRUE;
  // SysTimerRead can latch a reloaded PIT before the pending IRQ
  // advances cnts.timer. Allow one period and the -1 latch correction.
  return !cnts.HPET_freq && earlier-later<=(SYS_TIMER0_PERIOD+2)/ToF64(SYS_TIMER_FREQ);
}

I64 ImageTransfers(U8 *fp_measure=NULL)
{
  CDrv *base,*outer,*inner;
  CBlkDev *bd,*a,*b,*created=NULL;
  U8 *saved=DirCur,*buf=MAlloc(1024),*out=MAlloc(1024),*ram=NULL,
      *p,q=0,r=0,name[STR_LEN];
  I64 i,blk,n,pos,bits=0,original;
  U0 (*fetch)(CDrv *drive,U8 **buf,I64 *blk,I64 *cnt);
  Bool (*measure)(CDrv *inner,CDrv *outer,U8 *buf,U8 *out);
  fetch=&RCache;
  base=Let2Drv('B',FALSE);
  if (!base) {
    ram=CAlloc(1024*BLK_SIZE);
    created=BlkDevNextFreeSlot('B',BDT_RAM);
    created->RAM_dsk=ram;
    created->max_blk=1023;
    if (BlkDevAdd(created,,FALSE,TRUE)!=1) goto done;
    base=Let2Drv('B');
  }
  bd=base->bd;
  original=bd->flags;
  bd->flags&=~BDF_READ_CACHE;
  q=DrvNextFreeLet('Q');
  a=BlkDevNextFreeSlot(q,BDT_ISO_FILE_WRITE);
  a->file_dsk_name=StrNew("B:/Xfer.ISO.C");
  a->drv_offset=88;
  a->max_blk=511;
  a->init_root_dir_blks=2;
  if (BlkDevAdd(a,,TRUE,TRUE)!=1) goto cleanup;
  outer=Let2Drv(q);
  r=DrvNextFreeLet('Q');
  b=BlkDevNextFreeSlot(r,BDT_ISO_FILE_WRITE);
  StrPrint(name,"%C:/Nested.ISO.C",q);
  b->file_dsk_name=StrNew(name);
  b->drv_offset=88;
  b->max_blk=191;
  b->init_root_dir_blks=2;
  if (BlkDevAdd(b,,TRUE,TRUE)!=1) goto cleanup;
  inner=Let2Drv(r);
  b->flags&=~BDF_READ_CACHE;
  for (i=0;i<1024;i++) buf[i]=i*5+(i>>8)+37;
  if (fp_measure) {
    measure=fp_measure;
    bits=(*measure)(inner,outer,buf,out);
    goto cleanup;
  }
  a->flags|=BDF_READ_CACHE;
  pos=Clus2Blk(outer,b->file_dsk->de.clus)+170;

  a->last_time=b->last_time=bd->last_time=0;
  if (BlkWrite(inner,buf,170,2)) bits|=1;
  if (ImageTimePair(bd->last_time,a->last_time) &&
      ImageTimePair(a->last_time,b->last_time)) bits|=2;
  if (a->file_dsk->fblk_num==pos+2 && b->file_dsk->fblk_num==172) bits|=4;
  MemSet(out,0,1024);
  p=out;blk=pos;n=2;
  (*fetch)(outer,&p,&blk,&n);
  if (!n && !MemCmp(buf,out,1024)) bits|=8;

  a->file_dsk->fblk_num=b->file_dsk->fblk_num=0;
  a->last_time=b->last_time=bd->last_time=0;
  MemSet(out,0,1024);
  if (BlkRead(inner,out,170,2) && !MemCmp(buf,out,1024)) bits|=16;
  if (!a->last_time && !bd->last_time && b->last_time) bits|=32;
  if (!a->file_dsk->fblk_num && b->file_dsk->fblk_num==172) bits|=64;
  // Clus2Blk checks the filesystem only when the request reaches it.
  // A hit in the outer image never visits the disabled RAM filesystem.
  if (DrvEnable('B',FALSE)) bits|=65536;
  MemSet(out,0,1024);
  if (!ImageDisabled(inner,out,FALSE) && !MemCmp(buf,out,1024)) bits|=131072;
  if (!a->file_dsk->fblk_num && !a->last_time && !bd->last_time) bits|=262144;
  if (ImageDisabled(inner,buf,TRUE)=='Drv') bits|=524288;
  a->flags&=~BDF_READ_CACHE;
  if (ImageDisabled(inner,out,FALSE)=='Drv') bits|=1048576;
  if (!DrvEnable('B',TRUE)) bits|=2097152;

  b->flags|=BDF_READ_CACHE;
  MemSet(out,0,1024);
  if (BlkRead(inner,out,170,2) && !MemCmp(buf,out,1024)) bits|=128;
  if (ImageTimePair(bd->last_time,a->last_time) &&
      ImageTimePair(a->last_time,b->last_time)) bits|=256;
  if (a->file_dsk->fblk_num==pos+2 && b->file_dsk->fblk_num==172) bits|=512;

  a->file_dsk->fblk_num=b->file_dsk->fblk_num=3;
  if (DrvEnable(q,FALSE)) bits|=1024;
  MemSet(out,0,1024);
  if (!ImageDisabled(inner,out,FALSE) && !MemCmp(buf,out,1024)) bits|=4194304;
  if (a->file_dsk->fblk_num==3 && b->file_dsk->fblk_num==3) bits|=8388608;
  b->flags&=~BDF_READ_CACHE;
  if (ImageDisabled(inner,out,FALSE)=='Drv') bits|=2048;
  if (ImageDisabled(inner,buf,TRUE)=='Drv') bits|=4096;
  if (!DrvEnable(q,TRUE) && a->file_dsk->fblk_num==3 && b->file_dsk->fblk_num==3)
    bits|=8192;
  if (!inner->owning_task && !outer->owning_task && !base->owning_task &&
      !bd->owning_task && !a->owning_task && !b->owning_task) bits|=16384;
  if (BlkRead(inner,out,170,2) && !MemCmp(buf,out,1024)) bits|=32768;
  bits|=ImageHandoff(inner,outer,base,buf,out)<<42;
  bits|=ImageLocks(inner,outer,base,buf,out)<<24;
cleanup:
  bd->flags=original;
  Cd(saved);
  if (r && Let2Drv(r,FALSE)) Unmount(r);
  if (q && Let2Drv(q,FALSE)) Unmount(q);
  Del("B:/Xfer.ISO.C",,,FALSE);
  if (created) BlkDevDel(created);
done:
  Free(ram);
  Free(saved);
  Free(buf);
  Free(out);
  return bits;
}

"Image transfers %X DONE\n",ImageTransfers;
