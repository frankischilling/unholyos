// A computed left result has to survive both direct and indirect calls.
I64 LiveClobber(I64 noreg n)
{
  asm { MOV R9,0x1122334455667788 }
  return n+1;
}

I64 LiveDirect(I64 noreg a,I64 noreg b)
{
  return (a^5)+LiveClobber(b);
}

I64 LiveIndirect(I64 noreg a,I64 noreg b)
{
  I64 noreg (*fn)(I64 n);
  fn=&LiveClobber;
  return (a^5)+fn(b);
}

Bool LiveSaved(U8 *name,U8 *entry)
{
  CHashFun *fn=HashFind(name,Fs->hash_table,HTT_FUN);
  return fn && fn->used_reg_mask&0x200 && fn->clobbered_reg_mask&0x200 &&
         AddressNativeR9Saves(name,entry)==1 && AddressNativeR9Spill(name,entry);
}

U0 StackTempLiveProbe()
{
  I64 bits=0;
  if (LiveDirect(13,7)==16 && LiveDirect(5,-2)==-1) bits|=1;
  if (LiveIndirect(13,7)==16 && LiveIndirect(5,-2)==-1) bits|=2;
  if (LiveSaved("LiveDirect",&LiveDirect)) bits|=4;
  if (LiveSaved("LiveIndirect",&LiveIndirect)) bits|=8;
  "Stack temp live %X\n",bits;
}

StackTempLiveProbe;
