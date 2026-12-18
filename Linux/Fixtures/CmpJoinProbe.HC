// Compiler buffers from Terry A. Davis's Compiler/CMain.HC.
#ifaot
import CAOT *CmpJoin(CCmpCtrl *cc,I64 flags,U8 *map_name=NULL,U8 drv=0);
import CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
import U0 CmpFixUpJITAsm(CCmpCtrl *cc,CAOT *aot);
#else
extern CAOT *CmpJoin(CCmpCtrl *cc,I64 flags,U8 *map_name=NULL,U8 drv=0);
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
extern U0 CmpFixUpJITAsm(CCmpCtrl *cc,CAOT *aot);
#endif

U0 JoinDel(CAOT *a)
{
  CAOTImportExport *ie;
  if (!a) return;
  while ((ie=a->next_ie)!=&a->next_ie) {
    QueRem(ie);
    Free(ie->str);
    Free(ie->src_link);
    Free(ie);
  }
  LinkedLstDel(a->abss);
  Free(a->buf);
  QueRem(a);
  Free(a);
}

U0 CmpJoinProbe()
{
  CCmpCtrl *cc=CmpCtrlNew("asm { JoinFun:: MOV RAX,42 RET } 91;",CCF_DONT_FREE_BUF);
  CCmpCtrl *old=Fs->last_cc;
  CLexHashTableContext ctx;
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CAOT *a,parent;
  CAOTImportExport *ie;
  CAOTAbsAddr *ad;
  CHashExport *sym;
  U8 *b;
  I64 res=0,err=-1,warn=-1;
  Bool silent;
  Lex(cc);
  MemCpy(&ctx,&cc->htc,sizeof(ctx));
  a=CmpJoin(cc,CMPF_ASM_BLK);
  if (cc->token=='}' && !cc->aot && !cc->aotc && !cc->aot_depth)
    res|=1;
  if (!MemCmp(&cc->htc,&ctx,sizeof(ctx)) && !cc->error_cnt)
    res|=2;
  if (a) {
    b=a->buf;
    ie=a->next_ie;
    if (a->next==a && a->last==a && !a->parent_aot && !a->rip && !a->rip2)
      res|=4;
    if (a->org==INVALID_PTR && !a->max_align_bits && !a->heap_glbls && !a->abss)
      res|=8;
    if (b && a->aot_U8s==6 && b[0]==0xB8 && b[1]==42 && b[5]==0xC3)
      res|=16;
    if (ie!=&a->next_ie && ie==a->last_ie && ie->next==ie->last && ie->aot==a)
      res|=32;
    if (ie->type==IET_REL32_EXPORT && !ie->rip && !StrCmp(ie->str,"JoinFun"))
      res|=64;
    CmpFixUpJITAsm(cc,a);
    sym=HashFind("JoinFun",Fs->hash_table,HTT_EXPORT_SYS_SYM);
    if (sym && sym->val==b && Call(b)==42)
      res|=128;
    if (sym)
      HashRemDel(sym,Fs->hash_table);
    Free(b);
  }
  if (Lex(cc)==TK_I64 && cc->cur_i64==91) res|=256;
  CmpCtrlDel(cc);
  cc=CmpCtrlNew("NOP CLD RET;7",CCF_DONT_FREE_BUF);
  QueInit(&parent);
  cc->aot=&parent;
  cc->aotc=ctrl;
  cc->aot_depth=1;
  a=CmpJoin(cc,CMPF_ASM_BLK|CMPF_ONE_ASM_INS|CMPF_LEX_FIRST);
  if (cc->aot==&parent && cc->aotc==ctrl && cc->aot_depth==1 && cc->token==';')
    res|=512;
  if (a && a->parent_aot==&parent && parent.next==a && parent.last==a &&
      a->next==&parent && a->last==&parent)
    res|=1024;
  if (a && a->aot_U8s==3 && a->buf[0]==0x90 && a->buf[1]==0xFC && a->buf[2]==0xC3)
    res|=2048;
  JoinDel(a);
  cc->aot=NULL;
  cc->aotc=NULL;
  cc->aot_depth=0;
  Free(ctrl);
  CmpCtrlDel(cc);
  a=CmpBuf("",,&err,&warn);
  if (!err && !warn && Fs->last_cc==old) res|=4096;
  if (a && !a->buf && !a->aot_U8s && a->org==INVALID_PTR) res|=8192;
  if (a && a->next_ie==&a->next_ie && a->last_ie==a->next_ie) res|=16384;
  if (a && a->next==a && a->last==a && !a->parent_aot) res|=32768;
  JoinDel(a);
  a=CmpBuf("asm { ORG 0x4000; DU8 3 DUP(0xAB); ALIGN 8,0x90; DU16 0xDEAD; }",,&err,&warn);
  if (a && !err && !warn) {
    b=a->buf;
    if (a->org==0x4000 && a->max_align_bits==3) res|=0x10000;
    if (a->aot_U8s==10 && b && b!=0x4000) res|=0x20000;
    if (b[0]==0xAB && b[2]==0xAB && b[3]==0x90 && b[7]==0x90) res|=0x40000;
    if (b[8]==0xAD && b[9]==0xDE && a->next_ie==&a->next_ie) res|=0x80000;
  }
  JoinDel(a);
  a=CmpBuf("asm { DU8 65535 DUP(0xFE); DU32 0x44332211; }");
  if (a && a->aot_U8s==65539) {
    b=a->buf;
    if (b[0]==0xFE && b[65534]==0xFE) res|=0x100000;
    if (b[65535]==17 && b[65536]==34 && b[65537]==51 && b[65538]==68) res|=0x200000;
  }
  JoinDel(a);
  a=CmpBuf("asm { NOP JoinVal:: DU64 JoinVal; }",,&err,&warn);
  if (a && a->aot_U8s==9) {
    b=a->buf;
    ie=a->next_ie;
    if (ie!=&a->next_ie && ie->aot==a && ie->type==IET_REL32_EXPORT &&
        ie->rip==1 && !StrCmp(ie->str,"JoinVal")) res|=0x400000;
    if (a->abss && a->abss->type==AAT_ADD_U64 && a->abss->rip==1 && !a->abss->next)
      res|=0x800000;
    if (b[0]==0x90 && (b+1)(I64 *)[0]==1) res|=0x1000000;
    if (!HashFind("JoinVal",Fs->hash_table,HTT_EXPORT_SYS_SYM)) res|=0x2000000;
  }
  JoinDel(a);
  a=CmpBuf("42; 99;",,&err,&warn);
  if (a && !err && !warn) {
    ie=a->next_ie;
    if (ie!=&a->next_ie && ie->type==IET_MAIN && !ie->rip) res|=0x4000000;
    if (ie->next==a->last_ie && ie->next->type==IET_MAIN && ie->next->rip>0)
      res|=0x8000000;
    if (Call(a->buf+ie->rip)==42) res|=0x10000000;
    if (Call(a->buf+ie->next->rip)==99) res|=0x20000000;
  }
  JoinDel(a);
  silent=Silent(TRUE);
  a=CmpBuf("asm { DU8 ( ; }",,&err,&warn);
  Silent(silent);
  if (!a && err>0) res|=0x40000000;
  if (!warn && Fs->last_cc==old) res|=0x80000000;
  JoinDel(a);
  a=CmpBuf("asm { JoinAddr:: DU8 JoinAddr; DU16 JoinAddr; DU32 JoinAddr; DU64 JoinAddr; }");
  if (a && a->aot_U8s==15) {
    ie=a->next_ie;
    if (ie!=&a->next_ie && ie->src_link && ie->src_link[0]=='F' && ie->src_link[1]=='L' && ie->src_link[2]==':')
      res|=0x100000000;
    ad=a->abss;
    if (ad && ad->rip==7 && ad->type==AAT_ADD_U64) res|=0x200000000;
    if (ad && (ad=ad->next) && ad->rip==3 && ad->type==AAT_ADD_U32) res|=0x400000000;
    if (ad && (ad=ad->next) && ad->rip==1 && ad->type==AAT_ADD_U16) res|=0x800000000;
    if (ad && (ad=ad->next) && !ad->rip && ad->type==AAT_ADD_U8 && !ad->next)
      res|=0x1000000000;
  }
  JoinDel(a);
  a=CmpBuf("asm { IMPORT JoinExt; DU32 JoinExt; DU64 JoinExt; }");
  if (a && a->aot_U8s==12 && !a->abss) {
    ie=a->next_ie;
    if (ie!=&a->next_ie && ie->str && !StrCmp(ie->str,"JoinExt")) res|=0x2000000000;
    if (ie->aot==a && !ie->rip && ie->type==IET_IMM_U32) res|=0x4000000000;
    if (ie->next==a->last_ie && !ie->next->str && ie->next->aot==a &&
        ie->next->rip==4 && ie->next->type==IET_IMM_I64) res|=0x8000000000;
  }
  JoinDel(a);
  cc=CmpCtrlNew("asm { NOP 42 }",CCF_DONT_FREE_BUF);
  Lex(cc);
  MemCpy(&ctx,&cc->htc,sizeof(ctx));
  silent=Silent(TRUE);
  try {
    a=CmpJoin(cc,CMPF_ASM_BLK);
    JoinDel(a);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt>0) res|=0x10000000000;
    if (cc->aot && cc->aotc && cc->aot_depth==1 && cc->htc.glbl_hash_table!=ctx.glbl_hash_table &&
        cc->aotc->rip==1 && cc->aotc->bin->body[0]==0x90 && cc->flags&CCF_ASM_EXPRESSIONS)
      res|=0x20000000000;
    Fs->catch_except=TRUE;
  }
  Silent(silent);
  if (cc->aot && cc->aotc) {
    HashTableDel(cc->htc.local_hash_table);
    HashTableDel(cc->htc.glbl_hash_table);
    LinkedLstDel(cc->aotc->bin);
    Free(cc->aotc);
    JoinDel(cc->aot);
    MemCpy(&cc->htc,&ctx,sizeof(ctx));
    cc->aotc=NULL;
    cc->aot=NULL;
    cc->aot_depth=0;
  }
  CmpCtrlDel(cc);
  a=CmpBuf("I64i JoinAnswer(){return 123;}",,&err,&warn);
  if (a && !err && !warn && a->aot_U8s) {
    ie=a->next_ie;
    if (ie!=&a->next_ie && ie->type==IET_REL32_EXPORT && ie->str &&
        !StrCmp(ie->str,"JoinAnswer")) res|=0x40000000000;
    if (Call(a->buf)==123) res|=0x80000000000;
  }
  JoinDel(a);
  "Cmp join %X DONE\n",res;
}
CmpJoinProbe;
