Bool DocUtilsBytes(U8 *name,U8 *expected)
{
  I64 size;
  U8 *data=FileRead(name,&size);
  Bool okay=data && size==StrLen(expected) && !MemCmp(data,expected,size);
  Free(data);
  return okay;
}

Bool DocUtilsDate(U8 *name)
{
  CDirEntry de;
  Bool okay=FALSE;
  if (FileFind(name,&de)) {
    okay=de.datetime.date==0xB439 && de.datetime.time==0xA0000040;
    Free(de.full_name);
  }
  return okay;
}

Bool DocUtilsTree(U8 *name,Bool collapsed)
{
  CDoc *doc=DocRead(name);
  CDocEntry *e;
  Bool okay=DocTreeFind(doc,"Root",&e) &&
      !!(e->de_flags&DOCEF_CHECKED_COLLAPSED)==collapsed;
  DocDel(doc);
  return okay;
}

U0 DocUtilsProbe()
{
  I64 bits=0,size,stamp=0xB439A0000040;
  U8 cursor[4],*data,*plain="B:/DocUtils/Sub/Cursor.TXT.Z",
     *tree="B:/DocUtils/Sub/Tree.DD.Z",*links="B:/DocUtils/Sub/Links.DD",
     *risk="B:/DocUtils/Risk.DD";
  U8 *text="$$FG,RED$$$$FG,RED$$hello\n"
     "$$LK,\"B:/DocUtils/Sub/Target.HC.Z\",A=\"FI:B:/DocUtils/Sub/Target.HC.Z\"$$\n";
  U8 *missing="$$LK,\"Missing.HC.Z\",A=\"FI:B:/DocUtils/Missing.HC.Z\"$$\n";
  CDoc *doc;
  cursor[0]='A';
  cursor[1]=5;
  cursor[2]='B';
  cursor[3]='\n';
  if (DirMk("B:/DocUtils") && DirMk("B:/DocUtils/Sub") &&
      FileWrite(plain,cursor,4,stamp)) {
    CursorRem("B:/DocUtils/*.TXT*");
    if (DocUtilsBytes(plain,"AB\n"))
      bits|=1;
    if (DocUtilsDate(plain))
      bits|=2;

    doc=DocNew;
    doc->flags|=DOCF_NO_CURSOR;
    DocTreeMake(doc,"Root");
    data=DocSave(doc,&size);
    FileWrite(tree,data,size,stamp);
    Free(data);
    DocDel(doc);
    Collapse("B:/DocUtils/*.DD*");
    if (DocUtilsTree(tree,TRUE))
      bits|=4;
    Collapse("B:/DocUtils/*.DD*",FALSE);
    if (DocUtilsTree(tree,FALSE) && DocUtilsDate(tree))
      bits|=8;

    if (FileWrite(links,text,StrLen(text)) &&
        FileWrite("B:/DocUtils/Sub/Target.HC.Z","1;\n",3)) {
      if (DocOpt(links)>=2)
        bits|=16;
      data=FileRead(links,&size);
      if (data && StrMatch("Target.HC",data) && !StrMatch("A=",data) &&
          !StrMatch("Target.HC.Z",data) && DocOpt(links)==0)
        bits|=32;
      Free(data);
    }
    if (FileWrite(risk,missing,StrLen(missing)) && DocOpt(risk)==0 &&
        DocOpt(risk,"+R")==2) {
      data=FileRead(risk,&size);
      if (data && !StrMatch(".Z",data))
        bits|=64;
      Free(data);
    }
  }
  "Doc utilities %X\n",bits;
}

DocUtilsProbe;
