// Compile the uploaded source with Terry A. Davis's compiler and headers.
I64 tracerecords_errors=-1;
U8 *tracerecords_module=NULL,*tracerecords_project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/TraceRecordsProbe.HC\"\n";
DocClear(,TRUE);
if (FileWrite("B:/TraceRecords.PRJ",tracerecords_project,StrLen(tracerecords_project)))
  tracerecords_errors=Cmp("B:/TraceRecords.PRJ",,"B:/TraceRecordsProbe.BIN.Z");
if (!tracerecords_errors)
  tracerecords_module=Load("B:/TraceRecordsProbe.BIN.Z");
"TraceRecords compile %d\n",tracerecords_errors;
"TraceRecords load %d\n",tracerecords_module!=NULL;
"TraceRecords AOT DONE\n";
