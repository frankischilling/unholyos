// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 tree_errors=-1;
U8 *tree_module=NULL,*tree_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/OptTreeProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/OptTree.PRJ",tree_project,StrLen(tree_project)))
  tree_errors=Cmp("B:/OptTree.PRJ",,"B:/OptTreeProbe.BIN.Z");
if (!tree_errors)
  tree_module=Load("B:/OptTreeProbe.BIN.Z");
"Tree compile %d\n",tree_errors;
"Tree load %d\n",tree_module!=NULL;
"Tree AOT DONE\n";
