// Observe the output slots when ScanMsg reaches the parent's JobsHndlr.
I64 ps_arg1,ps_arg2;

I64 PopupScanObserve(U8 *)
{
  return !ps_arg1 && !ps_arg2;
}

I64 PopupScanRun(Bool discard,Bool deliver)
{
  CTask *child=CAlloc(sizeof(CTask)),*saved;
  CJob *call=CAlloc(sizeof(CJob)),*msg;
  U0 (*init)(CJobCtrl *);
  I64 flags,code,res,bits=0;
  init=&JobCtrlInit;
  child->addr=child;
  child->task_signature=TASK_SIGNATURE_VAL;
  child->parent_task=Fs;
  (*init)(&child->srv_ctrl);
  if (discard) {
    msg=CAlloc(sizeof(CJob));
    msg->job_code=JOBT_MSG;
    msg->msg_code=MSG_KEY_UP;
    msg->aux1='e';
    msg->aux2=18;
    QueIns(msg,child->srv_ctrl.last_waiting);
  }
  call->ctrl=&Fs->srv_ctrl;
  call->job_code=JOBT_CALL;
  call->addr=&PopupScanObserve;
  FlushMsgs;
  flags=GetRFlags;
  CLI
  QueIns(call,Fs->srv_ctrl.last_waiting);
  if (deliver)
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,'a',30,1<<JOBf_DONT_FILTER);
  saved=Fs->popup_task;
  Fs->popup_task=child;
  ps_arg1=11;
  ps_arg2=22;
  code=ScanMsg(&ps_arg1,&ps_arg2,1<<MSG_KEY_DOWN,child);
  Fs->popup_task=saved;
  if (!(GetRFlags&0x200) && child->srv_ctrl.next_waiting==&child->srv_ctrl.next_waiting)
    bits|=1;
  SetRFlags(flags);
  if (JobResScan(call,&res) && res==1) bits|=2;
  if (deliver) {
    if (code==MSG_KEY_DOWN && ps_arg1=='a' && ps_arg2==30) bits|=4;
  } else if (!code && !ps_arg1 && !ps_arg2)
    bits|=4;
  Free(child);
  return bits;
}

U0 PopupScanProbe()
{
  I64 bits=PopupScanRun(FALSE,TRUE);
  bits|=PopupScanRun(TRUE,TRUE)<<3;
  bits|=PopupScanRun(TRUE,FALSE)<<6;
  "Popup scan %X DONE\n",bits;
}

PopupScanProbe;
