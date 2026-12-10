Bool AsmGrammarCompile(U8 *src)
{
  Bool okay=FALSE,old_silent=Silent(TRUE);
  try {
    ExePutS2(src);
    okay=TRUE;
  } catch {
    Fs->catch_except=TRUE;
  }
  Silent(old_silent);
  return okay;
}

U8 *AsmGrammarSymbol(U8 *name)
{
  return HashVal(HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM));
}

Bool AsmGrammarAddresses(U8 *name)
{
  I64 *p=AsmGrammarSymbol(name);
  return p && p[0]==AsmGrammarSymbol("_STRCMP") &&
      p[1]==AsmGrammarSymbol("_STRICMP");
}

U0 AsmGrammarProbe()
{
  I64 checks=0;
  U8 *p,*q;
  CBlkDev *bd;
  Bool old_silent=Silent(TRUE);
  U8 *module="asm { IMPORT _STRCMP _STRICMP,;\n"
      "ASM_GRAMMAR_AOT:: DU64 _STRCMP,_STRICMP;\n}\n";
  U8 *invalid="I64i AsmGrammarBadAOT(){asm {NOP ALIGN 8,0x90} return 0;}";
  if (AsmGrammarCompile("asm { ASM_GRAMMAR_CANON:: MOV RAX,U64 [RBX+RCX] "
        "MOV RAX,U64 [RBX+8] RET }")) {
    p=AsmGrammarSymbol("ASM_GRAMMAR_CANON");
    if (p && AsmGrammarCompile("asm { ASM_GRAMMAR_ADJ:: MOV RAX,U64 [RBX RCX] "
          "MOV RAX,U64 [RBX 8] RET }")) {
      q=AsmGrammarSymbol("ASM_GRAMMAR_ADJ");
      if (q && !MemCmp(p,q,9)) checks|=1;
    }
    if (p && AsmGrammarCompile("asm { ASM_GRAMMAR_PLUS:: MOV RAX,U64 [RBX + + RCX] "
          "MOV RAX,U64 [RBX + + 8] RET }")) {
      q=AsmGrammarSymbol("ASM_GRAMMAR_PLUS");
      if (q && !MemCmp(p,q,9)) checks|=2;
    }
  }
  if (!AsmGrammarCompile("asm { ASM_GRAMMAR_BAD:: MOV RAX,U64 4[RBX+8] RET }"))
    checks|=4;
  if (!AsmGrammarCompile("I64 AsmGrammarBad(){asm {NOP ALIGN 8,0x90} return 0;}"))
    checks|=8;
  if (AsmGrammarCompile("asm { IMPORT _STRCMP _STRICMP,; "
        "ASM_GRAMMAR_JIT:: DU64 _STRCMP,_STRICMP; }") &&
      AsmGrammarAddresses("ASM_GRAMMAR_JIT")) checks|=16;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (FileWrite("B:/AsmGrammar.HC",module,StrLen(module)) &&
      !Cmp("B:/AsmGrammar.HC",,"B:/AsmGrammar.BIN.Z") &&
      Load("B:/AsmGrammar.BIN.Z",LDF_SILENT) &&
      AsmGrammarAddresses("ASM_GRAMMAR_AOT")) checks|=32;
  if (FileWrite("B:/AsmGrammarBad.HC",invalid,StrLen(invalid)) &&
      Cmp("B:/AsmGrammarBad.HC",,"B:/AsmGrammarBad.BIN.Z")) checks|=64;
  if (AsmGrammarCompile("asm { IMPORT; ASM_GRAMMAR_EMPTY:: DU8 42; }") &&
      (p=AsmGrammarSymbol("ASM_GRAMMAR_EMPTY")) && *p==42) checks|=128;
  Silent(old_silent);
  "Asm grammar %X DONE\n",checks;
}

AsmGrammarProbe;
