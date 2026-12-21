// Terry A. Davis's AHash.HC and ScrnCast.HC scan defaults in the caller's table.
U0 MediaDefaults()
{
  U8 *key="ST_FILE_UTIL_FLAGS",*old=Define(key),*name="B:/Height.BMP";
  CHashTable *table=HashTableNew(8);
  CHashDefineStr *local=DefineLstLoad(key,"x\0");
  CDC *dc;
  CFileBMP *bmp;
  I64 checks=0;
  try {
    GR2MV("B:/Blank.MV","B:/NoFrame.GR");
  } catch {
    if (Fs->except_ch=='ScanFlag') checks|=1;
    Fs->catch_except=TRUE;
  }
  try {
    Who(,table);
  } catch {
    if (Fs->except_ch=='ScanFlag') checks|=2;
    Fs->catch_except=TRUE;
  }
  HashRemDel(local,Fs->hash_table);
  local=DefineLstLoad(key,"x\0r\0");
  try {
    Who(,table);
  } catch {
    if (Fs->except_ch=='FUF') checks|=4;
    Fs->catch_except=TRUE;
  }
  HashRemDel(local,Fs->hash_table);
  HashTableDel(table);
  if (Define(key)==old) checks|=8;

  // FileBMP.HC checks the unsigned height before it allocates a bitmap.
  dc=DCNew(8,2);
  bmp=BMP24To(dc);
  DCDel(dc);
  bmp->height=-2;
  if (FileWrite(name,bmp,bmp->file_size)) {
    dc=BMPRead(name);
    if (!dc) checks|=16;
    DCDel(dc);
  }
  Free(bmp);
  "Media defaults %X DONE\n",checks;
}

MediaDefaults;
