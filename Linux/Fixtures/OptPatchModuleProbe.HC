// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 optpatch_errors=-1;
U8 *optpatch_module=NULL,*optpatch_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/OptPatchProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/OptPatch.PRJ",optpatch_project,StrLen(optpatch_project)))
  optpatch_errors=Cmp("B:/OptPatch.PRJ",,"B:/OptPatchProbe.BIN.Z");
if (!optpatch_errors)
  optpatch_module=Load("B:/OptPatchProbe.BIN.Z");
"OptPatch compile %d\n",optpatch_errors;
"OptPatch load %d\n",optpatch_module!=NULL;
"OptPatch AOT DONE\n";
