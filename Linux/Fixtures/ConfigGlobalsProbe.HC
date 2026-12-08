#assert sizeof(sys_heap_dbg)==1
#assert sizeof(sys_heap_init_flag)==1
#assert sizeof(sys_heap_init_val)==1
#assert sizeof(sys_mem_init_flag)==1
#assert sizeof(sys_mem_init_val)==1
#assert sizeof(sys_staff_mode_flag)==1
#assert sizeof(sys_var_init_flag)==1
#assert sizeof(sys_var_init_val)==1

U8 *ConfigGlobalExport(U8 *name)
{
  CHash *entry=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (entry)
    return HashVal(entry);
  return NULL;
}

U0 ConfigGlobalsProbe()
{
  I64 checks=0,flags=GetRFlags;
  U8 noreg heap_save,noreg var_save,noreg heap_flag_save;
  U8 *mem,*heap_val=ConfigGlobalExport("SYS_HEAP_INIT_VAL"),
      *var_val=ConfigGlobalExport("SYS_VAR_INIT_VAL");
  if (&sys_heap_dbg==ConfigGlobalExport("SYS_HEAP_DBG_FLAG") &&
      &sys_staff_mode_flag==ConfigGlobalExport("SYS_STAFF_MODE_FLAG"))
    checks|=1;
  if (&sys_heap_init_flag==ConfigGlobalExport("SYS_HEAP_INIT_FLAG") &&
      &sys_heap_init_val==heap_val)
    checks|=2;
  if (&sys_mem_init_flag==ConfigGlobalExport("SYS_MEM_INIT_FLAG") &&
      &sys_mem_init_val==ConfigGlobalExport("SYS_MEM_INIT_VAL"))
    checks|=4;
  if (&sys_var_init_flag==ConfigGlobalExport("SYS_VAR_INIT_FLAG") &&
      &sys_var_init_val==var_val)
    checks|=8;
  if (!heap_val || !var_val)
    return;

  CLI
  heap_save=sys_heap_init_val;
  var_save=sys_var_init_val;
  heap_flag_save=sys_heap_init_flag;
  sys_heap_init_val=0xA5;
  *var_val=0xE7;
  if (*heap_val==0xA5 && sys_var_init_val==0xE7)
    checks|=16;
  sys_heap_init_flag=1;
  mem=MAlloc(13);
  sys_heap_init_flag=heap_flag_save;
  *heap_val=heap_save;
  sys_var_init_val=var_save;
  if (sys_heap_init_val==heap_save && *var_val==var_save)
    checks|=32;
  SetRFlags(flags);
  if (mem && mem[0]==0xA5 && mem[12]==0xA5)
    checks|=64;
  Free(mem);
  "Config globals %X DONE\n",checks;
}

ConfigGlobalsProbe;
