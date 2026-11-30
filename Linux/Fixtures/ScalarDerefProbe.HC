U0 ScalarDerefStore(I64 addr,I64 value)
{
  if (addr) *addr=value;
}

U64 ScalarDerefRead(U64 addr)
{
  return *addr;
}

U0 ScalarDerefProbe()
{
  U64 cell=0xAABBCCDD11223344;
  I64 p=&cell;
  U64 u=p;
  I32 narrow=p;
  U32 narrow_unsigned=p;
  I64 checks=0;
  if (*p==0xAABBCCDD11223344) checks|=1;
  ScalarDerefStore(p,0x2233445566778899);
  if (cell==0x2233445566778899) checks|=2;
  if (ScalarDerefRead(u)==cell) checks|=4;
  *narrow=0x92341234;
  if (cell==0x2233445592341234) checks|=8;
  if (*narrow==-1842081228) checks|=16;
  if (*narrow_unsigned==0x92341234) checks|=32;
  "Scalar dereference %X DONE\n",checks;
}
ScalarDerefProbe;
