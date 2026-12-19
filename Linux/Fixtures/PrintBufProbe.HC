// Direct calls from Terry A. Davis's Kernel/StrPrint.HC and Compress.HC.
U0 PrintBufProbe()
{
  U0 (*put)(U8 **,U8,U8 **),(*out)(U8 *,U8 **,U8 **,I64,I64);
  U8 *(*quote)(U8 *,I64),*(*unquote)(U8 *,I64);
  I64 (*kind)(U8 *,I64);
  U8 *stk=GetRSP,*buf=MAlloc(8),*dst=buf,*a,*b;
  U8 src[9],mem[8],raw[4];
  I64 bits=0,n=MSize(buf);
  src[0]=36; src[1]=37; src[2]=10; src[3]=13; src[4]=9;
  src[5]=34; src[6]=92; src[7]=127; src[8]=0;
  raw[0]=1; raw[1]=0; raw[2]=127; raw[3]=128;
  put=&SPutChar;
  out=&OutStr;
  quote=&MPrintQ;
  unquote=&MPrintq;
  kind=&ArcDetermineCompressionType;
  MemSet(buf,0x55,n);
  dst+=n;
  (*put)(&dst,'A',&buf);
  if (dst==buf+n+1 && buf[0]==0x55 && buf[n-1]==0x55 &&
      buf[n]=='A' && MSize(buf)>n) bits|=1;
  Free(buf);
  dst=mem;
  (*out)("ab",NULL,&dst,4,0);
  (*out)("abcd",NULL,&dst,3,PRTF_LEFT_JUSTIFY|PRTF_TRUNCATE);
  (*put)(&dst,0,NULL);
  if (dst==mem+8 && !StrCmp(mem,"  ababc")) bits|=2;
  a=(*quote)(src,PRTF_DOLLAR|PRTF_SLASH);
  b=(*unquote)(a,PRTF_DOLLAR|PRTF_SLASH);
  if (a[0]==92 && a[1]=='d' && a[2]==37 && a[3]==37 &&
      !MemCmp(src,b,9)) bits|=4;
  Free(a);
  Free(b);
  a=(*unquote)("a\\0b\\x4AZ",0);
  if (a[0]=='a' && !a[1] && a[2]=='b' && a[3]=='J' &&
      a[4]=='Z' && !a[5]) bits|=8;
  Free(a);
  if ((*kind)(NULL,0)==CT_7_BIT && (*kind)(raw,3)==CT_7_BIT &&
      (*kind)(raw,4)==CT_8_BIT) bits|=16;
  dst=buf=NULL;
  (*out)("ab",&buf,&dst,5,PRTF_LEFT_JUSTIFY);
  (*put)(&dst,0,&buf);
  if (dst==buf+6 && !StrCmp(buf,"ab   ") && GetRSP==stk) bits|=32;
  Free(buf);
  buf=MAlloc(32);
  n=MSize(buf);
  dst=buf+n-13;
  MemSet(buf,0x55,n);
  a=buf;
  (*out)("abcdef",&buf,&dst,13,0);
  if (a==buf && dst==buf+n && dst[-14]==0x55 &&
      !MemCmp(dst-13,"       abcdef",13)) bits|=64;
  dst-=2;
  (*out)("abc",&buf,&dst,9,PRTF_LEFT_JUSTIFY);
  if (dst==buf+n+7 && MSize(buf)>n && !MemCmp(dst-9,"abc      ",9) &&
      dst[-10]=='d') bits|=128;
  Free(buf);
  StrCpy(mem,"abcdef");
  dst=mem+1;
  (*out)(mem,NULL,&dst,6,0);
  (*put)(&dst,0,NULL);
  if (dst==mem+8 && !StrCmp(mem,"aaaaaaa")) bits|=256;
  dst=buf=MAllocAligned(32,64,,3);
  (*out)(NULL,&buf,&dst,9,0);
  (*out)("abc",&buf,&dst,15,PRTF_LEFT_JUSTIFY);
  if (dst==buf+24 && !MemCmp(buf,"         abc            ",24) &&
      GetRSP==stk) bits|=512;
  Free(buf);
  "Print buffers %X DONE\n",bits;
}

PrintBufProbe;
