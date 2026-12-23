// Terry A. Davis's FileSysFAT.HC visits deleted slots before it sees
// the old short entry. Exercise both sectors of a disposable directory.
U0 ReplacePad(U8 *buf,I64 count)
{
  I64 i;
  MemSet(buf,0,2*BLK_SIZE);
  for (i=0;i<count;i++) {
    MemCpy(buf+i*32,"VOLUME     ",11);
    buf[i*32+11]=RS_ATTR_VOL_ID;
  }
}

Bool ReplaceSlot(CDrv *dv,I64 c,U8 *buf,U8 *out,U8 *name,I64 src,
                 I64 first,I64 holes,I64 dest)
{
  Bool (*fill)(CFAT32DirEntry *,CDirEntry *,I64 *,CDate);
  CDirEntry de;
  I64 i,n;
  fill=&FAT32DirFill;
  MemSet(&de,0,sizeof(CDirEntry));
  StrCpy(de.name,name);
  de.datetime=Str2Date("2/29/24");
  ReplacePad(buf,29);
  for (i=0;i<holes;i++) buf[32*(first+i)]=0xE5;
  if (!(*fill)(buf+32*src,&de,&n,dv->fat32_local_time_offset)) return FALSE;
  ClusWrite(dv,buf,c,1);
  de.attr=RS_ATTR_HIDDEN;
  de.datetime=Str2Date("3/1/24");
  if (DirNew(dv,"/REPLACE",&de,FALSE)) return FALSE;
  ClusRead(dv,out,c,1);
  if (dest!=src)
    for (i=0;i<n;i++) buf[32*(src+i)]=0xE5;
  (*fill)(buf+32*dest,&de,&n,dv->fat32_local_time_offset);
  return !MemCmp(buf,out,2*BLK_SIZE);
}

// A w+ close republishes the old chain. FileWrite and preallocation
// first release the old name, so an adjacent single slot can suffice.
I64 ReplaceStream(CDrv *dv,I64 c,U8 *buf,U8 *out,I64 test)
{
  U8 *path="C:/REPLACE/Move.TXT",*data;
  CFile *f;
  CDirEntry de;
  I64 old,n,slot=4,bits=0;
  ReplacePad(buf,19);
  ClusWrite(dv,buf,c,1);
  MemSet(out,0x33,BLK_SIZE);
  old=FileWrite(path,out,BLK_SIZE);
  if (!old) return 0;
  ClusRead(dv,buf,c,1);
  if (buf[19*32]!=0x41 || buf[20*32]!='M') goto done;
  if (test==1 || test==3) {
    buf[18*32]=0xE5;
    slot=18;
    if (test==1) slot=19;
  } else
    buf[4*32]=buf[5*32]=0xE5;
  ClusWrite(dv,buf,c,1);
  MemSet(out,0x55,BLK_SIZE);
  if (test==3) {
    if (!FileWrite(path,out,BLK_SIZE)) goto done;
  } else {
    if (test==2) f=FOpen(path,"w",1);
    else f=FOpen(path,"w+");
    if (!f) goto done;
    FBlkWrite(f,out,0,1);
    FClose(f);
  }
  ClusRead(dv,out,c,1);
  if (out[slot*32]==0x41 && out[(slot+1)*32]=='M' &&
      (slot==19 || out[20*32]==0xE5) && (slot!=4 || out[19*32]==0xE5) &&
      !MemCmp(buf+6*32,out+6*32,12*32)) bits|=1;
  if (FileFind(path,&de)) {
    data=FileRead(path,&n);
    MemSet(out,0x55,BLK_SIZE);
    if (data && n==BLK_SIZE && !MemCmp(out,data,n) &&
        (test>=2 || de.clus==old)) bits|=2;
    Free(data);
    Free(de.full_name);
  }
done:
  Del(path,,,FALSE);
  return bits;
}

// Keep the old file between the directory clusters. A three-record
// replacement fits at the very end of the first cluster.
I64 ReplaceChain(CDrv *dv,I64 c,U8 *buf,U8 *out)
{
  Bool (*fill)(CFAT32DirEntry *,CDirEntry *,I64 *,CDate);
  I64 old=ClusAlloc(dv,0,1),next=ClusAlloc(dv,c,1),fresh=ClusAlloc(dv,0,1);
  I64 n,i,bits=0;
  U8 *path="C:/REPLACE/LongReplace.TXT",*data;
  U32 *fat=out;
  CDirEntry de;
  fill=&FAT32DirFill;
  ReplacePad(buf,32);
  buf[6*32]=buf[7*32]=0xE5;
  buf[29*32]=buf[30*32]=buf[31*32]=0xE5;
  ClusWrite(dv,buf,c,1);
  ReplacePad(out,10);
  MemSet(&de,0,sizeof(CDirEntry));
  StrCpy(de.name,"LongReplace.TXT");
  de.clus=old;
  de.size=BLK_SIZE;
  de.datetime=Str2Date("2/29/24");
  (*fill)(out+96,&de,&n,dv->fat32_local_time_offset);
  ClusWrite(dv,out,next,1);
  MemSet(out,0x73,2*BLK_SIZE);
  ClusWrite(dv,out,fresh,1);
  de.clus=fresh;
  DirNew(dv,"/REPLACE",&de,TRUE);
  (*fill)(buf+29*32,&de,&n,dv->fat32_local_time_offset);
  if (n==3 && next!=c+1 && ClusRead(dv,out,c,1)==next &&
      !MemCmp(buf,out,2*BLK_SIZE)) bits|=1;
  ClusRead(dv,out,next,1);
  if (out[96]==0xE5 && out[128]==0xE5 && out[160]==0xE5 &&
      out[64]=='V' && out[192]=='V') bits|=2;
  for (i=0;i<2;i++) {
    n=dv->fat1;
    if (i) n=dv->fat2;
    if (!BlkRead(dv,out,n+old/128,1) || fat[old%128]) break;
  }
  if (i==2) bits|=4;
  data=FileRead(path,&n);
  MemSet(out,0x73,BLK_SIZE);
  if (data && n==BLK_SIZE && !MemCmp(data,out,n)) bits|=8;
  Free(data);
  Del(path,,,FALSE);
  return bits;
}

// Terry A. Davis's DskCFile.HC reserves blocks without writing them.
// Contiguous allocation reuses the first free cluster after replacement.
I64 ReplaceExtent(CDrv *dv,U8 *buf,U8 *out)
{
  U8 *path="C:/REUSE.BIN.C";
  CFile *f;
  I64 first,c,bits=0;
  if (FileFind(path)) return 0;
  MemSet(buf,0x37,BLK_SIZE);
  MemSet(buf+BLK_SIZE,0x72,BLK_SIZE);
  first=FileWrite(path,buf,2*BLK_SIZE);
  if (!first) return 0;
  f=FOpen(path,"wc",1);
  if (f) {
    if (f->de.clus==first && f->max_blk==0 && FSize(f)==BLK_SIZE &&
        !(f->flags&FF_NEW_FILE)) bits|=1;
    MemSet(out,0,2*BLK_SIZE);
    if (FBlkRead(f,out,0,1) && !MemCmp(buf,out,BLK_SIZE)) bits|=2;
    MemSet(buf,0x43,BLK_SIZE);
    if (FBlkWrite(f,buf,0,1)) bits|=4;
    FClose(f);
  }
  if (BlkRead(dv,out,Clus2Blk(dv,first),2) &&
      !MemCmp(buf,out,2*BLK_SIZE)) bits|=8;
  f=FOpen(path,"w+c",2);
  if (f) {
    if (f->de.clus==first && f->max_blk==0 && FSize(f)==BLK_SIZE &&
        FBlkRead(f,out,0,1) && !MemCmp(buf,out,BLK_SIZE)) bits|=16;
    FClose(f);
  }
  MemSet(buf,0x29,BLK_SIZE);
  c=FileWrite(path,buf,7);
  if (c==first && BlkRead(dv,out,Clus2Blk(dv,c),2) &&
      !MemCmp(buf,out,2*BLK_SIZE)) bits|=32;
  if (Del(path,,,FALSE)==1) bits|=64;
  f=FOpen(path,"wc",2);
  if (f) {
    if (f->de.clus==first && FBlkRead(f,out,0,2) &&
        !MemCmp(buf,out,2*BLK_SIZE)) bits|=128;
    FClose(f);
    Del(path,,,FALSE);
  }
  return bits;
}

// Use the two-sector clusters on the disposable MakeFAT32 volume.
// Keep another allocation between two links and verify both FAT copies.
I64 ReplaceLinks(CDrv *dv,U8 *buf,U8 *out)
{
  U0 (*release)(CDrv *,I64);
  U8 *path="C:/SUB/RELINK.BIN",*wide="C:/SUB/WIDE.BIN.C";
  I64 i,j,fat,start,gap,last,c,bits=0;
  U32 *slots=out;
  CDirEntry de;
  CFile *f;
  if (FileFind(path) || FileFind(wide)) return 0;
  start=ClusAlloc(dv,0,1);
  gap=ClusAlloc(dv,0,1);
  last=ClusAlloc(dv,start,1);
  if (ClusNumNext(dv,start)!=last || last==start+1) return 0;
  MemSet(&de,0,sizeof(CDirEntry));
  StrCpy(de.name,"RELINK.BIN");
  de.clus=start;
  de.size=4*BLK_SIZE;
  DirNew(dv,"/SUB",&de,TRUE);
  MemSet(buf,0x6A,2*BLK_SIZE);
  f=FOpen(path,"w+");
  if (f) {
    if (f->de.clus==start && FBlkWrite(f,buf,2,2)) bits|=1;
    FClose(f);
  }
  if (BlkRead(dv,out,Clus2Blk(dv,last),2) && !MemCmp(out,buf,2*BLK_SIZE) &&
      Del(path,,,FALSE)==1) bits|=2;
  for (i=0;i<2;i++) {
    fat=dv->fat1;
    if (i) fat=dv->fat2;
    if (!BlkRead(dv,out,fat+start/128,1) || slots[start%128] ||
        !BlkRead(dv,out,fat+last/128,1) || slots[last%128] ||
        !BlkRead(dv,out,fat+gap/128,1) || slots[gap%128]<0x0FFFFFF8) break;
  }
  if (i==2) bits|=4;
  release=&FAT32FreeClus;
  (*release)(dv,gap);
  f=FOpen(wide,"wc",300);
  if (f) {
    start=f->de.clus;
    if (FBlkWrite(f,buf,298,2)) bits|=8;
    FClose(f);
    // A one-cluster file can also fit in an earlier hole.
    c=FileWrite(wide,buf,BLK_SIZE);
    if (2<=c<=start) {
      for (i=0;i<2;i++) {
        fat=dv->fat1;
        if (i) fat=dv->fat2;
        if (!BlkRead(dv,out,fat+c/128,1) || slots[c%128]<0x0FFFFFF8) break;
        for (j=0;j<150;j++) {
          if ((!j || !((start+j)%128)) &&
              !BlkRead(dv,out,fat+(start+j)/128,1)) break;
          if (start+j!=c && slots[(start+j)%128]) break;
        }
        if (j!=150) break;
      }
      if (i==2) bits|=16;
    }
    Del(wide,,,FALSE);
  }
  return bits;
}

U0 Fat32ReplaceProbe()
{
  Bool (*mk)(CDrv *,U8 *,U8 *,I64);
  CDrv *dv=Let2Drv('C',FALSE);
  CBlkDev *bd;
  CDirEntry de;
  U8 *buf=MAlloc(2*BLK_SIZE),*out=MAlloc(2*BLK_SIZE),*old=DirCur;
  U8 *a="A.TXT",*b="Pair.TXT",*d="LongNameXX.ZZZ";
  I64 bits=0,flags,c,i,links=0;
  mk=&FAT32MkDir;
  if (!dv) {
    bd=BlkDevNextFreeSlot('C',BDT_ATA);
    bd->base0=0x1F0;
    bd->base1=0x3F4;
    bd->unit=0;
    BlkDevAdd(bd,,FALSE,FALSE);
    dv=Let2Drv('C',FALSE);
  }
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->spc!=2 ||
      dv->drv_offset!=2048 || dv->size!=132130 || FileFind("C:/REPLACE") ||
      !Cd("C:/")) goto done;
  flags=dv->bd->flags;
  dv->bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  if ((*mk)(dv,"/","REPLACE",0) && FileFind("C:/REPLACE",&de)) {
    c=de.clus;
    Free(de.full_name);
    if (ReplaceSlot(dv,c,buf,out,a,9,3,2,3)) bits|=1;
    if (ReplaceSlot(dv,c,buf,out,b,9,6,2,6)) bits|=2;
    if (ReplaceSlot(dv,c,buf,out,d,21,4,5,4)) bits|=4;
    if (ReplaceSlot(dv,c,buf,out,b,21,15,3,16)) bits|=8;
    if (ReplaceSlot(dv,c,buf,out,d,21,13,3,13)) bits|=16;
    if (ReplaceSlot(dv,c,buf,out,d,21,14,4,21)) bits|=32;
    if (ReplaceSlot(dv,c,buf,out,b,19,18,1,19)) bits|=64;
    if (ReplaceSlot(dv,c,buf,out,b,3,6,5,3)) bits|=128;
    for (i=0;i<4;i++) bits|=ReplaceStream(dv,c,buf,out,i)<<(8+2*i);
    bits|=ReplaceChain(dv,c,buf,out)<<16;
    Del("C:/REPLACE",,TRUE,FALSE);
    bits|=ReplaceExtent(dv,buf,out)<<20;
    links=ReplaceLinks(dv,buf,out);
  }
  dv->bd->flags=flags;
  Cd(old);
done:
  Free(buf);
  Free(out);
  Free(old);
  "FAT32 replacement %X %X DONE\n",bits,links;
}
Fat32ReplaceProbe;
