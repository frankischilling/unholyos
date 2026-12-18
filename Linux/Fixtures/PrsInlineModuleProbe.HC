// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prsinline_errors=-1;
U8 *prsinline_module=NULL,*prsinline_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsInlineProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsInline.PRJ",prsinline_project,StrLen(prsinline_project)))
  prsinline_errors=Cmp("B:/PrsInline.PRJ",,"B:/PrsInlineProbe.BIN.Z");
if (!prsinline_errors)
  prsinline_module=Load("B:/PrsInlineProbe.BIN.Z");
"PrsInline compile %d\n",prsinline_errors;
"PrsInline load %d\n",prsinline_module!=NULL;
"PrsInline AOT DONE\n";
