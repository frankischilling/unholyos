// Terry A. Davis's Kernel/Sched.HC. Use private task records for both lists.
CTask *sched_focus_seen;
I64 sched_focus_count,sched_focus_args;
U8 *sched_call_pc,*sched_focus_pc;

Bool SchedCaller(U8 *pc,U8 *name)
{
  I64 offset;
  CHash *h=FunSegFind(pc,&offset);
  return h && offset>0 && !StrCmp(h->str,name);
}

U0 SchedFocusTop(CTask *task,Bool update)
{
  I64 *bp=GetRBP,*call=*bp;
  if (task==sys_focus_task && update) {
    sched_call_pc=Caller(1);
    sched_focus_pc=Caller(2);
    if (call(U8 *)-bp(U8 *)==48 && (*call)(U8 *)-call(U8 *)==80 &&
        call[2]==EXT_WIN_TO_TOP && call[3]==2 && call[4]==task && call[5]==TRUE)
      sched_focus_args++;
    sched_focus_seen=task;
    sched_focus_count++;
  }
}

U0 TaskLinkProbe()
{
  CTask *p=CAlloc(sizeof(CTask)),*a=CAlloc(sizeof(CTask));
  CTask *b=CAlloc(sizeof(CTask)),*c=CAlloc(sizeof(CTask));
  CTask *head=(&p->next_child_task)(U8 *)-offset(CTask.next_sibling_task);
  CTask *old;
  I64 (*save)(...),bits=0,flags=GetRFlags;
  U0 (*insert)(CTask *),(*focus)();
  U8 *stk=GetRSP;
  insert=&TaskQueInsChild;
  focus=&TaskFocusNext;
  p->next_child_task=p->last_child_task=head;
  a->parent_task=b->parent_task=c->parent_task=p;
  p->gs=Gs;
  (*insert)(a);
  if (p->next_child_task==a && p->last_child_task==a &&
      a->last_sibling_task==head && a->next_sibling_task==head &&
      !a->gs && !a->hash_table && !((GetRFlags^flags)&0x200)) bits|=1;
  (*insert)(b);
  (*insert)(c);
  if (p->next_child_task==b && b->last_sibling_task==head &&
      b->next_sibling_task==c && c->last_sibling_task==b &&
      c->next_sibling_task==a && a->last_sibling_task==c &&
      p->last_child_task==a && a->next_sibling_task==head) bits|=2;
  a->next_task=b;
  b->next_task=c;
  c->next_task=a;
  b->win_inhibit=WIF_SELF_FOCUS;
  sched_focus_seen=NULL;
  sched_focus_count=sched_focus_args=0;
  CLI
  old=sys_focus_task;
  save=ext[EXT_WIN_TO_TOP];
  ext[EXT_WIN_TO_TOP]=&SchedFocusTop;
  sys_focus_task=a;
  (*focus)();
  if (sys_focus_task==c && sched_focus_seen==c && sched_focus_count==1) bits|=4;
  a->win_inhibit=WIF_SELF_FOCUS;
  (*focus)();
  if (!sys_focus_task && sched_focus_count==1) bits|=8;
  ext[EXT_WIN_TO_TOP]=NULL;
  b->win_inhibit=0;
  sys_focus_task=a;
  (*focus)();
  if (sys_focus_task==b && sched_focus_count==1 && !(GetRFlags&0x200) &&
      GetRSP==stk) bits|=16;
  sys_focus_task=old;
  ext[EXT_WIN_TO_TOP]=save;
  SetRFlags(flags);
  if (sched_focus_args==1) bits|=32;
  if (SchedCaller(sched_call_pc,"CallExtNum")) bits|=64;
  if (SchedCaller(sched_focus_pc,"TaskFocusNext")) bits|=128;
  sched_focus_seen=NULL;
  Free(c);
  Free(b);
  Free(a);
  Free(p);
  "Task links %X DONE\n",bits;
}

TaskLinkProbe;
