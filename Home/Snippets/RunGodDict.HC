// Terry A. Davis's Sup1Words/GodDict.HC uses an older bitmap name.
U0 RunGodDict(U8 *file="::/Home/Supplemental/Sup1Words/GodDict.HC.Z")
{
  CHashDefineStr *alias=DefineLoad("chars_bmp_word","char_bmp_word");
  try
    ExeFile2(file);
  catch {
    HashRemDel(alias,Fs->hash_table);
    alias=NULL;
  }
  if (alias)
    HashRemDel(alias,Fs->hash_table);
}
