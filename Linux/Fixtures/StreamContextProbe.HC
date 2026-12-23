// Exercise Terry A. Davis's Compiler/CMisc.HC and PrsStmt.HC through #exe.
I64 stream_checks;

U0 StreamWhere(U8 *dir,U8 *file,I64 bit)
{
  U8 *want="B:/StreamRoot",*name="B:/StreamRoot/Root.HC";
  if (bit==2 || bit==4) {
    want="B:/StreamTmp";
    name=blkdev.tmp_filename;
  }
  if (!StrCmp(dir,want) && !StrCmp(file,name))
    stream_checks|=bit;
  else
    "Stream got %s %s %d\n",dir,file,bit;
}

U0 StreamError()
{
  CCmpCtrl *cc=CmpCtrlNew("",CCF_DONT_FREE_BUF);
  CDrv *dv=Fs->cur_dv;
  Free(cc->lex_include_stk->full_name);
  cc->lex_include_stk->full_name=StrNew("?:/Dir%s");
  QueIns(cc,Fs->last_cc);
  try {
    StreamDir;
  } catch {
    if (Fs->except_ch=='StrPrint')
      stream_checks|=16;
    Fs->catch_except=TRUE;
  }
  try {
    Fs->cur_dv=NULL;
    StreamDir;
  } catch {
    Fs->cur_dv=dv;
    if (Fs->except_ch=='Drv')
      stream_checks|=32;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  QueRem(cc);
  CmpCtrlDel(cc);
}

U0 StreamCoord()
{
  CCmpCtrl *cc=Fs->last_cc;
  I64 lo=Fs->stk,hi=lo+sizeof(CTaskStk)+Fs->stk->stk_size;
  if (cc->flags&CCF_EXE_BLK && cc->htc.next && cc->coc.coc_next &&
      !(lo<=cc->htc.next<hi) && !(lo<=cc->coc.coc_next<hi) &&
      !(lo<=cc->last_stream_blk<hi))
    stream_checks|=64;
  StreamPrint("6*7");
}

U0 StreamPoints()
{
  CCmpCtrl *cc=CmpCtrlNew("(#exe{StreamCoord;},5);",CCF_DONT_FREE_BUF);
  CD2I32 p;
  CD3I32 q;
  QueIns(cc,Fs->last_cc);
  Lex(cc);
  if (LexD2I32(cc,&p)==&p && p.x==42 && p.y==5 && cc->token==';' &&
      cc->htc.old_flags&CCF_DONT_FREE_BUF && !cc->htc.next &&
      !cc->coc.coc_next && cc->last_stream_blk==&cc->next_stream_blk)
    stream_checks|=128;
  QueRem(cc);
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("(3,#exe{#exe{StreamPrint(\"StreamCoord;\");}},"
    "#exe{StreamPrint(\"-7\");})#exe{StreamPrint(\"99\");};",CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  Lex(cc);
  if (LexD3I32(cc,&q)==&q && q.x==3 && q.y==42 && q.z==-7)
    stream_checks|=256;
  if (cc->token==TK_I64 && cc->cur_i64==99 && Lex(cc)==';' &&
      !cc->htc.next && !cc->coc.coc_next && !(cc->flags&CCF_EXE_BLK))
    stream_checks|=512;
  QueRem(cc);
  CmpCtrlDel(cc);
}

U0 StreamSprite()
{
  CHashFun *f=HashFind("Code2SpriteElem",adam_task->hash_table,HTT_FUN);
  CSprite *(*parse)(CCmpCtrl *,I64);
  CSprite *sp;
  CCmpCtrl *cc;
  if (!f)
    return;
  parse=f->exe_addr;
  cc=CmpCtrlNew("{(1,2),#exe{StreamPrint(\"(3,4)\");}};",CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  Lex(cc);
  sp=(*parse)(cc,SPT_LINE);
  if (sp && sp->pp.x1==1 && sp->pp.y1==2 && sp->pp.x2==3 && sp->pp.y2==4 &&
      cc->token==';' && cc->htc.old_flags&CCF_DONT_FREE_BUF)
    stream_checks|=1024;
  Free(sp);
  QueRem(cc);
  CmpCtrlDel(cc);

  cc=CmpCtrlNew("{(1,2),\"a\" \"b\"#exe{StreamPrint(\"}\");};",CCF_DONT_FREE_BUF);
  QueIns(cc,Fs->last_cc);
  Lex(cc);
  sp=(*parse)(cc,SPT_TEXT);
  if (sp && !StrCmp(sp->ps.st,"ab") && cc->token==';' &&
      cc->htc.old_flags&CCF_DONT_FREE_BUF)
    stream_checks|=2048;
  Free(sp);
  QueRem(cc);
  CmpCtrlDel(cc);
}

U0 StreamContextProbe()
{
  CBlkDev *bd;
  U8 *old=blkdev.tmp_filename;
  U8 *src=
    "#define STREAM_PATH StreamWhere(__DIR__,__FILE__,2)\n"
    "StreamWhere(__DIR__,__FILE__,1);\n"
    "STREAM_PATH;\n"
    "#exe {StreamPrint(\"StreamWhere(__DIR__,__FILE__,4);\\n\");}\n"
    "StreamWhere(__DIR__,__FILE__,8);\n";
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1)
      return;
  }
  if (!IsDir("B:/StreamRoot"))
    DirMk("B:/StreamRoot");
  if (!IsDir("B:/StreamTmp"))
    DirMk("B:/StreamTmp");
  stream_checks=0;
  blkdev.tmp_filename="B:/StreamTmp/Generated.HC";
  try {
    ExePutS2(src,"B:/StreamRoot/Root.HC",CCF_CMD_LINE);
  } catch {
    PutExcept;
  }
  blkdev.tmp_filename=old;
  StreamError;
  StreamPoints;
  StreamSprite;
  "Stream context %X DONE\n",stream_checks;
}
StreamContextProbe;
