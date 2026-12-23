// Terry A. Davis's Compiler/Asm.HC reads BINFILE before advancing the lexer.
extern U0 PrsAsmBlk(CCmpCtrl *cc,I64 cmp_flags);
extern U0 PrsBinFile(CCmpCtrl *cc);
I64 asm_context;

U0 AsmContextValue(I64 bit)
{
  CCmpCtrl *cc=Fs->last_cc;
  if (cc->htc.next->old_flags&CCF_ASM_EXPRESSIONS && cc->flags&CCF_EXE_BLK &&
      !(cc->flags&CCF_ASM_EXPRESSIONS))
    asm_context|=bit;
  StreamPrint("42");
}

U0 AsmContextBlock(CAOTCtrl *ctrl)
{
  CCmpCtrl *cc=CmpCtrlNew(
    "{DU8 #exe{AsmContextValue(1);}; MOV AL,#exe{AsmContextValue(2);} "
    "DU8 2 DUP(#exe{AsmContextValue(4);});}",CCF_DONT_FREE_BUF);
  U8 *b=ctrl->bin->body;
  cc->htc.hash_table_lst=cc->htc.local_hash_table=HashTableNew(16);
  cc->htc.local_hash_table->next=cc->htc.glbl_hash_table=HashTableNew(16);
  cc->htc.glbl_hash_table->next=cmp.asm_hash;
  cc->aotc=ctrl;
  QueIns(cc,Fs->last_cc);
  Lex(cc);
  PrsAsmBlk(cc,0);
  if (cc->token=='}' && ctrl->rip==5 && b[0]==42 && b[1]==0xB0 &&
      b[2]==42 && b[3]==42 && b[4]==42)
    asm_context|=8;
  if (cc->htc.old_flags&CCF_ASM_EXPRESSIONS && !cc->htc.next &&
      !cc->coc.coc_next && !(cc->flags&(CCF_EXE_BLK|CCF_ASM_EXPRESSIONS)))
    asm_context|=16;
  QueRem(cc);
  HashTableDel(cc->htc.local_hash_table);
  HashTableDel(cc->htc.glbl_hash_table);
  CmpCtrlDel(cc);
}

U0 AsmContextError(CAOTCtrl *ctrl,Bool bad_drv,I64 bit)
{
  CCmpCtrl *cc=CmpCtrlNew("\"?:/Bad%s\";123",CCF_DONT_FREE_BUF);
  CDrv *dv=Fs->cur_dv;
  I64 rip=ctrl->rip,error=0;
  cc->aotc=ctrl;
  Lex(cc);
  try {
    if (bad_drv)
      Fs->cur_dv=NULL;
    PrsBinFile(cc);
  } catch {
    Fs->cur_dv=dv;
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  if (cc->token==TK_STR && !StrCmp(cc->cur_str,"?:/Bad%s") &&
      ctrl->rip==rip && !cc->error_cnt &&
      (bad_drv && error=='Drv' || !bad_drv && error=='StrPrint'))
    asm_context|=bit;
  CmpCtrlDel(cc);
}

U0 AsmContextFile(CAOTCtrl *ctrl)
{
  CBlkDev *bd;
  CCmpCtrl *cc;
  U8 *b=ctrl->bin->body;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1)
      return;
  }
  if (!FileWrite("B:/AsmContext.BIN.Z","A\0B",3))
    return;
  cc=CmpCtrlNew("\"B:/AsmContext\";#exe{StreamPrint(\"73\");};",CCF_DONT_FREE_BUF);
  cc->aotc=ctrl;
  QueIns(cc,Fs->last_cc);
  Lex(cc);
  PrsBinFile(cc);
  if (ctrl->rip==8 && b[5]=='A' && !b[6] && b[7]=='B')
    asm_context|=128;
  if (cc->token==TK_I64 && cc->cur_i64==73 && cc->htc.old_flags&CCF_DONT_FREE_BUF)
    asm_context|=256;
  QueRem(cc);
  CmpCtrlDel(cc);
}

U0 AsmContextProbe()
{
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  ctrl->org=INVALID_PTR;
  ctrl->bin=CAlloc(sizeof(CAOTBinBlk));
  asm_context=0;
  AsmContextBlock(ctrl);
  AsmContextError(ctrl,FALSE,32);
  AsmContextError(ctrl,TRUE,64);
  AsmContextFile(ctrl);
  LinkedLstDel(ctrl->bin);
  Free(ctrl);
  "Asm context %X DONE\n",asm_context;
}
AsmContextProbe;
