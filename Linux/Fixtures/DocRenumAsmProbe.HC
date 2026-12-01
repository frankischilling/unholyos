// Exercise EdRenumAsm from Terry A. Davis's Adam/DolDoc/DocCodeTools.HC.
I64 renum_size;
U8 *renum_body;

U0 DocRenumAsmProbe()
{
  CDoc *doc=DocNew;
  DocPrint(doc,"asm {\nBefore::\n@@alpha:\n  JMP @@alpha\nTarget::\n"
    "  JMP @@alpha\n@@10:\n  JMP @@ALPHA\n@@alpha:\n"
    "  JMP @@10\n@@ALPHA :\n  JMP @@alphaX\nAfter::\n"
    "@@alpha:\n  JMP @@alpha\n}\n");
  DocTop(doc);
  if (DocFind(doc,I64_MIN,"JMP @@10",1))
    EdRenumAsm(doc);
  doc->flags|=DOCF_NO_CURSOR;
  renum_body=DocSave(doc,&renum_size);
  DocDel(doc);
  "REN %X %X %X\n",renum_body,&renum_size,&renum_body;
}

DocRenumAsmProbe;
