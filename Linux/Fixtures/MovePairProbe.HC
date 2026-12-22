// Adjacent MOVs from Terry A. Davis's Compiler/BackLib.HC, ICMov.
// TempleOS c26482bb6ad3f80106d28504ec5db3c6a360732c
I64i MpDisp(I64i reg RSI *p)
{
  p[1]*=5;
  p[1]>>=3;
  return p[1];
}

I64i MpSib(I64i reg RSI *p,I64i reg R10 i)
{
  p[i]*=3;
  p[i]>>=2;
  return p[i];
}

I64i MpSkip(I64i reg RSI *p,I64i reg RDI skip)
{
  if (skip) goto shift;
  p[1]*=5;
shift:
  p[1]>>=3;
  return p[1];
}

I64i MpByte(I8i reg RSI *p)
{
  p[1]*=5;
  p[1]>>=3;
  return p[1];
}

I64i MpNext(I64i reg RSI *p)
{
  p[1]*=5;
  p[2]>>=3;
  return p[2];
}

I64i MpHigh(I64i reg R10 *p)
{
  p[-1]*=5;
  p[-1]>>=3;
  return p[-1];
}

I64i MpFar(I64i reg RSI *p)
{
  p[20]*=5;
  p[20]>>=3;
  return p[20];
}

I64i MpOther(I64i reg RSI *p,I64i reg R14 *q)
{
  p[1]*=5;
  q[1]>>=3;
  return q[1];
}

I64i MpRem(I64i reg RSI *p)
{
  p[1]%=7;
  p[1]>>=1;
  return p[1];
}

I64i MpClobber(I64i reg RSI *p)
{
  p[1]*=5;
  asm { MOV EAX,128 }
  p[1]>>=3;
  return p[1];
}

I64i MpReg(I64i reg R10 x,I64i reg RSI y)
{
  x=y;
  y=x;
  asm { MOV EAX,71 }
  return x+y;
}

I64i MpRegSkip(I64i reg R10 x,I64i reg RSI y,I64i reg RDI skip)
{
  if (skip) goto copy;
  x=y;
copy:
  y=x;
  return x+y;
}

// Look for the move and the following instruction in the function body.
I64i MpPair(U8i *code,U32i move,U32i next)
{
  I64i i;
  for (i=0;i<36;i++)
    if (*code(U32i *)==move) return *(code+4)(U32i *)==next;
    else code++;
  return 0;
}

public I64i MpCheck()
{
  I64i noreg a[21],res=0;
  I8i noreg b[2];
  a[1]=23;
  if (MpDisp(a)==14 && a[1]==14) res|=1;
  if (MpPair(&MpDisp,0x08468948,0x03F8C148)) res|=2;
  a[1]=23;
  if (MpSib(a,1)==17 && a[1]==17) res|=4;
  if (MpPair(&MpSib,0xD604894A,0xD6048B4A)) res|=8;
  a[1]=23;
  if (MpSkip(a,1)==2 && a[1]==2) res|=16;
  a[1]=23;
  if (MpSkip(a,0)==14 && a[1]==14) res|=32;
  if (MpPair(&MpSkip,0x08468948,0x08468B48)) res|=64;
  b[1]=50;
  if (MpByte(b)==-1 && b[1]==-1) res|=128;
  a[1]=23;
  a[2]=56;
  if (MpNext(a)==7 && a[1]==115 && a[2]==7) res|=256;
  a[1]=23;
  if (MpHigh(a+2)==14 && a[1]==14) res|=512;
  if (MpPair(&MpHigh,0xF8428949,0x03F8C148)) res|=1024;
  a[20]=23;
  if (MpFar(a)==14 && a[20]==14) res|=2048;
  a[1]=23;
  a[2]=56;
  if (MpOther(a,a+1)==7 && a[1]==115 && a[2]==7) res|=4096;
  a[1]=26;
  if (MpRem(a)==2 && a[1]==2) res|=8192;
  a[1]=23;
  if (MpClobber(a)==14 && a[1]==14) res|=16384;
  a[1]=-23;
  if (MpDisp(a)==-15 && a[1]==-15) res|=32768;
  if (MpReg(17,6)==12) res|=0x10000;
  if (MpPair(&MpReg,0xB8D68B4C,71)) res|=0x20000;
  if (MpRegSkip(17,6,0)==12) res|=0x40000;
  if (MpRegSkip(17,6,1)==34) res|=0x80000;
  return res;
}

#ifjit
U0 MpProbe()
{
  I64 result=MpCheck,loaded=0;
  U8 *source="::/MovePairProbe.HC",*module="B:/Mp.BIN.Z";
  CHash *entry;
  if (!FileFind(source)) source="B:/MovePairProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("MpCheck",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Move updates %X %X DONE\n",result,loaded;
}
MpProbe;
#endif
