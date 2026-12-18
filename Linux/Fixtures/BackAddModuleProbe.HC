// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backadd_errors=-1;
U8 *backadd_module=NULL,*backadd_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackAddProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackAdd.PRJ",backadd_project,StrLen(backadd_project)))
  backadd_errors=Cmp("B:/BackAdd.PRJ",,"B:/BackAddProbe.BIN.Z");
if (!backadd_errors)
  backadd_module=Load("B:/BackAddProbe.BIN.Z");
"BackAdd compile %d\n",backadd_errors;
"BackAdd load %d\n",backadd_module!=NULL;
"BackAdd AOT DONE\n";
