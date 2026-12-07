I64 CallProbeReadRAX()
{
  return GetRAX;
}

I64 CallProbeNear()
{
  SetRAX(0x123456789ABCDEF0);
  return CallProbeReadRAX;
}

extern I64 CallProbeLater();

I64 CallProbeForward()
{
  SetRAX(0x23456789ABCDEF01);
  return CallProbeLater;
}

I64 CallProbeLater()
{
  return GetRAX;
}

I64 CallProbeShortTarget(I64 a,I64 b)
{
  return a*10+b;
}

I64 CallProbeShort(I64 n)
{
  I64 noreg (*fn)(I64 a,I64 b);
  fn=&CallProbeShortTarget;
  return fn(n,n+1);
}

I64 CallProbeWideTarget(I64 a,I64 b,I64 c,I64 d,I64 e,I64 f,I64 g,I64 h,
                        I64 i,I64 j,I64 k,I64 l,I64 m,I64 n,I64 o,I64 p)
{
  return a*100+b+c+d+e+f+g+h+i+j+k+l+m+n+o+p*10;
}

I64 CallProbeWide()
{
  I64 noreg (*fn)(I64 a,I64 b,I64 c,I64 d,I64 e,I64 f,I64 g,I64 h,
                  I64 i,I64 j,I64 k,I64 l,I64 m,I64 n,I64 o,I64 p);
  fn=&CallProbeWideTarget;
  return fn(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16);
}

"Calls %X %X %d %d DONE\n",CallProbeNear,CallProbeForward,
      CallProbeShort(7),CallProbeWide;
