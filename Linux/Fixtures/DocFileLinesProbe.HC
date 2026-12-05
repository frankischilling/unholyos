Bool DocFileLineMatches(U8 *filename,I64 line,U8 *expected,CTask *task=NULL)
{
  U8 *text=DocLineRead(filename,line,task);
  Bool matches;
  if (expected)
    matches=text && !StrCmp(text,expected);
  else
    matches=!text;
  Free(text);
  return matches;
}

U0 DocFileLinesProbe()
{
  CBlkDev *bd;
  CDoc *doc;
  CDocEntry *entry;
  CDC *dc;
  I64 checks=0,size,lines=0;
  U8 *filename="B:/DocFileLines.TXT",*gr_filename="B:/DocFileLines.GR",
      *before="alpha\nbeta\t9\n\nomega\n",
      *after="alpha\nrank: 42%\ninserted\nomega\n",*text;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (FileWrite(filename,before,StrLen(before)))
    checks|=1;
  if (DocFileLineMatches(filename,1,"alpha") &&
      DocFileLineMatches(filename,2,"beta\t9",Fs) &&
      DocFileLineMatches(filename,4,"omega"))
    checks|=2;
  if (DocFileLineMatches(filename,3,NULL) &&
      DocFileLineMatches(filename,99,NULL))
    checks|=4;
  if (!DocLineWrite(filename,2,"rank: 42%") &&
      DocFileLineMatches(filename,2,"rank: 42%"))
    checks|=8;
  if (!DocLineWrite(filename,3,"inserted") &&
      DocFileLineMatches(filename,3,"inserted"))
    checks|=16;
  DocLineWrite(filename,99,"outside");
  text=FileRead(filename,&size);
  if (text && size==StrLen(after) && !MemCmp(text,after,size))
    checks|=32;
  Free(text);

  dc=DCNew(8,4);
  DCFill(dc,RED);
  if (GRWrite(gr_filename,dc)>0) {
    doc=DocNew;
    if (DocType(doc,gr_filename,2) && !DocType(doc,"B:/DocFileLines.XYZ")) {
      entry=doc->head.next;
      if (entry->type_u8==DOCT_SPRITE && entry->bin_data &&
          entry->bin_data->size) {
        for (entry=entry->next;entry!=doc;entry=entry->next)
          if (entry->type_u8==DOCT_NEW_LINE)
            lines++;
        if (lines==2)
          checks|=64;
      }
    }
    DocDel(doc);
  }
  DCDel(dc);
  "Doc file lines %X DONE\n",checks;
}

DocFileLinesProbe;
