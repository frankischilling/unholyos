// Link actual separate native C++ and NASM inputs in the guest.
U0 NativeLinkMultiProbe()
{
  I64 checks=0,first,second,n=0;
  U8 *paths[3],*before=NULL,*after=NULL;
  I64 after_size=0;
  CHashExport *entry;
  I64 (*link_files)(U8 **paths,I64 count,U8 *bindings,U8 *output,CHeapCtrl *heap);
  if (!Load("T:/Compiler/Native/NativeLink.BIN",LDF_SILENT))
    goto done;
  entry=HashFind("NativeLinkFiles",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry)
    goto done;
  first=entry->val;
  link_files=first;
  paths[0]="T:/NativeLinkCpp.o";
  paths[1]="T:/NativeLinkFile.o";
  paths[2]="T:/NativeLinkAsm.o";
  if (link_files(paths,3,"T:/NativeLink.bindings","B:/MultiLink.BIN",Fs->data_heap))
    goto done;
  checks|=1;
  if (!Load("B:/MultiLink.BIN",LDF_SILENT))
    goto done;
  entry=HashFind("NativeLinkFiles",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry || entry->val==first)
    goto done;
  second=entry->val;
  link_files=second;
  checks|=2;
  if (link_files(paths,3,"T:/NativeLink.bindings","B:/MultiAgain.BIN",Fs->data_heap) ||
      !LinkBytesMatch("B:/MultiLink.BIN","B:/MultiAgain.BIN"))
    goto done;
  checks|=4;
  paths[0]="T:/HostModuleCpp.o";
  paths[1]="T:/HostModuleAsm.o";
  if (link_files(paths,2,"T:/HostModuleProbe.bindings","B:/MultiHost.BIN",Fs->data_heap))
    goto done;
  checks|=8;
  if (!Load("B:/MultiHost.BIN",LDF_SILENT))
    goto done;
  entry=HashFind("HostModuleResult",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry || *entry->val(U64 *)!=0x1FF)
    goto done;
  checks|=16;
  // Reversing input order also resolves inter-object calls and repeated imports.
  paths[0]="T:/HostModuleAsm.o";
  paths[1]="T:/HostModuleCpp.o";
  if (link_files(paths,2,"T:/HostModuleProbe.bindings","B:/MultiReverse.BIN",Fs->data_heap) ||
      !Load("B:/MultiReverse.BIN",LDF_SILENT))
    goto done;
  entry=HashFind("HostModuleResult",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry || *entry->val(U64 *)!=0x1FF)
    goto done;
  checks|=32;
  // Duplicate definitions and incomplete object lists cannot replace a valid file.
  before=FileRead("B:/MultiHost.BIN",&n);
  if (!before)
    goto done;
  paths[0]="T:/HostModuleCpp.o";
  paths[1]=paths[0];
  if (link_files(paths,2,"T:/HostModuleProbe.bindings","B:/MultiHost.BIN",Fs->data_heap)!=3)
    goto done;
  checks|=64;
  paths[1]="T:/MissingNativeObject.o";
  if (link_files(paths,2,"T:/HostModuleProbe.bindings","B:/MultiHost.BIN",Fs->data_heap)!=8)
    goto done;
  if (link_files(paths,0,"T:/HostModuleProbe.bindings","B:/MultiHost.BIN",Fs->data_heap)!=1)
    goto done;
  if (!link_files(paths,1,"T:/HostModuleProbe.bindings","B:/MultiHost.BIN",Fs->data_heap))
    goto done;
  after=FileRead("B:/MultiHost.BIN",&after_size);
  if (!after || n!=after_size || MemCmp(before,after,n))
    goto done;
  checks|=128;
done:
  Free(before); Free(after);
  "Native multi link %X DONE\n",checks;
}

NativeLinkMultiProbe;

U8 *multi_dvd,*multi_compiler,*multi_linker;
I64 multi_dvd_size,multi_compiler_size,multi_linker_size;

Bool NativeMultiBuildDVD()
{
  if (!CopyTree("T:/","B:/NativeTree") ||
      !Copy("B:/Compiler.BIN","B:/NativeTree/Compiler/Compiler.BIN") ||
      !Copy("B:/NativeLink.BIN","B:/NativeTree/NativeLink.BIN") ||
      !Copy("B:/MultiLink.BIN","B:/NativeTree/Compiler/Native/NativeLink.BIN"))
    return FALSE;
  if (RedSeaISO("B:/NativeBuild.ISO.C","B:/NativeTree",
                "B:/NativeTree/0000Boot/0000Kernel.BIN.C")<=0)
    return FALSE;
  multi_dvd=FileRead("B:/NativeBuild.ISO.C",&multi_dvd_size);
  multi_compiler=FileRead("B:/Compiler.BIN",&multi_compiler_size);
  multi_linker=FileRead("B:/MultiLink.BIN",&multi_linker_size);
  return multi_dvd && multi_compiler && multi_linker;
}
