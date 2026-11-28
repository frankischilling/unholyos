// Check the source maps loaded by MakeHome in the boot namespace.
U8 *native_map_cpc;

U0 NativeMapProbe(Bool reference=FALSE)
{
  CHashTable *table=Fs->hash_table;
  U8 *kpc,*kname,*cname,*wrapper;
  I64 checks=0;
  if (reference) {
    kpc=&TaskValidate;
    native_map_cpc=&Cmp;
  } else {
    kpc=HashVal(HashFind("__unholyos_sysv.MSize",table,HTT_EXPORT_SYS_SYM));
    native_map_cpc=HashVal(HashFind("__unholyos_sysv.ExePutS",table,HTT_EXPORT_SYS_SYM));
  }
  if (FileFind("::/Kernel/Kernel.MAP.Z") && FileFind("::/Compiler/Compiler.MAP.Z"))
    checks|=1;
  kname=SrcFileName(kpc,64);
  if (kname && FileFind(kname,,FUF_Z_OR_NOT_Z) && SrcLineNum(kpc,64)>0) {
    if (reference && !StrCmp(kname+2,"/Kernel/KTask.HC.Z") ||
        !reference && !StrCmp(kname+2,"/Kernel/Mem/MAllocFree.cpp"))
      checks|=2;
  }
  cname=SrcFileName(native_map_cpc,64);
  if (cname && FileFind(cname,,FUF_Z_OR_NOT_Z) && SrcLineNum(native_map_cpc,64)>0) {
    if (reference && !StrCmp(cname+2,"/Compiler/CMain.HC.Z") ||
        !reference && !StrCmp(cname+2,"/Compiler/CMain.cpp"))
      checks|=4;
  }
  wrapper=SrcFileName(&Cmp,64);
  if (wrapper && FileFind(wrapper,,FUF_Z_OR_NOT_Z)) {
    if (reference && !StrCmp(wrapper+2,"/Compiler/CMain.HC.Z") ||
        !reference && !StrCmp(wrapper+2,"/Kernel/KernelA.inc"))
      checks|=8;
  }
  Free(wrapper);
  Free(cname);
  Free(kname);
  "Native boot maps %X\n",checks;
}

U0 NativeMapOpen()
{
  "Native source editor %d\n",Ed("AD:native_map_cpc,64");
}
