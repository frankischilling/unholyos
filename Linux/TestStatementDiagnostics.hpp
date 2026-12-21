#pragma once

#include "TestCompilerWarnings.hpp"

struct CStatementDiagnostic
{
  std::string_view source,message,token;
  std::string_view callers,recovery={};
};

static void VerifyStatementDiagnostics(CCharacterGraphicsTest &test)
{
  constexpr auto local="PrsExpression PrsVarLst PrsStmt";
  constexpr auto statement="PrsExpression PrsStmt &LexStmt2Bin";
  constexpr auto direct="PrsFunCall PrsUnaryTerm PrsExpression2";
  constexpr auto argument="PrsType PrsVarLst PrsFunJoin";
  constexpr CStatementDiagnostic cases[]{
      {"I64 DiagA I64 DiagB;", "Missing ';' at", "I64",
       "PrsGlblVarLst PrsStmt &LexStmt2Bin"},
      {"I64 DiagNeg[-2];", "Invalid array size at ", "]",
       "PrsArrayDims PrsType PrsGlblVarLst"},
      {"I64 DiagDim[2);", "Missing ']' at ", ")",
       "PrsArrayDims PrsType PrsGlblVarLst"},
      {"if 1 ;", "Expecting '(' at ", "INT:1",
       "PrsIf PrsStmt &LexStmt2Bin"},
      {"while (1 {;}", "Missing ')' at ", "{",
       "PrsWhile PrsStmt &LexStmt2Bin"},
      {"do {;} I64 DiagNext;", "Missing 'while' at", "I64",
       "PrsDoWhile PrsStmt &LexStmt2Bin"},
      {"do {;} while(0) {}", "Missing ';' at", "{",
       "PrsDoWhile PrsStmt &LexStmt2Bin"},
      {"for (;1) ;", "Missing ';' at", ")",
       "PrsFor PrsStmt &LexStmt2Bin"},
      {"switch (1) case 1: ;", "Expecting '{' at ", "case",
       "PrsSwitch PrsStmt &LexStmt2Bin"},
      {"switch[1) {case 1: ;}", "Missing ']' at ", ")",
       "PrsSwitch PrsStmt &LexStmt2Bin"},
      {"switch(1){case 1;}", "Expecting ':' at ", ";",
       "PrsSwitch PrsStmt &LexStmt2Bin"},
      {"try {;} {;}", "Missing 'catch' at", "{",
       "PrsTryBlk PrsStmt &LexStmt2Bin"},
      {"SDPair DiagPair=1;", "Expecting '{' at ", "INT:1",
       "PrsVarInit PrsVarInit2 PrsGlblInit"},
      {"U0 SDLabel(){again: ;again: ;}", "Duplicate goto label at ", "again",
       "PrsStmt PrsStmt PrsFun"},
      {"U0 SDColon(){missing;}", "Undefined identifier at ", ";",
       "PrsStmt PrsStmt PrsFun"},
      {"U0 SDHook(){I64 (*fn)()=123;}", "Invalid lval at ", "INT:7B",
       "PrsExpression2 PrsExpression PrsVarLst",local},
      {"U0 SDArg(){I64 (*fn)(I64 n)=123;}", "Expecting '.' at ", "n",
       "PrsOffsetOf PrsUnaryTerm PrsExpression2",local},
      {"U0 SDPtr(){U0 (*fn)()=&SDPtr;}", "Invalid lval at ", "&",
       "PrsExpression2 PrsExpression PrsVarLst",local},
      {"U0 SDRecord(){SDPair pair=123;}", "Invalid lval at ", "INT:7B",
       "PrsExpression2 PrsExpression PrsVarLst",local},
      {"Min(1 2);", "Expecting ',' at ", "INT:2",
       direct,statement},
      {"Max(1,2,3);", "Missing ')' at ", ",",
       direct,statement},
      {"Print(0 3);", "Expecting ',' at ", "INT:3",
       direct,statement},
      {"Print(0,1 4);", "Missing ')' at ", "INT:4",
       direct,statement},
      {"U0 SDArray(I64 a[2]){}", "No arrays in fun args at ", "[",
       "PrsArrayDims PrsType PrsVarLst"},
      {"U0 SDPtrArray(I64 (*f)(U8 a[3])){}", "No arrays in fun args at ", "[",
       "PrsArrayDims PrsType PrsVarLst"},
      {"U0 SDIndirect(){I64 (*f)(I64,I64);f(1 5);}", "Expecting ',' at ", "INT:5",
       "PrsFunCall PrsUnaryModifier PrsExpression2","PrsExpression PrsStmt PrsStmt"},
      {"U0 SDName(I64 7){}", "Expecting identifier at ", "INT:7",
       argument},
      {"U0 SDEnd(I64 x y){}", "Missing ';' at", "y",
       "PrsVarLst PrsFunJoin PrsFun"},
      {"U0 SDStar(I64 (f)){}", "Expecting '*' at ", "f",
       argument},
      {"U0 SDClose(I64 (*f()){}", "Missing ')' at ", "(",
       argument},
      {"U0 SDOpen(I64 (*f)){}", "Expecting '(' at ", ")",
       argument},
      {"U0 SDType(I64 x, y){}", "Expecting type at ", "y",
       "PrsVarLst PrsFunJoin PrsFun"},
      {"sizeof(SDPair.bad);", "Invalid member at ", "bad",
       "PrsSizeOf PrsUnaryTerm PrsExpression2",statement},
      {"if (1+) ;", "Missing expression at ", ")",
       "PrsUnaryTerm PrsExpression2 PrsExpression","PrsExpression PrsIf PrsStmt"},
      {"U0 SDStatic(){static SDPair pair=1;}", "Expecting '{' at ", "INT:1",
       "PrsVarInit PrsVarInit2 PrsStaticInit"},
      {"U0 SDWarn(){no_warn unknown;}", "Expecting local var at ", "unknown",
       "PrsNoWarn PrsStmt PrsStmt"},
      {"SDPair sda[1]={1};", "Expecting '{' at ", "INT:1",
       "PrsVarInit PrsVarInit2 PrsVarInit2"},
  };
  test.vm.ResetDeadline(test.reference ? 600s : 300s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.setup_ram_disk("sdbd", 'B', 511);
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

  // Restore the first screen column before printing the saved buffer address.
  const auto doc=test.save_diagnostic("statement-diagnostics.dd",true);
  std::string_view rest=doc;
  auto report=[&](std::string_view callers,std::string_view message,std::string_view token,
                  std::string_view link,std::string_view line) {
    CheckCompilerDiagnostic(rest,"&LexExcept "+std::string(callers),
                            std::string(message)+"\""+std::string(token)+"\" ",true);
    const auto row=rest.substr(0,rest.find('\n'));
    const auto source=row.find(line,row.find(link));
    if (source==row.npos)
      throw std::runtime_error("Missing diagnostic source link or line for "+std::string(link));
    rest.remove_prefix(source+line.size());
  };
  for (size_t i=0;i<std::size(cases);++i) {
    const auto &probe=cases[i];
    const auto link="FL:B:/SD"+std::to_string(i)+".HC,1";
    report(probe.callers,probe.message,probe.token,link,probe.source);
    if (!probe.recovery.empty())
      report(probe.recovery,"Compiler Parse Error at ",probe.token,link,probe.source);
  }
  CheckCompilerDiagnostic(rest,"PrsFun PrsGlblVarLst PrsStmt &LexStmt2Bin",
                          "Unused var\n $LK,\"FL:~/Tmp.DD.Z,1\"$ 'v' in 'SDVec'");
  report(cases[0].callers,"Missing ';' at","{","FL:T:/Demo/"+demo+",11",R"({10,"Name1"},)");
  report(cases[7].callers,cases[7].message,cases[7].token,"FL:B:/SD7.HC,1",cases[7].source);
  if (rest.find("ERROR:")!=rest.npos || rest.find("WARNING:")!=rest.npos)
    throw std::runtime_error("Unexpected compiler diagnostic after the AOT error");
  std::cout<<"HolyC diagnostics matched callers, colors, messages, tokens and source links\n";
}
