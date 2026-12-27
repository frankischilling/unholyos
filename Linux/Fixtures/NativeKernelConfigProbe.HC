#include "T:/KCfg.HC"

Bool NativeKernelConfigProbe(U8 *keys)
{
  CHashExport *entry=HashFind("NativeKernelConfigFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*configure)(U8 *elf,U8 *output,CKCfg *c,CHeapCtrl *heap);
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
      !KernelBytesMatch("B:/PackedKernel.BIN.C","T:/ExpectedKernel.BIN.C");
}

"Configured DVD %d DONE\n",NativeKernelConfigProbe(
  "TTs0x170\n0Us0x170\n0Vs0x170\n0"
  "MT:/Probe.ISO.C\nNT:/Probe.ISO.C\nOT:/Probe.ISO.C\nPT:/Probe.ISO.C\n"
  "A\n2048\nB\n0x10000\n\n0\nHomeDir\n/Account\n"
  "MemInit\n0\nHeapInit\n165\nVarInit\n90\nNoMP\nDontProbe\n\n") && NativeKernelBuildDVD(TRUE);

#define INS_REG_MACHINE_NUM 0
#include "T:/TOSCfg.HC"

Bool NativeAccountDVD(U8 *keys)
{
  U8 *boot="B:/KernelTree/0000Boot/0000Kernel.BIN.C";
  if (!NativeKernelConfigProbe(keys) || !Copy("B:/PackedKernel.BIN.C",boot) ||
      RedSeaISO("B:/Account.ISO.C","B:/KernelTree",boot)<=0)
    return FALSE;
  Free(kernel_dvd);
  kernel_dvd=FileRead("B:/Account.ISO.C",&kernel_dvd_size);
  return kernel_dvd!=NULL;
}
