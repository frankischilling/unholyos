CDoc *template_registry_saved,*template_registry_doc;

U0 LanguageTemplatesMake()
{
  CBlkDev *bd=BlkDevNextFreeSlot('B',BDT_RAM);
  U8 *outer="alpha_beta 1234 'Z' \"word\"\n"
        "/* nested /* comment */ ends */\n"
        "#include \"B:/LexInner.HC.Z\"\n"
        "final_word\n";
  U8 *inner="inside_name 2.5 // this line should produce two tokens\n"
        "next_name\n";
  bd->max_blk=511;
  BlkDevAdd(bd,,FALSE,TRUE);
  FileWrite("B:/LexInput.HC",outer,StrLen(outer));
  FileWrite("B:/LexInner.HC.Z",inner,StrLen(inner));
  "Language template files %d\n",6*7;
}

U0 LanguageTemplateLexMeasure()
{
  U8 *line="template_alpha template_beta template_gamma template_delta template_epsilon 7 "
        "// comment text follows the six tokens and ends at the newline\n";
  I64 lines=8192,len=StrLen(line),i,token,count=0,elapsed;
  U8 *buf=MAlloc(lines*len+1),*p=buf;
  CCmpCtrl *cc;
  U64 digest=14695981039346656037;
  F64 start;

  for (i=0;i<lines;i++,p+=len)
    MemCpy(p,line,len);
  *p=0;
  cc=CmpCtrlNew(buf);
  start=tS;
  while (token=Lex(cc)) {
    count++;
    digest=(digest^token)*1099511628211;
    if (token==TK_IDENT)
      digest=(digest^cc->cur_str_len)*1099511628211;
    else if (token==TK_I64)
      digest=(digest^cc->cur_i64)*1099511628211;
  }
  elapsed=ToI64((tS-start)*1000000);
  CmpCtrlDel(cc);
  "Language lexer %d %016X %d DONE\n",count,digest,elapsed;
}

U0 LanguageTemplateRegistryBegin()
{
  template_registry_saved=sys_registry_doc;
  template_registry_doc=DocNew("B:/TemplateRegistry.HC.Z");
  sys_registry_doc=template_registry_doc;
  RegDft("MyCompany/MyApp","F64 best_score=42.25;\n");
  "Language registry ready %d\n",6*7;
}

U0 LanguageTemplateRegistryCheck()
{
  U8 *body=FileRead("B:/TemplateRegistry.HC.Z");
  Bool found=body && StrMatch("F64 best_score=42.2500;",body);
  Free(body);
  sys_registry_doc=template_registry_saved;
  DocDel(template_registry_doc);
  "Language registry saved %d\n",found;
}
