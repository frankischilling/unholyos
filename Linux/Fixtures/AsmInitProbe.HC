// Dictionary entry points from Terry A. Davis's Compiler/AsmInit.HC.
#ifaot
import U0 CmpLoadDefines();
import U0 CmpFillTables();
import U0 AsmPrsInsFlags(CCmpCtrl *cc,CInst *ins);
import U0 AsmHashLoad();
import U0 UAsmHashLoad();
#else
extern U0 CmpLoadDefines();
extern U0 CmpFillTables();
extern U0 AsmPrsInsFlags(CCmpCtrl *cc,CInst *ins);
extern U0 AsmHashLoad();
extern U0 UAsmHashLoad();
#endif

CCmpCtrl *InitFlags(U8 *src,CInst *ins)
{
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  MemSet(ins,0,sizeof(CInst));
  ins->slash_val=SV_NONE;
  Lex(cc);
  AsmPrsInsFlags(cc,ins);
  return cc;
}

U0 AsmInitProbe()
{
  CCmpCtrl *cc;
  CInst ins,*row;
  I64 res=0,i;
  CHashTable *orig=cmp.asm_hash,*chain=adam_task->hash_table->next,*table;
  CHashOpcode *op,*alias;
  CHashGeneric *key;
  CHashReg *reg;
  CHashClass *c;
  CCmpGlbls old;
  CHashTable *task=Fs->hash_table,*tmp;
  CHashDefineStr *d;
  CUAsmGlbls saved;
  U8 *dir=DirCur,*src,*p;
  Bool silent;
  if (sizeof(CInst)==16 && CInst.opcode==2 && CInst.flags==6 &&
      CHashOpcode.ins==32 && sizeof(CHashOpcode)==48)
    res|=1;
  if (OM_NO==0 && OM_CB==1 && OM_CW==2 && OM_CD==3 && OM_CP==4 &&
      OM_IB==5 && OM_IW==6 && OM_ID==7)
    res|=2;
  cc=InitFlags("16 32 +R ! & % = ` ^ * ID RM64",&ins);
  if (ins.slash_val==SV_R_REG && ins.flags&IEF_PLUS_OPCODE && ins.opcode_modifier==OM_ID)
    res|=4;
  if (ins.flags&IEF_DFT && ins.flags&IEF_NOT_IN_64_BIT && ins.flags&IEF_48_REX &&
      ins.flags&IEF_OP_SIZE16 && ins.flags&IEF_OP_SIZE32 && ins.flags&IEF_DONT_SWITCH_MODES)
    res|=8;
  if (cc->token==TK_IDENT && !StrCmp(cc->cur_str,"RM64"))
    res|=16;
  CmpCtrlDel(cc);
  cc=InitFlags("+I * CB 27",&ins);
  if (ins.slash_val==SV_I_REG && ins.flags==(IEF_STI_LIKE|IEF_PLUS_OPCODE) &&
      ins.opcode_modifier==OM_CB && cc->token==TK_I64 && cc->cur_i64==27)
    res|=32;
  CmpCtrlDel(cc);
  cc=InitFlags("/7 IB ;",&ins);
  if (ins.slash_val==7 && ins.opcode_modifier==OM_IB && cc->token==';')
    res|=64;
  CmpCtrlDel(cc);
  cc=InitFlags("/8 IW",&ins);
  if (ins.slash_val==SV_NONE && !ins.opcode_modifier && cc->cur_i64==8)
    res|=128;
  CmpCtrlDel(cc);
  cc=InitFlags("+REG",&ins);
  if (ins.flags==IEF_PLUS_OPCODE && ins.slash_val==SV_NONE && !StrCmp(cc->cur_str,"REG"))
    res|=256;
  CmpCtrlDel(cc);
  cc=InitFlags("C;", &ins);
  if (cc->token==TK_IDENT && !StrCmp(cc->cur_str,"C") && !ins.opcode_modifier)
    res|=512;
  CmpCtrlDel(cc);
  cc=InitFlags("IW N;", &ins);
  if (cc->token==';' && ins.opcode_modifier==OM_NO)
    res|=1024;
  CmpCtrlDel(cc);
  p=StrNew("xxIW;");
  p[0]=p[1]=36;
  cc=InitFlags(p,&ins);
  if (ins.flags==IEF_ENDING_ZERO && ins.opcode_modifier==OM_IW && cc->token==';')
    res|=2048;
  CmpCtrlDel(cc);
  Free(p);
  MemCpy(&old,&cmp,sizeof(CCmpGlbls));
  MemCpy(&saved,&uasm,sizeof(CUAsmGlbls));
  src="R64 ZZ 13; KEYWORD keyZ 41; ASM_KEYWORD dataZ 77;"
      "OPCODE FOO 0x8B,/R 32 R64 RM64 0x89,/R 32 RM64 R64 : BAR BAZ;"
      "OPCODE oldZ 0xCC,% ; OPCODE stZ 0xD8 0xC0,* ST0 STI;"
      "OPCODE emptyZ, 0x90; OPCODE nearZ 0xE9,32 !CD REL32;";
  if (FileWrite("B:/OpCodes.DD",src,StrLen(src)) && Cd("B:/")) {
    AsmHashLoad;
    table=cmp.asm_hash;
    if (table!=orig && table->mask==1023 && adam_task->hash_table->next==table)
      res|=4096;
    reg=HashFind("ZZ",table,HTT_REG);
    if (reg && reg->reg_num==13 && reg->reg_type==REGT_R64)
      res|=8192;
    key=HashFind("keyZ",table,HTT_KEYWORD);
    if (key && key->user_data0==41)
      res|=16384;
    key=HashFind("dataZ",table,HTT_ASM_KEYWORD);
    if (key && key->user_data0==77)
      res|=32768;
    op=HashFind("FOO",table,HTT_OPCODE);
    alias=HashFind("BAR",table,HTT_OPCODE);
    if (op && op->inst_entry_cnt==2 && !op->oc_flags) {
      res|=0x10000;
      row=op->ins;
      if (row->arg1==ARGT_R64 && row->arg2==ARGT_RM64 &&
          row->size1==64 && row->size2==64 && row->opcode[0]==0x8B)
        res|=0x20000;
      if (row[1].ins_entry_num==1 && row[1].opcode[0]==0x89 &&
          row[1].slash_val==SV_R_REG && row[1].uasm_slash_val==SV_R_REG)
        res|=0x40000;
      if (alias && alias->oc_flags&OCF_ALIAS && alias!=op &&
          !MemCmp(alias->ins,row,2*sizeof(CInst)) && HashFind("BAZ",table,HTT_OPCODE))
        res|=0x80000;
    }
    op=HashFind("stZ",table,HTT_OPCODE);
    if (op && op->ins[0].slash_val==SV_NONE && op->ins[0].uasm_slash_val==SV_STI_LIKE)
      res|=0x100000;
    op=HashFind("emptyZ",table,HTT_OPCODE);
    if (op && op->inst_entry_cnt==2 && !op->ins[0].opcode_cnt &&
        op->ins[1].ins_entry_num==1 && op->ins[1].opcode[0]==0x90)
      res|=0x200000;
    op=HashFind("nearZ",table,HTT_OPCODE);
    if (op && op->ins[0].opcode_modifier==OM_CD && op->ins[0].size1==32 &&
        op->ins[0].flags==(IEF_OP_SIZE32|IEF_DONT_SWITCH_MODES))
      res|=0x400000;
    c=cmp.internal_types[RT_PTR];
    if (c && c!=old.internal_types[RT_PTR] && c->size==8 && !StrCmp(c->str,"I64i") &&
        c==HashFind("I64i",table,HTT_INTERNAL_TYPE))
      res|=0x800000;
    if (uasm.table_64==saved.table_64 && uasm.table_16_32==saved.table_16_32)
      res|=0x1000000;
    UAsmHashLoad;
    if (uasm.table_64_entries==6 && uasm.table_16_32_entries==7 &&
        uasm.table_64!=saved.table_64 && uasm.table_16_32!=saved.table_16_32)
      res|=0x2000000;
    Free(uasm.table_64);
    Free(uasm.table_16_32);
    MemCpy(&uasm,&saved,sizeof(CUAsmGlbls));
    adam_task->hash_table->next=chain;
    MemCpy(&cmp,&old,sizeof(CCmpGlbls));
    HashTableDel(table);
    src="OPCODE DUPE 0x90; OPCODE OTHER 0xC3,: DUPE;";
    FileWrite("B:/OpCodes.DD",src,StrLen(src));
    silent=Silent(TRUE);
    try {
      AsmHashLoad;
    } catch {
      if (Fs->except_ch=='Compiler')
        res|=0x4000000;
      Fs->catch_except=TRUE;
    }
    Silent(silent);
    table=cmp.asm_hash;
    if (table!=orig && adam_task->hash_table->next==chain &&
        HashFind("DUPE",table,HTT_OPCODE) && HashFind("OTHER",table,HTT_OPCODE))
      res|=0x8000000;
    cmp.asm_hash=orig;
    adam_task->hash_table->next=chain;
    if (table!=orig)
      HashTableDel(table);
  }
  if (Cd("::/Compiler")) {
    tmp=HashTableNew(64);
    tmp->next=task;
    Fs->hash_table=tmp;
    CmpLoadDefines;
    CmpFillTables;
    AsmHashLoad;
    UAsmHashLoad;
    if (cmp.dual_U16_tokens1!=old.dual_U16_tokens1 &&
        !MemCmp(cmp.dual_U16_tokens1,old.dual_U16_tokens1,4*TK_TKS_NUM))
      res|=0x100000000;
    if (cmp.num_reg_vars==6 && cmp.num_non_ptr_vars==2 && cmp.to_reg_vars_map[5]==15 &&
        cmp.to_reg_vars_map!=old.to_reg_vars_map)
      res|=0x200000000;
    if (cmp.binary_ops!=old.binary_ops && !MemCmp(cmp.binary_ops,old.binary_ops,4*TK_TKS_NUM))
      res|=0x400000000;
    d=HashFind("ST_ARG_TYPES",tmp,HTT_DEFINE_STR);
    if (d && d->cnt==56 && d!=HashFind("ST_ARG_TYPES",task,HTT_DEFINE_STR))
      res|=0x800000000;
    Fs->hash_table=task;
    adam_task->hash_table->next=chain;
    for (i=0;i<=tmp->mask;i++)
      for (d=tmp->body[i];d;d=d->next)
        if (d->type&HTT_DEFINE_STR)
          Free(d->sub_idx);
    HashTableDel(tmp);
    table=cmp.asm_hash;
    op=HashFind("MOV",table,HTT_OPCODE);
    if (op && op->inst_entry_cnt==31 && op->ins[0].opcode[0]==0xA1)
      res|=0x10000000;
    if (uasm.table_64_entries==909 && uasm.table_16_32_entries==924) {
      res|=0x20000000;
      for (i=0;i<909;i++)
        if (MemCmp(uasm.table_64[i],saved.table_64[i],sizeof(CInst))) break;
      if (i==909)
        res|=0x40000000;
      for (i=0;i<924;i++)
        if (MemCmp(uasm.table_16_32[i],saved.table_16_32[i],sizeof(CInst))) break;
      if (i==924)
        res|=0x80000000;
    }
    Free(uasm.table_64);
    Free(uasm.table_16_32);
    MemCpy(&uasm,&saved,sizeof(CUAsmGlbls));
    Free(cmp.binary_ops);
    Free(cmp.dual_U16_tokens1);
    Free(cmp.dual_U16_tokens2);
    Free(cmp.dual_U16_tokens3);
    Free(cmp.to_reg_vars_map);
    Free(cmp.non_ptr_vars_map);
    MemCpy(&cmp,&old,sizeof(CCmpGlbls));
    HashTableDel(table);
  }
  Cd(dir);
  Free(dir);
  "Asm init %X DONE\n",res;
}
AsmInitProbe;
