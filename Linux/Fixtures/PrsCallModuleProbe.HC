// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prscall_errors=-1;
U8 *prscall_module=NULL,*prscall_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsCallProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsCall.PRJ",prscall_project,StrLen(prscall_project)))
  prscall_errors=Cmp("B:/PrsCall.PRJ",,"B:/PrsCallProbe.BIN.Z");
if (!prscall_errors)
  prscall_module=Load("B:/PrsCallProbe.BIN.Z");
"PrsCall compile %d\n",prscall_errors;
"PrsCall load %d\n",prscall_module!=NULL;
"PrsCall AOT DONE\n";
