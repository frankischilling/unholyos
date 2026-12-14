// Terry A. Davis's Compiler/BackLib.HC::ICMov preserves RAX for these stores.
I64 lit_q;
I8 lit_b[3];
U16 lit_w;
U32 lit_d;
F64 lit_f;

I64 GlobalImmediate()
{
  static I64 value;
  I64 bits=0,used;
  SetRAX(83);
  lit_q=-2147483648;
  if (GetRAX==83 && lit_q==-2147483648) bits|=1;
  lit_b[0]=17;
  lit_b[2]=29;
  SetRAX(84);
  lit_b[1]=0x1FE;
  if (GetRAX==84 && lit_b[1]==-2 && lit_b[0]==17 && lit_b[2]==29) bits|=2;
  SetRAX(85);
  lit_w=0x12345;
  if (GetRAX==85 && lit_w==0x2345) bits|=4;
  SetRAX(86);
  lit_d=0xF1234567;
  if (GetRAX==86 && lit_d==0xF1234567) bits|=8;
  SetRAX(87);
  lit_q=0x80000000;
  if (GetRAX==87 && lit_q==0x80000000) bits|=16;
  SetRAX(88);
  value=0x123456789ABCDEF;
  if (GetRAX==88 && value==0x123456789ABCDEF) bits|=32;
  SetRAX(89);
  lit_f=1.5;
  if (GetRAX==89 && lit_f==1.5) bits|=64;
  used=(lit_w=65538);
  if (used==2 && lit_w==2) bits|=128;
  return bits;
}

"Global literals %X DONE\n",GlobalImmediate;
