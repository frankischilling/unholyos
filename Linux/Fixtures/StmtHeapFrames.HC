// Trace Compiler/PrsStmt.HC by Terry A. Davis.
#ifaot
import Bool PrsStmt(CCmpCtrl *cc,I64 tries=0,CCodeMisc *stop=NULL,I64 flags=8);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#else
extern Bool PrsStmt(CCmpCtrl *cc,I64 tries=0,CCodeMisc *stop=NULL,I64 flags=8);
#ifndef COCInit
extern U0 COCInit(CCmpCtrl *cc);
#endif
#ifndef COCDel
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#endif
#endif

CTask *sh_owner;
I64 sh_n,sh_pc[192][3],sh_size[192];
U8 *sh_ptr[192];

U0 ShAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==sh_owner && sh_n<192) {
    j=sh_n++;
    bp=*bp;
    sh_size[j]=bp[2];
    sh_ptr[j]=p;
    for (i=0;i<3;i++) sh_pc[j][i]=Caller(i+1);
  }
}

U0 ShFree(U8 *p)
{
  I64 i,j;
  if (Fs==sh_owner && sh_n<192) {
    j=sh_n++;
    sh_size[j]=-1;
    sh_ptr[j]=p;
    for (i=0;i<3;i++) sh_pc[j][i]=Caller(i+1);
  }
}

Bool ShSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(sh_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

I64 StmtHeapFrames(U8 *src,Bool loop)
{
  U8 *old_a=ext[EXT_HEAPLOG_MALLOC],*old_f=ext[EXT_HEAPLOG_FREE];
  CCmpCtrl *cc;
  CCodeMisc *jt,**t;
  I64 bits=0,sp,j,k=0,a[12];
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  cc=CmpCtrlNew(StrNew(src));
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  Lex(cc);
  sh_owner=Fs;
  sh_n=0;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&ShAlloc;
    ext[EXT_HEAPLOG_FREE]=&ShFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    PrsStmt(cc);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=old_a;
  ext[EXT_HEAPLOG_FREE]=old_f;
  if (GetRSP==sp && !cc->error_cnt && !cc->warning_cnt && sh_n<192 &&
      cc->token==TK_I64 && cc->cur_i64==42) bits|=1;
  if (loop) {
    for (j=0;j<sh_n && k<12;j++)
      if (ShSite(j,2,"PrsFor") && (ShSite(j,1,"COCPush") ||
          ShSite(j,1,"COCPop") || ShSite(j,1,"COCAppend"))) a[k++]=j;
    if (k==4) {
      if (sh_size[a[0]]==sizeof(CCodeCtrl) && ShSite(a[0],1,"COCPush") &&
          sh_size[a[1]]==sizeof(CCodeCtrl) && ShSite(a[1],1,"COCPush")) bits|=2;
      if (ShSite(a[2],1,"COCPop") && sh_size[a[2]]==-1 &&
          sh_ptr[a[2]]==sh_ptr[a[0]]) bits|=4;
      if (ShSite(a[3],1,"COCAppend") && sh_size[a[3]]==-1 &&
          sh_ptr[a[3]]==sh_ptr[a[1]]) bits|=8;
    }
  } else {
    for (j=0;j<sh_n && k<12;j++)
      if (ShSite(j,1,"PrsSwitch") && ShSite(j,2,"PrsStmt")) a[k++]=j;
    if (k==11) {
      for (j=0;j<5;j++)
        if (sh_size[a[j]]!=32 || !ShSite(a[j],0,"MAlloc")) break;
      if (j==5 && sh_size[a[5]]==512 && ShSite(a[5],0,"MAlloc")) bits|=2;
      for (j=0;j<5;j++)
        if (sh_size[a[6+j]]!=-1 || !ShSite(a[6+j],0,"Free") ||
            sh_ptr[a[6+j]]!=sh_ptr[a[4-j]]) break;
      if (j==5) bits|=4;
      jt=cc->coc.coc_next_misc;
      while (jt!=&cc->coc.coc_next_misc && jt->type!=CMT_JMP_TABLE) jt=jt->next;
      if (jt!=&cc->coc.coc_next_misc && jt->range==6 &&
          jt->jmp_table==sh_ptr[a[5]]) {
        t=jt->jmp_table;
        if (t[0]==jt->dft && t[0]!=t[1] && t[1]==t[2] && t[1]==t[3] &&
            t[1]==t[4] && t[4]!=t[5] && t[5]!=jt->dft) bits|=8;
      }
    }
  }
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return bits;
}

"Statement heap frames %X%X DONE\n",
    StmtHeapFrames("switch(1){case 4...1:break;case:break;default:break;} 42;",FALSE),
    StmtHeapFrames("for(;1;1+2) break; 42;",TRUE);
