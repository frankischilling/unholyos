// The optional ISO writer and DocPhoto are available at native startup.
U0 PhotoDefaults()
{
  I64 checks=0;
  CDoc *doc=DocNew;
  CHashDefineStr *local=DefineLstLoad("ST_FILE_UTIL_FLAGS","x\0");
  try {
    ISO9660ISO("B:/Blank.ISO","B:/NoFrame.GR");
  } catch {
    if (Fs->except_ch=='ScanFlag') checks|=1;
    Fs->catch_except=TRUE;
  }
  HashRemDel(local,Fs->hash_table);
  DocPhoto(doc,"B:/Height.BMP");
  if (doc->head.next!=doc && doc->head.next->type_u8==DOCT_SPRITE &&
      doc->bin_head.next!=&doc->bin_head)
    checks|=2;
  DocDel(doc);
  "Photo defaults %X DONE\n",checks;
}

PhotoDefaults;
