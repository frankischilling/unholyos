#include "T:/RawPaths.HC"

U8 *raw_dvd,*raw_compiler,*raw_linker;
I64 raw_dvd_size,raw_compiler_size,raw_linker_size;

Bool RawBytesMatch(U8 *left,U8 *right)
{
  I64 n=0,m=0;
  U8 *a=FileRead(left,&n),*b=FileRead(right,&m);
  Bool okay=a && b && n==m && !MemCmp(a,b,n);
  Free(a); Free(b);
  return okay;
}

Bool RawCompilerLink()
{
  CBlkDev *bd;
  CHashExport *entry;
  I64 (*link_files)(U8 **paths,I64 count,U8 *bindings,U8 *output,CHeapCtrl *heap);
  I64 status,first;
  U8 *tools[3],*paths[RAW_OBJECT_COUNT];
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=131071;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return FALSE;
  }
  if (!Load("T:/Compiler/Native/NativeLink.BIN",LDF_SILENT)) return FALSE;
  entry=HashFind("NativeLinkFiles",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry) return FALSE;
  first=entry->val;
  link_files=first;
  tools[0]="T:/NativeLinkCpp.o";
  tools[1]="T:/NativeLinkFile.o";
  tools[2]="T:/NativeLinkAsm.o";
  if (link_files(tools,3,"T:/NativeLink.bindings","B:/RawLinker.BIN",Fs->data_heap) ||
      !Load("B:/RawLinker.BIN",LDF_SILENT)) return FALSE;
  entry=HashFind("NativeLinkFiles",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry || entry->val==first) return FALSE;
  link_files=entry->val;
  RawPaths(paths);
  status=link_files(paths,RAW_OBJECT_COUNT,"T:/Compiler.bindings","B:/RawCompiler.BIN",Fs->data_heap);
  "Raw object link %d status %d\n",RAW_OBJECT_COUNT,status;
  return !status && RawBytesMatch("B:/RawCompiler.BIN","T:/RawExpected.BIN");
}

Bool RawCompilerDVD()
{
  if (!CopyTree("T:/","B:/RawTree") ||
      !Copy("B:/RawCompiler.BIN","B:/RawTree/Compiler/Compiler.BIN") ||
      !Copy("B:/RawLinker.BIN","B:/RawTree/Compiler/Native/NativeLink.BIN") ||
      !Copy("B:/RawPacker.BIN","B:/RawTree/Compiler/Native/NativeKernelImage.BIN") ||
      !Copy("B:/RawKernel.BIN.C","B:/RawTree/0000Boot/0000Kernel.BIN.C")) return FALSE;
  if (RedSeaISO("B:/RawBuild.ISO.C","B:/RawTree",
                "B:/RawTree/0000Boot/0000Kernel.BIN.C")<=0) return FALSE;
  raw_dvd=FileRead("B:/RawBuild.ISO.C",&raw_dvd_size);
  raw_compiler=FileRead("B:/RawCompiler.BIN",&raw_compiler_size);
  raw_linker=FileRead("B:/RawLinker.BIN",&raw_linker_size);
  return raw_dvd && raw_compiler && raw_linker;
}
