// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 resolve_errors=-1;
U8 *resolve_module=NULL,*resolve_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/AsmResolveProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/AsmResolve.PRJ",resolve_project,StrLen(resolve_project)))
  resolve_errors=Cmp("B:/AsmResolve.PRJ",,"B:/AsmResolveProbe.BIN.Z");
if (!resolve_errors)
  resolve_module=Load("B:/AsmResolveProbe.BIN.Z");
"Resolve compile %d\n",resolve_errors;
"Resolve load %d\n",resolve_module!=NULL;
"Resolve AOT DONE\n";
