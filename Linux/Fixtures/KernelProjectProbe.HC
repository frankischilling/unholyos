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
  U8 mounted=MountFile("T:/Stock.ISO.C");
  if (!mounted || !CopyTree("M:/","B:/Distro")) {
    "Kernel project could not copy the stock DVD\n";
    return FALSE;
  }
  if (!Copy("B:/0000Boot/0000Kernel.BIN.C",
            "B:/Distro/0000Boot/0000Kernel.BIN.C") ||
      !Copy("B:/Compiler/Compiler.BIN.Z","B:/Distro/Compiler/Compiler.BIN.Z")) {
    "Kernel project could not install the new binaries\n";
    return FALSE;
  }
  return RedSeaISO("B:/Rebuilt.ISO.C","B:/Distro",
                   "B:/Distro/0000Boot/0000Kernel.BIN.C")>0 &&
         KernelProjectReport("Rebuilt.ISO.C","B:/Rebuilt.ISO.C");
}

U0 KernelProjectInput()
{
  U8 *input=KERNEL_PROJECT_INPUT;
  while (*input)
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,*input++,0,0);
}

Bool KernelProjectHD()
{
  U8 *record=CAlloc(BLK_SIZE);
  CDrv *dv=Let2Drv('B');
  Bool okay;
  KernelProjectInput;
  BootHDIns;
  okay=record && BlkRead(dv,record,dv->drv_offset,1) &&
      record[0]==0xEB && record[1]==0x58 &&
      record[2]==0x90 && record[510]==0x55 && record[511]==0xAA &&
      FileFind("B:/Kernel.BIN.C") && !FileFind("B:/Kernel/Kernel.BIN.Z");
  Free(record);
  "Kernel project partition boot record %d\n",okay;
  return okay;
}

Bool KernelProjectProbe()
{
  CBlkDev *bd=BlkDevNextFreeSlot('B',BDT_RAM);
  if (!bd)
    return FALSE;
  bd->max_blk=98303;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 ||
      !CopyTree("T:/Reference/Compiler","B:/Compiler") ||
      !CopyTree("T:/Reference/Kernel","B:/Kernel") || !DirMk("B:/0000Boot")) {
    "Kernel project could not stage sources\n";
    return FALSE;
  }
  KernelProjectInput;
  BootDVDIns('B');
  return !FileFind("B:/Kernel/Kernel.BIN.Z") &&
         KernelProjectReport("Kernel.BIN.C","B:/0000Boot/0000Kernel.BIN.C") &&
         KernelProjectReport("Compiler.BIN.Z","B:/Compiler/Compiler.BIN.Z",TRUE) &&
         KernelProjectDVD && KernelProjectHD;
}

"Kernel project result %d\n",KernelProjectProbe;
"Kernel project finished\n";
Cd("T:/Home");
