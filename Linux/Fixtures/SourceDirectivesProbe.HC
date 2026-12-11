I64 source_directive_checks;
U8 *source_directive_date,*source_directive_time;

U0 SourceDirectiveFields(U8 *file,U8 *dir,I64 line,I64 cmd,
	U8 *want_file,I64 want_line,I64 want_cmd,I64 bit)
{
  if (!StrCmp(file,want_file) && !StrCmp(dir,"B:/SourceMeta") &&
      line==want_line && cmd==want_cmd)
    source_directive_checks|=bit;
  else
    "Source metadata %s %s %d %d\n",file,dir,line,cmd;
}

U0 SourceDirectiveClock(U8 *date,U8 *time,I64 cmd)
{
  source_directive_date=StrNew(date);
  source_directive_time=StrNew(time);
  if (!cmd)
    source_directive_checks|=16;
}

U0 SourceDirectiveGenerated(U8 *file)
{
  if (!StrCmp(file,blkdev.tmp_filename))
    source_directive_checks|=128;
  else
    "Generated source metadata %s\n",file;
}

U0 SourceDirectiveProbe()
{
  CBlkDev *bd;
  CDate before,after;
  U8 *child=
    "SourceDirectiveFields(__FILE__,__DIR__,__LINE__,__CMD_LINE__,"
    "\"B:/SourceMeta/Child.HH\",1,1,2);\n"
    "#include \"B:/SourceMeta/Deep.HH\"\n";
  U8 *deep=
    "SourceDirectiveFields(__FILE__,__DIR__,__LINE__,__CMD_LINE__,"
    "\"B:/SourceMeta/Deep.HH\",1,0,4);\n";
  U8 *root=
    "\nSourceDirectiveFields(__FILE__,__DIR__,__LINE__,__CMD_LINE__,"
    "\"B:/SourceMeta/Root.HC\",2,1,1);\n"
    "#include \"B:/SourceMeta/Child.HH\"\n"
    "SourceDirectiveFields(__FILE__,__DIR__,__LINE__,__CMD_LINE__,"
    "\"B:/SourceMeta/Root.HC\",4,1,8);\n";
  U8 *module=
    "public I64 SourceDirectiveAOTResult() {\n"
    "return !StrCmp(__FILE__,\"B:/SourceMeta/Module.HC\") && "
    "!StrCmp(__DIR__,\"B:/SourceMeta\") && __LINE__==2 && !__CMD_LINE__;\n"
    "}\n";
  U8 *module_file="B:/SourceMeta/Module.HC",*project_file=module_file;
  U8 *project=
    "#include \"::/Kernel/KernelA.HH\"\n"
    "#include \"::/Compiler/CompilerA.HH\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,ON);}\n"
    "#include \"::/Kernel/KernelB.HH\"\n"
    "#include \"::/Kernel/KernelC.HH\"\n"
    "#include \"::/Compiler/CompilerB.HH\"\n"
    "#include \"::/Adam/AExts.HC\"\n"
    "#exe {Option(OPTf_EXTERNS_TO_IMPORTS,OFF);}\n"
    "#include \"B:/SourceMeta/Module.HC\"\n";
  U8 *date_before,*date_after,*time_before,*time_after;
  source_directive_checks=0;
  source_directive_date=source_directive_time=NULL;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1)
      return;
  }
  if (!IsDir("B:/SourceMeta"))
    DirMk("B:/SourceMeta");
  if (!FileWrite("B:/SourceMeta/Child.HH",child,StrLen(child)) ||
      !FileWrite("B:/SourceMeta/Deep.HH",deep,StrLen(deep)))
    return;

  ExePutS2(root,"B:/SourceMeta/Root.HC",CCF_CMD_LINE);
  ExePutS2("#exe {StreamPrint(\"SourceDirectiveGenerated(__FILE__);\\n;\\n\");};",
    "B:/SourceMeta/Generated.HC");
  before=Now;
  ExePutS2("SourceDirectiveClock(__DATE__,__TIME__,__CMD_LINE__);",
    "B:/SourceMeta/Clock.HC");
  after=Now;
  date_before=MStrPrint("%D",before);
  date_after=MStrPrint("%D",after);
  time_before=MStrPrint("%T",before);
  time_after=MStrPrint("%T",after);
  if (source_directive_date && source_directive_time &&
      (!StrCmp(source_directive_date,date_before) ||
       !StrCmp(source_directive_date,date_after)) &&
      (!StrCmp(source_directive_time,time_before) ||
       !StrCmp(source_directive_time,time_after) ||
       (!StrCmp(date_before,date_after) &&
	StrCmp(time_before,source_directive_time)<=0 &&
	StrCmp(source_directive_time,time_after)<=0)))
    source_directive_checks|=32;
  Free(source_directive_date);
  Free(source_directive_time);
  Free(date_before);
  Free(date_after);
  Free(time_before);
  Free(time_after);
  if (!FileFind("::/SourceDirectivesProbe.HC")) {
    project_file="B:/SourceMeta/Module.PRJ";
    if (!FileWrite(project_file,project,StrLen(project)))
      return;
  }
  if (FileWrite(module_file,module,StrLen(module)) &&
      !Cmp(project_file,,"B:/SourceMeta/Module.BIN.Z") &&
      Load("B:/SourceMeta/Module.BIN.Z",LDF_SILENT) &&
      CallExtStr("SourceDirectiveAOTResult"))
    source_directive_checks|=64;
  "Source directives %X DONE\n",source_directive_checks;
}

SourceDirectiveProbe;
