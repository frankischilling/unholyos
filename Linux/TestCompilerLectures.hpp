#pragma once

static void VerifyMiniCompiler(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(100s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference) {
    test.upload(fs::absolute("Demo/Lectures/MiniCompiler.HC"),false,false);
    test.cmd(R"(DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"Mini done %d\n",6*7;)");
  } else
    test.cmd(R"(DocClear(,1);ExeFile("::/Demo/Lectures/MiniCompiler.HC");"Mini done %d\n",6*7;)");
  test.wait_text("operators +,-,* and /.");

  test.cmd("7+8*3");
  const auto first=test.visible(test.wait_text("Answer:31"));
  std::ofstream(test.dir/"mini-precedence.txt")<<first;
  const std::regex precedence(R"(480FAFC2 +IMUL2 +U64 RAX,U64 RDX[\s\S]*4803C2 +ADD +U64 RAX,U64 RDX)");
  Check(std::regex_search(first,precedence),"MiniCompiler.HC omitted the multiply or add");
  test.cmd("(48/6+2)*4-1");
  const auto second=test.visible(test.wait_text("Answer:39"));
  std::ofstream(test.dir/"mini-parentheses.txt")<<second;
  const std::regex parentheses(R"(48F7FB +IDIV +U64 RBX[\s\S]*4803C2 +ADD +U64 RAX,U64 RDX[\s\S]*480FAFC2 +IMUL2 +U64 RAX,U64 RDX[\s\S]*482BC2 +SUB +U64 RAX,U64 RDX)");
  Check(std::regex_search(second,parentheses),"MiniCompiler.HC omitted a parenthesized arithmetic operation");
  test.key("ret");
  test.wait_text("Mini done 42");
  std::cout<<"MiniCompiler.HC disassembled and evaluated two expressions\n";
}

static void VerifyAndNotMod(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(100s);
  if (test.reference) {
    test.upload(fs::absolute("Demo/Lectures/AndNotMod.HC"),false,false);
    test.cmd(R"(DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"Mod done %d\n",6*7;)");
  } else
    test.cmd(R"(DocClear(,1);ExeFile("::/Demo/Lectures/AndNotMod.HC");"Mod done %d\n",6*7;)");
  const auto terminal=test.visible(test.wait([](const auto &cells) {
    return CCharacterGraphicsTest::visible(cells).find("Mod done 42")!=std::string::npos;
  },"AndNotMod.HC did not return",1000));
  std::ofstream(test.dir/"and-not-mod.txt")<<terminal;
  for (const char *name:{"Remainder Version #1 Cycles","Remainder Version #2 Cycles"})
    Check(terminal.find(name)!=std::string::npos,"AndNotMod.HC omitted a timing report");
  std::cout<<"AndNotMod.HC reported both timings and returned\n";
}

static void VerifyFixedPoint(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(5min);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference) {
    test.upload(fs::absolute("Demo/Lectures/FixedPoint.HC"),false,false);
    test.cmd(R"(DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"FP end %d\n",6*7;)");
  } else
    test.cmd(R"(DocClear(,1);ExeFile("::/Demo/Lectures/FixedPoint.HC");"FP end %d\n",6*7;)");

  // Both loops run a billion iterations. Poll sparingly while TCG runs them.
  const auto deadline=std::chrono::steady_clock::now()+4min;
  auto lecture=test.visible(test.capture());
  while (lecture.find("FP end 42")==std::string::npos) {
    if (std::chrono::steady_clock::now()>=deadline)
      throw std::runtime_error("FixedPoint.HC did not return\n"+lecture);
    std::this_thread::sleep_for(250ms);
    lecture=test.visible(test.capture());
  }
  std::ofstream(test.dir/"fixed-point.txt")<<lecture;
  const std::regex sums(R"((Int|Float) Sum +:([0-9]+\.[0-9]+) Time: *([0-9]+\.[0-9]+)s)");
  constexpr const char *names[]{"Int","Float"};
  constexpr const char *expected[]{"2000000199.768690240","2000000225.656127040"};
  size_t i=0;
  for (auto m=std::sregex_iterator(lecture.begin(),lecture.end(),sums);
       m!=std::sregex_iterator();++m,++i) {
    std::cout<<(*m)[1]<<" sum "<<(*m)[2]<<" in "<<(*m)[3]<<" s\n";
    Check(i<std::size(expected) && (*m)[1]==names[i] && (*m)[2]==expected[i],
          "FixedPoint.HC produced a different sum");
  }
  Check(i==std::size(expected),"FixedPoint.HC omitted a sum");
  const std::regex words(R"(i\.u32\[0\] +=9ABCDEF0[\s\S]*i\.u32\[1\] +=12345678)");
  Check(std::regex_search(lecture,words),"FixedPoint.HC read a different 32-bit field");

  test.cmd(R"("FP code %X %X %X\n",&Main,MSize(&Main),&DoIt2;)");
  const auto [entry,size,next]=test.addresses("FP code ",{1,1,1});
  Check(entry!=next && size<=4096 && test.in_memory(entry,size),
        "Invalid FixedPoint.HC code bounds");
  CaptureCompilerMemory(test.vm,test.dir/"fixed-point-main.bin",entry,size);

  test.vm.ResetDeadline(90s);
  if (test.reference) {
    test.upload(fs::absolute("Demo/SubIntAccess.HC"),false,false);
    test.cmd(R"(DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"SI end %d\n",6*7;)");
  } else
    test.cmd(R"(DocClear(,1);ExeFile("::/Demo/SubIntAccess.HC");"SI end %d\n",6*7;)");
  const auto members=test.visible(test.wait_text("SI end 42"));
  std::ofstream(test.dir/"sub-int-access.txt")<<members;
  const std::regex fields(
      R"(q\.i16\[2\] +=FFFFFFFFFFFFBA98[\s\S]*q\.u8\[5\] +=00000000000000BA[\s\S]*q\.i32\[1\]\.u8\[2\] +=00000000000000DC[\s\S]*q\.i32\[0\]\.i8\[1\] +=0000000000000032)");
  Check(std::regex_search(members,fields),"SubIntAccess.HC read a different integer field");
  std::cout<<"SubIntAccess.HC read signed and unsigned fields of the original value\n";
}

static void VerifyFixedPointAdvanced(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  if (test.reference) {
    test.upload(fs::absolute("Demo/Lectures/FixedPointAdvanced.HC"),false,false);
    test.cmd(R"(DocClear(,1);Seed(1);ExePutS(cgprobe);Free(cgprobe);"Fixed done %d\n",6*7;)");
  } else
    test.cmd(R"(DocClear(,1);Seed(1);ExeFile("::/Demo/Lectures/FixedPointAdvanced.HC");"Fixed done %d\n",6*7;)");

  const auto terminal=test.visible(test.wait([](const auto &cells) {
    return CCharacterGraphicsTest::visible(cells).find("Fixed done 42")!=std::string::npos;
  },"FixedPointAdvanced.HC did not return",1000));
  std::ofstream(test.dir/"fixed-point-advanced.txt")<<terminal;
  const std::regex result(R"((Asm Float|Asm Fixed-Point|Float|Fixed-Point) Sum +:([0-9A-F]+))");
  // Stock TempleOS results with Seed(1) and the same QEMU CPU.
  constexpr const char *names[]{"Float","Fixed-Point","Asm Fixed-Point","Asm Float"};
  constexpr const char *sums[]{"FFFFED520513B6C7","FFFFED5204C77440",
                              "FFFFED5204C77440","FFFFED520513B6DA"};
  size_t i=0;
  for (auto m=std::sregex_iterator(terminal.begin(),terminal.end(),result);
       m!=std::sregex_iterator();++m,++i) {
    Check(i<std::size(sums) && (*m)[1]==names[i] && (*m)[2]==sums[i],
          "FixedPointAdvanced.HC produced a different sum");
    std::cout<<(*m)[1]<<" sum "<<(*m)[2]<<'\n';
  }
  Check(i==std::size(sums),"FixedPointAdvanced.HC omitted a sum");

  test.cmd("DocClear(,1);");
  test.cmd(R"(CHashFun *fp_fn=HashFind("Main",Fs->hash_table,HTT_FUN);)");
  test.cmd(R"(I64 fr_i=MemberFind("i",fp_fn)->reg,fr_d=MemberFind("d2",fp_fn)->reg;)");
  test.cmd(R"(I64 fr_s=MemberFind("sum",fp_fn)->reg,fr_t=MemberFind("tmp",fp_fn)->reg;)");
  test.cmd(R"("Regs fixed %d %d %d %d\n",fr_i,fr_d,fr_s,fr_t;)");
  const auto regs=test.visible(test.wait_text("fixed 12 6 13 32"));
  std::ofstream(test.dir/"fixed-point-registers.txt")<<regs;
}

static void VerifyCompilerLectures(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(110s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference) {
    test.upload(fs::absolute("Demo/Lectures/Optimization.HC"),false,false);
    test.cmd(R"(DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"Opt done %d\n",6*7;)");
  } else
    test.cmd(R"(ExeFile("::/Demo/Lectures/Optimization.HC");"Opt done %d\n",6*7;)");

  const auto timing=test.visible(test.wait([](const auto &cells) {
    return CCharacterGraphicsTest::visible(cells).find("Opt done 42")!=std::string::npos;
  },"Optimization.HC did not return",1000));
  std::ofstream(test.dir/"optimization.txt")<<timing;
  const std::regex stage(
      R"((Bad Code|Good Code #[1-3]) *\n.?Res:3200000040000000 Time: *([0-9]+\.[0-9]+))");
  const std::array<const char *,4> names{"Bad Code","Good Code #1","Good Code #2","Good Code #3"};
  size_t i=0;
  for (auto m=std::sregex_iterator(timing.begin(),timing.end(),stage);
       m!=std::sregex_iterator();++m,++i) {
    Check(i<names.size() && (*m)[1]==names[i],"Unexpected optimization lecture result");
    std::cout<<names[i]<<" took "<<(*m)[2]<<" s\n";
  }
  Check(i==names.size(),"The optimization lecture omitted a loop result");

  test.vm.ResetDeadline(110s);
  if (test.reference) {
    test.upload(fs::absolute("Demo/Lectures/NegDisp.HC"),false,false);
    test.cmd(R"(DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"Neg done %d\n",6*7;)");
  } else
    test.cmd(R"(DocClear(,1);ExeFile("::/Demo/Lectures/NegDisp.HC");"Neg done %d\n",6*7;)");

  const auto first=test.visible(test.wait_text("PRESS A KEY"));
  std::ofstream(test.dir/"positive-displacements.txt")<<first;
  test.key("spc");
  const auto second=test.visible(test.wait([](const auto &cells) {
    const auto screen=CCharacterGraphicsTest::visible(cells);
    const auto listing=screen.rfind("&OffsetDemo2");
    const auto pause=screen.rfind("PRESS A KEY");
    return listing!=std::string::npos && pause!=std::string::npos && listing<pause;
  },"NegDisp.HC did not reach its second listing"));
  std::ofstream(test.dir/"negative-displacements.txt")<<second;
  test.key("spc");
  test.wait_text("Neg done 42");
  const std::regex positive8(R"(LEA +U64 R[A-Z0-9]+,U64 20\[R[A-Z0-9]+\])");
  const std::regex disp8(R"(LEA +U64 R[A-Z0-9]+,U64 80\[R[A-Z0-9]+\])");
  Check(std::regex_search(first,positive8) && std::regex_search(second,disp8),
        "NegDisp.HC did not show the expected signed-byte LEA displacements");

  // The first listing stops at 34 instructions. A longer call sequence can
  // put its +128 member beyond that limit, so inspect the whole allocation.
  test.cmd(R"("NDP %X %X %X\n",&OffsetDemo1,MSize(&OffsetDemo1),&OffsetDemo2;)");
  const auto [entry,size,next]=test.addresses("NDP ",{1,1,1});
  Check(entry!=next && size<=1024 && test.in_memory(entry,size),
        "Invalid OffsetDemo1 code bounds");
  const auto bytes=CaptureCompilerMemory(test.vm,test.dir/"offset-demo-1.bin",entry,size);
  bool disp32=false;
  for (size_t i=0;i+7<=bytes.size();i++)
    if ((bytes[i]&0xF8)==0x48 && bytes[i+1]==0x8D && (bytes[i+2]&0xC0)==0x80) {
      const auto disp=i+3+((bytes[i+2]&7)==4);
      if (disp+4<=bytes.size() && ReadLE(bytes,disp,4)==128)
        disp32=true;
    }
  Check(disp32,"OffsetDemo1 did not encode +128 as a 32-bit LEA displacement");
  std::cout<<"NegDisp.HC showed both LEA displacement widths and returned\n";

  VerifyAndNotMod(test);
  VerifyFixedPointAdvanced(test);
}
