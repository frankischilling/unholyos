// Exercise the FAT32FilesFind lock in Terry A. Davis's FileSysFAT.HC.
#define SCAN_FAT_ENTRY_BYTES 32

I64 scan_blk[2],scan_offset[2],scan_versions;
U8 scan_entries[2][BLK_SIZE];
Bool scan_stop,scan_error;

Bool DirectoryScanMake(CDrv *dv)
{
  I64 i,j,clus,blk,sector,count=0;
  U8 *name,*buf=CAlloc(BLK_SIZE);
  Bool okay=FALSE;
  if (!buf || !DirMk("C:/ScanLock") ||
      !FileWrite("C:/ScanLock/A0.BIN",buf,8)) goto done;
  for (i=0;i<40;i++) {
    name=MStrPrint("C:/ScanLock/N%02d.BIN",i);
    okay=FileWrite(name,buf,8)!=0;
    Free(name);
    if (!okay) goto done;
  }
  okay=FALSE;
  if (!FileWrite("C:/ScanLock/A1.BIN",buf,8)) goto done;
  clus=Name2DirClus(dv,"/ScanLock");
  while (0<clus<0x0FFFFFF8 && count!=3) {
    blk=Clus2Blk(dv,clus);
    for (sector=0;sector<dv->spc && count!=3;sector++) {
      if (!BlkRead(dv,buf,blk+sector,1)) goto done;
      for (i=0;i<BLK_SIZE;i+=SCAN_FAT_ENTRY_BYTES)
        if (buf[i]=='A' && '0'<=buf[i+1]<='1' &&
            !MemCmp(buf+i+2,"      BIN",9)) {
          j=buf[i+1]-'0';
          scan_blk[j]=blk+sector;
          scan_offset[j]=i;
          MemCpy(scan_entries[j],buf,BLK_SIZE);
          count|=1<<j;
        }
    }
    clus=ClusNumNext(dv,clus);
  }
  okay=count==3 && scan_blk[0]!=scan_blk[1];
done:
  Free(buf);
  return okay;
}

U0 DirectoryScanWriter(U8 *arg)
{
  CDrv *dv=arg;
  U8 version;
  while (!scan_stop) {
    if (!DrvLock(dv)) {
      scan_error=TRUE;
      break;
    }
    version='B'-(scan_versions&1);
    scan_entries[0][scan_offset[0]]=scan_entries[1][scan_offset[1]]=version;
    scan_error=!BlkWrite(dv,scan_entries[0],scan_blk[0],1) ||
               !BlkWrite(dv,scan_entries[1],scan_blk[1],1);
    DrvUnlock(dv);
    if (scan_error) break;
    scan_versions++;
    Sleep(1);
  }
}

Bool DirectoryScanPair()
{
  CDirEntry *entries=FilesFind("C:/ScanLock/*",FUF_JUST_FILES),*de;
  I64 a=0,b=0;
  for (de=entries;de;de=de->next) {
    if (!StrCmp(de->name,"A0.BIN")) a|=1;
    if (!StrCmp(de->name,"A1.BIN")) a|=2;
    if (!StrCmp(de->name,"B0.BIN")) b|=1;
    if (!StrCmp(de->name,"B1.BIN")) b|=2;
  }
  DirTreeDel(entries);
  return a==3 && !b || b==3 && !a;
}

U0 DirectoryScanLockProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CTask *task;
  I64 checks=0,flags,cpu,i;
  Bool okay;
  if (dv && dv->fs_type==FSt_FAT32) {
    flags=dv->bd->flags;
    dv->bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
    if (DirectoryScanMake(dv) && DirectoryScanPair()) {
      checks|=1;
      scan_versions=0;
      scan_stop=scan_error=FALSE;
      cpu=0;
      if (mp_cnt>1) cpu=(Gs->num+1)%mp_cnt;
      if (task=Spawn(&DirectoryScanWriter,dv,"Directory versions",cpu,Fs)) {
        for (i=0;i<500 && !scan_versions && !scan_error;i++) Sleep(1);
        okay=scan_versions!=0;
        for (i=0;i<128 && okay;i++) {
          okay=DirectoryScanPair;
          if (!(i&7)) Sleep(1);
        }
        scan_stop=TRUE;
        for (i=0;i<500 && TaskValidate(task);i++) Sleep(1);
        if (TaskValidate(task)) {
          Kill(task);
          okay=FALSE;
        }
        if (okay) checks|=2;
        if (!scan_error && scan_versions>1 && !dv->owning_task &&
            !dv->bd->owning_task) checks|=4;
      }
    }
    dv->bd->flags=flags;
  }
  "Directory scan lock %X\n",checks;
}

DirectoryScanLockProbe;
