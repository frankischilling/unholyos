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
    }
  } catch {
    Fs->catch_except=TRUE;
    return Fs->except_ch=='Drv' && size==123 && attr==456;
  }
  return FALSE;
}

U0 DrivePathExceptionsProbe()
{
  I64 result=0,i;
  Bool silent=Silent(FALSE),stable=TRUE,quiet=TRUE;
  U8 *before=DirCur,*after;
  for (i=0;i<8;i++) {
    if (DrivePathExceptionProbe(i)) result|=1<<i;
    after=DirCur;
    if (StrCmp(before,after)) stable=FALSE;
    Free(after);
    if (IsSilent!=(i==7)) quiet=FALSE;
    Silent(FALSE);
  }
  if (!FileFind("?:/Missing") && !FilesFind("?:/Missing",FUF_SINGLE))
    result|=0x100;
  after=DirCur;
  if (stable && !StrCmp(before,after)) result|=0x200;
  if (quiet) result|=0x400;
  Free(before);
  Free(after);
  Silent(silent);
  "Drive path exceptions %X\n",result;
}
DrivePathExceptionsProbe;
