// Check report grouping and filtering against Terry A. Davis's Profiler.HC.
I64 ProfReportTarget(I64 n)
{
  return n+1;
}

U0 ProfilerReportProbe()
{
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  Bool raw=Raw(FALSE);
  I64 checks=0,flags=GetRFlags,addr=&ProfReportTarget;
  U8 *report,*link;

  doc->flags|=DOCF_NO_CURSOR;
  Fs->put_doc=doc;
  Prof(-1);
  CLI
  pf_array[0]=addr+2;
  pf_array[1]=addr;
  pf_array[2]=addr+1;
  pf_array[3]=addr;
  pf_array[4]=addr+2;
  pf_buf_in_ptr=5;
  pf_jiffy_start=100;
  pf_jiffy_end=200;
  ProfRep(3);
  SetRFlags(flags);
  report=DocSave(doc);
  if (StrMatch("5.00 00000005:&ProfReportTarget\n",report))
    checks|=1;
  if (!StrMatch("00000002:",report) && !StrMatch("00000001:",report))
    checks|=2;
  if (StrMatch("Total Time:0.100000s",report))
    checks|=4;
  Free(report);
  DocClear(doc,TRUE);

  Prof(-1);
  CLI
  pf_array[0]=addr+1;
  pf_array[1]=1;
  pf_array[2]=SYS_IDLE_PT;
  pf_array[3]=addr+1;
  pf_buf_in_ptr=4;
  pf_jiffy_end=pf_jiffy_start;
  ProfRep;
  SetRFlags(flags);
  report=DocSave(doc);
  link=MStrPrint("200.00 00000002:$$LK,\"&ProfReportTarget+0x0001\",A=\"AD:0x%X\"$$",addr+1);
  if (StrMatch(link,report))
    checks|=8;
  if (StrMatch("200.00 00000002:&ProfReportTarget\n",report))
    checks|=16;
  if (StrMatch("100.00 00000001:SYS_IDLE_PT\n",report))
    checks|=32;
  if (StrMatch("100.00 00000001:1\n",report))
    checks|=64;
  if (StrMatch("Total Time:0.001000s",report))
    checks|=128;
  Free(link);
  Free(report);
  Fs->put_doc=saved;
  DocDel(doc);
  Raw(raw);
  "Profile totals %X DONE\n",checks;
}
ProfilerReportProbe;
