#pragma once

static void VerifyLanguageTemplates(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  const auto execute=[&](const char *name) {
    const auto path=std::string("::/Demo/Templates/")+name+(test.reference ? ".HC.Z" : ".HC");
    return "ExeFile(\""+path+"\");";
  };
  const auto wait_line=[&](std::string_view line) {
    const std::string error="Missing language template output "+std::string(line);
    return test.wait([&](const auto &cells) {
      const auto screen=test.visible(cells);
      for (size_t row=0;row<cells.size()/80;row++) {
        auto text=std::string_view(screen).substr(row*81+1,79);
        const auto first=text.find_first_not_of(' ');
        if (first!=text.npos && text.substr(first).starts_with(line))
          return true;
      }
      return false;
    },error.c_str());
  };
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/LanguageTemplatesProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/LanguageTemplatesProbe.HC");)");
  test.cmd("LanguageTemplateLexMeasure;");
  const std::regex result(R"((^|\n). *Language lexer 49152 (59D297C04133E325) ([0-9]+) DONE)");
  std::smatch match;
  std::string screen;
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,result);
  },"The lexer benchmark did not report the expected token count and checksum",1100);
  std::cout<<"Lexer checksum "<<match[2]<<" in "<<match[3]<<" us"<<std::endl;

  test.cmd("LanguageTemplatesMake;");
  wait_line("Language template files 42");
  test.cmd(execute("Lex1")+R"("Lexer loaded %d\n",6*7;)");
  wait_line("Lexer loaded 42");
  test.cmd(R"(MyRead("B:/LexInput.HC");"Lex template %d\n",6*7;)");
  const auto lex=test.visible(wait_line("Lex template 42"));
  std::ofstream(test.dir/"lex-template.txt")<<lex;
  constexpr std::string_view tokens[]{
      "256:IDENT:alpha_beta","258:I64:1234","259:CHAR:90","257:STR:word",
      "256:IDENT:inside_name","260:F64:4612811918334230528",
      "256:IDENT:next_name","256:IDENT:final_word"};
  size_t previous=0;
  for (auto token:tokens) {
    const auto found=lex.find(token,previous);
    Check(found!=lex.npos,"Lex1 missed a token from the nested include");
    previous=found+token.size();
  }
  test.snapshot("lex-template");

  test.cmd("LanguageTemplateRegistryBegin;");
  wait_line("Language registry ready 42");
  test.cmd(execute("Registry1")+R"("Registry template %d\n",6*7;)");
  test.key("spc");
  wait_line("Registry template 42");
  test.cmd(R"("Language registry score %d\n",ToI64(best_score*100);)");
  wait_line("Language registry score 4225");
  test.cmd("LanguageTemplateRegistryCheck;");
  wait_line("Language registry saved 1");
  std::cout<<"Lex1 reported nested-file tokens and Registry1 saved its floating-point score\n";
}
