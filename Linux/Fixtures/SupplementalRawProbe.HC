U0 SupplementalRawProbe()
{
  I64 res=0,raw_size=0,attr=0,size=0;
  U8 *buf,*raw,*expanded,*direct;
  CDrv *dv=Let2Drv('B');
  buf=CAlloc(1024);
  MemSet(buf,'X',513);
  if (FileWrite("B:/PACK.HC.Z",buf,513)) res|=1;
  raw=FileReadRaw("B:/PACK.HC.Z",&raw_size,&attr);
  if (raw && raw_size>0 && raw_size<513 &&
      attr&RS_ATTR_COMPRESSED && !raw[raw_size]) res|=2;
  direct=RedSeaFileRead(dv,"/","PACK.HC.Z",&size,&attr);
  if (direct && raw && size==raw_size && !MemCmp(direct,raw,raw_size)) res|=4;
  Free(direct);
  size=123; attr=123;
  direct=RedSeaFileRead(dv,"/","PACK.HC",&size,&attr);
  if (!direct && !size && !attr) res|=8;
  Free(direct);
  if (raw && FileWriteRaw("B:/COPY.HC.Z",raw,raw_size)) res|=16;
  expanded=FileRead("B:/COPY.HC.Z",&size);
  if (expanded && size==513 && !MemCmp(expanded,buf,513)) res|=32;
  Free(expanded);
  if (RedSeaFileWrite(dv,"/","RAW.TXT",buf,513,Now,0)) res|=64;
  direct=FileReadRaw("B:/RAW.TXT",&size,&attr);
  if (direct && size==513 && !direct[513] && !MemCmp(direct,buf,513)) res|=128;
  Free(direct); Free(raw);
  dv=Let2Drv('C');
  if (FileWrite("C:/PACK.HC.Z",buf,513)) res|=256;
  raw=FileReadRaw("C:/PACK.HC.Z",&raw_size,&attr);
  if (raw && raw_size>0 && raw_size<513 && attr&RS_ATTR_COMPRESSED && !raw[raw_size]) res|=512;
  direct=FAT32FileRead(dv,"/","PACK.HC.Z",&size,&attr);
  if (direct && raw && size==raw_size && !MemCmp(direct,raw,raw_size)) res|=1024;
  Free(direct);
  if (raw && FileWriteRaw("C:/COPY.HC.Z",raw,raw_size)) res|=2048;
  expanded=FileRead("C:/COPY.HC.Z",&size);
  if (expanded && size==513 && !MemCmp(expanded,buf,513)) res|=4096;
  Free(expanded); Free(raw); Free(buf);
  "Supplemental raw %X DONE\n",res;
}
SupplementalRawProbe;

// Terry A. Davis's FileSysRedSea.HC and FileSysFAT.HC release both
// locks after a raw read, even when the caller already owns the drive.
U0 SupplementalReadLocks()
{
  CDrv *dv;
  U8 *buf,*name;
  I64 i,j,mask=0,size,attr;
  for (i=0;i<2;i++) {
    dv=Let2Drv('B'+i);
    for (j=0;j<2;j++) {
      if (j) name="Absent.HC"; else name="PACK.HC.Z";
      size=attr=123;
      if (!DrvLock(dv)) break;
      if (i)
        buf=FAT32FileRead(dv,"/",name,&size,&attr);
      else
        buf=RedSeaFileRead(dv,"/",name,&size,&attr);
      if (!dv->owning_task && !dv->bd->owning_task &&
          ((j && !buf && !size && !attr) ||
           (!j && buf && size>0 && attr&RS_ATTR_COMPRESSED)))
        mask|=1<<(2*i+j);
      DrvUnlock(dv);
      Free(buf);
    }
  }
  "Raw read locks %X DONE\n",mask;
}
SupplementalReadLocks;

// Terry A. Davis's FileRaw.HC and DskFile.HC use the same HTT_FILE entry.
I64 RawResident(U8 *name,U8 *alias)
{
  I64 bits=0,size,attr;
  CHashGeneric *first,*after;
  CArcCompress *arc;
  U8 *buf=MAlloc(BLK_SIZE),*copy;
  MemSet(buf,'R',BLK_SIZE);
  arc=CompressBuf(buf,7);
  if (FileWriteRaw(name,arc,arc->compressed_size,0,RS_ATTR_RESIDENT)) {
    first=HashFind(name,adam_task->hash_table,HTT_FILE);
    copy=FileRead(alias,&size);
    if (first && copy && size==7 && !MemCmp(copy,buf,7) && !copy[7]) bits|=1;
    Free(copy);
    Free(arc);
    MemSet(buf,'T',BLK_SIZE);
    arc=CompressBuf(buf,23);
    if (FileWrite(name,buf,23,0,RS_ATTR_RESIDENT)) {
      after=HashFind(name,adam_task->hash_table,HTT_FILE);
      if (after && after==first && after->user_data1==arc->compressed_size &&
          MSize(after->user_data0)==MSize(arc)) bits|=2;
      copy=FileReadRaw(alias,&size,&attr);
      if (copy && size==arc->compressed_size && !MemCmp(copy,arc,size) &&
          !copy[size] && attr==RS_ATTR_COMPRESSED) bits|=4;
      Free(copy);
    }
    if (FileWriteRaw(name,arc,arc->compressed_size) &&
        !HashFind(name,adam_task->hash_table,HTT_FILE)) bits|=8;
  }
  Free(arc);
  Free(buf);
  return bits;
}

U0 SupplementalResident()
{
  I64 b=RawResident("B:/HOT.DD.Z","B:/HOT.DD");
  I64 c=RawResident("C:/HOT.DD.Z","C:/HOT.DD");
  "Raw resident %X %X DONE\n",b,c;
}
SupplementalResident;

// RedSeaFileWrite and FAT32FileWrite in Terry A. Davis's FileSys*.HC
// store the byte count in the directory, then transfer whole sectors.
I64 RawWriteSectors(U8 *name)
{
  U8 *buf,*copy,*disk=MAlloc(3*BLK_SIZE);
  I64 i,j,len,blks,size,c,bits=0;
  CFile *f;
  for (i=0;i<3;i++) {
    if (!i) {
      buf=MAlloc(3*BLK_SIZE);
      len=2*BLK_SIZE+7;
    } else if (i==1) {
      buf=AMAlloc(BLK_SIZE);
      len=13;
    } else {
      buf=MAllocAligned(2*BLK_SIZE,64,,3);
      len=BLK_SIZE+1;
    }
    blks=(len+BLK_SIZE-1)/BLK_SIZE;
    for (j=0;j<blks*BLK_SIZE;j++) buf[j]=j*23+i+9;
    if (i==1) c=FileWriteRaw(name,buf,len);
    else c=FileWrite(name,buf,len);
    if (c) {
      f=FOpen(name,"r");
      if (f) {
        MemSet(disk,0,3*BLK_SIZE);
        if (f->de.size==len && FBlkRead(f,disk,0,blks) &&
            !MemCmp(disk,buf,blks*BLK_SIZE)) bits|=1<<(2*i);
        FClose(f);
      }
      copy=FileReadRaw(name,&size);
      if (copy && size==len && !copy[len] && !MemCmp(copy,buf,len) &&
          MSize(copy)>=blks*BLK_SIZE &&
          !MemCmp(copy+len+1,buf+len+1,blks*BLK_SIZE-len-1)) bits|=2<<(2*i);
      Free(copy);
    }
    Free(buf);
  }
  Free(disk);
  return bits;
}

// ClusBlkWrite leaves the rest of a FAT cluster untouched. Contiguous
// allocation picks the same first free cluster again after Del.
Bool RawClusterTail()
{
  CDrv *dv=Let2Drv('C');
  U8 *buf=MAlloc(2*BLK_SIZE),*disk=MAlloc(2*BLK_SIZE);
  I64 c;
  Bool ok=FALSE;
  MemSet(buf,'Z',2*BLK_SIZE);
  c=FAT32FileWrite(dv,"/","TAIL.BIN",buf,2*BLK_SIZE,Now,RS_ATTR_CONTIGUOUS);
  if (dv->spc==2 && c && Del("C:/TAIL.BIN",,,FALSE)==1) {
    MemSet(buf,'A',BLK_SIZE);
    if (FAT32FileWrite(dv,"/","TAIL.BIN",buf,5,Now,RS_ATTR_CONTIGUOUS)==c &&
        BlkRead(dv,disk,Clus2Blk(dv,c),2) && !MemCmp(buf,disk,2*BLK_SIZE))
      ok=TRUE;
  }
  Free(disk);
  Free(buf);
  return ok;
}

U0 SupplementalWriteSectors()
{
  I64 b=RawWriteSectors("B:/SECTOR.BIN");
  I64 c=RawWriteSectors("C:/SECTOR.BIN");
  "Raw write sectors %X %X %d DONE\n",b,c,RawClusterTail;
}
SupplementalWriteSectors;

// Called only on UnholyOS. Short buffers have no complete sector to copy.
Bool RawShortBuffer(U8 *name,U8 *src,I64 len)
{
  I64 size,i,limit=(len+BLK_SIZE-1)/BLK_SIZE*BLK_SIZE;
  U8 *copy;
  Bool ok=FALSE;
  if (FileWriteRaw(name,src,len)) {
    copy=FileReadRaw(name,&size);
    if (copy && size==len && !MemCmp(copy,src,len) && MSize(copy)>=limit) {
      for (i=len;i<limit && !copy[i];i++);
      ok=i==limit;
    }
    Free(copy);
  }
  return ok;
}

U0 RawWriteBounds()
{
  U8 local[16],*buf=MAllocAligned(BLK_SIZE+12,64,,3);
  MemSet(local,'L',16);
  MemSet(buf,'M',BLK_SIZE+12);
  "Raw short buffers %d %d %d DONE\n",
      RawShortBuffer("B:/SHORT.BIN","short source",3),
      RawShortBuffer("C:/LOCAL.BIN",local,5),
      RawShortBuffer("C:/ALIGNED.BIN",buf,BLK_SIZE+2);
  Free(buf);
}

U0 SupplementalRawDriveProbe()
{
  I64 noreg res=0,size=123,attr=456;
  CDirContext *dirc;
  try {
    dirc=DirContextNew("?:/Missing.HC");
    DirContextDel(dirc);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Drv')
      res|=1;
  }
  try {
    Free(FileReadRaw("?:/Missing.HC"));
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Drv')
      res|=2;
  }
  try {
    FileWriteRaw("?:/Missing.HC","x",1);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Drv')
      res|=4;
  }
  try {
    Free(RedSeaFileRead(NULL,"/","PACK.HC.Z",&size,&attr));
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Drv' && size==123 && attr==456)
      res|=8;
  }
  try {
    Free(FAT32FileRead(NULL,"/","PACK.HC.Z",&size,&attr));
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='Drv' && size==123 && attr==456)
      res|=16;
  }
  "Raw drive exceptions %X DONE\n",res;
}

SupplementalRawDriveProbe;

U0 SupplementalRawMediaProbe(U8 *name)
{
  I64 n=0,m=0,attr=0,j,c,l=0,k=0,ok=0;
  U64 hash=0;
  U8 *raw,*plain,*copy=NULL,*expanded=NULL;
  raw=FileReadRaw(name,&n,&attr);
  plain=FileRead(name,&m);
  if (raw && plain && attr&RS_ATTR_COMPRESSED && !raw[n] && !plain[m]) {
    for (j=0;j<m;j++) hash=hash*31+plain[j];
    c=FileWriteRaw("B:/Disc.HC.Z",raw,n);
    copy=FileReadRaw("B:/Disc.HC.Z",&l);
    expanded=FileRead("B:/Disc.HC",&k);
    if (c && copy && expanded && l==n && k==m &&
        !MemCmp(copy,raw,n) && !MemCmp(expanded,plain,m)) ok=1;
  }
  Free(raw); Free(plain); Free(copy); Free(expanded);
  "Raw disc %d %d %X DONE\n",ok,m,hash;
}
