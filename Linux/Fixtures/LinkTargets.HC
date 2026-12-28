// Exercise Terry A. Davis's sixteen editor link types in Adam/DolDoc/DocLink.HC.
I64 TargetBody(I64 n)
{
  return n*3+7;
}

Bool TargetEqual(U8 *a,U8 *b)
{
  if (!a || !b)
    return a==b;
  return !StrCmp(a,b);
}

Bool TargetPath(U8 *link,I64 kind,U8 *file,U8 *needle=NULL,I64 num=1)
{
  U8 *src=StrNew(link),*name,*text,*path,*expected=NULL;
  I64 i,n,type;
  Bool ok=TRUE;
  for (i=0;i<2;i++) {
    if (i) {
      src[0]|=0x20;
      src[1]|=0x20;
    }
    type=EdLinkCvt(src,&name,&text,&n,EDF_BAIL);
    if (kind<=LK_PLAIN_LINE)
      expected=file;
    else if (kind==LK_BIBLE_FIND)
      expected=BIBLE_FILENAME;
    path=DocLinkFile(src);
    if (type!=kind || n!=num || !TargetEqual(name,file) ||
        !TargetEqual(text,needle) || !TargetEqual(path,expected))
      ok=FALSE;
    Free(name);
    Free(text);
    Free(path);
  }
  Free(src);
  return ok;
}

I64 TargetLinks()
{
  U8 *file="B:/Targets.DD",*bible=FileNameAbs(BIBLE_FILENAME,FUF_Z_OR_NOT_Z);
  U8 *link,*addr,*save,*body="First Needle\nSecond needle\n"
          "$$AN,\"Anchor\",A=\"Marker\"$$Third\n";
  I64 bits=0,n=Str2I64(DefineSub(DefineMatch("Genesis","ST_BIBLE_BOOKS",
                              LMF_IGNORE_CASE),"ST_BIBLE_BOOK_LINES"));
  CHashFun *fun=HashFind("TargetBody",Fs->hash_table,HTT_FUN);
  CDbgInfo *map=fun->dbg_info;
  CDoc *doc=DocNew;
  CBlkDev *bd;

  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (FileWrite(file,body,StrLen(body))) {
    save=fun->src_link;
    fun->src_link="FL:B:/Targets.DD,2";
    fun->dbg_info=NULL;
    if (TargetPath("FI:B:/Targets.DD",LK_FILE,file) && Ed(file,EDF_BAIL))
      bits|=1;
    if (TargetPath("FA:B:/Targets.DD,Marker",LK_FILE_ANCHOR,file,"Marker") &&
        Ed("fA:B:/Targets.DD,Marker",EDF_BAIL) &&
        !Ed("FA:B:/Targets.DD,marker",EDF_BAIL))
      bits|=2;
    if (TargetPath("FF:B:/Targets.DD,needle:2",LK_FILE_FIND,file,"needle",2) &&
        Ed("Ff:B:/Targets.DD,needle:2",EDF_BAIL) &&
        !Ed("ff:B:/Targets.DD,needle:3",EDF_BAIL))
      bits|=4;
    if (TargetPath("FL:B:/Targets.DD,2",LK_FILE_LINE,file,,2) &&
        Ed("fl:B:/Targets.DD,2",EDF_BAIL) &&
        !Ed("FL:B:/Targets.DD,27",EDF_BAIL) &&
        DocLinkChk(doc,"FL:B:/Targets.DD,27"))
      bits|=8;
    if (TargetPath("MN:TargetBody",LK_FILE_LINE,file,,2) &&
        Ed("mN:TargetBody",EDF_BAIL))
      bits|=16;
    if (TargetPath("PI:B:/Targets.DD",LK_PLAIN,file) &&
        !Ed("Pi:B:/Targets.DD",EDF_BAIL|EDF_WAS_WRITE))
      bits|=32;
    if (TargetPath("PF:B:/Targets.DD,needle:2",LK_PLAIN_FIND,file,"needle",2) &&
        Ed("pf:B:/Targets.DD,Marker",EDF_BAIL))
      bits|=64;
    if (TargetPath("PL:B:/Targets.DD,2",LK_PLAIN_LINE,file,,2) &&
        Ed("pl:B:/Targets.DD,2",EDF_BAIL))
      bits|=128;
    if (TargetPath("AD:&TargetBody,1",LK_FILE_LINE,file,,2) &&
        Ed("ad:&TargetBody",EDF_BAIL))
      bits|=2048;
    fun->src_link=save;
    fun->dbg_info=map;
    Del(file,,,FALSE);
  }
  if (TargetPath("BF:Genesis,1:1-3",LK_BIBLE_FIND,bible,"1:1",n) &&
      EdLinkCvt("BF:MissingBook,1:1")==-1)
    bits|=256;
  if (TargetPath("DN:Albatross,3",LK_DEF,"Albatross",,3) &&
      TargetPath("DN:Albatross",LK_DEF,"Albatross",,-1))
    bits|=512;
  if (TargetPath("HI:Help System",LK_HELP_INDEX,"Help System"))
    bits|=1024;
  DocPrint(doc,"%s",body);
  addr=MStrPrint("%d",doc);
  link=MStrPrint("AI:%s",addr);
  if (TargetPath(link,LK_DOC,addr) && Ed(link,EDF_BAIL))
    bits|=4096;
  Free(link);
  link=MStrPrint("AA:%s,Marker",addr);
  if (TargetPath(link,LK_DOC_ANCHOR,addr,"Marker") &&
      Ed(link,EDF_BAIL) && doc->cur_entry->y==2)
    bits|=8192;
  Free(link);
  link=MStrPrint("AF:%s,needle:2",addr);
  if (TargetPath(link,LK_DOC_FIND,addr,"needle",2) &&
      Ed(link,EDF_BAIL) && doc->cur_entry->y==1)
    bits|=16384;
  Free(link);
  link=MStrPrint("AL:%s,1",addr);
  if (TargetPath(link,LK_DOC_LINE,addr) && Ed(link,EDF_BAIL) &&
      !doc->cur_entry->y)
    bits|=32768;
  Free(link);
  Free(addr);
  Free(bible);
  DocDel(doc);
  return bits;
}
"Link targets %X DONE\n",TargetLinks;
