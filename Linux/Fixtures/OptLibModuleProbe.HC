// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 lib_errors=-1;
U8 *lib_module=NULL,*lib_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/OptLibProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/OptLib.PRJ",lib_project,StrLen(lib_project)))
  lib_errors=Cmp("B:/OptLib.PRJ",,"B:/OptLibProbe.BIN.Z");
if (!lib_errors)
  lib_module=Load("B:/OptLibProbe.BIN.Z");
"Lib compile %d\n",lib_errors;
"Lib load %d\n",lib_module!=NULL;
"Lib AOT DONE\n";
