#define MM_MODES 5
#define MM_SAMPLES 5
#define MM_CALLS 4096
I64 mm_times[MM_MODES*MM_SAMPLES];
U64 mm_results[MM_MODES+1];

I64 MMPos(U8 *base,U8 *p)
{
  if (p) return p-base;
  return -1;
}

U64 MMHash(U64 h,U8 *a,I64 n)
{
  I64 i;
  for (i=0;i<n;i++)
    h=(h^a[i])*1099511628211;
  return h;
}

U64 MMAlias()
{
  U8 a[64],*m,*s,*d,*p;
  U64 h=14695981039346656037;
  I64 i;
  for (i=0;i<10;i++) {
    MemSet(a,0xA5,sizeof(a));
    s=a+16; m=a+40; d=a;
    StrCpy(s,"abc/def,ghi");
    StrCpy(m,"/,/");
    switch (i) {
      case 0: m=NULL; break;
      case 1: *m=0; break;
      case 2: d=NULL; break;
      case 3: d=s; break;
      case 4: d=s-2; break;
      case 5: StrCpy(m,"/,z;d"); d=m; break;
      case 6: m=s+3; d=m; break;
      case 7: m=s; d=s; break;
      case 8: StrCpy(s,"ab\x80" "cd\xFF" "ef"); StrCpy(m,"\xFF\x80\xFF"); break;
      case 9: *s=0; break;
    }
    h=(h^MMPos(s,StrFirstOcc(s,m)))*1099511628211;
    h=(h^MMPos(s,StrLastOcc(s,m)))*1099511628211;
    p=StrFirstRem(s,m,d);
    h=(h^MMPos(a,p))*1099511628211;
    h=MMHash(h,a,sizeof(a));
  }
  return h;
}

U64 MMRun(I64 mode,I64 *elapsed)
{
  U8 a[256],b[256],c[256],marks[16],*m;
  I64 i,j;
  U64 h=0;
  F64 start;
  for (j=0;j<255;j++) a[j]='a'+j%20;
  a[255]=0;
  m=marks;
  switch (mode) {
    case 0: StrCpy(m,"/"); a[239]='/'; break;
    case 1: StrCpy(m,"/,;:"); a[211]=';'; a[249]='/'; break;
    case 2: StrCpy(m,"////,,,,;;;;"); a[223]='/'; a[250]=','; break;
    case 3: StrCpy(m,"\x80\xFF\x80"); a[231]=0x80; a[251]=0xFF; break;
    case 4: StrCpy(m,"/,;:!?"); break;
  }
  start=tS;
  for (i=0;i<MM_CALLS;i++) {
    StrCpy(b,a);
    h+=MMPos(b,StrFirstOcc(b,m));
    h+=MMPos(b,StrLastOcc(b,m));
    StrFirstRem(b,m,c);
    h+=StrLen(b)+StrLen(c)+*b+*c;
  }
  *elapsed=ToI64((tS-start)*1000000);
  return h;
}

U0 MMTest()
{
  I64 mode,sample,unused;
  mm_results[MM_MODES]=MMAlias;
  for (mode=0;mode<MM_MODES;mode++)
    mm_results[mode]=MMRun(mode,&unused);
  for (sample=0;sample<MM_SAMPLES;sample++)
    for (mode=0;mode<MM_MODES;mode++)
      if (MMRun(mode,&mm_times[mode*MM_SAMPLES+sample])!=mm_results[mode])
        mm_results[mode]=0;
  "MMRESULT %X %X %X\n",mm_results,mm_times,&mm_results[MM_MODES];
}

MMTest;
