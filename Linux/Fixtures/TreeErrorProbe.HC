Bool TreeErrorBytes(U8 *name,U8 *expected,I64 n)
{
  I64 size;
  U8 *buf=FileRead(name,&size);
  Bool res=buf && size==n && !MemCmp(buf,expected,n);
  Free(buf);
  return res;
}

U0 TreeErrorProbe()
{
  I64 bits=0,count;
  U8 *saved=DirCur,*cwd,*buf=CAlloc(BLK_SIZE);
  StrCpy(buf,"tree");
  if (DirMk("B:/TreeErrSrc") && DirMk("B:/TreeErrSrc/Sub") &&
      DirMk("B:/TreeErrDst") &&
      FileWrite("B:/TreeErrSrc/A.TXT",buf,4) &&
      FileWrite("B:/TreeErrSrc/B.BIN",buf,4) &&
      FileWrite("B:/TreeErrSrc/Sub/C.TXT",buf,4)) {
    bits|=1;
    count=CopyTree("B:/TreeErrSrc","B:/TreeErrDst/*.TXT");
    "Tree destination count %d\n",count;
    if (count==5 && TreeErrorBytes("B:/TreeErrDst/A.TXT",buf,4) &&
        TreeErrorBytes("B:/TreeErrDst/B.BIN",buf,4) &&
        TreeErrorBytes("B:/TreeErrDst/Sub/C.TXT",buf,4))
      bits|=2;
    if (Cd("B:/TreeErrSrc/Sub") && DelTree("B:/TreeErrSrc/Sub")==1) {
      cwd=DirCur;
      if (!StrCmp(cwd,"B:/TreeErrSrc") && !IsDir("B:/TreeErrSrc/Sub"))
        bits|=4;
      Free(cwd);
    }
  }
  if (DirMk("B:/TreeErrCache") &&
      FileWrite("B:/TreeErrCache/Keep.DD",buf,4,0,RS_ATTR_RESIDENT) &&
      TreeErrorBytes("B:/TreeErrCache/Keep.DD",buf,4) &&
      DelTree("B:/TreeErrCache")==1 && !IsDir("B:/TreeErrCache") &&
      TreeErrorBytes("B:/TreeErrCache/Keep.DD",buf,4))
    bits|=8;
  Cd(saved);
  Free(saved);
  Free(buf);
  "Tree errors %X DONE\n",bits;
}

TreeErrorProbe;
