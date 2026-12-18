// Assembly fixups from Terry A. Davis's Compiler/CMain.HC and OptLib.HC.
#ifaot
import U0 CmpFixUpJITAsm(CCmpCtrl *cc,CAOT *aot);
import U0 CmpFixUpAOTAsm(CCmpCtrl *cc,CAOT *aot);
import CCodeMisc *OptLabelFwd(CCodeMisc *lb);
import U0 COCInit(CCmpCtrl *cc);
import CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 ty);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#else
extern U0 CmpFixUpJITAsm(CCmpCtrl *cc,CAOT *aot);
extern U0 CmpFixUpAOTAsm(CCmpCtrl *cc,CAOT *aot);
extern CCodeMisc *OptLabelFwd(CCodeMisc *lb);
extern U0 COCInit(CCmpCtrl *cc);
extern CCodeMisc *COCMiscNew(CCmpCtrl *cc,I64 ty);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#endif

CAOTImportExport *FixSite(CAOT *a,I64 ty,I64 rip,U8 *name=NULL,I64 flags=0)
{
  CAOTImportExport *ie=CAlloc(sizeof(CAOTImportExport));
  ie->aot=a;
  ie->type=ty;
  ie->rip=rip;
  ie->flags=flags;
  if (name)
    ie->str=StrNew(name);
  QueIns(ie,a->last_ie);
  return ie;
}

CAOT *FixBlock(U8 *buf)
{
  CAOT *a=CAlloc(sizeof(CAOT));
  CAOTAbsAddr *ad;
  I64 i,p=0;
  QueInit(a);
  QueInit(&a->next_ie);
  a->buf=buf;
  a->rip=7;
  a->aot_U8s=100;
  for (i=0;i<8;i++) {
    ad=CAlloc(sizeof(CAOTAbsAddr));
    ad->next=a->abss;
    a->abss=ad;
    ad->type=i;
    ad->rip=p;
    p+=1<<(i>>1);
  }
  return a;
}

I64 FixFields(U8 *b,I64 base)
{
  I64 i,p=0,v,w,res=0,mask;
  for (i=0;i<8;i++) {
    w=1<<(i>>1);
    mask=0;
    MemSet(&mask,255,w);
    v=0;
    MemCpy(&v,b+p,w);
    if (i&1)
      v=-v;
    if ((v&mask)==(base&mask))
      res|=1<<i;
    p+=w;
  }
  return res;
}

U0 AsmFixProbe()
{
  CCmpCtrl *cc=CmpCtrlNew("fix;",CCF_DONT_FREE_BUF);
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  U8 *buf=CAlloc(256),*b=buf+7,*link;
  CAOT *a=FixBlock(buf),parent;
  CAOTImportExport *ie,*first,*last,*head=&parent.next_ie;
  CAOTAbsAddr *ad;
  CCodeMisc *lb,mid,end;
  CHashExport *sym;
  CHashFun *fun=CAlloc(sizeof(CHashFun));
  CHashGlblVar *var=CAlloc(sizeof(CHashGlblVar));
  I64 i,res=0,v=b;
  Bool silent;
  Lex(cc);
  COCInit(cc);
  lb=COCMiscNew(cc,CMT_GOTO_LABEL);
  lb->flags=CMF_DEFINED;
  lb->str=StrNew("finish");
  lb->fwd=&mid;
  mid.fwd=&end;
  end.fwd=NULL;
  end.addr=100;
  if (OptLabelFwd(lb)==&end && OptLabelFwd(&end)==&end && lb->fwd==&mid)
    res|=0x100;
  QueInit(&parent);
  QueInit(head);
  QueIns(a,&parent);
  ie=FixSite(a,IET_REL32_EXPORT,91,"FixRel");
  ie->src_link=link=StrNew("AD:0x1234");
  FixSite(a,IET_IMM64_EXPORT,0x1234567887654321,"FixImm");
  FixSite(a,IET_REL_I8,30,"FixRel");
  FixSite(a,IET_REL_I16,31);
  FixSite(a,IET_REL_I32,33);
  FixSite(a,IET_REL_I64,37);
  FixSite(a,IET_IMM_U8,45,"FixImm");
  FixSite(a,IET_IMM_U16,46);
  FixSite(a,IET_IMM_U32,48);
  FixSite(a,IET_IMM_I64,52);
  FixSite(a,IET_REL_I8,60,"finish",IEF_GOTO_LABEL);
  FixSite(a,IET_IMM_I64,61);
  FixSite(a,IET_IMM_U0,69,"FixRel");
  FixSite(a,IET_REL_I0,70);
  FixSite(a,IET_IMM_I64,71);
  fun->type=HTT_FUN;
  fun->str=StrNew("FixRoutine");
  fun->exe_addr=buf+8;
  HashAdd(fun,Fs->hash_table);
  var->type=HTT_GLBL_VAR;
  var->str=StrNew("FixData");
  var->data_addr=buf+4;
  HashAdd(var,Fs->hash_table);
  FixSite(a,IET_REL_I32,79,"FixRoutine");
  FixSite(a,IET_IMM_I64,83,"FixData");
  FixSite(a,IET_REL_I16,91);
  FixSite(a,IET_IMM32_EXPORT,42,"FixConst");
  FixSite(a,IET_REL64_EXPORT,3,"FixWide");
  CmpFixUpJITAsm(cc,a);
  if (*(b+79)(I32 *)==-82)
    res|=0x1000000000;
  if (*(b+83)(I64 *)==buf+4 && *(b+91)(I16 *)==-96)
    res|=0x2000000000;
  fun->exe_addr=var->data_addr=NULL;
  HashRemDel(fun,Fs->hash_table);
  HashRemDel(var,Fs->hash_table);
  sym=HashFind("FixConst",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (sym && sym->val==42)
    res|=0x4000000000;
  if (sym)
    HashRemDel(sym,Fs->hash_table);
  sym=HashFind("FixWide",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (sym && sym->val==v+3)
    res|=0x8000000000;
  if (sym)
    HashRemDel(sym,Fs->hash_table);
  res|=FixFields(b,v);
  if (parent.next==&parent && parent.last==&parent)
    res|=0x200;
  sym=HashFind("FixRel",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (sym && sym->type&HTF_IMM && sym->val==v+91 && sym->src_link==link)
    res|=0x400;
  if (sym)
    HashRemDel(sym,Fs->hash_table);
  sym=HashFind("FixImm",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (sym && sym->val==0x1234567887654321)
    res|=0x800;
  if (sym)
    HashRemDel(sym,Fs->hash_table);
  if (b[30]==60 && b[31]==58 && !b[32])
    res|=0x1000;
  if (*(b+33)(I32 *)==54 && *(b+37)(I64 *)==46)
    res|=0x2000;
  if (b[45]==0x21 && b[46]==0x21 && b[47]==0x43)
    res|=0x4000;
  if (*(b+48)(U32 *)==0x87654321 && *(b+52)(I64 *)==0x1234567887654321)
    res|=0x8000;
  if (lb->use_cnt==1 && b[60]==32 && *(b+61)(I64 *)==buf+100)
    res|=0x10000;
  if (!b[69] && !b[70] && *(b+71)(I64 *)==b+91)
    res|=0x20000;
  MemSet(buf,0,256);
  cc->aotc=ctrl;
  ctrl->rip=250;
  a=FixBlock(buf);
  a->parent_aot=&parent;
  first=FixSite(&parent,IET_MAIN,22);
  FixSite(a,IET_REL_I8,30,"finish",IEF_GOTO_LABEL);
  FixSite(a,IET_REL_I16,31);
  FixSite(a,IET_IMM_I64,33);
  FixSite(a,IET_REL_I8,41,"later");
  FixSite(a,IET_REL_I16,42);
  FixSite(a,IET_REL_I32,44);
  FixSite(a,IET_REL_I64,48);
  FixSite(a,IET_IMM_U8,56);
  FixSite(a,IET_IMM64_EXPORT,45,"another");
  last=FixSite(a,IET_MAIN,77);
  CmpFixUpAOTAsm(cc,a);
  res|=FixFields(b,257)<<18;
  if (a->next_ie==&a->next_ie && a->last_ie==&a->next_ie && ctrl->rip==250)
    res|=0x4000000;
  if (lb->use_cnt==2 && b[30]==62 && b[31]==60 && !b[32] && *(b+33)(I64 *)==buf+100)
    res|=0x8000000;
  if (b[41]==255 && b[42]==255 && b[43]==254 && *(b+44)(I32 *)==-257 &&
      *(b+48)(I64 *)==-257 && !b[56])
    res|=0x10000000;
  ad=ctrl->abss;
  for (i=0;i<8 && ad && ad->type==i;i++)
    ad=ad->next;
  if (i==8 && !ad && ctrl->abss->rip==257 && a->abss->rip==279)
    res|=0x20000000;
  LinkedLstDel(ctrl->abss);
  ctrl->abss=NULL;
  a->abss=NULL;
  if (parent.next_ie==first && parent.last_ie==last && last->next==head &&
      last->rip==77 && last->last->rip==302)
    res|=0x40000000;
  ie=first->next;
  if (ie->rip==298 && !ie->aot && !StrCmp(ie->str,"later") && ie->last==first &&
      ie->next->next->rip==301 && last->last->last->rip==313)
    res|=0x80000000;
  while (parent.next_ie!=head) {
    ie=parent.next_ie;
    QueRem(ie);
    Free(ie->str);
    Free(ie);
  }
  ie=FixSite(a,IET_REL_I8,61,"finish",IEF_GOTO_LABEL);
  end.addr=197;
  silent=Silent(TRUE);
  try {
    CmpFixUpAOTAsm(cc,a);
  } catch {
    if (Fs->except_ch=='Compiler' && cc->error_cnt==1)
      res|=0x100000000;
    Fs->catch_except=TRUE;
  }
  Silent(silent);
  if (lb->use_cnt==3 && !b[61] && a->next_ie==&a->next_ie)
    res|=0x200000000;
  Free(ie->str);
  Free(ie);
  FixSite(a,IET_REL_I8,62,"finish",IEF_GOTO_LABEL);
  CmpFixUpAOTAsm(cc,a);
  if (b[62]==127 && lb->use_cnt==4)
    res|=0x400000000;
  end.addr=0;
  FixSite(a,IET_REL_I8,120,"finish",IEF_GOTO_LABEL);
  CmpFixUpAOTAsm(cc,a);
  if (b[120]==128 && lb->use_cnt==5 && !cc->warning_cnt)
    res|=0x800000000;
  for (i=0;i<4;i++) {
    if (i<2) {
      v=32767;
      FixSite(a,IET_REL_I16,130,"finish",IEF_GOTO_LABEL);
      end.addr=139;
    } else {
      v=2147483647;
      FixSite(a,IET_REL_I32,130,"finish",IEF_GOTO_LABEL);
      end.addr=141;
    }
    if (i&1)
      v=-v-1;
    end.addr+=v;
    CmpFixUpAOTAsm(cc,a);
    if (i<2 && *(b+130)(I16 *)==v || i>=2 && *(b+130)(I32 *)==v)
      res|=0x10000000000<<i;
  }
  Free(a);
  Free(ctrl);
  Free(buf);
  COCDel(cc,&cc->coc);
  CmpCtrlDel(cc);
  "Asm fix %X DONE\n",res;
}
AsmFixProbe;
