// Test DbgDistroFilePrep with a high RAM drive. Only the first boot has T.
public extern I8i Option(I64i num,I8i val);
Option(0,0);
#include "/Kernel/KernelA.HH"
#include "/Compiler/CompilerA.HH"
#include "/Kernel/KernelB.HH"
#include "/Kernel/KernelC.HH"
#include "/Compiler/CompilerB.HH"

extern Bool Copy(U8 *src,U8 *dst);
extern I64 CopyTree(U8 *src,U8 *dst,Bool no_mask=TRUE);
extern U0 BootRAM(U8 *filename);

U0 DebugDistroBoot()
{
  CBlkDev *bd=Let2BlkDev('A');
  if (bd->type!=BDT_RAM || bd->RAM_dsk!=0x4000000 || bd->max_blk!=4095)
    throw('RAM');
  Fmt('A',FALSE,FALSE,FSt_REDSEA);
  if (!CopyTree("T:/Compiler","A:/Compiler") ||
      !CopyTree("T:/Kernel","A:/Kernel") ||
      !Copy("T:/Sup1Distro/DbgStartOS.HC.Z","A:/StartOS.HC.Z") ||
      !CopyTree("T:/Adam","A:/Adam") ||
      !Copy("T:/Sup1Distro/DbgMakeAdam.HC.Z","A:/Adam/MakeAdam.HC.Z") ||
      !Copy("T:/Sup1Distro/DbgMount.HC.Z","A:/Adam/DbgMount.HC.Z"))
    throw('Copy');
  BootRAM("T:/Debug.BIN.C");
  throw('BootRAM');
}

DebugDistroBoot;
