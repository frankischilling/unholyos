U0 EdLiteKey(I64 ch,I64 sc=0)
{
  PostMsg(Fs,MSG_KEY_DOWN,ch,sc);
}

Bool EdLiteBytes(U8 *filename,U8 *expected)
{
  U8 *data;
  I64 size,n=StrLen(expected);
  Bool equal;
  data=FileRead(filename,&size);
  equal=data && size==n+3 && !MemCmp(data,expected,n) &&
        !data[n] && data[n+1]==0xA7 && data[n+2]==0x2D;
  Free(data);
  return equal;
}

Bool EdLiteSourceLookup(U8 *filename)
{
  CHashFun *sym=HashFind("EdLiteKey",Fs->hash_table,HTT_FUN);
  U8 *link,*old_link;
  CDbgInfo *old_map;
  Bool by_name,by_addr;

  if (!sym)
    return FALSE;
  link=MStrPrint("FL:%s,2",filename);
  old_link=sym->src_link;
  old_map=sym->dbg_info;
  sym->src_link=link;
  sym->dbg_info=NULL;
  EdLiteKey('M');
  EdLiteKey(CH_ESC);
  by_name=Man("EdLiteKey",EDF_WAS_WRITE) &&
          EdLiteBytes(filename,"one\nMEFXtwothree\n");
  while (ScanKey) {}
  EdLiteKey('A');
  EdLiteKey(CH_ESC);
  by_addr=E(sym->exe_addr,,EDF_WAS_WRITE) &&
          EdLiteBytes(filename,"one\nAMEFXtwothree\n");
  while (ScanKey) {}
  sym->src_link=old_link;
  sym->dbg_info=old_map;
  Free(link);
  return by_name && by_addr;
}

U0 EdLiteProbe()
{
  U8 src[32],*filename="B:/EdLite.DD.Z",*initial="one\r\ntwo\nthree\n";
  I64 n=StrLen(initial),res=0,flags=GetRFlags;
  Bool raw=IsRaw,debug=IsDbgMode,single=IsSingleUser;

  MemCpy(src,initial,n+1);
  src[n+1]=0xA7;
  src[n+2]=0x2D;
  if (FileWrite(filename,src,n+3)) {
    EdLiteKey('X');
    EdLiteKey(0,SC_CURSOR_RIGHT);
    EdLiteKey(0,SC_CURSOR_RIGHT);
    EdLiteKey(0,SC_CURSOR_RIGHT);
    EdLiteKey(0,SC_DELETE);
    EdLiteKey(CH_ESC);
    if (EdLite(filename,2) && EdLiteBytes(filename,"one\nXtwothree\n"))
      res|=1;

    EdLiteKey('y');
    EdLiteKey(CH_SHIFT_ESC);
    if (!EdLite(filename,1,EDF_WAS_WRITE) &&
        EdLiteBytes(filename,"one\nXtwothree\n"))
      res|=2;

    FixSet(filename,2);
    Raw(ON);
    EdLiteKey('F');
    EdLiteKey(CH_ESC);
    if (Fix(EDF_WAS_WRITE) && EdLiteBytes(filename,"one\nFXtwothree\n"))
      res|=4;

    EdLiteKey('E');
    EdLiteKey(CH_ESC);
    if (Ed("FL:B:/EdLite.DD.Z,2",EDF_BAIL|EDF_WAS_WRITE) &&
        EdLiteBytes(filename,"one\nEFXtwothree\n"))
      res|=8;
    if (EdLiteSourceLookup(filename))
      res|=32;
    Raw(raw);
    if (IsRaw==raw && IsDbgMode==debug && IsSingleUser==single &&
        (GetRFlags&0x200)==(flags&0x200))
      res|=16;
  }
  "EdLite checks %X\n",res;
}

EdLiteProbe;
