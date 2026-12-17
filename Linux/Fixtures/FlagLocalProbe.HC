// Carry propagation follows Terry A. Davis's Demo/Carry.HC.
_intern 0x6C I64i FlagGet();
_intern 0x6D I64i FlagCarry();
_intern 0x6E U0i FlagSet(I64i value);
_intern 0x6F I64i FlagAcc();

I64i FlagInc(I64i noreg seed)
{
  I64i reg R13 keep=seed;
  asm {
    STC
    MOV R13,41
  }
  keep++;
  if (!FlagCarry) return -1;
  return keep;
}

I64i FlagRestore(I64i noreg bit)
{
  I64i old=FlagGet,now;
  FlagSet((old&~1)|bit);
  now=FlagCarry;
  FlagSet(old);
  return now;
}

I64i FlagShift(U64i lo)
{
  U64i hi=0;
  I64i count=0;
  while (lo || hi) {
    hi<<=1;
    lo<<=1;
    hi+=FlagCarry;
    count++;
  }
  return count;
}

I64i FlagCount(U64i lo)
{
  U64i hi=0;
  I64i i;
  for (i=0;i<126;i++) {
    lo+=1<<58;
    hi+=FlagCarry;
  }
  return hi;
}

I64i FlagBranch(U64i reg RSI value)
{
  I64i count=0,i;
  for (i=0;i<64;i++) {
    value<<=1;
    if (FlagCarry) count++;
  }
  return count;
}

I64i FlagRoundTrip()
{
  I64i reg R14 flags=FlagGet;
  asm { MOV EAX,42 }
  FlagSet(flags);
  return FlagAcc;
}

I64i FlagSubtract(U64i reg R10 lo)
{
  lo-=1<<58;
  return FlagCarry;
}

I64i FlagAddress(I64i noreg n)
{
  asm { STC }
  n+=FlagCarry;
  return FlagAcc*10+n;
}

public I64i FlagCheck()
{
  I64i mask=0;
  if (FlagInc(9)==42) mask|=1;
  if (FlagRestore(1)==1 && !FlagRestore(0)) mask|=2;
  if (FlagShift(1)==128 && FlagShift(0x8000000000000000)==65) mask|=4;
  if (FlagCount(0)==1 && FlagCount(-1)==2) mask|=8;
  if (FlagBranch(0xFFCC3311)==18 && FlagBranch(-1)==64) mask|=16;
  if (FlagRoundTrip==42) mask|=32;
  if (FlagSubtract(1<<59) && !FlagSubtract(3)) mask|=64;
  if (FlagAddress(31)==42) mask|=128;
  return mask;
}

#ifjit
I64 FlagBefore(I64 noreg x)
{
  I64 y=x+1;
  return y+y;
}
#exe {Option(OPTf_NO_REG_VAR,ON);}
I64 FlagAfter(I64 noreg x)
{
  I64 y=x+1;
  return y+y;
}
#exe {Option(OPTf_NO_REG_VAR,OFF);}
I64 FlagLocalReg(U8 *name)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  return MemberFind("y",f)->reg;
}

U0 FlagLocalProbe()
{
  I64 result=FlagCheck,loaded=0,code=0;
  U8 *p=&FlagRestore;
  if (!MemCmp(p+15,"\x41\xB0\xFE\x4D\x0F\xBE\xC0\x4C\x23\xC6",10)) code|=1;
  p=&FlagAddress;
  if (!MemCmp(p+15,"\x4C\x8B\xC0\x4D\x6B\xC0\x0A",7)) code|=2;
  if (FlagBefore(20)==42 && FlagLocalReg("FlagBefore")==-128) code|=4;
  if (FlagAfter(20)==42 && FlagLocalReg("FlagAfter")==6) code|=8;
  U8 *source="::/FlagLocalProbe.HC",*module="B:/FlagLocal.BIN.Z";
  CHash *entry;
  if (!FileFind(source)) source="B:/FlagLocalProbe.HC";
  if (!Cmp(source,,module) && Load(module,LDF_SILENT) &&
      (entry=HashFind("FlagCheck",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    loaded=Call(HashVal(entry));
  "Flag locals %X %X %X DONE\n",result,loaded,code;
}
FlagLocalProbe;
#endif
