_extern _REP_IN_U8 U0 ABIRepIn8(U8 *buf,I64 cnt,I64 port);
_extern _REP_IN_U16 U0 ABIRepIn16(U8 *buf,I64 cnt,I64 port);
_extern _REP_IN_U32 U0 ABIRepIn32(U8 *buf,I64 cnt,I64 port);
_extern _REP_OUT_U8 U0 ABIRepOut8(U8 *buf,I64 cnt,I64 port);
_extern _REP_OUT_U16 U0 ABIRepOut16(U8 *buf,I64 cnt,I64 port);
_extern _REP_OUT_U32 U0 ABIRepOut32(U8 *buf,I64 cnt,I64 port);
_extern _HASH_STR I64 ABIHashStr(U8 *name);
_extern _HASH_BUCKET_FIND CHash **ABIHashBucket(U8 *name,CHashTable *table);
_extern _CLAMP_U64 U64 ABIClampU64(U64 val,U64 lo,U64 hi);
_extern _ARG F64 ABIArg(F64 x,F64 y);
_extern SYS_PCIBIOS_SERVICE_DIR U32 abi_bios32_dir;

I64 ABIPciPortProbe()
{
  I64 checks=0,flags;
  U8 b[3];
  U16 w[3];
  U32 d[3],pci_addr;

  flags=GetRFlags;
  CLI
  pci_addr=InU32(0xCF8);
  d[0]=0x80000008;
  d[1]=0x80000000;
  ABIRepOut32(d,2,0xCF8);
  if (InU32(0xCF8)==0x80000000)
    checks|=1;
  b[2]=0xA5;
  w[2]=0xA55A;
  d[2]=0xA55A6996;
  ABIRepIn8(b,2,0xCFC);
  ABIRepIn16(w,2,0xCFC);
  ABIRepIn32(d,2,0xCFC);
  OutU32(0xCF8,pci_addr);
  SetRFlags(flags);
  if (b[0]==0x86 && b[1]==0x86 && b[2]==0xA5 &&
        w[0]==0x8086 && w[1]==0x8086 && w[2]==0xA55A &&
        d[0]==0x12378086 && d[1]==0x12378086 && d[2]==0xA55A6996)
    checks|=2;
  return checks;
}

I64 ABIDacPortProbe()
{
  I64 flags,dac,okay;
  U8 b[2];
  flags=GetRFlags;
  CLI
  dac=InU8(0x3C8);
  b[0]=0xA9;
  b[1]=0xB7;
  ABIRepOut8(b,2,0x3C8);
  okay=InU8(0x3C8)==0xB7;
  OutU8(0x3C8,dac);
  SetRFlags(flags);
  return okay*4;
}

I64 ABICrtcPortProbe()
{
  I64 flags,crt_index,crt_cursor,okay;
  U16 w[2];
  flags=GetRFlags;
  CLI
  crt_index=InU8(0x3D4);
  OutU8(0x3D4,0x0F);
  crt_cursor=InU8(0x3D5);
  w[0]=0x120F;
  w[1]=0x340F;
  ABIRepOut16(w,2,0x3D4);
  okay=InU8(0x3D4)==0x0F && InU8(0x3D5)==0x34;
  OutU16(0x3D4,crt_cursor<<8|0x0F);
  OutU8(0x3D4,crt_index);
  SetRFlags(flags);
  return okay*8;
}

I64 ABIHashProbe()
{
  I64 checks=0;
  CHashTable *table;
  CHashDefineStr *entry;
  CHash **bucket;

  table=HashTableNew(32);
  if (table) {
    bucket=ABIHashBucket("TempleOS",table);
    if (ABIHashStr("TempleOS")==0x5DC5 && !ABIHashStr(NULL) &&
          bucket==table->body+5 && !*bucket) {
      entry=CAlloc(sizeof(CHashDefineStr));
      if (entry) {
        entry->str=StrNew("TempleOS");
        entry->type=HTT_DEFINE_STR;
        HashAdd(entry,table);
        if (*bucket==entry && HashFind("TempleOS",table,HTT_DEFINE_STR)==entry)
          checks|=16;
      }
    }
    HashTableDel(table);
  }
  return checks;
}

I64 PortHashABIProbe()
{
  I64 checks=ABIPciPortProbe|ABIDacPortProbe|ABICrtcPortProbe|ABIHashProbe;
  if (ABIClampU64(5,8,10)==8 && ABIClampU64(9,8,10)==9 &&
        ABIClampU64(0x8000000000000000,8,10)==10)
    checks|=32;
  if (ABIArg(1.0,0.0)==0.0 && 1.57<ABIArg(0.0,1.0)<1.58)
    checks|=64;
  if (0xE0000<=abi_bios32_dir<0x100000 &&
        HashFind("_TASK_CONTEXT_RESTORE",Fs->hash_table,HTT_EXPORT_SYS_SYM))
    checks|=128;
  "Port hash ABI %02X DONE\n",checks;
  return checks;
}

PortHashABIProbe;
