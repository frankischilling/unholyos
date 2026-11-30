Bool D3VectorIs(CD3 *d,F64 x,F64 y,F64 z)
{
  return d->x==x && d->y==y && d->z==z;
}

I64 D3VectorProbe()
{
  CD3 a,b,c;
  I64 checks=0;
  U16 control=Fstcw;
  I64 top=Fstsw>>11&7;

  if (D3Equ(&a,1)==&a && D3VectorIs(&a,1,0,0) &&
        D3Zero(&a)==&a && D3VectorIs(&a,0,0,0) && !a.x(U64))
    checks|=1;

  D3Equ(&a,1,2,3);
  D3Equ(&b,4,5,6);
  if (D3Add(&c,&a,&b)==&c && D3VectorIs(&c,5,7,9) &&
        D3AddEqu(&c,&a)==&c && D3VectorIs(&c,6,9,12))
    checks|=2;
  if (D3Sub(&c,&b,&a)==&c && D3VectorIs(&c,3,3,3) &&
        D3SubEqu(&c,&a)==&c && D3VectorIs(&c,2,1,0))
    checks|=4;
  if (D3Mul(&c,2,&a)==&c && D3VectorIs(&c,2,4,6) &&
        D3MulEqu(&c,3)==&c && D3VectorIs(&c,6,12,18))
    checks|=8;
  if (D3Div(&c,&b,2)==&c && c.x(U64)==0x4000000000000000 &&
        c.y(U64)==0x4004000000000000 && c.z(U64)==0x4008000000000000)
    if (D3DivEqu(&c,2)==&c && c.x(U64)==0x3FF0000000000000 &&
          c.y(U64)==0x3FF4000000000000 && c.z(U64)==0x3FF8000000000000)
      checks|=16;
  if (D3Dot(&a,&b)==32 && D3DistSqr(&a,&b)==27 &&
        5.19<D3Dist(&a,&b)<5.2)
    checks|=32;
  D3Equ(&c,0,3,4);
  if (D3NormSqr(&c)==25 && D3Norm(&c)==5 && D3NormSqr(&a)==14)
    checks|=64;
  if (D3Cross(&c,&a,&b)==&c && D3VectorIs(&c,-3,6,-3))
    checks|=128;
  if (D3Cross(&a,&a,&b)==&a && D3VectorIs(&a,-3,30,-135))
    checks|=256;
  D3Equ(&a,0,0,-4);
  if (D3Unit(&a)==&a && D3VectorIs(&a,0,0,-1))
    checks|=512;
  D3Zero(&a);
  a.x(U64)=0x8000000000000000;
  if (D3Unit(&a)==&a && D3Copy(&c,&a)==&c &&
        c.x(U64)==0x8000000000000000 && !c.y(U64) && !c.z(U64))
    checks|=1024;

  Fldcw(control&~0x0F00|0x0300);
  D3Equ(&a,10000000000000000.0,1,-10000000000000000.0);
  D3Equ(&b,1,1,1);
  if (D3Dot(&a,&b)==1 && (Fstsw>>11&7)==top)
    checks|=2048;
  Fldcw(control);
  "D3 ABI %03X DONE\n",checks;
  return checks;
}

D3VectorProbe;
