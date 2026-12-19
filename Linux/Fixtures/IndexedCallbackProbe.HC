// Indexed callbacks as in Terry A. Davis's Kernel/SerialDev/Keyboard.HC.
class CIndexedHooks
{
  I64 (**items)(I64 a,I64 b=7);
};

I64 (**indexed_hooks)(I64 a,I64 b=5);

I64 IndexedAdd(I64 a,I64 b)
{
  return a+b;
}

I64 IndexedDiff(I64 a,I64 b)
{
  return a-b;
}

U0 IndexedCallbackProbe()
{
  I64 (*slots)(I64,I64)[2];
  I64 (**hooks)(I64 a,I64 b=3);
  I64 (***rows)(I64 a,I64 b=2);
  CIndexedHooks box,*p=&box;
  I64 i=0,bits=0;
  U8 *stk=GetRSP;
  slots[0]=&IndexedAdd;
  slots[1]=&IndexedDiff;
  hooks=slots;
  indexed_hooks=hooks;
  rows=&hooks;
  box.items=hooks;
  if ((*hooks[1])(10)==7) bits|=1;
  if ((*indexed_hooks[0])(10)==15) bits|=2;
  if ((*box.items[i++])(10)==17 && i==1) bits|=4;
  if ((*p->items[i])(10,6)==4) bits|=8;
  if ((*rows[0][1])(10)==8) bits|=16;
  if (GetRSP==stk && (*hooks[0])((*hooks[1])(13,2),9)==20) bits|=32;
  indexed_hooks=NULL;
  "Indexed calls %X DONE\n",bits;
}

IndexedCallbackProbe;
