// Trace Terry A. Davis's ACFill.HC and DocMacro.HC through Kernel/Job.HC.
CTask *mi_owner;
U8 *mi_ptr[20];
I64 mi_count,mi_size[20],mi_pc[20][7];

U0 MiAlloc(U8 *p)
{
  I64 j,i,*bp=GetRBP;
  if (Fs==mi_owner && mi_count<20) {
    j=mi_count++;
    bp=*bp;
    mi_size[j]=bp[2];
    mi_ptr[j]=p;
    for (i=0;i<7;i++) mi_pc[j][i]=Caller(i+1);
  }
}

U0 MiFree(U8 *p)
{
  I64 j,i;
  if (Fs==mi_owner && mi_count<20) {
    j=mi_count++;
    mi_size[j]=-1;
    mi_ptr[j]=p;
    for (i=0;i<7;i++) mi_pc[j][i]=Caller(i+1);
  }
}

Bool MiSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(mi_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool MiPair(I64 a,I64 b)
{
  return mi_size[b]==-1 && mi_ptr[a]==mi_ptr[b] && MiSite(b,0,"Free");
}

Bool MiCheck(I64 n,CJob *q)
{
  U8 *fn="ACFillIn",*suffix="Rep";
  I64 j;
  if (n<=1) {
    if (n) {
      fn="ACDFillin";
      suffix="tross";
    }
    if (mi_count!=5 || !MiSite(1,1,"StrNew") || !MiSite(1,2,"AStrNew"))
      return FALSE;
    // The popup refused TaskText, so no filter owns this Adam copy.
    j=!StrCmp(mi_ptr[1],suffix) && MHeapCtrl(mi_ptr[1])==adam_task->data_heap;
    Free(mi_ptr[1]);
    return j && MiPair(0,4) && MiPair(2,3) && MiSite(0,1,"StrPrintJoin") &&
        MiSite(0,2,"In") && MiSite(0,3,fn) && MiSite(2,2,"InStr") &&
        MiSite(2,3,"In") && MiSite(2,4,fn);
  }
  if (mi_count<10 || mi_size[0]!=sizeof(CMacroTmp) || !MiSite(0,1,"CAlloc") ||
      !MiSite(0,2,"Cmd2MT") || !MiSite(0,3,"SysMacro2Str") ||
      !MiSite(0,4,"PlaySysMacro") || !MiSite(1,1,"MPrintQ") ||
      !MiSite(1,3,"StrPrint") || !MiPair(1,2) || mi_size[3]!=5 ||
      !MiSite(3,1,"SysMacro2Str") || !MiPair(0,4) || !MiPair(3,mi_count-1))
    return FALSE;
  if (n==2)
    return mi_count==10 && MiPair(5,6) && MiPair(7,8) &&
        MiSite(5,2,"InStr") && MiSite(7,3,"PlaySysMacro");
  if (mi_count!=14 || q->next==q || q->next==q->last || q->next->next!=q->last ||
      StrCmp(q->next->aux_str,"\"a\";") || StrCmp(q->last->aux_str,"\"a\";"))
    return FALSE;
  for (j=5;j<13;j+=4)
    if (!MiPair(j,j+3) || !MiSite(j,2,"XTalkStrWait") ||
        !MiSite(j+1,3,"TaskText") || !MiSite(j+2,4,"XTalkStrWait") ||
        !MiSite(j+2,5,"PlaySysMacro")) return FALSE;
  return TRUE;
}

Bool MiRun(I64 n)
{
  CTask *t=CAlloc(sizeof(CTask)),*popup=Fs->popup_task,*focus=sys_focus_task;
  CJob *q=&t->srv_ctrl.next_waiting,*job,*head=&sys_macro_head,key;
  CHashAC *saved_match=ac.fillin_matches[0],match;
  U8 *saved_word=acd.fillins[0],word[16];
  U8 *a=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  I64 sp=GetRSP,partial=ac.partial_len,count=ac.num_fillins,words=acd.num_fillins;
  Bool filter,ok=FALSE;
  t->task_signature=TASK_SIGNATURE_VAL;
  t->addr=t;
  t->gs=Gs;
  t->last_input_filter_task=Fs;
  t->next_input_filter_task=t;
  QueInit(q);
  match.str="TaskRep";
  *word=ACD_WORD_CHAR;
  StrCpy(word+1,"Albatross");
  MemSet(&key,0,sizeof(CJob));
  key.job_code=JOBT_MSG;
  key.msg_code=MSG_KEY_DOWN;
  key.aux1='a';
  mi_count=0;
  PUSHFD
  CLI
  if (head->next==head && !Bt(&sys_semas[SEMA_RECORD_MACRO],0) &&
      !Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    QueIns(&key,head);
    ac.fillin_matches[0]=&match;
    acd.fillins[0]=word;
    ac.num_fillins=acd.num_fillins=1;
    ac.partial_len=4;
    Fs->popup_task=Fs;
    sys_focus_task=Fs;
    if (n==3) sys_focus_task=t;
    filter=LBtr(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
    mi_owner=Fs;
    ext[EXT_HEAPLOG_MALLOC]=&MiAlloc;
    ext[EXT_HEAPLOG_FREE]=&MiFree;
    try {
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      if (!n) ACFillIn(1);
      else if (n==1) ACDFillin(0);
      else PlaySysMacro(2);
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    } catch {
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      Fs->catch_except=TRUE;
      mi_count=0;
    }
    ext[EXT_HEAPLOG_MALLOC]=a;
    ext[EXT_HEAPLOG_FREE]=f;
    mi_owner=NULL;
    if (filter) LBts(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
    Fs->popup_task=popup;
    sys_focus_task=focus;
    ac.fillin_matches[0]=saved_match;
    acd.fillins[0]=saved_word;
    ac.num_fillins=count;
    acd.num_fillins=words;
    ac.partial_len=partial;
    QueRem(&key);
  }
  POPFD
  if (sp==GetRSP && mi_count) ok=MiCheck(n,q);
  while (q->next!=q) {
    job=q->next;
    QueRem(job);
    JobDel(job);
  }
  Free(t);
  return ok;
}

Bool MiBytes()
{
  CJob head,key;
  U8 *s,one[2],buf[STR_LEN];
  I64 i,used;
  static I64 limits[9]={0,1,15,16,0xFFFFFFFF,I64_MIN,I64_MAX,-1,-42};
  Bool same;
  if (Bt(&sys_semas[SEMA_RECORD_MACRO],0)) return FALSE;
  QueInit(&head);
  MemSet(&key,0,sizeof(CJob));
  QueIns(&key,&head);
  key.job_code=JOBT_MSG;
  key.msg_code=MSG_KEY_DOWN;
  one[1]=0;
  for (i=0;i<521;i++) {
    if (i<512) {
      key.aux1=i;
      key.aux2=0x12340000+i;
    } else {
      key.msg_code=limits[i-512];
      key.aux1=0;
      key.aux2=limits[520-i];
    }
    if (key.msg_code==MSG_KEY_DOWN && Bt(char_bmp_macro,key.aux1)) {
      *one=key.aux1;
      StrPrint(buf,"\"%Q\";",one);
    } else
      StrPrint(buf,"Msg(0x%X,0x%X,0x%X);",key.msg_code,key.aux1,key.aux2);
    used=Fs->data_heap->used_u8s;
    s=SysMacro2Str(&head);
    same=!StrCmp(s,buf);
    Free(s);
    if (!same || Fs->data_heap->used_u8s!=used) return FALSE;
  }
  return TRUE;
}

U0 MacroInputFrames()
{
  I64 i,bits=0;
  for (i=0;i<4;i++)
    if (MiRun(i)) Bts(&bits,i);
  if (MiBytes) Bts(&bits,4);
  "Macro input frames %X DONE\n",bits;
}

MacroInputFrames;
