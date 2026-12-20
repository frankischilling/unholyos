#include "T:/KCfg.HC"

Bool NativeKernelConfigProbe()
{
  CHashExport *entry=HashFind("NativeKernelConfigFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*configure)(U8 *elf,U8 *output,CKCfg *c,CHeapCtrl *heap);
  U8 *keys="TB\n0x10000\nTs0x170\n0\n0\nHomeDir\n/Account\n"
           "MemInit\n0\nHeapInit\n165\nVarInit\n90\nNoMP\nDontProbe\n\n";
  CKCfg *c;
  I64 result;
  if (!entry || sizeof(CKCfg)!=56) return FALSE;
  configure=entry->val;
  while (*keys)
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,*keys++,0,0);
  c=KCfgNew;
  result=configure("T:/Kernel.elf","B:/Configured.BIN.C",c,Fs->data_heap);
  if (!result)
    result=configure("T:/0000Boot/0000Kernel.BIN.C","B:/PackedKernel.BIN.C",c,Fs->data_heap);
  "Config result %d\n",result;
  c->opts[CFG_DBG_DISTRO]=TRUE;
  if (configure("T:/Kernel.elf","B:/PackedKernel.BIN.C",c,Fs->data_heap)!=10)
    result=-1;
  KCfgDel(c);
  return !result && KernelBytesMatch("B:/PackedKernel.BIN.C","B:/Configured.BIN.C") &&
      !KernelBytesMatch("B:/PackedKernel.BIN.C","T:/ExpectedKernel.BIN.C") &&
      NativeKernelBuildDVD;
}

"Configured DVD %d DONE\n",NativeKernelConfigProbe;
