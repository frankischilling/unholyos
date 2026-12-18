// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsbuf_errors=-1;
U8 *prsbuf_module=NULL,*prsbuf_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsBufProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsBuf.PRJ",prsbuf_project,StrLen(prsbuf_project)))
  prsbuf_errors=Cmp("B:/PrsBuf.PRJ",,"B:/PrsBufProbe.BIN.Z");
if (!prsbuf_errors)
  prsbuf_module=Load("B:/PrsBufProbe.BIN.Z");
"PrsBuf compile %d\n",prsbuf_errors;
"PrsBuf load %d\n",prsbuf_module!=NULL;
"PrsBuf AOT DONE\n";
