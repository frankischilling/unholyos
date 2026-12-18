// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 backjump_errors=-1;
U8 *backjump_module=NULL,*backjump_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/BackJumpProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/BackJump.PRJ",backjump_project,StrLen(backjump_project)))
  backjump_errors=Cmp("B:/BackJump.PRJ",,"B:/BackJumpProbe.BIN.Z");
if (!backjump_errors)
  backjump_module=Load("B:/BackJumpProbe.BIN.Z");
"BackJump compile %d\n",backjump_errors;
"BackJump load %d\n",backjump_module!=NULL;
"BackJump AOT DONE\n";
