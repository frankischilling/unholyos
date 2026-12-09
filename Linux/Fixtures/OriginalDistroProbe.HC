Bool DistroReport(U8 *name,U8 *path,Bool raw=FALSE)
{
  U8 *bytes;
  I64 size,blocks;
  CFile *f;
  if (raw) {
    f=FOpen(path,"r");
    if (!f) return FALSE;
    size=FSize(f);
    blocks=(size+BLK_SIZE-1)/BLK_SIZE;
    bytes=MAlloc(blocks*BLK_SIZE);
    if (bytes && !FBlkRead(f,bytes,0,blocks)) {
      Free(bytes);
      bytes=NULL;
    }
    FClose(f);
  } else
    bytes=FileRead(path,&size);
  if (!bytes || size<=0) {
    Free(bytes);
    return FALSE;
  }
  // The test driver reads these buffers before the VM exits.
  "%s %X %X\n",name,bytes,size;
  return TRUE;
}

Bool OriginalDistro(U8 *source,U8 *script)
{
  CBlkDev *bd=BlkDevNextFreeSlot('B',BDT_RAM);
  if (!bd) return FALSE;
  bd->max_blk=196607;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !CopyTree(source,"B:/") ||
      !Cd("B:/Home"))
    return FALSE;
  if (script) {
    if (!FileWrite("B:/Misc/DoDistro.HC.Z",script,StrLen(script)))
      return FALSE;
  } else if (Copy("T:/Misc/DoDistro.HC.Z","B:/Misc/DoDistro.HC.Z")!=1)
    return FALSE;
  if (Del("B:/0000Boot/0000Kernel.BIN.C")!=1 ||
      Del("B:/Compiler/Compiler.BIN.Z")!=1 ||
      !FileWrite("B:/Kernel.BIN.C","old disk kernel",15) ||
      !DirMk("B:/Distro") || !FileWrite("B:/Distro/Obsolete.TXT","old",3) ||
      !FileWrite("B:/Tmp/MyDistro.ISO.C","old",3))
    return FALSE;
  "Distro workspace ready\n";
  ExeFile2("B:/Misc/DoDistro.HC");
  return FileFind("B:/Kernel.BIN.C") && !FileFind("B:/Distro/Kernel.BIN.C") &&
         !FileFind("B:/Distro/Obsolete.TXT") &&
         DistroReport("DSTSCRIPT","B:/Misc/DoDistro.HC") &&
         DistroReport("DSTKERNEL","B:/0000Boot/0000Kernel.BIN.C") &&
         DistroReport("DSTCOMP","B:/Compiler/Compiler.BIN.Z",TRUE) &&
         DistroReport("DSTIMAGE","B:/Tmp/MyDistro.ISO.C");
}

U0 OriginalDistroRun(U8 *source,U8 *script=NULL)
{
  "Distro outcome %d DONE\n",OriginalDistro(source,script);
}
