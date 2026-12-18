// Compile the same source with Terry A. Davis's compiler in the RAM drive.
I64 call_errors=-1;
U8 *call_module=NULL,*call_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/CallRegisterProbe.HC\"\n";
if (FileWrite("B:/CallReg.PRJ",call_project,StrLen(call_project)))
  call_errors=Cmp("B:/CallReg.PRJ",,"B:/CallReg.BIN.Z");
DocClear(,TRUE);
"Call compile %d\n",call_errors;
ExeFile("B:/CallRegisterProbe.HC");
if (!call_errors)
  call_module=Load("B:/CallReg.BIN.Z");
"Call module %d DONE\n",!!call_module;
