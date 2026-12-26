// The VMware comparison starts before MakeHome loads the two maps.
U0 LoadBootMaps()
{
  CHashTable *saved=Fs->hash_table,*table=saved;
  while (table && !HashSingleTableFind("SYS_KERNEL",table,HTT_EXPORT_SYS_SYM))
    table=table->next;
  if (!table)
    throw('NoKernel');
  try {
    Fs->hash_table=table;
    MapFileLoad("::/Kernel/Kernel");
    MapFileLoad("::/Compiler/Compiler");
  } catch {
    Fs->hash_table=saved;
    throw;
  }
  Fs->hash_table=saved;
}

LoadBootMaps;
