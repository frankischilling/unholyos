// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backlogic_errors=-1;
U8 *backlogic_module=NULL,*backlogic_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackLogicProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackLogic.PRJ",backlogic_project,StrLen(backlogic_project)))
  backlogic_errors=Cmp("B:/BackLogic.PRJ",,"B:/BackLogicProbe.BIN.Z");
if (!backlogic_errors)
  backlogic_module=Load("B:/BackLogicProbe.BIN.Z");
"BackLogic compile %d\n",backlogic_errors;
"BackLogic load %d\n",backlogic_module!=NULL;
"BackLogic AOT DONE\n";
