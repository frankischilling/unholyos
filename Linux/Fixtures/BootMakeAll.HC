// Call both MakeAll entries from Terry A. Davis's DVD and HD installers.
// The test guests supply a writable RedSea RAM disk at B.
Bool BootImageIs(U8 *name,U8 marker)
{
  I64 size;
  U8 *data=FileRead(name,&size);
  Bool ok=data && size>sizeof(CBinFile) && data[sizeof(CBinFile)]==marker;
  Free(data);
  return ok;
}

U0 BootMakeAll()
{
  U8 *tmp,*dir=DirCur,*c="asm { DU8 0x63; }\n",*k="asm { DU8 0x6B; }\n";
  I64 n,mask=0;
  CHashFun *fn;
  U0 (*build)();
  if (Let2Drv('B',FALSE) && Let2BlkDevType('B')==BDT_RAM && Cd("B:/")) {
    DirMk("Compiler");
    DirMk("Kernel");
    for (n=1;n<=2;n++) {
      FileWrite("Compiler/Compiler.PRJ.Z",c,StrLen(c));
      FileWrite("Kernel/Kernel.PRJ.Z",k,StrLen(k));
      fn=HashFind("MakeAll",Fs->hash_table,HTT_FUN,n);
      if (fn) {
        build=HashVal(fn);
        (*build)();
        if (BootImageIs("Compiler/Compiler.BIN.Z",0x63+(n-1)*8) &&
            BootImageIs("Kernel/Kernel.BIN.Z",0x6B-(n-1)*8))
          mask|=1<<(n-1);
      }
      tmp=c;
      c=k;
      k=tmp;
    }
    Cd(dir);
  }
  Free(dir);
  "Boot builds %X DONE\n",mask;
}
BootMakeAll;
