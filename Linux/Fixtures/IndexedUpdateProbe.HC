// Terry A. Davis's Compiler/BackA.HC and OptPass4.HC, TempleOS
// c26482bb6ad3f80106d28504ec5db3c6a360732c
_intern 0x6F I64i IxAcc();
I64i ix_calls,ix_slot;

I64i IxMulDisp(I64i reg RDI *p)
{
  asm { MOV EAX,71 }
  p[1]*=3;
  return IxAcc;
}

I64i IxMulIndex(I64i reg RDI *p,I64i reg RSI i)
{
  asm { MOV ECX,72 }
  p[i]*=257;
  asm { MOV RAX,RCX }
  return IxAcc;
}

I64i IxMulReg(I64i reg R11 *p,I64i reg R10 i,I64i reg RSI v)
{
  asm { MOV ECX,73 }
  p[i]*=v;
  asm { MOV RAX,RCX }
  return IxAcc;
}

I64i IxMulPtr(I64i reg RDI *p)
{
  asm { MOV EAX,74 }
  *p*=5;
  return IxAcc;
}

I64i IxMulByte(I8i reg RDI *p,I64i reg RSI i)
{
  asm { MOV EBX,75 }
  p[i]*=7;
  asm { MOV RAX,RBX }
  return IxAcc;
}

I64i IxMulHigh(U64i reg RDI *p,I64i reg RSI i)
{
  p[i]*=7;
  asm { MOV RAX,RDX }
  return IxAcc;
}

I64i IxDivDisp(I64i reg RDI *p)
{
  asm { MOV EBX,77 }
  p[1]/=7;
  asm { MOV RAX,RBX }
  return IxAcc;
}

I64i IxModIndex(I64i reg R11 *p,I64i reg R10 i,I64i noreg v)
{
  asm { MOV EBX,78 }
  p[i]%=v;
  asm { MOV RAX,RBX }
  return IxAcc;
}

I64i IxDivPtr(I64i reg RDI *p)
{
  *p/=7;
  asm { MOV RAX,RBX }
  return IxAcc==p;
}

I64i IxDivIndex(I64i reg RDI *p,I64i reg RSI i)
{
  p[i]/=p[0];
  asm { MOV RAX,RDX }
  return IxAcc;
}

I64i IxShiftDisp(I64i reg RDI *p)
{
  asm { MOV EDX,81 }
  p[1]<<=1;
  asm { MOV RAX,RDX }
  return IxAcc;
}

I64i IxShiftIndex(I64i reg RDI *p,I64i reg RSI i,I64i reg R10 v)
{
  asm { MOV EDX,82 }
  p[i]>>=v;
  asm { MOV RAX,RDX }
  return IxAcc;
}

I64i IxShiftPtr(I64i reg RDI *p)
{
  *p>>=2;
  asm { MOV RAX,RDX }
  return IxAcc==p;
}

I64i IxTimes(I64i reg RDI *p,I64i reg RSI i)
{
  asm { MOV EDX,84 }
  p[i]*=8;
  asm { MOV RAX,RDX }
  return IxAcc;
}

I64i IxOver(I64i reg RDI *p,I64i reg RSI i)
{
  asm { MOV EDX,85 }
  p[i]/=4;
  asm { MOV RAX,RDX }
  return IxAcc;
}

I64i IxByteLeft(U8i reg RDI *p,I64i reg RSI i)
{
  asm { MOV EDX,86 }
  p[i]<<=3;
  asm { MOV RAX,RDX }
  return IxAcc;
}

I64i IxModForward(I64i reg RDI *p,I64i reg RSI i)
{
  I64i reg R10 x;
  x=p[i]%=7;
  return IxAcc+x;
}

I64i IxModFrame(I64i noreg v)
{
  I64i noreg x;
  x=v%=7;
  return IxAcc+x;
}

I64i IxModReg(I64i reg RSI v)
{
  I64i reg R10 x;
  x=v%=7;
  return IxAcc+x;
}

I64i IxModGlobal(I64i reg RDI *p)
{
  ix_slot=*p%=7;
  return IxAcc;
}

I64i IxShiftReg(I64i reg R11 v)
{
  I64i reg R10 x;
  asm { MOV EAX,91 }
  x=v<<=2;
  return IxAcc+x;
}

I64i IxMulForward(I64i reg RSI v)
{
  I64i noreg x;
  asm { MOV EAX,92 }
  x=v*=3;
  return IxAcc+x;
}

I64i IxByteMul(I8i reg RDI *p)
{
  I16i noreg x;
  x=p[1]*=3;
  return x;
}

I64i IxByteDiv(I8i reg RDI *p)
{
  I16i noreg x;
  x=p[1]/=3;
  return x;
}

I64i IxByteMod(I8i reg RDI *p)
{
  I16i noreg x;
  x=p[1]%=7;
  return x;
}

I64i IxByteShift(I8i reg RDI *p)
{
  I16i noreg x;
  x=p[1]<<=2;
  return x;
}

I64i IxCall(I64i v)
{
  ix_calls++;
  return v;
}

I64i IxMulLate(I64i reg RDI *p,I64i reg RSI i)
{
  return p[i]*=IxCall(++i);
}

I64i IxDivLate(I64i reg RDI *p,I64i reg RSI i)
{
  return p[i]/=IxCall(2+ ++i);
}

I64i IxShiftLate(I64i reg RDI *p,I64i reg RSI i)
{
  return p[i]<<=IxCall(++i);
}

I64i IxModLate(I64i reg RDI *p,I64i reg RSI i)
{
  return p[i]%=IxCall(2+ ++i);
}

I64i IxPost(I64i reg RDI *p)
{
  I64i n=*p++*=IxCall(3);
  return n+*p;
}

I64i IxShiftPost(I64i reg RDI *p)
{
  I64i n=*p++>>=IxCall(1);
  return n+*p;
}

I64i IxMulAcc(I64i reg RDI *p)
{
  asm { MOV EAX,3 }
  *p*=IxAcc;
  asm { MOV RAX,RCX }
  return IxAcc==p;
}

I64i IxDivAcc(I64i reg RDI *p)
{
  asm { MOV EAX,7 }
  *p/=IxAcc;
  asm { MOV RAX,RBX }
  return IxAcc==p;
}

I64i IxModAcc(I64i reg RDI *p)
{
  asm { MOV EAX,5 }
  *p%=IxAcc;
  asm { MOV RAX,RBX }
  return IxAcc==p;
}

I64i IxShiftAcc(I64i reg RDI *p)
{
  asm { MOV EAX,4 }
  *p<<=IxAcc;
  asm { MOV RAX,RDX }
  return IxAcc==p;
}

I64i IxAddAcc(I64i reg RDI *p)
{
  asm { MOV EAX,6 }
  *p+=IxAcc;
  asm { MOV RAX,RBX }
  return IxAcc;
}

I64i IxMaskAcc(I64i reg RDI *p)
{
  asm { MOV EAX,7 }
  *p&=IxAcc;
  asm { MOV RAX,RCX }
  return IxAcc==p;
}

I64i IxStackMul(I64i noreg *p)
{
  asm { MOV EAX,17 }
  *p*=5;
  return IxAcc;
}

I64i IxStackMod(I64i noreg *p)
{
  I64i reg R10 n;
  asm { MOV EAX,7 }
  n=*p%=IxAcc;
  return IxAcc+n;
}

I64i IxStackShift(I64i noreg *p)
{
  asm { MOV EAX,1 }
  return *p<<=IxAcc;
}

I64i IxAccIndex(I64i reg RDI *p,I64i reg RSI i)
{
  asm {
    MOV ECX,82
    MOV EAX,3
  }
  p[i]*=IxAcc;
  asm { MOV RAX,RCX }
  return IxAcc;
}

I64i IxStackNext(I64i noreg *p)
{
  return *p*=IxCall(*(++p));
}

I64i IxMulNext(I64i reg RDI *p)
{
  return p[1]*=IxCall(*(++p));
}

I64i IxDivNext(I64i reg RDI *p)
{
  return p[1]/=IxCall(*(++p));
}

I64i IxShiftNext(I64i reg RDI *p)
{
  return p[1]<<=IxCall(*(++p));
}

I64i IxPtrForward(I8i reg RDI *p)
{
  I64i reg R11 n;
  n=*p*=3;
  return n;
}

I64i IxShiftForward(I8i reg RDI *p)
{
  I64i reg R11 n;
  n=*p<<=2;
  return n;
}

I64i IxPostMul(I64i reg RDI *p)
{
  asm { MOV EAX,94 }
  *p++*=3;
  return IxAcc+*p;
}

I64i IxPostStack(I64i noreg *p)
{
  asm { MOV EAX,95 }
  *p++*=3;
  return IxAcc+*p;
}

I64i IxPostAcc(I64i reg RDI *p)
{
  asm { MOV EAX,5 }
  *p++*=IxAcc;
  return *p;
}

I64i IxPostCount(I64i reg RDI *p)
{
  asm { MOV EAX,2 }
  *p-->>=IxAcc;
  return *p;
}

I64i IxPreMul(I64i reg RDI *p)
{
  asm { MOV EAX,96 }
  *++p*=3;
  return IxAcc+*p;
}

I64i IxAddForward(I64i reg RDI *p)
{
  I64i reg R10 x;
  asm { MOV EAX,5 }
  x=*p+=IxAcc;
  return IxAcc+x;
}

I64i IxXorForward(I64i reg RDI *p)
{
  I64i noreg x;
  asm { MOV EAX,7 }
  x=p[1]^=IxAcc;
  return IxAcc+x;
}

I64i IxSubForward(I64i reg RSI v)
{
  I64i reg R11 x;
  asm { MOV EAX,4 }
  x=v-=IxAcc;
  return IxAcc+x;
}

public I64i IxUpdateCheck()
{
  I64i noreg a[3];
  I64i res=0;
  a[0]=7;
  a[1]=-3;
  if (IxMulDisp(a)==-9 && a[1]==-9) res|=1;
  if (IxMulIndex(a,1)==72 && a[1]==-2313) res|=2;
  if (IxMulReg(a,1,-2)==73 && a[1]==4626) res|=4;
  if (IxMulPtr(a)==74 && a[0]==35) res|=8;
  a[0]=0xAB4000;
  if (IxMulByte(a,1)==75 && a[0]==0xABC000) res|=16;
  a[1]=-1;
  if (IxMulHigh(a,1)==6 && a[1]==-7) res|=32;
  a[1]=-53;
  if (IxDivDisp(a)==77 && a[1]==-7) res|=64;
  if (IxModIndex(a,1,3)==78 && a[1]==-1) res|=128;
  a[0]=49;
  if (IxDivPtr(a) && a[0]==7) res|=256;
  a[1]=-53;
  if (IxDivIndex(a,1)==-4 && a[1]==-7) res|=512;
  if (IxShiftDisp(a)==81 && a[1]==-14) res|=1024;
  if (IxShiftIndex(a,1,2)==82 && a[1]==-4) res|=2048;
  if (IxShiftPtr(a) && a[0]==1) res|=4096;
  if (IxTimes(a,1)==84 && a[1]==-32) res|=8192;
  if (IxOver(a,1)==85 && a[1]==-8) res|=16384;
  a[0]=0xABC100;
  if (IxByteLeft(a,1)==86 && a[0]==0xAB0800) res|=32768;
  a[1]=53;
  if (IxModForward(a,1)==11 && a[1]==4) res|=0x10000;
  if (IxModFrame(-53)==-11) res|=0x20000;
  if (IxModReg(53)==11) res|=0x40000;
  a[0]=53;
  if (IxModGlobal(a)==7 && ix_slot==4 && a[0]==4) res|=0x80000;
  if (IxShiftReg(3)==103) res|=0x100000;
  if (IxMulForward(5)==107) res|=0x200000;
  // The forwarded LEA result occupies eight bytes starting at a+1 byte.
  a[0]=0xAB4000;
  a[1]=0x1234;
  if (IxByteMul(a)==192 && a[0]==0xC000 && a[1]==0x1200) res|=0x400000;
  a[0]=0xAB4000;
  if (IxByteDiv(a)==21 && a[0]==0x1500) res|=0x800000;
  a[0]=0xAB4000;
  if (IxByteMod(a)==1 && a[0]==0x100) res|=0x1000000;
  a[0]=0xAB4100;
  if (IxByteShift(a)==260 && a[0]==0x10400) res|=0x2000000;
  ix_calls=0;
  a[0]=5;
  a[1]=11;
  a[2]=29;
  if (IxMulLate(a,1)==58 && a[1]==11 && a[2]==58 && ix_calls==1) res|=0x4000000;
  a[1]=11;
  a[2]=29;
  if (IxDivLate(a,1)==7 && a[1]==11 && a[2]==7 && ix_calls==2) res|=0x8000000;
  a[1]=11;
  a[2]=29;
  if (IxShiftLate(a,1)==116 && a[1]==11 && a[2]==116 && ix_calls==3) res|=0x10000000;
  a[1]=11;
  a[2]=29;
  if (IxModLate(a,1)==1 && a[1]==11 && a[2]==1 && ix_calls==4) res|=0x20000000;
  a[1]=11;
  if (IxPost(a)==26 && a[0]==15 && ix_calls==5) res|=0x40000000;
  if (IxShiftPost(a)==18 && a[0]==7 && ix_calls==6) res|=0x80000000;
  a[0]=53;
  if (IxMulAcc(a) && a[0]==159) res|=0x100000000;
  if (IxDivAcc(a) && a[0]==22) res|=0x200000000;
  if (IxModAcc(a) && a[0]==2) res|=0x400000000;
  if (IxShiftAcc(a) && a[0]==32) res|=0x800000000;
  if (IxAddAcc(a)==38 && a[0]==38) res|=0x1000000000;
  if (IxMaskAcc(a) && a[0]==6) res|=0x2000000000;
  if (IxStackMul(a)==17 && a[0]==30) res|=0x4000000000;
  if (IxStackMod(a)==6 && a[0]==2) res|=0x8000000000;
  if (IxStackShift(a)==4 && a[0]==4) res|=0x10000000000;
  if (IxAccIndex(a,0)==82 && a[0]==12) res|=0x20000000000;
  a[0]=5;
  a[1]=3;
  if (IxStackNext(a)==9 && a[0]==5 && a[1]==9 && ix_calls==7) res|=0x40000000000;
  a[1]=3;
  a[2]=19;
  if (IxMulNext(a)==57 && a[1]==3 && a[2]==57 && ix_calls==8) res|=0x80000000000;
  a[1]=3;
  a[2]=19;
  if (IxDivNext(a)==6 && a[1]==3 && a[2]==6 && ix_calls==9) res|=0x100000000000;
  a[1]=3;
  a[2]=19;
  if (IxShiftNext(a)==152 && a[1]==3 && a[2]==152 && ix_calls==10) res|=0x200000000000;
  a[0]=0xAB40;
  if (IxPtrForward(a)==192 && a[0]==0xABC0) res|=0x400000000000;
  a[0]=0xAB41;
  if (IxShiftForward(a)==260 && a[0]==0xAB04) res|=0x800000000000;
  a[0]=7;
  a[1]=11;
  if (IxPostMul(a)==105 && a[0]==21) res|=0x1000000000000;
  if (IxPostStack(a)==106 && a[0]==63) res|=0x2000000000000;
  a[0]=7;
  if (IxPostAcc(a)==11 && a[0]==35) res|=0x4000000000000;
  a[0]=7;
  if (IxPostCount(a+1)==7 && a[1]==2) res|=0x8000000000000;
  a[1]=11;
  if (IxPreMul(a)==129 && a[1]==33) res|=0x10000000000000;
  if (IxAddForward(a)==17 && a[0]==12) res|=0x20000000000000;
  if (IxXorForward(a)==45 && a[1]==38) res|=0x40000000000000;
  if (IxSubForward(13)==13) res|=0x80000000000000;
  return res;
}

#ifjit
U0 IxUpdateProbe()
{
  I64 result=IxUpdateCheck,loaded=0;
  U8 *source="::/IndexedUpdateProbe.HC",*module="B:/IxUp.BIN.Z";
  CHash *entry;
  if (!FileFind(source)) source="B:/IndexedUpdateProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("IxUpdateCheck",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Indexed updates %X %X DONE\n",result,loaded;
}
IxUpdateProbe;
#endif
