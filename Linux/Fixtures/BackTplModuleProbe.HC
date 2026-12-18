// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backtpl_errors=-1;
U8 *backtpl_module=NULL,*backtpl_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackTplProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackTpl.PRJ",backtpl_project,StrLen(backtpl_project)))
  backtpl_errors=Cmp("B:/BackTpl.PRJ",,"B:/BackTplProbe.BIN.Z");
if (!backtpl_errors)
  backtpl_module=Load("B:/BackTplProbe.BIN.Z");
"BackTpl compile %d\n",backtpl_errors;
"BackTpl load %d\n",backtpl_module!=NULL;
"BackTpl AOT DONE\n";
