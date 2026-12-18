// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsguard_errors=-1;
U8 *prsguard_module=NULL,*prsguard_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsGuardProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsGuard.PRJ",prsguard_project,StrLen(prsguard_project)))
  prsguard_errors=Cmp("B:/PrsGuard.PRJ",,"B:/PrsGuardProbe.BIN.Z");
if (!prsguard_errors)
  prsguard_module=Load("B:/PrsGuardProbe.BIN.Z");
"PrsGuard compile %d\n",prsguard_errors;
"PrsGuard load %d\n",prsguard_module!=NULL;
"PrsGuard AOT DONE\n";
