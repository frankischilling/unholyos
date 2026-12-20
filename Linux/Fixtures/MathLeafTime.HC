U0 MathLeafTime()
{
  I64 i,j,start,t,tot;
  F64 a,b;
  for (j=0;j<7;j++) {
    tot=0;
    a=-3.0; b=4.0;
    start=GetTSC;
    for (i=-100000;i<100000;i++) {
      a=Clamp(a,-2.0,2.0);
      b=Max(a,Min(b,1.0));
      tot+=Pow10I64(i&3)(I64);
      tot+=FloorI64(i,7)+CeilI64(i,7)+RoundI64(i,7);
      tot+=FloorU64(i,11)+CeilU64(i,11);
    }
    t=GetTSC-start;
    "Math leaf %d %X %X %X\n",t,tot,a(I64),b(I64);
  }
}
MathLeafTime;
