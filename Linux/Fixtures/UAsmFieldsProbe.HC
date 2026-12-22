// Exercise the operand construction order in Terry A. Davis's Compiler/UAsm.HC.
U0 UAsmFieldsProbe()
{
  CUAsmGlbls saved;
  CHashOpcode op;
  CInst *row=&op.ins[0];
  I64 bits=0,dst;
  U8 code[32],buf[1024],*rip,*name,listing[1024];
  CHashDefineStr *regs=HashFind("ST_U32_REGS",Fs->hash_table,HTT_DEFINE_STR);
  MemCpy(&saved,&uasm,sizeof(CUAsmGlbls));
  MemSet(code,0,sizeof(code));
  MemSet(&op,0,sizeof(CHashOpcode));
  op.type=HTT_OPCODE;
  op.str="LOCAL";
  op.inst_entry_cnt=1;
  row->opcode_cnt=1;
  row->opcode[0]=0xB8;
  row->flags=4; // IEF_PLUS_OPCODE
  row->slash_val=row->uasm_slash_val=8; // SV_R_REG
  row->arg1=14; // ARGT_R32
  row->arg2=18; // ARGT_RM32
  row->size1=row->size2=32;
  code[0]=0xBB;
  code[1]=0xD1;
  code[2]=0x12;
  uasm.table_64=&row;
  uasm.table_64_entries=1;
  rip=code;
  Ui(buf,&rip,64,&dst,TRUE);
  if (rip==code+2 && dst==-1 && !StrCmp(buf,"LOCAL\tU32 EBXEDX,U32 ECX\n")) bits|=1;
  row->arg1=18;
  row->arg2=14;
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  if (rip==code+2 && !StrCmp(buf,"LOCAL\tU32 ECX,U32 EBXEDX\n")) bits|=2;
  row->arg1=32; // ARGT_AL
  row->arg2=9;  // ARGT_UIMM16
  row->size1=8;
  row->size2=16;
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  if (rip==code+3 && !StrCmp(buf,"LOCAL\tU8 AL,U16 BX12D1\n")) bits|=4;
  row->arg2=37; // ARGT_DX
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  if (rip==code+1 && !StrCmp(buf,"LOCAL\tU8 AL,U16 BXDX\n")) bits|=8;
  // ST(i) uses the last byte consumed, even after another operand.
  row->flags=0;
  row->arg1=4;  // ARGT_IMM8
  row->arg2=47; // ARGT_STI
  row->size2=0;
  code[1]=0xBE;
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  if (rip==code+2 && !StrCmp(buf,"LOCAL\tI8 BE,ST6\n")) bits|=16;
  row->arg1=18;
  row->size1=32;
  row->opcode[0]=0xC0;
  code[0]=0xC3;
  code[1]=0xC5;
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  if (rip==code+2 && !StrCmp(buf,"LOCAL\tU32 EBP,ST5\n")) bits|=32;
  row->arg2=14;
  row->size2=32;
  op.str="OP%%";
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  if (!StrCmp(buf,"OP%\tU32 EBP,U32 EAX\n")) bits|=64;
  op.str="LOCAL";
  if (regs && regs->cnt>5) {
    name=regs->sub_idx[5];
    regs->sub_idx[5]="B%%P";
    code[1]=0xED;
    rip=code;
    Ui(buf,&rip,64,,TRUE);
    regs->sub_idx[5]=name;
    if (!StrCmp(buf,"LOCAL\tU32 B%P,U32 B%%P\n")) bits|=128;
  }
  op.str="BAD%d";
  rip=code;
  dst=123;
  StrCpy(buf,"unchanged");
  try {
    Ui(buf,&rip,64,&dst,TRUE);
  } catch {
    if (Fs->except_ch=='StrPrint' && rip==code && dst==-1 &&
        !StrCmp(buf,"unchanged")) bits|=256;
    Fs->catch_except=TRUE;
  }
  MemCpy(&uasm,&saved,sizeof(CUAsmGlbls));
  // The first address column overlaps both groups of encoded bytes.
  MemSet(buf,0,sizeof(buf));
  buf[0]=0x48;
  buf[1]=0xB8;
  buf[2]=0x12;
  buf[6]=0x34;
  buf[9]=0x56;
  rip=buf;
  Ui(listing,&rip);
  rip=buf;
  Ui(buf,&rip);
  if (rip==buf+10 && !StrCmp(buf,listing) && StrMatch("48B812000000 MOV",buf) &&
      StrMatch("34000056    \n",buf)) bits|=512;
  buf[0]=0x8B;
  buf[1]=0xC3;
  rip=buf;
  Ui(buf,&rip,64,,TRUE);
  if (rip==buf+2 && !StrCmp(buf,"MOV\tU32 EAX,U32 EBX\n")) bits|=1024;
  "Ui fields %X DONE\n",bits;
}
UAsmFieldsProbe;
