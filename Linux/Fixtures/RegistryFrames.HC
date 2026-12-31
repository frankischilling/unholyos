// Terry A. Davis's Adam/ARegistry.HC and Adam/DolDoc/DocTree.HC.
// Use a child and a private registry. OneTimePopUp leaves its document
// on the caller's heap if the flag was already set.
CTask *rf_owner;
I64 rf_n,rf_pc[1024][7],rf_bits;
U8 *rf_addr[1024];

U0 RfRecord(U8 *p)
{
  I64 i,j;
  if (Fs==rf_owner && rf_n<1024) {
    j=rf_n++;
    rf_addr[j]=p;
    for (i=0;i<7;i++) rf_pc[j][i]=Caller(i+1);
  }
}

Bool RfSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j>=rf_n || !rf_pc[j][i]) return FALSE;
  h=FunSegFind(rf_pc[j][i],&off);
  return h && h->str && off>0 && ChkPtr(h->str) && !StrCmp(h->str,name);
}

U0 RfTask(I64 flags)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  CDoc *old=sys_registry_doc,*doc=DocNew;
  I64 sp=GetRSP;
  StrCpy(doc->filename.name,"T:/Scratch.HC.Z");
  sys_registry_doc=doc;
  rf_n=rf_bits=0;
  rf_owner=Fs;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&RfRecord;
    ext[EXT_HEAPLOG_FREE]=&RfRecord;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    if (!RegDft("Ab/Cd","35;\n") && RegDft("Ab/Cd","36;\n") &&
        RegCnt("Ab/Cd")==4) rf_bits|=1;
    if (RegWrite("Ab/Cd","%d;\n",37) && RegAppend("Ab/Cd","%d;\n",38) &&
        RegExe("Ab/Cd")==38) rf_bits|=2;
    if (!OneTimePopUp(&flags,0,NULL)) rf_bits|=4;
    AOnceFlush;
    OnceFlush;
    AOnce("%d;",67);
    Once("%d;",68);
    AOnceDrv('T',"%d;",69);
    OnceDrv('T',"%d;",70);
    if (RegCnt("Once/Adam")>2 && RegCnt("Once/User")>2) rf_bits|=8;
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  rf_owner=NULL;
  sys_registry_doc=old;
  if (GetRSP==sp && !doc->owning_task) rf_bits|=16;
  DocDel(doc);
}

I64 RegistryFrames()
{
  I64 i;
  CTask *child;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  child=Spawn(&RfTask,1,"Registry",-1,Fs);
  if (!child) return 0;
  while (TaskValidate(child)) Yield;
  if (rf_n>=1024) return 0;
  if (RfSite(0,1,"StrNew") && RfSite(0,2,"DocTreeFind") && RfSite(0,3,"RegDft") &&
      RfSite(0,4,"RfTask") && RfSite(1,1,"DocTreeFind") && RfSite(2,0,"Free") &&
      RfSite(3,0,"Free") && rf_addr[0]==rf_addr[2] && rf_addr[1]==rf_addr[3])
    rf_bits|=32;
  for (i=0;i<rf_n;i++) {
    if (RfSite(i,1,"StrNew")) {
      if (RfSite(i,2,"DocTreeMake") && RfSite(i,3,"RegDft")) rf_bits|=64;
      if (RfSite(i,2,"DocTreeFind") && RfSite(i,3,"RegCnt")) rf_bits|=128;
    }
    if (RfSite(i,1,"StrPrintJoin")) {
      if (RfSite(i,2,"DocTreeWriteJoin") && RfSite(i,3,"RegWrite")) {
        if (RfSite(i,4,"RfTask")) rf_bits|=256;
        if (RfSite(i,4,"AOnceFlush")) rf_bits|=512;
        if (RfSite(i,4,"OnceFlush")) rf_bits|=1024;
      }
      if (RfSite(i,2,"DocTreeAppendJoin") && RfSite(i,3,"RegAppend")) {
        if (RfSite(i,4,"RfTask")) rf_bits|=2048;
        if (RfSite(i,4,"AOnce")) rf_bits|=4096;
        if (RfSite(i,4,"Once")) rf_bits|=8192;
        if (RfSite(i,4,"AOnceDrv")) rf_bits|=16384;
        if (RfSite(i,4,"OnceDrv")) rf_bits|=32768;
      }
    }
    if (RfSite(i,1,"MAllocIdent") && RfSite(i,2,"DocEntryCopy") &&
        RfSite(i,3,"DocCopy") && RfSite(i,4,"DocTreeExe") && RfSite(i,5,"RegExe"))
      rf_bits|=131072;
    if (RfSite(i,1,"CAlloc")) {
      if (RfSite(i,2,"DocNew") && RfSite(i,3,"OneTimePopUp")) rf_bits|=65536;
      if (RfSite(i,2,"CmpCtrlNew") && RfSite(i,3,"ExeDoc") &&
          RfSite(i,4,"DocTreeExe") && RfSite(i,5,"RegExe")) rf_bits|=262144;
      if (RfSite(i,2,"LexFilePush") && RfSite(i,3,"LexAttachDoc") &&
          RfSite(i,4,"ExeDoc") && RfSite(i,5,"DocTreeExe") && RfSite(i,6,"RegExe"))
        rf_bits|=524288;
    }
    if (RfSite(i,1,"SysTry") && RfSite(i,2,"ExeDoc") &&
        RfSite(i,3,"DocTreeExe") && RfSite(i,4,"RegExe")) rf_bits|=1048576;
  }
  return rf_bits;
}

"Registry frames %X DONE\n",RegistryFrames;
