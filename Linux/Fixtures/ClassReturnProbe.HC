class CClassReturnPair
{
  I64i first,second;
};

CClassReturnPair ClassReturnDirect(CClassReturnPair *entry)
{
  return entry;
}

CClassReturnPair ClassReturnBits(CClassReturnPair *entry)
{
  return *entry;
}

extern CClassReturnPair ClassReturnForward(CClassReturnPair *entry);

CClassReturnPair ClassReturnRelay(CClassReturnPair *entry)
{
  return ClassReturnForward(entry);
}

CClassReturnPair ClassReturnForward(CClassReturnPair *entry)
{
  return entry;
}

I16i class CClassReturnSmall
{
  I16i value;
};

CClassReturnSmall ClassReturnSmall(I64i value)
{
  return value;
}

public I64i ClassReturnChecks()
{
  CClassReturnPair entry,*found;
  CClassReturnPair (*call)(CClassReturnPair *entry);
  I64i checks=0;
  call=&ClassReturnDirect;
  entry.first=-0x100000022;
  entry.second=0x1122334455667788;
  found=ClassReturnDirect(&entry);
  if (found==&entry && found->second==0x1122334455667788)
    checks|=1;
  if (ClassReturnDirect(NULL)==0)
    checks|=2;
  if ((*call)(&entry)==&entry)
    checks|=4;
  if (ClassReturnRelay(&entry)==&entry)
    checks|=8;
  if (ClassReturnBits(&entry)==-0x100000022 && ClassReturnBits(&entry)<0)
    checks|=16;
  if (ClassReturnSmall(0x1234FFFF)==0x1234FFFF)
    checks|=32;
  return checks;
}

#ifjit
"Class returns %X DONE\n",ClassReturnChecks;
#endif
