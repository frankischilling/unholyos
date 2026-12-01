I64 vi_aot_errors=-1;
U8 *vi_aot_module=NULL;
U8 *vi_aot_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/VarInitRuntimeProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/VarInitRuntime.PRJ",vi_aot_project,StrLen(vi_aot_project)))
  vi_aot_errors=Cmp("B:/VarInitRuntime.PRJ",,"B:/VarInitRuntimeProbe.BIN.Z");
if (!vi_aot_errors)
  vi_aot_module=Load("B:/VarInitRuntimeProbe.BIN.Z");
"VI AOT compile %d\n",vi_aot_errors;
"VI AOT load %d\n",vi_aot_module!=NULL;
"VI AOT DONE\n";
