// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 optemit_errors=-1;
U8 *optemit_module=NULL,*optemit_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/OptEmitProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/OptEmit.PRJ",optemit_project,StrLen(optemit_project)))
  optemit_errors=Cmp("B:/OptEmit.PRJ",,"B:/OptEmitProbe.BIN.Z");
if (!optemit_errors)
  optemit_module=Load("B:/OptEmitProbe.BIN.Z");
"OptEmit compile %d\n",optemit_errors;
"OptEmit load %d\n",optemit_module!=NULL;
"OptEmit AOT DONE\n";
