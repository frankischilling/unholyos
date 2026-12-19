// Terry A. Davis's Adam/DolDoc/DocPlain.HC reads the active definition lists.
U0 DocPlainNamesProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *e;
  CHashDefineStr *cmds,*flags,*colors,*types;
  U8 *s;
  I64 bits=0;
  doc->flags|=DOCF_COLOR_NAMES;
  e=PrsDollarCmd(doc,"TX+UL,\"sample\"");
  cmds=DefineLstLoad("ST_DOC_CMDS",Define("ST_DOC_CMDS"));
  flags=DefineLstLoad("ST_DOC_FLAGS",Define("ST_DOC_FLAGS"));
  MemCpy(DefineSub(DOCT_TEXT,"ST_DOC_CMDS"),"TT",2);
  MemCpy(DefineSub(DOCEf_UNDERLINE,"ST_DOC_FLAGS"),"UU",2);
  s=Doc2PlainText(doc,e);
  if (!StrCmp(s,"TT+UU,\"sample\"")) bits|=1;
  Free(s);
  HashRemDel(flags,Fs->hash_table);
  HashRemDel(cmds,Fs->hash_table);
  s=Doc2PlainText(doc,e);
  if (!StrCmp(s,"TX+UL,\"sample\"")) bits|=2;
  Free(s);
  Free(e->tag);
  Free(e);
  e=PrsDollarCmd(doc,"RED");
  colors=DefineLstLoad("ST_COLORS",Define("ST_COLORS"));
  MemCpy(DefineSub(RED,"ST_COLORS"),"INK",3);
  s=Doc2PlainText(doc,e);
  if (!StrCmp(s,"INK")) bits|=4;
  Free(s);
  HashRemDel(colors,Fs->hash_table);
  Free(e);
  types=DefineLstLoad("ST_RAW_TYPES",
      " \0 \0I0\0U0\0I8\0U8\0I16\0U16\0I32\0Word32\0@DWord\0I64\0U64\0F32\0UF32\0F64\0UF64\0");
  e=PrsDollarCmd(doc,"TX,\"raw\",RT=DWord");
  if (e && e->raw_type==RT_U32) {
    bits|=8;
    s=Doc2PlainText(doc,e);
    if (!StrCmp(s,"TX,\"raw\",RT=Word32")) bits|=16;
    Free(s);
  }
  if (e) { Free(e->tag); Free(e); }
  e=PrsDollarCmd(doc,"TX,\"raw\",RT=Wor");
  if (e && e->raw_type==RT_U32) bits|=32;
  if (e) { Free(e->tag); Free(e); }
  HashRemDel(types,Fs->hash_table);
  DocDel(doc);
  "Plain names %X DONE\n",bits;
}

DocPlainNamesProbe;
