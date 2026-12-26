// Terry A. Davis's Adam/DolDoc/DocFile.HC and Adam/Opt/Utils/LinkChk.HC.
U0 DocLoadStateProbe()
{
  I64 bits=0,saved=progress2_max;
  Bool silent=IsSilent;
  CDoc *doc=DocNew;
  U8 *s="Heading\n$$BT,\"OK\",LE=1$$",*raw;
  doc->flags|=DOCF_FORM;
  DocLoad(doc,s,StrLen(s));
  if (doc->cur_entry->type_u8==DOCT_BTTN &&
      doc->cur_col==doc->cur_entry->min_col) bits|=1;
  DocDel(doc);

  doc=DocNew;
  s="$$ID,2$$text";
  DocLoad(doc,s,StrLen(s));
  if (doc->cur_entry->type_u8==DOCT_TEXT &&
      !StrCmp(doc->cur_entry->tag,"text")) bits|=2;
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_FORM;
  s="No fields";
  DocLoad(doc,s,StrLen(s));
  if (doc->cur_entry==doc && !doc->cur_col) bits|=4;
  DocDel(doc);

  doc=DocNew;
  doc->flags&=~DOCF_NO_CURSOR;
  s=MStrPrint("abc%cd",CH_CURSOR);
  DocLoad(doc,s,StrLen(s));
  raw=DocSave(doc);
  if (!StrCmp(raw,s)) bits|=8;
  Free(raw);
  Free(s);
  DocDel(doc);

  progress2_max=42;
  try {
    LinkChk("?:/Bad.DD","+Unknown");
  } catch {
    if (Fs->except_ch=='ScanFlag' && progress2_max==1) bits|=16;
    Fs->catch_except=TRUE;
  }
  progress2_max=42;
  try {
    LinkChk("?:/Bad.DD");
  } catch {
    if (Fs->except_ch=='Drv' && progress2_max==1) bits|=32;
    Fs->catch_except=TRUE;
  }
  progress2_max=saved;
  Silent(silent);
  "Doc load state %X DONE\n",bits;
}

DocLoadStateProbe;
