asm {
RIP_ADDRESS_DATA::
  DU64 $$, $$;
  DU32 $$-RIP_ADDRESS_DATA;
}

_extern RIP_ADDRESS_DATA U64 rip_address_data;

U8 *RipAddressNow()
{
  return $$;
}

U0 RipAddressCheck()
{
  I64 checks=0;
  U8 *p=RipAddressNow;
  U64 *data=&rip_address_data;
  if (p[0](U16)==0xB848 && p[2](U64)==p) checks|=1;
  if (data[0]==data && data[1]==data+1) checks|=2;
  if (data[2](U32)==16) checks|=4;
  "RIP address %X DONE\n",checks;
}

RipAddressCheck;
