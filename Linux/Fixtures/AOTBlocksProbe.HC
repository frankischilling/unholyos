// Linked assembler output from Terry A. Davis's Compiler/AsmLib.HC.
#ifaot
asm {
  DU8 65533 DUP(0);
_BLOCK_JUMP::
  JMP I32 _BLOCK_LANDING
}
asm {
  DU8 12 DUP(0xCC);
_BLOCK_LANDING::
  MOV RAX,42
  RET
}
import U0 AOTStoreCodeU8(CCmpCtrl *cc,U8 b);
import U0 AOTStoreCodeU32(CCmpCtrl *cc,U32 d);
import U0 AOTStoreCodeU64(CCmpCtrl *cc,U64 q);
import U0 AOTStoreCodeU8At(CCmpCtrl *cc,I64 rip,...);
import U0 AsmLineLst(CCmpCtrl *cc);
#else
asm {
_BLOCK_JUMP::
  JMP I32 _BLOCK_LANDING
  DU8 12 DUP(0xCC);
_BLOCK_LANDING::
  MOV RAX,42
  RET
}
extern U0 AOTStoreCodeU8(CCmpCtrl *cc,U8 b);
extern U0 AOTStoreCodeU32(CCmpCtrl *cc,U32 d);
extern U0 AOTStoreCodeU64(CCmpCtrl *cc,U64 q);
extern U0 AOTStoreCodeU8At(CCmpCtrl *cc,I64 rip,...);
extern U0 AsmLineLst(CCmpCtrl *cc);
#endif
_extern _BLOCK_JUMP I64 AOTBlockJump();

U0 AOTBlocksProbe()
{
  // Adam shares its heap with other tasks. CLI prevents preemption.
  PUSHFD
  CLI
  I64 res=0,used=Fs->data_heap->used_u8s,n=AOT_BIN_BLK_SIZE;
  I64 swaps=Fs->swap_cnter;
  U8 *src="Alpha\nBeta\n",*text;
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CAOTBinBlk *first,*second,*third;
  CDoc *doc,*saved;
  Bool raw;
  if (AOTBlockJump==42)
    res|=1;
  if (n==65536 && sizeof(CAOTBinBlk)==65544 && sizeof(CAOTCtrl)==329 &&
      sizeof(CAOT)==104 && sizeof(CAsmArg)==104 && sizeof(CAsmNum)==40)
    res|=2;
  if (sizeof(CAsmUnresolvedRef)==74 && sizeof(CAOTImportExport)==64 &&
      sizeof(CAOTAbsAddr)==24 && CAOTCtrl.bin==216 && CAOTCtrl.lst_col==280 &&
      CCmpCtrl.aot==304 && CCmpCtrl.aotc==448 && !cc->aot && !cc->aotc)
    res|=4;
  cc->aotc=ctrl;
  ctrl->bin=first=CAlloc(sizeof(CAOTBinBlk));
  AOTStoreCodeU8(cc,0xAB);
  AOTStoreCodeU32(cc,0xFEDCBA98);
  AOTStoreCodeU64(cc,0x0102030405060708);
  if (ctrl->rip==13 && ctrl->num_bin_U8s==13 && first->body[0]==0xAB &&
      first->body[1]==0x98 && first->body[4]==0xFE &&
      first->body[5]==8 && first->body[12]==1)
    res|=8;
  ctrl->rip=1;
  AOTStoreCodeU8(cc,0xCC);
  if (ctrl->num_bin_U8s==13 && ctrl->rip==2 && first->body[1]==0xCC)
    res|=16;
  ctrl->rip=n-3;
  AOTStoreCodeU32(cc,0x44332211);
  second=first->next;
  if (ctrl->rip==n+1 && ctrl->num_bin_U8s==n+1 && second &&
      first->body[n-3]==0x11 && first->body[n-1]==0x33 && second->body[0]==0x44)
    res|=32;
  ctrl->rip=2*n-1;
  AOTStoreCodeU64(cc,0x8877665544332211);
  third=second->next;
  if (ctrl->rip==2*n+7 && ctrl->num_bin_U8s==2*n+7 && third &&
      second->body[n-1]==0x11 && third->body[0]==0x22 && third->body[6]==0x88)
    res|=64;
  AOTStoreCodeU8At(cc,n-2,0x12,0x134,0x56,0x78);
  if (first->body[n-2]==0x12 && first->body[n-1]==0x34 &&
      second->body[0]==0x56 && second->body[1]==0x78 &&
      ctrl->rip==2*n+7 && ctrl->num_bin_U8s==2*n+7)
    res|=128;
  AOTStoreCodeU8At(cc,4*n+1,0xDE,0xAD);
  if (third->next && third->next->next && !third->next->body[n-1] &&
      !third->next->next->body[0] && third->next->next->body[1]==0xDE &&
      third->next->next->body[2]==0xAD && ctrl->num_bin_U8s==4*n+3)
    res|=256;
  AOTStoreCodeU8At(cc,5*n+10);
  if (ctrl->rip==2*n+7 && ctrl->num_bin_U8s==5*n+10 && !third->next->next->next)
    res|=512;
  doc=DocNew;
  // DocPrintPartial can yield even with interrupts disabled.
  doc->flags|=DOCF_DONT_SWAP_OUT;
  saved=Fs->put_doc;
  raw=Raw(OFF);
  Fs->put_doc=doc;
  ctrl->lst=TRUE;
  ctrl->rip=0;
  AOTStoreCodeU8(cc,0x09);
  AOTStoreCodeU32(cc,0xAABBCCDD);
  AOTStoreCodeU64(cc,0x1122334455667788);
  if (ctrl->lst_col==29)
    res|=1024;
  AOTStoreCodeU8(cc,0x42);
  if (ctrl->lst_col==3)
    res|=2048;
  ctrl->lst_col=0;
  ctrl->rip=n-4;
  AOTStoreCodeU32(cc,0x12345678);
  if (ctrl->rip==n && ctrl->lst_col==12)
    res|=4096;
  ctrl->lst_col=0;
  ctrl->rip=n-8;
  AOTStoreCodeU64(cc,0x0102030405060708);
  if (ctrl->lst_col==24 && ctrl->rip==n)
    res|=8192;
  AsmLineLst(cc);
  if (ctrl->lst_last_lfn==cc->lex_include_stk && !ctrl->lst_last_line &&
      ctrl->lst_last_rip==n)
    res|=16384;
  AsmLineLst(cc);
  if (ctrl->lst_last_line==src)
    res|=32768;
  cc->lex_include_stk->line_start=src+6;
  AsmLineLst(cc);
  if (!ctrl->lst_col && ctrl->lst_last_line==src+6)
    res|=65536;
  ctrl->lst=FALSE;
  AsmLineLst(cc);
  Fs->put_doc=saved;
  Raw(raw);
  text=DocSave(doc);
  if (!ctrl->lst_last_line && StrMatch("09 AABBCCDD 1122334455667788",text))
    res|=131072;
  if (StrMatch("78 56 34 12",text) && StrMatch("00010000 Alpha",text))
    res|=262144;
  Free(text);
  DocDel(doc);
  LinkedLstDel(ctrl->bin);
  Free(ctrl);
  CmpCtrlDel(cc);
  if (Fs->data_heap->used_u8s==used && Fs->swap_cnter==swaps)
    res|=524288;
  POPFD
  "Assembler blocks %X DONE\n",res;
}
AOTBlocksProbe;
