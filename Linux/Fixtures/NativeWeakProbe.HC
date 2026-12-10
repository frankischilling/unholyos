Bool WeakLoadResult(U8 *path,I64 expected)
{
  CHashExport *entry=HashFind("WeakResult",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 previous=0;
  if (entry) previous=entry->val;
  if (!Load(path,LDF_SILENT)) return FALSE;
  entry=HashFind("WeakResult",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  return entry && entry->val!=previous && *entry->val(U64 *)==expected;
}

Bool WeakLinkCase(U8 **paths,I64 count,U8 *object,U8 *host,I64 expected)
{
  CHashExport *entry=HashFind("NativeLinkFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*link_file)(U8 *obj,U8 *bindings,U8 *output,CHeapCtrl *heap);
  I64 (*link_files)(U8 **paths,I64 count,U8 *bindings,U8 *output,CHeapCtrl *heap);
  if (!entry) return FALSE;
  link_file=entry->val;
  entry=HashFind("NativeLinkFiles",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (!entry) return FALSE;
  link_files=entry->val;
  return WeakLoadResult(host,expected) &&
      !link_file(object,"T:/NativeWeak.bindings","B:/WeakJoined.BIN",Fs->data_heap) &&
      LinkBytesMatch("B:/WeakJoined.BIN",host) &&
      !link_files(paths,count,"T:/NativeWeak.bindings","B:/WeakRaw.BIN",Fs->data_heap) &&
      WeakLoadResult("B:/WeakRaw.BIN",expected) &&
      !link_files(paths,count,"T:/NativeWeak.bindings","B:/WeakRepeat.BIN",Fs->data_heap) &&
      LinkBytesMatch("B:/WeakRaw.BIN","B:/WeakRepeat.BIN");
}

U0 NativeWeakProbe()
{
  I64 checks=0;
  U8 *paths[6];
  CHashExport *entry=HashFind("NativeLinkFiles",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*link_files)(U8 **paths,I64 count,U8 *bindings,U8 *output,CHeapCtrl *heap);
  if (!entry) goto done;
  link_files=entry->val;
  paths[0]="T:/WeakEntry.o";
  paths[1]="T:/NativeWeakConsumer.o";
  paths[2]="T:/NativeWeakFirst.o";
  paths[3]="T:/NativeWeakSecond.o";
  if (!WeakLinkCase(paths,4,"T:/WeakFirst.o","T:/WeakFirst.BIN",110731)) goto done;
  checks|=1;
  paths[2]="T:/NativeWeakSecond.o";
  paths[3]="T:/NativeWeakFirst.o";
  if (!WeakLinkCase(paths,4,"T:/WeakSecond.o","T:/WeakSecond.BIN",220931)) goto done;
  checks|=2;
  paths[4]="T:/NativeWeakStrong.o";
  if (!WeakLinkCase(paths,5,"T:/WeakStrong.o","T:/WeakStrong.BIN",331331)) goto done;
  checks|=4;
  paths[2]="T:/NativeWeakStrong.o";
  paths[4]="T:/NativeWeakSecond.o";
  if (!WeakLinkCase(paths,5,"T:/WeakStrong.o","T:/WeakStrong.BIN",331331)) goto done;
  checks|=8;
  paths[5]=paths[2];
  if (link_files(paths,6,"T:/NativeWeak.bindings","B:/WeakRaw.BIN",Fs->data_heap)!=3) goto done;
  checks|=16;
  paths[5]="T:/NativeWeakRequired.o";
  if (link_files(paths,6,"T:/NativeWeak.bindings","B:/WeakRaw.BIN",Fs->data_heap)!=5) goto done;
  paths[1]=paths[5];
  paths[5]="T:/NativeWeakConsumer.o";
  if (link_files(paths,6,"T:/NativeWeak.bindings","B:/WeakRaw.BIN",Fs->data_heap)!=5) goto done;
  checks|=32;
  paths[1]=paths[5];
  paths[5]="T:/NativeWeakDirect.o";
  if (link_files(paths,6,"T:/NativeWeak.bindings","B:/WeakRaw.BIN",Fs->data_heap)!=5) goto done;
  checks|=64;
  if (LinkBytesMatch("B:/WeakRaw.BIN","B:/WeakRepeat.BIN")) checks|=128;
done:
  "Native weak %X DONE\n",checks;
}

NativeWeakProbe;
