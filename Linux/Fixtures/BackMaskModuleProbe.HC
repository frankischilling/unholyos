// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backmask_errors=-1;
U8 *backmask_module=NULL,*backmask_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackMaskProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackMask.PRJ",backmask_project,StrLen(backmask_project)))
  backmask_errors=Cmp("B:/BackMask.PRJ",,"B:/BackMaskProbe.BIN.Z");
if (!backmask_errors)
  backmask_module=Load("B:/BackMaskProbe.BIN.Z");
"BackMask compile %d\n",backmask_errors;
"BackMask load %d\n",backmask_module!=NULL;
"BackMask AOT DONE\n";
