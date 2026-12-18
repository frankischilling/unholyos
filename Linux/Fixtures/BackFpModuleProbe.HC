// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backfp_errors=-1;
U8 *backfp_module=NULL,*backfp_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackFpProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackFp.PRJ",backfp_project,StrLen(backfp_project)))
  backfp_errors=Cmp("B:/BackFp.PRJ",,"B:/BackFpProbe.BIN.Z");
if (!backfp_errors)
  backfp_module=Load("B:/BackFpProbe.BIN.Z");
"BackFp compile %d\n",backfp_errors;
"BackFp load %d\n",backfp_module!=NULL;
"BackFp AOT DONE\n";
