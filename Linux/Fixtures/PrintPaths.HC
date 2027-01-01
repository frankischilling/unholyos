// Check Terry A. Davis's Kernel/StrPrint.HC with caller-owned buffers.
// StrPrintJoin advances one byte at a time. A missing argument
// leaves the preceding bytes in place without adding the final NUL.
I64 PrintPathCases()
{
  I64 bits=0,args[2];
  U8 buf[STR_LEN],*p;
  args[0]=1;
  args[1]='j';
  StrCpy(buf,"A:/");
  if (CatPrint(buf,"Name")==buf && !StrCmp(buf,"A:/Name") &&
      CatPrint(buf,"")==buf && !StrCmp(buf,"A:/Name")) bits|=1;
  if (StrPrint(buf,"")==buf && !*buf) bits|=2;
  StrCpy(buf,"left%%right");
  if (StrPrintJoin(buf,buf,0,NULL)==buf && !StrCmp(buf,"left%right")) bits|=4;
  StrCpy(buf,"!Path/Entry");
  if (StrPrint(buf,buf+1)==buf && !StrCmp(buf,"Path/Entry")) bits|=8;
  if (StrPrint(buf,"path %h1h2c",'a')==buf && !StrCmp(buf,"path aaaaaaaaaaaa")) bits|=16;
  if (StrPrint(buf,"%h2hc",'a')==buf && !StrCmp(buf,"aa")) bits|=32;
  if (StrPrintJoin(buf,"dir/%h*h2C",2,args)==buf &&
      !StrCmp(buf,"dir/JJJJJJJJJJJJ")) bits|=64;
  if (StrPrint(buf,"%h-1h2c",'a')==buf && !StrCmp(buf,"aaaaaaaa")) bits|=128;
  if (StrPrint(buf,"[%18446744073709551619s]","x")==buf &&
      !StrCmp(buf,"[  x]")) bits|=256;
  if (StrPrint(buf,"[%h18446744073709551618c]",'x')==buf &&
      !StrCmp(buf,"[xx]")) bits|=512;
  p=MStrPrint("A/%h1h2c",'x');
  if (!StrCmp(p,"A/xxxxxxxxxxxx")) bits|=1024;
  Free(p);
  MemSet(buf,'?',STR_LEN);
  try {
    StrPrintJoin(buf,"C:/%s",0,NULL);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='StrPrint' && !MemCmp(buf,"C:/??",5)) bits|=2048;
  }
  MemSet(buf,'?',STR_LEN);
  try {
    StrPrintJoin(buf,"path/%*s",0,NULL);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='StrPrint' && !MemCmp(buf,"path/??",7)) bits|=4096;
  }
  StrCpy(buf,"abcd");
  if (StrPrint(buf+1,"%s",buf)==buf+1 && !StrCmp(buf,"aaaaa")) bits|=8192;
  if (StrPrint(buf,"[%s/%s:%04X]","Home",NULL,10)==buf &&
      !StrCmp(buf,"[Home/:000A]")) bits|=16384;
  args[0]="Home";
  MemSet(buf,'?',STR_LEN);
  try {
    StrPrintJoin(buf,"T:/%s/%s",1,args);
  } catch {
    Fs->catch_except=TRUE;
    if (Fs->except_ch=='StrPrint' && !MemCmp(buf,"T:/Home/??",10)) bits|=32768;
  }
  return bits;
}

"Print paths %X DONE\n",PrintPathCases;
