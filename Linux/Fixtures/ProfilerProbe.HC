U0 ProfilerProbe()
{
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  Bool raw=Raw(FALSE),found_idle=FALSE;
  I64 checks=0,flags=GetRFlags,i,before,idle=SYS_IDLE_PT;
  U8 *report;

  doc->flags|=DOCF_NO_CURSOR;
  Fs->put_doc=doc;
  ProfRep;
  report=DocSave(doc);
  if (StrMatch("Profiler Not Active\n",report) &&
      StrMatch("No Profiler Statistic\n",report))
    checks|=1;
  Free(report);
  DocClear(doc,TRUE);

  Prof(1);
  Busy(50000);
  Sleep(60);
  CLI
  before=pf_buf_in_ptr;
  if (pf_cpu==0 && pf_depth==1 && before>0 && !(before&1) &&
      Gs->profiler_timer_irq==&ProfTimerInt && pf_jiffy_end>=pf_jiffy_start)
    checks|=2;
  for (i=0;i<before;i++)
    if (pf_array[i]==idle)
      found_idle=TRUE;
  if (found_idle)
    checks|=4;
  pf_array[0]=idle;
  pf_array[1]=0;
  pf_array[2]=idle;
  pf_buf_in_ptr=3;
  pf_jiffy_start=100;
  pf_jiffy_end=200;
  ProfRep(2);
  SetRFlags(flags);
  report=DocSave(doc);
  if (pf_array[0]==0 && pf_array[1]==idle && pf_array[2]==idle &&
      !Gs->profiler_timer_irq && !(pf_prof_active&1) &&
      StrMatch("2.00 00000002:",report) && !StrMatch("00000001:",report) &&
      StrMatch("Total Time:0.100000s",report))
    checks|=8;
  Free(report);
  DocClear(doc,TRUE);

  Prof(-1);
  Busy(12000);
  ProfRep(1,TRUE);
  report=DocSave(doc);
  if (!pf_buf_in_ptr && !(pf_prof_active&1) &&
      Gs->profiler_timer_irq==&ProfTimerInt &&
      !StrMatch("Profiler Not Active",report) &&
      StrMatch("No Profiler Statistic",report))
    checks|=16;
  Free(report);
  DocClear(doc,TRUE);

  CLI
  Prof;
  pf_array[0]=idle;
  pf_buf_in_ptr=1;
  ProfRep(2,TRUE);
  if ((pf_prof_active&1) && Gs->profiler_timer_irq==&ProfTimerInt)
    checks|=32;
  SetRFlags(flags);
  Busy(25000);
  if (pf_buf_in_ptr>1)
    checks|=64;

  CLI
  before=pf_buf_in_ptr=PF_ARRAY_CNT/2;
  Prof(3,mp_cnt);
  report=DocSave(doc);
  if (pf_cpu==0 && !pf_depth && pf_buf_in_ptr>=before &&
      Gs->profiler_timer_irq==&ProfTimerInt && StrMatch("Invalid CPU",report))
    checks|=128;
  Free(report);

  CLI
  pf_depth=3;
  pf_buf_in_ptr=PF_ARRAY_CNT-1;
  ProfTimerInt(Gs->idle_task);
  if (pf_buf_in_ptr==PF_ARRAY_CNT && pf_array[PF_ARRAY_CNT-1]==idle)
    checks|=256;
  pf_buf_in_ptr=1;
  ProfRep(2);
  SetRFlags(flags);

  Fs->put_doc=saved;
  DocDel(doc);
  Raw(raw);
  "Profiler checks %X DONE\n",checks;
}
ProfilerProbe;
