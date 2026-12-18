// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsunit_errors=-1;
U8 *prsunit_module=NULL,*prsunit_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsUnitProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsUnit.PRJ",prsunit_project,StrLen(prsunit_project)))
  prsunit_errors=Cmp("B:/PrsUnit.PRJ",,"B:/PrsUnitProbe.BIN.Z");
if (!prsunit_errors)
  prsunit_module=Load("B:/PrsUnitProbe.BIN.Z");
"PrsUnit compile %d\n",prsunit_errors;
"PrsUnit load %d\n",prsunit_module!=NULL;
"PrsUnit AOT DONE\n";
