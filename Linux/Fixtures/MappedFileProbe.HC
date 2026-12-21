// Terry A. Davis's DskCFile.HC and DskFile.HC select the mapped drive.
U0 MappedFileProbe()
{
  CDrv *ram,*copy=CAlloc(sizeof(CDrv));
  CBlkDev *bd;
  CFile *f;
  U8 *block=CAlloc(BLK_SIZE),*saved=DirCur,*name="B:/MapRead/Version.DD",*data;
  I64 size,bits=0;
  Bool quiet=Silent;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=255;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  ram=Let2Drv('B');
  StrCpy(block,"mapped");
  if (!DirMk("B:/MapRead") || !Cd("B:/MapRead") ||
      !FileWrite(name,block,6)) goto done;
  MemCpy(copy,ram,sizeof(CDrv));
  copy->fs_type|=1<<FStf_DISABLE;
  Fs->cur_dv=copy;
  if (FileFind(name) && Fs->cur_dv==ram) bits|=1;
  Fs->cur_dv=copy;
  f=FOpen(name,"r");
  if (f && f->dv==ram && FSize(f)==6) bits|=2;
  if (Fs->cur_dv==ram) bits|=4;
  FClose(f);
  Fs->cur_dv=copy;
  data=FileRead("Version.DD",&size);
  if (data && size==6 && !StrCmp(data,"mapped")) bits|=8;
  if (Fs->cur_dv==ram && !StrCmp(Fs->cur_dir,"/MapRead")) bits|=16;
  Free(data);
  Fs->cur_dv=copy;
  data=FileRead("B:/MapRead/NoFile.DD",&size);
  if (!data && !size && Fs->cur_dv==ram) bits|=32;
  Free(data);
  Fs->cur_dv=copy;
  f=FOpen("New.DD","w",1);
  if (f && f->dv==ram && Fs->cur_dv==ram && FBlkWrite(f,block)) bits|=64;
  FClose(f);
  Fs->cur_dv=ram;
  data=FileRead("New.DD",&size);
  if (data && size==BLK_SIZE && !MemCmp(data,block,BLK_SIZE)) bits|=128;
  Free(data);

  // A resident hit never enters a directory context.
  if (FileWrite("InMem.DD",block,6,0,RS_ATTR_RESIDENT)) {
    Fs->cur_dv=copy;
    data=FileRead("InMem.DD",&size);
    if (data && size==6 && !StrCmp(data,"mapped") && Fs->cur_dv==copy) bits|=256;
    Free(data);
    Fs->cur_dv=ram;
    FileWrite("InMem.DD",block,6);
  }

  // The saved letter can also disappear before the next lookup.
  copy->drv_let='?';
  Fs->cur_dv=copy;
  try {
    FClose(FOpen("Version.DD","r"));
  } catch {
    if (Fs->except_ch=='Drv') bits|=512;
    Fs->catch_except=TRUE;
  }
  size=123;
  try {
    Free(FileRead("Version.DD",&size));
  } catch {
    if (Fs->except_ch=='Drv' && size==123) bits|=1024;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=ram;
done:
  Cd(saved);
  Free(block);
  Free(saved);
  Free(copy);
  Silent(quiet);
  "Mapped file %X\n",bits;
}
MappedFileProbe;
