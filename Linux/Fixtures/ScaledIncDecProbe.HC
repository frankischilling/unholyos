class CSIStride
{
  U8i bytes[130];
};

I64i SIDiscard(U32i reg RSI *p)
{
  I64i noreg up;
  I64i noreg down;
  I64i noreg up_flags;
  I64i noreg down_flags;
  asm {
    MOV RAX,0x5A
    STC
  }
  p++;
  asm {
    MOV I64 &up[RBP],RAX
    PUSHFD
    POP RDX
    MOV I64 &up_flags[RBP],RDX
  }
  asm {
    MOV RAX,0xA5
    CLC
  }
  p--;
  asm {
    MOV I64 &down[RBP],RAX
    PUSHFD
    POP RDX
    MOV I64 &down_flags[RBP],RDX
  }
  return (p==0x1000)+(up==0x5A)*2+(down==0xA5)*4+
      (!(up_flags&1))*8+((down_flags&1)!=0)*16;
}

I64i SIValues(U32i reg RDI *p)
{
  U32i noreg *a,*b,*c,*d;
  a=p++;
  b=++p;
  c=p--;
  d=--p;
  return a==0x1000 && b==0x1008 && c==0x1008 &&
      d==0x1000 && p==0x1000;
}

I64i SIWide(CSIStride reg R12 *p)
{
  I64i noreg incoming;
  ++p;
  if (p!=0x1082) return 0;
  asm {MOV RAX,0x3C}
  p--;
  asm {MOV I64 &incoming[RBP],RAX}
  return incoming==0x3C && p==0x1000;
}

public I64i SIProbe()
{
  return SIDiscard(0x1000)+32*SIValues(0x1000)+64*SIWide(0x1000);
}
