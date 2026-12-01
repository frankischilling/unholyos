// Exercise EdCodeTools from Terry A. Davis's Adam/DolDoc/DocCodeTools.HC.
CDoc *code_doc=NULL;
U8 *code_body=NULL;
I64 code_size=0;

U0 CodeToolsNew()
{
  DocDel(code_doc);
  code_doc=DocNew;
  code_doc->flags|=DOCF_ALLOW_UNDO;
  DocPrint(code_doc,
    "#define LIMIT 9\n"
    "I64 CodeToolDemo(I64 x)\n"
    "{\n"
    "   I64 n=0;\n"
    "if (x)\n"
    "n=1+\n"
    "2;\n"
    " else\n"
    "    n='}';\n"
    "for (n=0;n<LIMIT;n++) {\n"
    "if (n==x)\n"
    "break;\n"
    "}\n"
    "   return n;\n"
    "}\n"
    "I64 OtherRoutine()\n"
    "{\n"
    "     return 42;\n"
    "}\n");
  DocGoToLine(code_doc,11);
}

U0 CodeToolsSave(U8 *marker)
{
  I64 flags=code_doc->flags;
  code_doc->flags|=DOCF_NO_CURSOR;
  Free(code_body);
  code_body=DocSave(code_doc,&code_size);
  code_doc->flags=flags;
  "%s %X %X %X\n",marker,code_body,&code_size,&code_body;
}

U0 CodeToolsCheckNew(Bool error)
{
  DocDel(code_doc);
  code_doc=DocNew("B:/CodeCheck.HC");
  code_doc->flags|=DOCF_ALLOW_UNDO|DOCF_PLAIN_TEXT;
  DocPrint(code_doc,"I64 CodeCheckValue()\n{\n");
  if (error)
    DocPrint(code_doc,"  return CodeCheckMissing;\n");
  else
    DocPrint(code_doc,"  return 42;\n");
  DocPrint(code_doc,"}\n\nFileWrite(\"B:/Ran.TXT\",\"ran\",3);\n");
}

U0 CodeToolsCheck()
{
  CodeToolsCheckNew(FALSE);
  EdCodeTools2(code_doc,1,FALSE);
  "CTC %d %d\n",FileFind("B:/CodeCheck.HC"),FileFind("B:/Ran.TXT");
}

U0 CodeToolsSliderNew()
{
  DocDel(code_doc);
  code_doc=DocNew;
  code_doc->flags|=DOCF_ALLOW_UNDO;
  DocPrint(code_doc,"// Slider source\n");
}

U0 CodeToolsRenumNew()
{
  DocDel(code_doc);
  code_doc=DocNew;
  code_doc->flags|=DOCF_ALLOW_UNDO;
  DocPrint(code_doc,"asm {\nAgain::\n@@loop:\n  JMP @@loop\n}\n");
}

CodeToolsNew;
