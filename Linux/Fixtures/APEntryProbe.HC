I64 APEntryProbe()
{
  U8 *entry=COREAP_16BIT_INIT;
  I64 size=COREAP_16BIT_INIT_END-COREAP_16BIT_INIT,res=0;
  if (size<16 || size>4096) return 0;
  if (entry[0]==0xEB && entry[1]<size-2 && entry[entry[1]+2]==0xFA) res|=1;
  if (entry[size-8]==0x66 && entry[size-7]==0xEA) res|=2;
  return res;
}

"AP entry ABI %X DONE\n",APEntryProbe;
