U8 *native_map_cpc;

Bool NativeMapFile(U8 *pc,U8 *path)
{
  U8 *name=SrcFileName(pc,64);
  Bool found=name && !StrCmp(name+2,path) && FileFind(name,,FUF_Z_OR_NOT_Z);
  Free(name);
  return found;
}

U0 NativeMapProbe()
{
  CHashTable *table=Fs->hash_table;
  U8 *kpc=HashVal(HashFind("__unholyos_sysv.MSize",table,HTT_EXPORT_SYS_SYM));
  I64 checks=0;
  native_map_cpc=HashVal(HashFind("__unholyos_sysv.ExePutS",table,HTT_EXPORT_SYS_SYM));
  if (FileFind("::/Kernel/Kernel.MAP.Z") && FileFind("::/Compiler/Compiler.MAP.Z") &&
      FileFind("::/Kernel/KernelA.UHPP"))
    checks|=1;
  if (NativeMapFile(kpc,"/Kernel/Mem/MAllocFree.UCPP") && SrcLineNum(kpc,64)>0)
    checks|=2;
  if (NativeMapFile(native_map_cpc,"/Compiler/CMain.UCPP") && SrcLineNum(native_map_cpc,64)>0)
    checks|=4;
  if (NativeMapFile(&Cmp,"/Kernel/KernelA.inc"))
    checks|=8;
  "Native boot maps %X\n",checks;
}

U0 NativeMapOpen()
{
  "Native source editor %d\n",Ed("AD:native_map_cpc,64");
}
