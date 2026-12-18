// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 inst_errors=-1;
U8 *inst_module=NULL,*inst_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/AsmInstProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/AsmInst.PRJ",inst_project,StrLen(inst_project)))
  inst_errors=Cmp("B:/AsmInst.PRJ",,"B:/AsmInstProbe.BIN.Z");
if (!inst_errors)
  inst_module=Load("B:/AsmInstProbe.BIN.Z");
"Inst compile %d\n",inst_errors;
"Inst load %d\n",inst_module!=NULL;
"Inst AOT DONE\n";
