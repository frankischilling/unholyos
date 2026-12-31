// Terry A. Davis's DocTerm.HC, Menu.HC and Compiler/Lex.HC.
// Resolve return addresses only after restoring the heap hooks.
#ifndef LexNumbers
extern U0 LexIncludeStr(CCmpCtrl *cc,U8 *name,U8 *src,Bool actual_file);
#endif
CTask *dtf_owner;
I64 dtf_count,dtf_pc[4][5];

U0 DtfHook(U8 *p)
{
  I64 i,j;
  if (p && Fs==dtf_owner && dtf_count<4) {
    j=dtf_count++;
    for (i=0;i<5;i++) dtf_pc[j][i]=Caller(i+1);
  }
}

Bool DtfSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j>=dtf_count) return FALSE;
  h=FunSegFind(dtf_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

U0 DocTermFrames()
{
  I64 i,frames=0,results=0,slot,noreg token;
  U8 *save,*sp,title[STR_LEN],*prefix,*rest,*caller;
  CDoc *p=DocNew,noreg *b;
  CDocEntry *e;
  CMenu noreg *m;
  CMenuEntry *found;
  CCmpCtrl *cc;
  CLexFile *root;
  Bool ok;
  dtf_owner=Fs;
  MemCpy(title,Fs->task_title,STR_LEN);
  for (i=0;i<8;i++) {
    if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) break;
    b=m=cc=NULL;
    token=0;
    ok=FALSE;
    if (i<2) {
      MemSet(Fs->task_title,'T',STR_LEN-1);
      Fs->task_title[STR_LEN-1]=0;
    } else if (i>=4) {
      caller="Lex";
      rest=";";
      switch (i) {
        case 4: prefix="}"; break;
        case 5: prefix="0x2"; rest="A;"; break;
        case 6: prefix="\"Ab"; rest="c\";"; caller="LexInStr"; break;
        case 7: prefix="// comment"; rest="\n42;"; caller="LexSkipEol"; break;
      }
      cc=CmpCtrlNew(rest,CCF_DONT_FREE_BUF);
      root=cc->lex_include_stk;
      LexIncludeStr(cc,"Part.HC",StrNew(prefix),FALSE);
    }
    if (i<4) slot=EXT_HEAPLOG_MALLOC;
    else slot=EXT_HEAPLOG_FREE;
    save=ext[slot];
    dtf_count=0;
    sp=GetRSP;
    try {
      ext[slot]=&DtfHook;
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      switch (i) {
        case 0: b=DocBorderNew(NULL); break;
        case 1: b=DocBorderNew(p); break;
        case 2: m=MenuNew(""); break;
        case 3: m=MenuNew("Root { First(1,37,6*7); Other(); }"); break;
        default: token=Lex(cc);
      }
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    } catch {
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      Fs->catch_except=TRUE;
    }
    ext[slot]=save;
    if (i<2) {
      MemCpy(Fs->task_title,title,STR_LEN);
      if (DtfSite(0,0,"MAlloc") && DtfSite(0,1,"CAlloc") && DtfSite(0,2,"DocNew") &&
          DtfSite(0,3,"DocBorderNew") && DtfSite(3,1,"StrPrintJoin") &&
          DtfSite(3,2,"DocPrint") && DtfSite(3,3,"DocBorderNew"))
        frames|=1<<i;
      if (b && b->flags&DOCF_BORDER_DOC)
        for (e=b->head.next;e!=b;e=e->next)
          if (e->type_u8==DOCT_DATA && e->data==Fs->task_title &&
              e->len==STR_LEN-1 && e->tag && StrLen(e->tag)==STR_LEN+2 &&
              !StrCmp(e->tag+STR_LEN-1,"..."))
            ok=TRUE;
      DocDel(b);
    } else if (i<4) {
      if (DtfSite(0,0,"MAlloc") && DtfSite(0,1,"CAlloc") &&
          DtfSite(0,2,"CmpCtrlNew") && DtfSite(0,3,"MenuNew") &&
          DtfSite(1,2,"LexFilePush") && DtfSite(1,3,"CmpCtrlNew"))
        frames|=1<<i;
      if (m && m->task==Fs)
        if (i==2)
          ok=!m->sub;
        else if (m->sub && m->sub->dir && m->sub->sub && m->sub->sub->next) {
          dtf_count=0;
          ext[slot]=&DtfHook;
          LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
          found=MenuEntryFind(m,"Root/First");
          LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
          ext[slot]=save;
          if (dtf_count!=2 || !DtfSite(0,1,"StrNew") ||
              !DtfSite(0,2,"MenuEntryFind") || !DtfSite(1,2,"MenuEntryFind"))
            frames&=~(1<<i);
          ok=found==m->sub->sub && found->arg1==37 && found->arg2==42 &&
             MenuEntryFind(m,"")==m && !MenuEntryFind(m,"Root//First");
        }
      MenuDel(m);
    } else {
      if (DtfSite(0,0,"Free") && DtfSite(0,1,"LexFilePop") &&
          DtfSite(0,2,"LexGetChar") && DtfSite(0,3,caller) &&
          DtfSite(2,1,"LexFilePop"))
        frames|=1<<i;
      if (cc->lex_include_stk==root)
        switch (i) {
          case 4: ok=token=='}'; break;
          case 6: ok=token==TK_STR && !StrCmp(cc->cur_str,"Abc"); break;
          default: ok=token==TK_I64 && cc->cur_i64==42;
        }
      CmpCtrlDel(cc);
    }
    if (GetRSP==sp && ok) results|=1<<i;
  }
  DocDel(p);
  "\nTerminal frames %X %X DONE\n",frames,results;
}

DocTermFrames;
