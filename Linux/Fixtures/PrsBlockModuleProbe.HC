// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsblock_errors=-1;
U8 *prsblock_module=NULL,*prsblock_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsBlockProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsBlock.PRJ",prsblock_project,StrLen(prsblock_project)))
  prsblock_errors=Cmp("B:/PrsBlock.PRJ",,"B:/PrsBlockProbe.BIN.Z");
if (!prsblock_errors)
  prsblock_module=Load("B:/PrsBlockProbe.BIN.Z");
"PrsBlock compile %d\n",prsblock_errors;
"PrsBlock load %d\n",prsblock_module!=NULL;
"PrsBlock AOT DONE\n";
