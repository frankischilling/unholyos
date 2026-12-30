// Inspect relocation ownership and callers in Terry A. Davis's
// Compiler/Asm.HC, AsmResolve.HC and AsmLib.HC.
extern Bool AsmStoreNum(CCmpCtrl *cc,CAsmNum2 *n,I64 cnt,Bool U8_avail);
extern U0 AOTLocalsResolve(CCmpCtrl *cc);
extern U0 AOTGlblsResolve(CCmpCtrl *cc,CAOT *aot);

CTask *ar_task;
I64 ar_n,ar_req[96],ar_pc[96][11];
U8 *ar_p[96];

U0 ArAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==ar_task && ar_n<96) {
    j=ar_n++;
    ar_p[j]=p;
    bp=*bp;
    ar_req[j]=bp[2];
    for (i=0;i<11;i++) ar_pc[j][i]=Caller(i);
  }
}

U0 ArFree(U8 *p)
{
  I64 i,j;
  if (Fs==ar_task && ar_n<96) {
    j=ar_n++;
    ar_p[j]=p;
    ar_req[j]=-1;
    for (i=0;i<11;i++) ar_pc[j][i]=Caller(i);
  }
}

U8 *ArName(I64 j,I64 i)
{
  I64 off;
  CHash *h=FunSegFind(ar_pc[j][i],&off);
  if (h && h->str && off>0) return h->str;
  return "?";
}

U8 *ArCode()
{
  I64 type;
  CCmpCtrl *cc=CmpCtrlNew("40+2;",CCF_DONT_FREE_BUF);
  U8 *code;
  Lex(cc);
  code=LexStmt2Bin(cc,&type);
  CmpCtrlDel(cc);
  return code;
}

CAsmUndefHash *ArNode(CHashExport *sym)
{
  CAsmUndefHash *node=CAlloc(sizeof(CAsmUndefHash));
  node->hash=sym;
  return node;
}

U8 *ar_outer;

Bool ArEvent(I64 j,I64 size,U8 *p,...)
{
  I64 i;
  if (j>=ar_n || p!=ar_p[j] || size!=ar_req[j] || size>=0 && !p) return FALSE;
  if (size<0) {
    if (StrCmp(ArName(j,1),"Free")) return FALSE;
  } else if (StrCmp(ArName(j,1),"MAlloc")) return FALSE;
  for (i=0;i<argc;i++)
    if (StrCmp(ArName(j,i+2),argv[i])) return FALSE;
  return !StrCmp(ArName(j,i+2),ar_outer);
}

Bool ArSymbol(I64 j,U8 *p)
{
  return ArEvent(j,-1,p,"HashDel","HashTableDel","AOTLocalsResolve");
}

Bool ArRelease(I64 j,U8 *code,U8 *node,U8 *site,U8 *caller)
{
  return ArEvent(j,-1,code,caller) &&
         ArEvent(j+1,-1,node,"LinkedLstDel",caller) &&
         ArEvent(j+2,-1,site,caller);
}

Bool ArTrace(I64 k)
{
  I64 j,sp=GetRSP;
  Bool ok=FALSE;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*s;
  CCmpCtrl *cc=CmpCtrlNew("label;",CCF_DONT_FREE_BUF);
  CAOT *aot=CAlloc(sizeof(CAOT));
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CAOTImportExport *ie,*head=&aot->next_ie;
  CHashTable *table=HashTableNew(16);
  CHashExport *sym=CAlloc(sizeof(CHashExport));
  CAsmNum2 n;
  CHashTable *locals;
  CHash **body;
  U8 *imported=NULL;
  MemSet(&n,0,sizeof(CAsmNum2));
  Lex(cc);
  QueInit(head);
  cc->aot=aot;
  cc->aotc=ctrl;
  ctrl->bin=CAlloc(sizeof(CAOTBinBlk));
  cc->htc.glbl_hash_table=table;
  cc->htc.hash_table_lst=cc->htc.local_hash_table=HashTableNew(16);
  cc->htc.local_hash_table->next=table;
  locals=cc->htc.local_hash_table;
  body=locals->body;
  n.U8_cnt=1<<k;
  n.imm_flag=TRUE;
  n.num.i=0x1234;
  sym->str=StrNew("label");
  sym->type=HTT_EXPORT_SYS_SYM;
  if (k)
    HashAdd(sym,table);
  else
    HashAdd(sym,cc->htc.local_hash_table);
  if (k<2) {
    n.num.machine_code=ArCode;
    if (!k)
      n.num.local_asm_undef_hash=ArNode(sym);
    else {
      sym->use_cnt=1;
      sym->type|=HTF_IMPORT|HTF_UNRESOLVED|HTF_IMM;
      sym->import_name=StrNew("actual");
      n.num.glbl_asm_undef_hash=ArNode(sym);
    }
  } else {
    n.num.abs_cnts.abs_addres=1;
    sym->type|=HTF_EXPORT;
    sym->src_link=StrNew("test,5");
    sym->val=43;
  }
  s=sym->str;
  if (k==3)
    ctrl->rip=AOT_BIN_BLK_SIZE-3;
  ar_task=Fs;
  ar_n=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&ArAlloc;
    ext[EXT_HEAPLOG_FREE]=&ArFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    AsmStoreNum(cc,&n,1,FALSE);
    if (k==1) imported=ctrl->glbl_unresolved->str;
    if (!k)
      AOTLocalsResolve(cc);
    else
      AOTGlblsResolve(cc,aot);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  ar_task=NULL;
  ar_outer="ArTrace";
  ie=head->next;
  if (sp==GetRSP)
    switch (k) {
      case 0:
        ok=ar_n==14 && ctrl->bin->body[0]==42 && !ctrl->local_unresolved &&
           ArEvent(0,sizeof(CAsmUnresolvedRef),ar_p[0],"AsmUnresolvedAdd","AsmStoreNum") &&
           ArRelease(1,n.num.machine_code,n.num.local_asm_undef_hash,ar_p[0],"AOTLocalsResolve") &&
           ArSymbol(4,s) && ArSymbol(5,NULL) && ArSymbol(6,NULL) &&
           ArSymbol(7,NULL) && ArSymbol(8,NULL) && ArSymbol(9,sym) &&
           ArEvent(10,-1,body,"HashTableDel","AOTLocalsResolve") &&
           ArEvent(11,-1,locals,"HashTableDel","AOTLocalsResolve") &&
           ArEvent(12,sizeof(CHashTable),cc->htc.local_hash_table,"CAlloc",
                   "HashTableNew","AOTLocalsResolve") &&
           ArEvent(13,16*sizeof(CHash *),cc->htc.local_hash_table->body,"CAlloc",
                   "HashTableNew","AOTLocalsResolve");
        break;
      case 1:
        ok=ar_n==7 && ctrl->bin->body[0]==42 && ie!=head && ie->next==head &&
           ArEvent(0,sizeof(CAsmUnresolvedRef),ar_p[0],"AsmUnresolvedAdd","AsmStoreNum") &&
           ArEvent(1,6,imported,"StrNew","AsmUnresolvedAdd","AsmStoreNum") &&
           ArEvent(2,sizeof(CAOTImportExport),ie,"CAlloc","AsmResolve","AOTGlblsResolve") &&
           ArRelease(3,n.num.machine_code,n.num.glbl_asm_undef_hash,ar_p[0],"AOTGlblsResolve") &&
           ArEvent(6,7,ie->str,"StrNew","AOTGlblsResolve") &&
           !StrCmp(imported,"label") && !StrCmp(ie->str,"actual");
        if (ok) Free(imported);
        break;
      case 2: case 3:
        j=k-1;
        ok=ar_n==j+3 && ie!=head && ie->next==head && ie->rip==43 &&
           ArEvent(0,sizeof(CAOTAbsAddr),ctrl->abss,"CAlloc","AsmStoreNum") &&
           (k==2 || ArEvent(1,sizeof(CAOTBinBlk),ctrl->bin->next,"CAlloc",
                            "AOTStoreCodeU8","AOTStoreCodeU64","AsmStoreNum")) &&
           ArEvent(j,sizeof(CAOTImportExport),ie,"CAlloc","AOTGlblsResolve") &&
           ArEvent(j+1,6,ie->str,"StrNew","AOTGlblsResolve") &&
           ArEvent(j+2,7,ie->src_link,"StrNew","AOTGlblsResolve") &&
           !StrCmp(ie->str,"label") && !StrCmp(ie->src_link,"test,5");
        break;
    }
  while ((ie=head->next)!=head) {
    QueRem(ie);
    Free(ie->str);
    Free(ie->src_link);
    Free(ie);
  }
  HashTableDel(cc->htc.local_hash_table);
  HashTableDel(table);
  LinkedLstDel(ctrl->abss);
  LinkedLstDel(ctrl->bin);
  Free(ctrl);
  Free(aot);
  CmpCtrlDel(cc);
  return ok;
}

extern U0 AOTStoreCodeU8(CCmpCtrl *cc,U8 b);
extern U0 AOTStoreCodeU32(CCmpCtrl *cc,U32 d);
extern U0 AOTStoreCodeU64(CCmpCtrl *cc,U64 q);
extern U0 AOTStoreCodeU8At(CCmpCtrl *cc,I64 rip,...);
extern U0 AsmResolve(CCmpCtrl *cc,CAsmUnresolvedRef *ref,U8 *label,Bool undefined);

Bool ArSites(I64 j,U8 *path)
{
  return ArEvent(j,sizeof(CAsmUnresolvedRef),ar_p[j],"AsmUnresolvedAdd","AsmStoreNum",
                 path,"PrsAsmBlk") &&
         ArEvent(j+1,sizeof(CAOTAbsAddr),ar_p[j+1],"CAlloc","AsmStoreNum",path,"PrsAsmBlk");
}

Bool ArBlocks(I64 k)
{
  U0 (*parse)(CCmpCtrl *,I64);
  I64 sp=GetRSP,n=AOT_BIN_BLK_SIZE,len=sizeof(CAOTBinBlk);
  Bool ok=FALSE;
  CAOTBinBlk *blk;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U8 *src="{DU16 @@Data; MOV RAX,@@Data @@Data: NOP}";
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CAsmUnresolvedRef ref;
  parse=&PrsAsmBlk;
  MemSet(&ref,0,sizeof(CAsmUnresolvedRef));
  ref.machine_code=ArCode;
  ref.type=IET_IMM_I64;
  ref.rip=n-3;
  cc->aotc=ctrl;
  ctrl->org=INVALID_PTR;
  ctrl->bin=CAlloc(sizeof(CAOTBinBlk));
  cc->htc.hash_table_lst=cc->htc.local_hash_table=HashTableNew(16);
  cc->htc.local_hash_table->next=cc->htc.glbl_hash_table=HashTableNew(16);
  cc->htc.glbl_hash_table->next=cmp.asm_hash;
  Lex(cc);
  ctrl->rip=n;
  if (k==4) ctrl->rip--;
  if (k==9) ctrl->rip=0;
  ar_task=Fs;
  ar_n=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&ArAlloc;
    ext[EXT_HEAPLOG_FREE]=&ArFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (k) {
      case 4: AOTStoreCodeU32(cc,0x11223344); break;
      case 5: AOTStoreCodeU64(cc,0x1122334455667788); break;
      case 6: AOTStoreCodeU8(cc,0x71); break;
      case 7: AOTStoreCodeU8At(cc,2*n+5,1,2,3); break;
      case 8: AsmResolve(cc,&ref,"patch",FALSE); break;
      case 9: (*parse)(cc,0); break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  ar_task=NULL;
  ar_outer="ArBlocks";
  blk=ctrl->bin->next;
  if (sp==GetRSP && (k==9 || blk && ar_n==1+(k==7)))
    switch (k) {
      case 4:
        ok=ctrl->bin->body[n-1]==0x44 && blk->body[2]==0x11 &&
           ArEvent(0,len,blk,"CAlloc","AOTStoreCodeU8","AOTStoreCodeU32");
        break;
      case 5:
        ok=blk->body[0]==0x88 && blk->body[7]==0x11 &&
           ArEvent(0,len,blk,"CAlloc","AOTStoreCodeU64");
        break;
      case 6:
        ok=blk->body[0]==0x71 && ArEvent(0,len,blk,"CAlloc","AOTStoreCodeU8");
        break;
      case 7:
        ok=ctrl->rip==n && ctrl->num_bin_U8s==2*n+8 && blk->next &&
           blk->next->body[7]==3 && ArEvent(0,len,blk,"CAlloc","AOTStoreCodeU8At") &&
           ArEvent(1,len,blk->next,"CAlloc","AOTStoreCodeU8At");
        break;
      case 8:
        ok=ctrl->num_bin_U8s==n+5 && ctrl->bin->body[n-3]==42 &&
           ArEvent(0,len,blk,"CAlloc","AOTStoreCodeU8At","AsmResolve");
        break;
      case 9:
        ok=ar_n==68 && ArSites(22,"PrsAsmDefine") && ArSites(48,"PrsAsmInst") &&
           ArEvent(54,-1,ar_p[48],"AOTLocalsResolve","PrsAsmBlk") &&
           ArEvent(57,-1,ar_p[22],"AOTLocalsResolve","PrsAsmBlk") &&
           !ctrl->local_unresolved && ctrl->abss==ar_p[49] && ctrl->abss->next==ar_p[23] &&
           ctrl->bin->body[0]==ctrl->rip-1 && ctrl->bin->body[ctrl->rip-1]==0x90;
        break;
    }
  Free(ref.machine_code);
  HashTableDel(cc->htc.local_hash_table);
  HashTableDel(cc->htc.glbl_hash_table);
  LinkedLstDel(ctrl->abss);
  LinkedLstDel(ctrl->bin);
  Free(ctrl);
  CmpCtrlDel(cc);
  return ok;
}

U0 ArCheck()
{
  I64 i,mask=0;
  for (i=0;i<4;i++)
    if (ArTrace(i)) Bts(&mask,i);
  for (i=4;i<10;i++)
    if (ArBlocks(i)) Bts(&mask,i);
  "Relocation callers %X DONE\n",mask;
}
ArCheck;
