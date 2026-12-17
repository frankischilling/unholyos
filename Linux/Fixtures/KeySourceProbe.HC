// Follow the editor links built by Terry A. Davis's Adam/Training.HC.
U8 *key_source_link;

Bool KeySourceRow(U8 *needle,Bool keep=FALSE)
{
  I64 line;
  U8 *file=NULL,*link=SrcEdLink(keydev.hndlr,256),*text;
  Bool ok=FALSE;
  if (!link) return FALSE;
  if (EdLinkCvt(link,&file,,&line)==LK_FILE_LINE && file && line>0) {
    text=DocLineRead(file,line);
    if (text && StrMatch(needle,text) && StrMatch("/Adam/DolDoc/DocPutKey",file))
      ok=TRUE;
    if (!ok) "Key %s %s\n",needle,link;
    Free(text);
  }
  Free(file);
  if (keep)
    key_source_link=link;
  else
    Free(link);
  return ok;
}

U64 KeySourceFamily(CDoc *doc,I64 flags,I64 *count)
{
  I64 i,ch,sc,j;
  U64 hash=1;
  for (i=0;i<256;i++) {
    sc=i|flags|SCF_KEY_DESC;
    ch=ScanCode2Char(sc);
    *keydev.desc=0;
    keydev.hndlr=NULL;
    DocPutKey(doc,ch,sc);
    if (*keydev.desc && StrNCmp(keydev.desc,"Char  /",7)) {
      hash=hash*131+i;
      for (j=0;keydev.desc[j];j++)
        hash=hash*131+keydev.desc[j];
      if (KeySourceRow(keydev.desc)) *count+=1;
    }
  }
  return hash;
}

U0 KeySourceProbe()
{
  CDoc *doc=DocNew;
  I64 bits=0,count=0;
  if (KeySourceFamily(doc,SCF_NO_SHIFT,&count)==0xCFA434A4E5CC722) bits|=1;
  if (KeySourceFamily(doc,SCF_SHIFT,&count)==0x4D40C053B8BA7FF2) bits|=2;
  if (KeySourceFamily(doc,SCF_NO_SHIFT|SCF_CTRL,&count)==0xE7F313A69E9F7924) bits|=4;
  if (KeySourceFamily(doc,SCF_SHIFT|SCF_CTRL,&count)==0x41B7D6D86908B22B) bits|=8;
  if (KeySourceFamily(doc,SCF_NO_SHIFT|SCF_ALT,&count)==0xA2CD4D78BBB18CB0) bits|=16;
  if (KeySourceFamily(doc,SCF_SHIFT|SCF_ALT,&count)==1) bits|=32;
  DocPutKey(doc,'e',SCF_KEY_DESC);
  if (!StrCmp(keydev.desc,"Char  /'e'") && KeySourceRow("DocKeyDesc(text)",TRUE))
    bits|=64;
  DocPutKey(doc,CH_CTRLT,SCF_KEY_DESC);
  if (!StrCmp(keydev.desc,"Edit/Toggle Plain Text Display") && KeySourceRow(keydev.desc))
    bits|=128;
  DocPutKey(doc,CH_CTRLT);
  if (doc->flags&DOCF_PLAIN_TEXT) bits|=256;
  DocDel(doc);
  "Key sources %X %d DONE\n",bits,count;
}
KeySourceProbe;
