// Compiler/BackA.HC::ICDivEqu, Terry A. Davis, TempleOS
// c26482bb6ad3f80106d28504ec5db3c6a360732c
_intern 0x6F I64i DivAcc();

I64i DivStore(I64i reg RDI *p,I64i reg RSI n)
{
  return *p/=n;
}

U64i DivStoreU(U64i noreg *p,U64i reg R12 n)
{
  return *p/=n;
}

I64i ModStore(I64i reg RSI *p,I64i reg RDI n)
{
  return *p%=n;
}

I64i ModDiscard(I64i reg RDI *p,I64i reg RSI n)
{
  *p%=n;
  return DivAcc;
}

I64i ModFrame(I64i noreg n)
{
  n%=7;
  return DivAcc;
}

I64i ModRegister(I64i reg RSI n)
{
  n%=7;
  return DivAcc;
}

I64i DivBy(I64i n)
{
  return n;
}

I64i DivIndexed(I64i reg RDI *p,I64i reg RSI i)
{
  return p[i]/=DivBy(7);
}

I64i ModPost(I64i reg RSI *p)
{
  I64i res=*p++%=DivBy(7);
  return res+*p;
}

I64i DivIncoming(I64i reg RDI *p)
{
  asm { MOV EAX,7 }
  return *p/=DivAcc;
}

I64i ShiftCount(I64i reg R12 n)
{
  asm { MOV ECX,41 }
  n<<=1;
  asm { MOV RAX,RCX }
  return DivAcc+n;
}

I64i ShiftFrame(I64i noreg n)
{
  asm { MOV ECX,35 }
  n/=4;
  asm { MOV RAX,RCX }
  return DivAcc+n;
}

U64i ShiftHigh(U64i reg R11 *p,I64i reg RSI n)
{
  return *p>>=n;
}

I64i ShiftPower(I64i reg RDI *p)
{
  asm { MOV ECX,37 }
  *p*=8;
  asm { MOV RAX,RCX }
  return DivAcc;
}

I64i ShiftDiscard(I64i reg RSI n,I64i reg RDI count)
{
  asm { MOV EAX,67 }
  n>>=count;
  return DivAcc+n;
}

public I64i DivStoreCheck()
{
  I64i noreg v[2];
  U64i noreg u;
  I64i q,r,res=0;
  v[0]=-53;
  q=DivStore(v,7);
  asm { MOV RAX,RDX }
  r=DivAcc;
  if (q==-7 && v[0]==q && r==-4) res|=1;
  u=-1;
  q=DivStoreU(&u,10);
  asm { MOV RAX,RDX }
  r=DivAcc;
  if (q==0x1999999999999999 && u==q && r==5) res|=2;
  v[0]=53;
  q=ModStore(v,-7);
  asm { MOV RAX,RDX }
  r=DivAcc;
  if (q==4 && v[0]==4 && r==4) res|=4;
  v[0]=-53;
  if (ModDiscard(v,7)==-7 && v[0]==-4) res|=8;
  if (ModFrame(53)==7) res|=16;
  if (ModRegister(-53)==-7) res|=32;
  v[1]=53;
  q=DivIndexed(v,1);
  asm { MOV RAX,RDX }
  r=DivAcc;
  if (q==7 && v[1]==7 && r==4) res|=64;
  v[0]=53;
  if (ModPost(v)==11 && v[0]==4 && v[1]==7) res|=128;
  v[0]=-53;
  if (DivIncoming(v)==-7 && v[0]==-7) res|=256;
  if (ShiftCount(5)==51) res|=512;
  if (ShiftFrame(-23)==29) res|=1024;
  u=0x8000000000000000;
  if (ShiftHigh(&u,63)==1 && u==1) res|=2048;
  v[0]=11;
  if (ShiftPower(v)==37 && v[0]==88) res|=4096;
  if (ShiftDiscard(-17,2)==62) res|=8192;
  return res;
}

#ifjit
U0 DivStoreProbe()
{
  I64 result=DivStoreCheck,loaded=0;
  U8 *source="::/DivideStoreProbe.HC",*module="B:/DivStore.BIN.Z";
  CHash *entry;
  if (!FileFind(source)) source="B:/DivideStoreProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("DivStoreCheck",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Divide stores %X %X DONE\n",result,loaded;
}
DivStoreProbe;
#endif
