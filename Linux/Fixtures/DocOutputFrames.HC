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
CTask *doh_owner[512];
I64 doh_n,doh_req[512],doh_pc[512][8];
U8 *doh_p[512];

// Heap hooks run before MAlloc returns to the caller.
CDoc *doh_life=NULL,*doh_save=NULL;
I64 doh_seen,doh_pos;
U0 DohState(I64 j)
{
  CDoc *d=doh_p[0];
  CDocEntry *e;
  if (j==1 && doh_req[0]==sizeof(CDoc) && !StrCmp(d->filename.name,"B:/Example.DD"))
    doh_seen|=1;
  if (j==2 && d->find_replace==doh_p[1] && d->find_replace->scan_fwd &&
      d->find_replace->match_case && d->find_replace->pmt && d->dollar_buf_size==84)
    doh_seen|=2;
  if (j==16 || j==17) {
    e=doh_p[6];
    if (j==16 && e->bin_data==doh_p[14] && e->bin_num==1 &&
        e->bin_data->num==1 && doh_life->cur_bin_num==2)
      doh_seen|=4;
    if (j==17 && doh_life->bin_head.next==doh_p[14] && e->bin_data->tag==doh_p[16])
      doh_seen|=8;
  }
}

CDoc *doh_key=NULL;
I64 doh_size[4],doh_ptr[4];
U8 *doh_buf[4];
U0 DohGrowth(I64 j)
{
  if (0<=j<4) {
    doh_size[j]=doh_key->dollar_buf_size;
    doh_ptr[j]=doh_key->dollar_buf_ptr;
    doh_buf[j]=doh_key->dollar_buf;
  }
}

U0 DohAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==doh_task && doh_n<512) {
    j=doh_n++;
    doh_p[j]=p;
    if (doh_key) DohGrowth(j-doh_seen);
    bp=*bp;
    if (ChkPtr(bp+3)) {
      doh_req[j]=bp[2];
      doh_owner[j]=bp[3];
    } else {
      doh_req[j]=0;
      doh_owner[j]=NULL;
    }
    if (doh_life) DohState(j);
    if (doh_save && (j==37 || j==39) &&
        doh_save->head.next->next==doh_p[35] &&
        doh_save->cur_entry==doh_p[35] && !doh_save->cur_col &&
        doh_save->cur_entry->tag==doh_p[36] &&
        !StrCmp(doh_save->head.next->tag,"a") &&
        !StrCmp(doh_save->cur_entry->tag,"bc")) {
      if (j==37) doh_seen|=1;
      if (j==39 && doh_save->head.next->tag==doh_p[37]) doh_seen|=2;
    }
    for (i=0;i<8;i++) doh_pc[j][i]=Caller(i);
  }
}

U0 DohFree(U8 *p)
{
  I64 i,j;
  if (Fs==doh_task && doh_n<512) {
    j=doh_n++;
    doh_p[j]=p;
    if (doh_key) DohGrowth(j-doh_seen);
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

// Match the caller chain of each allocation or release.
U8 *doh_caller;
Bool DohPath(U8 *path,...)
{
  I64 i,j,k,n;
  U8 *p,*name;
  for (i=0;i<argc;i++) {
    j=doh_pos++;
    if (j>=doh_n || doh_req[j]!=argv[i]) return FALSE;
    if (argv[i]<0) {
      if (!DohSite(j,1,"Free")) return FALSE;
    } else if (!DohSite(j,1,"MAlloc")) return FALSE;
    k=2;
    p=path;
    while (*p) {
      if (k>=7) return FALSE;
      name=DohName(j,k++);
      n=StrLen(name);
      if (!n || StrNCmp(name,p,n)) return FALSE;
      p+=n;
      if (*p && *p++!=' ') return FALSE;
    }
    if (!DohSite(j,k,doh_caller)) return FALSE;
  }
  return TRUE;
}

U0 DohLife()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp;
  I64 tag=0,st,marks[7],bits=0;
  CDoc *doc=DocNew,*src=DocNew,*tmp;
  CDocEntry *e=CAlloc(sizeof(CDocEntry)),*c,*p;
  CDocBin *b=CAlloc(sizeof(CDocBin));
  CDocUndo *u=CAlloc(sizeof(CDocUndo));
  QueInit(e);
  e->type=DOCT_TEXT;
  e->de_flags=DOCEG_HAS_ALLOC|DOCEF_HAS_BIN;
  e->tag=StrNew("Attachment");
  e->aux_str=StrNew("aux");
  e->define_str=StrNew("definition");
  e->html_link=StrNew("HTML");
  e->left_macro=StrNew("left hand command");
  e->right_macro=StrNew("right hand command");
  e->bin_ptr_link=StrNew("old file");
  e->data=StrNew("private field");
  e->bin_data=b;
  e->bin_num=b->num=42;
  b->data=StrNew("payload");
  b->size=8;
  b->use_cnt=1;
  b->tag=StrNew("original");
  QueIns(b,&src->bin_head);
  u->body=StrNew("undo");
  u->size=5;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"abcd");
  p=doc->head.next;
  doc->cur_entry=p;
  doc->cur_col=2;
  DocPrint(src,"XY");
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    doh_n=0;
    doh_task=Fs;
    doh_life=doc;
    doh_seen=0;
    sp=GetRSP;
    try {
      ext[EXT_HEAPLOG_MALLOC]=&DohAlloc;
      ext[EXT_HEAPLOG_FREE]=&DohFree;
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      tmp=DocNew("B:/Example.DD");
      marks[0]=doh_n;
      if (tmp->mem_task==Fs && tmp->doc_signature==DOC_SIGNATURE_VAL &&
          !StrCmp(tmp->filename.name,"B:/Example.DD")) bits|=1;
      DocDel(tmp);
      marks[1]=doh_n;
      c=DocEntryCopy(doc,e);
      marks[2]=doh_n;
      if (c!=e && c->next==c && c->last==c && c->bin_num==1 &&
          c->bin_data!=b && c->bin_data->num==1 && c->bin_data->use_cnt==1 &&
          c->bin_data->data!=b->data && !StrCmp(c->bin_data->data,"payload") &&
          c->bin_data->tag!=c->tag && !StrCmp(c->bin_data->tag,"Attachment") &&
          c->data!=e->data && !StrCmp(c->data,e->data)) bits|=2;
      DocEntryDel(doc,c);
      marks[3]=doh_n;
      if (doc->cur_bin_num==2 && doc->bin_head.next==&doc->bin_head) bits|=4;
      DocInsDoc(doc,src);
      marks[4]=doh_n;
      if (doc->head.next==p && doc->head.last==p &&
          !StrCmp(p->tag,"abXYcd") && p->max_col==6) bits|=8;
      QueIns(u,&doc->undo_head);
      DocRst(doc,TRUE);
      marks[5]=doh_n;
      if (doc->cur_entry==doc && doc->cur_col==0 && doc->undo_head.next==&doc->undo_head &&
          doc->cur_bin_num==1) bits|=16;
      DocDel(doc);
      marks[6]=doh_n;
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    } catch {
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      tag=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    st=GetRSP;
    doh_life=NULL;
    doh_task=NULL;
    if (st==sp && !tag && doh_n==68) {
      dof_bits|=bits<<35;
      if (doh_seen==15) Bts(&dof_bits,40);
      doh_caller="DohLife";
      doh_pos=0;
      if (DohPath("CAlloc DocNew",sizeof(CDoc),sizeof(CEdFindText)) &&
          DohPath("DocNew",84) && doh_pos==marks[0] &&
          DohPath("DocDel",-1,-1,-1) && doh_pos==marks[1] &&
          doh_p[0]==doh_p[5] && doh_p[1]==doh_p[3] && doh_p[2]==doh_p[4])
        Bts(&dof_bits,41);
      if (DohPath("MAllocIdent DocEntryCopy",sizeof(CDocEntry),16,8,16,8,24,24,16,
                  sizeof(CDocBin),8) && DohPath("StrNew DocEntryCopy",11) &&
          DohPath("MAllocIdent DocEntryCopy",16) && doh_pos==marks[2])
        Bts(&dof_bits,42);
      if (DohPath("DocEntryDel",-1,-1,-1,-1,-1,-1,-1) &&
          DohPath("DocBinDel DocEntryDel",-1,-1,-1) &&
          DohPath("DocEntryDel",-1,-1) && doh_pos==marks[3] &&
          doh_p[14]==doh_p[27] && doh_p[15]==doh_p[26] && doh_p[16]==doh_p[25] &&
          doh_p[17]==doh_p[28] && doh_p[6]==doh_p[29])
        Bts(&dof_bits,43);
      if (DohPath("CAlloc DocEntryNewBase DocEntryNewTag DocInsDoc",sizeof(CDocEntryBase)) &&
          DohPath("DocEntryNewTag DocInsDoc",3) &&
          DohPath("MAllocIdent DocEntryCopy DocInsDoc",sizeof(CDocEntryBase),8) &&
          DohPath("FilesFindMatch DocRecalc DocInsDoc",25,25,11,11,-1,-1,-1,-1) &&
          DohPath("DocWordWrapDel DocRecalc DocInsDoc",5,-1) &&
          DohPath("DocEntryDel DocWordWrapDel DocRecalc DocInsDoc",-1,-1) &&
          DohPath("DocWordWrapDel DocRecalc DocInsDoc",7,-1) &&
          DohPath("DocEntryDel DocWordWrapDel DocRecalc DocInsDoc",-1,-1) &&
          DohPath("DocRecalc DocInsDoc",-1,-1) && doh_pos==marks[4])
        Bts(&dof_bits,44);
      if (DohPath("DocEntryDel DocRst",-1,-1) && DohPath("DocUndoDel DocRst",-1,-1) &&
          DohPath("FilesFindMatch DocRecalc DocTop DocRst",25,25,11,11,-1,-1,-1,-1) &&
          DohPath("DocRecalc DocTop DocRst",-1) && doh_pos==marks[5] &&
          DohPath("DocDel",-1,-1,-1) && doh_pos==marks[6] && doh_pos==doh_n)
        Bts(&dof_bits,45);
    }
  }
  DocEntryDel(src,e);
  DocDel(src);
}
DohLife;

// The second bin has no owner. DocLoad copies it and DocBinsValidate
// drops it after assigning a new number and tag to the live sprite.
U0 DohRead()
{
  CDoc *doc=NULL;
  CDocBin *live;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp;
  I64 j,finish=0,tag=0;
  CDocBin b;
  I64 hdr=offset(CDocBin.end)-offset(CDocBin.start),n;
  U8 raw[128],*file="B:/BinTrace.DD";
  MemSet(raw,0,sizeof(raw));
  MemSet(&b,0,sizeof(b));
  StrCpy(raw,"$$SP,\"Source\",BI=27$$");
  n=StrLen(raw)+1;
  b.num=27;
  b.size=1;
  MemCpy(raw+n,&b.start,hdr);
  n+=hdr;
  raw[n++]=SPT_END;
  b.num=29;
  b.size=4;
  MemCpy(raw+n,&b.start,hdr);
  n+=hdr+4;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) ||
      FileFind(file) || !FileWrite(file,raw,n)) return;
  doh_n=0;
  doh_task=Fs;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&DohAlloc;
    ext[EXT_HEAPLOG_FREE]=&DohFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    doc=DocRead(file);
    finish=doh_n;
    live=doc->bin_head.next;
    if (live!=&doc->bin_head && live==doc->bin_head.last &&
        live->use_cnt==1 && live->num==1 && doc->cur_bin_num==2 &&
        live->size==1 && *live->data==SPT_END && !StrCmp(live->tag,"Source"))
      Bts(&dof_bits,46);
    DocDel(doc);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    tag=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  doh_task=NULL;
  Del(file,,,FALSE);
  if (sp!=GetRSP || tag || finish<14 || doh_n>=512) return;
  doh_caller="DohRead";
  doh_pos=0;
  if (DohPath("CAlloc DocNew DocRead",sizeof(CDoc),sizeof(CEdFindText)) &&
      DohPath("DocNew DocRead",84) &&
      DohPath("StrNew MStrUtil FileNameAbs DocRead",StrLen(file)+1) &&
      doh_owner[0]==Fs && doh_owner[1]==Fs && doh_owner[2]==Fs)
    Bts(&dof_bits,47);
  for (j=4;j+9<=finish;j++)
    if (doh_req[j]==sizeof(CDocBin) && DohSite(j,3,"DocLoad")) {
      doh_pos=j;
      if (DohPath("CAlloc DocLoad DocRead",sizeof(CDocBin)) &&
          DohPath("DocLoad DocRead",1) &&
          DohPath("CAlloc DocLoad DocRead",sizeof(CDocBin)) &&
          DohPath("DocLoad DocRead",4) &&
          DohPath("DocBinsValidate DocLoad DocRead",-1,-1) &&
          DohPath("StrNew DocBinsValidate DocLoad DocRead",7) &&
          DohPath("DocBinsValidate DocLoad DocRead",-1,-1) &&
          doh_p[j+2]==doh_p[j+8] && doh_p[j+3]==doh_p[j+7] &&
          !doh_p[j+4] && !doh_p[j+5])
        Bts(&dof_bits,48);
      if (DohPath("FilesFindMatch DocRecalc DocTop DocLoad DocRead",25,25,
                  StrLen(file)+1,StrLen(file)+1,-1,-1,-1,-1))
        Bts(&dof_bits,49);
      break;
    }
  doh_pos=finish-2;
  if (DohPath("DocRead",-1,-1) && DohPath("DocEntryDel DocRst DocDel",-1) &&
      DohPath("DocBinDel DocEntryDel DocRst DocDel",-1,-1,-1) &&
      DohPath("DocEntryDel DocRst DocDel",-1) &&
      DohPath("DocDel",-1,-1,-1) && doh_pos==doh_n)
    Bts(&dof_bits,50);
}
DohRead;

// MStrPrint allocates a temporary join buffer, then an exact string.
// Quoting a tag or link also calls MPrintQ.
Bool DohJoin(I64 size,Bool quote=FALSE)
{
  I64 n=doh_pos;
  if (!DohPath("StrPrintJoin MStrPrint",144)) return FALSE;
  if (quote && (!DohPath("MPrintQ StrPrintJoin MStrPrint",144) ||
                !DohPath("StrPrintJoin MStrPrint",-1) ||
                doh_p[n+1]!=doh_p[n+2])) return FALSE;
  return DohPath("StrNew MStrPrint",size) && DohPath("MStrPrint",-1) &&
         doh_p[n]==doh_p[doh_pos-1] && DohPath("",-1);
}

Bool DohPlain(Bool link,U8 *caller)
{
  I64 j=doh_pos,last=5;
  if (link) last=54;
  doh_caller="Doc2PlainText";
  if (!DohPath("StrNew",3) || !DohSite(j,4,caller) || !DohJoin(4))
    return FALSE;
  if (link) {
    if (!DohJoin(12,TRUE) || !DohJoin(27,TRUE) ||
        !DohJoin(41) || !DohJoin(55)) return FALSE;
  } else if (!DohJoin(6)) return FALSE;
  return DohPath("StrNew",last) && DohPath("",-1) &&
         doh_p[doh_pos-1]==doh_p[doh_pos-5];
}

Bool DohMarkup(U8 *caller)
{
  I64 i;
  for (i=0;i<2;i++) {
    if (!DohPlain(!i,"DocSave")) return FALSE;
    doh_caller=caller;
    if (!DohPath("DocSave",-1) || doh_p[doh_pos-3]!=doh_p[doh_pos-1])
      return FALSE;
  }
  return TRUE;
}

Bool DohSavePass(U8 *caller,Bool join)
{
  I64 cursor;
  doh_caller=caller;
  if (!DohPath("FilesFindMatch DocRecalc DocSave",25,25,16,16,-1,-1,-1,-1))
    return FALSE;
  if (join && (!DohPath("DocWordWrapDel DocRecalc DocSave",4,-1) ||
      !DohPath("DocEntryDel DocWordWrapDel DocRecalc DocSave",-1,-1)))
    return FALSE;
  if (!DohPath("MAllocIdent DocSplitTag DocRecalc DocSave",sizeof(CDocEntryBase)) ||
      !DohPath("StrNew DocSplitTag DocRecalc DocSave",3,2) ||
      !DohPath("DocSplitTag DocRecalc DocSave",-1)) return FALSE;
  cursor=doh_pos;
  return DohPath("CAlloc DocEntryNewBase DocSplitTag DocRecalc DocSave",
             sizeof(CDocEntryBase)) &&
         DohPath("DocRecalc DocSave",-1,-1,-1,-1,-1) &&
         DohMarkup(caller) && DohPath("DocSave",70) &&
         DohPath("DocEntryDel DocSave",-1) &&
         doh_p[cursor]==doh_p[doh_pos-1] && DohMarkup(caller);
}

U0 DohSave()
{
  CDoc *doc;
  CDocEntry *e,*link;
  U8 *file="B:/SaveTrace.DD",*plain=NULL,*saved=NULL,*read,*expect,*sp,
    *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  I64 size=0,n=0,tag=0;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) || FileFind(file)) return;
  doc=DocNew(file);
  DocPrint(doc,"abc$$LK,\"Entry\",A=\"MN:DocSave\"$$$$RED$$done");
  e=doc->head.next;
  link=e->next;
  if (link->type_u8!=DOCT_LINK) {
    DocDel(doc);
    return;
  }
  link->de_flags|=DOCEF_SHIFTED_X|DOCEF_SHIFTED_Y;
  link->type|=0x1F<<16|0x10<<21;
  doc->cur_entry=e;
  doc->cur_col=1;
  doh_n=doh_pos=doh_seen=0;
  doh_save=doc;
  doh_task=Fs;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&DohAlloc;
    ext[EXT_HEAPLOG_FREE]=&DohFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    plain=Doc2PlainText(doc,link);
    saved=DocSave(doc,&size);
    DocWrite(doc);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    tag=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  doh_task=NULL;
  doh_save=NULL;
  if (GetRSP==sp && !tag && doh_n>231 && doh_n<512) {
    if (DohPlain(TRUE,"DohSave") && doh_pos==27 && plain==doh_p[25])
      Bts(&dof_bits,51);
    if (DohSavePass("DohSave",FALSE) && doh_pos==127 && saved==doh_p[85])
      Bts(&dof_bits,52);
    if (DohSavePass("DocWrite",TRUE) && doh_pos==231 &&
        DohSite(doh_n-1,2,"DocWrite") && doh_p[doh_n-1]==doh_p[189])
      Bts(&dof_bits,53);
    if (doh_seen==3) Bts(&dof_bits,54);
    if (!StrCmp(plain,"LK,\"Entry\",A=\"MN:DocSave\",SX=4294967295,SY=4294967280"))
      Bts(&dof_bits,55);
    expect=MStrPrint("a%cbc$$%s$$$$FG,4$$done",CH_CURSOR,plain);
    if (size==69 && StrLen(expect)==69 && !MemCmp(saved,expect,70))
      Bts(&dof_bits,56);
    read=FileRead(file,&n);
    if (read && n==size && !MemCmp(read,saved,n))
      Bts(&dof_bits,57);
    Free(read);
    Free(expect);
  }
  if (FileFind(file)) Del(file,,,FALSE);
  Free(saved);
  Free(plain);
  DocDel(doc);
}
DohSave;

// DocPlain.HC fills bits 4 through 31 when a five-bit shift is negative.
U0 DohShifts()
{
  CDoc *doc=DocNew;
  CDocEntry *e;
  U8 *text,*expect;
  I64 i,x,y;
  Bool ok=TRUE;
  DocPrint(doc,"$$LK,\"Entry\",A=\"MN:DocSave\"$$");
  e=doc->head.next;
  if (e->type_u8==DOCT_LINK) {
    e->de_flags|=DOCEF_SHIFTED_X|DOCEF_SHIFTED_Y;
    for (i=0;i<32;i++) {
      x=i;
      y=31-i;
      e->type=e->type&~0x03FF0000|x<<16|y<<21;
      if (x>=16) x+=0x100000000-32;
      if (y>=16) y+=0x100000000-32;
      expect=MStrPrint("LK,\"Entry\",A=\"MN:DocSave\",SX=%d,SY=%d",x,y);
      text=Doc2PlainText(doc,e);
      if (StrCmp(text,expect)) ok=FALSE;
      Free(text);
      Free(expect);
    }
    if (ok) Bts(&dof_bits,58);
  }
  DocDel(doc);
}
DohShifts;

Bool DohLine(U8 *file,I64 line)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp,*text=NULL;
  I64 j,tag=0,st;
  Bool ok;
  doh_n=0;
  doh_task=Fs;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&DohAlloc;
    ext[EXT_HEAPLOG_FREE]=&DohFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    switch (line) {
      case 0: text=DocLineRead(file,1); break;
      case 1: text=DocLineWrite(file,1,"new"); break;
      case 2: text=DocLineWrite(file,2,"two"); break;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    tag=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  doh_task=NULL;
  st=GetRSP;
  ok=!tag && sp==st && doh_n<512;
  if (line) {
    doh_caller="DocLineWrite";
    ok=ok && !text;
  } else {
    doh_caller="DocLineRead";
    ok=ok && text && !StrCmp(text,"hello");
  }
  Free(text);
  if (!ok) return FALSE;
  for (j=0;j+11<doh_n;j++)
    if (DohSite(j,2,"DCAlias")) {
      doh_pos=j;
      if (!DohPath("DCAlias DocRecalc DocGoToLine",sizeof(CDC),128) ||
          !DohPath("DocRecalc DocGoToLine",-1,-1) ||
          !DohPath("DCDel DocRecalc DocGoToLine",-1,-1,-1) ||
          doh_p[j+4]!=doh_p[j+1] || doh_p[j+5] || doh_p[j+6]!=doh_p[j] ||
          !DohPath("DocRecalc DocGoToLine",-1) ||
          !DohPath("DocRecalc DocCenter DocGoToLine",-1,-1,-1)) return FALSE;
      if (!line) return DohPath("StrNew",6);
      if (line==1)
        return DohPath("",-1) && DohPath("StrNew",4) &&
          DohPath("DocRecalc DocTop",-1,-1,-1) &&
          DohPath("DocRecalc DocSave DocWrite",-1,-1,-1) &&
          DohPath("DocSave DocWrite",12);
      return DohPath("StrPrintJoin DocPrint",144) &&
        DohPath("CAlloc DocEntryNewBase DocPutS DocPrint",sizeof(CDocEntryBase)) &&
        DohPath("DocPutS DocPrint",4,4,-1) && DohPath("DocPrint",-1) &&
        DohPath("DocRecalc DocTop",-1,-1,-1,-1) &&
        DohPath("DocRecalc DocSave DocWrite",-1,-1,-1,-1) &&
        DohPath("DocSave DocWrite",15);
    }
  return FALSE;
}

Bool DohUndo(U8 *file)
{
  CDoc *doc=DocNew("B:/SaveTrace.DD");
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp;
  I64 j=0,k=0,tag=0,st;
  Bool ok=FALSE;
  doh_n=doh_pos=0;
  doh_task=Fs;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&DohAlloc;
    ext[EXT_HEAPLOG_FREE]=&DohFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ok=DocType(doc,file);
    j=doh_n;
    doc->flags|=DOCF_ALLOW_UNDO;
    ok=ok && DocCaptureUndo(doc,TRUE);
    k=doh_n;
    DocUndoRestore(doc);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    tag=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  doh_task=NULL;
  st=GetRSP;
  ok=ok && !tag && sp==st && doh_n<512 && k==j+16 && doh_n>=k+2 &&
     !doc->undo_cnt && !StrCmp(doc->head.next->tag,"new");
  DocDel(doc);
  doh_caller="DohUndo";
  if (!ok || !DohPath("FilesFindMatch DocType",38,38,17,17,-1,-1,-1,-1))
    return FALSE;
  doh_pos=j;
  doh_caller="DocCaptureUndo";
  if (!DohPath("CAlloc",sizeof(CDocUndo)) ||
      !DohPath("FilesFindMatch DocRecalc DocSave",25,25,16,16,-1,-1,-1,-1) ||
      !DohPath("DocRecalc DocSave",-1,-1,-1) ||
      !DohPath("CAlloc DocEntryNewBase DocRecalc DocSave",sizeof(CDocEntryBase)) ||
      !DohPath("DocRecalc DocSave",-1) || !DohPath("DocSave",17) ||
      !DohPath("DocEntryDel DocSave",-1) || doh_p[k-1]!=doh_p[k-4])
    return FALSE;
  doh_caller="DohUndo";
  doh_pos=doh_n-2;
  return DohPath("DocUndoDel DocUndoRestore",-1,-1) &&
    doh_p[doh_n-2]==doh_p[k-2] && doh_p[doh_n-1]==doh_p[j];
}

U0 DohLines()
{
  I64 i;
  U8 *file="B:/LineTrace.TXT",*s="hello\n\nworld\n",*read;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) ||
      FileFind(file) || !FileWrite(file,s,StrLen(s))) return;
  for (i=0;i<3;i++)
    if (DohLine(file,i)) Bts(&dof_bits,59+i);
  read=FileRead(file);
  if (read && !StrCmp(read,"new\ntwo\nworld\n") && DohUndo(file))
    Bts(&dof_bits,62);
  Free(read);
  Del(file,,,FALSE);
}
DohLines;

I64 DohKeys()
{
  CDoc *doc;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp,*buf;
  I64 i,j,k,undo,fmt,tag=0,st,ok=0;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  doc=DocNew;
  DocPrint(doc,"abc\nsecond\n");
  DocRecalc(doc);
  doc->cur_entry=doc->head.next->next;
  doc->cur_col=doc->cur_entry->min_col;
  doc->flags|=DOCF_DONT_SWAP_OUT;
  doh_task=Fs;
  doh_n=doh_pos=0;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&DohAlloc;
    ext[EXT_HEAPLOG_FREE]=&DohFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    DocPutKey(doc,0,SC_DELETE);
    j=doh_n;
    doc->cur_entry=doc->head.next;
    doc->y=doc->cur_entry->y;
    DocPutKey(doc,CH_CTRLY,SCF_CTRL);
    k=doh_n;
    doc->flags|=DOCF_ALLOW_UNDO|DOCF_UNDO_DIRTY;
    doc->undo_head.time_stamp=GetTSC-(cnts.time_stamp_freq<<5);
    DocPutKey(doc,'a',0);
    undo=doh_n;
    DocPutKey(doc,CH_BACKSPACE,SCF_ALT);
    doc->flags&=~DOCF_ALLOW_UNDO;
    buf=doc->dollar_buf;
    doh_seen=doh_n;
    doh_key=doc;
    DocPutKey(doc,'$$',0);
    for (i=0;i<300;i++) DocPutKey(doc,'x',0);
    doh_key=NULL;
    if (doh_n==doh_seen+4 && doc->dollar_buf_ptr==301 &&
        doc->dollar_buf_size==336 && doc->dollar_buf==doh_p[doh_seen+2] &&
        doc->dollar_buf[0]=='$$' && doc->dollar_buf[300]=='x') ok|=1;
    DocRst(doc,TRUE);
    fmt=doh_n;
    DocPutKey(doc,CH_CTRLP,SCF_CTRL);
    if (doc->flags&DOCF_SUPERSCRIPT_MODE) ok|=2;
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    tag=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  doh_task=NULL;
  doh_key=NULL;
  st=GetRSP;
  DocDel(doc);
  if (tag || sp!=st || doh_n>=512) return 0;
  doh_caller="DohKeys";
  if (j==1 && k==3 && DohPath("DocEntryDel EdCharDel DocPutKey",-1) &&
      DohPath("DocEntryDel EdLineDel DocPutKey",-1,-1)) ok|=4;
  doh_pos=k;
  if (DohPath("CAlloc DocCaptureUndo DocPutKey",sizeof(CDocUndo)) &&
      undo>k+3 && doh_seen>undo+2) {
    doh_pos=undo;
    if (DohPath("DocEntryDel DocRst DocUndoRestore DocPutKey",-1,-1,-1)) ok|=8;
    doh_pos=doh_seen-2;
    if (DohPath("DocUndoDel DocUndoRestore DocPutKey",-1,-1) &&
        doh_p[doh_seen-1]==doh_p[k]) ok|=16;
  }
  doh_pos=doh_seen;
  if (DohPath("ChkDollarBufSize EdCharIns DocPutKey",168,-1,336,-1) &&
      doh_p[doh_seen+1]==buf && doh_p[doh_seen+3]==doh_p[doh_seen]) ok|=32;
  for (i=0;i<2;i++)
    if (doh_ptr[i]!=82 || doh_size[i]!=168 || doh_buf[i]!=buf ||
        doh_ptr[i+2]!=166 || doh_size[i+2]!=336 ||
        doh_buf[i+2]!=doh_p[doh_seen]) break;
  if (i==2) ok|=64;
  doh_pos=fmt;
  if (DohPath("StrPrintJoin DocPrint DocPutKey",144) &&
      DohPath("DocPutS DocPrint DocPutKey",6)) ok|=128;
  return ok;
}

I64 DohCommands()
{
  CDoc *doc;
  CDocEntry *a=NULL,*b=NULL,*c=NULL;
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp;
  I64 j=0,k=0,tag=0,st,ok=0;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return 0;
  doc=DocNew;
  doh_task=Fs;
  doh_n=doh_pos=0;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&DohAlloc;
    ext[EXT_HEAPLOG_FREE]=&DohFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    a=PrsDollarCmd(doc,"FG,4");
    j=doh_n;
    b=PrsDollarCmd(doc,"NO_CMD");
    k=doh_n;
    c=PrsDollarCmd(doc,"CB,\"First\"");
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  } catch {
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    tag=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  doh_task=NULL;
  st=GetRSP;
  if (!tag && sp==st && doh_n<512 && a && b && c && j==30) {
    doh_caller="DohCommands";
    if (DohPath("CAlloc CmpCtrlNew PrsDollarCmd",sizeof(CCmpCtrl)) &&
        DohPath("CAlloc LexFilePush CmpCtrlNew PrsDollarCmd",sizeof(CLexFile)) &&
        DohPath("StrNew CmpCtrlNew PrsDollarCmd",StrLen(blkdev.tmp_filename)+1) &&
        DohPath("SysTry PrsDollarCmd",sizeof(CExcept))) ok|=1;
    if (DohPath("Lex PrsDollarCmd",-1) && DohPath("StrNew Lex PrsDollarCmd",3) &&
        DohPath("CAlloc PrsDollarCmd",sizeof(CDocEntry)) && doh_p[6]==a &&
        doh_owner[6]==doc->mem_task && a->attr==4) ok|=2;
    if (DohPath("COCPush LexExpression2Bin LexExpressionI64 PrsDollarCmd",48) &&
        DohSite(17,2,"COCCompile") && doh_p[17]==doh_p[21]) ok|=4;
    doh_pos=20;
    if (DohPath("COCPop LexExpression2Bin LexExpressionI64 PrsDollarCmd",-1) &&
        DohPath("LexExpressionI64 PrsDollarCmd",-1)) ok|=8;
    if (DohPath("LexFilePop CmpCtrlDel PrsDollarCmd",-1,-1) &&
        DohPath("CmpCtrlDel PrsDollarCmd",-1,-1,-1,-1,-1) &&
        DohPath("SysUntry PrsDollarCmd",-1) && doh_p[0]==doh_p[28] &&
        doh_p[3]==doh_p[29]) ok|=16;
    doh_pos=j+6;
    if (k==j+15 && DohPath("CAlloc PrsDollarCmd",sizeof(CDocEntry)) &&
        b==doh_p[j+6] && b->type==DOCT_ERROR && !b->de_flags) ok|=32;
    doh_pos=k+11;
    if (DohPath("StrPrintJoin MStrPrint PrsDollarCmd",144) &&
        DohPath("StrNew MStrPrint PrsDollarCmd",10) &&
        DohPath("MStrPrint PrsDollarCmd",-1) &&
        DohPath("PrsDollarCmd",-1) && DohPath("StrNew PrsDollarCmd",10) &&
        DohPath("PrsDollarCmd",-1)) ok|=64;
    if (doh_n==k+25 && c==doh_p[k+6] && c->tag==doh_p[k+15] &&
        !StrCmp(c->tag,"[X] First") && c->min_col==1 &&
        doh_p[k+12]==doh_p[k+16]) ok|=128;
  }
  if (a) DocInsEntry(doc,a);
  if (b) DocInsEntry(doc,b);
  if (c) DocInsEntry(doc,c);
  DocDel(doc);
  return ok;
}

// DocPutKey.HC sends printable form keys to EdCharIns. Only an
// unmodified space or return runs an action in DocChar.HC.
Bool DohFormKey(I64 j)
{
  CDoc *d=DocNew;
  CDocEntry *e,*first;
  I64 ch='A',sc=0;
  Bool ok;
  d->flags|=DOCF_DONT_SWAP_OUT|DOCF_NO_CURSOR;
  if (!j || j==17) DocPrint(d,"hi");
  if (1<=j<=12) DocPrint(d,"$$CB,\"Check\"$$");
  if (13<=j<=14) DocPrint(d,"$$BT,\"Button\"$$");
  d->flags|=DOCF_FORM;
  first=d->cur_entry=d->head.next;
  d->cur_col=first->min_col;
  switch (j) {
    case 2: ch=' '; break;
    case 3: ch=' '; sc=SCF_SHIFT; break;
    case 4: ch='\n'; sc=SC_ENTER; break;
    case 5: ch='\n'; sc=SCF_SHIFT|SC_ENTER; break;
    case 6: ch='\n'; sc=SCF_CTRL|SC_ENTER; break;
    case 7: ch='\t'; sc=SC_TAB; break;
    case 8: ch=' '; sc=SCF_CTRL; break;
    case 9: ch='\r'; break;
    case 10: ch='\n'; break;
    case 11: ch=' '; d->flags|=DOCF_OVERSTRIKE; break;
    case 12: d->flags|=DOCF_OVERSTRIKE; break;
    case 14: ch=' '; break;
    case 16: case 17: DocPutKey(d,'$$'); ch=CH_ESC; break;
  }
  DocPutKey(d,ch,sc);
  e=d->head.next;
  ok=d->cmd_U8==CH_SPACE && d->cur_entry==first;
  switch (j) {
    case 0:
      ok=ok && e==first && !StrCmp(e->tag,"Ahi") && d->cur_col==1;
      break;
    case 1: case 3: case 12...15:
      ok=ok && e!=first && e->next==first && e->type_u8==DOCT_TEXT &&
          MSize(e)==sizeof(CDocEntryBase) && e->max_col==1 && *e->tag==ch && !e->tag[1];
      break;
    case 2: case 4: case 10: case 11:
      ok=ok && e==first && e->de_flags&DOCEF_CHECKED_COLLAPSED;
      break;
    case 5: case 6:
      ok=ok && e!=first && e->next==first && (j==5 && e->type_u8==DOCT_NEW_LINE ||
          j==6 && e->type_u8==DOCT_PAGE_BREAK);
      break;
    case 7:
      ok=ok && e==first && d->cur_col==0;
      break;
    case 8...9:
      ok=ok && e==first && !(e->de_flags&DOCEF_CHECKED_COLLAPSED);
      break;
    case 16: case 17:
      ok=ok && e==first && d->flags&DOCF_IN_DOLLAR && d->dollar_buf_ptr==1;
  }
  DocDel(d);
  return ok;
}

// DocEntryNewTag copies the base fields even when the source owns
// a longer action record. EdCharIns replaces its flags with DOCT_TEXT's.
Bool DohTagSize(I64 flags)
{
  CDoc *d=DocNew;
  CDocEntry *e,*tag,*p;
  Bool ok;
  d->flags|=DOCF_DONT_SWAP_OUT|DOCF_NO_CURSOR;
  e=DocPrint(d,"$BT,\"Item\"$");
  e->de_flags|=flags;
  e->x=-21;
  e->y=93;
  e->page_line_num=-45;
  e->settings.indent=20;
  tag=DocEntryNewTag(d,e,"copy");
  d->cur_entry=e;
  d->cur_col=e->min_col;
  DocPutKey(d,'x');
  p=e->last;
  ok=tag->de_flags==e->de_flags && tag->type==e->type &&
      MSize(tag)==sizeof(CDocEntryBase) && tag->x==-21 && tag->y==93 &&
      tag->page_line_num==-45 && tag->settings.indent==20 &&
      !StrCmp(tag->tag,"copy") && p!=d && MSize(p)==sizeof(CDocEntryBase) &&
      p->type_u8==DOCT_TEXT && p->de_flags==DOCEF_TAG && p->x==-20 &&
      p->max_col==1 && !StrCmp(p->tag,"x");
  Free(tag->tag);
  Free(tag);
  e->de_flags&=~flags;
  DocDel(d);
  return ok;
}

I64 DohFormKeys()
{
  I64 i,ok=0;
  static I64 flags[6]={DOCEF_LEFT_CB,DOCEF_AUX_STR,DOCEF_LEFT_MACRO,
      DOCEF_DEFINE,DOCEF_TAG_CB,DOCEF_HAS_BIN};
  for (i=0;i<18;i++)
    if (DohFormKey(i)) Bts(&ok,i);
  for (i=0;i<6;i++)
    if (DohTagSize(flags[i])) Bts(&ok,i+18);
  return ok;
}
"Doc output frames %X %X %X %X DONE\n",dof_bits,DohKeys,DohCommands,DohFormKeys;
