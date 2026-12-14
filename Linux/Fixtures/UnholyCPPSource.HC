// Run on a fresh DVD boot. Give a scratch RAM drive the C: letter.
U0 SourceFile(U8 *name,I64 lines)
{
  U8 *text="a\nb\nc\nd\ne\nf\ng\n";
  FileWrite(name,text,2*(lines-1));
}

U0 SourceReport()
{
  CBlkDev *ram;
  CDrv *old=blkdev.let_to_drv['C'-'A'];
  CDirEntry *tree,*d;
  I64 bits=0,total,flat,masked,files=0;
  if (Let2Drv('C',FALSE) || Let2Drv('A',FALSE))
    return;
  ram=BlkDevNextFreeSlot('A',BDT_RAM);
  ram->max_blk=2047;
  BlkDevAdd(ram,,FALSE,TRUE);
  if (!DrvMap('C',Let2Drv('A')))
    return;
  DirMk("C:/Home");
  DirMk("C:/Home/Sub");
  SourceFile("C:/Home/A.HC",2);
  SourceFile("C:/Home/B.HH",3);
  SourceFile("C:/Home/C.UCPP",4);
  SourceFile("C:/Home/D.UHPP",5);
  SourceFile("C:/Home/E.UCPP.Z",6);
  SourceFile("C:/Home/F.UHPP.Z",7);
  SourceFile("C:/Home/Sub/G.UCPP",8);
  SourceFile("C:/Home/Skip.TXT",9);
  SourceFile("C:/Home/Skip.UCPP.BAK",9);
  SourceFile("C:/Home/Skip.cpp",9);
  if (FilesFindMatch("A.HC.Z",FILEMASK_SRC) &&
      FilesFindMatch("A.HH",FILEMASK_SRC) &&
      FilesFindMatch("A.IN",FILEMASK_SRC) &&
      FilesFindMatch("A.PRJ",FILEMASK_SRC) &&
      FilesFindMatch("C.UCPP",FILEMASK_SRC) &&
      FilesFindMatch("D.UHPP",FILEMASK_SRC) &&
      FilesFindMatch("E.UCPP.Z",FILEMASK_SRC) &&
      FilesFindMatch("F.UHPP.Z",FILEMASK_SRC) &&
      FilesFindMatch("F.UHPP.Z",FILEMASK_TXT) &&
      !FilesFindMatch("Skip.UCPP.BAK",FILEMASK_SRC) &&
      !FilesFindMatch("C.UCPP",FILEMASK_JIT) &&
      !FilesFindMatch("D.UHPP",FILEMASK_AOT))
    bits|=1;
  tree=FilesFind("C:/Home/*",FUF_JUST_SRC|FUF_RECURSE|FUF_JUST_FILES|FUF_FLATTEN_TREE);
  if (LineRep1(tree)==35)
    bits|=2;
  for (d=tree;d;d=d->next) {
    "%s %d\n",d->name,d->user_data;
    if (d->user_data==d->name[0]-'A'+2)
      files++;
    if ((d->name[0]=='E' || d->name[0]=='F') && d->attr & RS_ATTR_COMPRESSED)
      bits|=1<<(d->name[0]-'E'+2);
  }
  DirTreeDel(tree);
  total=LineRep("C:/Home/*");
  flat=LineRep("C:/Home/*","-r");
  masked=LineRep("C:/Home/?.U*;!*.UHPP*");
  DrvMap('A',Let2Drv('C'));
  blkdev.let_to_drv['C'-'A']=old;
  "Source counts %X %d %d %d %d\n",bits,files,total,flat,masked;
}

SourceReport;
