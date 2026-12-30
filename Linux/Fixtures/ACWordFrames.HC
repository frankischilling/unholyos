// Terry A. Davis's Adam/AutoComplete/ACInit.HC.
// Observe the guest's allocations and releases on the caller's stack.
#define ACF_MAX 2048
CTask *acf_task;
CTask *acf_owner[ACF_MAX];
I64 acf_n,acf_req[ACF_MAX],acf_pc[ACF_MAX][9];
U8 *acf_p[ACF_MAX];

U0 AcfAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==acf_task && acf_n<ACF_MAX) {
    j=acf_n++;
    acf_p[j]=p;
    bp=*bp;
    if (ChkPtr(bp+3)) {
      acf_req[j]=bp[2];
      acf_owner[j]=bp[3];
    } else {
      acf_req[j]=0;
      acf_owner[j]=NULL;
    }
    for (i=0;i<9;i++) acf_pc[j][i]=Caller(i);
  }
}

U0 AcfFree(U8 *p)
{
  I64 i,j;
  if (Fs==acf_task && acf_n<ACF_MAX) {
    j=acf_n++;
    acf_p[j]=p;
    acf_req[j]=-1;
    for (i=0;i<9;i++) acf_pc[j][i]=Caller(i);
  }
}

U8 *AcfName(I64 j,I64 i)
{
  I64 off;
  CHash *h=FunSegFind(acf_pc[j][i],&off);
  if (h && h->str && off>0) return h->str;
  return "?";
}

Bool AcfSite(I64 j,I64 depth,U8 *name)
{
  return j>=0 && j<acf_n && !StrCmp(AcfName(j,depth),name);
}

Bool AcfWord(I64 j,I64 mode,U8 *name,I64 hits)
{
  I64 i;
  CHashAC *w=HashFind(name,ac.hash_table,HTT_WORD);
  if (j<0 || j+1>=acf_n || !w || w->hits!=hits || w->use_cnt!=hits+1 ||
      acf_p[j]!=w || acf_p[j+1]!=w->str || acf_req[j]!=sizeof(CHashAC) ||
      acf_req[j+1]!=StrLen(name)+1 || !AcfSite(j,2,"CAlloc") ||
      !AcfSite(j,3,"ACAlloc") || !AcfSite(j+1,2,"StrNew") ||
      !AcfSite(j+1,3,"AStrNew"))
    return FALSE;
  for (i=j;i<=j+1;i++)
    if (acf_owner[i]!=adam_task || !AcfSite(i,1,"MAlloc") ||
        !AcfSite(i,4,"ACHashAdd") ||
        (mode && !AcfSite(i,5,"ACSingleFileAdd")) ||
        (mode==2 && !AcfSite(i,6,"ACMainFileLstTraverse")) ||
        !AcfSite(i,5+mode,"AcfRun"))
      return FALSE;
  return TRUE;
}

Bool AcfRun(I64 mode)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],buf[48];
  I64 i,j,sp=GetRSP;
  Bool ok=FALSE;
  CHashAC *a=NULL,*b=NULL;
  CDrv *dv=Fs->cur_dv;
  StrCpy(buf,"A!b..ab...one two ab");
  buf[1]=CH_CURSOR;
  ac.hash_table=HashTableNew(16,adam_task);
  ac.num_words=0;
  acf_task=Fs;
  acf_n=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&AcfAlloc;
    ext[EXT_HEAPLOG_FREE]=&AcfFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (mode) {
      case 0:
        a=ACHashAdd("Ab");
        b=ACHashAdd("Ab");
        ACHashAdd("ab");
        break;
      case 1: ACSingleFileAdd(buf);break;
      case 2: ACMainFileLstTraverse("/*.TXT");break;
      case 3: ACMainFileLstTraverse("/*.HC*");break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  acf_task=NULL;
  if (GetRSP==sp && acf_n>0 && acf_n<ACF_MAX && Fs->cur_dv==dv &&
      !dv->owning_task && !dv->bd->owning_task) {
    if (!mode)
      ok=acf_n==4 && ac.num_words==2 && a==b && a==acf_p[0] &&
         AcfWord(0,0,"Ab",2) && AcfWord(2,0,"ab",1);
    else if (mode==3)
      ok=!ac.num_words && Fs->except_ch=='Compress' && Fs->catch_except &&
         AcfSite(0,2,"SysTry") && AcfSite(0,3,"ACMainFileLstTraverse");
    else if (mode==1 || acf_n>=12) {
      if (mode==1) j=0;
      else j=acf_n-12;
      ok=ac.num_words==4 && AcfWord(j,mode,"Ab",1) &&
         AcfWord(j+2,mode,"ab",2) && AcfWord(j+4,mode,"one",1) &&
         AcfWord(j+6,mode,"two",1);
      if (mode==1)
        ok=ok && acf_n==8 && !StrCmp(buf,"Ab") && !StrCmp(buf+5,"ab");
      else {
        ok=ok && acf_req[0]==sizeof(CExcept) && AcfSite(0,2,"SysTry") &&
           AcfSite(0,3,"ACMainFileLstTraverse") && AcfSite(0,4,"AcfRun") &&
           AcfSite(j+8,2,"ACMainFileLstTraverse") &&
           AcfSite(j+9,2,"SysUntry") && acf_p[j+9]==acf_p[0];
        for (i=j+8;i<acf_n;i++)
          if (!AcfSite(i,1,"Free") || acf_req[i]!=-1) ok=FALSE;
        for (i=j+10;i<acf_n;i++)
          if (!AcfSite(i,2,"DirEntryDel") || !AcfSite(i,3,"DirTreeDel") ||
              !AcfSite(i,4,"ACMainFileLstTraverse")) ok=FALSE;
      }
    }
  }
  HashTableDel(ac.hash_table);
  ac.hash_table=NULL;
  return ok;
}

Bool AcfDictEntry(I64 i,U8 *name,I64 block,Bool init)
{
  CHashGeneric *w=HashFind(name,ac.hash_table,HTT_DICT_WORD);
  I64 len=StrLen(name)+1;
  if (!w || w->str!=w+1 || w->user_data0!=block ||
      acf_req[i]!=len || acf_req[i+1]!=len || acf_req[i+2]!=-1 ||
      acf_req[i+3]!=sizeof(CHashGeneric)+len || acf_req[i+4]!=-1 ||
      acf_p[i]!=acf_p[i+2] || acf_p[i+1]!=acf_p[i+4] ||
      acf_p[i+3]!=w || acf_owner[i+3]!=adam_task) return FALSE;
  return AcfSite(i,2,"StrNew") && AcfSite(i,3,"MStrUtil") &&
    AcfSite(i+1,3,"MStrUtil") && AcfSite(i+2,2,"MStrUtil") &&
    AcfSite(i+3,2,"CAlloc") && AcfSite(i+3,3,"ACAlloc") &&
    AcfSite(i+3,4,"ACDWordsLoad") && AcfSite(i+4,2,"ACDWordsLoad") &&
    (!init || AcfSite(i+3,5,"ACInit")) && AcfSite(i+3,5+init,"AcfReload");
}

// KTask.HC allocates the child on Adam's code heap, the heap controls
// on Adam's data heap and the remaining records on the child's heap.
Bool AcfSpawn()
{
  I64 i,j,n=1+(sys_data_bp!=NULL),depth;
  CTask *child;
  for (j=0;j<acf_n;j++)
    if (acf_req[j]==sizeof(CTask) && AcfSite(j,3,"Spawn")) break;
  if (j+n+5>=acf_n || acf_owner[j]!=adam_task->code_heap ||
      !AcfSite(j,2,"CAlloc")) return FALSE;
  child=acf_p[j];
  for (i=0;i<=n+5;i++) {
    if (!i)
      depth=3;
    else if (i<=n) {
      if (acf_req[j]!=sizeof(CHeapCtrl) || acf_owner[j]!=adam_task ||
          !AcfSite(j,2,"CAlloc") || !AcfSite(j,3,"ACAlloc") ||
          !AcfSite(j,4,"HeapCtrlInit")) return FALSE;
      depth=5;
    } else {
      if (acf_owner[j]!=child) return FALSE;
      depth=4;
      switch (i-n) {
        case 1:
          if (acf_req[j]!=sizeof(CFPU)+15+8 ||
              !AcfSite(j,2,"MAllocAligned")) return FALSE;
          break;
        case 2:
        case 3:
          if ((i==n+2 && acf_req[j]!=sizeof(CHashTable)) ||
              (i==n+3 && acf_req[j]!=TASK_HASH_TABLE_SIZE*8) ||
              !AcfSite(j,2,"CAlloc") || !AcfSite(j,3,"HashTableNew")) return FALSE;
          depth=5;
          break;
        case 4:
          if (acf_req[j]!=MEM_DFT_STK+offset(CTaskStk.stk_base) ||
              !AcfSite(j,2,"TaskStkNew")) return FALSE;
          break;
        case 5:
          if (acf_req[j]!=StrLen(blkdev.home_dir+2)+1 ||
              !AcfSite(j,2,"StrNew")) return FALSE;
          break;
      }
      if (!AcfSite(j,depth-1,"TaskInit")) return FALSE;
    }
    if (!AcfSite(j,1,"MAlloc") || !AcfSite(j,depth,"Spawn") ||
        !AcfSite(j,depth+1,"AutoComplete") || !AcfSite(j,depth+2,"ACInit") ||
        !AcfSite(j,depth+3,"AcfReload")) return FALSE;
    j++;
  }
  return TRUE;
}

// A detached child can be released here without racing the scheduler.
Bool AcfTaskDel()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U0 (*drop)(CTask *);
  CTask *task;
  CHeapCtrl *code,*data;
  I64 i,n,sp=GetRSP;
  drop=&TaskDel;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return FALSE;
  task=Spawn(&AcfFree,,"Detached",-1,Fs,0x5800,0);
  if (!task) return FALSE;
  code=task->code_heap;
  data=task->data_heap;
  n=1+(data!=code);
  acf_task=Fs;
  acf_n=0;
  ext[EXT_HEAPLOG_MALLOC]=&AcfAlloc;
  ext[EXT_HEAPLOG_FREE]=&AcfFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  (*drop)(task);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  acf_task=NULL;
  if (GetRSP!=sp || acf_n!=n+1 || acf_p[0]!=code || acf_p[n-1]!=data ||
      acf_p[n]!=task) return FALSE;
  for (i=0;i<=n;i++)
    if (acf_req[i]!=-1 || !AcfSite(i,1,"Free") ||
        (i<n && !AcfSite(i,2,"HeapCtrlDel")) ||
        !AcfSite(i,2+(i<n),"TaskDel") || !AcfSite(i,3+(i<n),"AcfTaskDel"))
      return FALSE;
  return TRUE;
}

// KTask.HC assigns the parent's GS before it creates the child's heaps.
// Both tasks stay detached so the CPU record can live on this stack.
CTask *acf_parent,*acf_child;
I64 acf_seen,acf_inherited;

U0 AcfParentAlloc(U8 *p)
{
  if (Fs!=acf_task) return;
  if (!acf_seen++)
    acf_child=p;
  else if (acf_child->parent_task==acf_parent && acf_child->gs==acf_parent->gs)
    acf_inherited++;
}

Bool AcfParent()
{
  CCPU local;
  U0 (*drop)(CTask *);
  U8 *m=ext[EXT_HEAPLOG_MALLOC];
  CTask *task;
  I64 sp=GetRSP;
  Bool ok;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return FALSE;
  drop=&TaskDel;
  acf_parent=Spawn(NULL,NULL,"Parent",-1,Fs,0,0);
  if (!acf_parent) return FALSE;
  acf_parent->gs=&local;
  acf_task=Fs;
  acf_seen=acf_inherited=0;
  ext[EXT_HEAPLOG_MALLOC]=&AcfParentAlloc;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  task=Spawn(NULL,NULL,"Child",-1,acf_parent,0,0);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  acf_task=NULL;
  ok=task && task==acf_child && task->gs==&local &&
     task->hash_table->next==acf_parent->hash_table &&
     acf_seen==7+(sys_data_bp!=NULL) && acf_inherited==acf_seen-1;
  if (task) (*drop)(task);
  (*drop)(acf_parent);
  return ok && GetRSP==sp;
}

Bool AcfReload(Bool init,U8 *words)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U8 *old=acd.word_lst,*cur=ac.cur_word;
  I64 i,j,k,sp=GetRSP;
  CHashTable *table=ac.hash_table;
  CHashAC *one;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return FALSE;
  acf_task=Fs;
  acf_n=0;
  ext[EXT_HEAPLOG_MALLOC]=&AcfAlloc;
  ext[EXT_HEAPLOG_FREE]=&AcfFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  if (init) ACInit("/Words.TXT");
  else ACDWordsLoad;
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  acf_task=NULL;
  AutoComplete(OFF);
  if (GetRSP!=sp || acf_n>=ACF_MAX || acd.num_words!=2 ||
      acd.word_lst_size!=16 || MemCmp(acd.word_lst,words,16) ||
      Fs->cur_dv->owning_task || Fs->cur_dv->bd->owning_task) return FALSE;
  for (j=0;j<acf_n;j++)
    if (acf_p[j]==old && acf_req[j]==-1 && AcfSite(j,2,"ACDWordsLoad")) break;
  // The previous list is freed after FileRead and before AMAlloc.
  if (j<8 || j+12>=acf_n || acf_p[j+1]!=acd.word_lst ||
      acf_req[j+1]!=16 || acf_owner[j+1]!=adam_task ||
      !AcfSite(j+1,2,"AMAlloc") || !AcfSite(j+1,3,"ACDWordsLoad") ||
      !AcfDictEntry(j+2,"APPLE",0,init) || !AcfDictEntry(j+7,"PEAR",513,init))
    return FALSE;
  // ExpandBuf leaves the result live while FileRead frees three temporaries.
  i=j-8;
  if (acf_req[i]!=17 || acf_req[i+1]!=sizeof(CArcCtrl) ||
      acf_req[i+2]!=(1<<ARC_BITS_MAX) || acf_req[i+3]!=-1 || acf_req[i+4]!=-1 ||
      acf_p[i+2]!=acf_p[i+3] || acf_p[i+1]!=acf_p[i+4] ||
      acf_p[i]!=acf_p[j+12] || acf_req[j+12]!=-1 ||
      !AcfSite(i,2,"ExpandBuf") || !AcfSite(i,3,"FileRead") ||
      !AcfSite(i,4,"ACDWordsLoad") || !AcfSite(i+1,2,"CAlloc") ||
      !AcfSite(i+1,3,"ArcCtrlNew") || !AcfSite(i+2,2,"ArcCtrlNew") ||
      !AcfSite(i+3,2,"ArcCtrlDel") || !AcfSite(i+4,2,"ArcCtrlDel") ||
      !AcfSite(j+12,2,"ACDWordsLoad")) return FALSE;
  if (!init) return acf_n==j+13 && ac.hash_table==table && ac.cur_word==cur;
  for (k=0;k<j;k++)
    if (acf_p[k]==cur && acf_req[k]==-1 && AcfSite(k,2,"ACInit")) break;
  if (k<3 || k>=j || acf_p[k-3]!=table || !AcfSite(k-3,2,"HashTableDel") ||
      !AcfSite(k-3,3,"ACInit") || acf_p[k-2]!=ac.hash_table ||
      acf_req[k-2]!=sizeof(CHashTable) || acf_req[k-1]!=2048*8 ||
      acf_owner[k-2]!=adam_task || acf_owner[k-1]!=adam_task ||
      !AcfSite(k-2,3,"HashTableNew") || !AcfSite(k-1,4,"ACInit")) return FALSE;
  one=HashFind("one",ac.hash_table,HTT_WORD);
  for (k++;k<j;k++)
    if (acf_p[k]==one && acf_req[k]==sizeof(CHashAC)) break;
  return k<j && ac.num_words==4 && AcfSite(k,4,"ACHashAdd") &&
    AcfSite(k,5,"ACSingleFileAdd") && AcfSite(k,6,"ACMainFileLstTraverse") &&
    AcfSite(k,7,"ACInit") && AcfSite(k,8,"AcfReload");
}

// Exercise the ordinary, 7-bit and 8-bit archive paths from Compress.HC.
// The longer inputs grow the code width to 12 bits and recycle entries.
Bool AcfArchive(I64 type)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  I64 n=32768,mask=255,i,r=0x6254,sp=GetRSP;
  U8 *src,*out;
  CArcCompress *a;
  Bool ok;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return FALSE;
  if (type==CT_NONE) n=7;
  if (type==CT_7_BIT) mask=127;
  src=CAlloc(n);
  for (i=0;i<n && i<12000;i++) {
    r=(r*1664525+1013904223)&0xFFFFFFFF;
    src[i]=(r>>24)&mask;
  }
  a=CompressBuf(src,n);
  acf_task=Fs;
  acf_n=0;
  ext[EXT_HEAPLOG_MALLOC]=&AcfAlloc;
  ext[EXT_HEAPLOG_FREE]=&AcfFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  out=ExpandBuf(a,adam_task);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  acf_task=NULL;
  ok=GetRSP==sp && a->compression_type==type && out && !out[n] &&
     !MemCmp(src,out,n) && acf_req[0]==n+1 && acf_p[0]==out &&
     acf_owner[0]==adam_task && AcfSite(0,1,"MAlloc") &&
     AcfSite(0,2,"ExpandBuf") && AcfSite(0,3,"AcfArchive");
  if (type==CT_NONE)
    ok=ok && acf_n==1;
  else
    ok=ok && acf_n==5 && !acf_owner[1] && !acf_owner[2] &&
       acf_req[1]==sizeof(CArcCtrl) && acf_req[2]==(1<<ARC_BITS_MAX) &&
       acf_p[2]==acf_p[3] && acf_p[1]==acf_p[4] &&
       AcfSite(1,3,"ArcCtrlNew") && AcfSite(1,4,"ExpandBuf") &&
       AcfSite(2,2,"ArcCtrlNew") && AcfSite(2,3,"ExpandBuf") &&
       AcfSite(3,2,"ArcCtrlDel") && AcfSite(4,2,"ArcCtrlDel");
  Free(out);
  Free(a);
  Free(src);
  return ok;
}

U0 AcfDiag(I64 depth,Bool warning)
{
  if (depth) AcfDiag(depth-1,warning);
  else if (warning) PrintWarn("%p %P",&AcfDiag,&AcfDiag);
  else PrintErr("%p %P",&AcfDiag,&AcfDiag);
}

Bool AcfFiles(I64 mode)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  I64 i,j,sp=GetRSP;
  U8 *name;
  Bool was=Silent,ok;
  CDirEntry *de=NULL,*p;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    Silent(was);
    return FALSE;
  }
  acf_task=Fs;
  acf_n=0;
  ext[EXT_HEAPLOG_MALLOC]=&AcfAlloc;
  ext[EXT_HEAPLOG_FREE]=&AcfFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  switch (mode) {
    case 0: case 1: AcfDiag(5,mode);break;
    case 2: de=FilesFind("/*.TXT",FUF_RECURSE|FUF_JUST_FILES|FUF_CLUS_ORDER);break;
    case 3: de=FilesFind("Words.TXT",FUF_SINGLE);break;
    case 4: de=FilesFind("Missing.TXT",FUF_SINGLE);break;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  acf_task=NULL;
  Silent(was);
  ok=GetRSP==sp && acf_n>0 && acf_n<ACF_MAX &&
     !Fs->cur_dv->owning_task && !Fs->cur_dv->bd->owning_task;
  if (mode<2) {
    if (mode) name="PrintWarn";
    else name="PrintErr";
    if (!ok || acf_n!=28 || acf_req[0]!=144 || acf_req[9]!=144 ||
        acf_p[0]!=acf_p[27] || acf_p[9]!=acf_p[26] ||
        !AcfSite(0,2,"StrPrintJoin") || !AcfSite(0,3,name) ||
        !AcfSite(9,3,"Print") || !AcfSite(9,4,name) ||
        !AcfSite(26,2,"Print") || !AcfSite(27,2,name)) return FALSE;
    // Two pointer arguments, then four caller addresses in the diagnostic.
    for (i=0;i<6;i++) {
      j=1+i*4+(i>=2);
      if (acf_req[j]!=144 || acf_req[j+1]!=StrLen("&AcfDiag")+1 ||
          acf_req[j+2]!=-1 || acf_req[j+3]!=-1 ||
          acf_p[j]!=acf_p[j+2] || acf_p[j+1]!=acf_p[j+3] ||
          !AcfSite(j,3,"MStrPrint") || !AcfSite(j,4,"StrPrintFunSeg") ||
          !AcfSite(j,5,"StrPrintJoin") || !AcfSite(j,6+(i>=2),name) ||
          !AcfSite(j+1,2,"StrNew") || !AcfSite(j+2,2,"MStrPrint") ||
          !AcfSite(j+3,2,"StrPrintFunSeg")) return FALSE;
    }
    return TRUE;
  }
  for (i=0;i<acf_n;i++)
    if (AcfSite(i,3,"FilesFind") && (AcfSite(i,2,"SysTry") ||
                                    AcfSite(i,2,"SysUntry"))) ok=FALSE;
  if (mode==2) {
    p=de;
    ok=ok && p && !StrCmp(p->name,"Words.TXT") && !p->sub;
    if (p) p=p->next;
    ok=ok && p && !StrCmp(p->name,"Z.TXT") && !p->sub;
    if (p) p=p->next;
    ok=ok && p && !StrCmp(p->name,"A.TXT") && !p->sub && !p->next;
    for (j=0;j<acf_n;j++)
      if (AcfSite(j,2,"DirFilesSort")) break;
    if (j+7>=acf_n) ok=FALSE;
    else {
      ok=ok && acf_req[j]==16 && acf_req[j+2]==16 && acf_req[j+6]==24 &&
         AcfSite(j,3,"FilesFind2") && AcfSite(j+2,3,"DirFilesSort") &&
         AcfSite(j+2,4,"FilesFind2") && AcfSite(j+6,3,"FilesFind2");
      for (i=j;i<j+8;i+=2)
        if (i==j+4) {
          if (!AcfSite(i,2,"DirEntryDel") || !AcfSite(i,3,"DirFilesFlatten") ||
              !AcfSite(i+1,2,"DirEntryDel") || !AcfSite(i+1,4,"FilesFind2"))
            ok=FALSE;
        } else if (acf_p[i]!=acf_p[i+1] || acf_req[i+1]!=-1 ||
                   !AcfSite(i+1,2,"DirFilesSort")) ok=FALSE;
    }
    DirTreeDel(de);
  } else {
    ok=ok && acf_req[0]==sizeof(CDirEntry) && AcfSite(0,2,"FilesFind") &&
       AcfSite(0,3,"AcfFiles");
    if (mode==3)
      ok=ok && de && de==acf_p[0] && !StrCmp(de->name,"Words.TXT");
    else
      ok=ok && !de && acf_n>1 && acf_req[acf_n-1]==-1 &&
         acf_p[0]==acf_p[acf_n-1] && AcfSite(acf_n-1,2,"FilesFind");
    DirEntryDel(de);
  }
  return ok;
}

U0 ACWordFrames()
{
  CAutoCompleteGlbls saved;
  CAutoCompleteDictGlbls dict;
  Bool on=AutoComplete(OFF),enabled=Bt(&sys_run_level,RLf_AUTO_COMPLETE);
  I64 i,bits=0,letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U8 *dir=DirCur,*disk=CAlloc(256*BLK_SIZE),buf[BLK_SIZE];
  CArcCompress *arc=buf;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  write=&RedSeaFileWrite;
  MemCpy(&saved,&ac,sizeof(CAutoCompleteGlbls));
  MemCpy(&dict,&acd,sizeof(CAutoCompleteDictGlbls));
  bd->max_blk=255;
  bd->RAM_dsk=disk;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter) && Fs->cur_dv->bd==bd) {
    StrCpy(buf,"A!b..ab...one two ab");
    buf[1]=CH_CURSOR;
    FileWrite("Words.TXT",buf,StrLen(buf));
    MemSet(buf,0,sizeof(buf));
    arc->compressed_size=sizeof(CArcCompress);
    arc->compression_type=255;
    (*write)(Fs->cur_dv,Fs->cur_dir,"Bad.HC.Z",buf,sizeof(CArcCompress),Now,
             RS_ATTR_COMPRESSED);
    for (i=0;i<4;i++)
      if (AcfRun(i)) Bts(&bits,i);
    DirMk("Adam");
    FileWrite("Adam/Z.TXT","Z",1);
    FileWrite("Adam/A.TXT","A",1);
    for (i=0;i<5;i++)
      if (AcfFiles(i)) Bts(&bits,i+9);
    DirMk("Adam/AutoComplete");
    MemSet(buf,0,16);
    buf[0]=ACD_WORD_CHAR;
    StrCpy(buf+1,"Apple");
    StrCpy(buf+9,"Pear");
    buf[14]=1;
    buf[15]=2;
    FileWrite(ACD_WORD_FILENAME,buf,16);
    ac.hash_table=HashTableNew(16,adam_task);
    ac.cur_word=AStrNew("prior");
    acd.word_lst=AStrNew("old");
    acd.word_lst_size=4;
    if (AcfReload(FALSE,buf)) bits|=16;
    if (AcfReload(TRUE,buf)) bits|=32;
    if (AcfSpawn) bits|=0x4000;
    if (AcfTaskDel) bits|=0x8000;
    if (AcfParent) bits|=0x10000;
    for (i=CT_NONE;i<=CT_8_BIT;i++)
      if (AcfArchive(i)) Bts(&bits,i+5);
    HashTableDel(ac.hash_table);
    Free(ac.cur_word);
    Free(acd.word_lst);
    Cd(dir);
  }
  MemCpy(&ac,&saved,sizeof(CAutoCompleteGlbls));
  MemCpy(&acd,&dict,sizeof(CAutoCompleteDictGlbls));
  LBEqu(&sys_run_level,RLf_AUTO_COMPLETE,enabled);
  BlkDevDel(bd);
  Free(disk);
  Free(dir);
  AutoComplete(on);
  "AC word frames %X DONE\n",bits;
}

ACWordFrames;
