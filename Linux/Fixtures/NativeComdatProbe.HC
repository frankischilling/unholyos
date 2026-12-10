Bool ComdatLoadResult(U8 *path,I64 expected)
{
  CHashExport *entry=HashFind("ComdatResult",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 previous=0;
  if (entry) previous=entry->val;
  if (!Load(path,LDF_SILENT)) return FALSE;
  entry=HashFind("ComdatResult",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  return entry && entry->val!=previous && *entry->val(U64 *)==expected;
}

Bool ComdatLinkCase(U8 **paths,U8 *object,U8 *host,I64 expected)
{
  CHashExport *entry=HashFind("NativeLinkFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*link_file)(U8 *obj,U8 *bindings,U8 *output,CHeapCtrl *heap);
  I64 (*link_files)(U8 **paths,I64 count,U8 *bindings,U8 *output,CHeapCtrl *heap);
  if (!entry) return FALSE;
  link_file=entry->val;
  entry=HashFind("NativeLinkFiles",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry) return FALSE;
  link_files=entry->val;
  return ComdatLoadResult(host,expected) &&
      !link_file(object,"T:/NativeComdat.bindings","B:/ComdatJoined.BIN",Fs->data_heap) &&
      LinkBytesMatch("B:/ComdatJoined.BIN",host) &&
      !link_files(paths,4,"T:/NativeComdat.bindings","B:/ComdatRaw.BIN",Fs->data_heap) &&
      ComdatLoadResult("B:/ComdatRaw.BIN",expected) &&
      !link_files(paths,4,"T:/NativeComdat.bindings","B:/ComdatAgain.BIN",Fs->data_heap) &&
      LinkBytesMatch("B:/ComdatRaw.BIN","B:/ComdatAgain.BIN");
}

U0 NativeComdatProbe()
{
  I64 checks=0;
  U8 *paths[4];
  paths[0]="T:/ComdatEntry.o";
  paths[1]="T:/ComdatConsumer.o";
  paths[2]="T:/ComdatFirst.o";
  paths[3]="T:/ComdatSecond.o";
  if (ComdatLinkCase(paths,"T:/ComdatJoinedA.o","T:/ComdatJoinedA.BIN",327327122))
    checks|=1;
  paths[2]="T:/ComdatSecond.o";
  paths[3]="T:/ComdatFirst.o";
  if (ComdatLinkCase(paths,"T:/ComdatJoinedB.o","T:/ComdatJoinedB.BIN",630630223))
    checks|=2;
  "Native COMDAT %X DONE\n",checks;
}

NativeComdatProbe;
