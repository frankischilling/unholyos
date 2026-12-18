// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 stack_errors=-1;
U8 *stack_module=NULL,*stack_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/OptStackProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/OptStack.PRJ",stack_project,StrLen(stack_project)))
  stack_errors=Cmp("B:/OptStack.PRJ",,"B:/OptStackProbe.BIN.Z");
if (!stack_errors)
  stack_module=Load("B:/OptStackProbe.BIN.Z");
"Stack compile %d\n",stack_errors;
"Stack load %d\n",stack_module!=NULL;
"Stack AOT DONE\n";
