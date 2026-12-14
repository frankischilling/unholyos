// Check Terry A. Davis's Compiler/CInit.HC, AsmInit.HC and UAsm.HC tables.
U64 CmpTableRows(CInst **table,I64 cnt)
{
  U64 hash=1;
  I64 i,j;
  U8 *p;
  for (i=0;i<cnt;i++) {
    p=table[i];
    for (j=0;j<sizeof(CInst);j++)
      hash=hash*131+p[j];
  }
  return hash;
}

U64 CmpTableOps(U32 *table)
{
  U64 hash=1;
  I64 i;
  for (i=0;i<TK_TKS_NUM;i++)
    hash=hash*131+table[i];
  return hash;
}

U0 CompilerTablesProbe()
{
  I64 i,bits=0;
  CHashOpcode *mov=HashFind("MOV",cmp.asm_hash,HTT_OPCODE);
  CHashOpcode *alias=HashFind("JZ",cmp.asm_hash,HTT_OPCODE);
  CHashReg *reg15=HashFind("R15",cmp.asm_hash,HTT_REG);
  CHashClass *c;
  if (sizeof(CCmpGlbls)==536 && sizeof(CUAsmGlbls)==56 &&
      sizeof(CIntermediateCode)==232 && offset(CCmpGlbls.ic_nop)==136 &&
      offset(CIntermediateCode.t)==101 && offset(CCmpGlbls.compiled_lines)==528)
    bits|=1;
  if (cmp.ic_nop.next==&cmp.ic_nop && cmp.ic_nop.last==&cmp.ic_nop &&
      cmp.ic_nop.ic_code==1 && !cmp.ic_nop.ic_class)
    bits|=2;
  if (cmp.num_reg_vars==6 && cmp.num_non_ptr_vars==2 &&
      cmp.to_reg_vars_map[0]==6 && cmp.to_reg_vars_map[5]==15 &&
      cmp.non_ptr_vars_map[0]==12 && cmp.non_ptr_vars_map[1]==13 &&
      cmp.reg_vars_mask==REGG_LOCAL_VARS && cmp.non_ptr_vars_mask==REGG_LOCAL_NON_PTR_VARS)
    bits|=4;
  if (cmp.asm_hash->mask==1023 && mov && mov->inst_entry_cnt==31 &&
      mov->ins[0].opcode[0]==0xA1 && mov->ins[0].arg1==0x21 &&
      alias && alias->oc_flags&OCF_ALIAS && reg15 &&
      reg15->reg_num==15 && reg15->reg_type==REGT_R64)
    bits|=8;
  for (i=0;i<RT_RTS_NUM;i++) {
    c=cmp.internal_types[i];
    if (i<2 || i==12 || i==13 || i==15) {
      if (c) break;
    } else if (!c || c->raw_type!=i ||
          HashFind(c->str,cmp.asm_hash,HTT_INTERNAL_TYPE)!=c)
      break;
  }
  if (i==RT_RTS_NUM && !StrCmp(cmp.internal_types[RT_I8]->str,"Bool") &&
      !StrCmp(cmp.internal_types[RT_PTR]->str,"I64i"))
    bits|=16;
  if (cmp.size_arg_mask[0]==0x3FF0FFFFFE && cmp.size_arg_mask[1]==0x1110111112 &&
      cmp.size_arg_mask[2]==0x2220222224 && cmp.size_arg_mask[4]==0x0440444448 &&
      cmp.size_arg_mask[8]==0x0880888880 && uasm.ins64_arg_mask==0xC00880888880 &&
      uasm.signed_arg_mask==0xFE && uasm.mem_arg_mask==0xF00000)
    bits|=32;
  if (uasm.table_16_32_entries==924 && uasm.table_64_entries==909 &&
      CmpTableRows(uasm.table_16_32,924)==0x26A15D1EBDBC6DE6 &&
      CmpTableRows(uasm.table_64,909)==0x45CB0CA7F5F88979)
    bits|=64;
  if (CmpTableOps(cmp.binary_ops)==0x756C5B73D16F879 &&
      CmpTableOps(cmp.dual_U16_tokens1)==0xC005DFB064D15E39 &&
      CmpTableOps(cmp.dual_U16_tokens2)==0xA7DC0CB7A9135D40 &&
      CmpTableOps(cmp.dual_U16_tokens3)==0x2D9DC1E1F0555341)
    bits|=128;
  "Compiler tables %X DONE\n",bits;
}

CompilerTablesProbe;
