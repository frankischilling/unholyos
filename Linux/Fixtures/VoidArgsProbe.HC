I64 va_effects=0;

I64 VAEffect(I64 value)
{
  va_effects++;
  return value;
}

I64 VAAnonymous(U0,I64 x,I0,I64 y)
{
  return x*100+y;
}

I64 VASlots(U0 noreg a,I64 x,I0 noreg b,I64 y)
{
  return *(&a)(I64 *)*1000+x*100+*(&b)(I64 *)*10+y;
}

I64 VADefault(U0 noreg a=2,I64 x=3)
{
  return *(&a)(I64 *)*100+x;
}

U0 VoidArgsProbe()
{
  I64 (*fn)(U0,I64,I0,I64);
  I64 (*slots)(U0,I64,I0,I64);
  I64 (*dft)(U0 ignored=2,I64 x=3);
  I64 direct,indirect,defaults,explicit_value,side;
  fn=&VAAnonymous;
  slots=&VASlots;
  dft=&VADefault;
  direct=VASlots(1,2,3,4);
  indirect=slots(4.0,3,2.0,1);
  defaults=dft();
  explicit_value=VADefault(6,7);
  side=fn(VAEffect(7),8,VAEffect(9),1);
  "Void args %d %d %d %d %d %d\n",
      direct,indirect,defaults,explicit_value,side,va_effects;
}

VoidArgsProbe;
