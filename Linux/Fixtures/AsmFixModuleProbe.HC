// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 fix_errors=-1;
U8 *fix_module=NULL,*fix_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/AsmFixProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/AsmFix.PRJ",fix_project,StrLen(fix_project)))
  fix_errors=Cmp("B:/AsmFix.PRJ",,"B:/AsmFixProbe.BIN.Z");
if (!fix_errors)
  fix_module=Load("B:/AsmFixProbe.BIN.Z");
"Fix compile %d\n",fix_errors;
"Fix load %d\n",fix_module!=NULL;
"Fix AOT DONE\n";
