// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 block_errors=-1;
U8 *block_module=NULL,*block_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/AOTBlocksProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/AOTBlocks.PRJ",block_project,StrLen(block_project)))
  block_errors=Cmp("B:/AOTBlocks.PRJ",,"B:/AOTBlocksProbe.BIN.Z");
if (!block_errors)
  block_module=Load("B:/AOTBlocksProbe.BIN.Z");
"Blocks compile %d\n",block_errors;
"Blocks load %d\n",block_module!=NULL;
"Blocks AOT DONE\n";
