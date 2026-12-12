U0 CvtRuntimeProbe()
{
  U8 *buf=CAlloc(512),*expected=CAlloc(512),*out;
  I64 n,res=0;
  // V1: a 32-byte header, then four payload bytes.
  buf(U32 *)[0]=36;
  buf(U32 *)[1]=4;
  buf(U32 *)[2]=0;
  MemCpy(buf+32,"AbC!",4);
  expected(U64 *)[0]=21;
  expected(U64 *)[1]=4;
  expected[16]=1;
  MemCpy(expected+17,"AbC!",4);
  if (FileWriteRaw("B:/OLD1.BIN",buf,36)) res|=1;
  CvtCmp1("B:/OLD1.BIN","B:/NEW1.BIN");
  out=FileReadRaw("B:/NEW1.BIN",&n);
  if (out && n==21) res|=2;
  if (out && n==21 && !MemCmp(out,expected,21)) res|=4;
  "V1 %d %X\n",n,res;
  Free(out);
  // V2: the current 17-byte header, three obsolete bytes, then payload.
  MemSet(buf,0,512);
  buf(U64 *)[0]=24;
  buf(U64 *)[1]=4;
  MemCpy(buf+17,"XYZAbC!",7);
  if (FileWriteRaw("B:/OLD2.BIN",buf,24)) res|=8;
  CvtCmp2("B:/OLD2.BIN","B:/NEW2.BIN");
  out=FileReadRaw("B:/NEW2.BIN",&n);
  if (out && n==21) res|=16;
  if (out && n==21 && !MemCmp(out,expected,21)) res|=32;
  Free(out);Free(expected);Free(buf);
  "        CVTRUNTIME %X DONE\n",res;
}
CvtRuntimeProbe;
