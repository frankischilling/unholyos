// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 flow_errors=-1;
U8 *flow_module=NULL,*flow_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/OptFlowProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/OptFlow.PRJ",flow_project,StrLen(flow_project)))
  flow_errors=Cmp("B:/OptFlow.PRJ",,"B:/OptFlowProbe.BIN.Z");
if (!flow_errors)
  flow_module=Load("B:/OptFlowProbe.BIN.Z");
"Flow compile %d\n",flow_errors;
"Flow load %d\n",flow_module!=NULL;
"Flow AOT DONE\n";
