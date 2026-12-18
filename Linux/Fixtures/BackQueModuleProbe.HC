// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backque_errors=-1;
U8 *backque_module=NULL,*backque_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackQueProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackQue.PRJ",backque_project,StrLen(backque_project)))
  backque_errors=Cmp("B:/BackQue.PRJ",,"B:/BackQueProbe.BIN.Z");
if (!backque_errors)
  backque_module=Load("B:/BackQueProbe.BIN.Z");
"BackQue compile %d\n",backque_errors;
"BackQue load %d\n",backque_module!=NULL;
"BackQue AOT DONE\n";
