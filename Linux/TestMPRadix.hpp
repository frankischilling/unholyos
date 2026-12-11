#pragma once

static void VerifyScaledIncDec(CCharacterGraphicsTest &test);

static void VerifyMPRadix(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.cmd("WinMax;AutoComplete(0);");
  if (std::getenv("SCALED_INC_DEC_ONLY")) {
    VerifyScaledIncDec(test);
    return;
  }
  if (test.reference)
    test.upload(fs::absolute("Demo/MultiCore/MPRadix.HC"),false,false);
  test.cmd("DocClear(,1);Seed(1);");
  if (test.reference)
    test.cmd(R"(ExePutS(cgprobe);Free(cgprobe);"MPRadix returned %d\n",6*7;)");
  else
    test.cmd(R"(ExeFile("::/Demo/MultiCore/MPRadix.HC");"MPRadix returned %d\n",6*7;)");

  const auto terminal=CCharacterGraphicsTest::visible(test.wait([](const auto &cells) {
    return CCharacterGraphicsTest::visible(cells).find("MPRadix returned 42")!=
           std::string::npos;
  },"MPRadix did not return",1000));
  std::ofstream(test.dir/"terminal.txt")<<terminal;
  const std::regex stage(
      R"(^.?(QSort|QSortU32|MP Radix QSortU32) *\n.?Time: *([0-9]+\.[0-9]+))",
      std::regex_constants::multiline);
  const std::regex row(R"(\b000000([0-7])0 ((?:[0-9A-F]{2} ){16}))");
  constexpr const char *names[]{"QSort","QSortU32","MP Radix QSortU32"};
  // The stock DVD's 128-byte dump with Seed(1).
  constexpr std::string_view expected=
      "1A 01 E9 BF F2 29 E9 BF DA 5A E9 BF 51 67 E9 BF "
      "96 76 E9 BF 9F 7E E9 BF 75 B8 E9 BF FB C3 E9 BF "
      "11 C7 E9 BF 26 EB E9 BF F3 14 EA BF 63 1C EA BF "
      "A0 1F EA BF 1D 20 EA BF 8C 2E EA BF FF 4A EA BF "
      "46 4D EA BF 79 58 EA BF F8 6D EA BF 86 72 EA BF "
      "79 7F EA BF F2 86 EA BF 2E 8E EA BF 8C 97 EA BF "
      "2E AC EA BF AD C3 EA BF 53 E2 EA BF 48 E6 EA BF "
      "F1 F2 EA BF 2C F8 EA BF CB 06 EB BF DC 0D EB BF ";
  size_t index=0;
  for (auto it=std::sregex_iterator(terminal.begin(),terminal.end(),stage);
       it!=std::sregex_iterator();++it,++index) {
    Check(index<std::size(names) && (*it)[1]==names[index],"Unexpected MPRadix sort stage");
    auto start=it->suffix().first;
    auto next=it;
    ++next;
    auto end=next==std::sregex_iterator() ? terminal.cend() : (*next)[0].first;
    auto rows=std::sregex_iterator(start,end,row);
    std::string dump;
    for (int i=0;i<8;i++,++rows) {
      Check(rows!=std::sregex_iterator() && (*rows)[1].str()[0]=='0'+i,
            "Incomplete MPRadix memory dump");
      dump+=(*rows)[2];
    }
    Check(dump==expected,"MPRadix memory dump differed from the seeded reference");
    std::cout<<names[index]<<" took "<<(*it)[2]<<" s\n";
  }
  Check(index==std::size(names),"MPRadix omitted a sort stage");

  if (std::getenv("QSORT_CODE")) {
    test.enter_setup("I64 qrsize=MSize(&QSortU32),qcsize=MSize(&Compare);");
    test.cmd(R"("QR %X %X %X\n",&QSortU32,&qrsize,&qrsize;)");
    const auto [qaddr,qsize,_q]=test.addresses("QR ",{1,8,8});
    const auto qlen=ReadPhysical<1>(test.vm,qsize)[0];
    Check(qlen && qlen<8192 && test.in_memory(qaddr,qlen),"Invalid QSortU32 code");
    CaptureCompilerMemory(test.vm,test.dir/"qsort-u32-code.bin",qaddr,qlen);
    test.cmd(R"("QC %X %X %X\n",&Compare,&qcsize,&qcsize;)");
    const auto [caddr,csize,_c]=test.addresses("QC ",{1,8,8});
    const auto clen=ReadPhysical<1>(test.vm,csize)[0];
    Check(clen && clen<8192 && test.in_memory(caddr,clen),"Invalid comparator code");
    CaptureCompilerMemory(test.vm,test.dir/"qsort-compare-code.bin",caddr,clen);
  }

  test.cmd("I64 *qp0;I64 qp1,qp2[12],qp_i;");
  test.cmd("I64 Qp(I64 *a,I64 *b){if(!qp0)qp0=b;if(b!=qp0)qp1=1;return *a-*b;}");
  test.cmd("for(qp_i=0;qp_i<12;qp_i++)qp2[qp_i]=qp_i*5%7;");
  test.cmd(R"(qp0=qp1=0;QSort(qp2,6,8,&Qp);"Pivot eight %d\n",qp1;)");
  test.cmd(R"(qp0=qp1=0;QSort(qp2,6,16,&Qp);"Pivot sixteen %d\n",qp1;)");
  const auto pivots=test.visible(test.wait_text("Pivot sixteen 0"));
  std::ofstream(test.dir/"pivots.txt")<<pivots;
  Check(std::regex_search(pivots,std::regex(R"(^.?Pivot eight 1 *$)",
        std::regex_constants::multiline)),
        "QSort reused the eight-byte pivot across recursive partitions");

  test.vm.ResetDeadline(70s);
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/QSort4Probe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/QSort4Probe.HC");)");
  const auto records=test.visible(test.wait_text("Sort4 21 562AC48327039BED 0 AB CD 351420"));
  std::ofstream(test.dir/"records.txt")<<records;
  VerifyScaledIncDec(test);
}

static void VerifyScaledIncDec(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.enter_setup("CBlkDev *sibd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("sibd->max_blk=511;BlkDevAdd(sibd,,0,1);Drv('B');");
  if (test.reference) {
    test.upload(fs::absolute("Linux/Fixtures/ScaledIncDecProbe.HC"),false,false);
    test.enter_setup(R"(FileWrite("SI.HC",cgprobe,StrLen(cgprobe));Free(cgprobe);)");
  } else {
    test.enter_setup(R"("SI copy %d\n",Copy("T:/ScaledIncDecProbe.HC","SI.HC");)");
    test.wait_text("SI copy 1");
  }
  test.enter_setup(R"(ExeFile("SI.HC");)");
  test.enter_setup("I64 sisize=MSize(&SIDiscard);");
  test.cmd(R"("SIADDR %X %X %X\n",&SIDiscard,&sisize,&sisize;)");
  const auto [saddr,ssize,_s]=test.addresses("SIADDR ",{1,8,8});
  const auto slen=ReadPhysical<1>(test.vm,ssize)[0];
  Check(slen && slen<4096 && test.in_memory(saddr,slen),"Invalid scaled increment code");
  const auto body=CaptureCompilerMemory(test.vm,test.dir/"scaled-inc-dec-code.bin",saddr,slen);
  test.enter_setup(R"("SI JIT %X DONE\n",SIProbe;)");
  test.wait_text("SI JIT 7F DONE");
  constexpr uint8_t add[]{0x48,0x83,0xC6,0x04};
  constexpr uint8_t subtract[]{0x48,0x83,0xC6,0xFC};
  Check(std::search(body.begin(),body.end(),std::begin(add),std::end(add))!=body.end() &&
        std::search(body.begin(),body.end(),std::begin(subtract),std::end(subtract))!=body.end(),
        "Scaled pointer increments did not update the register directly");
  test.enter_setup(R"("SI compile %d\n",Cmp("SI.HC",,"SI.BIN");)");
  test.wait_text("SI compile 0");
  test.enter_setup(R"(Load("SI.BIN",LDF_SILENT);)");
  test.enter_setup(R"("SI AOT %X DONE\n",CallExtStr("SIProbe");)");
  test.wait_text("SI AOT 7F DONE");
  std::cout<<"Scaled pointer JIT and AOT updates matched the stock instruction and result checks\n";
}
