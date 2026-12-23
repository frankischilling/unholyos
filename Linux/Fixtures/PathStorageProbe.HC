// Terry A. Davis, TempleOS Kernel/BlkDev/DskStrA.HC.
// Compare the usable allocation with the request made by the reference.
Bool PSCheck(U8 *path,U8 *expected,I64 bytes)
{
  U8 *p=MAlloc(bytes);
  Bool ok=path && !StrCmp(path,expected) && MSize(path)==MSize(p);
  Free(p);
  Free(path);
  return ok;
}

Bool PSDir(U8 *input,U8 *expected)
{
  return PSCheck(DirNameAbs(input),expected,StrLen(expected)+1);
}

Bool PSFile(U8 *input,U8 *expected,I64 extra=0)
{
  return PSCheck(FileNameAbs(input),expected,StrLen(expected)+1+extra);
}

I64 PSHash(I64 hash,U8 *path)
{
  U8 *p=path;
  hash=hash*257+MSize(path);
  while (*p) hash=hash*257+*p++;
  Free(path);
  return hash;
}

// Exercise all triples of path components, including empty segments,
// embedded spaces and format directives with no arguments.
I64 PSMatrix()
{
  U8 *part[10],line[STR_LEN];
  I64 a,b,c,hash=0;
  part[0]="one"; part[1]="."; part[2]=".."; part[3]="~"; part[4]="";
  part[5]="A%%B"; part[6]="%Y"; part[7]="end  "; part[8]="\x01 "; part[9]="a b";
  for (a=0;a<10;a++)
    for (b=0;b<10;b++)
      for (c=0;c<10;c++) {
        StrPrint(line,"X:/%s/%s/%s",part[a],part[b],part[c]);
        hash=PSHash(hash,DirNameAbs(line));
        hash=PSHash(hash,FileNameAbs(line));
      }
  return hash;
}

U0 PathStorageProbe()
{
  I64 i,bits=0,hash;
  U8 input[512],expected[512],*home=blkdev.home_dir;
  blkdev.home_dir="B:/Home";
  if (PSDir("X:/A/./../B","X:/B")) bits|=1;
  if (PSDir("X:/one/two/~/./../here","B:/here")) bits|=2;
  if (PSDir("X:/One//Two///End/..","X:/")) bits|=4;
  if (PSDir(" X:/A%%B/./%%/../C ","X:/A%B/C")) bits|=8;
  if (PSFile("X:/alpha.TXT","X:/alpha.TXT",1)) bits|=16;
  if (PSFile("~/Tmp.DD.Z","B:/Home/Tmp.DD.Z")) bits|=32;
  if (PSFile("X:/A/B   /File.TXT","X:/A/B/File.TXT")) bits|=64;
  if (PSFile("X:/A/a%%%%%%%%%%%%%%","X:/A/a%%%%%%%",7)) bits|=128;
  if (PSFile("X:/A//B//.","X:/B/.")) bits|=256;
  if (PSFile("~:name","B:/name",1)) bits|=512;
  for (i=0;i<80;i++) {
    StrCpy(input,"X:/");
    MemSet(input+3,'k',i);
    input[3+i]=0;
    if (!PSFile(input,input,1)) break;
  }
  if (i==80) bits|=1024;
  StrCpy(input,"X:/");
  for (i=0;i<45;i++) StrCpy(input+3+8*i,"abc/def/");
  StrCpy(expected,input);
  StrCpy(input+363,"../final.HC");
  StrCpy(expected+359,"final.HC");
  if (PSFile(input,expected)) bits|=2048;
  hash=PSMatrix;
  blkdev.home_dir=home;
  "Path storage %X %X DONE\n",bits,hash;
}
PathStorageProbe;
