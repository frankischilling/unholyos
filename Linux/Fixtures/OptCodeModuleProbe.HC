// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 optcode_errors=-1;
U8 *optcode_module=NULL,*optcode_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/OptCodeProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/OptCode.PRJ",optcode_project,StrLen(optcode_project)))
  optcode_errors=Cmp("B:/OptCode.PRJ",,"B:/OptCodeProbe.BIN.Z");
if (!optcode_errors)
  optcode_module=Load("B:/OptCodeProbe.BIN.Z");
"OptCode compile %d\n",optcode_errors;
"OptCode load %d\n",optcode_module!=NULL;
"OptCode AOT DONE\n";
