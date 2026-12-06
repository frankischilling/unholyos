U0 DocLinkCallProbe()
{
  CDoc *doc=DocNew;
  U8 *address=MStrPrint("%d",doc),*filename=NULL,*needle=NULL;
  I64 line=2,checks=0;

  DocPrint(doc,"first\nsecond\nthird");
  if (DocFileEd(LK_DOC_LINE,address,NULL,&line,EDF_BAIL) && line==2 &&
      doc->cur_entry->y==1)
    checks|=1;
  if (EdLinkCvt("FL:::/Doc/Start.DD,3",&filename,&needle,&line,EDF_BAIL)==
      LK_FILE_LINE && filename && StrMatch("Start.DD",filename) && line==3)
    checks|=2;
  if (DOCET_UNDERLINE==ATTRF_UNDERLINE)
    checks|=4;

  Free(address);
  Free(filename);
  Free(needle);
  DocDel(doc);
  "Doc link calls %X DONE\n",checks;
}
DocLinkCallProbe;
