// Exercise the installed functions from Terry A. Davis's HeapLog.HC.
class CHLProbe
{
  CHLProbe *next,*last;
  U8 *addr;
  I64 cnt;
  U8 *caller[5];
};

I64 hl_code[5],hl_check[20];
U8 hl_text[32768];

asm {
  IMPORT _MALLOC,MAllocAligned;
_HL_DIRECT::
  PUSH RBP
  MOV RBP,RSP
  PUSH U64 [RBP+16]
  PUSH 63
  CALL _MALLOC
_HL_RET::
  POP RBP
  RET1 8
_HL_DEPTH2::
  PUSH RBP
  MOV RBP,RSP
  PUSH U64 [RBP+16]
  CALL _HL_DIRECT
_HL_RET2::
  POP RBP
  RET1 8
_HL_DEPTH3::
  PUSH RBP
  MOV RBP,RSP
  PUSH U64 [RBP+16]
  CALL _HL_DEPTH2
_HL_RET3::
  POP RBP
  RET1 8
_HL_DEPTH4::
  PUSH RBP
  MOV RBP,RSP
  PUSH U64 [RBP+16]
  CALL _HL_DEPTH3
_HL_RET4::
  POP RBP
  RET1 8
_HL_DEPTH5::
  PUSH RBP
  MOV RBP,RSP
  PUSH U64 [RBP+16]
  CALL _HL_DEPTH4
_HL_RET5::
  POP RBP
  RET1 8
_HL_ALIGNED::
  PUSH RBP
  MOV RBP,RSP
  PUSH 0
  PUSH U64 [RBP+16]
  PUSH 64
  PUSH 67
  CALL MAllocAligned
_HL_ALIGN_RET::
  POP RBP
  RET1 8
}

_extern _HL_DIRECT U8 *HLDirect(CHeapCtrl *hc);
_extern _HL_RET U0 HLReturn();
_extern _HL_DEPTH5 U8 *HLDepth5(CHeapCtrl *hc);
_extern _HL_RET2 U0 HLReturn2();
_extern _HL_RET3 U0 HLReturn3();
_extern _HL_RET4 U0 HLReturn4();
_extern _HL_RET5 U0 HLReturn5();
_extern _HL_ALIGNED U8 *HLAligned(CHeapCtrl *hc);
_extern _HL_ALIGN_RET U0 HLAlignReturn();

U8 *HLVar(U8 *name)
{
  CHashGlblVar *var=HashFind(name,adam_task->hash_table,HTT_GLBL_VAR);
  return var->data_addr;
}

I64 HLCode(U8 *name)
{
  CHashFun *fun=HashFind(name,adam_task->hash_table,HTT_FUN);
  return fun->exe_addr;
}

CHLProbe *HLFind(U8 *addr,CQue *table)
{
  CQue *head=&table[addr>>3&0xFFF];
  CHLProbe *p=head->next;
  while (p!=head) {
    if (p->addr==addr) return p;
    p=p->next;
  }
  return NULL;
}

U0 HLRun()
{
  I64 i,n,flags;
  CQue **table=HLVar("heaplog_head");
  CHeapCtrl **hc=HLVar("heaplog_hc"),**watch=HLVar("heaplog_hc_watched");
  CHeapCtrl *a=HeapCtrlInit(,,sys_data_bp),*b=HeapCtrlInit(,,sys_data_bp);
  CDoc *old=Fs->put_doc,*doc=DocNew;
  U8 *p[48],*aligned,*base,*other,*s,**many;
  CHLProbe *node;
  hl_code[0]=HLCode("HeapLogMAlloc"); hl_code[1]=HLCode("HeapLogFree");
  hl_code[2]=HLCode("HeapLog"); hl_code[3]=HLCode("HeapLogAddrRep");
  hl_code[4]=HLCode("HeapLogSizeRep");
  doc->flags|=DOCF_NO_CURSOR;
  Fs->put_doc=doc;
  HeapLogAddrRep;
  HeapLogSizeRep;
  flags=GetRFlags;
  hl_check[0]=!HeapLog(ON,a) && *table && *hc && *watch==a;
  hl_check[1]=HeapLog(ON,b) && *watch==a &&
    Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  hl_check[2]=ext[EXT_HEAPLOG_MALLOC]==hl_code[0] &&
    ext[EXT_HEAPLOG_FREE]==hl_code[1];
  for (i=0;i<32;i++) p[i]=HLDirect(a);
  for (i=32;i<48;i++) p[i]=HLDirect(a);
  hl_check[3]=0;
  for (i=0;i<48;i++) {
    node=HLFind(p[i],*table);
    if (node && node->caller[0]==&HLReturn &&
        node->last->next==node && node->next->last==node)
      hl_check[3]++;
  }
  hl_check[4]=HLFind(p[0],*table)->caller[1]!=HLFind(p[32],*table)->caller[1];
  aligned=HLAligned(a);
  base=aligned+aligned(I64 *)[-1];
  node=HLFind(base,*table);
  hl_check[5]=node && node->caller[1]==&HLAlignReturn && !HLFind(aligned,*table);
  other=MAlloc(31,b);
  hl_check[6]=!HLFind(other,*table);
  Free(other);
  Free(NULL);
  Free(aligned);
  hl_check[7]=!HLFind(base,*table);
  hl_check[8]=MSize(p[0]);
  other=HLDepth5(a);
  node=HLFind(other,*table);
  hl_check[16]=node && node->caller[0]==&HLReturn && node->caller[1]==&HLReturn2 &&
    node->caller[2]==&HLReturn3 && node->caller[3]==&HLReturn4 &&
    node->caller[4]==&HLReturn5;
  Free(other);
  HeapLogAddrRep(ON);
  HeapLogSizeRep(ON);
  hl_check[9]=Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) && *hc && *table;
  for (i=1;i<48;i++) Free(p[i]);
  hl_check[10]=HLFind(p[0],*table)!=NULL && !HLFind(p[1],*table);
  // One more allocation than buckets guarantees a collision.
  many=MAlloc(4097*sizeof(U8 *),b);
  for (i=0;i<4097;i++) many[i]=MAlloc(17,a);
  hl_check[17]=0;
  for (i=0;i<4097;i++) {
    node=HLFind(many[i],*table);
    if (node && node->last->next==node && node->next->last==node)
      hl_check[17]++;
  }
  for (i=0;i<4097;i+=2) Free(many[i]);
  hl_check[18]=0;
  for (i=1;i<4097;i+=2) {
    if (!HLFind(many[i-1],*table) && HLFind(many[i],*table)) hl_check[18]++;
    Free(many[i]);
  }
  Free(many);
  hl_check[19]=HLFind(p[0],*table)!=NULL;
  HeapLogSizeRep;
  hl_check[11]=!*hc && !*table && !ext[EXT_HEAPLOG_MALLOC] &&
    !ext[EXT_HEAPLOG_FREE] && !Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  hl_check[12]=!HeapLog(OFF);
  hl_check[13]=!HeapLog && *watch==Fs->data_heap;
  hl_check[14]=HeapLog(OFF);
  hl_check[15]=!((GetRFlags^flags)&512) && !Bt(&sys_semas[SEMA_HEAPLOG_LOCK],0);
  Free(p[0]);
  HeapCtrlDel(a);
  HeapCtrlDel(b);
  Fs->put_doc=old;
  s=DocSave(doc,&n);
  MemSet(hl_text,0,sizeof(hl_text));
  if (n<sizeof(hl_text)) MemCpy(hl_text,s,n);
  Free(s);
  DocDel(doc);
  "HLRESULT %X %X %X\n",hl_check,hl_code,hl_text;
}
