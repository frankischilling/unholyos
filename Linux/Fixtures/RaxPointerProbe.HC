// Terry A. Davis's Compiler/BackA.HC and BackC.HC use the live
// accumulator as the right operand of these stores and updates.
I64 rp_cells[4];

I64 RPStore(I64 reg RSI *p)
{
  SetRAX(7);
  *p=GetRAX;
  return GetRAX;
}

I64 RPOffset(I64 reg R10 *p)
{
  SetRAX(11);
  p[1]=GetRAX;
  return GetRAX;
}

I64 RPIndex(I64 reg RDI *p,I64 reg R13 i)
{
  SetRAX(13);
  p[i]=GetRAX;
  return GetRAX;
}

I64 RPAdd(I64 reg RSI *p)
{
  SetRAX(3);
  *p+=GetRAX;
  return GetRAX;
}

I64 RPSub(I64 reg R11 *p)
{
  SetRAX(4);
  return p[1]-=GetRAX;
}

I64 RPXor(I64 reg RSI *p,I64 reg R10 i)
{
  SetRAX(7);
  p[i]^=GetRAX;
  return GetRAX;
}

I64 RPMul(I64 reg R10 *p)
{
  SetRAX(5);
  *p*=GetRAX;
  return GetRAX;
}

I64 RPDiv(I64 reg RDI *p)
{
  SetRAX(4);
  return *p/=GetRAX;
}

I64 RPMod(I64 reg R11 *p)
{
  SetRAX(5);
  *p%=GetRAX;
  return GetRAX;
}

I64 RPShift(I64 reg R10 *p)
{
  SetRAX(3);
  *p<<=GetRAX;
  return GetRAX;
}

I64 RPNarrow(I16 reg RDI *p)
{
  SetRAX(0x1234FFED);
  *p=GetRAX;
  return GetRAX;
}

I64 RPByte(U8 reg RSI *p)
{
  SetRAX(3);
  return *p+=GetRAX;
}

I64 RPFrame(I64 noreg *p)
{
  SetRAX(6);
  *p+=GetRAX;
  return GetRAX;
}

// Same two displacements as a store through a pointer in a global record.
class RPRecord
{
  I64 before;
  I64 *cells;
};
RPRecord rp_record;

I64 RPGlobal()
{
  MOV RAX,0x71
  rp_record.cells[1]=GetRAX;
  return GetRAX;
}

I64 RPGlobalAdd()
{
  SetRAX(9);
  rp_record.cells[1]+=GetRAX;
  return GetRAX;
}

I64 RPFrameOffset(I64 noreg *p)
{
  SetRAX(6);
  p[1]=GetRAX;
  return GetRAX;
}

I64 RPFrameMul(I64 noreg *p)
{
  SetRAX(3);
  p[1]*=GetRAX;
  return GetRAX;
}

I64 RPFrameDiv(I64 noreg *p)
{
  SetRAX(7);
  p[1]/=GetRAX;
  return GetRAX;
}

I64 RPFrameShift(I64 noreg *p)
{
  SetRAX(3);
  p[1]>>=GetRAX;
  return GetRAX;
}

I64 RPFloat(F64 reg RDI *p)
{
  SetRAX(5);
  p[1]=GetRAX;
  return GetRAX;
}

I64 RPCheck(I64 (*f)(I64 *p),I64 init,I64 result,I64 stored,I64 i=0)
{
  rp_cells[i]=init;
  I64 value=f(rp_cells);
  return (value==result)+2*(rp_cells[i]==stored);
}

I64 rp_a,rp_b;
rp_a=RPCheck(&RPStore,0,7,7);
rp_a|=RPCheck(&RPOffset,0,11,11,1)<<2;
rp_cells[2]=0;
rp_b=RPIndex(rp_cells,2);
rp_a|=((rp_b==13)+2*(rp_cells[2]==13))<<4;
rp_a|=RPCheck(&RPNarrow,0,0x1234FFED,0xFFED)<<6;
"RP store %X\n",rp_a;
rp_a=RPCheck(&RPAdd,20,3,23);
rp_a|=RPCheck(&RPSub,20,16,16,1)<<2;
rp_cells[2]=20;
rp_b=RPXor(rp_cells,2);
rp_a|=((rp_b==7)+2*(rp_cells[2]==19))<<4;
rp_a|=RPCheck(&RPByte,255,258,2)<<6;
rp_a|=RPCheck(&RPFrame,20,6,26)<<8;
"RP update %X\n",rp_a;
rp_a=RPCheck(&RPMul,20,100,100);
rp_a|=RPCheck(&RPDiv,21,5,5)<<2;
rp_a|=RPCheck(&RPMod,23,4,3)<<4;
rp_a|=RPCheck(&RPShift,7,56,56)<<6;
"RP math %X\n",rp_a;
rp_record.cells=rp_cells;
rp_cells[1]=0;
rp_b=RPGlobal;
rp_a=(rp_b==0x71)+2*(rp_cells[1]==0x71);
rp_cells[1]=20;
rp_b=RPGlobalAdd;
rp_a|=((rp_b==9)+2*(rp_cells[1]==29))<<2;
rp_a|=RPCheck(&RPFrameOffset,0,6,6,1)<<4;
rp_a|=RPCheck(&RPFrameMul,9,27,27,1)<<6;
rp_a|=RPCheck(&RPFrameDiv,28,4,4,1)<<8;
rp_a|=RPCheck(&RPFrameShift,32,4,4,1)<<10;
rp_a|=RPCheck(&RPFloat,0,0x4014000000000000,0x4014000000000000,1)<<12;
"RP indirect %X DONE\n",rp_a;
