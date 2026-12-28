// Terry A. Davis's Compiler/PrsStmt.HC calls ExeCmdLine while Lex is
// still inside #exe. A propagated exception leaves the stream on Fs.
class CStreamContext
{
  CCmpCtrl *parent,*child;
  I64 source,kind,base,inside,depth;
  Bool propagate,okay;
};
CStreamContext *stream_ctx;
I64 stream_ctx_tags[5]={'Break','Compiler','Stream',0,'StrPrint'};
U8 *stream_ctx_fmt;
stream_ctx_fmt="%d";

I64 StreamContextCall()
{
  CStreamContext *w=stream_ctx;
  CCmpCtrl *cc=Fs->last_cc;
  CLexHashTableContext *h=cc->htc.next;
  CStreamBlk *s=cc->last_stream_blk;
  w->child=cc;
  w->inside=TaskMemUsed-w->base;
  while (h && s!=&cc->next_stream_blk && w->depth<3) {
    w->depth++;
    h=h->next;
    s=s->last;
  }
  if (h || s!=&cc->next_stream_blk || !(cc->flags&CCF_EXE_BLK) ||
      cc->last!=w->parent || cc->htc.hash_table_lst!=Fs->hash_table)
    w->depth=-1;
  switch (w->kind) {
    case 0: throw('Break',TRUE); break;
    case 1: throw('Compiler',TRUE); break;
    case 2: throw('Stream',TRUE); break;
    case 3: throw(0,TRUE); break;
    case 4: StreamPrint(stream_ctx_fmt); break;
    case 5: StreamPrint("2+5"); break;
  }
  return 42;
}

U0 StreamContextChild(CStreamContext *w)
{
  U8 *s="#exe {StreamContextCall;};";
  CCmpCtrl *cc;
  I64 value=0,tag=0,used,keep,expected;
  Bool raised=FALSE;
  if (w->source==1) s="#exe {#exe {StreamContextCall;};};";
  if (w->source==2) s="1;#exe {StreamContextCall;};";
  stream_ctx=w;
  w->parent=Fs->last_cc;
  w->base=TaskMemUsed;
  try {
    if (w->propagate)
      value=ExePutS2(s);
    else
      value=ExePutS(s);
  } catch {
    tag=Fs->except_ch;
    raised=TRUE;
    Fs->catch_except=TRUE;
  }
  used=TaskMemUsed-w->base;
  cc=Fs->last_cc;
  if (w->depth!=1+(w->source==1)) return;
  if (w->kind>=5) {
    expected=w->source==2;
    // In the nested block the outer #exe consumes the generated text.
    if (w->kind==5 && w->source!=1) expected=7;
    if (!raised && !used && cc==w->parent && Fs->title_src==TTS_TASK_NAME &&
        value==expected)
      w->okay=TRUE;
    return;
  }
  // The handler in this child and the one in ExePutS have unwound.
  // StrPrintJoin allocates its initial buffer before checking argc.
  keep=w->inside-(2-w->propagate)*(sizeof(CExcept)+sizeof(CMemUsed));
  if (w->kind==4) keep+=STR_LEN+sizeof(CMemUsed);
  if (value || used!=keep || Fs->title_src!=TTS_CUR_LEX) return;
  if (w->propagate || w->kind>=2) {
    if (raised && tag==stream_ctx_tags[w->kind] && cc==w->child && cc->htc.next &&
        cc->last_stream_blk!=&cc->next_stream_blk && cc->flags&CCF_EXE_BLK)
      w->okay=TRUE;
  } else if (!raised && cc==w->parent)
    w->okay=TRUE;
}

U0 StreamContext()
{
  I64 i,bits=0,jobs=0;
  Bool idle;
  CTask *task;
  CStreamContext w;
  for (i=0;i<42;i++) {
    MemSet(&w,0,sizeof(w));
    w.source=i/14;
    w.propagate=i/7&1;
    w.kind=i%7;
    task=Spawn(&StreamContextChild,&w,"Stream context",-1,Fs);
    if (task) {
      if (Fs==adam_task && w.kind==4) {
        // StrPrint logs through Adam. Before SrvTaskCont this caller
        // must accept the job while it waits for the child to return.
        idle=Bt(&Fs->task_flags,TASKf_IDLE);
        FlushMsgs;
        while (TaskValidate(task)) {
          LBts(&Fs->task_flags,TASKf_IDLE);
          Yield;
          jobs+=JobsHndlr(GetRFlags);
        }
        LBEqu(&Fs->task_flags,TASKf_IDLE,idle);
      } else
        DeathWait(&task);
    }
    stream_ctx=NULL;
    if (w.okay) Bts(&bits,i);
  }
  "Stream context %X DONE\n",bits;
  if (Fs==adam_task)
    "Startup stream jobs %d DONE\n",jobs;
}

StreamContext;
