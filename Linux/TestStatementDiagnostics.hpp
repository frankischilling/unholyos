#pragma once

struct CStatementDiagnostic
{
  std::string_view source,message,token;
};

static void VerifyStatementDiagnostics(CCharacterGraphicsTest &test)
{
  constexpr CStatementDiagnostic cases[]{
      {"I64 DiagA I64 DiagB;", "Missing ';' at", "I64"},
      {"I64 DiagNeg[-2];", "Invalid array size at ", "]"},
      {"I64 DiagDim[2);", "Missing ']' at ", ")"},
      {"if 1 ;", "Expecting '(' at ", "INT:1"},
      {"while (1 {;}", "Missing ')' at ", "{"},
      {"do {;} I64 DiagNext;", "Missing 'while' at", "I64"},
      {"do {;} while(0) {}", "Missing ';' at", "{"},
      {"for (;1) ;", "Missing ';' at", ")"},
      {"switch (1) case 1: ;", "Expecting '{' at ", "case"},
      {"switch[1) {case 1: ;}", "Missing ']' at ", ")"},
      {"switch(1){case 1;}", "Expecting ':' at ", ";"},
      {"try {;} {;}", "Missing 'catch' at", "{"},
      {"SDPair DiagPair=1;", "Expecting '{' at ", "INT:1"},
      {"U0 SDLabel(){again: ;again: ;}", "Duplicate goto label at ", "again"},
      {"U0 SDColon(){missing;}", "Undefined identifier at ", ";"},
      {"U0 SDHook(){I64 (*fn)()=123;}", "Invalid lval at ", "INT:7B"},
      {"U0 SDArg(){I64 (*fn)(I64 n)=123;}", "Expecting '.' at ", "n"},
      {"U0 SDPtr(){U0 (*fn)()=&SDPtr;}", "Invalid lval at ", "&"},
      {"U0 SDRecord(){SDPair pair=123;}", "Invalid lval at ", "INT:7B"},
  };
  test.vm.ResetDeadline(300s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *sdbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("sdbd->max_blk=511;BlkDevAdd(sdbd,,0,1);");
  test.enter_setup("Drv('B');I64 dsz;U8 *dout;");
  test.enter_setup("class SDPair {I64 n;};");
  test.enter_setup("DocClear(,1);");
  auto write=[&](const std::string &name,std::string_view source) {
    test.enter_setup("FileWrite(\""+name+"\",\""+std::string(source)+"\\n\","+
                     std::to_string(source.size()+1)+");");
  };
  for (size_t i=0;i<std::size(cases);++i) {
    const auto file="SD"+std::to_string(i)+".HC";
    write(file,cases[i].source);
    // Long diagnostic lines can scroll the first columns out of view.
    test.enter_setup("\"        SD case "+std::to_string(i)+
                     " %d\\n\",ExeFile(\""+file+"\");");
    test.wait_text("SD case "+std::to_string(i)+" 0");
  }
  // The replayed subscript is past the array. Only compile this function.
  write("Vec.HC","U0 SDVec(){I64i v[2]=123;}");
  test.enter_setup(R"("        SD vec %d\n",Cmp("Vec.HC",,"VEC.BIN");)");
  test.wait_text("SD vec 0");
  const std::string demo=test.reference ? "GlblVars.HC.Z" : "GlblVars.HC";
  test.enter_setup("\"        SD demo %d\\n\",ExeFile(\"T:/Demo/"+demo+"\");");
  test.wait_text("SD demo 0");
  test.enter_setup(R"("        SD AOT %d\n",Cmp("SD7.HC",,"BAD.BIN");)");
  test.wait_text("SD AOT 1");
  test.enter_setup("I64 sdv[2]={19,23};");
  test.enter_setup(R"("        SD recovery %d %d\n",FileFind("BAD.BIN")==0,sdv[0]+sdv[1];)");
  test.wait_text("SD recovery 1 42");

  const auto doc=test.save_diagnostic("statement-diagnostics.dd");
  size_t next=0;
  auto report=[&](std::string_view message,std::string_view token,
                  std::string_view link,std::string_view line) {
    auto text=std::string(message)+"\""+std::string(token)+"\"";
    auto found=doc.find(text,next);
    auto file=doc.find(link,found);
    auto source=doc.find(line,file);
    if (found==doc.npos || file>=doc.find('\n',found) || source>=doc.find('\n',file))
      throw std::runtime_error("Missing diagnostic or source link for "+std::string(link));
    next=source+line.size();
  };
  for (size_t i=0;i<std::size(cases);++i) {
    const auto &probe=cases[i];
    const auto link="FL:B:/SD"+std::to_string(i)+".HC,1";
    report(probe.message,probe.token,link,probe.source);
    if (probe.message=="Invalid lval at " || probe.message=="Expecting '.' at ")
      report("Compiler Parse Error at ",probe.token,link,probe.source);
  }
  report("Missing ';' at","{","FL:T:/Demo/"+demo+",11",R"({10,"Name1"},)");
  report(cases[7].message,cases[7].token,"FL:B:/SD7.HC,1",cases[7].source);
  std::cout<<"HolyC declaration and statement diagnostics matched messages, tokens and source links\n";
}
