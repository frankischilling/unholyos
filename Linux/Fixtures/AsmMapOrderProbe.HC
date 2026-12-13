// In Terry A. Davis's Compiler/PrsExp.HC and Compiler/Asm.HC a global
// label enters its hash bucket at first use. Each AC/BA pair collides.
Bool AsmMapPair(U8 *map,U8 *first,U8 *second)
{
  U8 *a=StrMatch(first,map),*b=StrMatch(second,map);
  return a && b && a<b && !StrMatch(first,a+1) && !StrMatch(second,b+1);
}

I64 AsmMapOrderChecks()
{
  U8 *src="asm {\n"
          "_ORDER_AC:: DU8 7;\n"
          "_ORDER_BA:: DU8 9;\n"
          "DU32 _EARLY_AC-_ORDER_AC;\n"
          "}\n"
          "asm { _EARLY_BA:: DU8 13; }\n"
          "asm { _EARLY_AC:: DU8 17; }\n";
  U8 *map,*start,*end;
  I64 res=0;
  if (!FileWrite("B:/AsmOrder.HC",src,StrLen(src)) ||
      Cmp("B:/AsmOrder.HC","B:/AsmOrder","B:/AsmOrder.BIN.Z"))
    return 0;
  res|=1;
  map=FileRead("B:/AsmOrder.MAP.Z");
  if (!map) return res;
  if (AsmMapPair(map,"_ORDER_BA","_ORDER_AC")) res|=2;
  if (AsmMapPair(map,"_EARLY_BA","_EARLY_AC")) res|=4;
  if (StrMatch("AsmOrder.HC,7",map) && !StrMatch("AsmOrder.HC,4",map)) res|=8;
  Free(map);
  if (!Load("B:/AsmOrder.BIN.Z",LDF_SILENT)) return res;
  start=HashVal(HashFind("_ORDER_AC",Fs->hash_table,HTT_EXPORT_SYS_SYM));
  end=HashVal(HashFind("_EARLY_AC",Fs->hash_table,HTT_EXPORT_SYS_SYM));
  if (start && end && *start==7 && start[1]==9 && *end==17) res|=16;
  if (start && end && *(start+2)(U32 *)==end-start) res|=32;
  return res;
}

U0 AsmMapOrderProbe()
{
  "Assembly map %X DONE\n",AsmMapOrderChecks;
}
