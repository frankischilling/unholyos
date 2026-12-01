// Based on PrsFun and PrsNoWarn in Terry A. Davis's Compiler/PrsStmt.HC.
U8 *local_warning_source=
  "U0 NWUnused(I64i spare){}\n"
  "U0 NWSuppress(I64i first){I64i second;no_warn first,second;}\n"
  "I64i NWUsed(I64i active){no_warn active;return active;}\n"
  "U0 NWAnonymous(I64i){}\n"
  "#exe {Option(OPTf_WARN_UNUSED_VAR,OFF);};\n"
  "U0 NWDisabled(I64i quiet){}\n"
  "I64i NWStill(I64i active){no_warn active;return active;}\n"
  "#exe {Option(OPTf_WARN_UNUSED_VAR,ON);};\n"
  "I64i NWRead(I64i value){return NWUsed(value)+NWStill(0);}\n";
if (FileWrite("Warn.PRJ",local_warning_source,StrLen(local_warning_source)))
  "WW %X\n",1;
