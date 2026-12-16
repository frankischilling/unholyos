// Sup1Utils/SortHeaders.HC writes every file it opens. Sort only the RAM copies.
Bool HeaderSortCopy(U8 *path)
{
  U8 *from=MStrPrint("T:%s",path),*to=MStrPrint("B:%s",path),*data;
  I64 size=0;
  Bool okay;
  if (!FileFind(from)) {
    Free(to);
    Free(from);
    return FALSE;
  }
  data=FileRead(from,&size);
  okay=data && size>0 && FileWrite(to,data,size);
  Free(data);
  Free(to);
  Free(from);
  return okay;
}

U8 *sorted_headers[6];

U0 HeaderSortProbe()
{
  U8 *paths[6];
  I64 i,len;
  paths[0]="/Kernel/KernelB.HH.Z";
  paths[1]="/Kernel/KernelC.HH.Z";
  paths[2]="/Kernel/KExts.HC.Z";
  paths[3]="/Compiler/CExts.HC.Z";
  paths[4]="/Compiler/CompilerB.HH.Z";
  paths[5]="/Adam/AExts.HC.Z";
  if (!Drv('B')) return;
  DirMk("/Kernel");
  DirMk("/Compiler");
  DirMk("/Adam");
  for (i=0;i<6;i++)
    if (!HeaderSortCopy(paths[i])) return;
  SortHeaders;
  for (i=0;i<6;i++) {
    sorted_headers[i]=FileRead(paths[i],&len);
    if (!sorted_headers[i]) return;
    "SORT %d %X %X %X\n",i,sorted_headers[i],len,Fs;
  }
  "SORT DONE\n";
}

HeaderSortProbe;
