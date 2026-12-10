#assert sizeof(CHashExport)==72 && offset(CHashExport.val)==64
#assert sizeof(CHashImport)==80 && offset(CHashImport.module_base)==64 && offset(CHashImport.module_header_entry)==72

U8 *progress_reset_path=NULL;
I64 progress_reset_calls=0,progress_reset_seen=0;
Bool progress_reset_throw=FALSE;

U0 ProgressResetHook(U8 *path)
{
  progress_reset_path=path;
  progress_reset_seen=progress1;
  progress_reset_calls++;
  if (progress_reset_throw)
    throw('ProgRst',TRUE);
}

U0 ProgressResetProbe()
{
  U8 *path="DemoCompany/ProgressResetProbe";
  CHashTable *saved=Fs->hash_table,*local=HashTableNew(8);
  CHashFun *native=HashFind("ProgressBarsRegTf",saved,HTT_FUN);
  CHashExport *hook;
  I64 checks=0,error=0;
  F64 reset_time;
  Bool suspended=Suspend(sys_winmgr_task);

  if (native && native->exe_addr && native->arg_cnt==1 &&
      !(native->type&HTF_PUBLIC))
    checks|=1;
  try {
    progress1_t0=tS-3.0;
    progress2_t0(U64)=0x8000000000000000;
    reset_time=tS;
    ProgressBarsRst(path);
    if (!progress1_t0) {
      RegExe(path);
      if (2.0<progress1_tf<4.0 && reset_time-1.0<progress2_tf<reset_time+1.0 &&
          !progress3_tf && !progress4_tf)
        checks|=2;
    }

    Fs->hash_table=local;
    progress1=11;
    ProgressBarsRst;
    if (!progress1 && !progress_reset_calls)
      checks|=4;

    local->next=saved;
    hook=CAlloc(sizeof(CHashExport));
    hook->str=StrNew("ProgressBarsRegTf");
    hook->type=HTT_EXPORT_SYS_SYM;
    hook->val=&ProgressResetHook;
    HashAdd(hook,local);
    progress1=21;
    ProgressBarsRst(path);
    if (progress_reset_calls==1 && progress_reset_path==path &&
        progress_reset_seen==21 && !progress1)
      checks|=8;
    progress1=31;
    ProgressBarsRst;
    if (progress_reset_calls==2 && !progress_reset_path &&
        progress_reset_seen==31 && !progress1)
      checks|=16;

    progress1=41;
    progress_reset_throw=TRUE;
    try
      ProgressBarsRst;
    catch {
      if (Fs->except_ch=='ProgRst' && progress1==41 &&
          progress_reset_calls==3 && progress_reset_seen==41)
        checks|=32;
      Fs->catch_except=TRUE;
    }
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }

  Fs->hash_table=saved;
  HashTableDel(local);
  ProgressBarsRst;
  Suspend(sys_winmgr_task,suspended);
  if (error)
    "Unexpected progress reset exception %X\n",error;
  "Progress reset %X DONE\n",checks;
}
ProgressResetProbe;
