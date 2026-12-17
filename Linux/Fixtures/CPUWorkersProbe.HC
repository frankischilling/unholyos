// Adam/CPURep.HC, Terry A. Davis, TempleOS
// c26482bb6ad3f80106d28504ec5db3c6a360732c.
class CPUWorkerSample
{
  Bool start,end;
  I64 pending,*swaps,*cycles;
};

Bool CPUWorkerLink(CHashSrcSym *sym,U8 *line,Bool visible)
{
  if (!sym) return FALSE;
  if (!sym->idx || !sym->src_link) return FALSE;
  return !StrCmp(sym->idx,"Info;Time/CPU Cycles;Processor") &&
      StrMatch(line,sym->src_link) && !!(sym->type&HTF_PUBLIC)==visible;
}

Bool CPUWorkerField(CHashClass *c,U8 *name,I64 offset,I64 stars=0)
{
  CMemberLst *m=MemberFind(name,c);
  if (!m) return FALSE;
  return m->offset==offset && m->member_class->ptr_stars_cnt==stars;
}

U0 CPUWorkersProbe()
{
  CHashClass *c=HashFind("CCPURep",Fs->hash_table,HTT_CLASS);
  CHashFun *worker=HashFind("MPCPURep",Fs->hash_table,HTT_FUN);
  CHashFun *rep=HashFind("CPURep",Fs->hash_table,HTT_FUN);
  CPUWorkerSample cr;
  I64 swaps[4],cycles[4],i,bits=0;
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  Bool old_raw=Raw(FALSE);
  U8 *report,*row,*name;
  CMemberLst *m;

  if (CPUWorkerLink(c,"/Adam/CPURep.HC.Z,2",FALSE) &&
      CPUWorkerLink(worker,"/Adam/CPURep.HC.Z,10",FALSE) &&
      CPUWorkerLink(rep,"/Adam/CPURep.HC.Z,26",TRUE)) bits|=1;
  if (c)
    if (c->size==26 && CPUWorkerField(c,"mp_start",0) &&
        CPUWorkerField(c,"mp_end",1) && CPUWorkerField(c,"mp_not_done_flags",2) &&
        CPUWorkerField(c,"swaps",10,2) && CPUWorkerField(c,"cycles",18,2)) bits|=2;
  if (worker)
    if (m=MemberFind("cr",worker))
      if (worker->arg_cnt==1 && m->member_class==c+1) bits|=4;
  if (worker && mp_cnt==4) {
    MemSet(&cr,0,sizeof(CPUWorkerSample));
    MemSet(swaps,0,sizeof(swaps));
    MemSet(cycles,0,sizeof(cycles));
    cr.swaps=swaps;
    cr.cycles=cycles;
    cr.pending=15;
    for (i=0;i<4;i++)
      if (!Spawn(HashVal(worker),&cr,"CPU sample",i,Fs)) LBtr(&cr.pending,i);
    Sleep(20);
    cr.start(U8)=0x80;
    Sleep(100);
    cr.end=TRUE;
    cr.start=TRUE;
    while (cr.pending) Yield;
    for (i=0;i<4 && swaps[i]>0 && cycles[i]>0;i++);
    if (i==4) bits|=8;
  }
  doc->flags|=DOCF_NO_CURSOR;
  Fs->put_doc=doc;
  CPURep(TRUE);
  report=DocSave(doc);
  Fs->put_doc=saved;
  DocDel(doc);
  Raw(old_raw);
  if (StrMatch("\n004 Cores ",report) && StrMatch("Avg Cycles/Swap: ",report) &&
      StrMatch("Avg Time/Swap  : ",report)) bits|=16;
  row=report;
  for (i=0;i<4;i++) {
    name=MStrPrint("\n %02X ",i);
    row=StrMatch(name,row);
    Free(name);
    if (!row) break;
    if (Str2I64(row+5)<=0 || Str2I64(row+19)<=0) break;
  }
  if (i==4)
    if (StrMatch("\n004 ",row)) bits|=32;
  Free(report);
  "CPU workers %X %d DONE\n",bits,mp_cnt;
}
CPUWorkersProbe;
