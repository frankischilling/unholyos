#pragma once

#include <initializer_list>

static void VerifyStaticInitializers(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *slbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("slbd->max_blk=511;BlkDevAdd(slbd,,0,1);Drv('B');");
  test.enter_setup("I64 dsz;U8 *dout;");
  test.enter_setup("U8 *slsrc=CAlloc(256);");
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
  write("PAD.HC",{"I64 SLPad(I64 i){static U8 a[3]={13,21,34};",
                  "return (&a)(U8 *)[i];}"});
  test.enter_setup("sys_var_init_val=165;sys_var_init_flag=1;ExeFile(\"PAD.HC\");");
  test.enter_setup("sys_var_init_flag=slflag;sys_var_init_val=slval;");
  command(R"("SL JIT %d %d %d\n",SLPad(2),SLPad(3),SLPad(7);)","SL JIT 34 165 165");

  write("STAT.HC",{"public I64i SLAddr(I64i i){",
                   "static U8 a[3]={13,21,34},z[],b=56;",
                   "if(i==0)return &a;if(i==1)return &z;return &b;}",
                   "public I64i SLText(I64i i){",
                   R"(static U8 *p=\"parity\";if(i)return p;return &p;})"});
  command(R"("SL cmp %d\n",Cmp("STAT.HC",,"STAT.BIN");)","SL cmp 0");
  test.enter_setup(R"(Load("STAT.BIN");)");
  test.enter_setup(R"(CHash *slex=HashFind("SLAddr",Fs->hash_table,HTT_EXPORT_SYS_SYM);)");
  test.enter_setup("I64 s0,s1,s2;");
  test.enter_setup(R"(s0=CallExtStr("SLAddr",0);s1=CallExtStr("SLAddr",1);)");
  test.enter_setup(R"(s2=CallExtStr("SLAddr",2);)");
  command(R"("SL layout %d %d %d\n",s1-s0,s2-s1,HashVal(slex)>s2;)","SL layout 8 0 1");
  command(R"("SL bytes %d %d %d\n",s0(U8 *)[2],s0(U8 *)[7],s2(U8 *)[0];)","SL bytes 34 0 56");
  test.enter_setup(R"(I64 sltext=CallExtStr("SLText",1);)");
  test.enter_setup(R"(I64 slslot=CallExtStr("SLText",0);)");
  command(R"("SL text %d %s\n",sltext-slslot,sltext;)","SL text 8 parity");
  test.enter_setup("Free(slsrc);");

  test.save_diagnostic("static-initializers.dd");
  std::cout<<"HolyC local statics matched JIT padding and AOT declaration layout\n";
}
