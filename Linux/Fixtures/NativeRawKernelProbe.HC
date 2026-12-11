#include "T:/RawKernelPaths.HC"

U8 *raw_kernel,*raw_packer,*raw_kernel_elf;
I64 raw_kernel_size,raw_packer_size,raw_kernel_elf_size;

Bool RawKernelLink()
{
  CHashExport *entry;
  I64 (*link_kernel)(U8 **paths,I64 count,U64 stamp,U8 *output,CHeapCtrl *heap);
  I64 (*link_files)(U8 **paths,I64 count,U8 *bindings,U8 *output,CHeapCtrl *heap);
  I64 (*pack_file)(U8 *elf,U8 *output,CHeapCtrl *heap);
  I64 status,first;
  U8 *paths[RAW_KERNEL_COUNT],*tools[3],*original;
  entry=HashFind("NativeKernelLinkFiles",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry) return FALSE;
  link_kernel=entry->val;
  RawKernelPaths(paths);
  status=link_kernel(paths,RAW_KERNEL_COUNT,RAW_KERNEL_STAMP,"B:/RawKernel.elf",Fs->data_heap);
  "Raw kernel objects %d status %d\n",RAW_KERNEL_COUNT,status;
  if (status || !RawBytesMatch("B:/RawKernel.elf","T:/RawKernelExpected.elf"))
    return FALSE;
  original=paths[1];
  paths[1]=paths[0];
  status=link_kernel(paths,RAW_KERNEL_COUNT,RAW_KERNEL_STAMP,"B:/RawKernel.elf",Fs->data_heap);
  paths[1]=original;
  if (!status || !RawBytesMatch("B:/RawKernel.elf","T:/RawKernelExpected.elf"))
    return FALSE;
  if (!Load("T:/Compiler/Native/NativeKernelImage.BIN",LDF_SILENT)) return FALSE;
  entry=HashFind("NativeKernelImageFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry) return FALSE;
  first=entry->val;
  entry=HashFind("NativeLinkFiles",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry) return FALSE;
  link_files=entry->val;
  tools[0]="T:/RawKernelImageCpp.o";
  tools[1]="T:/RawKernelImageFile.o";
  tools[2]="T:/RawKernelImageAsm.o";
  if (link_files(tools,3,"T:/NativeKernelImage.bindings","B:/RawPacker.BIN",Fs->data_heap) ||
      !Load("B:/RawPacker.BIN",LDF_SILENT)) return FALSE;
  entry=HashFind("NativeKernelImageFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry || entry->val==first) return FALSE;
  pack_file=entry->val;
  status=pack_file("B:/RawKernel.elf","B:/RawKernel.BIN.C",Fs->data_heap);
  "Raw kernel pack status %d\n",status;
  if (status || !RawBytesMatch("B:/RawKernel.BIN.C","T:/RawKernelExpected.BIN.C"))
    return FALSE;
  raw_kernel=FileRead("B:/RawKernel.BIN.C",&raw_kernel_size);
  raw_packer=FileRead("B:/RawPacker.BIN",&raw_packer_size);
  raw_kernel_elf=FileRead("B:/RawKernel.elf",&raw_kernel_elf_size);
  return raw_kernel && raw_packer && raw_kernel_elf;
}
