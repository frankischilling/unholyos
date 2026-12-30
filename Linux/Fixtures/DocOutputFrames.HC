// Check the live calls in Terry A. Davis's Adam/DolDoc/DocPutS.HC,
// DocPutKey.HC, DocChar.HC, DocPlain.HC, DocFile.HC, DocRecalc.HC
// and DocNew.HC.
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

CDoc *DohDataDoc()
{
  CDoc *doc=DocNew;
  CDocEntry *entry;
  doc->flags|=DOCF_NO_CURSOR;
  entry=DocPrint(doc,"%s","$$DA-TRM,A=\"Value:%5d\"$$");
  Free(entry->tag);
  entry->tag=CAlloc(16,doc->mem_task);
  StrCpy(entry->tag,"1234");
  entry->min_col=0;
  entry->max_col=entry->len=4;
  doc->cur_entry=entry;
  doc->cur_col=2;
  return doc;
}

// Terry A. Davis's Adam/DolDoc/DocPutS.HC.
// Observe the guest's allocations and releases on the caller's stack.
CTask *doh_task;
CTask *doh_owner[32];
I64 doh_n,doh_req[32],doh_pc[32][8];
U8 *doh_p[32];

U0 DohAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==doh_task && doh_n<32) {
    j=doh_n++;
    doh_p[j]=p;
    bp=*bp;
    if (ChkPtr(bp+3)) {
      doh_req[j]=bp[2];
      doh_owner[j]=bp[3];
    } else {
      doh_req[j]=0;
      doh_owner[j]=NULL;
    }
    for (i=0;i<8;i++) doh_pc[j][i]=Caller(i);
  }
}

U0 DohFree(U8 *p)
{
  I64 i,j;
  if (Fs==doh_task && doh_n<32) {
    j=doh_n++;
    doh_p[j]=p;
    doh_req[j]=-1;
    for (i=0;i<8;i++) doh_pc[j][i]=Caller(i);
  }
}

U8 *DohName(I64 j,I64 i)
{
  I64 off;
  CHash *h=FunSegFind(doh_pc[j][i],&off);
  if (h && h->str && off>0) return h->str;
  return "?";
}

Bool DohSite(I64 j,I64 depth,U8 *name)
{
  return j>=0 && j<doh_n && !StrCmp(DohName(j,depth),name);
}
Bool DohPartial(I64 first,I64 last)
{
  return DohSite(first,2,"StrPrintJoin") && DohSite(first,3,"DocPrintPartial") &&
    DohSite(first,4,"DohProbe") && doh_p[first]==doh_p[last] &&
    DohSite(last,2,"DocPrintPartial") && DohSite(last,3,"DohProbe");
}

// DocPutS.HC calls DocPrint and DocRecalc under the same lock.
// DocRecalc.HC joins "G" and "Hi" and discards the second entry.
U0 DohAtomic(CDoc *doc)
{
  I64 i,flags=doc->flags,sp=GetRSP;
  CDocEntry *last=doc->head.last;
  U8 *tag=last->tag;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];

  doh_task=Fs;
  doh_n=0;
  ext[EXT_HEAPLOG_MALLOC]=&DohAlloc;
  ext[EXT_HEAPLOG_FREE]=&DohFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  DocPrintAtomic(doc,"Hi");
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  doh_task=NULL;
  if (sp!=GetRSP || flags!=doc->flags || doc->head.last!=last ||
      !last->tag || StrCmp(last->tag,"GHi") || doh_n!=23) return;
  for (i=0;i<23;i++)
    if (doh_req[i]==-1) {
      if (!DohSite(i,1,"Free")) break;
    } else {
      if (!DohSite(i,1,"MAlloc")) break;
      if (i==2 || i==4 || i==16) {
        if (doh_owner[i]!=doc->mem_task) break;
      } else if (doh_owner[i]) break;
    }
  if (i==23) Bts(&dof_bits,26);
  if (doh_req[0]==144 && doh_req[1]==144 && doh_p[0]==doh_p[22] &&
      doh_p[1]==doh_p[6] && DohSite(0,2,"StrPrintJoin") &&
      DohSite(0,3,"DocPrintAtomic") && DohSite(1,2,"StrPrintJoin") &&
      DohSite(1,3,"DocPrint") && DohSite(1,4,"DocPrintAtomic") &&
      DohSite(6,2,"DocPrint") && DohSite(6,3,"DocPrintAtomic") &&
      DohSite(22,2,"DocPrintAtomic") && DohSite(22,3,"DohAtomic"))
    Bts(&dof_bits,27);
  for (i=3;i<=5;i++)
    if (!DohSite(i,2,"DocPutS") || !DohSite(i,3,"DocPrint") ||
        !DohSite(i,4,"DocPrintAtomic")) break;
  if (i==6 && doh_req[2]==sizeof(CDocEntryBase) &&
      DohSite(2,2,"CAlloc") && DohSite(2,3,"DocEntryNewBase") &&
      DohSite(2,4,"DocPutS") && DohSite(2,5,"DocPrint") &&
      DohSite(2,6,"DocPrintAtomic") && DohSite(2,7,"DohAtomic") &&
      doh_req[3]==3 && doh_req[4]==3 && doh_p[3]==doh_p[5])
    Bts(&dof_bits,28);
  for (i=7;i<=14;i++)
    if (!DohSite(i,2,"FilesFindMatch") || !DohSite(i,3,"DocRecalc") ||
        !DohSite(i,4,"DocPrintAtomic")) break;
  if (i==15 && doh_req[7]==StrLen("*.HC*;*.HH*;*.IN*;*.PRJ*")+1 &&
      doh_req[8]==doh_req[7] && doh_req[9]==StrLen(doc->filename.name)+1 &&
      doh_req[10]==doh_req[9] && doh_p[9]==doh_p[11] &&
      doh_p[10]==doh_p[12] && doh_p[7]==doh_p[13] && doh_p[8]==doh_p[14])
    Bts(&dof_bits,29);
  for (i=16;i<=17;i++)
    if (!DohSite(i,2,"DocWordWrapDel") || !DohSite(i,3,"DocRecalc") ||
        !DohSite(i,4,"DocPrintAtomic")) break;
  if (i==18 && doh_req[16]==4 && doh_p[16]==last->tag &&
      doh_p[17]==tag && doh_p[18]==doh_p[4] && doh_p[19]==doh_p[2] &&
      DohSite(18,2,"DocEntryDel") && DohSite(19,2,"DocEntryDel") &&
      DohSite(18,3,"DocWordWrapDel") && DohSite(19,3,"DocWordWrapDel") &&
      DohSite(18,4,"DocRecalc") && DohSite(19,5,"DocPrintAtomic"))
    Bts(&dof_bits,30);
  if (!doh_p[15] && !doh_p[20] && !doh_p[21] &&
      DohSite(15,2,"DocRecalc") && DohSite(20,2,"DocRecalc") &&
      DohSite(21,2,"DocRecalc") && DohSite(21,3,"DocPrintAtomic"))
    Bts(&dof_bits,31);
}

U0 DohProbe()
{
  CDoc *doc,*other;
  CDocEntry *entry;
  I64 i,sp=GetRSP;
  U8 *tag,*data;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return;
  doc=DocNew;
  other=DohDataDoc;
  entry=other->cur_entry;
  doc->flags|=DOCF_DONT_SWAP_OUT;
  entry->de_flags|=DOCEF_REMALLOC_DATA|DOCEF_DEREF_DATA;
  data=entry->data=StrNew("1234",other->mem_task);
  tag=entry->tag;
  doh_task=Fs;
  doh_n=0;
  ext[EXT_HEAPLOG_MALLOC]=&DohAlloc;
  ext[EXT_HEAPLOG_FREE]=&DohFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  DocPrintPartial(doc,"%s","Aa");
  DocPrintPartial(doc,"bc");
  EdCharIns('E',0,doc);
  DocPutKey(doc,'F');
  DocPrintPartial(doc,"\n");
  DocPrintPartial(doc,"\t");
  EdCharIns('G',0,doc);
  DocPutKey(other,'X',0);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  doh_task=NULL;
  if (doh_n==24 && sp==GetRSP) {
    for (i=0;i<24;i++) {
      if (doh_req[i]==-1) {
        if (!DohSite(i,1,"Free")) break;
      } else {
        if (!DohSite(i,1,"MAlloc")) break;
        if (i==0 || i==4 || i==12 || i==15) {
          if (doh_req[i]!=144 || doh_owner[i]) break;
        } else if (doh_owner[i]!=doc->mem_task) break;
      }
    }
    if (i==24) Bts(&dof_bits,21);
    if (DohPartial(0,3) && doh_req[1]==sizeof(CDocEntryBase) &&
        DohSite(1,2,"CAlloc") && DohSite(1,3,"DocEntryNewBase") &&
        DohSite(1,4,"DocEntryNewTag") && DohSite(1,5,"DocPrintPartial") &&
        doh_req[2]==3 && DohSite(2,2,"DocEntryNewTag") &&
        DohSite(2,3,"DocPrintPartial") && DohPartial(4,7) &&
        doh_req[5]==5 && doh_p[2]==doh_p[6] &&
        DohSite(5,2,"DocPrintPartial") && DohSite(6,2,"DocPrintPartial"))
      Bts(&dof_bits,22);
    if (doh_req[8]==6 && doh_req[10]==7 && doh_p[5]==doh_p[9] &&
        doh_p[8]==doh_p[11] && DohSite(8,2,"EdCharIns") &&
        DohSite(9,2,"EdCharIns") && DohSite(10,3,"DocPutKey") &&
        DohSite(11,3,"DocPutKey") && doh_req[18]==sizeof(CDocEntryBase) &&
        doh_req[19]==2 && DohSite(18,3,"DocEntryNewBase") &&
        DohSite(18,4,"DocEntryNewTag") && DohSite(18,5,"EdCharIns") &&
        DohSite(19,2,"DocEntryNewTag") && DohSite(19,3,"EdCharIns"))
      Bts(&dof_bits,23);
    for (i=13;i<=16;i+=3)
      if (!DohPartial(i-1,i+1) || doh_req[i]!=sizeof(CDocEntryBase) ||
          !DohSite(i,2,"CAlloc") || !DohSite(i,3,"DocEntryNewBase") ||
          !DohSite(i,4,"EdCharIns") || !DohSite(i,5,"DocPutKey") ||
          !DohSite(i,6,"DocPrintPartial") || !DohSite(i,7,"DohProbe")) break;
    if (i==19) Bts(&dof_bits,24);
    for (i=20;i<24;i++)
      if (!DohSite(i,2,"EdCharIns") || !DohSite(i,3,"DocPutKey")) break;
    if (i==24 && doh_req[20]==12 && doh_p[20]==entry->tag &&
        doh_p[21]==tag && doh_p[22]==data && doh_p[23]==entry->data &&
        doh_req[23]==entry->len+2 && !StrCmp(entry->tag,"12X34"))
      Bts(&dof_bits,25);
  }
  DohAtomic(doc);
  DocDel(other);
  DocDel(doc);
}
DohProbe;

U0 DohTags()
{
  CDoc *doc;
  CDocEntry *gone,*nil,*miss;
  I64 sp=GetRSP;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  U8 *tag,*old_nil,*old_miss;

  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return;
  doc=DocNew;
  doc->flags|=DOCF_DONT_SWAP_OUT;
  DocPrint(doc,"drop\n");
  gone=doc->head.next;
  tag=gone->tag;
  *tag=0;
  nil=DocPrint(doc,"$$TX+TC,\"nil\"$$");
  nil->tag_cb=NULL;
  old_nil=nil->tag;
  miss=DocPrint(doc,"$$TX+TC,\"miss\"$$");
  miss->de_flags&=~DOCEF_TAG_CB;
  miss->de_flags|=DOCEF_DEFINE;
  miss->define_str=StrNew("DOH_UNDEFINED_TAG",doc->mem_task);
  old_miss=miss->tag;
  doc->flags|=DOCF_PLAIN_TEXT;
  doh_task=Fs;
  doh_n=0;
  ext[EXT_HEAPLOG_MALLOC]=&DohAlloc;
  ext[EXT_HEAPLOG_FREE]=&DohFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  DocRecalc(doc);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  doh_task=NULL;
  if (doh_n==10 && GetRSP==sp) {
    if (doc->head.next!=gone && !doh_p[0] &&
        doh_p[1]==tag && doh_p[2]==gone &&
        DohSite(1,1,"Free") && DohSite(2,1,"Free") &&
        DohSite(1,2,"DocEntryDel") && DohSite(2,2,"DocEntryDel") &&
        DohSite(1,3,"DocRecalc") && DohSite(2,4,"DohTags"))
      Bts(&dof_bits,32);
    if (doh_p[3]==old_nil && DohSite(3,2,"DocRecalc") &&
        doh_p[4]==nil->tag && !*nil->tag && doh_owner[4]==doc->mem_task &&
        doh_req[4]==1 && DohSite(4,2,"StrNew") &&
        DohSite(4,3,"DocRecalc") && !doh_p[5])
      Bts(&dof_bits,33);
    if (doh_p[6]==old_miss && DohSite(6,2,"DocRecalc") &&
        doh_p[7]==miss->tag && !*miss->tag && doh_owner[7]==doc->mem_task &&
        doh_req[7]==1 && DohSite(7,2,"CAlloc") &&
        DohSite(7,3,"DocRecalc") && !doh_p[8] && !doh_p[9])
      Bts(&dof_bits,34);
  }
  DocDel(doc);
}
DohTags;
"Doc output frames %X DONE\n",dof_bits;
