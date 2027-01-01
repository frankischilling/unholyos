// Fail after CopySingle and CopySingleZ open or read the source.
// The diagnostic hook runs at "Copying" in Terry A. Davis's DskCopy.HC.
CTask *copy_failure_task;
CBlkDev *copy_failure_device;
I64 copy_failure_action;
Bool copy_failure_seen;

Bool CopyFailureOutput(U8 *s)
{
  if (Fs!=copy_failure_task)
    return FALSE;
  if (!copy_failure_seen && !StrNCmp(s,"Copying ",8)) {
    copy_failure_seen=TRUE;
    if (copy_failure_action==1)
      Del("B:/CopyAway",,TRUE,FALSE);
    else
      copy_failure_device->flags|=BDF_READ_ONLY;
  }
  return TRUE;
}

I64 CopyFailure(U8 *src,U8 *dst)
{
  I64 error=0;
  try {
    CopySingle(src,dst);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  return error;
}

U0 CopyFailureProbe()
{
  I64 bits=0,used,error,flags;
  CDrv *dv=Let2Drv('B',FALSE),*previous=Fs->cur_dv;
  CBlkDev *bd;
  CKeyDevEntry *hook;
  U8 *old=StrNew(Fs->cur_dir),*src="B:/CopyFail.BIN";
  U8 *dst="B:/CopyAway/Empty.BIN",*zip="B:/CopyFail.BIN.Z";
  Bool raw=Raw(OFF);
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=2047;
    BlkDevAdd(bd,,FALSE,TRUE);
    dv=Let2Drv('B');
  }
  if (dv->bd->type!=BDT_RAM || FileFind(src) || FileFind(zip) ||
      IsDir("B:/CopyAway"))
    goto done;
  FileWrite(src,"",0);
  if (!FileFind(src) || !DirMk("B:/CopyAway"))
    goto done;
  bits|=1;
  bd=dv->bd;
  flags=bd->flags;
  copy_failure_task=Fs;
  copy_failure_device=bd;
  hook=KeyDevAdd(NULL,&CopyFailureOutput,0x20000000);
  copy_failure_seen=FALSE;
  copy_failure_action=1;
  used=Fs->data_heap->used_u8s;
  error=CopyFailure(src,dst);
  if (copy_failure_seen && !IsDir("B:/CopyAway")) bits|=2;
  if (error=='File') bits|=4;
  if (!dv->owning_task && !bd->owning_task && Fs->cur_dv==previous &&
      !StrCmp(Fs->cur_dir,old)) bits|=8;
  // Each failure leaves six allocations in the throwing task. The header
  // size follows the running kernel, including its heap debug fields.
  if (Fs->data_heap->used_u8s-used==67424+6*offset(CMemUsed.start)) bits|=16;
  FileWrite(src,"Hello",5);
  copy_failure_seen=FALSE;
  copy_failure_action=2;
  used=Fs->data_heap->used_u8s;
  error=CopyFailure(src,zip);
  bd->flags=flags;
  if (copy_failure_seen && error=='BlkDev') bits|=32;
  if (!FileFind(zip) && !dv->owning_task && !bd->owning_task) bits|=64;
  if (Fs->data_heap->used_u8s-used==632+6*offset(CMemUsed.start)) bits|=128;
  KeyDevRem(hook);
  copy_failure_task=NULL;
  if (DirMk("B:/CopyAway") && CopySingle(src,dst) && FileFind(dst))
    bits|=256;
  Del(src,,,FALSE);
  Del(dst,,,FALSE);
  Del(zip,,,FALSE);
  Del("B:/CopyAway",,TRUE,FALSE);
done:
  // A protected compressed write leaves its destination drive selected.
  if (Fs->cur_dv!=previous)
    Drv(Drv2Let(previous));
  Cd(old);
  Free(old);
  Raw(raw);
  "Copy failure %X DONE\n",bits;
}

CopyFailureProbe;
