// Check the live calls in Terry A. Davis's Adam/DolDoc/DocPutS.HC,
// DocPutKey.HC, DocChar.HC, DocPlain.HC and DocFile.HC.
I64 dof_bits,dof_file_mode;
CDoc *dof_doc;
U8 *dof_src;

Bool DofSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *sym=FunSegFind(pc,&off);
  return sym && !StrCmp(sym->str,name);
}

U0 DofPath(U8 *path,I64 mode)
{
  if (mode==10)
    StrCpy(path,"ExeCmdLine PrsStreamBlk Lex ");
  else if (11<=mode<=15) {
    if (mode==11 || mode==15)
      StrCpy(path,"DofUser DocPrintPartial ");
    else
      StrCpy(path,"DofKey DocPutKey ");
    if (mode==13) CatPrint(path,"DocPrintPartial ");
    if (mode==14) CatPrint(path,"KDDocPutKey ");
    if (mode==15) CatPrint(path,"KDDocPutS ");
    return;
  } else
    StrCpy(path,"LexExpressionI64 ");
  CatPrint(path,"PrsDollarCmd DocPutS ");
  if (mode==5 || mode==6 || mode==9 || mode==17) {
    CatPrint(path,"DocLoad ");
    if (mode!=5) CatPrint(path,"DocRead ");
    if (mode==9 || mode==17) CatPrint(path,"DocType ");
    if (mode==17) CatPrint(path,"Type ");
  } else if (mode!=1 && mode!=21) {
    CatPrint(path,"DocPrint ");
    if (mode==3) CatPrint(path,"DocPrintAtomic ");
    if (mode==4 || mode==7 || mode==8 || mode==16)
      CatPrint(path,"EdCharIns ");
    if (mode==4 || mode==8 || mode==16)
      CatPrint(path,"DocPutKey ");
    if (mode==4 || mode==16) CatPrint(path,"DocPrintPartial ");
    if (mode==16) CatPrint(path,"KDDocPutS ");
  }
}

I64 DofTrail(I64 mode)
{
  I64 i,*bp=GetRBP;
  U8 path[160],name[32],*pc[18],*st,*code;
  CDoc *doc;
  for (i=0;i<18;i++) pc[i]=Caller(i);
  if (!DofSite(pc[0],"DofTrail") || bp[1]!=pc[1]) return 4;
  DofPath(path,mode);
  i=1;
  if (!(11<=mode<=15)) {
    bp=*bp;
    if (!ChkPtr(bp)) return 4;
    code=bp[2];
    if (!code || pc[1]<code || pc[1]-code>128) return 4;
    i++;
  }
  while (*path) {
    StrFirstRem(path," ",name);
    if (i>=17 || bp[1]!=pc[i] || !DofSite(pc[i],name)) return 4;
    bp=*bp;
    if (!ChkPtr(bp)) return 4;
    if (!StrCmp(name,"PrsDollarCmd")) {
      doc=bp[2]; st=bp[3];
      if (!ChkPtr(doc) || !ChkPtr(st) || !StrMatch("DofTrail(",st) ||
          StrOcc(st,'$$') || StrOcc(st,CH_CURSOR)) return 4;
      if (mode!=6 && mode!=9 && mode!=17 && doc!=dof_doc) return 4;
    } else if (!StrCmp(name,"DocPutS")) {
      if (bp[2]!=doc || !ChkPtr(bp[3])) return 4;
      st=bp[3];
      if (mode==1 && st==dof_src && !StrCmp(st,"$$FG,DofTrail(1)"))
        Bts(&dof_bits,17);
    } else if (!StrCmp(name,"DocLoad")) {
      if (bp[2]!=doc || bp[3]!=st || bp[4]!=StrLen(st)+1) return 4;
    } else if (!StrCmp(name,"DocRead")) {
      if (StrCmp(bp[2],"B:/DofTest.DD") || bp[3]) return 4;
    } else if (!StrCmp(name,"DocType")) {
      if (StrCmp(bp[3],"B:/DofTest.DD") || bp[4]!=1) return 4;
    } else if (!StrCmp(name,"Type")) {
      if (StrCmp(bp[2],"B:/DofTest.DD") || bp[3]!=1) return 4;
    } else if (!StrCmp(name,"DocPrint")) {
      if (bp[2]!=dof_doc) return 4;
      if (mode!=2 && mode!=10 && (StrCmp(bp[3],"%s") || bp[4]!=1)) return 4;
    } else if (!StrCmp(name,"EdCharIns")) {
      if (bp[2]!='$$' || bp[3] || bp[4]!=dof_doc) return 4;
    } else if (!StrCmp(name,"DocPutKey")) {
      if (bp[2]!=dof_doc || bp[4]) return 4;
      if (11<=mode<=15 && bp[3]!=mode) return 4;
    } else if (!StrCmp(name,"DofKey") || !StrCmp(name,"DofUser")) {
      if (bp[2]!=dof_doc || bp[3]!=&dof_bits) return 4;
    } else if (!StrCmp(name,"DocPrintPartial") || !StrCmp(name,"DocPrintAtomic")) {
      if (bp[2]!=dof_doc || bp[4]!=1) return 4;
    }
    i++;
  }
  if (bp[1]!=pc[i] || !DofSite(pc[i],"DofCheck")) return 4;
  try {
    throw('DocOut',TRUE);
  } catch {
    Fs->catch_except=TRUE;
    for (i=1;i<8 && Fs->except_callers[i]==pc[i];i++);
    if (i==8 && DofSite(Fs->except_callers[0],"DofTrail"))
      Bts(&dof_bits,mode-1);
  }
  return 4;
}

Bool DofUser(CDoc *doc,U8 *data,U8 *st)
{
  if (doc==dof_doc && data==&dof_bits) DofTrail(*st);
  return TRUE;
}

Bool DofKey(CDoc *doc,U8 *data,I64 ch,I64 sc)
{
  if (doc==dof_doc && data==&dof_bits && !sc) DofTrail(ch);
  return TRUE;
}

U0 DofCheck()
{
  CDoc *doc=DocNew,*copy,*old;
  CHashFun *fx;
  Bool (*fp)(U8 *),(*fk)(I64,I64);
  U8 *s,*f="B:/DofTest.DD",*stk=GetRSP;
  CCmpCtrl *outer=Fs->last_cc;
  dof_bits=0;
  dof_doc=doc;
  dof_src=StrNew("$$FG,DofTrail(1)$$");
  if (DocPutS(doc,dof_src) && !StrCmp(dof_src,"$$FG,DofTrail(1)$$"))
    Bts(&dof_bits,18);
  Free(dof_src);
  s=MStrPrint("$$FG,Dof%cTrail(21)$$",CH_CURSOR);
  DocPutS(doc,s);
  Free(s);
  DocPrint(doc,"$$HX,DofTrail(2),5$$");
  DocPrintAtomic(doc,"%s","$$FG,DofTrail(3)$$");
  DocPrintPartial(doc,"%s","$$FG,DofTrail(4)$$");
  s="$$FG,DofTrail(5)$$";
  DocLoad(doc,s,StrLen(s));
  s="$$FG,DofTrail(dof_file_mode)$$";
  if (FileWrite(f,s,StrLen(s))) {
    dof_file_mode=6;
    copy=DocRead(f);
    DocDel(copy);
    dof_file_mode=9;
    DocType(doc,f);
    dof_file_mode=17;
    old=Fs->put_doc;
    Fs->put_doc=doc;
    Type(f);
    Fs->put_doc=old;
    Del(f);
  }
  s="$$FG,DofTrail(7)$$";
  while (*s) EdCharIns(*s++,0,doc);
  s="$$FG,DofTrail(8)$$";
  while (*s) DocPutKey(doc,*s++);
  DocPrint(doc,"$$FG,#exe{DofTrail(10);}4$$");
  doc->user_put_data=&dof_bits;
  doc->user_put_s=&DofUser;
  DocPrintPartial(doc,"%c",11);
  doc->user_put_s=NULL;
  doc->user_put_key=&DofKey;
  DocPutKey(doc,12);
  DocPrintPartial(doc,"%c",13);
  old=Fs->put_doc;
  Fs->put_doc=doc;
  fx=HashFind("KDDocPutKey",Fs->hash_table,HTT_FUN);
  if (fx) {
    fk=fx->exe_addr;
    (*fk)(14,0);
  }
  doc->user_put_key=NULL;
  doc->user_put_s=&DofUser;
  fx=HashFind("KDDocPutS",Fs->hash_table,HTT_FUN);
  if (fx) {
    fp=fx->exe_addr;
    (*fp)("\x0F");
    doc->user_put_s=NULL;
    (*fp)("$$FG,DofTrail(16)$$");
  }
  Fs->put_doc=old;
  DocDel(doc);
  if (stk==GetRSP && Fs->last_cc==outer)
    Bts(&dof_bits,19);
}
DofCheck;
"Doc output frames %X DONE\n",dof_bits;
