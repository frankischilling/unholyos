// Exercise Terry A. Davis's Compiler/UAsm.HC entry points directly.
extern CInst *InstEntryFind(U8 *rip,I64 opsize,I64 seg_size);
extern I64 InstEntriesCompare(CInst *a,CInst *b);
extern U0 UAsmHashLoad();

U64 SearchOrder(CInst **table,I64 count)
{
  I64 i;
  U64 hash=1;
  for (i=1;i<count;i++) {
    hash=hash*131+InstEntriesCompare(table[i-1],table[i]);
    hash=hash*131+InstEntriesCompare(table[i],table[i-1]);
  }
  return hash;
}

U64 SearchForms(I64 opsize,I64 seg_size)
{
  U8 code[8];
  I64 i;
  U64 hash=1,*row;
  MemSet(code,0,sizeof(code));
  for (i=0;i<65536;i++) {
    code[0](U16)=i;
    row=InstEntryFind(code,opsize,seg_size);
    hash=hash*131+row[0];
    hash=hash*131+row[1];
  }
  return hash;
}

U0 UAsmSearchProbe()
{
  I64 bits=0;
  CInst **a=uasm.table_16_32,**b=uasm.table_64,**x,**y;
  CInst narrow,wide,*only;
  U8 code[16],buf[1024],*rip=code;
  U64 mask=uasm.ins64_arg_mask;
  if (HashFind("InstEntriesCompare",Fs->hash_table,HTT_EXPORT_SYS_SYM) &&
      HashFind("InstEntryFind",Fs->hash_table,HTT_EXPORT_SYS_SYM) &&
      HashFind("UAsmHashLoad",Fs->hash_table,HTT_EXPORT_SYS_SYM))
    bits|=1;
  "Search order %X %X\n",SearchOrder(a,924),SearchOrder(b,909);
  "Search narrow %X %X\n",SearchForms(16,16),SearchForms(32,32);
  "Search wide %X %X\n",SearchForms(32,64),SearchForms(64,64);
  MemSet(&narrow,0,sizeof(CInst));
  MemSet(&wide,0,sizeof(CInst));
  narrow.arg1=14; // ARGT_R32
  wide.arg1=15; // ARGT_R64
  if (InstEntriesCompare(&narrow,&wide)==-1) bits|=8;
  uasm.ins64_arg_mask=0;
  if (!InstEntriesCompare(&narrow,&wide)) bits|=16;
  UAsmHashLoad;
  x=uasm.table_16_32;
  y=uasm.table_64;
  if (x!=a && y!=b && uasm.ins64_arg_mask==mask) bits|=2;
  if (uasm.table_16_32_entries==924 && !MemCmp(x,a,924*8) &&
      uasm.table_64_entries==909 && !MemCmp(y,b,909*8)) bits|=4;
  MemSet(code,0,sizeof(code));
  code[0]=0xC3;
  only=InstEntryFind(code,32,64);
  code[0]=0x90;
  uasm.table_64=&only;
  uasm.table_64_entries=1;
  if (InstEntryFind(code,32,64)==only) bits|=32;
  Ui(buf,&rip,64,,TRUE);
  uasm.table_16_32=a;
  uasm.table_64=b;
  uasm.table_64_entries=909;
  uasm.ins64_arg_mask=mask;
  if (rip==code+1 && !StrCmp(buf,"RET\n")) bits|=64;
  if (x!=a) Free(x);
  if (y!=b) Free(y);
  "Search reload %X DONE\n",bits;
}
UAsmSearchProbe;
