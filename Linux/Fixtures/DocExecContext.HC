// ExeDoc in Terry A. Davis's DocTree.HC puts a document above the
// temporary lexer file. Reading the last semicolon can pop it before
// that statement runs. Keep each exception in a separate child task.
class CDocExecWatch
{
  CDoc *doc;
  CCmpCtrl *parent,*current;
  I64 mode,title_len,frames,value,tag,used;
  Bool raised;
};
CDocExecWatch *doc_watch;

I64 DocExecFrame()
{
  CDocExecWatch *w=doc_watch;
  CCmpCtrl *cc=Fs->last_cc;
  CLexFile *f=cc->lex_include_stk,*root=f->next;
  w->current=cc;
  if (cc->last==w->parent && cc->htc.hash_table_lst==Fs->hash_table &&
      cc->flags&CCF_DONT_FREE_BUF && Fs->title_src==TTS_CUR_LEX) {
    if (root) {
      if (!f->depth && f->flags&LFSF_DOC && f->doc && root->depth==-1 &&
          !root->next && !StrCmp(root->full_name,blkdev.tmp_filename) &&
          (f->doc!=w->doc)==!!(w->mode&8))
        w->frames|=1;
    } else if (f->depth==-1 && !f->doc && !(f->flags&LFSF_DOC) &&
               !StrCmp(f->full_name,blkdev.tmp_filename))
      w->frames|=2;
  }
  if (w->mode<16) {
    switch (w->mode&3) {
      case 0: throw('Break',TRUE); break;
      case 1: throw('Compiler',TRUE); break;
      case 2: throw('DocThrow',TRUE); break;
      case 3: throw(0,TRUE); break;
    }
  }
  return 42;
}

U0 DocExecChild(CDocExecWatch *w)
{
  I64 mode=w->mode,base=TaskMemUsed;
  U8 *s="DocExecFrame;;5;";
  CDoc *doc=DocNew("B:/Execution.HC");
  doc_watch=w;
  w->doc=doc;
  w->parent=Fs->last_cc;
  MemSet(Fs->task_title,'x',w->title_len);
  Fs->task_title[w->title_len]=0;
  if (mode&4) s="DocExecFrame;";
  if (mode==16) s="DocExecFrame;;DocExecFrame;";
  if (mode&8)
    DocTreeWrite(doc,"Run",FALSE,"%s",s);
  else if (mode!=17)
    DocPrint(doc,"%s",s);
  try {
    if (mode&8)
      w->value=DocTreeExe(doc,"Run");
    else
      w->value=ExeDoc(doc);
  } catch {
    w->tag=Fs->except_ch;
    w->raised=TRUE;
    Fs->catch_except=TRUE;
  }
  w->used=TaskMemUsed-base;
  if (mode<16) {
    if (Fs->title_src==TTS_CUR_LEX) w->frames|=4;
    if (mode&2) {
      if (w->raised && w->tag=='DocThrow'*!(mode&1) && Fs->last_cc==w->current)
        w->frames|=8;
    } else if (!w->raised && !w->value && Fs->last_cc==w->parent)
      w->frames|=8;
    // A tree keeps the source and executes a copy. The direct call
    // keeps the source only while the lexer is still reading it.
    if (mode&8 || !(mode&4)) {
      if (mode&2) {
        if (doc->owning_task==Fs && doc->locked_flags&1) w->frames|=16;
      } else if (!doc->owning_task && !(doc->locked_flags&1))
        w->frames|=16;
    } else if (!Bt(&Fs->task_flags,TASKf_BREAK_LOCKED))
      w->frames|=16;
  } else if (!w->raised && Fs->last_cc==w->parent && Fs->title_src==TTS_TASK_NAME) {
    if (mode==16) {
      if (w->value==42 && !w->used) w->frames|=4;
    } else if (!w->value && w->used>0 && !doc->owning_task && DocLock(doc)) {
      w->frames|=8;
      DocUnlock(doc);
    }
  }
}

I64 DocExecCase(I64 mode,I64 title_len,I64 *used)
{
  CDocExecWatch w;
  CTask *task;
  MemSet(&w,0,sizeof(w));
  w.mode=mode;
  w.title_len=title_len;
  task=Spawn(&DocExecChild,&w,"Doc execution",-1,Fs);
  if (task) DeathWait(&task);
  doc_watch=NULL;
  *used=w.used;
  return w.frames;
}

U0 DocExecContext()
{
  I64 i,bits=0,used,first,last;
  for (i=0;i<16;i++)
    if (DocExecCase(i,7,&used)==29+!!(i&4))
      Bts(&bits,i);
  if (DocExecCase(16,7,&used)==7) bits|=65536;
  if (DocExecCase(17,7,&used)==8) bits|=131072;
  DocExecCase(0,7,&first);
  DocExecCase(0,143,&last);
  if (last-first==136) bits|=262144;
  "Doc execution %X DONE\n",bits;
}

DocExecContext;
