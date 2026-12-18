// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 regs_errors=-1;
U8 *regs_module=NULL,*regs_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/OptRegsProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/OptRegs.PRJ",regs_project,StrLen(regs_project)))
  regs_errors=Cmp("B:/OptRegs.PRJ",,"B:/OptRegsProbe.BIN.Z");
if (!regs_errors)
  regs_module=Load("B:/OptRegsProbe.BIN.Z");
"Regs compile %d\n",regs_errors;
"Regs load %d\n",regs_module!=NULL;
"Regs AOT DONE\n";
