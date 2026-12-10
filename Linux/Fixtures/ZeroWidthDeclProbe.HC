I64 width_result;

Bool ZeroWidthCompile(U8 *source)
{
  Bool okay=FALSE,old_silent=Silent(TRUE);
  width_result=0;
  try {
    ExePutS2(source);
    okay=TRUE;
  } catch {
    Fs->catch_except=TRUE;
  }
  Silent(old_silent);
  return okay && width_result;
}

U0 ZeroWidthDeclProbe()
{
  I64 checks=0;
  if (ZeroWidthCompile("class CWidthEmpty {}; width_result=sizeof(CWidthEmpty)==0;"))
    checks|=1;
  if (ZeroWidthCompile("class CWidthMarkers { U8 a; CWidthEmpty marker; U16 b; };"
        "width_result=sizeof(CWidthMarkers)==3 && offset(CWidthMarkers.marker)==1 &&"
        "offset(CWidthMarkers.b)==1;"))
    checks|=2;
  if (ZeroWidthCompile("class CWidthDerived:CWidthEmpty { U16 word; };"
        "width_result=sizeof(CWidthDerived)==2 && offset(CWidthDerived.word)==0;"))
    checks|=4;
  if (ZeroWidthCompile("U0 width_global; I0 width_globals[3];"
        "width_result=sizeof(width_global)==0 && sizeof(width_globals)==0 &&"
        "&width_global!=0 && &width_globals!=0;"))
    checks|=8;
  if (ZeroWidthCompile("I64 WidthLocals(){I64 noreg n=42; U0 marker;"
        "return sizeof(marker)==0 && (&marker)(I64)==(&n)(I64) && n==42;}"
        "width_result=WidthLocals;"))
    checks|=16;
  if (ZeroWidthCompile("CWidthEmpty width_empty; "
        "I64 WidthEmptyLocal(){I64 noreg n=42; CWidthEmpty e;"
        "return sizeof(e)==0 && (&e)(I64)==(&n)(I64) && n==42;}"
        "width_result=sizeof(width_empty)==0 && &width_empty!=0 && WidthEmptyLocal;"))
    checks|=32;
  if (ZeroWidthCompile("I64 WidthIndexed(){U8 byte; U0 *p=&byte;"
        "return (&p[5])(I64)==p(I64);}"
        "width_result=WidthIndexed;"))
    checks|=64;
  if (ZeroWidthCompile("I64 WidthVoidUpdates(){U8 b; U0 *p=&b; U0 *q=p;"
        "return (p++)==q && (++p)==q && (p--)==q && (--p)==q && p==q;}"
        "width_result=WidthVoidUpdates;"))
    checks|=256;
  if (ZeroWidthCompile("I64 WidthClassUpdates(){U8 b; CWidthEmpty *p=&b,*q=p;"
        "return (p++)==q && (++p)==q && (p--)==q && (--p)==q && p==q;}"
        "width_result=WidthClassUpdates;"))
    checks|=512;
  if (ZeroWidthCompile("I64 WidthMemoryUpdates(){U8 b; U0 *p=&b,**q=&p; U0 *r=p;"
        "return ((*q)++)==r && (++(*q))==r && ((*q)--) ==r && (--(*q))==r && p==r;}"
        "width_result=WidthMemoryUpdates;"))
    checks|=1024;
  if (ZeroWidthCompile("I64 WidthUpdateCarry(I0 noreg *p){I64 up,down;"
        "asm { STC } p++; up=GetRFlags&1;"
        "asm { CLC } --p; down=GetRFlags&1; return up && !down;}"
        "width_result=WidthUpdateCarry(0x1000);"))
    checks|=4096;
  CBlkDev *bd;
  U8 *module="class CWidthModuleEmpty {};\nU0 width_aot_mark;\n"
        "CWidthModuleEmpty width_aot_empty;\n"
        "public I64i WidthModuleCheck(){\nI64i n=42;\nCWidthModuleEmpty e;\n"
        "static U0 marker;\n"
        "return sizeof(width_aot_mark)==0 && sizeof(width_aot_empty)==0 &&"
        "sizeof(marker)==0 && &marker!=0 && &width_aot_mark!=0 &&"
        "&width_aot_empty!=0 && (&e)(I64i)==(&n)(I64i) && n==42;\n}\n"
        "public I64i WidthModuleUpdates(){U8 b; CWidthModuleEmpty *p=&b,*q=p;"
        "return (p++)==q && (++p)==q && (p--)==q && (--p)==q && p==q;}\n";
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  try {
    if (FileWrite("B:/WidthAOT.HC",module,StrLen(module)) &&
        !Cmp("B:/WidthAOT.HC",,"B:/WidthAOT.BIN.Z") &&
        Load("B:/WidthAOT.BIN.Z",LDF_SILENT) &&
        CallExtStr("WidthModuleCheck")==1) {
      checks|=128;
      if (CallExtStr("WidthModuleUpdates")==1)
        checks|=2048;
    }
  } catch {
    Fs->catch_except=TRUE;
  }
  "Zero width %X DONE\n",checks;
}

ZeroWidthDeclProbe;
