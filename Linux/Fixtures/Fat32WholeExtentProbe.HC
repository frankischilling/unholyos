// Check the whole-block read in Terry A. Davis's FileSysFAT.HC.
Bool ExtentArchiveReject(U8 *name,I64 type,I64 expanded)
{
  CFile *f;
  CArcCompress *arc=CAlloc(BLK_SIZE);
  U8 *data=NULL;
  I64 size=-42,attr=-43;
  Bool caught=FALSE;
  arc->compressed_size=sizeof(CArcCompress);
  arc->expanded_size=expanded;
  arc->compression_type=type;
  f=FOpen(name,"w",1);
  if (f) {
    if (FBlkWrite(f,arc,0)) {
      f->de.size=sizeof(CArcCompress);
      FClose(f);
      try {
        data=FileRead(name,&size,&attr);
      } catch {
        caught=Fs->except_ch=='Compress';
        Fs->catch_except=TRUE;
      }
    } else FClose(f);
  }
  Free(data);
  Free(arc);
  return caught && size==-42 && attr==-43;
}

I64 ExtentArchiveChecks(U8 *name,U8 *alias)
{
  I64 checks=0,size,attr;
  U8 *data,*before="first line\n",*after="edited line\nsecond line\n";
  CDoc *doc;
  if (FileWrite(name,before,StrLen(before))) {
    data=FileRead(alias,&size,&attr);
    if (data && size==StrLen(before) && !MemCmp(data,before,size) &&
        !data[size] && attr&RS_ATTR_COMPRESSED) checks|=1;
    Free(data);
    doc=DocRead(name,DOCF_NO_CURSOR);
    DocClear(doc,1);
    DocPrint(doc,"%s",after);
    if (DocWrite(doc)) {
      DocDel(doc);
      doc=DocRead(name,DOCF_NO_CURSOR);
      data=DocSave(doc,&size);
      if (data && size==StrLen(after) && !MemCmp(data,after,size) &&
          doc->file_attr&RS_ATTR_COMPRESSED) checks|=2;
      Free(data);
    }
    DocDel(doc);
  }
  if (ExtentArchiveReject(name,0,0)) checks|=4;
  if (ExtentArchiveReject(name,CT_NONE,I64_MAX)) checks|=8;
  if (FileWrite(name,after,StrLen(after))) {
    data=FileRead(alias,&size,&attr);
    if (data && size==StrLen(after) && !MemCmp(data,after,size) &&
        !data[size] && attr&RS_ATTR_COMPRESSED) checks|=16;
    Free(data);
  }
  if (Del(name,,,FALSE)==1 && !FileFind(name)) checks|=32;
  return checks;
}

U0 Fat32WholeExtentProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CFile *f;
  U8 *buf=MAlloc(3*BLK_SIZE),*data,*name="C:/WEXTENT.BIN";
  I64 checks=0,size,i,flags;
  if (!dv || dv->fs_type!=FSt_FAT32 || !buf || FileFind(name)) goto done;
  flags=dv->bd->flags;
  dv->bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  for (i=0;i<3*BLK_SIZE;i++) buf[i]=i*23+13;
  f=FOpen(name,"w",3);
  if (f) {
    if (FBlkWrite(f,buf,0,3)) {
      f->de.size=2*BLK_SIZE+7;
      FClose(f);
      DrvLock(dv);
      data=FileRead(name,&size);
      if (!dv->owning_task && !dv->bd->owning_task) checks|=0x8000;
      DrvUnlock(dv);
      if (data && size==2*BLK_SIZE+7 && !MemCmp(data,buf,size) && !data[size]) {
        checks|=1;
        if (MSize(data)>=3*BLK_SIZE+1 &&
            !MemCmp(data+size+1,buf+size+1,3*BLK_SIZE-size-1)) checks|=2;
      }
      Free(data);
    } else FClose(f);
  }
  if (Del(name,,,FALSE)==1 && !FileFind(name)) checks|=4;
  checks|=ExtentArchiveChecks("C:/ZipEdit.DD.Z","C:/ZipEdit.DD")<<3;
  dv->bd->flags=flags;
  checks|=ExtentArchiveChecks("B:/ZipEdit.DD.Z","B:/ZipEdit.DD")<<9;
done:
  Free(buf);
  "FAT whole file extent %X\n",checks;
}
Fat32WholeExtentProbe;
