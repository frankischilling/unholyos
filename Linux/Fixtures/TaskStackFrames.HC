// Terry A. Davis's Kernel/KTask.HC and Kernel/MultiProc.HC.
// Check the sender's heap callbacks. Use the next CPU when available.
CTask *sq_task;
I64 sq_count,sq_pc[16][10],sq_diff;
U8 *sq_ptr[16];
Bool sq_kind[16];

U0 SqTrace(U8 *p,Bool alloc)
{
  I64 i,j;
  if (Fs!=sq_task) return;
  j=sq_count++;
  if (j>=16) return;
  sq_kind[j]=alloc;
  sq_ptr[j]=p;
  for (i=0;i<10;i++) sq_pc[j][i]=Caller(i+1);
}

U0 SqAlloc(U8 *p) { SqTrace(p,TRUE); }
U0 SqFree(U8 *p) { SqTrace(p,FALSE); }

Bool SqPath(I64 j,U8 *expected)
{
  CHash *h;
  I64 i,off;
  U8 buf[160];
  if (j>=sq_count) return FALSE;
  *buf=0;
  for (i=0;i<10;i++) {
    h=FunSegFind(sq_pc[j][i],&off);
    if (!h || off<=0 || !ChkPtr(h->str)) return FALSE;
    if (!StrCmp(h->str,"SqRun")) return !StrCmp(buf,expected);
    if (StrLen(buf)+StrLen(h->str)+2>sizeof(buf)) return FALSE;
    if (i) CatPrint(buf," ");
    CatPrint(buf,"%s",h->str);
  }
  return FALSE;
}

Bool SqPair(I64 j,U8 *create,U8 *drop)
{
  return j<sq_count-1 && sq_kind[j] && !sq_kind[j+1] &&
      sq_ptr[j]==sq_ptr[j+1] && SqPath(j,create) && SqPath(j+1,drop);
}

Bool SqJob(I64 j,U8 *sender,U8 *drop)
{
  U8 job[96],name[96],del[96];
  StrPrint(job,"SqAlloc MAlloc CAlloc ACAlloc %s",sender);
  StrPrint(name,"SqAlloc MAlloc StrNew AStrNew %s",sender);
  StrPrint(del,"SqFree Free JobDel %s",drop);
  if (j+3>=sq_count || !sq_kind[j] || !sq_kind[j+1] ||
      sq_kind[j+2] || sq_kind[j+3]) return FALSE;
  return sq_ptr[j]==sq_ptr[j+3] && sq_ptr[j+1]==sq_ptr[j+2] &&
      SqPath(j,job) && SqPath(j+1,name) && SqPath(j+2,del) && SqPath(j+3,del);
}

I64 SqValue(I64 val) { return val; }
U0 SqChild(U8 *) { while (TRUE) Yield; }

I64 SqStack(I64 val)
{
  I64 *rbp=GetRBP;
  sq_diff=*rbp-Fs->stk->next_stk->stk_ptr;
  return val;
}

I64 SqRun()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  I64 res=0,sp=GetRSP,cpu=(Gs->num+1)%mp_cnt;
  CHash *h=HashFind("TaskStkNew",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  CJob *job;
  CTask *t1,*t2;
  CTaskStk *s,*base=Fs->stk;
  CTaskStk *(*new_stack)(I64,CTask *);

  if (!h || Fs==cpu_structs[cpu].seth_task || Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  new_stack=HashVal(h);
  sq_count=0;
  sq_task=Fs;
  ext[EXT_HEAPLOG_MALLOC]=&SqAlloc;
  ext[EXT_HEAPLOG_FREE]=&SqFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  s=(*new_stack)(0x8000,Fs);
  if (s && !s->next_stk && !s->stk_ptr) res|=1;
  Free(s);
  if (CallStkGrow(I64_MAX,0x8000,&SqStack,42)==42 && Fs->stk==base) res|=2;
  job=JobQue(&SqValue,42,cpu,0,JOBT_CALL,"SQ",11,22);
  if (job && JobResGet(job)==42) res|=4;
  t1=SpawnQue(&SqChild,0,"One",cpu,Fs);
  if (t1 && !StrCmp(t1->task_title,"One")) res|=8;
  t2=Spawn(&SqChild,0,"Two",cpu,Fs);
  if (t2 && !StrCmp(t2->task_title,"Two")) res|=16;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  sq_task=NULL;
  if (sp==GetRSP && sq_diff==64 && sq_count==16) res|=32;
  if (t1) Kill(t1);
  if (t2) Kill(t2);

  if (SqPair(0,"SqAlloc MAlloc TaskStkNew","SqFree Free")) res|=64;
  if (SqPair(2,"SqAlloc MAlloc TaskStkNew CallStkGrow","SqFree Free CallStkGrow"))
    res|=128;
  if (SqJob(4,"JobQue","JobResScan JobResGet")) res|=256;
  if (SqJob(8,"JobQue SpawnQue","SpawnQue")) res|=512;
  if (SqJob(12,"JobQue SpawnQue Spawn","SpawnQue Spawn")) res|=1024;
  return res;
}

"Stack jobs %X DONE\n",SqRun;
