// Compile the same fixture from the test disc or the reference guest's RAM drive.
U0 DelimBuild()
{
  I64 errors=-1;
  U8 *project="B:/DocDelim.PRJ",*module="B:/DocDelim.BIN.Z",*src,
     *body="::/DocDelimiters.HC",*headers=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#include \"::/Adam/DolDoc/DocExt.HC\"\n";
  if (!FileFind(body))
    body="B:/DocDelimiters.HC";
#ifdef BootProbeProject
  headers="";
#endif
  src=MStrPrint("%s#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
        "extern U8 *DocLineRead(U8 *file,I64 line,CTask *task=NULL);\n"
        "extern U8 *DocLineWrite(U8 *file,I64 line,U8 *st);\n"
        "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
        "#include \"%s\"\n",headers,body);
  if (FileWrite(project,src,StrLen(src))) {
#ifdef BootProbeProject
    errors=BootProbeProject(project,,module);
#else
    errors=Cmp(project,,module);
#endif
  }
  Free(src);
  "Delimiters compile %d\n",errors;
  if (!errors)
    Load(module,LDF_SILENT);
}
DelimBuild;
