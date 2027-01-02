// Observe Terry A. Davis's Kernel/KeyDev.HC and Kernel/StrPrint.HC
// from a key device, from the document behind KDDocPutS and
// during StreamPrint diagnostics from Compiler/CMisc.HC.
I64 kf_hits,kf_bits;
CTask *kf_owner;

Bool KfSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *sym=FunSegFind(pc,&off);
  return sym && !StrCmp(sym->str,name);
}

U0 KfPath(U8 *path,I64 n)
{
  switch (n) {
    case 1: case 18: StrCpy(path,"KfKeys PutKey"); break;
    case 2: case 3: StrCpy(path,"KfKeys PutKey PutChars"); break;
    case 4: StrCpy(path,"KfKeys PutS"); break;
    case 5: StrCpy(path,"KfString PutS"); break;
    case 6: StrCpy(path,"KfString PutS Print"); break;
    case 7: StrCpy(path,"KfString PutS Print PrintWarn"); break;
    case 8: case 11: StrCpy(path,"KfString PutS Print PrintErr"); break;
    case 9: StrCpy(path,"KfKeys PutKey PutChars GetOutOfDollar"); break;
    case 10: StrCpy(path,"KfKeys PutKey PutChars GetOutOfDollar PrintErr"); break;
    case 12: case 14: StrCpy(path,"KfString PutS Print DocPutLine"); break;
    case 13: case 15: StrCpy(path,"KfKeys PutKey PutChars DocPutLine"); break;
    case 16: StrCpy(path,"KfString PutS Print DocDump"); break;
    case 17: StrCpy(path,"KfKeys PutKey PutChars DocDump"); break;
    case 19: StrCpy(path,"KfDocKeys DocPutKey KDDocPutKey PutKey"); break;
    case 20: StrCpy(path,"KfDocKeys DocPutKey KDDocPutKey PutKey PutChars"); break;
    case 21: case 22: case 23:
      StrCpy(path,"KfDocS DocPrintPartial KDDocPutS PutS");
      if (n>21) CatPrint(path," Print");
      if (n==23) CatPrint(path," PrintWarn");
      break;
    case 24...29:
      StrCpy(path,"KfString PutS Print PrintErr StreamPrint");
      if (25<=n<=28) CatPrint(path," StreamDoc");
      if (n==29) CatPrint(path," StreamDir");
      break;
  }
}

U0 KfTrail(I64 ch,I64 sc,U8 *st)
{
  static U8 expected[29]={'k','x','y','A','b','c','&','&',36,36,'&','z',9,'q',10,
                          'z',10,'D','J','Z','g','h','&','&','&','&','&','&','&'};
  I64 n=++kf_hits,i,*bp=GetRBP;
  U8 *pc[16],path[144],name[32];
  if (n>29 || ch!=expected[n-1]) return;
  for (i=0;i<16;i++) pc[i]=Caller(i);
  if (!KfSite(pc[0],"KfTrail")) return;
  KfPath(path,n);
  for (i=1;*path;i++) {
    StrFirstRem(path," ",name);
    if (i>=15 || bp[1]!=pc[i] || !KfSite(pc[i],name)) return;
    bp=*bp;
    if (!ChkPtr(bp)) return;
    if (!StrCmp(name,"PutKey")) {
      if (bp[2]!=ch || bp[3]!=sc) return;
    } else if (!StrCmp(name,"PutChars")) {
      if (n==2 || n==3) {
        if (bp[2]!='xy') return;
      } else if (bp[2]!=ch) return;
    } else if (!StrCmp(name,"PutS")) {
      if (n==4) {
        if (StrCmp(bp[2],"A")) return;
      } else if (n>=21) {
        if (StrCmp(bp[2],st)) return;
      } else if (bp[2]!=st) return;
    } else if (!StrCmp(name,"Print")) {
      if (n==7 || n==8 || n==11 || n>=23) {
        if (bp[3]!=5 || bp[4]!=pc[i+2] || !StrMatch("BK,1",bp[2])) return;
      } else if (bp[3]!=1) return;
    } else if (!StrCmp(name,"PrintErr") || !StrCmp(name,"PrintWarn")) {
      if (n>=24) {
        if (bp[3] || StrCmp(bp[2],"No exe{} blk\n")) return;
      } else if (bp[3]!=1 || !StrMatch(":%d",bp[2])) return;
    } else if (!StrCmp(name,"StreamPrint")) {
      if (n==24) {
        if (bp[3]!=1 || StrCmp(bp[2],"out:%d") || bp[4]!=81) return;
      } else if (n==25 || n==27) {
        if (bp[3]!=1 || StrCmp(bp[2],"%s")) return;
        if (n==25 && StrCmp(bp[4],"z") || n==27 && StrCmp(bp[4],"q")) return;
      } else if (n==29) {
        if (bp[3]!=1 || StrCmp(bp[2],"\"%s\"") || !StrMatch("/Home",bp[4])) return;
      } else if (bp[3] || n==26 && StrCmp(bp[2],"\t") || n==28 && StrCmp(bp[2],"\n"))
        return;
    } else if (!StrCmp(name,"DocPutKey")) {
      if (bp[2]!=Fs->put_doc || bp[3]!=ch || bp[4]!=sc) return;
    } else if (!StrCmp(name,"DocPrintPartial")) {
      if (bp[2]!=Fs->put_doc || StrCmp(bp[3],"%s") || bp[4]!=1 || StrCmp(bp[5],st))
        return;
    } else if (!StrCmp(name,"DocDump") || !StrCmp(name,"DocPutLine")) {
      if (bp[2]!=Fs->put_doc) return;
    }
  }
  if (bp[1]!=pc[i] || !KfSite(pc[i],"KfCheck")) return;
  try {
    throw('KeyDev',TRUE);
  } catch {
    Fs->catch_except=TRUE;
    for (i=1;i<8 && Fs->except_callers[i]==pc[i];i++);
    if (i==8 && KfSite(Fs->except_callers[0],"KfTrail"))
      Bts(&kf_bits,n-1);
  }
}

Bool KfKeys(I64 ch,I64 sc)
{
  if (Fs!=kf_owner) return FALSE;
  KfTrail(ch,sc,NULL);
  if (sc&SCF_KEY_DESC) KeyDescSet("Cmd /Hook%d",7);
  return TRUE;
}

Bool KfString(U8 *s)
{
  if (Fs!=kf_owner) return FALSE;
  KfTrail(*s,0,s);
  return TRUE;
}

Bool KfDocKeys(CDoc *doc,U8 *,I64 ch,I64 sc)
{
  if (doc==Fs->put_doc) KfTrail(ch,sc,NULL);
  return TRUE;
}

Bool KfDocS(CDoc *doc,U8 *,U8 *s)
{
  if (doc==Fs->put_doc) KfTrail(*s,0,s);
  return TRUE;
}

U0 KfCheck()
{
  CDoc *doc=DocNew,*old=Fs->put_doc;
  U8 *stk=GetRSP,*hndlr=keydev.hndlr,desc[STR_LEN];
  Bool raw=Raw(OFF);
  StrCpy(desc,keydev.desc);
  kf_owner=Fs;
  kf_hits=kf_bits=0;
  CKeyDevEntry *hook=KeyDevAdd(&KfKeys,NULL,0x1321,TRUE);
  PutKey('k',0x25);
  PutChars('xy');
  PutS("A");
  hook=KeyDevAdd(&KfKeys,&KfString,0x1321,TRUE);
  PutS("b");
  Print("c:%d",5);
  PrintWarn("d:%d",6);
  PrintErr("e:%d",7);
  doc->flags|=DOCF_IN_DOLLAR;
  Fs->put_doc=doc;
  GetOutOfDollar;
  PrintErr("f:%d",9);
  doc->flags&=~DOCF_IN_DOLLAR;
  DocPrint(doc,"z\tq\n");
  DocPutLine(doc,doc->head.next);
  CHashFun *fun=HashFind("DocDump",Fs->hash_table,HTT_FUN);
  U0 (*dump)(CDoc *,I64);
  if (fun) {
    dump=fun->exe_addr;
    (*dump)(doc,0);
  }
  PutKey('D',SCF_KEY_DESC);
  if (!StrCmp(keydev.desc,"Cmd /Hook7") && KfSite(keydev.hndlr,"KfKeys"))
    Bts(&kf_bits,29);
  StrCpy(keydev.desc,desc);
  keydev.hndlr=hndlr;
  KeyDevRem(hook);
  doc->user_put_key=&KfDocKeys;
  PutKey('J',1);
  PutChars('Z');
  doc->user_put_s=&KfDocS;
  PutS("g");
  Print("h:%d",14);
  PrintWarn("i:%d",15);
  Fs->put_doc=old;
  hook=KeyDevAdd(&KfKeys,&KfString,0x1321,TRUE);
  StreamPrint("out:%d",81);
  StreamDoc(doc);
  CCmpCtrl *cc=CmpCtrlNew("",CCF_DONT_FREE_BUF);
  Free(cc->lex_include_stk->full_name);
  cc->lex_include_stk->full_name=StrNew("::/Home/Foo.HC");
  QueIns(cc,Fs->last_cc);
  StreamDir;
  QueRem(cc);
  CmpCtrlDel(cc);
  KeyDevRem(hook);
  DocDel(doc);
  Raw(raw);
  kf_owner=NULL;
  if (stk==GetRSP && kf_hits==29) Bts(&kf_bits,30);
}

// The heap hooks in Kernel/Mem/MAllocFree.HC can walk through Print.
CTask *kh_owner;
U8 *kh_buf,*kh_free,*kh_pc[4];
U8 *kh_mpc[5],*kh_alloc;
I64 kh_size;

U0 KhMalloc(U8 *p)
{
  I64 i;
  if (Fs==kh_owner) {
    kh_alloc=p;
    for (i=0;i<5;i++) kh_mpc[i]=Caller(i);
  }
}

U0 KhFree(U8 *p)
{
  I64 i;
  if (Fs==kh_owner && p==kh_buf && p) {
    kh_free=p;
    for (i=0;i<4;i++) kh_pc[i]=Caller(i);
    kh_size=MSize(p);
  }
}

Bool KhBuf(U8 *s)
{
  if (Fs!=kh_owner) return FALSE;
  kh_buf=s;
  return TRUE;
}

Bool KhKey(I64,I64)
{
  return FALSE;
}

U0 KhCheck()
{
  U8 *stk=GetRSP;
  CKeyDevEntry *hook=KeyDevAdd(&KhKey,&KhBuf,0x1321,TRUE);
  kh_owner=Fs;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
    ext[EXT_HEAPLOG_MALLOC]=&KhMalloc;
    ext[EXT_HEAPLOG_FREE]=&KhFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    Print("%s","hello");
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  kh_owner=NULL;
  KeyDevRem(hook);
  if (kh_buf && kh_alloc==kh_buf && kh_free==kh_buf && kh_size==STR_LEN && stk==GetRSP)
    Bts(&kf_bits,31);
  if (KfSite(kh_mpc[0],"KhMalloc") && KfSite(kh_mpc[1],"MAlloc") &&
      KfSite(kh_mpc[2],"StrPrintJoin") && KfSite(kh_mpc[3],"Print") &&
      KfSite(kh_mpc[4],"KhCheck"))
    Bts(&kf_bits,32);
  if (KfSite(kh_pc[0],"KhFree") && KfSite(kh_pc[1],"Free") &&
      KfSite(kh_pc[2],"Print") && KfSite(kh_pc[3],"KhCheck"))
    Bts(&kf_bits,33);
}

U0 KhLength()
{
  static I64 lengths[9]={0,1,142,143,144,145,295,296,297};
  U8 src[298],*p,*s;
  I64 i,n,cap;
  for (i=0;i<9;i++) {
    n=lengths[i];
    MemSet(src,'A'+i,n);
    src[n]=0;
    cap=STR_LEN;
    while (n>=cap) cap=CeilI64(2*cap+1,8);
    p=src;
    s=StrPrintJoin(NULL,"%s",1,&p);
    if (s!=src && !StrCmp(s,src) && MSize(s)==cap) Bts(&kf_bits,34+i);
    Free(s);
  }
  p=NULL;
  s=StrPrintJoin(NULL,"%s",1,&p);
  if (!*s && MSize(s)==STR_LEN) Bts(&kf_bits,43);
  Free(s);
}

// Observe the registration calls in Terry A. Davis's Kernel/KeyDev.HC.
CTask *kd_owner;
I64 kd_bits,kd_cnt,kd_op[32],kd_size[32],kd_irq[32],kd_idx;
U8 *kd_pc[32][8],*kd_ptr[32],*kd_fn[32],*kd_n[32],*kd_s[32];

U0 KdLog(U8 *p,I64 op)
{
  I64 i,j;
  if (Fs==kd_owner) {
    i=kd_cnt++;
    if (i<32) {
      kd_op[i]=op;
      kd_ptr[i]=p;
      kd_fn[i]=keydev.fp_ctrl_alt_cbs[kd_idx];
      kd_n[i]=keydev.ctrl_alt_no_shift_descs[kd_idx];
      kd_s[i]=keydev.ctrl_alt_shift_descs[kd_idx];
      kd_irq[i]=Bt(&keydev.ctrl_alt_in_irq_flags,kd_idx);
      if (p)
        kd_size[i]=MSize(p);
      else
        kd_size[i]=0;
      for (j=0;j<8;j++) kd_pc[i][j]=Caller(j);
    }
  }
}

U0 KdAlloc(U8 *p) { KdLog(p,1); }
U0 KdFree(U8 *p) { KdLog(p,2); }
U0 KdFirst(I64) {}
U0 KdNext(I64) {}
Bool KdKey(I64,I64) { return FALSE; }

U0 KdCheck()
{
  U8 *m,*f,*stk=GetRSP,*a,*b,*c,*d;
  CKeyDevEntry *e1,*e2;
  static I64 ops[16]={1,2,1,1,2,2,2,1,2,1,2,1,2,1,2,2};
  static I64 sizes[10]={0,8,0,16,8,16,16,8,16,8};
  I64 ch,i,j,old_pc=keydev.hndlr;
  U8 old[STR_LEN];
  kd_bits=kd_cnt=0;
  StrCpy(old,keydev.desc);
  for (kd_idx=0;kd_idx<26;kd_idx++)
    if (!keydev.fp_ctrl_alt_cbs[kd_idx] && !keydev.ctrl_alt_no_shift_descs[kd_idx] &&
        !keydev.ctrl_alt_shift_descs[kd_idx] && !Bt(&keydev.ctrl_alt_in_irq_flags,kd_idx))
      break;
  if (kd_idx>=26) return;
  ch=kd_idx+'a';
  kd_owner=Fs;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    m=ext[EXT_HEAPLOG_MALLOC];
    f=ext[EXT_HEAPLOG_FREE];
    ext[EXT_HEAPLOG_MALLOC]=&KdAlloc;
    ext[EXT_HEAPLOG_FREE]=&KdFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    KeyDescSet("Cmd /Test%d",34);
    e1=KeyDevAdd(&KdKey,NULL,0x1321);
    e2=KeyDevAdd(&KdKey,NULL,0x1321,TRUE);
    KeyDevRem(e2);
    CtrlAltCBSet(ch,&KdFirst,"one","shift one",TRUE);
    a=keydev.ctrl_alt_no_shift_descs[kd_idx];
    b=keydev.ctrl_alt_shift_descs[kd_idx];
    CtrlAltCBSet(ch-32,&KdNext,"two normal","two");
    c=keydev.ctrl_alt_no_shift_descs[kd_idx];
    d=keydev.ctrl_alt_shift_descs[kd_idx];
    CtrlAltCBSet('!',&KdFirst,"invalid");
    if (keydev.fp_ctrl_alt_cbs[kd_idx]==&KdNext && c && d &&
        !StrCmp(c,"two normal") && !StrCmp(d,"two"))
      kd_bits|=32768;
    CtrlAltCBSet(ch,NULL);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  kd_owner=NULL;
  if (stk==GetRSP && !StrCmp(keydev.desc,"Cmd /Test34") &&
      KfSite(keydev.hndlr,"KdCheck"))
    kd_bits|=1;
  StrCpy(keydev.desc,old);
  keydev.hndlr=old_pc;
  if (kd_cnt!=16) return;

  // One pair for KeyDescSet, then two allocations and two frees for the hooks.
  if (kd_ptr[0] && kd_ptr[0]==kd_ptr[1] && kd_size[0]==STR_LEN && kd_size[1]==STR_LEN)
    kd_bits|=2;
  if (e1 && e2 && e1!=e2 && kd_ptr[2]==e1 && kd_ptr[3]==e2 && kd_ptr[4]==e1 && kd_ptr[5]==e2)
    kd_bits|=4;
  for (i=2;i<6 && kd_size[i]==sizeof(CKeyDevEntry);i++);
  if (i==6) kd_bits|=8;

  // The new handler comes first. Each Free runs before its own AStrNew.
  if (!kd_ptr[6] && kd_ptr[7]==a && !kd_ptr[8] && kd_ptr[9]==b &&
      kd_ptr[10]==a && kd_ptr[11]==c && kd_ptr[12]==b && kd_ptr[13]==d &&
      kd_ptr[14]==c && kd_ptr[15]==d)
    kd_bits|=16;
  for (i=6;i<16 && kd_size[i]==sizes[i-6];i++);
  if (i==16) kd_bits|=32;
  for (i=6;i<16;i++) {
    if (i<10 && kd_fn[i]!=&KdFirst || i>=10 && i<14 && kd_fn[i]!=&KdNext ||
        i>=14 && kd_fn[i] || kd_irq[i]!=(i>=10 && i<14))
      break;
  }
  if (i==16) kd_bits|=64;
  for (i=6;i<16;i++) {
    if (i<8 && kd_n[i] || i>=8 && i<12 && kd_n[i]!=a ||
        i>=12 && i<15 && kd_n[i]!=c || i==15 && kd_n[i])
      break;
  }
  if (i==16) kd_bits|=128;
  for (i=6;i<16;i++)
    if (i<10 && kd_s[i] || i>=10 && i<14 && kd_s[i]!=b || i>=14 && kd_s[i]!=d)
      break;
  if (i==16) kd_bits|=256;
  if (!keydev.fp_ctrl_alt_cbs[kd_idx] && !keydev.ctrl_alt_no_shift_descs[kd_idx] &&
      !keydev.ctrl_alt_shift_descs[kd_idx] && !Bt(&keydev.ctrl_alt_in_irq_flags,kd_idx))
    kd_bits|=512;

  // Walk the captured return sites after removing both heap hooks.
  for (i=0;i<16;i++) {
    if (kd_op[i]!=ops[i] || !KfSite(kd_pc[i][0],"KdLog")) break;
    if (ops[i]==1) {
      if (!KfSite(kd_pc[i][1],"KdAlloc") || !KfSite(kd_pc[i][2],"MAlloc")) break;
    } else if (!KfSite(kd_pc[i][1],"KdFree") || !KfSite(kd_pc[i][2],"Free")) break;
  }
  if (i==16) kd_bits|=1024;
  if (KfSite(kd_pc[0][3],"StrPrintJoin") && KfSite(kd_pc[0][4],"KeyDescSet") &&
      KfSite(kd_pc[0][5],"KdCheck") && KfSite(kd_pc[1][3],"KeyDescSet") &&
      KfSite(kd_pc[1][4],"KdCheck"))
    kd_bits|=2048;
  for (i=2;i<4;i++)
    if (!KfSite(kd_pc[i][3],"CAlloc") || !KfSite(kd_pc[i][4],"ACAlloc") ||
        !KfSite(kd_pc[i][5],"KeyDevAdd") || !KfSite(kd_pc[i][6],"KdCheck"))
      break;
  if (i==4) kd_bits|=4096;
  if (KfSite(kd_pc[4][3],"KeyDevRem") && KfSite(kd_pc[4][4],"KeyDevAdd") &&
      KfSite(kd_pc[4][5],"KdCheck") && KfSite(kd_pc[5][3],"KeyDevRem") &&
      KfSite(kd_pc[5][4],"KdCheck"))
    kd_bits|=8192;
  for (i=6;i<16;i++) {
    j=3;
    if (ops[i]==1) {
      if (!KfSite(kd_pc[i][j++],"StrNew") || !KfSite(kd_pc[i][j++],"AStrNew")) break;
    }
    if (!KfSite(kd_pc[i][j++],"CtrlAltCBSet") || !KfSite(kd_pc[i][j],"KdCheck")) break;
  }
  if (i==16) kd_bits|=16384;
}

// Restore the live keyboard before resolving any return address.
I64 ki_bits;
U0 KiInit()
{
  CKeyDevGlbls saved;
  CKeyDevEntry *head=&keydev.put_key_head;
  U8 *m,*f,*stk=GetRSP;
  I64 i,j;
  U0 (*init)();
  init=&KeyDevInit;
  ki_bits=kd_cnt=0;
  kd_idx='C'-'A';
  PUSHFD
  CLI
  MemCpy(&saved,&keydev,sizeof(CKeyDevGlbls));
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    kd_owner=Fs;
    m=ext[EXT_HEAPLOG_MALLOC];
    f=ext[EXT_HEAPLOG_FREE];
    ext[EXT_HEAPLOG_MALLOC]=&KdAlloc;
    ext[EXT_HEAPLOG_FREE]=&KdFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    (*init)();
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    kd_owner=NULL;
    if (kd_cnt==29 && kd_ptr[0]==keydev.fp_ctrl_alt_cbs &&
        kd_ptr[1]==keydev.ctrl_alt_no_shift_descs &&
        kd_ptr[2]==keydev.ctrl_alt_shift_descs &&
        kd_ptr[3]==head->next && kd_ptr[4]==head->last)
      ki_bits|=1;
    KeyDevRem(head->next);
    KeyDevRem(head->last);
    for (i=0;i<26;i++) {
      Free(keydev.ctrl_alt_no_shift_descs[i]);
      Free(keydev.ctrl_alt_shift_descs[i]);
    }
    Free(keydev.fp_ctrl_alt_cbs);
    Free(keydev.ctrl_alt_no_shift_descs);
    Free(keydev.ctrl_alt_shift_descs);
    MemCpy(&keydev,&saved,sizeof(CKeyDevGlbls));
  }
  POPFD

  if (kd_cnt!=29) return;
  if (GetRSP==stk) ki_bits|=2;
  for (i=0;i<29;i++) {
    if (!KfSite(kd_pc[i][0],"KdLog")) break;
    if (i<5 || i%3==0) {
      if (kd_op[i]!=1 || !kd_ptr[i] || !KfSite(kd_pc[i][1],"KdAlloc") ||
          !KfSite(kd_pc[i][2],"MAlloc")) break;
    } else if (kd_op[i]!=2 || kd_ptr[i] || !KfSite(kd_pc[i][1],"KdFree") ||
               !KfSite(kd_pc[i][2],"Free")) break;
  }
  if (i==29) ki_bits|=4;
  for (i=0;i<3;i++)
    if (kd_size[i]!=26*sizeof(U8 *) || !KfSite(kd_pc[i][3],"CAlloc") ||
        !KfSite(kd_pc[i][4],"KeyDevInit") || !KfSite(kd_pc[i][5],"KiInit")) break;
  if (i==3) ki_bits|=8;
  for (i=3;i<5;i++)
    if (kd_size[i]!=sizeof(CKeyDevEntry) || !KfSite(kd_pc[i][3],"CAlloc") ||
        !KfSite(kd_pc[i][4],"ACAlloc") || !KfSite(kd_pc[i][5],"KeyDevAdd") ||
        !KfSite(kd_pc[i][6],"KeyDevInit") || !KfSite(kd_pc[i][7],"KiInit")) break;
  if (i==5) ki_bits|=16;
  for (i=5;i<29;i++) {
    j=3;
    if (kd_op[i]==1)
      if (!KfSite(kd_pc[i][j++],"StrNew") || !KfSite(kd_pc[i][j++],"AStrNew")) break;
    if (!KfSite(kd_pc[i][j++],"CtrlAltCBSet") ||
        !KfSite(kd_pc[i][j++],"KeyDevInit") || !KfSite(kd_pc[i][j],"KiInit")) break;
  }
  if (i==29) ki_bits|=32;
}

KfCheck;
KhCheck;
KhLength;
KdCheck;
KiInit;
"Key device frames %X %X %X DONE\n",kf_bits,kd_bits,ki_bits;
