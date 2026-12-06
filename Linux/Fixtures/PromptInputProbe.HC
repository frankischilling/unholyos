U8 *prompt_input;
Bool prompt_registers,prompt_active;

Bool PromptRegisterPane()
{
  U8 *image=text.raw_scrn_image,*name="RAX:";
  I64 i,j,k,b,v,rev;
  for (i=0;name[i];i++) {
    U64 glyph=text.font[name[i]];
    k=41+i;
    for (j=0;j<8;j++) {
      v=glyph&255;
      rev=0;
      for (b=0;b<8;b++) {
        rev=(rev<<1)|(v&1);
        v>>=1;
      }
      if (image[k+j*text.cols]!=rev)
        return FALSE;
      glyph>>=8;
    }
  }
  return TRUE;
}

U8 *PromptInputGetStr(I64 flags)
{
  prompt_active=flags==GSF_SHIFT_ESC_EXIT &&
      Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT);
  prompt_registers=PromptRegisterPane;
  return StrNew(prompt_input);
}

U0 PromptInputProbe()
{
  I64 checks=0,screen=text.cols*text.rows*8,col=text.raw_col;
  I64 flags=text.raw_flags,old_rip,old_getstr=fp_getstr2,bytes;
  Bool old_raw=IsRaw,old_dbg=IsDbgMode,old_single=SingleUser(TRUE);
  U8 *saved=MAlloc(screen),*buf,*allocation,ret_code[16];
  CCmpCtrl *cc;
  U8 *source1="X;\x01  \t\x1F",*source2="X;                             \t\x1F";

  if (!saved) {
    SingleUser(old_single);
    "Prompt input %X DONE\n",checks;
    return;
  }
  MemCpy(saved,text.raw_scrn_image,screen);
  MemSet(ret_code,0xC3,sizeof(ret_code));

  PUSHFD
  CLI
  old_rip=Fs->rip;
  Fs->rip=ret_code;
  fp_getstr2=&PromptInputGetStr;
  Raw(TRUE);
  DbgMode(FALSE);
  text.raw_flags=0;
  text.raw_col=25*text.cols;
  MemSet(text.raw_scrn_image,0,screen);
  prompt_input=source1;
  cc=CmpCtrlNew(,CCF_PMT);
  if (LexGetChar(cc)=='X' && !StrCmp(cc->lex_include_stk->buf,"X;\x01\n"))
    checks|=1;
  if (!prompt_registers)
    checks|=2;
  if (prompt_active && !Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT))
    checks|=4;
  CmpCtrlDel(cc);

  DbgMode(TRUE);
  text.raw_col=25*text.cols;
  MemSet(text.raw_scrn_image,0,screen);
  prompt_input=source2;
  allocation=MAlloc(StrLen(source2)+3);
  bytes=MSize2(allocation);
  Free(allocation);
  cc=CmpCtrlNew(,CCF_PMT);
  if (LexGetChar(cc)=='X') {
    buf=cc->lex_include_stk->buf;
    if (!StrCmp(buf,"X;;\n"))
      checks|=8;
    if (bytes && MSize2(buf)==bytes)
      checks|=16;
  }
  if (prompt_registers && IsRaw && text.raw_col/text.cols==25)
    checks|=32;
  if (prompt_active && !Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT))
    checks|=64;
  CmpCtrlDel(cc);

  fp_getstr2=old_getstr;
  Fs->rip=old_rip;
  text.raw_flags=flags;
  text.raw_col=col;
  MemCpy(text.raw_scrn_image,saved,screen);
  DbgMode(old_dbg);
  Raw(old_raw);
  POPFD
  Free(saved);
  SingleUser(old_single);

  "Prompt input %X DONE\n",checks;
}
PromptInputProbe;
