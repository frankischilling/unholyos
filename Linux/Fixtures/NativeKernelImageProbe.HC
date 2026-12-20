U8 *kernel_dvd,*kernel_image,*kernel_compiler,*kernel_linker,*kernel_packer;
I64 kernel_dvd_size,kernel_image_size,kernel_compiler_size,kernel_linker_size,kernel_packer_size;

Bool KernelBytesMatch(U8 *left,U8 *right)
{
  I64 n1=0,n2=0;
  U8 *a=FileRead(left,&n1),*b=FileRead(right,&n2);
  Bool okay=a && b && n1==n2 && !MemCmp(a,b,n1);
  Free(a); Free(b);
  return okay;
}

U0 NativeKernelImageProbe(U8 *module="T:/NativeKernelImage.BIN",U8 *label="Native kernel image")
{
  I64 checks=0,n=0,sz=0,err=-1,previous=0;
  U8 *obj=NULL,*image=NULL;
  CHashExport *entry;
  I64 (*pack_file)(U8 *elf,U8 *output,CHeapCtrl *heap);
  U8 *(*pack_image)(U8 *elf,I64 n,I64 *sz,I64 *err,CHeapCtrl *heap);
  entry=HashFind("NativeKernelImageFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (entry) previous=entry->val;
  if (!Load(module,LDF_SILENT))
    goto done;
  entry=HashFind("NativeKernelImageFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry || entry->val==previous) goto done;
  pack_file=entry->val;
  if (pack_file("T:/Kernel.elf","B:/PackedKernel.BIN.C",Fs->data_heap) ||
      !KernelBytesMatch("B:/PackedKernel.BIN.C","T:/ExpectedKernel.BIN.C"))
    goto done;
  checks|=1;
  obj=FileRead("T:/Kernel.elf",&n);
  entry=HashFind("NativeKernelImage",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!obj || !entry) goto done;
  pack_image=entry->val;
  image=pack_image(obj,1,&sz,&err,Fs->data_heap);
  if (!image && err==1 && !sz) checks|=2;
  Free(image);
  obj[16]=1; // An ET_REL object is not a fixed kernel image.
  image=pack_image(obj,n,&sz,&err,Fs->data_heap);
  if (!image && err==1 && !sz) checks|=4;
  Free(image);
  obj[16]=2;
  obj[40](I64)=n; // Section table at end of file.
  image=pack_image(obj,n,&sz,&err,Fs->data_heap);
  if (!image && err==1 && !sz) checks|=8;
  Free(image);
  if (FileWrite("B:/BadKernel.elf",obj,n) &&
      pack_file("B:/BadKernel.elf","B:/PackedKernel.BIN.C",Fs->data_heap)==1 &&
      KernelBytesMatch("B:/PackedKernel.BIN.C","T:/ExpectedKernel.BIN.C"))
    checks|=16;
done:
  Free(obj);
  "%s %X DONE\n",label,checks;
}

NativeKernelImageProbe;

// Run the original one-object conversion using the separately linked tool.
Bool NativeKernelLinkModules()
{
  CHashExport *entry=HashFind("NativeLinkFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*link_file)(U8 *obj,U8 *bindings,U8 *output,CHeapCtrl *heap);
  if (!entry) return FALSE;
  link_file=entry->val;
  return !link_file("T:/Compiler.o","T:/Compiler.bindings","B:/Compiler.BIN",Fs->data_heap) &&
      KernelBytesMatch("B:/Compiler.BIN","T:/Compiler/Compiler.BIN") &&
      !link_file("T:/NativeLink.o","T:/NativeLink.bindings","B:/NativeLink.BIN",Fs->data_heap) &&
      KernelBytesMatch("B:/NativeLink.BIN","T:/NativeLink.BIN") &&
      !link_file("T:/NativeKernelImage.o","T:/NativeKernelImage.bindings","B:/SinglePacker.BIN",Fs->data_heap) &&
      KernelBytesMatch("B:/SinglePacker.BIN","T:/NativeKernelImage.BIN");
}

Bool NativeKernelRebuildPacker()
{
  CHashExport *entry=HashFind("NativeLinkFiles",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*link_files)(U8 **paths,I64 count,U8 *bindings,U8 *output,CHeapCtrl *heap);
  U8 *paths[3];
  if (!entry) return FALSE;
  link_files=entry->val;
  paths[0]="T:/KernelImageCpp.o";
  paths[1]="T:/KernelImageFile.o";
  paths[2]="T:/KernelImageAsm.o";
  return !link_files(paths,3,"T:/NativeKernelImage.bindings","B:/RebuiltPacker.BIN",Fs->data_heap);
}

Bool NativeKernelBuildDVD(Bool nested=FALSE)
{
  if (!CopyTree("T:/","B:/KernelTree") ||
      !Copy("B:/Compiler.BIN","B:/KernelTree/Compiler/Compiler.BIN") ||
      !Copy("B:/NativeLink.BIN","B:/KernelTree/NativeLink.BIN") ||
      !Copy("B:/MultiLink.BIN","B:/KernelTree/Compiler/Native/NativeLink.BIN") ||
      !Copy("B:/RebuiltPacker.BIN","B:/KernelTree/Compiler/Native/NativeKernelImage.BIN") ||
      !Copy("B:/PackedKernel.BIN.C","B:/KernelTree/0000Boot/0000Kernel.BIN.C"))
    return FALSE;
  if (nested && (!DirMk("B:/Nested") ||
      !Copy("T:/TOSCfg.HC","B:/Nested/TOSCfg.HC") ||
      RedSeaISO("B:/KernelTree/Probe.ISO.C","B:/Nested")<=0))
    return FALSE;
  if (RedSeaISO("B:/KernelBuild.ISO.C","B:/KernelTree",
                 "B:/KernelTree/0000Boot/0000Kernel.BIN.C")<=0)
    return FALSE;
  kernel_dvd=FileRead("B:/KernelBuild.ISO.C",&kernel_dvd_size);
  kernel_image=FileRead("B:/PackedKernel.BIN.C",&kernel_image_size);
  kernel_compiler=FileRead("B:/Compiler.BIN",&kernel_compiler_size);
  kernel_linker=FileRead("B:/MultiLink.BIN",&kernel_linker_size);
  kernel_packer=FileRead("B:/RebuiltPacker.BIN",&kernel_packer_size);
  return kernel_dvd && kernel_image && kernel_compiler && kernel_linker && kernel_packer;
}
