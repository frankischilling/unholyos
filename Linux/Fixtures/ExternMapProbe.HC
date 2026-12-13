// PrsFunJoin in Terry A. Davis's Compiler/PrsStmt.HC keeps the extern
// record when the body arrives. The saved map should link to that body.
I64 ExternMapJIT()
{
  U8 *head="#help_index \"Earlier\"\n"
           "extern I64 JoinValue(I64 x);\n"
           "extern I64 JoinEmpty();\n"
           "I64 JoinCaller(I64 x) {return JoinValue(x)+JoinEmpty;}\n";
  U8 *body="#help_index \"Later\"\n"
           "I64 JoinValue(I64 x) {return x*3;}\n"
           "I64 JoinEmpty() {I64 y=5;return y;}\n";
  CHashFun *a,*b,*f;
  I64 res=0;
  if (!FileWrite("B:/JoinHead.HC",head,StrLen(head)) ||
      !FileWrite("B:/JoinBody.HC",body,StrLen(body))) return 0;
  ExeFile2("B:/JoinHead.HC");
  a=HashFind("JoinValue",Fs->hash_table,HTT_FUN);
  b=HashFind("JoinEmpty",Fs->hash_table,HTT_FUN);
  if (!a || !b) return 0;
  if (a->src_link && StrMatch("JoinHead.HC,2",a->src_link) &&
      a->idx && StrMatch("Earlier",a->idx)) res|=1;
  ExeFile2("B:/JoinBody.HC");
  f=HashFind("JoinValue",Fs->hash_table,HTT_FUN);
  if (a==f && b==HashFind("JoinEmpty",Fs->hash_table,HTT_FUN)) res|=2;
  if (!HashFind("JoinValue",Fs->hash_table,HTT_FUN,2) &&
      !HashFind("JoinEmpty",Fs->hash_table,HTT_FUN,2)) res|=4;
  if (f && f->src_link && StrMatch("JoinBody.HC,2",f->src_link) &&
      f->idx && StrMatch("Later",f->idx)) res|=8;
  if (a==f && a->dbg_info && b->dbg_info && a->arg_cnt==1 && !b->arg_cnt)
    res|=16;
  if (ExePutS("JoinCaller(7);")==26) res|=32;
  return res;
}

I64 ExternMapAOT(Bool reference_headers)
{
  U8 *src="extern I64 MapLater(I64 x);\n"
          "extern I64 MapLater(I64 x);\n"
          "extern I64 MapEmpty();\n"
          "public I64 MapJoinCall(I64 x) {return MapLater(x)+MapEmpty;}\n"
          "public I64 MapLater(I64 x) {return x+2;}\n"
          "public I64 MapEmpty() {return 9;}\n";
  U8 *prelude="",*project,*map,*p,*q;
  I64 res=0;
  if (reference_headers)
    prelude="#include \"::/Kernel/KernelA.HH\"\n";
  project=MStrPrint("%s#include \"B:/Joined.HC\"\n",prelude);
  Bool saved=FileWrite("B:/Joined.PRJ",project,StrLen(project))>0;
  Free(project);
  if (!saved || !FileWrite("B:/Joined.HC",src,StrLen(src)) ||
      Cmp("B:/Joined.PRJ","B:/Joined","B:/Joined.BIN.Z")) return 0;
  res|=1;
  map=FileRead("B:/Joined.MAP.Z");
  if (!map) return res;
  p=StrMatch("\"MapLater\"",map);
  q=StrMatch("\"MapEmpty\"",map);
  if (p && !StrMatch("\"MapLater\"",p+1)) res|=2;
  if (q && !StrMatch("\"MapEmpty\"",q+1)) res|=4;
  if (StrMatch("Joined.HC,5\",BI=",map) && StrMatch("Joined.HC,6\",BI=",map))
    res|=8;
  Free(map);
  if (Load("B:/Joined.BIN.Z",LDF_SILENT)) {
    res|=16;
    if (ExePutS("extern I64 MapJoinCall(I64 x);MapJoinCall(31);")==42) res|=32;
  }
  return res;
}

I64 ExternMapRetry()
{
  Bool silent=Silent(TRUE);
  I64 res=0;
  CHashFun *f;
  ExePutS2("extern I64 MapRetry(I64 x);"
           "I64 RetryCaller() {return MapRetry(33);}");
  f=HashFind("MapRetry",Fs->hash_table,HTT_FUN);
  try {
    ExePutS2("I64 MapRetry(I64 x) {return x+;}");
  } catch {
    Fs->catch_except=TRUE;
    res|=1;
  }
  Silent(silent);
  if (f && f==HashFind("MapRetry",Fs->hash_table,HTT_FUN) && f->arg_cnt==1)
    res|=2;
  ExePutS2("I64 MapRetry(I64 x) {return x+9;}");
  if (f==HashFind("MapRetry",Fs->hash_table,HTT_FUN) &&
      !HashFind("MapRetry",Fs->hash_table,HTT_FUN,2)) res|=4;
  if (ExePutS2("RetryCaller;")==42) res|=8;
  return res;
}

U0 ExternMapProbe(Bool reference_headers=FALSE)
{
  I64 jit=ExternMapJIT,aot=ExternMapAOT(reference_headers);
  "Joined functions %X %X %X DONE\n",jit,aot,ExternMapRetry;
}
