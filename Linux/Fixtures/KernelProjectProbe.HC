#include "KernelProjectCfg"

Bool KernelProjectReport(U8 *name,U8 *path,Bool raw=FALSE)
{
  I64 size,blocks;
  U8 *bytes;
  CFile *file;
  if (raw) {
    file=FOpen(path,"r");
    if (!file)
      return FALSE;
    size=FSize(file);
    blocks=(size+BLK_SIZE-1)>>BLK_SIZE_BITS;
    bytes=MAlloc(blocks<<BLK_SIZE_BITS);
    if (!FBlkRead(file,bytes,0,blocks)) {
      Free(bytes);
      bytes=NULL;
    }
    FClose(file);
  } else
    bytes=FileRead(path,&size);
  if (!bytes)
    return FALSE;
  // Keep the buffer alive until the host saves it from guest RAM.
  "UnholyOS: guest file /%s, address %X, size %X\n",name,bytes,size;
  return TRUE;
}

Bool KernelProjectDVD()
{
  I64 size;
  U8 *kernel;
  U8 mounted=MountFile("T:/Stock.ISO.C");
  if (!mounted || !CopyTree("M:/","B:/Distro")) {
    "Kernel project could not copy the stock DVD\n";
    return FALSE;
  }
  kernel=FileRead("B:/Kernel/Kernel.BIN.Z",&size);
  if (!kernel ||
      !FileWrite("B:/Distro/0000Boot/0000Kernel.BIN.C",kernel,size) ||
      !Copy("B:/Compiler/Compiler.BIN.Z","B:/Distro/Compiler/Compiler.BIN.Z")) {
    "Kernel project could not install the new binaries\n";
    return FALSE;
  }
  Free(kernel);
  return RedSeaISO("B:/Rebuilt.ISO.C","B:/Distro",
                   "B:/Distro/0000Boot/0000Kernel.BIN.C")>0 &&
         KernelProjectReport("Rebuilt.ISO.C","B:/Rebuilt.ISO.C");
}

Bool KernelProjectProbe()
{
  CBlkDev *bd=BlkDevNextFreeSlot('B',BDT_RAM);
  I64 compiler_errors,kernel_errors;
  U8 *input=KERNEL_PROJECT_INPUT;
  if (!bd)
    return FALSE;
  bd->max_blk=98303;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 ||
      !CopyTree("T:/Reference/Compiler","B:/Compiler") ||
      !CopyTree("T:/Reference/Kernel","B:/Kernel")) {
    "Kernel project could not stage sources\n";
    return FALSE;
  }
  Cd("B:/");
  compiler_errors=Cmp("/Compiler/Compiler","Compiler",,'B');
  "Kernel project compiler errors %d\n",compiler_errors;
  if (compiler_errors)
    return FALSE;
  // Enter the optical drive, cache and options in the original configuration UI.
  while (*input)
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,*input++,0,0);
  kernel_errors=Cmp("/Kernel/Kernel","Kernel",,'B');
  "Kernel project kernel errors %d\n",kernel_errors;
  return !kernel_errors &&
         KernelProjectReport("Kernel.BIN.C","B:/Kernel/Kernel.BIN.Z") &&
         KernelProjectReport("Compiler.BIN.Z","B:/Compiler/Compiler.BIN.Z",TRUE) &&
         KernelProjectDVD;
}

"Kernel project result %d\n",KernelProjectProbe;
"Kernel project finished\n";
Cd("T:/Home");
