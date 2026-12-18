// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prscases_errors=-1;
U8 *prscases_module=NULL,*prscases_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsCasesProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsCases.PRJ",prscases_project,StrLen(prscases_project)))
  prscases_errors=Cmp("B:/PrsCases.PRJ",,"B:/PrsCasesProbe.BIN.Z");
if (!prscases_errors)
  prscases_module=Load("B:/PrsCasesProbe.BIN.Z");
"PrsCases compile %d\n",prscases_errors;
"PrsCases load %d\n",prscases_module!=NULL;
"PrsCases AOT DONE\n";
