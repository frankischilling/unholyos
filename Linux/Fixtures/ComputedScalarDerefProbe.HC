// Explicit scalar dereference: Terry A. Davis, Compiler/PrsExp.HC,
// PrsExpression2 (TempleOS c26482bb6ad3f80106d28504ec5db3c6a360732c).
I64 ScalarRead(I64 address)
{
  return *(address+8);
}

U64 ScalarReadUnsigned(U64 address)
{
  return *(address+8);
}

U0 ScalarWrite(I64 address,I64 value)
{
  *(address+8)=value;
}

U64 ScalarReadNarrow(U32 address)
{
  return *(address+8);
}

U64 ScalarReadWide(U32 address)
{
  return *(8+address);
}

U0 ScalarWriteNarrow(U32 address,U32 value)
{
  *(address+8)=value;
}

U0 ScalarDerefProbe()
{
  I64 values[2],checks=0,address=&values[0];
  values[0]=17;
  values[1]=42;
  if (ScalarRead(address)==42) checks|=1;
  if (ScalarReadUnsigned(address)==42) checks|=2;
  ScalarWrite(address,-123);
  if (values[0]==17 && values[1]==-123) checks|=4;
  values[1]=0x123456780000002A;
  if (ScalarReadNarrow(address)==values[1]) checks|=8;
  if (ScalarReadWide(address)==values[1]) checks|=16;
  ScalarWriteNarrow(address,73);
  if (values[1]==73) checks|=32;
  "Scalar deref %X DONE\n",checks;
}

ScalarDerefProbe;
