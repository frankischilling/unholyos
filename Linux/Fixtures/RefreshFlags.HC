// Adam/WinMgr.HC carries old_full_refresh in R14 until cnt>1 assigns it.
asm {
_REFRESH_FLAGS_CALL::
  PUSH RBP
  MOV RBP,RSP
  PUSH R14
  MOV R14,U64 SF_ARG2[RBP]
  PUSH U64 SF_ARG4[RBP]
  PUSH U64 SF_ARG3[RBP]
  CALL U64 SF_ARG1[RBP]
  MOV RDX,U64 SF_ARG5[RBP]
  MOV U64 [RDX],RAX
  MOV RAX,R14
  POP R14
  POP RBP
  RET1 40
}
_extern _REFRESH_FLAGS_CALL I64 RefreshFlagsCall(U8 *fun,I64 seed,I64 arg1,
                                                I64 arg2,I64 *res);

I64 RefreshFlags()
{
  CDoc *d=DocNew,*saved=Fs->put_doc;
  I64 i,j,k,seed[4],cnt=0,old_idle,ret,res,full;
  seed[0]=0;
  seed[1]=1;
  seed[2]=256;
  seed[3]=0x100000000;
  Fs->put_doc=d;
  for (k=0;k<2;k++)
    for (i=-1;i<=3;i++)
      for (j=0;j<4;j++) {
        old_idle=LBEqu(&Fs->task_flags,TASKf_IDLE,j&1);
        LBEqu(&d->flags,DOCf_DO_FULL_REFRESH,k);
        ret=RefreshFlagsCall(&Refresh,seed[j],i,k,&res);
        full=Bt(&d->flags,DOCf_DO_FULL_REFRESH);
        if (ret==seed[j] && Bt(&Fs->task_flags,TASKf_IDLE)==(j&1) &&
              (i>1 && full==k || i<=1 && full==!!seed[j]))
          cnt++;
        LBEqu(&Fs->task_flags,TASKf_IDLE,old_idle);
      }
  for (j=0;j<4;j++) {
    LBEqu(&d->flags,DOCf_DO_FULL_REFRESH,!seed[j]);
    ret=RefreshFlagsCall(&DCScrnCapture,seed[j],j&1,NULL,&res);
    if (ret==seed[j] && res && Bt(&d->flags,DOCf_DO_FULL_REFRESH)==!!seed[j])
      cnt++;
    DCDel(res);
    SettingsPush;
    LBEqu(&d->flags,DOCf_DO_FULL_REFRESH,!seed[j]);
    ret=RefreshFlagsCall(&SettingsPop,seed[j],NULL,0,&res);
    if (ret==seed[j] && Bt(&d->flags,DOCf_DO_FULL_REFRESH)==!!seed[j])
      cnt++;
  }
  Fs->put_doc=saved;
  DocDel(d);
  return cnt;
}

"Refresh flags %d DONE\n",RefreshFlags;

// A task can lose its signature while focus still points at the record.
// WinQueIPMsgs validates the task only to test the double-click inhibit bits.
I64 RefreshMouse()
{
  CTask *task=CAlloc(sizeof(CTask)),*focus;
  CMsStateGlbls current,last,old;
  I64 grab,i,bits[6],a,b,cnt=0;
  bits[0]=0x7FF0000000000000; // +infinity
  bits[1]=0xFFF0000000000000; // -infinity
  bits[2]=0x7FF8000000000000; // positive NaN
  bits[3]=0xFFF8000000000000; // negative NaN
  bits[4]=0x8000000000000000; // -0.0
  bits[5]=1;                  // smallest positive value
  PUSHFD
  CLI
  focus=sys_focus_task;
  grab=winmgr.grab_scroll;
  winmgr.grab_scroll=FALSE;
  MemCpy(&current,&ms,sizeof(ms));
  MemCpy(&last,&ms_last,sizeof(ms));
  MemCpy(&old,&old_ms,sizeof(ms));
  MemSet(&ms,0,sizeof(ms));
  MemSet(&ms_last,0,sizeof(ms));
  MemSet(&old_ms,0,sizeof(ms));
  sys_focus_task=task;
  task->win_inhibit=WIF_FOCUS_TASK_MS_L_D|WIF_FOCUS_TASK_MS_R_D;
  ms.presnap.x=42;
  ms.dbl_time=1.0;
  if (WinQueIPMsgs(FALSE)==MSG_MS_MOVE && old_ms.presnap.x==42)
    cnt++;
  ms.lb=ms.rb=TRUE;
  if (!WinQueIPMsgs(FALSE) && ms_last.lb && ms_last.rb &&
        ms.left_dbl_time(U64) && ms.right_dbl_time(U64))
    cnt++;
  sys_focus_task=Fs;
  for (i=0;i<6;i++) {
    MemSet(&ms,0,sizeof(ms));
    MemSet(&ms_last,0,sizeof(ms));
    MemSet(&old_ms,0,sizeof(ms));
    ms.left_dbl_time(U64)=bits[i];
    a=WinQueIPMsgs(FALSE);
    ms.left_dbl_time(U64)=0;
    ms.right_dbl_time(U64)=bits[i];
    ms.rb=TRUE;
    b=WinQueIPMsgs(FALSE);
    if (!i && !a && !b || i && a==MSG_MS_L_UP && b==MSG_MS_R_DOWN)
      cnt++;
  }
  sys_focus_task=focus;
  winmgr.grab_scroll=grab;
  MemCpy(&ms,&current,sizeof(ms));
  MemCpy(&ms_last,&last,sizeof(ms));
  MemCpy(&old_ms,&old,sizeof(ms));
  POPFD
  Free(task);
  return cnt;
}

"Refresh mouse %d DONE\n",RefreshMouse;

I64 RefreshZero()
{
  CDoc *d=DocNew,*saved=Fs->put_doc;
  CTask *mgr;
  I64 i,j,pump,result,cnt=0,force[4];
  force[0]=0;
  force[1]=1;
  force[2]=256;
  force[3]=0x100000000;
  while (TRUE) {
    PUSHFD
    CLI
    if (!Bt(&sys_semas[SEMA_REFRESH_IN_PROGRESS],0))
      break;
    POPFD
    Yield;
  }
  mgr=sys_winmgr_task;
  Fs->put_doc=d;
  pump=LBtr(&sys_semas[SEMA_JUST_PUMP_MSGS],0);
  for (i=0;i<3;i++) {
    if (i==1) sys_winmgr_task=NULL;
    if (i==2) sys_winmgr_task=Fs;
    for (j=0;j<4;j++) {
      LBtr(&d->flags,DOCf_DO_FULL_REFRESH);
      RefreshFlagsCall(&Refresh,256,0,force[j],&result);
      if (LBtr(&sys_semas[SEMA_JUST_PUMP_MSGS],0)==(j==1) &&
            Bt(&d->flags,DOCf_DO_FULL_REFRESH))
        cnt++;
    }
  }
  sys_winmgr_task=mgr;
  Fs->put_doc=saved;
  LBEqu(&sys_semas[SEMA_JUST_PUMP_MSGS],0,pump);
  POPFD
  DocDel(d);
  return cnt;
}

"Refresh zero %d DONE\n",RefreshZero;
