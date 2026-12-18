// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backcase_errors=-1;
U8 *backcase_module=NULL,*backcase_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackCaseProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackCase.PRJ",backcase_project,StrLen(backcase_project)))
  backcase_errors=Cmp("B:/BackCase.PRJ",,"B:/BackCaseProbe.BIN.Z");
if (!backcase_errors)
  backcase_module=Load("B:/BackCaseProbe.BIN.Z");
"BackCase compile %d\n",backcase_errors;
"BackCase load %d\n",backcase_module!=NULL;
"BackCase AOT DONE\n";
