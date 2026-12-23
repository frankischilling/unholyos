// Exercise Terry A. Davis's Kernel/KMisc.HC::TimeCal on Adam.
I64 (*job_clock_cal)();
I64 job_clock_errors;

Bool JobClockKey(I64,I64)
{
  return FALSE;
}

Bool JobClockString(U8 *st)
{
  if (Fs!=adam_task || StrCmp(st,"$$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ Timer Cal Error"))
    return FALSE;
  job_clock_errors++;
  return TRUE;
}

I64 JobClock()
{
  I64 bits=0,flags,counter=3000000;
  U8 *alias;
  CCntsGlbls saved;
  CKeyDevEntry *hook;

  if (Fs!=adam_task || mp_cnt!=1)
    return 0;
  job_clock_errors=0;
  hook=KeyDevAdd(&JobClockKey,&JobClockString,0x20000000);
  flags=GetRFlags;
  CLI
  MemCpy(&saved,&cnts,sizeof(CCntsGlbls));
  alias=dev.uncached_alias;
  // Hold the counter still for two samples. No other task may use this alias.
  dev.uncached_alias=&counter;
  dev.uncached_alias-=HPET_MAIN_CNT;
  cnts.HPET_freq=1000000;
  cnts.HPET_initial=1750000;
  // TempleOS parses the literal 1.25 one ULP above the exact quotient.
  if (HPET==counter && tS*4==5)
    bits|=1;
  (*job_clock_cal)();
  cnts.time_stamp_calibrated=FALSE;
  cnts.time_stamp_kHz_freq=123;
  (*job_clock_cal)();
  if (job_clock_errors==1)
    bits|=2;
  if (!cnts.time_stamp_calibrated && cnts.time_stamp_kHz_freq==123)
    bits|=4;
  counter+=100;
  if ((*job_clock_cal)()==cnts.time_stamp_freq && cnts.time_stamp_calibrated &&
      cnts.time_stamp_kHz_freq==cnts.time_stamp_freq/1000)
    bits|=8;
  // The signed microsecond product wraps below zero.
  Busy(0x100000000000);
  bits|=16;
  if (!(GetRFlags&0x200))
    bits|=32;
  dev.uncached_alias=alias;
  cnts.HPET_freq=saved.HPET_freq;
  (*job_clock_cal)(); // Start the next interval on the real clock.
  MemCpy(&cnts,&saved,sizeof(CCntsGlbls));
  SetRFlags(flags);
  KeyDevRem(hook);
  if (sizeof(CCntsGlbls)==65 && offset(CCntsGlbls.time_stamp_calibrated)==64)
    bits|=64;
  return bits;
}

I64 JobClockRun()
{
  job_clock_cal=Adam("&TimeCal;");
  if (!job_clock_cal)
    return 0;
  if (Fs==adam_task)
    return JobClock;
  return Adam("I64 (*job_clock_call)()=%d;(*job_clock_call)();",&JobClock);
}

"Job clock %X DONE\n",JobClockRun;
