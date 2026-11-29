U0 StrPrintFlagsProbe()
{
  U8 buf[64],lst[129],*res;
  I64 i;
  for (i=0;i<64;i++) {
    lst[i*2]='A'+i%26;
    lst[i*2+1]=0;
  }
  lst[128]=0;
  StrCpy(buf,"stale");
  res=StrPrintFlags(buf,lst,0);
  "SF empty %d %d\n",res==buf,*buf;
  res=StrPrintFlags(buf,lst,1|1<<7|1<<63);
  "SF set %d %s\n",res==buf,buf;
  "SF DONE\n";
}
StrPrintFlagsProbe;
