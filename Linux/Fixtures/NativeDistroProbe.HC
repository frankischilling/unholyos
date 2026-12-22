// KMain.HC embeds the expanded BINFILE immediately before the patch table.
Bool NativeDistroDVD(U8 *keys)
{
  U8 *boot="B:/KernelTree/0000Boot/0000Kernel.BIN.C";
  CHashExport *entry=HashFind("NativeKernelConfigFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*configure)(U8 *elf,U8 *output,CKCfg *c,CHeapCtrl *heap);
  CBinFile *bfh=FileRead("T:/ExpectedKernel.BIN.C");
  CKCfg *c;
  U8 *input,*p,*options;
  Bool ok;
  if (!bfh || !entry || !*keys) {
    Free(bfh);
    return FALSE;
  }
  configure=entry->val;
  // Replace the final blank option with the interactive DbgDistro prompts.
  input=StrNew(keys);
  input[StrLen(input)-1]=0;
  p=options=MStrPrint("%sDbgDistro\nB:/Distro.BIN.Z\n0x%X\n\n",input,
                      0x7C00+bfh->patch_table_offset+16);
  Free(input);
  Free(bfh);
  while (*p)
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,*p++,0,0);
  Free(options);
  c=KCfgNew;
  ok=c->dbg_distro_file && c->dbg_distro_start &&
     FileWrite(c->dbg_distro_file,"TOSdebug!",9) &&
     !configure("T:/Kernel.elf","B:/DistroKernel.BIN.C",c,Fs->data_heap) &&
     !configure("T:/0000Boot/0000Kernel.BIN.C",boot,c,Fs->data_heap) &&
     KernelBytesMatch("B:/DistroKernel.BIN.C",boot);
  KCfgDel(c);
  if (!ok || RedSeaISO("B:/Distro.ISO.C","B:/KernelTree",boot)<=0)
    return FALSE;
  Free(kernel_dvd);
  kernel_dvd=FileRead("B:/Distro.ISO.C",&kernel_dvd_size);
  return kernel_dvd!=NULL;
}
