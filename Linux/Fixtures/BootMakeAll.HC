// Call both MakeAll entries from Terry A. Davis's DVD and HD installers.
// The test guests supply a writable RedSea RAM disk at B.
Bool BootImageIs(U8 *name,U8 marker)
{
  I64 size;
  U8 *data=FileRead(name,&size);
  CBinFile *bfh=data;
  Bool ok=data && size>sizeof(CBinFile) && data[sizeof(CBinFile)]==marker;
  if (ok && !marker)
    ok=size==48 && bfh->patch_table_offset==sizeof(CBinFile) && bfh->file_size==size;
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
      fn=HashFind("MakeAll",Fs->hash_table,HTT_FUN,n);
      if (fn) {
        build=HashVal(fn);
        if (n==2) Del("Kernel/Kernel.PRJ.Z",,,FALSE);
        (*build)();
        if (BootImageIs("Compiler/Compiler.BIN.Z",(n-1)*0x63) &&
            BootImageIs("Kernel/Kernel.BIN.Z",0))
          mask|=4<<(n-1);
        FileWrite("Compiler/Compiler.PRJ.Z",c,StrLen(c));
        FileWrite("Kernel/Kernel.PRJ.Z",k,StrLen(k));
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
