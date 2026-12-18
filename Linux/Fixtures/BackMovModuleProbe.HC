// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backmov_errors=-1;
U8 *backmov_module=NULL,*backmov_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackMovProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackMov.PRJ",backmov_project,StrLen(backmov_project)))
  backmov_errors=Cmp("B:/BackMov.PRJ",,"B:/BackMovProbe.BIN.Z");
if (!backmov_errors)
  backmov_module=Load("B:/BackMovProbe.BIN.Z");
"BackMov compile %d\n",backmov_errors;
"BackMov load %d\n",backmov_module!=NULL;
"BackMov AOT DONE\n";
