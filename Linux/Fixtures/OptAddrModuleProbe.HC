// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 addr_errors=-1;
U8 *addr_module=NULL,*addr_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/OptAddrProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/OptAddr.PRJ",addr_project,StrLen(addr_project)))
  addr_errors=Cmp("B:/OptAddr.PRJ",,"B:/OptAddrProbe.BIN.Z");
if (!addr_errors)
  addr_module=Load("B:/OptAddrProbe.BIN.Z");
"Addr compile %d\n",addr_errors;
"Addr load %d\n",addr_module!=NULL;
"Addr AOT DONE\n";
