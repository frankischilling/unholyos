// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prseval_errors=-1;
U8 *prseval_module=NULL,*prseval_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsEvalProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsEval.PRJ",prseval_project,StrLen(prseval_project)))
  prseval_errors=Cmp("B:/PrsEval.PRJ",,"B:/PrsEvalProbe.BIN.Z");
if (!prseval_errors)
  prseval_module=Load("B:/PrsEvalProbe.BIN.Z");
"PrsEval compile %d\n",prseval_errors;
"PrsEval load %d\n",prseval_module!=NULL;
"PrsEval AOT DONE\n";
