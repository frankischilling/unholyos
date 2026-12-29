// Kernel/StrScan.HC reads its argument words in place. A missing list
// reaches UndefinedDefine through DefineMatch and Define.
#ifaot
import I64 Size(U8 *files_find_mask="/*",U8 *fu_flags=NULL,I64 round_to=0);
import I64 FF(U8 *files_find_mask,U8 *fu_flags=NULL);
import I64 Zip(U8 *files_find_mask="*",U8 *fu_flags=NULL);
import I64 Unzip(U8 *files_find_mask="*.Z",U8 *fu_flags=NULL);
#endif

U8 *scan_utility_names[4]={"Size","FF","Zip","Unzip"};
U8 *scan_formats[6]={"StrPrint","CatPrint","MStrPrint","Print","PrintErr","PrintWarn"};
I64 scan_state,scan_frames,scan_raw,scan_prefix;

Bool ScanCaller(U8 *pc,U8 *name)
{
  I64 off;
  CHash *sym=FunSegFind(pc,&off);
  return sym && off>0 && !StrCmp(sym->str,name);
}

Bool ScanSavedStack(I64 k)
{
  U8 **p=Fs->except_callers;
  if (k>=38) {
    if (k!=40 && !ScanCaller(*p++,"UndefinedDefine")) return FALSE;
    if (k==38 && !ScanCaller(*p++,"Define")) return FALSE;
    if (k==39 && !ScanCaller(*p++,"DefineSub")) return FALSE;
    if (k!=41 && (!ScanCaller(*p++,"StrPrintJoin") ||
        !ScanCaller(*p++,"DefinePrint"))) return FALSE;
  } else if (k>=34) {
    if (!ScanCaller(*p++,"ScanFlags") ||
        !ScanCaller(*p++,scan_utility_names[k-34])) return FALSE;
  } else if (k==16 || k==21) {
    if (!ScanCaller(*p++,"ScanFlags")) return FALSE;
  } else if (k==6 || k>=17) {
    if (!ScanCaller(*p++,"UndefinedDefine")) return FALSE;
    if (k==18 || k>=28) {
      if (!ScanCaller(*p++,"DefineSub")) return FALSE;
    } else if (k==19) {
      if (!ScanCaller(*p++,"DefineCnt")) return FALSE;
    } else if (!ScanCaller(*p++,"Define")) return FALSE;
    if ((k==6 || k==20) && !ScanCaller(*p++,"DefineMatch")) return FALSE;
    if (k==6 && !ScanCaller(*p++,"StrScan")) return FALSE;
    if (k>=22 && (!ScanCaller(*p++,"StrPrintJoin") ||
        !ScanCaller(*p++,scan_formats[(k-22)%6]))) return FALSE;
  } else if (!ScanCaller(*p++,"StrScan")) return FALSE;
  return ScanCaller(*p++,"ScanRequest") && ScanCaller(*p,"ScanCallers");
}

// The catch still runs on the throw stack. Follow the saved frame pointers
// through the scan or lookup, the request and its caller.
Bool ScanRawStack()
{
  I64 i,*bp=Fs->except_rbp;
  for (i=0;i<TASK_EXCEPT_CALLERS;i++) {
    if (!ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    if (ScanCaller(bp[1],"ScanCallers")) return TRUE;
    bp=*bp;
  }
  return FALSE;
}

U0 ScanRequest(I64 kind)
{
  U8 out[STR_LEN],*missing="ST_SCAN_PROBE_MISSING";
  U8 *file="B:/ScanDoesNotExist.XYZ",*flags="+NotAFlag";
  I64 value=0,error=0,expect='Scan';
  U0 (*undefined)(U8 *);
  undefined=HashVal(HashFind("UndefinedDefine",Fs->hash_table,
                              HTT_FUN|HTT_EXPORT_SYS_SYM));
  StrCpy(out,"gpq");
  out[4]=0x5B;
  if (kind==16 || kind==21 || (kind>=34 && kind<=37)) expect='ScanFlag';
  else if (kind==40) expect='StrPrint';
  else if (kind==6 || kind>=17) expect='UndefDef';
  try {
    switch (kind) {
      case 0: StrScan("123",NULL); break;
      case 1: StrScan("123","%d"); break;
      case 2: StrScan("123","%*d"); break;
      case 3: StrScan("1.5","%3.*f"); break;
      case 4: StrScan("red","%z",&value); break;
      case 5: StrScan("red","%Z",&value); break;
      case 6: StrScan("red","%Z",&value,"ST_SCAN_PROBE_MISSING"); break;
      case 7: StrScan("abc","%s"); break;
      case 8: StrScan("abc","%c"); break;
      case 9: StrScan("abc","%C"); break;
      case 10: StrScan("ABC","%X"); break;
      case 11: StrScan("101","%b"); break;
      case 12: StrScan("1.5","%e"); break;
      case 13: StrScan("2/29/24","%D"); break;
      case 14: StrScan("123","%*d",3); break;
      case 15: StrScan("1.5","%3.*f",2); break;
      case 16: ScanFlags(&value,"A\0B\0","+z"); break;
      case 17: Define("ST_SCAN_PROBE_MISSING"); break;
      case 18: DefineSub(1,"ST_SCAN_PROBE_MISSING"); break;
      case 19: DefineCnt("ST_SCAN_PROBE_MISSING"); break;
      case 20: DefineMatch("1","ST_SCAN_PROBE_MISSING"); break;
      case 21: ScanFlags(&value,"B\0K\0","+B-Missing"); break;
      case 22: StrPrint(out,"v%S",missing); break;
      case 23: CatPrint(out,"v%S",missing); break;
      case 24: Free(MStrPrint("v%S",missing)); break;
      case 25: Print("v%S",missing); break;
      case 26: PrintErr("v%S",missing); break;
      case 27: PrintWarn("v%S",missing); break;
      case 28: StrPrint(out,"v%Z",1,missing); break;
      case 29: CatPrint(out,"v%Z",1,missing); break;
      case 30: Free(MStrPrint("v%Z",1,missing)); break;
      case 31: Print("v%Z",1,missing); break;
      case 32: PrintErr("v%Z",1,missing); break;
      case 33: PrintWarn("v%Z",1,missing); break;
      case 34: Size(file,flags); break;
      case 35: FF(file,flags); break;
      case 36: Zip(file,flags); break;
      case 37: Unzip(file,flags); break;
      case 38: DefinePrint("ST_SCAN_TEST","v%S",missing); break;
      case 39: DefinePrint("ST_SCAN_TEST","v%Z",1,missing); break;
      case 40: DefinePrint("ST_SCAN_TEST","v%d"); break;
      case 41: (*undefined)(missing); break;
    }
  } catch {
    error=Fs->except_ch;
    if (ScanRawStack) Bts(&scan_raw,kind);
    Fs->catch_except=TRUE;
  }
  if (error==expect && (kind!=21 || value==1)) Bts(&scan_state,kind);
  if (error==expect && ScanSavedStack(kind)) Bts(&scan_frames,kind);
  if (kind==22 && out[0]=='v' && out[1]=='p') scan_prefix|=1;
  if (kind==23 && out[3]=='v' && out[4]==0x5B) scan_prefix|=2;
  if (kind==28 && out[0]=='v' && out[1]=='p') scan_prefix|=4;
  if (kind==29 && out[3]=='v' && out[4]==0x5B) scan_prefix|=8;
}

U0 ScanCallers()
{
  I64 i;
  CHashDefineStr *sym;
  Bool quiet=Silent(TRUE);
  scan_state=scan_frames=scan_raw=scan_prefix=0;
  for (i=0;i<42;i++) ScanRequest(i);
  Silent(quiet);
  DefinePrint("ST_SCAN_TEST","entry%d",9);
  sym=HashFind("ST_SCAN_TEST",Fs->hash_table,HTT_DEFINE_STR);
  if (sym && sym->src_link && !StrNCmp(sym->src_link,"AD:0x",5) &&
      ScanCaller(Str2I64(sym->src_link+5,16),"DefinePrint") &&
      !StrCmp(Define("ST_SCAN_TEST"),"entry9")) scan_prefix|=16;
  if (sym) HashRemDel(sym,Fs->hash_table);
  "Scan callers %X %X %X %X DONE\n",scan_state,scan_frames,scan_raw,scan_prefix;
}
ScanCallers;
