Bool StrUtilsBytes(U8 *name,U8 *expected)
{
  I64 size;
  U8 *data=FileRead(name,&size);
  Bool okay=data && size==StrLen(expected) && !MemCmp(data,expected,size);
  Free(data);
  return okay;
}

U0 StrUtilsProbe()
{
  I64 bits=0;
  U8 *in="B:/StrUtils/In.TXT",*out="B:/StrUtils/Out.TXT.Z",
     *sub="B:/StrUtils/Sub/Text.TXT.Z",*wide="B:/StrUtils/Wide.HC";
  U8 *plain="c\n\nb\na\nb\n";
  U8 *groups="c\n3\na\n1\nb\n2\nz\n";
  U8 *words="One,two 3 three\n";
  U8 *indent="        AlPhA  \n",*a,*b;
  if (DirMk("B:/StrUtils") && DirMk("B:/StrUtils/Sub") &&
      FileWrite(in,plain,StrLen(plain))) {
    if (Sort(in,out,,TRUE)==3 && StrUtilsBytes(out,"a\nb\nc\n") &&
        StrUtilsBytes(in,plain))
      bits|=1;
    if (FileWrite(in,groups,StrLen(groups)) && Sort(in,,2)==4 &&
        StrUtilsBytes(in,"a\n1\nb\n2\nc\n3\nz\n"))
      bits|=2;
    if (FileWrite(in,words,StrLen(words)) && Words(in)==3 &&
        Words(in,char_bmp_alpha_numeric)==4)
      bits|=4;
    if (FileWrite(wide,"123456789\nx\n",12) && LongLines(wide,5)==1 &&
        LongLines(wide,80)==0)
      bits|=8;
    if (FileWrite(in,indent,StrLen(indent)) && FileWrite(sub,indent,StrLen(indent))) {
      S2T("B:/StrUtils/*.TXT*");
      if (StrUtilsBytes(in,"\tAlPhA\n") && StrUtilsBytes(sub,indent))
        bits|=16;
      SU("B:/StrUtils/*.TXT*",SUF_TO_UPPER|SUF_REM_TRAILING,"+r");
      if (StrUtilsBytes(sub,"        ALPHA\n"))
        bits|=32;
    }
  }
  a=MStrUtil("\tfoo",SUF_SCALE_INDENT,2.0);
  b=MStrUtil(" abc",SUF_SCALE_INDENT,-1.0);
  if (!StrCmp(a,"\t\tfoo") && !StrCmp(b,"       abc"))
    bits|=64;
  Free(a);
  Free(b);
  "String utilities %X\n",bits;
}

StrUtilsProbe;
