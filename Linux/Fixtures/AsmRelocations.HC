// Inspect relocation ownership and callers in Terry A. Davis's
// Compiler/Asm.HC, AsmResolve.HC, AsmLib.HC, PrsExp.HC, PrsLib.HC
// and optimizer passes 0 through 6.
extern Bool AsmStoreNum(CCmpCtrl *cc,CAsmNum2 *n,I64 cnt,Bool U8_avail);
extern U0 AOTLocalsResolve(CCmpCtrl *cc);
extern U0 AOTGlblsResolve(CCmpCtrl *cc,CAOT *aot);

CTask *ar_task;
I64 ar_n,ar_req[96],ar_pc[96][13];
U8 *ar_p[96];

U0 ArAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==ar_task && ar_n<96) {
    j=ar_n++;
    ar_p[j]=p;
    bp=*bp;
    ar_req[j]=bp[2];
    for (i=0;i<13;i++) ar_pc[j][i]=Caller(i);
  }
}

U0 ArFree(U8 *p)
{
  I64 i,j;
  if (Fs==ar_task && ar_n<96) {
    j=ar_n++;
    ar_p[j]=p;
    ar_req[j]=-1;
    for (i=0;i<13;i++) ar_pc[j][i]=Caller(i);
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

// Both operands compile @@Data. The first creates the symbol and parser
// stack. The second reuses them and reads the label that follows MOV.
Bool ArExpr(I64 j,I64 size,I64 owner,...)
{
  I64 i;
  if (j>=ar_n || ar_req[j]!=size || !ar_p[j] || owner>=0 && ar_p[j]!=ar_p[owner])
    return FALSE;
  if (size<0) {
    if (StrCmp(ArName(j,1),"Free")) return FALSE;
  } else if (StrCmp(ArName(j,1),"MAlloc")) return FALSE;
  for (i=0;i<argc;i++)
    if (StrCmp(ArName(j,i+2),argv[i])) return FALSE;
  i+=2;
  if (StrCmp(ArName(j,i++),"LexExpression2Bin")) return FALSE;
  if (!StrCmp(ar_outer,"ArOperand")) return !StrCmp(ArName(j,i),ar_outer);
  if (StrCmp(ArName(j,i++),"IsLexExpression2Bin")) return FALSE;
  if (j<30) {
    if (StrCmp(ArName(j,i++),"PrsAsmDefine")) return FALSE;
  } else if (StrCmp(ArName(j,i++),"PrsAsmImm") ||
             StrCmp(ArName(j,i++),"PrsAsmArg")) return FALSE;
  return !StrCmp(ArName(j,i++),"PrsAsmBlk") && !StrCmp(ArName(j,i),ar_outer);
}

Bool ArExpression(I64 start)
{
  I64 j=start,first,ret,i,sz=sizeof(CIntermediateCode);
  U8 *term="PrsUnaryTerm",*body="PrsExpression2",*expr="PrsExpression";
  if (!ArExpr(j++,sizeof(CCodeCtrl),-1,"COCPush") ||
      !ArExpr(j++,sizeof(CPrsStk),-1,expr) ||
      !ArExpr(j++,sizeof(CExcept),-1,"SysTry",expr)) return FALSE;
  if (start==4 && !ArExpr(j++,sizeof(CHashExport),-1,"CAlloc",term,body,expr))
    return FALSE;
  if (!ArExpr(j++,sizeof(CAsmUndefHash),-1,term,body,expr)) return FALSE;
  first=j;
  for (i=0;i<2;i++)
    if (!ArExpr(j++,sz,-1,"ICAdd",term,body,expr)) return FALSE;
  if (start==30 && (!ArExpr(j++,-1,29,"Lex",term,body,expr) ||
      !ArExpr(j++,7,-1,"StrNew","Lex",term,body,expr))) return FALSE;
  if (!ArExpr(j++,-1,start+2,"SysUntry",expr) ||
      !ArExpr(j++,-1,start+1,expr)) return FALSE;
  ret=j;
  if (!ArExpr(j++,sz,-1,"ICAdd") || !ArExpr(j++,sz,-1,"ICAdd")) return FALSE;
  if (start==4 && !ArExpr(j++,sizeof(CPrsStk),-1,"OptPass012","COCCompile"))
    return FALSE;
  if (!ArExpr(j++,-1,first,"OptFree","OptPass6","COCCompile") ||
      !ArExpr(j++,9,-1,"COCCompile")) return FALSE;
  if (!ArExpr(j++,-1,first+1,"QueDel","COCDel","COCCompile")) return FALSE;
  for (i=0;i<2;i++)
    if (!ArExpr(j++,-1,ret+i,"QueDel","COCDel","COCCompile")) return FALSE;
  return j==start+17 && ArExpr(j,-1,start,"COCPop");
}

Bool ArBlockEvents(CCmpCtrl *cc,U8 *first,U8 *locals,U8 *body)
{
  I64 i;
  CHashTable *table=cc->htc.local_hash_table;
  if (ar_n!=68 ||
      !ArEvent(0,-1,first,"Lex","PrsAsmBlk") ||
      !ArEvent(1,5,ar_p[1],"StrNew","Lex","PrsAsmBlk") ||
      !ArEvent(2,-1,ar_p[1],"Lex","PrsAsmBlk") ||
      !ArEvent(3,7,ar_p[3],"StrNew","Lex","PrsAsmBlk") ||
      !ArExpression(4) || !ArSites(22,"PrsAsmDefine") ||
      !ArEvent(24,-1,NULL,"Lex","PrsAsmDefine","PrsAsmBlk") ||
      !ArEvent(25,4,ar_p[25],"StrNew","Lex","PrsAsmDefine","PrsAsmBlk") ||
      !ArEvent(26,-1,ar_p[25],"Lex","PrsAsmBlk") ||
      !ArEvent(27,4,ar_p[27],"StrNew","Lex","PrsAsmBlk") ||
      !ArEvent(28,-1,ar_p[27],"Lex","PrsAsmBlk") ||
      !ArEvent(29,7,ar_p[29],"StrNew","Lex","PrsAsmBlk") ||
      !ArExpression(30) || !ArSites(48,"PrsAsmInst") ||
      !ArEvent(50,-1,ar_p[37],"Lex","PrsAsmBlk") ||
      !ArEvent(51,4,ar_p[51],"StrNew","Lex","PrsAsmBlk")) return FALSE;
  if (!ArEvent(52,-1,ar_p[43],"AOTLocalsResolve","PrsAsmBlk") ||
      !ArEvent(53,-1,ar_p[33],"LinkedLstDel","AOTLocalsResolve","PrsAsmBlk") ||
      !ArEvent(54,-1,ar_p[48],"AOTLocalsResolve","PrsAsmBlk") ||
      !ArEvent(55,-1,ar_p[17],"AOTLocalsResolve","PrsAsmBlk") ||
      !ArEvent(56,-1,ar_p[8],"LinkedLstDel","AOTLocalsResolve","PrsAsmBlk") ||
      !ArEvent(57,-1,ar_p[22],"AOTLocalsResolve","PrsAsmBlk")) return FALSE;
  for (i=58;i<=63;i++)
    if (!ArEvent(i,-1,ar_p[i],"HashDel","HashTableDel","AOTLocalsResolve","PrsAsmBlk"))
      return FALSE;
  return ar_p[58]==ar_p[3] && ar_p[63]==ar_p[7] &&
         ArEvent(64,-1,body,"HashTableDel","AOTLocalsResolve","PrsAsmBlk") &&
         ArEvent(65,-1,locals,"HashTableDel","AOTLocalsResolve","PrsAsmBlk") &&
         ArEvent(66,sizeof(CHashTable),table,"CAlloc","HashTableNew",
                 "AOTLocalsResolve","PrsAsmBlk") &&
         ArEvent(67,16*sizeof(CHash *),table->body,"CAlloc","HashTableNew",
                 "AOTLocalsResolve","PrsAsmBlk");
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
  U8 *first,*locals,*body;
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
  first=cc->cur_str;
  locals=cc->htc.local_hash_table;
  body=cc->htc.local_hash_table->body;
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
        ok=ArBlockEvents(cc,first,locals,body) &&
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

Bool ArArgs(I64 k,I64 start,U8 *first)
{
  I64 j=start,push,arg,sz=sizeof(CCodeCtrl),i,limit=1,tail;
  U8 *term="PrsUnaryTerm",*body="PrsExpression2",*expr="PrsExpression";
  U8 *call="PrsFunCall",*ic="ICAdd";
  if (k==7) limit=2;
  if (!ArExpr(j++,sz,-1,"COCPush",call,term,body,expr)) return FALSE;
  if (k==3) {
    if (!ArExpr(j++,6,-1,"Lex",call,term,body,expr) ||
        !ArEvent(j++,-1,first,"Lex",call,term,body,expr,"LexExpression2Bin") ||
        !ArExpr(j++,6,-1,"Lex",call,term,body,expr) ||
        !ArExpr(j++,-1,4,"Lex",call,term,body,expr)) return FALSE;
  }
  for (i=0;i<limit;i++) {
    arg=j;
    if (!ArExpr(j++,sizeof(CExcept),-1,"SysTry",expr,call,term,body,expr))
      return FALSE;
    if (k==3 && !ArExpr(j++,sizeof(CCodeMisc),-1,"CAlloc","COCMiscNew",
                        term,body,expr,call,term,body,expr)) return FALSE;
    if (!ArExpr(j++,sizeof(CIntermediateCode),-1,ic,term,body,expr,call,term,body,expr) ||
        !ArExpr(j++,-1,arg,"SysUntry",expr,call,term,body,expr)) return FALSE;
    push=j;
    if (!ArExpr(j++,sz,-1,"COCPush",call,term,body,expr)) return FALSE;
    if (start==3 && !i &&
        !ArExpr(j++,sizeof(CPrsStk),-1,"OptPass012",call,term,body,expr)) return FALSE;
    if (!ArExpr(j++,-1,push,"COCPop",call,term,body,expr)) return FALSE;
    tail=j;
    if (!ArExpr(j++,sz,-1,"COCPush",call,term,body,expr)) return FALSE;
  }
  if (!ArExpr(j++,-1,start,"COCPop",call,term,body,expr) ||
      !ArExpr(j++,sizeof(CIntermediateCode),-1,ic,call,term,body,expr) ||
      !ArExpr(j++,-1,tail,"COCAppend",call,term,body,expr)) return FALSE;
  if (limit==2 && !ArExpr(j++,-1,10,"COCAppend",call,term,body,expr)) return FALSE;
  return ArExpr(j++,sizeof(CIntermediateCode),-1,ic,call,term,body,expr) &&
         ArExpr(j,sizeof(CIntermediateCode),-1,ic,call,term,body,expr);
}

Bool ArParse(I64 k,U8 *first)
{
  I64 j=3,sz=sizeof(CIntermediateCode),i;
  U8 *term="PrsUnaryTerm",*body="PrsExpression2",*expr="PrsExpression";
  U8 *ic="ICAdd",*op="PrsAddOp";
  switch (k) {
    case 1:
      if (!ArExpr(j++,sz,-1,ic,term,body,expr) || !ArExpr(j++,sz,-1,ic,term,body,expr) ||
          !ArExpr(j++,sz,-1,ic,op,body,expr)) return FALSE;
      break;
    case 2:
      if (!ArEvent(j++,-1,first,"Lex",term,body,expr,"LexExpression2Bin") ||
          !ArExpr(j++,4,-1,"StrNew","Lex",term,body,expr) ||
          !ArExpr(j++,sz,-1,ic,"PrsSizeOf",term,body,expr)) return FALSE;
      break;
    case 3:
    case 7:
      return ArArgs(k,3,first);
    case 4:
      if (!ArExpr(j++,sizeof(CExcept),-1,"SysTry",expr,term,body,expr) ||
          !ArExpr(j++,sz,-1,ic,term,body,expr,term,body,expr)) return FALSE;
      for (i=0;i<2;i++)
        if (!ArExpr(j++,sz,-1,ic,body,expr,term,body,expr)) return FALSE;
      if (!ArExpr(j++,sz,-1,ic,term,body,expr,term,body,expr) ||
          !ArExpr(j++,sz,-1,ic,op,body,expr,term,body,expr) ||
          !ArExpr(j++,-1,3,"SysUntry",expr,term,body,expr)) return FALSE;
      for (i=0;i<2;i++)
        if (!ArExpr(j++,sz,-1,ic,term,body,expr) || !ArExpr(j++,sz,-1,ic,op,body,expr))
          return FALSE;
      return TRUE;
    case 5:
      return ArArgs(k,3,first) && ArExpr(16,sz,-1,ic,body,expr) &&
             ArExpr(17,sz,-1,ic,body,expr) &&
             ArEvent(18,-1,first,"Lex",body,expr,"LexExpression2Bin") &&
             ArExpr(19,6,-1,"StrNew","Lex",body,expr) && ArArgs(k,20,first) &&
             ArExpr(32,sz,-1,ic,op,body,expr);
    case 8:
      if (!ArExpr(j++,sz,-1,ic,term,body,expr) ||
          !ArEvent(j++,-1,first,"Lex",term,body,expr,"LexExpression2Bin") ||
          !ArExpr(j++,10,-1,"StrNew","Lex",term,body,expr) ||
          !ArExpr(j++,sz,-1,ic,term,body,expr) ||
          !ArExpr(j++,sz,-1,ic,body,expr) || !ArExpr(j++,-1,7,"OptFree",body,expr) ||
          !ArExpr(j++,sz,-1,ic,body,expr))
        return FALSE;
      break;
    case 6:
      if (!ArExpr(j++,sz,-1,ic,term,body,expr)) return FALSE;
    case 0:
      if (!ArExpr(j++,sz,-1,ic,term,body,expr)) return FALSE;
      break;
  }
  if (!ArExpr(j++,sz,-1,ic,body,expr) || !ArExpr(j++,sz,-1,ic,body,expr)) return FALSE;
  if ((k==6 || k==8) && (!ArExpr(j++,sz,-1,ic,body,expr) || !ArExpr(j++,sz,-1,ic,op,body,expr)))
    return FALSE;
  if (!ArExpr(j++,sz,-1,ic,term,body,expr) || !ArExpr(j++,sz,-1,ic,op,body,expr))
    return FALSE;
  return k!=1 || ArExpr(j++,sz,-1,ic,op,body,expr) && ArExpr(j,sz,-1,ic,op,body,expr);
}

// Each release names the event that allocated the object. Check queue order
// across the optimizer passes, then check the surviving code and strings.
Bool ArFinish(I64 j,U8 *code,I64 size,Bool args,
              I64 pass3,I64 pass4,I64 pass6,I64 queued,...)
{
  I64 i;
  U8 *compile="COCCompile",*pass;
  if (!ArExpr(j++,-1,2,"SysUntry","PrsExpression") ||
      !ArExpr(j++,-1,1,"PrsExpression") ||
      !ArExpr(j++,sizeof(CIntermediateCode),-1,"ICAdd") ||
      !ArExpr(j++,sizeof(CIntermediateCode),-1,"ICAdd")) return FALSE;
  // Function arguments have already allocated the optimizer stack.
  if (!args)
    if (!ArExpr(j++,sizeof(CPrsStk),-1,"OptPass012",compile)) return FALSE;
  for (i=0;i<pass3+pass4+pass6;i++) {
    if (i<pass3) pass="OptPass3";
    else if (i<pass3+pass4) pass="OptPass4";
    else pass="OptPass6";
    if (!ArExpr(j++,-1,argv[i],"OptFree",pass,compile)) return FALSE;
  }
  if (!ArEvent(j++,size,code,compile,"LexExpression2Bin")) return FALSE;
  while (queued--)
    if (!ArExpr(j++,-1,argv[i++],"QueDel","COCDel",compile)) return FALSE;
  for (;i<argc;i++)
    if (!ArExpr(j++,-1,argv[i],"COCDel",compile)) return FALSE;
  return j==ar_n-1 && ArExpr(j,-1,0,"COCPop");
}

Bool ArValues(I64 k,U8 *code,U8 *first)
{
  if (!ArExpr(0,sizeof(CCodeCtrl),-1,"COCPush") ||
      !ArExpr(1,sizeof(CPrsStk),-1,"PrsExpression") ||
      !ArExpr(2,sizeof(CExcept),-1,"SysTry","PrsExpression") ||
      !ArParse(k,first)) return FALSE;
  switch (k) {
    case 0: return ArFinish(8,code,5,FALSE,4,0,1,2,3,4,5,6,7,10,11);
    case 1: return ArFinish(12,code,51,FALSE,2,0,3,6,6,10,3,4,8,5,7,9,11,14,15);
    case 2: return ArFinish(10,code,5,FALSE,4,0,1,2,5,6,7,8,9,12,13);
    case 3: return ArFinish(21,code,32,TRUE,0,0,0,6,17,10,19,20,23,24,6,9);
    case 4: return ArFinish(14,code,5,FALSE,8,0,1,2,4,5,6,7,8,10,11,12,13,16,17);
    case 5: return ArFinish(33,code,5,TRUE,10,0,1,2,12,5,14,15,16,17,28,22,30,31,32,35,36);
    case 6: return ArFinish(11,code,15,FALSE,4,1,1,4,3,6,7,9,4,5,8,10,13,14);
    case 7: return ArFinish(23,code,16,TRUE,0,0,2,5,12,5,18,21,22,25,26);
    case 8: return ArFinish(16,code,16,FALSE,4,0,1,6,3,11,12,14,6,9,10,13,15,18,19);
  }
  return FALSE;
}

I64 ar_factor=16;

Bool ArOperand(I64 k,U8 *src,I64 result)
{
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  U8 *first,*code=NULL,*m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  I64 sp=GetRSP;
  Bool ok;
  Lex(cc);
  first=cc->cur_str;
  ar_outer="ArOperand";
  ar_task=Fs;
  ar_n=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&ArAlloc;
    ext[EXT_HEAPLOG_FREE]=&ArFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    code=LexExpression2Bin(cc);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  ar_task=NULL;
  ok=code && GetRSP==sp && ArValues(k,code,first);
  if (ok) {
    // The second star dereferences address 5. Inspect the load, shift
    // and add without executing a read from the interrupt vector table.
    if (k==6)
      ok=code[0]==0x48 && code[1]==0x8B && code[2]==5 &&
         code+7+*(code+3)(I32 *)==5 && *(code+7)(U64 *)==0xC30AC08348E0D148;
    else
      ok=Call(code)==result;
  }
  Free(code);
  CmpCtrlDel(cc);
  return ok;
}

U0 ArCheck()
{
  I64 i,mask=0,operands=0;
  for (i=0;i<4;i++)
    if (ArTrace(i)) Bts(&mask,i);
  for (i=4;i<10;i++)
    if (ArBlocks(i)) Bts(&mask,i);
  if (ArOperand(0,"40+2;",42)) Bts(&operands,0);
  if (ArOperand(1,"3<4<=5;",1)) Bts(&operands,1);
  if (ArOperand(2,"sizeof(I64)+2;",10)) Bts(&operands,2);
  if (ArOperand(3,"StrLen(\"hello\");",5)) Bts(&operands,3);
  if (ArOperand(4,"(2+40)*4/2;",84)) Bts(&operands,4);
  if (ArOperand(5,"ToI64(1.5)+ToI64(2.0);",3)) Bts(&operands,5);
  if (ArOperand(6,"2**5+10;",0)) Bts(&operands,6);
  if (ArOperand(7,"MinI64(42,77);",42)) Bts(&operands,7);
  if (ArOperand(8,"2**&ar_factor+10;",42)) Bts(&operands,8);
  "Relocation callers %X %X DONE\n",mask,operands;
}
ArCheck;
