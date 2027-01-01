// Terry A. Davis's DrawCtrls and GrUpdateTaskWin leave cleanup after the hook.
CTask *dwf_owner;
CDC *dwf_dc;
I64 dwf_mode,dwf_events,dwf_draws,dwf_tasks,dwf_left,dwf_seen;
I64 dwf_heap[16][2],dwf_inner[3],dwf_outer[2];

U0 DWFAlloc(U8 *p)
{
  I64 j;
  if (!p || Fs!=dwf_owner) return;
  if ((j=dwf_events++)<16) {
    dwf_heap[j][0]=Caller(2);
    dwf_heap[j][1]=Caller(3);
  }
}

U0 DWFFree(U8 *p)
{
  I64 j;
  if (!p || Fs!=dwf_owner) return;
  if ((j=dwf_events++)<16) {
    dwf_heap[j][0]=Caller(2);
    dwf_heap[j][1]=Caller(3);
    if (p==dwf_dc) dwf_dc=NULL;
  }
}

U0 DWFDraw(CDC *dc,CCtrl *c)
{
  I64 i;
  dwf_dc=dc;
  dwf_draws++;
  if (c->win_task==Fs && dc->alias==gr.dc2 && dc->win_task==Fs &&
      Fs->win_left==dwf_left-(dwf_mode!=9) &&
      Fs->scroll_x==17*(dwf_mode!=3 && dwf_mode!=4) &&
      !Bt(&Fs->task_flags,TASKf_TASK_LOCK))
    dwf_seen|=1;
  for (i=0;i<3;i++) dwf_inner[i]=Caller(i+1);
  if (dwf_mode==2 || dwf_mode==4) throw('Control',TRUE);
}

U0 DWFTask(CTask *task,CDC *dc)
{
  dwf_dc=dc;
  dwf_tasks++;
  if (task==Fs && dc->alias==gr.dc2 && dc->win_task==task &&
      task->win_left==dwf_left && task->scroll_x==17 && sys_task_being_scrn_updated==task)
    dwf_seen|=2;
  dwf_outer[0]=Caller(1);
  dwf_outer[1]=Caller(2);
  if (dwf_mode==5) throw('TaskDrw',TRUE);
  asm {XOR EBX,EBX}
}

Bool DWFSite(I64 pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  if (h && off>0 && !StrCmp(h->str,name)) return TRUE;
  "Draw site %s %p\n",name,pc;
  return FALSE;
}

Bool DWFCase(I64 mode)
{
  CTask *task=Fs,*busy=sys_task_being_scrn_updated;
  CCtrl *c=CAlloc(sizeof(CCtrl)),*first=task->next_ctrl,*last=task->last_ctrl;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*draw=task->draw_it;
  I64 noreg caught=0;
  I64 right=task->win_right,top=task->win_top,bottom=task->win_bottom;
  I64 disp=task->display_flags,inh=task->win_inhibit;
  Bool win=3<=mode<=5,ctrl=1<=mode<=4 || mode==9,expand=mode==2 || mode==4;
  I64 events=6-2*(mode==2)+6*(mode==3)+4*(mode==4),tag=0;
  Bool ok;
  CD3I64 saved;

  if (expand) tag='Control';
  if (mode==5) tag='TaskDrw';
  dwf_left=task->win_left;
  dwf_dc=sys_task_being_scrn_updated=NULL;
  dwf_events=dwf_draws=dwf_tasks=dwf_seen=0;
  dwf_mode=mode;
  QueInit(&task->next_ctrl);
  task->win_inhibit|=WIF_SELF_DOC;
  BEqu(&task->display_flags,DISPLAYf_NO_BORDER,mode==7);
  WinScrollNull(task,&saved);
  task->scroll_x=17;
  task->draw_it=&DWFTask;
  if (mode) {
    c->win_task=task;
    if (mode!=8) c->draw_it=&DWFDraw;
    c->flags=CTRLF_BORDER|CTRLF_SHOW;
    if (mode==6) c->flags=CTRLF_BORDER;
    if (mode==8) task->win_width=-1;
    if (mode==9) c->flags=CTRLF_SHOW;
    QueIns(c,task->last_ctrl);
  }
  ext[EXT_HEAPLOG_MALLOC]=&DWFAlloc;
  ext[EXT_HEAPLOG_FREE]=&DWFFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  try {
    if (win) GrUpdateTaskWin(task);
    else DrawCtrls(task);
  } catch {
    caught=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  ok=dwf_events==events && dwf_draws==ctrl && dwf_tasks==win &&
     dwf_seen==ctrl+2*win && caught==tag &&
     (dwf_dc!=NULL)==(caught!=0) && task->scroll_x==17*(mode!=4) &&
     task->win_left==dwf_left-expand && task->win_right==right+expand &&
     task->win_top==top-expand && task->win_bottom==bottom+expand &&
     task->win_width==right-dwf_left+1+2*expand &&
     (win && caught && sys_task_being_scrn_updated==task ||
      !(win && caught) && !sys_task_being_scrn_updated);
  sys_task_being_scrn_updated=busy;
  task->draw_it=draw;
  task->next_ctrl=first;
  task->last_ctrl=last;
  task->display_flags=disp;
  task->win_inhibit=inh;
  task->win_left=dwf_left;
  task->win_right=right;
  task->win_top=top;
  task->win_bottom=bottom;
  WinDerivedValsUpdate(task);
  WinScrollRestore(task,&saved);
  if (dwf_dc) DCDel(dwf_dc);
  Free(c);
  if (!ok) {
    "Draw state %d %d %d %d %d %c\n",mode,dwf_events,dwf_draws,dwf_tasks,dwf_seen,caught;
    return FALSE;
  }
  if (win) {
    if (!(DWFSite(dwf_heap[1][0],"SysTry") && DWFSite(dwf_heap[1][1],"GrUpdateTaskWin") &&
          DWFSite(dwf_outer[0],"GrUpdateTaskWin") && DWFSite(dwf_outer[1],"DWFCase")))
      return FALSE;
    if (caught) {
      if (!DWFSite(dwf_heap[events-2][0],"throw")) return FALSE;
    } else if (!DWFSite(dwf_heap[events-2][0],"SysUntry")) return FALSE;
  }
  if (mode!=5)
    if (!(DWFSite(dwf_heap[1+5*win][0],"DCAlias") &&
          DWFSite(dwf_heap[1+5*win][1],"DrawCtrls")))
      return FALSE;
  if (!caught)
    if (!(DWFSite(dwf_heap[4+5*win][0],"DCDel") &&
          DWFSite(dwf_heap[4+5*win][1],"DrawCtrls")))
      return FALSE;
  if (!ctrl) return TRUE;
  if (win)
    if (!DWFSite(dwf_inner[1],"GrUpdateTaskWin")) return FALSE;
  return DWFSite(dwf_inner[0],"DrawCtrls") && DWFSite(dwf_inner[1+win],"DWFCase");
}

U0 DrawCtrlFrames()
{
  I64 i,bits=0;
  U8 *sp=GetRSP;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    dwf_owner=Fs;
    for (i=0;i<10;i++)
      if (DWFCase(i)) bits|=1<<i;
    dwf_owner=NULL;
  }
  POPFD
  if (sp==GetRSP) bits|=1024;
  "Draw controls %X DONE\n",bits;
}

DrawCtrlFrames;
