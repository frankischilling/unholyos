// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backmul_errors=-1;
U8 *backmul_module=NULL,*backmul_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackMulProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackMul.PRJ",backmul_project,StrLen(backmul_project)))
  backmul_errors=Cmp("B:/BackMul.PRJ",,"B:/BackMulProbe.BIN.Z");
if (!backmul_errors)
  backmul_module=Load("B:/BackMulProbe.BIN.Z");
"BackMul compile %d\n",backmul_errors;
"BackMul load %d\n",backmul_module!=NULL;
"BackMul AOT DONE\n";
