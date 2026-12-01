// Chained assignments from Terry A. Davis's Compiler/OptPass4.HC,
// TempleOS c26482bb6ad3f80106d28504ec5db3c6a360732c.
#ifndef I8_MIN
#include "::/Kernel/KernelA.HH"
#endif

F64 chain_global;

class CChainFields
{
  I64i pad;
  F64 f;
};

class CChainShort
{
  I16i i,pad[3];
};

F64 ChainFloat(F64 x)
{
  return x;
}

I64i ChainInt(I64i x)
{
  return x;
}

F64 ChainArg(F64 f,U64i *out)
{
  I16i i;
  i=f=ChainFloat(-18.75);
  out[0]=i;
  out[1]=f(U64i);
  return f;
}

U0 ChainNarrow(U64i *out)
{
  CChainShort cell;
  F64 g;
  cell.pad[0]=cell.pad[1]=cell.pad[2]=0;
  g=cell.i=ChainInt(65533);
  out[0]=(g)(U64i); out[1]=(&cell)(U64i *)[0];
}

U0 ChainNarrowReg(U64i *out)
{
  I16i reg r;
  F64 g;
  g=r=ChainInt(65533);
  out[0]=(g)(U64i); out[1]=r;
}

public I64i _MixedChainProbe(U64i *out)
{
  F64 f=0,noreg framed=0;
  F64 *ptr=&f;
  static F64 fixed=0;
  F64 arr[3];
  CChainFields fields;
  CChainFields *field_ptr=&fields;
  I16i n,out2;
  I64i j,ints;
  F64 g;
  if (I8_MIN!=-0x80 || I8_MAX!=0x7F || U8_MIN || U8_MAX!=0xFF ||
      I16_MIN!=-0x8000 || I16_MAX!=0x7FFF || U16_MIN || U16_MAX!=0xFFFF ||
      I32_MIN!=-0x80000000 || I32_MAX!=0x7FFFFFFF ||
      U32_MIN || U32_MAX!=0xFFFFFFFF ||
      I64_MIN!=(-0x8000000000000000) || I64_MAX!=0x7FFFFFFFFFFFFFFF ||
      U64_MIN || U64_MAX!=0xFFFFFFFFFFFFFFFF)
    return -1;
  n=f=ChainFloat(-18.75);
  out[0]=n; out[1]=f(U64i);
  n=framed=ChainFloat(-18.75);
  out[2]=n; out[3]=framed(U64i);
  n=*ptr=ChainFloat(3.75);
  out[4]=n; out[5]=f(U64i);
  n=fixed=ChainFloat(3.75);
  out[6]=n; out[7]=fixed(U64i);
  n=chain_global=ChainFloat(3.75);
  out[8]=n; out[9]=chain_global(U64i);
  n=arr[1]=ChainFloat(3.75);
  out[10]=n; out[11]=arr[1](U64i);
  n=fields.f=ChainFloat(3.75);
  out[12]=n; out[13]=fields.f(U64i);
  n=field_ptr->f=ChainFloat(-18.75);
  out[14]=n; out[15]=fields.f(U64i);
  n=(f=ChainFloat(3.75));
  out[16]=n; out[17]=f(U64i);
  g=ints=ChainInt(-19);
  out[18]=g(U64i); out[19]=ints;
  ChainNarrow(out+20);
  f=2.5;
  n=(f+=1.25);
  out[22]=n; out[23]=f(U64i);
  n=ChainInt(f=ChainFloat(3.75));
  out[24]=n; out[25]=f(U64i);
  out2=n=f=ChainFloat(-18.75);
  out[26]=out2; out[27]=f(U64i);
  j=ChainInt(2);
  n=arr[j]=ChainFloat(3.75);
  out[28]=n; out[29]=arr[2](U64i);
  ChainArg(0.0,out+30);
  ChainNarrowReg(out+32);
  g=1.5+(ints=ChainInt(-19));
  out[34]=g(U64i); out[35]=ints;
  n=15;
  n&=(f=ChainFloat(3.75));
  out[36]=n; out[37]=f(U64i);
  g=1.0;
  g+=(ints=ChainInt(-19));
  out[38]=g(U64i); out[39]=ints;
  ptr=&arr[0];
  n=ptr[1]=ChainFloat(-18.75);
  out[40]=n; out[41]=arr[1](U64i);
  n=*(ptr++)=ChainFloat(3.75);
  out[42]=ptr-&arr[0]; out[43]=arr[0](U64i);
  return 44;
}
