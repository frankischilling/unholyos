// Terry A. Davis's Kernel/KTask.HC links children to their parent's
// symbols. LoadTest.HC needs these definitions on a secondary CPU.
Bool MPHashSymbols(CTask *task)
{
  CHashTable *t=task->hash_table;
  return HashFind("__DIR__",t,HTT_DEFINE_STR) &&
         HashFind("__FILE__",t,HTT_DEFINE_STR) &&
         HashFind("Fs",t,HTT_FUN);
}

I64 mp_hash_cpu=-1;

U0 MPHashWorker(I64 cpu)
{
  if (Gs->num==cpu && Fs->parent_task==Gs->seth_task && MPHashSymbols(Fs))
    mp_hash_cpu=cpu;
}

I64 MPHashProbe()
{
  I64 i;
  CTask *worker;
  for (i=0;i<mp_cnt;i++) {
    if (!MPHashSymbols(cpu_structs[i].idle_task) ||
        !MPHashSymbols(cpu_structs[i].seth_task))
      return i;
    worker=Spawn(&MPHashWorker,i,"Hash probe",i);
    if (!worker)
      return i;
    DeathWait(worker);
    if (mp_hash_cpu!=i)
      return i;
  }
  return -1;
}

"MP symbols %d DONE\n",MPHashProbe;
