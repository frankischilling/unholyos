// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsrecover_errors=-1;
U8 *prsrecover_module=NULL,*prsrecover_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsRecoverProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsRecover.PRJ",prsrecover_project,StrLen(prsrecover_project)))
  prsrecover_errors=Cmp("B:/PrsRecover.PRJ",,"B:/PrsRecoverProbe.BIN.Z");
if (!prsrecover_errors)
  prsrecover_module=Load("B:/PrsRecoverProbe.BIN.Z");
"PrsRecover compile %d\n",prsrecover_errors;
"PrsRecover load %d\n",prsrecover_module!=NULL;
"PrsRecover AOT DONE\n";
