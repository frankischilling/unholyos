// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsglbl_errors=-1;
U8 *prsglbl_module=NULL,*prsglbl_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsGlblProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsGlbl.PRJ",prsglbl_project,StrLen(prsglbl_project)))
  prsglbl_errors=Cmp("B:/PrsGlbl.PRJ",,"B:/PrsGlblProbe.BIN.Z");
if (!prsglbl_errors)
  prsglbl_module=Load("B:/PrsGlblProbe.BIN.Z");
"PrsGlbl compile %d\n",prsglbl_errors;
"PrsGlbl load %d\n",prsglbl_module!=NULL;
"PrsGlbl AOT DONE\n";
