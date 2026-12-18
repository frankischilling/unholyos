// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 branch_errors=-1;
U8 *branch_module=NULL,*branch_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/OptBrProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/OptBr.PRJ",branch_project,StrLen(branch_project)))
  branch_errors=Cmp("B:/OptBr.PRJ",,"B:/OptBrProbe.BIN.Z");
if (!branch_errors)
  branch_module=Load("B:/OptBrProbe.BIN.Z");
"Branch compile %d\n",branch_errors;
"Branch load %d\n",branch_module!=NULL;
"Branch AOT DONE\n";
