// Terry A. Davis's Kernel/Job.HC. The heap logger runs inside the
// public command, before the job arrives on its servant's queue.
CTask *jt_task;
Bool jt_first_three;
I64 jt_count,jt_action[40],jt_pc[40][10];
U8 *jt_p[40];

U0 JtSave(U8 *p,I64 action)
{
  I64 i,j;
  if (Fs==jt_task && jt_count<40) {
    // Ignore the temporary parser objects after the three outer buffers.
    if (jt_first_three && jt_count>=3 &&
        (action || p!=jt_p[0] && p!=jt_p[1] && p!=jt_p[2])) return;
    j=jt_count++;
    jt_action[j]=action;
    jt_p[j]=p;
    for (i=0;i<10;i++) jt_pc[j][i]=Caller(i+1);
  }
}

U0 JtAlloc(U8 *p)
{
  JtSave(p,1);
}

U0 JtFree(U8 *p)
{
  JtSave(p,0);
}

U8 *JtName(I64 j,I64 i)
{
  I64 off;
  CHash *h=FunSegFind(jt_pc[j][i],&off);
  if (h && h->str && off>0) return h->str;
  return "?";
}

Bool JtSite(I64 j,I64 i,U8 *name)
{
  return j<jt_count && !StrCmp(JtName(j,i),name);
}

Bool JtEntry(I64 j,U8 *path,U8 *caller="JtOne")
{
  U8 buf[192];
  I64 i;
  if (j>=jt_count || jt_action[j] && !JtSite(j,1,"MAlloc") ||
      !jt_action[j] && !JtSite(j,1,"Free"))
    return FALSE;
  *buf=0;
  for (i=2;i<10;i++) {
    if (JtSite(j,i,caller))
      return !StrCmp(buf,path);
    if (StrLen(buf)+StrLen(JtName(j,i))+2>sizeof(buf))
      return FALSE;
    if (i>2) CatPrint(buf," ");
    CatPrint(buf,"%s",JtName(j,i));
  }
  return FALSE;
}

Bool JtPair(I64 j,U8 *name)
{
  U8 a[80],b[80];
  StrPrint(a,"CAlloc ACAlloc %s",name);
  StrPrint(b,"StrNew AStrNew %s",name);
  return JtEntry(j,a) && JtEntry(j+1,b);
}

Bool JtInput(I64 mode)
{
  U8 *entry,*path,a[128];
  I64 i;
  if (mode==13)
    return jt_count==2 && JtEntry(0,"StrPrintJoin InStr") &&
           JtEntry(1,"InStr") && jt_p[0]==jt_p[1];
  if (mode==14)
    return jt_count==4 && JtEntry(0,"ExtDft InFile") &&
           JtEntry(1,"StrPrintJoin InStr InFile") && JtEntry(2,"InStr InFile") &&
           JtEntry(3,"InFile") && jt_p[0]==jt_p[3] && jt_p[1]==jt_p[2];
  if (mode==15)
    return jt_count==5 && JtEntry(0,"StrPrintJoin In") &&
           JtEntry(1,"StrNew AStrNew In") && JtEntry(2,"StrPrintJoin InStr In") &&
           JtEntry(3,"InStr In") && JtEntry(4,"In") &&
           jt_p[0]==jt_p[4] && jt_p[2]==jt_p[3];
  if (jt_count!=6) return FALSE;
  for (i=0;i<3;i++)
    if (!jt_action[i] || jt_action[5-i] || !jt_p[i] || jt_p[i]!=jt_p[5-i])
      return FALSE;
  if (mode==18)
    return JtEntry(0,"StrPrintJoin InStr") &&
           JtEntry(1,"StrPrintJoin ExePrint InStr") &&
           JtEntry(2,"CAlloc CmpCtrlNew ExePutS ExePrint InStr") &&
           JtEntry(3,"CmpCtrlDel ExePutS ExePrint InStr") &&
           JtEntry(4,"ExePrint InStr") && JtEntry(5,"InStr");
  if (mode==16) {
    entry="ExePrint";
    path="ExePutS ExePrint";
  } else {
    entry="ExePrint2";
    path="ExePutS2 ExePrint2";
  }
  StrPrint(a,"StrPrintJoin %s",entry);
  if (!JtEntry(0,a) || !JtEntry(5,entry)) return FALSE;
  StrPrint(a,"CAlloc CmpCtrlNew %s",path);
  if (!JtEntry(1,a)) return FALSE;
  StrPrint(a,"CAlloc LexFilePush CmpCtrlNew %s",path);
  if (!JtEntry(2,a)) return FALSE;
  StrPrint(a,"LexFilePop CmpCtrlDel %s",path);
  if (!JtEntry(3,a)) return FALSE;
  StrPrint(a,"CmpCtrlDel %s",path);
  return JtEntry(4,a);
}

Bool JtCheck(I64 mode)
{
  U8 *name,a[128],b[128];
  I64 j;
  if (mode>=13) return JtInput(mode);
  if (mode<=1) {
    name="TaskExe";
    if (mode) name="TaskText";
    return jt_count==2 && JtPair(0,name);
  }
  if (mode<=4 || mode==12) {
    name="";
    if (mode==3) name=" PostMsg";
    if (mode==4) name=" PostMsg PostMsgWait";
    if (mode==12) name=" PostMsg Msg";
    StrPrint(a,"CAlloc ACAlloc TaskMsg%s",name);
    StrPrint(b,"CAlloc ACAlloc TaskMsg TaskMsg%s",name);
    return jt_count==2 && JtEntry(0,a) && JtEntry(1,b);
  }
  if (mode==10)
    return jt_count==2 && !jt_action[0] && !jt_action[1] &&
           JtEntry(0,"JobDel") && JtEntry(1,"JobDel");
  if (mode==11) {
    for (j=0;j<4;j++)
      if (jt_action[j] || !JtEntry(j,"JobDel JobQueDel")) return FALSE;
    return jt_count==4;
  }
  name="XTalk";
  if (mode==6) name="XTalkWait";
  if (mode==7) name="XTalkStr";
  if (mode==8) name="XTalkStrWait";
  StrPrint(a,"StrPrintJoin %s",name);
  if (!JtEntry(0,a))
    return FALSE;
  StrPrint(b,"TaskText %s",name);
  if (mode==7 || mode==8)
    return jt_count==4 && JtPair(1,b) && JtEntry(3,name) && jt_p[3]==jt_p[0];
  StrPrint(a,"StrNew AStrNew %s",name);
  if (!JtEntry(1,a))
    return FALSE;
  StrPrint(a,"StrPrintJoin MStrPrint %s",name);
  if (!JtEntry(2,a))
    return FALSE;
  StrPrint(a,"StrNew MStrPrint %s",name);
  if (!JtEntry(3,a))
    return FALSE;
  StrPrint(a,"MStrPrint %s",name);
  if (!JtEntry(4,a) || jt_p[4]!=jt_p[2])
    return FALSE;
  j=5;
  if (mode!=9) {
    if (!JtPair(j,b))
      return FALSE;
    j+=2;
  }
  return jt_count==j+2 && JtEntry(j,name) && JtEntry(j+1,name) &&
         jt_p[j]==jt_p[3] && jt_p[j+1]==jt_p[0];
}

Bool JtOne(I64 mode)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  CTask *t=CAlloc(sizeof(CTask));
  CJob *job,*other,*head=&t->srv_ctrl.next_waiting;
  U0 (*drop)(CJob *);
  CTask *last,*popup;
  Bool filter;
  I64 j,sp=GetRSP;
  Bool ok,shared;
  U8 *str;
  // Queue text without starting a second keyboard reader. TaskWait
  // sees this task at the head of the filter chain.
  t->task_signature=TASK_SIGNATURE_VAL;
  t->addr=t;
  t->gs=Gs;
  t->last_input_filter_task=Fs;
  t->next_input_filter_task=t;
  QueInit(head);
  if (mode==10 || mode==11) {
    job=CAlloc(sizeof(CJob));
    job->aux_str=str=StrNew("JT");
    if (mode==11) {
      drop=HashVal(HashFind("JobQueDel",Fs->hash_table,HTT_EXPORT_SYS_SYM));
      other=CAlloc(sizeof(CJob));
      QueIns(job,head);
      QueIns(other,job);
    }
  }
  jt_first_three=mode>=16;
  jt_count=0;
  jt_task=Fs;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&JtAlloc;
    ext[EXT_HEAPLOG_FREE]=&JtFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (mode) {
      case 0: TaskExe(t,NULL,"6*7;",0); break;
      case 1: TaskText(t,NULL,"6*7;",0); break;
      case 2: TaskMsg(t,NULL,MSG_KEY_DOWN_UP,'X',0,0); break;
      case 3: PostMsg(t,MSG_KEY_DOWN_UP,'X',0); break;
      case 4: PostMsgWait(t,MSG_KEY_DOWN_UP,'X',0); break;
      case 5: XTalk(t,"J%d",42); break;
      case 6: XTalkWait(t,"J%d",42); break;
      case 7: XTalkStr(t,"J%d",42); break;
      case 8: XTalkStrWait(t,"J%d",42); break;
      case 9: XTalk(NULL,"J%d",42); break;
      case 10: JobDel(job); break;
      case 11: (*drop)(head); break;
      case 12:
        last=Fs->last_input_filter_task;
        Fs->last_input_filter_task=t;
        filter=LBts(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
        Msg(MSG_KEY_DOWN_UP,'X',0);
        if (!filter) LBtr(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
        Fs->last_input_filter_task=last;
        break;
      case 13: case 14: case 15:
        // A popup rejects TaskText without creating a keyboard reader.
        popup=Fs->popup_task;
        Fs->popup_task=Fs;
        if (mode==13) InStr("I%d",42);
        if (mode==14) InFile("IfMissing");
        if (mode==15) In("I%d",42);
        Fs->popup_task=popup;
        break;
      case 16: ExePrint("%d;",42); break;
      case 17: ExePrint2("%d;",42); break;
      case 18:
        filter=LBts(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
        InStr("%d;",42);
        if (!filter) LBtr(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
        break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  jt_task=NULL;
  ok=sp==GetRSP && JtCheck(mode);
  if ((mode==10 || mode==11) && (jt_p[0]!=str || jt_p[1]!=job))
    ok=FALSE;
  if (mode==11 && (jt_p[2] || jt_p[3]!=other ||
                   head->next!=head || head->last!=head))
    ok=FALSE;
  if (mode==12 && (head->next==head || head->next->msg_code!=MSG_KEY_DOWN ||
      head->last->msg_code!=MSG_KEY_UP || !Bt(&head->next->flags,JOBf_DONT_FILTER)))
    ok=FALSE;
  // The filter normally frees the shared text. A rejected XTalk
  // leaves it allocated as well. Reclaim it after observing the call.
  if ((mode==5 || mode==6 || mode==9 || mode==15) && JtSite(1,3,"AStrNew")) {
    shared=TRUE;
    for (j=2;j<jt_count;j++)
      if (!jt_action[j] && jt_p[j]==jt_p[1])
        shared=FALSE;
    if (shared) Free(jt_p[1]);
  }
  while (head->next!=head) {
    job=head->next;
    QueRem(job);
    JobDel(job);
  }
  Free(t);
  return ok;
}

I64 jt_bits,jt_queue[2][4];
CTask *jt_filter;

I64 jt_finished;
U0 JtFinished()
{
  CTask *srv=Fs->parent_task;
  jt_finished=1;
  if (Fs==jt_filter && Bt(&Fs->task_flags,TASKf_INPUT_FILTER_TASK))
    jt_finished|=2;
  if (Fs->last_input_filter_task==srv) jt_finished|=4;
  if (Fs->next_input_filter_task==srv) jt_finished|=8;
  if (srv->next_input_filter_task==srv && srv->last_input_filter_task==srv &&
      !Bt(&srv->task_flags,TASKf_FILTER_INPUT))
    jt_finished|=16;
  Exit;
}

U0 JtFilter(I64 n)
{
  I64 i;
  for (i=0;i<4;i++) jt_queue[n][i]=Caller(i+2);
  if (!n) {
    jt_filter=Fs;
    jt_bits=1;
    throw('IfTest',TRUE);
  }
  if (jt_filter==Fs && Bt(&Fs->task_flags,TASKf_INPUT_FILTER_TASK))
    jt_bits|=2;
  Fs->task_end_cb=&JtFinished;
}

Bool JtQueue()
{
  I64 i,j,off;
  CHash *h;
  CJob *a,*b;
  U8 *names[4];
  names[0]="ExeCmdLine";
  names[1]="ExePutS";
  names[2]="ExePrint";
  names[3]="InputFilterTask";
  jt_filter=NULL;
  jt_finished=jt_bits=0;
  // Both requests must be on the queue before the filter starts.
  PUSHFD
  CLI
  a=TaskText(Fs,NULL,"JtFilter(0);",0);
  b=TaskText(Fs,NULL,"JtFilter(1);",0);
  POPFD
  while (Fs->next_input_filter_task!=Fs) Yield;
  while (jt_filter && TaskValidate(jt_filter)) Yield;
  if (!a || !b || jt_bits!=3 || jt_finished!=0x1F ||
      Fs->last_input_filter_task!=Fs || Bt(&Fs->task_flags,TASKf_FILTER_INPUT))
    return FALSE;
  for (j=0;j<2;j++)
    for (i=0;i<4;i++) {
      h=FunSegFind(jt_queue[j][i],&off);
      if (!h || !h->str || off<=0 || StrCmp(h->str,names[i])) return FALSE;
    }
  return TRUE;
}

Bool JtRead(I64 mode)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  CTask *t=CAlloc(sizeof(CTask)),*p=CAlloc(sizeof(CTask)),*q;
  CJob *head;
  I64 j,sp=GetRSP,a=-1,b=-1,res=-1,n=2;
  U8 *path="JobDel ScanMsg";
  Bool ok=FALSE;
  t->task_signature=p->task_signature=TASK_SIGNATURE_VAL;
  t->addr=t;
  p->addr=p;
  t->gs=p->gs=Gs;
  QueInit(&t->srv_ctrl.next_waiting);
  QueInit(&p->srv_ctrl.next_waiting);
  q=t;
  if (mode>=4) q=Fs;
  head=&q->srv_ctrl.next_waiting;
  PUSHFD
  CLI
  // Only the character and key functions need the current task's queue.
  if (q==Fs) FlushMsgs;
  if (!mode) {
    t->win_inhibit=WIF_SELF_KEY_DESC;
    TaskMsg(q,NULL,MSG_CMD,1,2,1<<JOBf_DONT_FILTER);
    TaskMsg(q,NULL,MSG_KEY_DOWN,32,SCF_KEY_DESC|57,1<<JOBf_DONT_FILTER);
  }
  if (mode!=10) {
    if (mode==4)
      TaskMsg(q,NULL,MSG_KEY_DOWN,0,42,1<<JOBf_DONT_FILTER);
    else
      TaskMsg(q,NULL,MSG_KEY_DOWN,'A',30,1<<JOBf_DONT_FILTER);
  }
  if (mode==5)
    TaskMsg(q,NULL,MSG_KEY_UP,0,42|SCF_KEY_UP,1<<JOBf_DONT_FILTER);
  if (mode==1 || mode==2 || mode==5)
    TaskMsg(q,NULL,MSG_KEY_UP,'A',30|SCF_KEY_UP,1<<JOBf_DONT_FILTER);
  if (mode==2) {
    t->popup_task=p;
    p->parent_task=t;
  }
  jt_count=0;
  jt_first_three=FALSE;
  jt_task=Fs;
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&JtAlloc;
    ext[EXT_HEAPLOG_FREE]=&JtFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (mode) {
      case 0: res=ScanMsg(&a,&b,1<<MSG_KEY_DOWN,t); break;
      case 1: res=FlushMsgs(t); break;
      case 2: res=GetMsg(&a,&b,1<<MSG_KEY_UP,p); break;
      case 3: res=ScanMsg(&a,&b,1<<MSG_KEY_UP,t); break;
      case 4: case 5: res=ScanChar; break;
      case 6: case 10: res=ScanKey(&a,&b); break;
      case 7: res=GetKey(&b); break;
      case 8: res=GetChar(&b,FALSE); break;
      case 9: res=ScanMsg; break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  ok=head->next==head && head->last==head && !(GetRFlags&0x200);
  POPFD
  ok=ok && sp==GetRSP;
  jt_task=NULL;
  switch (mode) {
    case 0: n=6;ok=ok && res==MSG_KEY_DOWN && a=='A' && b==30; break;
    case 1:
      path="JobDel ScanMsg FlushMsgs";
      n=4;
      ok=ok && res==2;
      break;
    case 2:
      path="JobDel ScanMsg ScanMsg GetMsg";
      n=4;
      ok=ok && res==MSG_KEY_UP && a=='A' && b==(30|SCF_KEY_UP);
      break;
    case 3: ok=ok && !res && !a && !b; break;
    case 4: path="JobDel ScanMsg ScanChar";ok=ok && !res; break;
    case 5:
      path="JobDel ScanMsg ScanChar";
      n=6;
      ok=ok && res=='A';
      break;
    case 6: path="JobDel ScanMsg ScanKey";ok=ok && res && a=='A' && b==30; break;
    case 7: path="JobDel ScanMsg ScanKey GetKey";ok=ok && res=='A' && b==30; break;
    case 8: path="JobDel ScanMsg ScanKey GetKey GetChar";ok=ok && res=='A' && b==30; break;
    case 9: ok=ok && res==MSG_KEY_DOWN; break;
    case 10: n=0;ok=ok && !res && !a && !b; break;
  }
  if (jt_count!=n) ok=FALSE;
  for (j=0;j<jt_count;j++) {
    if (mode==5 && j==2) path="JobDel ScanMsg GetMsg ScanChar";
    if (jt_action[j] || !JtEntry(j,path,"JtRead")) ok=FALSE;
  }
  Free(p);
  Free(t);
  return ok;
}

I64 jt_dispatch[8];

I64 JtCallback(I64 mode)
{
  I64 i;
  // The text job has a temporary compiled statement below ExeCmdLine.
  for (i=0;i<8;i++)
    jt_dispatch[i]=Caller(i+1+!(mode&2));
  if (mode&1) throw('JobTag',TRUE);
  return 42;
}

Bool JtDispatch(I64 mode)
{
  CJob *j;
  CHash *h;
  U8 *src,*names[8];
  I64 i,n=0,off,res=-1,expected=42,flags=GetRFlags,a=0,b=0;
  Bool ok;
  if (mode&2) {
    j=CAlloc(sizeof(CJob));
    j->job_code=JOBT_CALL;
    j->ctrl=&Fs->srv_ctrl;
    j->addr=&JtCallback;
    j->fun_arg=mode;
    PUSHFD
    CLI
    QueIns(j,&Fs->srv_ctrl.next_waiting);
    POPFD
  } else {
    src=MStrPrint("JtCallback(%d);",mode);
    j=TaskExe(Fs,NULL,src,1<<JOBf_HIGHEST_PRIORITY);
    Free(src);
    if (!j) return FALSE;
    names[n++]="ExeCmdLine";
    names[n++]="ExePutS";
    names[n++]="ExePrint";
  }
  names[n++]="JobRunOne";
  names[n++]="JobsHndlr";
  j->res=123;
  MemSet(jt_dispatch,0,sizeof(jt_dispatch));
  if (mode&4) {
    names[n++]="ScanMsg";
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,'A',30,0);
    ok=ScanMsg(&a,&b,1<<MSG_KEY_DOWN)==MSG_KEY_DOWN && a=='A' && b==30;
  } else
    ok=JobsHndlr(flags)==1;
  names[n++]="JtDispatch";
  if (mode&1) expected=123;
  if (!JobResScan(j,&res) || res!=expected || (GetRFlags^flags)&0x200)
    return FALSE;
  for (i=0;i<n;i++) {
    h=FunSegFind(jt_dispatch[i],&off);
    if (!h || !h->str || off<=0 || StrCmp(h->str,names[i])) return FALSE;
  }
  return ok;
}

Bool JtResult(I64 mode)
{
  CJobCtrl ctrl,*queue=&ctrl;
  CJob *j=CAlloc(sizeof(CJob)),*rqst=j;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U8 *aux=StrNew("Result"),*path="JobDel JobResScan";
  I64 i,sp=GetRSP,res=-1;
  Bool ok=FALSE;
  QueInit(&ctrl.next_done);
  QueInit(&ctrl.next_waiting);
  ctrl.flags=0;
  if (mode>=2) {
    queue=&Fs->srv_ctrl;
    rqst=NULL;
  }
  j->ctrl=queue;
  j->aux_str=aux;
  jt_count=0;
  jt_first_three=FALSE;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) &&
      queue->next_done==&queue->next_done) {
    if (mode==4) {
      path="JobDel JobRunOne JobsHndlr";
      j->flags=1<<JOBf_FREE_ON_COMPLETE;
      j->job_code=JOBT_CALL;
      j->addr=&JtCallback;
      j->fun_arg=2;
      QueIns(j,&queue->next_waiting);
    } else {
      j->res=42;
      j->flags=1<<JOBf_DONE;
      QueIns(j,&queue->next_done);
    }
    jt_task=Fs;
    ext[EXT_HEAPLOG_MALLOC]=&JtAlloc;
    ext[EXT_HEAPLOG_FREE]=&JtFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    if (mode==4)
      ok=JobsHndlr(GetRFlags)==1;
    else if (mode&1) {
      path="JobDel JobResScan JobResGet";
      ok=JobResGet(rqst)==42;
    } else
      ok=JobResScan(rqst,&res) && res==42;
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    jt_task=NULL;
    ok=ok && !(GetRFlags&0x200) && queue->next_done==&queue->next_done &&
       queue->last_done==&queue->next_done && !Bt(&queue->flags,JOBCf_LOCKED);
  } else
    JobDel(j);
  POPFD
  i=jt_count-2;
  if (!ok || sp!=GetRSP || i<0) return FALSE;
  return jt_p[i]==aux && jt_p[i+1]==j && !jt_action[i] && !jt_action[i+1] &&
         JtEntry(i,path,"JtResult") && JtEntry(i+1,path,"JtResult");
}

Bool JtLog(I64 mode)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U8 *name="",prefix[128];
  I64 sp=GetRSP,tag=0,res=0,i,j;
  if (Fs==adam_task || Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return FALSE;
  if (mode==5 || mode==6) FlushMsgs;
  jt_first_three=FALSE;
  jt_task=Fs;
  jt_count=0;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&JtAlloc;
    ext[EXT_HEAPLOG_FREE]=&JtFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (mode) {
      case 0: res=Adam("%d;",42); break;
      case 1: AdamLog("Log%d",42); break;
      case 2: AdamErr("Err%d",42); break;
      case 3: throw('LogTry'); break;
      case 4: throw('Quiet',TRUE); break;
      case 5: Break; break;
      case 6:
        BreakLock;
        LBts(&Fs->task_flags,TASKf_PENDING_BREAK);
        BreakUnlock;
        break;
      case 7: throw('Report',TRUE); break;
      case 8: Free(DirNameAbs("Q:/X%u")); break;
      case 9: StrScan("43","%d"); break;
      case 10: Define("JtUndefined"); break;
      case 11: StrPrint(prefix,"%*d"); break;
    }
  } catch {
    Fs->catch_except=TRUE;
    tag=Fs->except_ch;
    if (mode==7) PutExcept;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  jt_task=NULL;
  if (GetRSP!=sp || !jt_count) return FALSE;
  if (mode==8)
    return tag=='StrPrint' &&
        JtEntry(9,"StrPrintJoin AdamLog throw StrPrintJoin CatPrint DirNameAbs","JtLog");
  if (mode==9)
    return tag=='Scan' && JtEntry(0,"StrScan","JtLog") &&
        JtEntry(1,"StrPrintJoin AdamLog throw StrScan","JtLog");
  if (mode==10)
    return tag=='UndefDef' && JtEntry(0,"StrPrintJoin Print UndefinedDefine Define","JtLog");
  if (mode==11)
    return tag=='StrPrint' &&
        JtEntry(0,"StrPrintJoin AdamLog throw StrPrintJoin StrPrint","JtLog");
  if (mode==7)
    return tag=='Report' && JtEntry(0,"StrPrintJoin Print PutExcept","JtLog");
  if (!JtEntry(jt_count-1,"SysUntry","JtLog")) return FALSE;
  if (mode==5 || mode==6) {
    if (tag!='Break' || jt_count<9 || jt_count>33) return FALSE;
    if (mode==5)
      return JtEntry(0,"StrPrintJoin AdamLog throw Break","JtLog") &&
             JtEntry(jt_count-2,"AdamLog throw Break","JtLog");
    return JtEntry(0,"StrPrintJoin AdamLog throw Break BreakUnlock","JtLog") &&
           JtEntry(jt_count-2,"AdamLog throw Break BreakUnlock","JtLog");
  }
  if (mode==4) return tag=='Quiet' && jt_count==1;
  if (mode<3 && tag || mode==3 && tag!='LogTry') return FALSE;

  // The job owns the second and third allocations in Adam. JobDel
  // releases the copied text first. Adam still owns its format buffer.
  switch (mode) {
    case 0:
      if (res!=42 || jt_count!=7) return FALSE;
      j=0;
      break;
    case 1:
      if (jt_count!=9 || !JtEntry(0,"StrPrintJoin AdamLog","JtLog") ||
          !JtEntry(7,"AdamLog","JtLog") || jt_p[7]!=jt_p[0]) return FALSE;
      j=1; name=" AdamLog";
      break;
    case 2:
      if (jt_count!=13 || !JtEntry(0,"StrPrintJoin AdamErr","JtLog") ||
          !JtEntry(1,"StrPrintJoin MStrPrint AdamErr","JtLog") ||
          !JtEntry(2,"StrNew MStrPrint AdamErr","JtLog") ||
          !JtEntry(3,"MStrPrint AdamErr","JtLog") || jt_p[3]!=jt_p[1] ||
          !JtEntry(10,"AdamErr","JtLog") || jt_p[10]!=jt_p[2] ||
          !JtEntry(11,"AdamErr","JtLog") || jt_p[11]!=jt_p[0]) return FALSE;
      j=4; name=" AdamErr";
      break;
    case 3:
      if (jt_count<9 || !JtEntry(0,"StrPrintJoin AdamLog throw","JtLog") ||
          !JtEntry(jt_count-2,"AdamLog throw","JtLog") ||
          jt_p[jt_count-2]!=jt_p[0]) return FALSE;
      j=jt_count-8;
      if (j<1 || j>25 || (j-1)%4) return FALSE;
      for (i=1;i<j;i+=4)
        if (!JtEntry(i,"StrPrintJoin MStrPrint StrPrintFunSeg StrPrintJoin AdamLog throw","JtLog") ||
            !JtEntry(i+1,"StrNew MStrPrint StrPrintFunSeg StrPrintJoin AdamLog throw","JtLog") ||
            jt_p[i+2]!=jt_p[i] || jt_p[i+3]!=jt_p[i+1]) return FALSE;
      name=" AdamLog throw";
      break;
  }
  StrPrint(prefix,"StrPrintJoin Adam%s",name);
  if (!JtEntry(j,prefix,"JtLog")) return FALSE;
  StrPrint(prefix,"CAlloc ACAlloc TaskExe Adam%s",name);
  if (!JtEntry(j+1,prefix,"JtLog")) return FALSE;
  StrPrint(prefix,"StrNew AStrNew TaskExe Adam%s",name);
  if (!JtEntry(j+2,prefix,"JtLog")) return FALSE;
  StrPrint(prefix,"JobDel JobResScan Adam%s",name);
  if (!JtEntry(j+3,prefix,"JtLog") || !JtEntry(j+4,prefix,"JtLog")) return FALSE;
  StrPrint(prefix,"Adam%s",name);
  return JtEntry(j+5,prefix,"JtLog") && jt_p[j]==jt_p[j+5] &&
         jt_p[j+1]==jt_p[j+4] && jt_p[j+2]==jt_p[j+3];
}

Bool JtSpawnPath(I64 j,U8 *tail)
{
  I64 i;
  U8 path[128];
  for (i=0;i<7;i++) {
    switch (i) {
      case 0: StrCpy(path,"CAlloc"); break;
      case 1: StrCpy(path,"CAlloc ACAlloc HeapCtrlInit"); break;
      case 2: StrCpy(path,"MAllocAligned TaskInit"); break;
      case 3:
      case 4: StrCpy(path,"CAlloc HashTableNew TaskInit"); break;
      case 5: StrCpy(path,"TaskStkNew TaskInit"); break;
      case 6: StrCpy(path,"StrNew TaskInit"); break;
    }
    CatPrint(path," Spawn %s",tail);
    if (!JtEntry(j+i,path,"JtTerminal")) return FALSE;
  }
  return TRUE;
}

Bool JtTerminal(I64 mode)
{
  CTask *task=NULL,*child=NULL;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],name[96];
  I64 sp=GetRSP,res=0,j;
  Bool ok=FALSE;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return FALSE;
  jt_first_three=FALSE;
  jt_task=Fs;
  jt_count=0;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&JtAlloc;
    ext[EXT_HEAPLOG_FREE]=&JtFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (mode) {
      case 0: task=User; break;
      case 1: task=User("%d;\n",19); break;
      case 2: res=PopUp("3*7;",Fs,&child); break;
      case 3: res=PopUpPrint("%d+2;",41); break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ok=TRUE;
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  jt_task=NULL;
  if (task) {
    TaskWait(task);
    ok=ok && TaskValidate(task);
    Kill(task);
  }
  if (!ok || GetRSP!=sp || child || Fs->popup_task) return FALSE;
  if (mode<2) {
    if (!task || !JtSpawnPath(0,"User")) return FALSE;
    if (!mode) return jt_count==7;
    return jt_count==25 && JtEntry(7,"StrPrintJoin User","JtTerminal") &&
      JtEntry(8,"StrPrintJoin XTalk User","JtTerminal") &&
      JtEntry(9,"StrNew AStrNew XTalk User","JtTerminal") &&
      JtEntry(10,"StrPrintJoin MStrPrint XTalk User","JtTerminal") &&
      JtEntry(11,"StrNew MStrPrint XTalk User","JtTerminal") &&
      JtEntry(12,"MStrPrint XTalk User","JtTerminal") && jt_p[10]==jt_p[12] &&
      JtEntry(13,"CAlloc ACAlloc TaskText XTalk User","JtTerminal") &&
      JtEntry(14,"StrNew AStrNew TaskText XTalk User","JtTerminal") &&
      JtSpawnPath(15,"TaskText XTalk User") &&
      JtEntry(22,"XTalk User","JtTerminal") && jt_p[11]==jt_p[22] &&
      JtEntry(23,"XTalk User","JtTerminal") && jt_p[8]==jt_p[23] &&
      JtEntry(24,"User","JtTerminal") && jt_p[7]==jt_p[24];
  }
  j=0;
  if (mode==2) {
    if (res!=21 || jt_count!=11 || !JtSpawnPath(0,"PopUp")) return FALSE;
  } else {
    if (res!=43 || jt_count!=13 || !JtSpawnPath(1,"PopUp PopUpPrint") ||
        !JtEntry(0,"StrPrintJoin PopUpPrint","JtTerminal") ||
        !JtEntry(12,"PopUpPrint","JtTerminal") || jt_p[0]!=jt_p[12]) return FALSE;
    j=1;
  }
  StrCpy(name,"CAlloc ACAlloc TaskExe PopUp");
  if (j) CatPrint(name," PopUpPrint");
  if (!JtEntry(j+7,name,"JtTerminal")) return FALSE;
  StrCpy(name,"StrNew AStrNew TaskExe PopUp");
  if (j) CatPrint(name," PopUpPrint");
  if (!JtEntry(j+8,name,"JtTerminal")) return FALSE;
  StrCpy(name,"JobDel JobResScan PopUp");
  if (j) CatPrint(name," PopUpPrint");
  return JtEntry(j+9,name,"JtTerminal") && JtEntry(j+10,name,"JtTerminal") &&
         jt_p[j+8]==jt_p[j+9] && jt_p[j+7]==jt_p[j+10];
}

U0 JtLogCases(I64 *bits)
{
  I64 i;
  for (i=0;i<12;i++)
    if (JtLog(i)) *bits|=1<<(i+44);
  for (i=0;i<4;i++)
    if (JtTerminal(i)) *bits|=1<<(i+56);
}

U0 JobFrames()
{
  CTask *worker;
  I64 i,bits=0;
  for (i=0;i<19;i++)
    if (JtOne(i)) bits|=1<<i;
  if (JtQueue) bits|=1<<19;
  for (i=0;i<11;i++)
    if (JtRead(i)) bits|=1<<(i+20);
  for (i=0;i<8;i++)
    if (JtDispatch(i)) bits|=1<<(i+31);
  for (i=0;i<5;i++)
    if (JtResult(i)) bits|=1<<(i+39);
  // The paired startup DVD runs in Adam. Let a child submit the jobs
  // while Adam services its queue as it would at the command prompt.
  if (Fs==adam_task) {
    worker=Spawn(&JtLogCases,&bits,"Job log",-1,Fs);
    while (TaskValidate(worker)) {
      LBts(&Fs->task_flags,TASKf_IDLE);
      Yield;
      LBtr(&Fs->task_flags,TASKf_IDLE);
      JobsHndlr(GetRFlags);
    }
  } else
    JtLogCases(&bits);
  "Job frames %X DONE\n",bits;
}

JobFrames;
