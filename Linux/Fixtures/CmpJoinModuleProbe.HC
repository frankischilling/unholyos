// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 join_errors=-1;
U8 *join_module=NULL,*join_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/CmpJoinProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/CmpJoin.PRJ",join_project,StrLen(join_project)))
  join_errors=Cmp("B:/CmpJoin.PRJ",,"B:/CmpJoinProbe.BIN.Z");
if (!join_errors)
  join_module=Load("B:/CmpJoinProbe.BIN.Z");
"Join compile %d\n",join_errors;
"Join load %d\n",join_module!=NULL;
"Join AOT DONE\n";
