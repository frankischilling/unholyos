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
done:
  Free(buf);
  Silent(old_silent);
  Raw(old_raw);
  "Whole file extent %X\n",checks;
}

WholeFileExtentProbe;
