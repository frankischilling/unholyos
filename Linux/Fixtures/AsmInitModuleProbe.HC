// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 init_errors=-1;
U8 *init_module=NULL,*init_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/AsmInitProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/AsmInit.PRJ",init_project,StrLen(init_project)))
  init_errors=Cmp("B:/AsmInit.PRJ",,"B:/AsmInitProbe.BIN.Z");
if (!init_errors)
  init_module=Load("B:/AsmInitProbe.BIN.Z");
"Init compile %d\n",init_errors;
"Init load %d\n",init_module!=NULL;
"Init AOT DONE\n";
