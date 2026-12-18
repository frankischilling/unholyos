// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backbr_errors=-1;
U8 *backbr_module=NULL,*backbr_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackBrProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackBr.PRJ",backbr_project,StrLen(backbr_project)))
  backbr_errors=Cmp("B:/BackBr.PRJ",,"B:/BackBrProbe.BIN.Z");
if (!backbr_errors)
  backbr_module=Load("B:/BackBrProbe.BIN.Z");
"BackBr compile %d\n",backbr_errors;
"BackBr load %d\n",backbr_module!=NULL;
"BackBr AOT DONE\n";
