U0 DocSaveKeyProbe()
{
  U8 *source="\"DR relative link ran\\n\";\n";
  U8 *link="$$LK,\"DR linked entry\",A=\"FI:Entry.HC\"$$\n";

  DirMk("B:/DocRun/Moved");
  "DR link setup %d\n",
      FileWrite("B:/DocRun/Moved/Entry.HC",source,StrLen(source)) &&
      FileWrite("B:/DocRun/Links.DD",link,StrLen(link));
}

U0 DocSaveKeyReport()
{
  U8 *copy=FileRead("B:/DocRun/Moved/Links.DD"),
      *original=FileRead("B:/DocRun/Links.DD"),*cwd=DirCur;
  "DR saved %d original %d canceled %d cwd %s\n",
      copy && StrMatch("DR saved with Ctrl-S",copy)!=NULL,
      original && !StrMatch("DR saved with Ctrl-S",original),
      !FileFind("B:/DocRun/Cancel.DD"),cwd;
  Free(copy);
  Free(original);
  Free(cwd);
}

DocSaveKeyProbe;
