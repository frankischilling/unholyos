U8 *pass_trace_source=
  "#exe {PassTrace;\"Default mask %X\\n\",PassTrace(0);};\n"
  "public I64i PassTraceScoped() {\n"
  "  I64i x=3;\n"
  "  asm {\nMOV RDX,0x11335577\n};\n"
  "  #exe {\"Old mask %X\\n\",PassTrace(0x7FF);};\n"
  "  asm {\nMOV RDX,0x22446688\n};\n"
  "  x+=0x3456;\n"
  "  #exe {\"Saved mask %X\\n\",PassTrace(0);};\n"
  "  asm {\nMOV RDX,0x33779922\n};\n"
  "  return x-0x3456+39;\n"
  "}\n";
U8 *pass_trace_final_source=
  "public I64i PassTraceFinal() {\n"
  "  #exe {PassTrace(0x400);};\n"
  "  asm {\nMOV RDX,0x22334455\n};\n"
  "  #exe {PassTrace(0);};\n"
  "  return 41;\n"
  "}\n";

I64 PassTraceChecks(U8 *text)
{
  I64 checks=0,pass;
  U8 *marker,*line;
  if (StrMatch("Default mask 27D",text))
    checks|=1;
  if (StrMatch("Old mask 0",text) && StrMatch("Saved mask 7FF",text))
    checks|=2;
  for (pass=0;pass<=10;pass++) {
    marker=MStrPrint("Pass %d:",pass);
    line=StrMatch(marker,text);
    Free(marker);
    if (!line)
      break;
  }
  if (pass==11)
    checks|=4;
  if (StrMatch("IMM_I64",text))
    checks|=8;
  if (StrMatch("22446688",text) || StrMatch("88664422",text))
    checks|=16;
  if (!StrMatch("11335577",text) && !StrMatch("77553311",text))
    checks|=32;
  if (!StrMatch("33779922",text) && !StrMatch("22997733",text))
    checks|=64;
  return checks;
}

I64 PassTraceCapture(Bool aot,Bool final_only)
{
  CDoc *doc=DocNew,*old_put=Fs->put_doc;
  U8 *text;
  I64 checks,errs;
  Fs->put_doc=doc;
  if (aot)
    errs=Cmp("B:/PassTraceSrc.HC",,"B:/PassTraceSrc.BIN");
  else if (final_only)
    errs=ExeFile("B:/PassTraceLast.HC");
  else
    errs=ExeFile("B:/PassTraceSrc.HC");
  Fs->put_doc=old_put;
  text=DocSave(doc);
  if (final_only)
    checks=StrMatch("Pass 10:",text) && !StrMatch("Pass 0:",text) &&
           !StrMatch("Pass 9:",text) &&
           (StrMatch("22334455",text) || StrMatch("55443322",text));
  else
    checks=PassTraceChecks(text);
  if ((final_only && !checks) || (!final_only && checks!=0x7F) || errs) {
    if (aot)
      FileWrite("B:/PassTraceAOT.DD",text,StrLen(text));
    else
      FileWrite("B:/PassTraceJIT.DD",text,StrLen(text));
  }
  Free(text);
  DocDel(doc);
  if (errs)
    return -1;
  return checks;
}

U0 CompilerPassTraceProbe()
{
  CBlkDev *ram;
  CHashFun *entry;
  CHash *module_entry;
  I64 (*compiled)();
  I64 jit=0,aot=0,last=0,executed=0;
  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=4095;
    BlkDevAdd(ram,,FALSE,TRUE);
  }
  if (FileWrite("B:/PassTraceSrc.HC",pass_trace_source,StrLen(pass_trace_source)) &&
      FileWrite("B:/PassTraceLast.HC",pass_trace_final_source,StrLen(pass_trace_final_source))) {
    aot=PassTraceCapture(TRUE,FALSE);
    jit=PassTraceCapture(FALSE,FALSE);
    last=PassTraceCapture(FALSE,TRUE);
    entry=HashFind("PassTraceScoped",Fs->hash_table,HTT_FUN);
    if (entry) {
      compiled=entry->exe_addr;
      executed=compiled()==42;
    }
    if (Load("B:/PassTraceSrc.BIN",LDF_SILENT) &&
        (module_entry=HashFind("PassTraceScoped",Fs->hash_table,HTT_EXPORT_SYS_SYM))) {
      compiled=HashVal(module_entry);
      if (compiled()==42)
        executed|=2;
    }
  }
  "Compiler pass trace %X %X %d %d DONE\n",jit,aot,last,executed;
}

CompilerPassTraceProbe;
