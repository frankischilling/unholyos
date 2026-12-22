// Check Terry A. Davis's DskFile.HC and the whole-block RedSea reads.
Bool WholeExtentMissing(U8 *filename,U8 *part,Bool invalid=FALSE)
{
  CDoc *doc=DocNew,*saved=Fs->put_doc;
  U8 *data,*report,*ptr,*msg,*bad,*cwd=DirCur,*after;
  I64 size=-1,attr=-1,i;
  Bool okay;
  Fs->put_doc=doc;
  data=FileRead(filename,&size,&attr);
  Fs->put_doc=saved;
  report=DocSave(doc);
  ptr=report;
  msg=MStrPrint("File not found: \"%s\".",part);
  bad=MStrPrint("Invalid FileName: \"%s\".",part);
  okay=!data && !size && !attr;
  for (i=0;i<4 && okay;i++) {
    if (invalid) {
      ptr=StrMatch("Invalid FileName: ",ptr);
      okay=ptr && StrMatch(bad,ptr)==ptr;
      if (!okay) break;
      ptr+=StrLen(bad);
    }
    ptr=StrMatch("File not found: ",ptr);
    okay=ptr && StrMatch(msg,ptr)==ptr;
    if (okay) ptr+=StrLen(msg);
  }
  Free(msg);
  msg=MStrPrint("File not found: \"%s\".",filename);
  if (okay) {
    ptr=StrMatch("File not found: ",ptr);
    okay=ptr && StrMatch(msg,ptr)==ptr &&
        !StrMatch("File not found: ",ptr+StrLen(msg)) &&
        !StrMatch("Invalid FileName: ",ptr+StrLen(msg));
  }
  after=DirCur;
  okay=okay && !StrCmp(cwd,after);
  Free(after);
  Free(cwd);
  Free(msg);
  Free(bad);
  Free(report);
  Free(data);
  DocDel(doc);
  return okay;
}

// FileRead reaches a raw reader only after a cache miss and a valid
// DirContextNew. The raw reader releases a lock the caller already held.
Bool WholeExtentLock(CDrv *dv,U8 *name,U8 *expected,Bool held)
{
  I64 size=-1,attr=-1;
  Bool okay;
  U8 *data;
  if (!DrvLock(dv)) return FALSE;
  data=FileRead(name,&size,&attr);
  if (held)
    okay=dv->owning_task==Fs && dv->bd->owning_task==Fs;
  else
    okay=!dv->owning_task && !dv->bd->owning_task;
  DrvUnlock(dv);
  if (expected)
    okay=okay && data && size==StrLen(expected) && !MemCmp(data,expected,size+1);
  else
    okay=okay && !data && !size && !attr;
  Free(data);
  return okay;
}

I64 WholeExtentContexts(CDrv *dv)
{
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  U8 *cwd=DirCur,*buf=CAlloc(BLK_SIZE),*data,*report;
  I64 checks=0,size,n;
  Fs->put_doc=doc;
  StrCpy(buf,"root");
  if (FileWrite("B:/Lookup.DD",buf,4) &&
      WholeExtentLock(dv,"B:/Lookup.DD","root",FALSE))
    checks|=1;
  StrCpy(buf,"zip");
  if (FileWrite("B:/ExtentDir/Lookup.DD.Z",buf,3) &&
      WholeExtentLock(dv,"B:/ExtentDir/Lookup.DD","zip",FALSE))
    checks|=2;
  if (DirMk("B:/ExtentDir/Sub") &&
      WholeExtentLock(dv,"B:/ExtentDir/Sub/Lookup.DD","root",FALSE))
    checks|=4;
  if (WholeExtentLock(dv,"B:/ExtentDir/Absent.DD",NULL,FALSE))
    checks|=8;
  if (WholeExtentLock(dv,"B:/NoDirectory/Absent.DD",NULL,TRUE))
    checks|=16;
  if (FileWrite("B:/Cached.DD.Z",buf,3,0,RS_ATTR_RESIDENT) &&
      WholeExtentLock(dv,"B:/Cached.DD","zip",TRUE))
    checks|=32;
  if (Cd("B:/")) {
    // Model a current directory removed by another task.
    Free(Fs->cur_dir);
    Fs->cur_dir=StrNew("/Vanished");
    DocClear(doc,1);
    data=FileRead("B:/Cached.DD");
    if (data && !StrCmp(data,"zip") && !StrCmp(Fs->cur_dir,"/Vanished"))
      checks|=64;
    Free(data);
    data=FileRead("B:/Lookup.DD",&size);
    report=DocSave(doc);
    if (data && size==4 && !StrCmp(data,"root") && Fs->cur_dv==dv &&
        !StrCmp(Fs->cur_dir,"/") && StrMatch("File not found: \"Vanished\".",report))
      checks|=128;
    Free(report);
    Free(data);
    Cd("/");
    if (FileWrite("B:/Fallback.DD.Z",buf,3)) {
      PUSHFD
      CLI
      n=Fs->swap_cnter;
      data=FileRead("B:/Lookup.DD");
      if (data && Fs->swap_cnter==n+2) checks|=256;
      Free(data);
      n=Fs->swap_cnter;
      data=FileRead("B:/Fallback.DD");
      if (data && !StrCmp(data,"zip") && Fs->swap_cnter==n+4) checks|=512;
      Free(data);
      n=Fs->swap_cnter;
      data=FileRead("B:/Cached.DD");
      if (data && Fs->swap_cnter==n) checks|=1024;
      Free(data);
      POPFD
    }
  }
  Cd(cwd);
  Free(cwd);
  Free(buf);
  Fs->put_doc=saved;
  DocDel(doc);
  return checks;
}

U0 WholeFileExtentProbe()
{
  CBlkDev *bd;
  CDrv *dv=Let2Drv('B',FALSE);
  CFile *f;
  CHashGeneric *cached;
  U8 *buf=MAlloc(2*BLK_SIZE),*data,*name="B:/ExtentData.BIN";
  I64 checks=0,size,attr,i;
  Bool old_raw=Raw(FALSE),old_silent=Silent(FALSE);
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=255;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1) dv=Let2Drv('B',FALSE);
  }
  if (!dv || !buf || dv->fs_type!=FSt_REDSEA) goto done;
  for (i=0;i<2*BLK_SIZE;i++) buf[i]=i*17+11;
  f=FOpen(name,"w",2);
  if (f) {
    if (FBlkWrite(f,buf,0,2)) {
      f->de.size=BLK_SIZE+7;
      FClose(f);
      data=FileRead(name,&size,&attr);
      if (data && size==BLK_SIZE+7 && !MemCmp(data,buf,size) && !data[size]) {
        checks|=1;
        if (MSize(data)>=2*BLK_SIZE+1 &&
            !MemCmp(data+size+1,buf+size+1,2*BLK_SIZE-size-1)) checks|=2;
      }
      Free(data);
    } else FClose(f);
  }
  name="B:/ExtentCache.BIN";
  if (FileWrite(name,buf,7,0,RS_ATTR_RESIDENT)) {
    cached=HashFind(name,adam_task->hash_table,HTT_FILE);
    if (cached && HashRemDel(cached,adam_task->hash_table)) {
      f=FOpen(name,"w+");
      if (f) {
        if (FBlkWrite(f,buf,0,1)) {
          FClose(f);
          data=FileRead(name,&size,&attr);
          if (data && size==7 && attr&RS_ATTR_RESIDENT && !data[size] &&
              MSize(data)>=BLK_SIZE+1 && !MemCmp(data+8,buf+8,BLK_SIZE-8))
            checks|=4;
          Free(data);
          data=FileRead(name,&size,&attr);
          if (data && size==7 && !attr && !MemCmp(data,buf,size) && !data[size])
            checks|=8;
          Free(data);
        } else FClose(f);
      }
    }
  }
  if (WholeExtentMissing("B:/ExtentAbsent/Never.DD","ExtentAbsent")) checks|=16;
  if (DirMk("B:/ExtentDir") &&
      WholeExtentMissing("B:/ExtentDir/Bad?/Never.DD","Bad?",TRUE)) checks|=32;
  checks|=WholeExtentContexts(dv)<<6;
done:
  Free(buf);
  Silent(old_silent);
  Raw(old_raw);
  "Whole file extent %X\n",checks;
}

WholeFileExtentProbe;
