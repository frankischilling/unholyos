U0 DocFindProbe()
{
  CDoc *doc=DocNew;
  I64 count,close;
  U8 *line;

  DocPrint(doc,"red RED redder\nred red\n");
  DocTop(doc);
  DocRecalc(doc);
  EdSelAll(doc,TRUE);
  count=EdReplace(doc,"red","blue",TRUE,FALSE,TRUE);
  line=DocScanLine(doc,doc->head.next);
  "DFR %d %s\n",count,line;
  Free(line);

  DocRst(doc,TRUE);
  DocPrint(doc,"hello red red");
  DocTop(doc);
  DocRecalc(doc);
  DocFind(doc,I64_MIN,"red",1);
  EdCursorRight(doc);
  count=EdReplace(doc,"red","blue",FALSE);
  line=DocScanLine(doc,doc->head.next);
  "DFS %d %s\n",count,line;
  Free(line);

  DocRst(doc,TRUE);
  DocPrint(doc,"a[{x}]z");
  DocTop(doc);
  DocRecalc(doc);
  EdCursorRight(doc);
  EdFindPaired(doc,'[',']',TRUE);
  close=EdCurU8(doc);
  EdFindPaired(doc,']','[',FALSE);
  "DFB %d %d\n",close,EdCurU8(doc);
  DocDel(doc);
}
DocFindProbe;
