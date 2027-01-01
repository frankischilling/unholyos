I64 DrivePathExceptionProbe(I64 which)
{
  U8 *path="?:/Missing";
  U8 byte=0;
  I64 size=123,attr=456;
  try {
    switch (which) {
      case 0: Cd(path); break;
      case 1: Free(FileRead(path,&size,&attr)); break;
      case 2: FileWrite(path,&byte,1); break;
      case 3: DirTreeDel(FilesFind(path)); break;
      case 4: Del(path); break;
      case 5: DirMk(path); break;
      case 6: Dir(path); break;
      case 7: IsDir(path); break;
      case 8: Free(DirFile(path)); break;
    }
  } catch {
    Fs->catch_except=TRUE;
    return Fs->except_ch=='Drv' && size==123 && attr==456;
  }
  return FALSE;
}

I64 DriveDirCurProbe()
{
  I64 result=0;
  CTask *task=CAlloc(sizeof(CTask));
  CDrv *invalid=CAlloc(sizeof(CDrv));
  U8 *st;
  task->cur_dir=StrNew("/DriveProbe");
  st=DirCur(task);
  if (st && *st==Drv2Let && !StrCmp(st+1,":/DriveProbe")) result|=1;
  Free(st);
  task->cur_dv=invalid;
  try {
    Free(DirCur(task));
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Drv') result|=2;
  }
  Free(task->cur_dir);
  Free(task);
  Free(invalid);
  return result;
}

U0 DrivePathExceptionsProbe()
{
  // Count each allocation's header separately from its rounded data.
  static I64 data[9]={0,88,72,56,56,56,56,72,96};
  static I64 allocs[9]={0,5,4,3,3,3,3,4,6};
  I64 result=0,i,used,retained;
  Bool silent=Silent(FALSE),stable=TRUE,quiet=TRUE;
  U8 *before=DirCur,*after;
  for (i=0;i<9;i++) {
    used=Fs->data_heap->used_u8s;
    retained=data[i]+allocs[i]*offset(CMemUsed.start);
    if (DrivePathExceptionProbe(i) && Fs->data_heap->used_u8s-used==retained)
      result|=1<<i;
    after=DirCur;
    if (StrCmp(before,after)) stable=FALSE;
    Free(after);
    if (IsSilent!=(i>=7)) quiet=FALSE;
    Silent(FALSE);
  }
  if (!FileFind("?:/Missing") && !FilesFind("?:/Missing",FUF_SINGLE))
    result|=0x200;
  after=DirCur;
  if (stable && !StrCmp(before,after)) result|=0x400;
  if (quiet) result|=0x800;
  result|=DriveDirCurProbe<<12;
  Free(before);
  Free(after);
  Silent(silent);
  "Drive path exceptions %X\n",result;
}
DrivePathExceptionsProbe;
