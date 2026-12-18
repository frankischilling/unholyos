// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 prslink_errors=-1;
U8 *prslink_module=NULL,*prslink_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/PrsLinkProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/PrsLink.PRJ",prslink_project,StrLen(prslink_project)))
  prslink_errors=Cmp("B:/PrsLink.PRJ",,"B:/PrsLinkProbe.BIN.Z");
if (!prslink_errors)
  prslink_module=Load("B:/PrsLinkProbe.BIN.Z");
"PrsLink compile %d\n",prslink_errors;
"PrsLink load %d\n",prslink_module!=NULL;
"PrsLink AOT DONE\n";
