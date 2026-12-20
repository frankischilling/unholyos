// Exercise the live instruction records used by Terry A. Davis's Compiler/UAsm.HC.

U64 UARows(CInst **table,I64 count,I64 mode,U8 modrm)
{
  I64 i,j,dst;
  U64 hash=1;
  U8 code[32],buf[1024],*rip;
  CInst *row;
  CUAsmGlbls saved;
  MemCpy(&saved,&uasm,sizeof(CUAsmGlbls));
  // Force each row through Ui, including encodings hidden by an earlier alias.
  uasm.table_16_32=uasm.table_64=&row;
  uasm.table_16_32_entries=uasm.table_64_entries=1;
  for (i=0;i<count;i++) {
    row=table[i];
    if (row->opcode_cnt) {
      MemSet(code,0,sizeof(code));
      MemCpy(code,row->opcode,row->opcode_cnt);
      code[row->opcode_cnt]=modrm;
      code[row->opcode_cnt+1]=0x91;
      code[row->opcode_cnt+2]=0x23;
      rip=code;
      Ui(buf,&rip,mode,&dst,TRUE);
      hash=hash*131+(rip-code);
      if (dst!=-1)
        hash=hash*131+(dst-rip(I64));
      else
        for (j=0;buf[j];j++)
          hash=hash*131+buf[j];
    }
  }
  MemCpy(&uasm,&saved,sizeof(CUAsmGlbls));
  return hash;
}

I64 ua_flags[6]={0,2,-1,256,257,-256};

I64 UALive()
{
  U8 code[32],buf[1024],*rip,expected[128];
  I64 res=0,i,dst;
  CUAsmGlbls saved;
  CHashOpcode op;
  CInst *row=&op.ins[0];
  CHashTable *old=cmp.asm_hash,table;
  CHash *head=&op;
  U0 (*reload)();
  reload=HashVal(HashFind("UAsmHashLoad",Fs->hash_table,HTT_EXPORT_SYS_SYM));
  MemSet(code,0,sizeof(code));
  code[0]=0xC3;
  for (i=0;i<6;i++) {
    rip=code;
    Ui(buf,&rip,64,,ua_flags[i]);
    if (rip==code+1 && !StrCmp(buf,"RET\n"))
      res|=1<<i;
  }
  MemCpy(&saved,&uasm,sizeof(CUAsmGlbls));
  MemSet(&op,0,sizeof(CHashOpcode));
  op.type=HTT_OPCODE;
  op.str="LOCAL";
  op.inst_entry_cnt=1;
  row->opcode_cnt=1;
  row->opcode[0]=0xC3;
  row->arg1=32; // ARGT_AL
  row->arg2=36; // ARGT_CL
  row->size1=80;
  row->size2=128;
  uasm.table_64=&row;
  uasm.table_64_entries=1;
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  if (!StrCmp(buf,"LOCAL\tU80 AL,U128 CL\n")) res|=64;
  // The trailing zero advances RIP but does not enter the displayed address.
  row->flags=0x400; // IEF_ENDING_ZERO
  row->arg1=18; // ARGT_RM32
  row->arg2=4;  // ARGT_IMM8
  row->size1=32;
  row->size2=8;
  code[1]=5;
  code[6]=0x4A;
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  StrPrint(expected,"LOCAL\tU32 [%X],I8 4A\n",code+7);
  if (rip==code+8 && !StrCmp(buf,expected)) res|=256;
  row->flags=0;
  row->arg2=1; // Relative displacements belong to the first operand.
  rip=code;
  Ui(buf,&rip,64,&dst,TRUE);
  StrPrint(expected,"LOCAL\tU32 [%X],I8 \n",code+6);
  if (rip==code+6 && dst==-1 && !StrCmp(buf,expected)) res|=512;
  row->arg1=row->arg2=0;
  row->size1=row->size2=0;
  row->opcode_cnt=0;
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  if (rip==code && !StrCmp(buf,"LOCAL\n")) res|=1024;
  row->opcode_cnt=1;
  MemCpy(&uasm,&saved,sizeof(CUAsmGlbls));
  MemSet(&table,0,sizeof(CHashTable));
  table.body=&head;
  row->flags=0x20; // IEF_NOT_IN_64_BIT
  cmp.asm_hash=&table;
  (*reload)();
  cmp.asm_hash=old;
  if (uasm.table_16_32_entries==1 && uasm.table_16_32[0]==row &&
      !uasm.table_64_entries) res|=128;
  if (uasm.table_16_32!=saved.table_16_32) Free(uasm.table_16_32);
  if (uasm.table_64!=saved.table_64) Free(uasm.table_64);
  MemCpy(&uasm,&saved,sizeof(CUAsmGlbls));
  head=NULL;
  cmp.asm_hash=&table;
  (*reload)();
  cmp.asm_hash=old;
  if (!uasm.table_16_32_entries && !uasm.table_64_entries &&
      uasm.table_16_32!=saved.table_16_32 && uasm.table_64!=saved.table_64)
    res|=2048;
  if (uasm.table_16_32!=saved.table_16_32) Free(uasm.table_16_32);
  if (uasm.table_64!=saved.table_64) Free(uasm.table_64);
  MemCpy(&uasm,&saved,sizeof(CUAsmGlbls));
  return res;
}

U0 UAsmRowsProbe()
{
  I64 a=uasm.table_16_32_entries,b=uasm.table_64_entries;
  CInst **x=uasm.table_16_32,**y=uasm.table_64;
  U64 h1=UARows(x,a,16,0x84),h2=UARows(x,a,32,0xC3),
      h3=UARows(y,b,64,0x84),h4=UARows(y,b,64,0xC3);
  "Ui rows %X %X\nUi wide %X %X\nUi live %X DONE\n",h1,h2,h3,h4,UALive;
}
UAsmRowsProbe;
