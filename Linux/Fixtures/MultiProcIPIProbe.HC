I64 mp_ipi_hits[MP_PROCESSORS_NUM],mp_ipi_ticks[MP_PROCESSORS_NUM];

interrupt U0 MPProbeFixedIPI()
{
  mp_ipi_hits[Gs->num]++;
  *(dev.uncached_alias+LAPIC_EOI)(U32 *)=0;
}

interrupt U0 MPProbeNMI()
{
  mp_ipi_hits[Gs->num]++;
}

Bool MPProbeIPICount(I64 count,I64 sender)
{
  I64 i,deadline=cnts.jiffies+1000;
  do {
    for (i=0;i<count;i++)
      if (i!=sender && !mp_ipi_hits[i])
        break;
    if (i==count)
      break;
    Yield;
  } while (cnts.jiffies<deadline);
  Sleep(20);
  for (i=0;i<count;i++)
    if (mp_ipi_hits[i]!=(i!=sender)) {
      "IPI sender %d receiver %d count %d\n",sender,i,mp_ipi_hits[i];
      return FALSE;
    }
  return TRUE;
}

I64 MPProbeSendIPI(U8 *unused)
{
  no_warn unused;
  MPIntAll(I_USER+2);
  return Gs->num;
}

I64 MPProbeRunWithoutIRQs(I64 cpu)
{
  CLI
  while (TRUE)
    mp_ipi_ticks[cpu]++;
  return 0;
}

U0 MultiProcIPIProbe()
{
  I64 bits=0,count=mp_cnt,i,flags,deadline;
  I64 ticks[MP_PROCESSORS_NUM];
  U8 *fixed,*nmi;
  Bool okay;
  U0 (*send)(U8,I64);
  send=&MPInt;

  MemSet(mp_ipi_hits,0,sizeof(mp_ipi_hits));
  MemSet(mp_ipi_ticks,0,sizeof(mp_ipi_ticks));
  fixed=IntEntrySet(I_USER+2,&MPProbeFixedIPI);
  MPIntAll(I_USER+2);
  if (MPProbeIPICount(count,0))
    bits|=1;
  if (count==1)
    bits|=2;
  else {
    MemSet(mp_ipi_hits,0,sizeof(mp_ipi_hits));
    if (JobResGet(JobQue(&MPProbeSendIPI,NULL,1,0))==1 &&
        MPProbeIPICount(count,1))
      bits|=2;
  }
  IntEntrySet(I_USER+2,fixed);

  nmi=IntEntrySet(2,&MPProbeNMI);
  MemSet(mp_ipi_hits,0,sizeof(mp_ipi_hits));
  MPNMInt;
  if (MPProbeIPICount(count,0))
    bits|=4;
  IntEntrySet(2,nmi);

  flags=GetRFlags;
  CLI
  MPIntAll(I_WAKE);
  okay=!(GetRFlags & 0x200);
  SetRFlags(flags);
  MPIntAll(I_WAKE);
  if (okay && !((GetRFlags^flags) & 0x200))
    bits|=8;

  for (i=1;i<count;i++)
    JobQue(&MPProbeRunWithoutIRQs,i,i);
  deadline=cnts.jiffies+1000;
  okay=TRUE;
  for (i=1;i<count;i++) {
    while (!mp_ipi_ticks[i] && cnts.jiffies<deadline)
      Yield;
    if (!mp_ipi_ticks[i])
      okay=FALSE;
  }
  MPHalt;
  MemCpy(ticks,mp_ipi_ticks,sizeof(ticks));
  Sleep(40);
  if (okay && mp_cnt==1 && !MemCmp(ticks,mp_ipi_ticks,sizeof(ticks)))
    bits|=16;
  // The public entry still checks the active count after MPHalt.
  try {
    (*send)(I_WAKE,1);
    if (!Bt(&sys_run_level,RLf_MP)) bits|=32;
  } catch {
    if (Fs->except_ch=='MultCore' && Bt(&sys_run_level,RLf_MP)) bits|=32;
    Fs->catch_except=TRUE;
  }
  "MP IPI checks %X\n",bits;
}

MultiProcIPIProbe;
