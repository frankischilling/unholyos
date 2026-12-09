#pragma once

#include <initializer_list>

static void VerifyStaticInitializers(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(300s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *slbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("slbd->max_blk=511;BlkDevAdd(slbd,,0,1);Drv('B');");
  test.enter_setup("I64 dsz;U8 *dout;");
  test.enter_setup("U8 *slsrc=CAlloc(512);");
  auto write=[&](std::string_view name,
                 std::initializer_list<std::string_view> lines) {
    test.enter_setup("*slsrc=0;");
    for (auto line:lines)
      test.enter_setup("CatPrint(slsrc,\""+std::string(line)+"\\n\");");
    test.enter_setup("FileWrite(\""+std::string(name)+"\",slsrc,StrLen(slsrc));");
  };
  auto command=[&](std::string_view line,std::string_view answer) {
    test.enter_setup(line);
    test.wait_text(answer);
  };

  test.enter_setup("U8 slflag=sys_var_init_flag,slval=sys_var_init_val;");
  write("PAD.HC",{"public interrupt static I64i SLPadBase=0;",
                  "static I64 SLPad(I64 i){",
                  "static U8 a[3]={13,21,34};",
                  "return SLPadBase+(&a)(U8 *)[i];}"});
  test.enter_setup("sys_var_init_val=165;sys_var_init_flag=1;ExeFile(\"PAD.HC\");");
  test.enter_setup("sys_var_init_flag=slflag;sys_var_init_val=slval;");
  command(R"("SL JIT %d %d %d\n",SLPad(2),SLPad(3),SLPad(7);)","SL JIT 34 165 165");
  test.enter_setup(R"(CHash *slpad=HashFind("SLPadBase",Fs->hash_table,HTT_GLBL_VAR);)");
  command(R"("SL static %d\n",!!slpad && !(slpad->type&HTF_PUBLIC);)","SL static 1");

  write("STAT.HC",{"public I64i SLAddr(I64i i){",
                   "static U8 a[3]={13,21,34},z[],b=56;",
                   "if(i==0)return &a;if(i==1)return &z;return &b;}",
                   "public I64i SLText(I64i i){",
                   R"(static U8 *p[2]={\"parity\",\"abc\"};)",
                   "if(i<2)return p[i];return &p;}"});
  command(R"("SL cmp %d\n",Cmp("STAT.HC",,"STAT.BIN");)","SL cmp 0");
  test.enter_setup(R"(Load("STAT.BIN");)");
  test.enter_setup(R"(CHash *slex=HashFind("SLAddr",Fs->hash_table,HTT_EXPORT_SYS_SYM);)");
  test.enter_setup("I64 s0,s1,s2;");
  test.enter_setup(R"(s0=CallExtStr("SLAddr",0);s1=CallExtStr("SLAddr",1);)");
  test.enter_setup(R"(s2=CallExtStr("SLAddr",2);)");
  command(R"("SL layout %d %d %d\n",s1-s0,s2-s1,HashVal(slex)>s2;)","SL layout 8 0 1");
  command(R"("SL bytes %d %d %d\n",s0(U8 *)[2],s0(U8 *)[7],s2(U8 *)[0];)","SL bytes 34 0 56");
  test.enter_setup(R"(I64 sltext=CallExtStr("SLText",0);)");
  test.enter_setup(R"(I64 slnext=CallExtStr("SLText",1);)");
  test.enter_setup(R"(I64 slslot=CallExtStr("SLText",2);)");
  command(R"("SL text %d %s\n",sltext-slslot,sltext;)","SL text 16 parity");
  command(R"("SL next %d %s\n",slnext-sltext,slnext;)","SL next 7 abc");
  test.save_diagnostic("static-initializers.dd",true);

  write("GLOB.HC",{"static U8 ga=1,gb=2;U16i gc=3;U32i gd=4;U64i ge=5;",
                   "U8 gz[],gf=6;",
                   R"(U8 *gs=\"abc\";U8 gg=7;)",
                   "static I64i SLSum(){return ga+gb+gc+gd+ge+gf+gg;}",
                   "static public I64i SLGlobals(){",
                   "if(&gb-&ga!=1 || &gz!=&gf)return 1;",
                   "if(((&gc)(I64i)&1)||((&gd)(I64i)&3))return 2;",
                   "if(((&ge)(I64i)&7)||((&gs)(I64i)&7))return 3;",
                   "if(gs!=(&gs)(U8 *)+8 || &gg!=gs+4)return 4;",
                   "return SLSum;}"});
  command(R"("SL glob cmp %d\n",Cmp("GLOB.HC",,"GLOB.BIN");)","SL glob cmp 0");
  test.enter_setup(R"(Load("GLOB.BIN");)");
  command(R"("SL globals %d\n",CallExtStr("SLGlobals");)","SL globals 28");
  command(R"("SL export %d\n",CallExtStr("SLSum");)","SL export 28");
  test.enter_setup("Free(slsrc);");

  test.save_diagnostic("aot-global-layout.dd",false,"DocPut","SLD ");
  std::cout<<"HolyC initializers matched JIT padding and AOT storage layout\n";
}
