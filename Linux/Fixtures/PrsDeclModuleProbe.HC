// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsdecl_errors=-1;
U8 *prsdecl_module=NULL,*prsdecl_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsDeclProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsDecl.PRJ",prsdecl_project,StrLen(prsdecl_project)))
  prsdecl_errors=Cmp("B:/PrsDecl.PRJ",,"B:/PrsDeclProbe.BIN.Z");
if (!prsdecl_errors)
  prsdecl_module=Load("B:/PrsDeclProbe.BIN.Z");
"PrsDecl compile %d\n",prsdecl_errors;
"PrsDecl load %d\n",prsdecl_module!=NULL;
"PrsDecl AOT DONE\n";
