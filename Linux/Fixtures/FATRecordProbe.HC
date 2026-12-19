// Directory record boundaries in Terry A. Davis's Kernel/BlkDev/FileSysFAT.HC.
Bool FATRecordRaw(U8 *name,I64 addr)
{
  CHashExport *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  return e && e->type&HTF_IMM && e->val==addr &&
        !HashFind(name,Fs->hash_table,HTT_FUN);
}

U0 FATRecordProbe()
{
  U0 (*pack)(U16 *,U16 *,CDate);
  CDate (*unpack)(U16,U16);
  Bool (*fill)(CFAT32DirEntry *,CDirEntry *,I64 *,CDate);
  Bool (*long_fill)(CDirEntry *,CFAT32DirEntryLong *,I64 *);
  Bool (*short_fill)(CDirEntry *,CFAT32DirEntry *,CDate);
  U8 *map=&fat_long_name_map,*stk=GetRSP;
  I64 cnt=0,bits=0,xsum=0,day=1<<32;
  CDirEntry src,dst;
  CFAT32DirEntry entries[3];
  CFAT32DirEntryLong *ld=&entries;
  U16 t,d;
  pack=&CDate2Dos;
  unpack=&Dos2CDate;
  fill=&FAT32DirFill;
  long_fill=&DirLongNameFill;
  short_fill=&FAT32CDirFill;
  if (FATRecordRaw("CDate2Dos",pack) && FATRecordRaw("Dos2CDate",unpack) &&
        FATRecordRaw("FATNameTo",&FATNameTo) && FATRecordRaw("FATFromName",&FATFromName) &&
        FATRecordRaw("FATNameXSum",&FATNameXSum)) bits|=1;
  if (FATRecordRaw("FAT32DirFill",fill) && FATRecordRaw("DirLongNameFill",long_fill) &&
        FATRecordRaw("FAT32CDirFill",short_fill) && FATRecordRaw("fat_long_name_map",map) &&
        map[0]==1 && map[5]==14 && map[11]==28 && map[12]==30) bits|=2;
  (*pack)(&t,&d,(*unpack)(0,0x21)-day);
  if (!t && d==0xFF9F) bits|=4;
  (*pack)(&t,&d,(*unpack)(0,0xFF9F)+day);
  if (!t && d==0x21) bits|=8;
  MemSet(&src,0,sizeof(CDirEntry));
  MemSet(&dst,0,sizeof(CDirEntry));
  StrCpy(src.name,"SUB");
  src.attr=RS_ATTR_DIR;
  src.size=12345;
  if ((*fill)(&entries,&src,NULL,0) && src.datetime && !entries[0].size) bits|=16;
  src.datetime=(*unpack)(0,0x585D);
  if ((*fill)(&entries,&src,&cnt,day) && cnt==1 && entries[0].WrtDate==0x5861 &&
        (*short_fill)(&dst,&entries[0],day) && !StrCmp(dst.name,"SUB") &&
        dst.datetime==src.datetime) bits|=32;
  StrCpy(src.name,"abcdefghijklm");
  if ((*fill)(&entries,&src,&cnt,0) && cnt==2 && ld[0].ord==0x41 &&
        ld[0].name3[1]=='m') bits|=64;
  StrCpy(src.name,"abcdefghijklmn");
  if ((*fill)(&entries,&src,&cnt,0) && cnt==3 && ld[0].ord==0x42 &&
        ld[0].name1[0]=='n' && !ld[0].name1[1] && ld[0].name1[2]==0xFFFF) bits|=128;
  StrCpy(src.name,"abcdefghijklmnopqrstuvwxy");
  if ((*fill)(&entries,&src,&cnt,0) && cnt==3 &&
        (*long_fill)(&dst,&ld[0],&xsum) && (*long_fill)(&dst,&ld[1],&xsum) &&
        !StrCmp(src.name,dst.name)) bits|=256;
  ld[1].zero=1;
  if (!(*long_fill)(&dst,&ld[1],&xsum) && !dst.name[0] && !xsum &&
        GetRSP==stk) bits|=512;
  "FAT records %X DONE\n",bits;
}

FATRecordProbe;
