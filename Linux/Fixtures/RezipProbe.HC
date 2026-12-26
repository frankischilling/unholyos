// Exercise Terry A. Davis's unmodified Sup1CodeScraps/Rezip.HC.
// It replaces FileRead and FileWrite in this task. Run this probe last.
I64 RezipSample(CDrv *dv,U8 *name,I64 type,Bool check)
{
  I64 size=2048,n,attr=0,bits=0;
  U8 *plain,*buf;
  CArcCompress *arc;
  I64 (*put)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  U8 *(*get)(CDrv *,U8 *,U8 *,I64 *,I64 *);
  put=&FAT32FileWrite;
  get=&FAT32FileRead;
  if (type==CT_NONE) size=1;
  plain=CAlloc(size);
  if (type!=CT_7_BIT) MemSet(plain,0xE1,size);
  else MemSet(plain,'A',size);
  arc=CompressBuf(plain,size);
  if (arc->compression_type==type) {
    if (!check) {
      // The older archive had a zero-based type and three pad bytes.
      n=arc->compressed_size+3;
      buf=CAlloc(n+BLK_SIZE);
      MemCpy(buf,arc,sizeof(CArcCompress));
      buf(I64 *)[0]=n;
      buf[16]--;
      MemCpy(buf+20,&arc->body,n-20);
      if ((*put)(dv,"/",name,buf,n,Now,RS_ATTR_COMPRESSED)) bits=1;
    } else {
      buf=(*get)(dv,"/",name,&n,&attr);
      if (buf && n==arc->compressed_size && attr&RS_ATTR_COMPRESSED &&
          !MemCmp(buf,arc,n)) bits=2;
      Free(buf);
      buf=FileRead(name,&n,&attr);
      if (buf && n==size && !MemCmp(buf,plain,n) && !buf[n]) bits|=4;
    }
    Free(buf);
  }
  Free(plain);
  Free(arc);
  return bits;
}

U0 RezipProbe(U8 *source)
{
  I64 bits=0,letter=DrvNextFreeLet('A'),count=0,i,size;
  U64 hash=14695981039346656037;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  U8 *saved=DirCur,*data;
  U0 (*fmt)(U8,Bool);
  data=FileRead(source,&size);
  for (i=0;i<size;i++) hash=(hash^data[i])*1099511628211;
  Free(data);
  if (size!=5195 || hash!=0x2AD5357FE19E8A93)
    throw('Rezip');
  fmt=&FAT32Fmt;
  bd->max_blk=1023;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    dv=Fs->cur_dv;
    data=bd->RAM_dsk;
    if (dv->bd==bd && bd->type==BDT_RAM) {
      (*fmt)(letter,TRUE);
      if (dv->fs_type==FSt_FAT32) {
        bits|=RezipSample(dv,"R0.HC.Z",CT_NONE,FALSE);
        bits|=RezipSample(dv,"R7.HC.Z",CT_7_BIT,FALSE)<<3;
        bits|=RezipSample(dv,"R8.HC.Z",CT_8_BIT,FALSE)<<6;
        ExeFile2(source);
        if (Fs->cur_dv==dv)
          count=ExePrint("Rezip(\"R*.Z\");");
        if (count==3) bits|=512;
        bits|=RezipSample(dv,"R0.HC.Z",CT_NONE,TRUE);
        bits|=RezipSample(dv,"R7.HC.Z",CT_7_BIT,TRUE)<<3;
        bits|=RezipSample(dv,"R8.HC.Z",CT_8_BIT,TRUE)<<6;
        if (!FileFind("R0.HC") && !FileFind("R7.HC") && !FileFind("R8.HC"))
          bits|=1024;
      }
    }
    Cd(saved);
    BlkDevDel(bd);
    Free(data);
  }
  Free(saved);
  "Legacy archives %X DONE\n",bits;
}

if (FileFind("B:/Rezip.HC"))
  RezipProbe("B:/Rezip.HC");
else
  RezipProbe("::/Home/Supplemental/Sup1CodeScraps/Rezip.HC.Z");
