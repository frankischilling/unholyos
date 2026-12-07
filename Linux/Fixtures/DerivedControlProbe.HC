I64 derived_hook_pass=0,derived_except_pass=0,derived_hook_calls=0,derived_bad_lock=0;
I64 derived_later_calls=0;
U0 (*derived_saved)(CTask *task);

U0 DerivedHook(CTask *task)
{
  if (task==Fs) {
    derived_hook_calls++;
    if (!Bt(&task->task_flags,TASKf_TASK_LOCK) || GetRFlags & 0x200)
      derived_bad_lock++;
  }
}

U0 DerivedThrow(CCtrl *c)
{
  no_warn c;
  throw('CtrlDer',TRUE);
}

U0 DerivedLater(CCtrl *c)
{
  no_warn c;
  derived_later_calls++;
}

Bool InsideThrow(CCtrl *c,I64 x,I64 y)
{
  no_warn c,x,y;
  throw('CtrlHit',TRUE);
  return FALSE;
}

U0 DerivedWindowCalls()
{
  I64 before;
  Bool border=!Bt(&Fs->display_flags,DISPLAYf_NO_BORDER);

  PUSHFD
  CLI
  derived_saved=fp_update_ctrls;
  fp_update_ctrls=&DerivedHook;
  WinHorz(Fs->win_left,Fs->win_right+1);
  if (derived_hook_calls==1)
    derived_hook_pass|=1;
  before=derived_hook_calls;
  WinHorz(Fs->win_left,Fs->win_right);
  if (derived_hook_calls==before)
    derived_hook_pass|=2;
  before=derived_hook_calls;
  WinVert(Fs->win_top,Fs->win_bottom+1);
  if (derived_hook_calls==before+1)
    derived_hook_pass|=4;
  before=derived_hook_calls;
  WinBorder(!border);
  if (derived_hook_calls==before+1)
    derived_hook_pass|=8;
  before=derived_hook_calls;
  WinToTop(Fs,FALSE);
  if (derived_hook_calls==before+1)
    derived_hook_pass|=16;
  before=derived_hook_calls;
  ViewAnglesNew;
  if (derived_hook_calls==before+1)
    derived_hook_pass|=32;
  before=derived_hook_calls;
  WinScrollsInit(Fs);
  if (derived_hook_calls==before+1)
    derived_hook_pass|=64;
  if (!derived_bad_lock)
    derived_hook_pass|=128;
  fp_update_ctrls=derived_saved;
  POPFD
}

U0 DerivedControlExceptions()
{
  CCtrl *failed=CAlloc(sizeof(CCtrl));
  CCtrl *later=CAlloc(sizeof(CCtrl));

  failed->update_derived_vals=&DerivedThrow;
  failed->scrn_left=-99;
  later->update_derived_vals=&DerivedLater;
  later->scrn_left=-98;
  PUSHFD
  CLI
  QueIns(failed,Fs->last_ctrl);
  QueIns(later,Fs->last_ctrl);
  try
    TaskDerivedValsUpdate(Fs,FALSE);
  catch {
    if (Fs->except_ch=='CtrlDer') derived_except_pass|=1;
    if (Bt(&Fs->task_flags,TASKf_TASK_LOCK)) derived_except_pass|=2;
    Btr(&Fs->task_flags,TASKf_TASK_LOCK);
    Fs->catch_except=TRUE;
  }
  if (!derived_later_calls && failed->scrn_left==-99 &&
      later->scrn_left==-98) derived_except_pass|=4;

  failed->flags=CTRLF_SHOW;
  failed->inside_ctrl=&InsideThrow;
  try
    CtrlInside(failed,0,0);
  catch {
    if (Fs->except_ch=='CtrlHit') derived_except_pass|=8;
    Fs->catch_except=TRUE;
  }
  QueRem(later);
  QueRem(failed);
  POPFD
  Free(later);
  Free(failed);
}

U0 DerivedControlChild(U8 *)
{
  DerivedWindowCalls;
  DerivedControlExceptions;
}

U0 DerivedControlProbe()
{
  CTask *task=Spawn(&DerivedControlChild,NULL,"Derived control probe",0);
  while (TaskValidate(task)) Yield;
  WinToTop;
  "Derived controls %X %X DONE\n",derived_hook_pass,derived_except_pass;
}

DerivedControlProbe;
