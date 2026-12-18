// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsexpr_errors=-1;
U8 *prsexpr_module=NULL,*prsexpr_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsExprProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsExpr.PRJ",prsexpr_project,StrLen(prsexpr_project)))
  prsexpr_errors=Cmp("B:/PrsExpr.PRJ",,"B:/PrsExprProbe.BIN.Z");
if (!prsexpr_errors)
  prsexpr_module=Load("B:/PrsExprProbe.BIN.Z");
"PrsExpr compile %d\n",prsexpr_errors;
"PrsExpr load %d\n",prsexpr_module!=NULL;
"PrsExpr AOT DONE\n";
