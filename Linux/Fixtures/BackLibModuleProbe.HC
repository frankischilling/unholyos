// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backlib_errors=-1;
U8 *backlib_module=NULL,*backlib_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackLibProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackLib.PRJ",backlib_project,StrLen(backlib_project)))
  backlib_errors=Cmp("B:/BackLib.PRJ",,"B:/BackLibProbe.BIN.Z");
if (!backlib_errors)
  backlib_module=Load("B:/BackLibProbe.BIN.Z");
"BackLib compile %d\n",backlib_errors;
"BackLib load %d\n",backlib_module!=NULL;
"BackLib AOT DONE\n";
