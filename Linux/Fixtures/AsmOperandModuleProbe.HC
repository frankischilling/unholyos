// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 operand_errors=-1;
U8 *operand_module=NULL,*operand_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/AsmOperandProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/AsmOperand.PRJ",operand_project,StrLen(operand_project)))
  operand_errors=Cmp("B:/AsmOperand.PRJ",,"B:/AsmOperandProbe.BIN.Z");
if (!operand_errors)
  operand_module=Load("B:/AsmOperandProbe.BIN.Z");
"Operand compile %d\n",operand_errors;
"Operand load %d\n",operand_module!=NULL;
"Operand AOT DONE\n";
