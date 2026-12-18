// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsinit_errors=-1;
U8 *prsinit_module=NULL,*prsinit_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsInitProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsInit.PRJ",prsinit_project,StrLen(prsinit_project)))
  prsinit_errors=Cmp("B:/PrsInit.PRJ",,"B:/PrsInitProbe.BIN.Z");
if (!prsinit_errors)
  prsinit_module=Load("B:/PrsInitProbe.BIN.Z");
"PrsInit compile %d\n",prsinit_errors;
"PrsInit load %d\n",prsinit_module!=NULL;
"PrsInit AOT DONE\n";
