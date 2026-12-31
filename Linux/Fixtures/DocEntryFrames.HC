// Terry A. Davis's Adam/DolDoc/DocRun.HC sends each non-popup macro
// through In or InStr. Capture the first two calls before resolving names.
CTask *def_owner;
I64 def_count,def_pc[2][5];

U0 DefAlloc(U8 *p)
{
  I64 i,j;
  if (p && Fs==def_owner && def_count<2) {
    j=def_count++;
    for (i=0;i<5;i++) def_pc[j][i]=Caller(i+1);
  }
}

Bool DefSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(def_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

U0 DocEntryFrames()
{
  CDoc *doc=DocNew;
  CDocEntry *e=DocPrint(doc,"$$MA-X,\"Entry\",LM=\"\"$$");
  U8 *save=ext[EXT_HEAPLOG_MALLOC],*sp,*name;
  I64 i,frames=0,results=0,noreg action,noreg result;
  Bool filter=LBts(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
  Free(e->left_macro);
  e->left_macro=e->right_macro=NULL;
  def_owner=Fs;
  for (i=0;i<8;i++) {
    if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) break;
    e->de_flags&=~(DOCEF_LEFT_MACRO|DOCEF_RIGHT_MACRO|
                   DOCEF_LEFT_IN_STR|DOCEF_RIGHT_IN_STR);
    if (i&1) {
      doc->cmd_U8='\n';
      e->de_flags|=DOCEF_RIGHT_MACRO;
    } else {
      doc->cmd_U8=CH_SPACE;
      e->de_flags|=DOCEF_LEFT_MACRO;
    }
    if (i&2) {
      name="InStr";
      e->de_flags|=DOCEF_LEFT_IN_STR|DOCEF_RIGHT_IN_STR;
      if (i&4) {
        e->left_macro=StrNew("0;");
        e->right_macro=StrNew("1;");
      }
    } else {
      name="In";
      if (i&4) {
        // In queues text at the next prompt. Leave it empty for the next test.
        e->left_macro=StrNew("");
        e->right_macro=StrNew("");
      }
    }
    def_count=action=0;
    result=-8;
    sp=GetRSP;
    try {
      ext[EXT_HEAPLOG_MALLOC]=&DefAlloc;
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      result=DocEntryRun(doc,e,FALSE,&action);
    } catch
      Fs->catch_except=TRUE;
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=save;
    if (def_count==2 && DefSite(0,0,"MAlloc") && DefSite(0,1,"SysTry") &&
        DefSite(0,2,"DocEntryRun") && DefSite(1,0,"MAlloc") &&
        DefSite(1,1,"StrPrintJoin") && DefSite(1,2,name) &&
        DefSite(1,3,"DocEntryRun") && DefSite(1,4,"DocEntryFrames"))
      frames|=1<<i;
    if (GetRSP==sp && result==DOCM_CANCEL && action==1 &&
        doc->cmd_U8==CH_SPACE && doc->owning_task==Fs)
      results|=1<<i;
    Free(e->left_macro);
    Free(e->right_macro);
    e->left_macro=e->right_macro=NULL;
  }
  if (!filter) LBtr(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
  DocUnlock(doc);
  DocDel(doc);
  "\nEntry frames %X %X DONE\n",frames,results;
}

DocEntryFrames;
