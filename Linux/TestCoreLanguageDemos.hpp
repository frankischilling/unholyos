#pragma once

static void VerifyKeyboardLookup(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(150s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.cmd(R"("Keys %s\n","bookkeeperOOoo__++!!";)");
  test.wait_text_at_column("Keys bookkeeperOOoo__++!!",1);
  test.cmd("U64 kh=14695981039346656037;I64 kc,kf;");
  test.cmd("for(kf=0;kf<16;kf++)for(kc=-1;kc<=256;kc++)kh="
           "(kh^Char2ScanCode(kc,kf<<9))*1099511628211;");
  test.cmd(R"("KMAP %016X\n",kh;)");
  test.wait_text_at_column("KMAP 68BEFF70893F586B",1);
  test.upload("Linux/Fixtures/KeyTablesProbe.HC",true,true,true);
  test.wait_text_at_column("Key tables 7F A6D815D7FA8A2544 DONE",1);
  std::cout<<"Key tables 7F A6D815D7FA8A2544 DONE\n";

  test.cmd("F64 kt;I64 ksum=0;");
  test.cmd(R"(kt=tS;for(kc=0;kc<400000;kc++)ksum+=Char2ScanCode(kc&255,(kc&15)<<9);kt=tS-kt;)");
  test.cmd(R"("KMAPTIME %d %d\n",ToI64(kt*1000000),ksum;)");
  const auto output=test.visible(test.wait_text_at_column("KMAPTIME ",1));
  const auto result=output.find("\n KMAPTIME ");
  Check(result!=std::string::npos,"Missing keyboard lookup timing");
  Check(output.find("1542006609",result)!=std::string::npos,"Keyboard lookup benchmark sum differs");
  std::cout<<output.substr(result+2,output.find('\n',result+1)-result-2)<<'\n';

  test.cmd(R"("KBITS %X %X %X\n",&Fs->draw_it,kbd.down_bitmap,kbd.down_bitmap2;)");
  const auto [draw,merged,distinct]=test.addresses("KBITS ",{8,32,32});
  const auto old_draw=ReadPhysical<1>(test.vm,draw)[0];
  const auto pressed=[&](uint64_t bitmap) {
    return (ReadPhysical<1>(test.vm,bitmap)[0]>>0x17)&1;
  };
  test.cmd(test.reference ?
      R"(ExeFile("T:/Demo/KeyBitMap.HC.Z");"Bitmap done %d\n",6*7;)" :
      R"(ExeFile("T:/Demo/KeyBitMap.HC");"Bitmap done %d\n",6*7;)");
  test.wait_text("Press and hold");
  KeyboardKey(test.vm,"i",true);
  test.wait([&](const auto &) {
    return pressed(merged) && pressed(distinct) &&
           ReadPhysical<1>(test.vm,draw)[0]!=old_draw;
  },"KeyBitMap did not see the held key and start drawing");
  test.snapshot("key-bitmap-held");
  KeyboardKey(test.vm,"i",false);
  test.wait_text_at_column("Bitmap done 42",1);
  Check(!pressed(merged) && !pressed(distinct) &&
        ReadPhysical<1>(test.vm,draw)[0]==old_draw,
        "KeyBitMap did not clear both key bits and restore the draw callback");
}

static void VerifyCoreLanguageDemos(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.cmd("I64 dsz;U8 *dout;");
  // Keep the command and its marker visible even if a long diagnostic
  // scrolls the document while the demo is running.
  test.cmd(R"(U0 LangDone(){DocPut->line_start_col=0;"Language done %d\n",6*7;})");
  auto run=[&](const char *name) {
    test.cmd("DocClear(,1);0;");
    const auto file=std::string("::/Demo/")+name+(test.reference?".HC.Z":".HC");
    test.enter_setup("ExeFile(\""+file+"\");LangDone;");
  };
  auto done=[&]() {
    return test.visible(test.wait_text_at_column("Language done 42",1));
  };

  run("CompileDemo");
  done();
  const auto compiled=test.save_diagnostic("compile-demo.dd");
  constexpr auto results=
      "Compile \"2+Cos(\xE3)\"\nres=   1.0000\n"
      "Compile \"1;2+4\"\nres=   1.0000\nres=   6.0000\n"
      "Compile \"glbl=1;glbl*2;glbl/3;Sin(glbl)\"\n"
      "res=   1.0000\nres=   2.0000\nres=   0.3333\nres=   0.8415\n"
      "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\nLanguage done 42\n";
  Check(compiled.find(results)!=std::string::npos,("CompileDemo output differs\n"+compiled).c_str());
  std::cout<<"CompileDemo evaluated seven expressions and ran the ExePrint loop\n";

  run("DateTime");
  const auto date=done();
  const std::regex date_line(R"([A-Z][a-z]{2} [0-9]{2}/[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2})");
  const std::regex date_fields(R"(Hour:[0-9]{2} Minute:[0-9]{2} Second:[0-9]{2})");
  const std::regex day(R"(Day Name:[A-Z][a-z]{2})"),month(R"(Month Name:[A-Z][a-z]{2})");
  Check(std::regex_search(date,date_line) && std::regex_search(date,date_fields) &&
        std::regex_search(date,day) && std::regex_search(date,month),
        ("DateTime output differs\n"+date).c_str());

  run("Directives");
  done();
  const auto directives=test.save_diagnostic("directives.dd");
  const std::regex fields(R"inst(Date\t:[0-9]{2}/[0-9]{2}/[0-9]{2}\nTime\t:[0-9]{2}:[0-9]{2}:[0-9]{2}\n)inst");
  const std::string file=test.reference?"Directives.HC.Z":"Directives.HC";
  Check(std::regex_search(directives,fields) &&
        directives.find("File\t:T:/Demo/"+file+"\nDir\t:T:/Demo\nLine\t:7\nCmdLine\t:0\n")!=
            std::string::npos,("Directives location differs\n"+directives).c_str());
  const std::regex inst(
      R"inst(Inst1\t:\$LK,"&Directives\+0x0087",A="AD:0x([0-9A-F]+)"\$:([0-9A-F]{8})\n)inst"
      R"inst(Inst2\t:\$LK,"&Directives\+0x00AD",A="AD:0x([0-9A-F]+)"\$:([0-9A-F]{8})\n)inst");
  std::smatch links;
  auto address=[&](int i) { return std::stoull(links[i].str(),nullptr,16); };
  Check(std::regex_search(directives,links,inst) &&
        address(1)==address(2)+11 && address(3)==address(4)+11 && address(3)==address(1)+38,
        ("Directives instruction links differ\n"+directives).c_str());

  run("NullCase");
  const auto cases=done();
  size_t at=0;
  for (const char *label:{"Zero","One","Two","Three","Ten","Eleven"}) {
    const auto pos=cases.find(label,at);
    Check(pos!=std::string::npos,("Missing switch case "+std::string(label)+"\n"+cases).c_str());
    at=pos+std::char_traits<char>::length(label);
  }

  run("SubSwitch");
  const auto sub_switch=done();
  Check(sub_switch.find("Zero [One] Two [Three] Four [Five]")!=std::string::npos,
        ("SubSwitch output differs\n"+sub_switch).c_str());

  run("ParenWarn");
  done();
  const auto warnings=test.save_diagnostic("paren-warn.dd");
  const std::regex warning(
      R"warn(Unnecessary parenthesis "([^"]+)" [^\n]*A="FL:T:/Demo/ParenWarn\.HC(?:\.Z)?,([0-9]+)")warn");
  constexpr std::pair<const char *,const char *> expected[]{
      {";","6"},{";","8"},{"(","9"},{";","10"},{";","14"}};
  auto found=std::sregex_iterator(warnings.begin(),warnings.end(),warning);
  const auto end=std::sregex_iterator();
  for (const auto &[token,line]:expected) {
    Check(found!=end && (*found)[1]==token && (*found)[2]==line,
          ("ParenWarn token or source link differs\n"+warnings).c_str());
    ++found;
  }
  Check(found==end,"ParenWarn produced extra warnings");

  run("Define");
  test.wait_text("Spanish(y or n)?");
  test.key("y");
  test.wait_text("Salida (Si or No)?");
  test.type("sI");
  test.key("ret");
  done();

  run("Exceptions");
  test.wait_text("1 (y or n)?");
  test.key("y");
  test.wait_text("Caught in D2");
  test.wait_text("3 (y or n)?");
  test.key("n");
  done();

  run("Exceptions");
  test.wait_text("1 (y or n)?");
  test.key("n");
  test.wait_text("2 (y or n)?");
  test.key("y");
  const auto caught=done();
  auto inner=caught.find("D2 hndlr");
  auto outer=caught.find("Demo hndlr",inner);
  Check(inner!=std::string::npos && outer!=std::string::npos &&
        caught.find("Caught in D2")==std::string::npos,
        ("Nested exception did not reach the outer catch\n"+caught).c_str());
  run("RandDemo");
  test.wait_text("PRESS A KEY");
  test.key("spc");
  test.wait_text("deterministic, non-timer random numbers");
  test.wait_text("PRESS A KEY");
  test.key("spc");
  done();
  const auto random=test.save_diagnostic("rand-demo.dd");
  const std::regex number(R"(([0-4]): (-?[0-9]+))");
  constexpr int expected_random[]{
      124,23424,-12667,-30952,-30528,
      32681,22646,32508,-16491,-6467,
      124,23424,-12667,-30952,-30528
  };
  size_t sample=0;
  for (auto value=std::sregex_iterator(random.begin(),random.end(),number);value!=end;++value) {
    Check(std::stoi((*value)[1])==int(sample%5) &&
          (sample>=std::size(expected_random) || std::stoi((*value)[2])==expected_random[sample]),
          ("RandDemo sequence differs\n"+random).c_str());
    ++sample;
  }
  Check(sample==25,("RandDemo did not print five sequences\n"+random).c_str());

  run("Print");
  const auto printed=done();
  for (const char *line:{"123.45679M","123,456.8K","12.345000000000K",
                         "xxxxxxxxxxxxxxxxxxxxxxxxx","yyyyyyyyyyyyyyyyyyyyyyyyy","zzzz"})
    Check(printed.find(line)!=std::string::npos,("Print demo output differs\n"+printed).c_str());

  run("MemDemo");
  done();
  const auto memory=test.save_diagnostic("mem-demo.dd");
  for (const char *line:{"heap_hash[10/8]","heap_hash[3F8/8]","free_pag_hash[400/512]",
                         "free_pag_hash[1FE00/512]","free_pag_hash2[11] 0000000000020400",
                         "free_pag_hash2[3F] 8000000000000400"})
    Check(memory.find(line)!=std::string::npos,("MemDemo bucket output differs\n"+memory).c_str());

  run("MsgLoop");
  test.wait_text("<ESC> to Exit");
  test.key("a");
  test.wait_text("CMD:02 ARG1:00000061");
  test.wait_text("CMD:03 ARG1:00000061");
  test.key("esc");
  const auto messages=done();
  Check(messages.find("CMD:02 ARG1:0000001B")!=std::string::npos,
        ("MsgLoop did not report Escape\n"+messages).c_str());

  test.enter_setup(R"("SCODES %X %X %X\n",&Fs->draw_it,&winmgr.updates,Fs;)");
  const auto screen_addresses=test.addresses("SCODES ");
  const auto draw=screen_addresses[0],updates=screen_addresses[1];
  const auto original_draw=ReadPhysical<1>(test.vm,draw)[0];
  run("ScrnCodes");
  test.wait([&](const CCharacterGraphicsTest::Cells &cells) {
    constexpr size_t cols=80,rows=60,last=30;
    constexpr uint32_t white_on_black=0xF00;
    for (size_t y=0;y+last<rows;y++)
      for (size_t x=0;x+last<cols;x++) {
        const auto offset=y*cols+x;
        if (cells[offset]!=(white_on_black|0) || cells[offset+2]!=(white_on_black|1))
          continue;
        size_t code=2;
        while (code<256 &&
               cells[offset+2*((code/16)*cols+code%16)]==(white_on_black|code))
          ++code;
        if (code==256)
          return true;
      }
    return false;
  },"ScrnCodes did not draw the complete white-on-black grid");
  Check(ReadPhysical<1>(test.vm,draw)[0]!=original_draw,"ScrnCodes did not install its callback");
  const auto before=ReadPhysical<1>(test.vm,updates)[0];
  const auto start=Clock::now();
  std::this_thread::sleep_for(2s);
  const auto sampled=ReadPhysical<1>(test.vm,updates)[0]-before;
  const std::chrono::duration<double> elapsed=Clock::now()-start;
  std::cout<<"ScrnCodes "<<sampled/elapsed.count()<<" window updates/s\n";
  test.key("spc");
  done();
  Check(ReadPhysical<1>(test.vm,draw)[0]==original_draw,"ScrnCodes did not restore its callback");

  std::cout<<"Original demos ran date formatting, implicit switch cases, parentheses warnings, "
              "localized input, nested catches, and seeded random sequences\n";
}
