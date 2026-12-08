U8 *compiler_trace_source=
  "#exe {if (!Echo(ON) && Echo(ON) && GetOption(OPTf_ECHO)) \"Echo set %d\\n\",6*7;};\n"
  "// Echo body BA82CFD\n"
  "#exe {if (Echo(OFF) && !GetOption(OPTf_ECHO)) \"Echo cleared %d\\n\",6*7;};\n"
  "// Echo quiet BE81CFA\n"
  "#exe {if (!Trace() && Trace(ON) && GetOption(OPTf_TRACE)) \"Trace set %d\\n\",6*7;};\n"
  "asm {\nTRACE_ASM_MARKER::\nMOV RAX,0x4C3D2E1F\nRET\n}\n"
  "public I64i CompilerTracedFn(I64i n) {\n"
  "  asm {\nMOV RDX,0x53718294\n}\n"
  "  return n+1;\n};\n"
  "#exe {if (Trace(OFF) && !GetOption(OPTf_TRACE)) \"Trace cleared %d\\n\",6*7;};\n"
  "public I64i CompilerQuietFn() {\n"
  "  asm {\nMOV RDX,0x46325374\n}\n"
  "  return 7;\n}\n";

I64 CompilerTraceChecks(U8 *text,Bool aot)
{
  I64 checks=0;
  if (StrMatch("Echo set 42",text) && StrMatch("Echo cleared 42",text))
    checks|=1;
  if (StrMatch("// Echo body BA82CFD",text) && !StrMatch("Echo quiet BE81CFA",text))
    checks|=2;
  if (StrMatch("Trace set 42",text) && StrMatch("Trace cleared 42",text))
    checks|=4;
  if (StrMatch("53718294",text) || StrMatch("94827153",text))
    checks|=8;
  if (!StrMatch("46325374",text) && !StrMatch("74533246",text))
    checks|=16;
  if (aot || StrMatch("4C3D2E1F",text) || StrMatch("1F2E3D4C",text))
    checks|=32;
  return checks;
}

I64 CompilerTraceCapture(Bool aot)
{
  CDoc *doc=DocNew,*old_put=Fs->put_doc;
  U8 *text,*error,*end;
  I64 checks,errs;
  Fs->put_doc=doc;
  if (aot)
    errs=Cmp("B:/CompilerTraceSource.HC",,"B:/CompilerTraceSource.BIN");
  else
    errs=ExeFile("B:/CompilerTraceSource.HC");
  Fs->put_doc=old_put;
  text=DocSave(doc);
  checks=CompilerTraceChecks(text,aot);
  if (checks!=0x3F || errs) {
    if (aot)
      FileWrite("B:/CompilerTraceAOT.DD",text,StrLen(text));
    else
      FileWrite("B:/CompilerTraceJIT.DD",text,StrLen(text));
  }
  if (errs && (error=StrMatch("ERROR",text))) {
    if (end=StrOcc(error,'\n'))
      *end=0;
    "%s\n",error;
  }
  Free(text);
  DocDel(doc);
  if (errs)
    return -1;
  return checks;
}

U0 CompilerTraceProbe()
{
  CBlkDev *ram;
  CHashFun *entry;
  I64 (*compiled)(I64 n);
  I64 jit=0,aot=0,executed=0;
  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=4095;
    BlkDevAdd(ram,,FALSE,TRUE);
  }
  if (FileWrite("B:/CompilerTraceSource.HC",compiler_trace_source,StrLen(compiler_trace_source))) {
    aot=CompilerTraceCapture(TRUE);
    jit=CompilerTraceCapture(FALSE);
    entry=HashFind("CompilerTracedFn",Fs->hash_table,HTT_FUN);
    if (entry) {
      compiled=entry->exe_addr;
      executed=compiled(41)==42;
    }
  }
  "Compiler trace %X %X %d DONE\n",jit,aot,executed;
}

CompilerTraceProbe;
