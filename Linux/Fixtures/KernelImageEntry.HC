I64 KernelImageEntry(U8 *name)
{
  // Look up the original entry even after StartOS has removed the export.
  CBinFile *header=mem_boot_base-sizeof(CBinFile);
  U8 *p=sys_boot_patch_table_base,*end=header(U8 *)+header->file_size,*str;
  I64 kind,offset;
  if (!HashFind("__unholyos_sysv.MSize",Fs->hash_table,HTT_EXPORT_SYS_SYM))
    return 0;
  while (end-p>=6 && (kind=*p++)) {
    if (kind!=IET_REL32_EXPORT && kind!=IET_IMM32_EXPORT)
      break;
    offset=*p(U32 *)++;
    str=p;
    while (p<end && *p)
      p++;
    if (p==end)
      break;
    p++;
    if (!StrCmp(str,name)) {
      if (kind==IET_REL32_EXPORT)
        offset+=mem_boot_base;
      return offset;
    }
  }
  throw('NoEntry');
  return 0;
}
