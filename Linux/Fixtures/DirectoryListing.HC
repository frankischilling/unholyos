CTask *listing_owner;
I64 listing_n,listing_argc[24],listing_pc[24][6];
U8 listing_text[24][128];

Bool ListingText(U8 *s)
{
  I64 i,j,*bp=GetRBP;
  if (Fs!=listing_owner) return FALSE;
  j=listing_n++;
  if (j<24) {
    if (StrLen(s)<128) StrCpy(listing_text[j],s);
    for (i=0;i<6;i++) listing_pc[j][i]=Caller(i);
    bp=*bp;
    if (ChkPtr(bp) && ChkPtr(*bp)) {
      bp=*bp;
      listing_argc[j]=bp[3];
    }
  }
  return TRUE;
}

Bool ListingKey(I64 ch,I64 sc)
{
  I64 i,j;
  if (Fs!=listing_owner) return FALSE;
  j=listing_n++;
  if (j<24) {
    if (ch=='\n' && !sc) listing_argc[j]=-1;
    for (i=0;i<6;i++) listing_pc[j][i]=Caller(i);
  }
  return TRUE;
}

Bool ListingSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(listing_pc[j][i],&off);
  return h && h->str && !StrCmp(h->str,name) && off>0;
}

Bool ListingRow(I64 j,I64 argc,U8 *text=NULL,U8 *site="Dir",Bool nested=FALSE)
{
  if (j>=listing_n || listing_argc[j]!=argc ||
      text && StrCmp(listing_text[j],text) || !ListingSite(j,3,site)) return FALSE;
  if (argc<0) {
    if (!ListingSite(j,0,"ListingKey") || !ListingSite(j,1,"PutKey") ||
        !ListingSite(j,2,"PutChars")) return FALSE;
  } else if (!ListingSite(j,0,"ListingText") || !ListingSite(j,1,"PutS") ||
             !ListingSite(j,2,"Print")) return FALSE;
  if (nested)
    return ListingSite(j,4,"Dir") && ListingSite(j,5,"ListingCases");
  return ListingSite(j,4,"ListingCases");
}

I64 ListingCases(I64 letter,Bool raw)
{
  CKeyDevEntry *hook;
  Bool save=Raw(raw),made;
  U8 *s,*dir="BOX/TWO",*st,*sp=GetRSP;
  I64 bits=0,n;
  if (raw) dir="BOX/THREE";
  listing_owner=Fs;
  listing_n=0;
  MemSet(listing_text,0,sizeof(listing_text));
  MemSet(listing_argc,0xFE,sizeof(listing_argc));
  hook=KeyDevAdd(&ListingKey,&ListingText,0x20000000,TRUE);
  PutFileLink(NULL);
  PutDirLink(NULL);
  PutFileLink("one","B:/one");
  PutFileLink("two","B:/two",22,TRUE);
  PutFileLink("A0:0x1234",NULL,44);
  PutFileLink("A0:Address");
  PutFileLink("BOX/ONE.TXT",NULL,88);
  PutFileLink("BOX/ONE.TXT",NULL,0,TRUE);
  PutDirLink("BOX");
  n=Dir("BOX/ONE.TXT");
  n+=Dir("BO?",TRUE);
  n+=Dir("BOX/NONE*");
  made=DirMk(dir);
  KeyDevRem(hook);
  listing_owner=NULL;
  Raw(save);
  if (n==2 && made && listing_n==19 && sp==GetRSP) bits|=1;
  if (raw) {
    if (ListingRow(0,1,"one","PutFileLink")) bits|=2;
    if (ListingRow(1,2,"two,0022","PutFileLink")) bits|=4;
    if (ListingRow(2,2,"A0:0x1234,0044","PutFileLink")) bits|=8;
    if (ListingRow(3,1,"A0:Address","PutFileLink")) bits|=16;
    if (ListingRow(4,2,"BOX/ONE.TXT,0088","PutFileLink")) bits|=32;
    if (ListingRow(5,1,"BOX/ONE.TXT","PutFileLink")) bits|=64;
    if (ListingRow(6,1,"BOX","PutDirLink")) bits|=128;
    if (ListingRow(10,1,"ONE.TXT","PutFileLink",TRUE)) bits|=256;
    if (ListingRow(15,1,"BOX","PutDirLink",TRUE)) bits|=512;
  } else {
    if (ListingRow(0,2,"$$LK,\"one\",A=\"FI:B:/one\"$$","PutFileLink")) bits|=2;
    if (ListingRow(1,4,"$$LK,\"two,0022\",A=\"PL:B:/two,22\"$$","PutFileLink")) bits|=4;
    if (ListingRow(2,4,"$$LK,\"0x1234,0044\",A=\"AL:0x1234,44\"$$","PutFileLink")) bits|=8;
    if (ListingRow(3,2,"$$LK,\"Address\",A=\"AI:Address\"$$","PutFileLink")) bits|=16;
    st=MStrPrint("$$LK,\"BOX/ONE.TXT,0088\",A=\"FL:%c:/BOX/ONE.TXT,88\"$$",letter);
    if (ListingRow(4,4,st,"PutFileLink")) bits|=32;
    Free(st);
    st=MStrPrint("$$LK,\"BOX/ONE.TXT\",A=\"PI:%c:/BOX/ONE.TXT\"$$",letter);
    if (ListingRow(5,2,st,"PutFileLink")) bits|=64;
    Free(st);
    st=MStrPrint("$$MA,T=\"BOX\",LM=\"Cd(\\\"%c:/BOX\\\");Dir;\n\"$$",letter);
    if (ListingRow(6,2,st,"PutDirLink")) bits|=128;
    if (ListingRow(15,2,st,"PutDirLink",TRUE)) bits|=512;
    Free(st);
    st=MStrPrint("$$LK,\"ONE.TXT\",A=\"FI:%c:/BOX/ONE.TXT\"$$",letter);
    if (ListingRow(10,2,st,"PutFileLink",TRUE)) bits|=256;
    Free(st);
  }
  s="$$MA,T=\"Directory\",LM=\"PopUpCd;Dir;\n\"$$ of %c:/%s\n";
  st=MStrPrint(s,letter,"BOX");
  if (ListingRow(7,1,st)) bits|=1024;
  Free(st);
  st=MStrPrint(s,letter,"");
  if (ListingRow(12,1,st)) bits|=2048;
  Free(st);
  if (ListingRow(8,2,"DATE_ TIME_ SIZE\n")) bits|=4096;
  if (ListingRow(13,4,"__DATE__ __TIME__ SIZE  BLK\n")) bits|=8192;
  if (ListingRow(9,6) && StrMatch(" 0003 ",listing_text[9])) bits|=16384;
  if (ListingRow(14,6) && StrLen(listing_text[14])==28) bits|=32768;
  if (ListingRow(11,-1) && ListingRow(16,-1)) bits|=65536;
  if (ListingRow(17,0,"No matching entries\n")) bits|=131072;
  st=MStrPrint("Make Directory:%s\n",dir);
  if (ListingRow(18,1,st,"DirMk")) bits|=262144;
  Free(st);
  return bits;
}

U0 DirectoryListing()
{
  I64 a=0,b=0,c=0,d=0,letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U8 *saved=DirCur,*ram,*buf=CAlloc(BLK_SIZE);
  U0 (*fmt)(U8,Bool);
  fmt=&FAT32Fmt;
  StrCpy(buf,"ABC");
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter) && Fs->cur_dv->bd==bd) {
    if (DirMk("BOX") && FileWrite("BOX/ONE.TXT",buf,3)) {
      a=ListingCases(letter,FALSE);
      b=ListingCases(letter,TRUE);
    }
    (*fmt)(letter,TRUE);
    if (Fs->cur_dv->fs_type==FSt_FAT32 &&
        DirMk("BOX") && FileWrite("BOX/ONE.TXT",buf,3)) {
      c=ListingCases(letter,FALSE);
      d=ListingCases(letter,TRUE);
    }
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(buf);
  Free(saved);
  "Directory listing %X %X %X %X DONE\n",a,b,c,d;
}

DirectoryListing;
