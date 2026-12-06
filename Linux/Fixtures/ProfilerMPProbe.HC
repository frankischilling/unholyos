U0 ProfilerMPProbe()
{
  I64 cpu=mp_cnt>1,checks=0,i,initial;
  I64 *array;

  Prof(0,cpu);
  array=pf_array;
  initial=cpu_structs[cpu].total_jiffies;
  Sleep(100);
  if (pf_cpu==cpu && cpu_structs[cpu].profiler_timer_irq==&ProfTimerInt &&
      pf_buf_in_ptr>0 && cpu_structs[cpu].total_jiffies>initial)
    checks|=1;
  for (i=0;i<pf_buf_in_ptr;i++)
    if (pf_array[i]==SYS_IDLE_PT) {
      checks|=2;
      break;
    }

  Prof(1,0);
  Busy(40000);
  if (pf_cpu==0 && pf_array==array && (!cpu || !cpu_structs[cpu].profiler_timer_irq) &&
      cpu_structs[0].profiler_timer_irq==&ProfTimerInt &&
      pf_buf_in_ptr>0 && !(pf_buf_in_ptr&1))
    checks|=4;
  ProfRep(PF_ARRAY_CNT);
  "MP profiler checks %X DONE\n",checks;
}
ProfilerMPProbe;
