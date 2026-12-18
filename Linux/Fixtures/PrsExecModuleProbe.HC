// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsexec_errors=-1;
U8 *prsexec_module=NULL,*prsexec_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsExecProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsExec.PRJ",prsexec_project,StrLen(prsexec_project)))
  prsexec_errors=Cmp("B:/PrsExec.PRJ",,"B:/PrsExecProbe.BIN.Z");
if (!prsexec_errors)
  prsexec_module=Load("B:/PrsExecProbe.BIN.Z");
"PrsExec compile %d\n",prsexec_errors;
"PrsExec load %d\n",prsexec_module!=NULL;
"PrsExec AOT DONE\n";
