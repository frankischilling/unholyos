// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backequ_errors=-1;
U8 *backequ_module=NULL,*backequ_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackEquProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackEqu.PRJ",backequ_project,StrLen(backequ_project)))
  backequ_errors=Cmp("B:/BackEqu.PRJ",,"B:/BackEquProbe.BIN.Z");
if (!backequ_errors)
  backequ_module=Load("B:/BackEquProbe.BIN.Z");
"BackEqu compile %d\n",backequ_errors;
"BackEqu load %d\n",backequ_module!=NULL;
"BackEqu AOT DONE\n";
