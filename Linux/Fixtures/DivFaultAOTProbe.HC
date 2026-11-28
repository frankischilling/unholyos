// Compile and load the same source used by the direct divide-fault test.
U0 DivFaultAOTRun()
{
  CBlkDev *bd;
  U8 *source="::/DivFaultProbe.HC";
  U8 *project=
      "#include \"::/Kernel/KernelA.HH\"\n"
      "#include \"::/Compiler/CompilerA.HH\"\n"
      "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
      "#include \"::/Kernel/KernelB.HH\"\n"
      "#include \"::/Kernel/KernelC.HH\"\n"
      "#include \"::/Compiler/CompilerB.HH\"\n"
      "#include \"::/Adam/AExts.HC\"\n"
      "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
      "#include \"B:/DivFaultProbe.HC\"\n";
  I64 errors;
  Bool loaded=FALSE;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1)
      return;
  }
  if (!FileFind(source)) {
    source="B:/DivFaultAOT.PRJ";
    if (!FileWrite(source,project,StrLen(project)))
      return;
  }
  errors=Cmp(source,,"B:/DivFaultProbe.BIN.Z");
  "Divide fault AOT compile %d\n",errors;
  if (!errors)
    loaded=!!Load("B:/DivFaultProbe.BIN.Z",LDF_SILENT);
  "Divide fault AOT load %d\n",loaded;
}

DivFaultAOTRun;
