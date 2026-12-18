// Check instruction selection and block state in Terry A. Davis's Compiler/Asm.HC.
#ifaot
import Bool PrsAsmInst(CCmpCtrl *cc,CHashOpcode *op,I64 argcnt);
import U0 PrsAsmBlk(CCmpCtrl *cc,I64 cmp_flags);
import U0 COCInit(CCmpCtrl *cc);
import CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 ty);
import CCodeMisc *COCGoToLabelFind(CCmpCtrl *cc,U8 *name);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#else
extern Bool PrsAsmInst(CCmpCtrl *cc,CHashOpcode *op,I64 argcnt);
extern U0 PrsAsmBlk(CCmpCtrl *cc,I64 cmp_flags);
extern U0 COCInit(CCmpCtrl *cc);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 ty);
extern CCodeMisc *COCGoToLabelFind(CCmpCtrl *cc,U8 *name);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#endif

asm {
INST_INLINE::
  MOV RAX,[32]
  MOV I32 [32],0x1234
  PUSH R12
  POP R12
  XOR RAX,RAX
  XOR R9,R9
  MOV RSPu8,AL
  MOV R10,7[R13+R9*4]
  MOV RAX,FS:8[RAX]
  BSWAP ECX
  FADD ST0,ST3
INST_INLINE_END::
}
_extern INST_INLINE U8 inst_inline;
_extern INST_INLINE_END U8 inst_inline_end;

CCmpCtrl *InstNew(U8 *src,CAOTCtrl *ctrl)
{
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  cc->htc.hash_table_lst=cc->htc.local_hash_table=HashTableNew(16);
  cc->htc.local_hash_table->next=cc->htc.glbl_hash_table=HashTableNew(16);
  cc->htc.glbl_hash_table->next=cmp.asm_hash;
  ctrl->org=INVALID_PTR;
  ctrl->bin=CAlloc(sizeof(CAOTBinBlk));
  cc->aotc=ctrl;
  Lex(cc);
  return cc;
}

U0 InstDel(CCmpCtrl *cc)
{
  CAOTCtrl *ctrl=cc->aotc;
  HashTableDel(cc->htc.local_hash_table);
  HashTableDel(cc->htc.glbl_hash_table);
  LinkedLstDel(ctrl->abss);
  LinkedLstDel(ctrl->bin);
  MemSet(ctrl,0,sizeof(CAOTCtrl));
  CmpCtrlDel(cc);
}

Bool InstBytes(CAOTCtrl *ctrl,U8 *src,I64 len,I64 expect)
{
  CCmpCtrl *cc=InstNew(src,ctrl);
  I64 i;
  Bool ok;
  PrsAsmBlk(cc,0);
  ok=cc->token=='}' && ctrl->rip==len && ctrl->num_bin_U8s==len;
  for (i=0;i<len && ok;i++) {
    if (ctrl->bin->body[i]!=(expect&255))
      ok=FALSE;
    expect>>=8;
  }
  InstDel(cc);
  return ok;
}

U0 AsmInstProbe()
{
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CCmpCtrl *cc;
  CHashExport *sym;
  CCodeMisc *label,*other;
  CIntermediateCode *ic;
  U8 *b,*code;
  I64 res=0;
  Bool silent;
  cc=InstNew("NOP;",ctrl);
  ctrl->seg_size=64;
  if (PrsAsmInst(cc,cc->hash_entry,0) && ctrl->rip==1 && ctrl->bin->body[0]==0x90)
    res|=1;
  InstDel(cc);
  if (InstBytes(ctrl,"{XOR RAX,RAX}",2,0xC033))
    res|=2;
  if (InstBytes(ctrl,"{MOV R9,0x12345678}",6,0x12345678B941))
    res|=4;
  if (InstBytes(ctrl,"{MOV RSPu8,AL}",3,0xE08A40))
    res|=8;
  if (InstBytes(ctrl,"{PUSH R12 POP R12}",4,0x5C495449))
    res|=16;
  if (InstBytes(ctrl,"{MOV RAX,[RBP]}",4,0x00458B48))
    res|=32;
  if (InstBytes(ctrl,"{MOV RAX,[RSP]}",4,0x24048B48))
    res|=64;
  if (InstBytes(ctrl,"{MOV R10,7[R13+R9*4]}",5,0x078D548B4F))
    res|=128;
  if (InstBytes(ctrl,"{LEA RDX,[RCX*8]}",8,0xCD148D48))
    res|=256;
  if (InstBytes(ctrl,"{MOV RAX,FS:8[RAX]}",5,0x08408B4864))
    res|=512;
  if (InstBytes(ctrl,"{MOV RAX,[32]}",7,0x19058B48))
    res|=1024;
  if (InstBytes(ctrl,"{MOV RAX,-129[RCX]}",7,0xFFFFFF7F818B48))
    res|=2048;
  if (InstBytes(ctrl,"{MOV RAX,-128[RCX]}",4,0x80418B48))
    res|=4096;
  if (InstBytes(ctrl,"{USE16 MOV AX,[0x1234]}",3,0x1234A1))
    res|=8192;
  if (InstBytes(ctrl,"{USE16 MOV EAX,[EBX]}",4,0x038B6766))
    res|=16384;
  if (InstBytes(ctrl,"{USE32 INC EAX USE64 INC EAX}",3,0xC0FF40))
    res|=32768;
  if (InstBytes(ctrl,"{ENTER 0x1234}",4,0x001234C8))
    res|=0x10000;
  if (InstBytes(ctrl,"{FADD ST0,ST3}",2,0xC3D8))
    res|=0x20000;
  if (InstBytes(ctrl,"{BSWAP ECX}",2,0xC80F))
    res|=0x40000;
  if (InstBytes(ctrl,"{JMP @@skip INT3 @@skip: RET}",4,0xC3CC01EB))
    res|=0x80000;
  if (InstBytes(ctrl,"{@@here: NOP JMP @@here}",3,0xFDEB90))
    res|=0x100000;
  if (InstBytes(ctrl,"{USE32 MOV AX,DS}",2,0xD88C))
    res|=0x200000;
  cc=InstNew("{ORG 0x4000; DU8 3 DUP(0xAB); ALIGN 8,0x90; DU16 0xDEAD;}",ctrl);
  PrsAsmBlk(cc,0);
  b=ctrl->bin->body;
  if (ctrl->org==0x4000 && ctrl->rip==10 && ctrl->max_align_bits==3)
    res|=0x400000;
  if (b[0]==0xAB && b[2]==0xAB && b[3]==0x90 && b[7]==0x90 &&
      b[8]==0xAD && b[9]==0xDE)
    res|=0x800000;
  if (cc->token=='}' && !(cc->flags&CCF_ASM_EXPRESSIONS) && !ctrl->lst &&
      ctrl->seg_size==64 && !ctrl->local_unresolved)
    res|=0x1000000;
  InstDel(cc);
  cc=InstNew("NOP CLD RET;7",ctrl);
  cc->flags|=CCF_ASM_EXPRESSIONS;
  PrsAsmBlk(cc,CMPF_ONE_ASM_INS);
  b=ctrl->bin->body;
  if (cc->token==';' && cc->flags&CCF_ASM_EXPRESSIONS && ctrl->rip==3 &&
      b[0]==0x90 && b[1]==0xFC && b[2]==0xC3)
    res|=0x2000000;
  InstDel(cc);
  cc=InstNew("{IMPORT alpha,beta; NOP entryPoint:: NOP entryEnd:}",ctrl);
  PrsAsmBlk(cc,0);
  sym=HashFind("alpha",cc->htc.glbl_hash_table,HTT_EXPORT_SYS_SYM);
  if (sym && sym->type&HTF_IMPORT && sym->type&HTF_UNRESOLVED &&
      HashFind("beta",cc->htc.glbl_hash_table,HTT_EXPORT_SYS_SYM))
    res|=0x4000000;
  sym=HashFind("entryPoint",cc->htc.glbl_hash_table,HTT_EXPORT_SYS_SYM);
  if (sym && sym->val==1 && sym->type&HTF_EXPORT && ctrl->last_label==sym->str)
    res|=0x8000000;
  sym=HashFind("entryEnd",cc->htc.glbl_hash_table,HTT_EXPORT_SYS_SYM);
  if (sym && sym->val==2 && !(sym->type&HTF_EXPORT))
    res|=0x10000000;
  InstDel(cc);
  cc=InstNew("{MOV RAX,42 RET}",ctrl);
  PrsAsmBlk(cc,0);
  b=ctrl->bin->body;
  if (ctrl->rip==6 && b[0]==0xB8 && b[1]==42 && !b[2] && !b[3] && !b[4] && b[5]==0xC3) {
    res|=0x20000000;
    code=MAlloc(6,Fs->code_heap);
    MemCpy(code,b,6);
    if (Call(code)==42)
      res|=0x40000000;
    Free(code);
  }
  InstDel(cc);
  cc=InstNew("{MOV AX,CL}",ctrl);
  silent=Silent(TRUE);
  try {
    PrsAsmBlk(cc,0);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt==1 && !ctrl->rip)
      res|=0x80000000;
    Fs->catch_except=TRUE;
  }
  Silent(silent);
  InstDel(cc);
  cc=InstNew("{NOP nearLabel: NOP newLabel: RET}",ctrl);
  COCInit(cc);
  cc->htc.local_var_lst=CAlloc(sizeof(CHashFun));
  label=COCMiscNew(cc,CMT_GOTO_LABEL);
  label->str=StrNew("nearLabel");
  PrsAsmBlk(cc,0);
  if (label->type==CMT_ASM_LABEL && label->flags&CMF_DEFINED &&
      label->rip==1 && label->use_cnt==1)
    res|=0x100000000;
  other=COCGoToLabelFind(cc,"newLabel");
  if (other && other->type==CMT_ASM_LABEL && other->flags&CMF_DEFINED &&
      other->rip==2 && other->use_cnt==1)
    res|=0x200000000;
  ic=cc->coc.coc_head.next;
  if (ic->ic_code==4 && ic->ic_data==label && ic->next->ic_data==other &&
      cc->coc.coc_head.last==ic->next)
    res|=0x400000000;
  Free(cc->htc.local_var_lst);
  cc->htc.local_var_lst=NULL;
  COCDel(cc,&cc->coc);
  InstDel(cc);
  cc=InstNew("{MOV R9,0x1122334455667788}",ctrl);
  ctrl->rip=AOT_BIN_BLK_SIZE-3;
  PrsAsmBlk(cc,0);
  b=ctrl->bin->body+AOT_BIN_BLK_SIZE-3;
  if (ctrl->rip==AOT_BIN_BLK_SIZE+7 && b[0]==0x49 && b[1]==0xB9 && b[2]==0x88)
    res|=0x800000000;
  if (ctrl->bin->next && ctrl->bin->next->body[0]==0x77 &&
      ctrl->bin->next->body[6]==0x11 && ctrl->num_bin_U8s==ctrl->rip)
    res|=0x1000000000;
  InstDel(cc);
  if (InstBytes(ctrl,"{USE32 MOV [0x12345678],EAX}",5,0x12345678A3))
    res|=0x2000000000;
  if (InstBytes(ctrl,"{MOV I32 [32],0x1234}",10,0x12340000001605C7))
    res|=0x4000000000;
  if (InstBytes(ctrl,"{INC I64 8[R12]}",5,0x082444FF49))
    res|=0x8000000000;
  b=&inst_inline;
  if (b[0](U16)==0x8B48 && b[2]==5 && b[7](U16)==0x05C7)
    res|=0x10000000000;
  if (b[3](I32)-b[9](I32)==10 && b[13](U32)==0x1234)
    res|=0x20000000000;
  if (b[17](U32)==0x5C495449)
    res|=0x40000000000;
  if (b[21](U16)==0xC033 && b[23]==0x4D && b[24](U16)==0xC933)
    res|=0x80000000000;
  if (b[26]==0x40 && b[27](U16)==0xE08A)
    res|=0x100000000000;
  if (b[29]==0x4F && b[30](U32)==0x078D548B)
    res|=0x200000000000;
  if (b[34]==0x64 && b[35](U32)==0x08408B48)
    res|=0x400000000000;
  if (b[39](U32)==0xC3D8C80F && &inst_inline_end-b==43)
    res|=0x800000000000;
  Free(ctrl);
  "Asm inst %X DONE\n",res;
}
AsmInstProbe;
