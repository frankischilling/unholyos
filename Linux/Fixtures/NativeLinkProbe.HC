Bool LinkBytesMatch(U8 *left,U8 *right)
{
  I64 n1=0,n2=0;
  U8 *a=FileRead(left,&n1),*b=FileRead(right,&n2);
  Bool okay=a && b && n1==n2 && !MemCmp(a,b,n1);
  Free(a); Free(b);
  return okay;
}

U0 NativeLinkProbe()
{
  I64 checks=0,n=0,bs=0,sz=0,err=-1,first,second;
  U8 *obj=NULL,*bindings=NULL,*image=NULL,*readback=NULL;
  CBlkDev *bd;
  CHashExport *entry;
  I64 (*link_file)(U8 *obj,U8 *bindings,U8 *output,CHeapCtrl *heap);
  U8 *(*link_image)(U8 *obj,I64 n,U8 *bindings,I64 bs,I64 *sz,I64 *err,CHeapCtrl *heap);
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=65535;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1)
      goto done;
  }
  if (!Load("T:/NativeLink.BIN",LDF_SILENT))
    goto done;
  entry=HashFind("NativeLinkFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry)
    goto done;
  first=entry->val;
  link_file=first;
  if (link_file("T:/NativeLink.o","T:/NativeLink.bindings","B:/NativeLink.BIN",Fs->data_heap) ||
      !LinkBytesMatch("B:/NativeLink.BIN","T:/NativeLink.BIN"))
    goto done;
  checks|=1;
  if (!Load("B:/NativeLink.BIN",LDF_SILENT))
    goto done;
  entry=HashFind("NativeLinkFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry || entry->val==first)
    goto done;
  second=entry->val;
  link_file=second;
  checks|=2;
  if (link_file("T:/HostModuleProbe.o","T:/HostModuleProbe.bindings","B:/HostModuleProbe.BIN",Fs->data_heap) ||
      !LinkBytesMatch("B:/HostModuleProbe.BIN","T:/HostModuleProbe.BIN"))
    goto done;
  checks|=4;
  if (!Load("B:/HostModuleProbe.BIN",LDF_SILENT))
    goto done;
  entry=HashFind("HostModuleResult",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry || *entry->val(U64 *)!=0x1FF)
    goto done;
  checks|=8;
  if (link_file("T:/Compiler.o","T:/Compiler.bindings","B:/Compiler.BIN",Fs->data_heap) ||
      !LinkBytesMatch("B:/Compiler.BIN","T:/Compiler/Compiler.BIN"))
    goto done;
  checks|=16;
  obj=FileRead("T:/HostModuleProbe.o",&n);
  bindings=FileRead("T:/HostModuleProbe.bindings",&bs);
  entry=HashFind("NativeLink",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!obj || !bindings || !entry)
    goto done;
  link_image=entry->val;
  image=link_image(obj,1,bindings,bs,&sz,&err,Fs->data_heap);
  if (!image && err==1 && !sz)
    checks|=32;
  Free(image);
  obj[0]=0;
  FileWrite("B:/Bad.o",obj,n);
  if (link_file("B:/Bad.o","T:/HostModuleProbe.bindings","B:/HostModuleProbe.BIN",Fs->data_heap)==1 &&
      LinkBytesMatch("B:/HostModuleProbe.BIN","T:/HostModuleProbe.BIN"))
    checks|=64;
  readback=FileRead("B:/Compiler.BIN",&sz);
  if (readback && sz>sizeof(CBinFile) && readback(CBinFile *)->bin_signature==BIN_SIGNATURE_VAL)
    checks|=128;
done:
  Free(obj); Free(bindings); Free(readback);
  "Native link %X DONE\n",checks;
}

NativeLinkProbe;

U8 *native_dvd,*native_compiler,*native_linker;
I64 native_dvd_size,native_compiler_size,native_linker_size;

Bool NativeLinkBuildDVD()
{
  if (!CopyTree("T:/","B:/NativeTree") ||
      !Copy("B:/Compiler.BIN","B:/NativeTree/Compiler/Compiler.BIN") ||
      !Copy("B:/NativeLink.BIN","B:/NativeTree/NativeLink.BIN") ||
      !Copy("B:/NativeLink.BIN","B:/NativeTree/Compiler/Native/NativeLink.BIN"))
    return FALSE;
  if (RedSeaISO("B:/NativeBuild.ISO.C","B:/NativeTree",
                 "B:/NativeTree/0000Boot/0000Kernel.BIN.C")<=0)
    return FALSE;
  native_dvd=FileRead("B:/NativeBuild.ISO.C",&native_dvd_size);
  native_compiler=FileRead("B:/Compiler.BIN",&native_compiler_size);
  native_linker=FileRead("B:/NativeLink.BIN",&native_linker_size);
  return native_dvd && native_compiler && native_linker;
}
