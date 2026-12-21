#pragma once

static void VerifyStackReuse(CCharacterGraphicsTest &test)
{
  // Choose a block whose end lies inside a 4 KiB page. Each size uses
  // a different free list, free_pag_hash or free_pag_hash2.
  test.enter_setup("I64 SGAddr(){return Fs->stk;}");
  test.enter_setup("I64 sgn,sgend,sggot;U8 *sga,*sgb,*sgtmp;");
  for (auto size:{0xE200,0x1000000}) {
    test.vm.ResetDeadline(90s);
    test.enter_setup("DocClear(,1);sgn="+std::to_string(size)+";");
    test.enter_setup("sga=MAlloc(sgn);sgb=MAlloc(sgn);");
    test.enter_setup("if(!((sga+MSize(sga))&4095)){sgtmp=sga;sga=sgb;sgb=sgtmp;}");
    test.enter_setup("sgend=sga+MSize(sga);");
    test.enter_setup("Free(sga);sggot=CallStkGrow(I64_MAX,sgn,&SGAddr);");
    test.cmd(R"("SG reuse %X %X %X\n",sga,sgend,sggot;Free(sgb);)");
    const auto [freed,end,stack]=test.addresses("SG reuse ",{1,1,1});
    std::cout<<"Stack request "<<size<<", freed "<<freed<<", end "<<end
             <<", stack "<<stack<<'\n';
    Check(end>=freed+sizeof(CTaskStk)+size && (end&4095),
          "Stack probe needs a matching block ending inside a 4 KiB page");
    Check(stack==freed,"CallStkGrow skipped the most recently freed matching block");
  }

  // A 1 GiB stack cannot fit on this 512 MiB guest.
  test.vm.ResetDeadline(90s);
  test.enter_setup("CTaskStk *sgbase=Fs->stk;I64 sgerr=0;");
  test.type_command("try {CallStkGrow(I64_MAX,0x40000000,&SGAddr);} "
                    "catch {sgerr=Fs->except_ch;Fs->catch_except=TRUE;}");
  test.wait_text("catch_except=TRUE;}");
  test.key("ret");
  test.cmd(R"("SG fail %d %d DONE\n",sgerr=='OutMem',Fs->stk==sgbase;)");
  test.wait_text("SG fail 1 1 DONE");
  std::cout<<"OutMem preserved the caller's stack\n";
}

static void VerifyStackGrowDemo(CCharacterGraphicsTest &test,bool reference)
{
  test.cmd(reference ?
      R"(DocClear(,1);ExeFile2("::/Demo/StkGrow.HC.Z");"Stack demo %X\n",0xD0AE;)" :
      R"(DocClear(,1);ExeFile2("::/Demo/StkGrow.HC");"Stack demo %X\n",0xD0AE;)");
  const auto output=test.visible(test.wait_text("Stack demo D0AE"));
  constexpr std::string_view depth="200000:200000";
  const size_t first=output.find(depth);
  const size_t second=first==std::string::npos ? first :
                      output.find(depth,first+depth.size());
  Check(second!=std::string::npos && output.find("200000:3E8",second)!=std::string::npos,
        "The original stack-growth demo's three recursion results differed");
  std::ofstream(test.dir/"stack-grow-demo.txt")<<output;
  VerifyStackReuse(test);
}
