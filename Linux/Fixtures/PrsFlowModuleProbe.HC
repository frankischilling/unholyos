// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsflow_errors=-1;
U8 *prsflow_module=NULL,*prsflow_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsFlowProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsFlow.PRJ",prsflow_project,StrLen(prsflow_project)))
  prsflow_errors=Cmp("B:/PrsFlow.PRJ",,"B:/PrsFlowProbe.BIN.Z");
if (!prsflow_errors)
  prsflow_module=Load("B:/PrsFlowProbe.BIN.Z");
"PrsFlow compile %d\n",prsflow_errors;
"PrsFlow load %d\n",prsflow_module!=NULL;
"PrsFlow AOT DONE\n";
