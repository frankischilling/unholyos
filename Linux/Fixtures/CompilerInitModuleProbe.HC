// Resolve the CInit declaration from Terry A. Davis's Compiler/CompilerB.HH.
I64 ci_errors=-1;
U8 *ci_module=NULL,*ci_source="::/CompilerInitProbe.HC",*ci_project;
if (FileFind("B:/CompilerInitProbe.HC")) ci_source="B:/CompilerInitProbe.HC";
ci_project=MStrPrint(
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"%s\"\n",ci_source);
DocClear(,TRUE);
if (FileWrite("B:/Reload.PRJ",ci_project,StrLen(ci_project)))
  ci_errors=Cmp("B:/Reload.PRJ",,"B:/Reload.BIN.Z");
Free(ci_project);
if (!ci_errors)
  ci_module=Load("B:/Reload.BIN.Z");
"Reload compile %d\n",ci_errors;
"Reload load %d\n",ci_module!=NULL;
"Reload AOT DONE\n";
