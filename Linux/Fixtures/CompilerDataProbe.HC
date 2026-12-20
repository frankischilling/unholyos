// Read Terry A. Davis's Compiler/CInit.HC and Compiler/CExts.HC tables.
I64 CompilerDataVal(U8 *name)
{
  CHash *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (e) return HashVal(e);
  return 0;
}

Bool CompilerTemplatePair(U8 *name,U8 *label)
{
  U32 *p=CompilerDataVal(name);
  I64 i;
  if (!p || p!=CompilerDataVal(label) || p[0]!=p+20) return FALSE;
  for (i=0;i<19;i++)
    if (p[i]>p[i+1] || p[i+1]-p[i]>256) return FALSE;
  return p[19]>p[0];
}

U0 CompilerDataProbe()
{
  I64 bits=0,i,j;
  U64 hash=1,*flags=CompilerDataVal("cmp_type_flags_src_code");
  U32 *zeros=CompilerDataVal("lex_zeros");
  U8 *row=CompilerDataVal("intermediate_code_table"),*p;
  CCmpCtrl *cc;
  CDoc *doc;

  if (CompilerTemplatePair("cmp_templates","CMP_TEMPLATES")) bits|=1;
  if (CompilerTemplatePair("cmp_templates_dont_pop","CMP_TEMPLATES_DONT_POP")) bits|=2;
  if (CompilerTemplatePair("cmp_templates_dont_push","CMP_TEMPLATES_DONT_PUSH")) bits|=4;
  if (CompilerTemplatePair("cmp_templates_dont_push_pop","CMP_TEMPLATES_DONT_PUSH_POP")) bits|=8;
  if (CompilerTemplatePair("cmp_templates_dont_push2","CMP_TEMPLATES_DONT_PUSH2")) bits|=16;
  if (row) {
    for (i=0;i<185;i++,row+=16) {
      for (j=0;j<8;j++) hash=hash*131+row[j];
      p=(row+8)(U8 **)[0];
      while (*p) hash=hash*131+*p++;
    }
    if (hash==0x56601C15A01081C5) bits|=32;
  }
  if (flags && *flags==0xC000000009 && zeros && !*zeros) bits|=64;
  cc=CmpCtrlNew("Old;",CCF_DONT_FREE_BUF);
  doc=DocNew("B:/CompilerDataInput.HC");
  DocPrint(doc,"\tNextName;");
  DocRecalc(doc);
  LexAttachDoc(cc,,doc);
  if (cc->cur_buf_ptr==zeros && LexGetChar(cc)=='\t' &&
      Lex(cc)==TK_IDENT && !StrCmp(cc->cur_str,"NextName")) bits|=128;
  CmpCtrlDel(cc);
  "Compiler data %X DONE\n",bits;
}

CompilerDataProbe;
