// Raw entries in Terry A. Davis's Kernel/BlkDev/FileSysFAT.HC.
// Use extra space to observe FATNameTo past the short extension.
U0 FATEntryProbe()
{
  U0 (*pack)(U16 *,U16 *,CDate);
  CDate (*unpack)(U16,U16);
  Bool (*to)(U8 *,U8 *),(*from)(U8 *,U8 *);
  I64 (*sum)(U8 *);
  Bool (*fill)(CFAT32DirEntry *,CDirEntry *,I64 *,CDate);
  Bool (*long_fill)(CDirEntry *,CFAT32DirEntryLong *,I64 *);
  Bool (*short_fill)(CDirEntry *,CFAT32DirEntry *,CDate);
  U8 name[64],buf[64],*stk=GetRSP;
  U16 t,d;
  I64 cnt=0,xsum=0,bits=0;
  CDate stamp;
  CDirEntry src,dst;
  CFAT32DirEntry entries[3];
  CFAT32DirEntryLong *ld=&entries;
  pack=&CDate2Dos;
  unpack=&Dos2CDate;
  to=&FATNameTo;
  from=&FATFromName;
  sum=&FATNameXSum;
  fill=&FAT32DirFill;
  long_fill=&DirLongNameFill;
  short_fill=&FAT32CDirFill;
  stamp=(*unpack)(0xBE7D,0x585D);
  (*pack)(&t,&d,stamp);
  if (t==0xBE7D && d==0x585D) bits|=1;
  if ((*to)(buf,"readme.Txt") && !MemCmp(buf,"README  TXT",11) &&
        (*sum)(buf)==0x73) bits|=2;
  if ((*from)(name,buf) && !StrCmp(name,"README.TXT")) bits|=4;
  if ((*to)(buf,"..") && (*from)(name,buf) && !StrCmp(name,"..")) bits|=8;
  MemSet(buf,0x55,sizeof(buf));
  if ((*to)(buf,"abcdefghijklmno.txt") &&
        !MemCmp(buf,"ABCDEFGHIJKLMNOTXT",18) && buf[18]==0x55) bits|=16;
  if (!(*to)(buf,"bad/name") && !MemCmp(buf,"           ",11)) bits|=32;
  MemSet(&src,0,sizeof(CDirEntry));
  StrCpy(src.name,"Long File Name.TXT");
  src.attr=0x20;
  src.size=1234567;
  src.clus=0xF1234567;
  src.datetime=stamp;
  if ((*fill)(&entries,&src,&cnt,0) && cnt==3 &&
        ld[0].ord==0x42 && ld[1].ord==1 &&
        ld[0].xsum==(*sum)(entries[2].name)) bits|=64;
  if ((*long_fill)(&dst,&ld[0],&xsum) && (*long_fill)(&dst,&ld[1],&xsum) &&
        !StrCmp(dst.name,src.name)) bits|=128;
  if ((*short_fill)(&dst,&entries[2],0) &&
        !StrCmp(dst.name,src.name) && dst.attr==src.attr &&
        dst.clus==src.clus && dst.size==src.size &&
        dst.datetime==src.datetime) bits|=256;
  ld[1].xsum++;
  if (!(*long_fill)(&dst,&ld[1],&xsum) && !xsum &&
        !dst.name[0] && !dst.clus && GetRSP==stk) bits|=512;
  "FAT entries %X DONE\n",bits;
}

FATEntryProbe;
