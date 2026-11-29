I64 WinTimingSample(CWinMgrTimingGlbls *t,F64 deadline)
{
  I64 i,seq=t->calc_idle_cnt,total=t->last_total_jiffies,ticks;
  I64 hit[MP_PROCESSORS_NUM];
  F64 time=t->last_calc_idle_time,expect;
  Bool okay;
  for (i=0;i<mp_cnt;i++)
    hit[i]=t->last_idle_pt_hits[i];
  if (t->calc_idle_cnt!=seq)
    return -1;
  while (t->calc_idle_cnt==seq && tS<deadline)
    Sleep(1);
  if (!seq || t->calc_idle_cnt!=seq+1)
    return -1;
  ticks=t->last_total_jiffies-total;
  if (ticks<=0)
    return 0;
  okay=t->last_calc_idle_time-time>0.25;
  for (i=0;i<mp_cnt;i++) {
    expect=Clamp(ToF64(t->last_idle_pt_hits[i]-hit[i])/ticks,0.01,0.99);
    if (Abs(cpu_structs[i].idle_factor-expect)>0.00000001)
      okay=FALSE;
  }
  if (t->calc_idle_cnt!=seq+1)
    return -1;
  return okay;
}

Bool CheckWinTiming()
{
  I64 res=-1;
  F64 deadline=tS+5.0;
  if (!winmgr.t || sizeof(CWinMgrTimingGlbls)!=2080)
    return FALSE;
  while (res<0 && tS<deadline)
    res=WinTimingSample(winmgr.t,deadline);
  return res==1;
}
"Window idle sample %d\n",CheckWinTiming;
