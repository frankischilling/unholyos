// Compare the size helpers in Terry A. Davis's Adam/Opt/Utils/MemRep.HC.
I64 mr_data[64][4],mr_entry[9];
U8 mr_doc[65536];

U8 *MRFun(I64 i,U8 *name)
{
  CHashFun *fun=HashFind(name,adam_task->hash_table,HTT_FUN);
  return mr_entry[i]=fun->exe_addr;
}

U0 MRRun()
{
  I64 i,flags,n;
  I64 (*tss)(CTSS *p),(*stack)(CTask *t),(*queue)(CTask *t);
  Bool (*report)(CTask *t,Bool force);
  CTask *t=CAlloc(sizeof(CTask));
  CTaskStk *a,*b;
  CJob *w,*d;
  CTSS *p=CAlloc(sizeof(CTSS));
  CDoc *old=Fs->put_doc,*doc;
  CMathODE *o;
  U8 *s;
  tss=MRFun(0,"TSSSize");
  MRFun(1,"PenBrushesSize");
  MRFun(2,"ScrnZoomTablesSize");
  stack=MRFun(3,"TaskStkSize");
  queue=MRFun(4,"TaskQueSize");
  MRFun(5,"BlkDevsSize");
  MRFun(6,"DrvsSize");
  report=MRFun(7,"MemRepTask");
  MRFun(8,"MemRep");
  for (i=0;i<64;i++) {
    a=CAlloc(sizeof(CTaskStk)+i*9);
    b=CAlloc(sizeof(CTaskStk)+i*19);
    if (i&1) a->next_stk=b;
    if (i&2) t->stk=a;
    else t->stk=NULL;
    mr_data[i][0]=(*stack)(t);
    Free(a); Free(b);

    p->st0=CAlloc(1+i*3); p->st1=CAlloc(1+i*5);
    if (i&4) p->st2=CAlloc(1+i*7);
    else p->st2=NULL;
    mr_data[i][1]=(*tss)(p);
    Free(p->st0); Free(p->st1); Free(p->st2);

    QueInit(&t->srv_ctrl.next_waiting);
    QueInit(&t->srv_ctrl.next_done);
    t->srv_ctrl.flags=0x40;
    w=CAlloc(sizeof(CJob)); d=CAlloc(sizeof(CJob));
    if (i&8) QueIns(w,&t->srv_ctrl.next_waiting);
    if (i&16) QueIns(d,&t->srv_ctrl.next_done);
    if (i&32) w->aux_str=CAlloc(i+1);
    d->aux_str=CAlloc(i*7+1);
    flags=GetRFlags;
    mr_data[i][2]=(*queue)(t);
    mr_data[i][3]=t->srv_ctrl.flags==0x40 && !((flags^GetRFlags)&512) &&
          !(*report)(t,FALSE);
    Free(w->aux_str); Free(w); Free(d->aux_str); Free(d);
  }
  Free(p); Free(t);
  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  o=ODENew(8);
  ODEPause(o);
  QueIns(o,Fs->last_ode);
  Fs->put_doc=doc;
  MemRep;
  Fs->put_doc=old;
  QueRem(o);
  ODEDel(o);
  s=DocSave(doc,&n);
  MemSet(mr_doc,0,sizeof(mr_doc));
  if (n<sizeof(mr_doc)) MemCpy(mr_doc,s,n);
  Free(s); DocDel(doc);
  "MRSIZE %X %X %X\n",mr_data,mr_entry,mr_doc;
}
