U0 PromptCompilerProbe()
{
  U8 *source=StrNew("IgnoredPromptSource"),*buf;
  I64 checks=0,base=TaskMemUsed,bytes,size,i;
  CCmpCtrl *cc=CmpCtrlNew(source,CCF_PMT);
  CLexFile *file=cc->lex_include_stk;

  buf=file->buf;
  if (buf && buf!=source) {
    for (i=0;i<8 && !buf[i];i++);
    if (i==8)
      checks|=1;
  }
  if (buf && buf==file->buf_ptr && buf==file->line_start &&
      buf==cc->cur_buf_ptr && file->line_num==1 && file->depth==-1)
    checks|=2;
  bytes=MSize2(buf);
  if (bytes==8+sizeof(CMemUsed) && CmpCtrlSize(cc)==MSize2(cc)+MSize2(file)+
      MSize2(file->full_name)+bytes)
    checks|=4;
  CmpCtrlDel(cc);
  if (TaskMemUsed==base && !StrCmp(source,"IgnoredPromptSource")) {
    checks|=8;
    cc=CmpCtrlNew(source,CCF_PMT|CCF_DONT_FREE_BUF);
    file=cc->lex_include_stk;
    buf=file->buf;
    bytes=MSize2(buf);
    size=CmpCtrlSize(cc);
    cc->flags&=~CCF_DONT_FREE_BUF;
    if (buf && bytes==8+sizeof(CMemUsed) && CmpCtrlSize(cc)==size+bytes)
      checks|=16;
    cc->flags|=CCF_DONT_FREE_BUF;
    CmpCtrlDel(cc);
    if (buf && TaskMemUsed==base+bytes) {
      checks|=32;
      Free(buf);
    }
    if (TaskMemUsed==base && !StrCmp(source,"IgnoredPromptSource")) {
      checks|=64;
      Free(source);
    }
  }
  "Prompt compiler %X DONE\n",checks;
}
PromptCompilerProbe;
