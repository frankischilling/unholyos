I64 MPPrintBarrier(I64 cpu)
{
  return cpu==Gs->num;
}

U0 MPPrintProbe()
{
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  Bool old_raw=Raw(FALSE),loaded=FALSE,drained=TRUE;
  I64 cpu,n,total=0,bits=0;
  CJob *job;
  U8 *text,*needle,*p;

  doc->flags|=DOCF_NO_CURSOR;
  Fs->put_doc=doc;
  try {
    ExeFile2("::/Demo/MultiCore/MPPrint.HC");
    loaded=TRUE;
  } catch {
    Fs->catch_except=TRUE;
  }
  for (cpu=0;cpu<mp_cnt;cpu++) {
    job=JobQue(&MPPrintBarrier,cpu,cpu,0);
    if (!job || !JobResGet(job)) drained=FALSE;
  }
  Fs->put_doc=saved;
  Raw(old_raw);
  if (loaded) bits|=1;
  if (drained) bits|=2;

  text=DocSave(doc);
  for (cpu=0;cpu<mp_cnt;cpu++) {
    needle=MStrPrint("CPU%d ",cpu);
    p=text;
    n=0;
    while (p && (p=StrMatch(needle,p))) {
      n++;
      p+=StrLen(needle);
    }
    Free(needle);
    if (n!=2*((499-cpu)/mp_cnt+1))
      drained=FALSE;
    total+=n;
  }
  if (drained) bits|=4;
  if (total==1000) bits|=8;
  Free(text);
  DocDel(doc);
  "MP print %d %d %X DONE\n",mp_cnt,total,bits;
}

MPPrintProbe;
