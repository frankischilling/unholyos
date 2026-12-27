#pragma once

// DocSave writes the named RED and LTRED colors as palette indexes.
static void CheckCompilerDiagnostic(std::string_view &doc,std::string_view names,
                                    std::string_view message,bool error=false)
{
  const auto label=error ? " $FG,12$$BK,1$ERROR:$FG$$BK,0$ "sv
                         : " $FG,4$$BK,1$WARNING:$FG$$BK,0$ "sv;
  const auto pos=doc.find(label);
  if (pos==doc.npos || doc.find("WARNING:")<pos || doc.find("ERROR:")<pos ||
      !doc.substr(0,pos).ends_with(names) ||
      !doc.substr(pos+label.size()).starts_with(message))
    throw std::runtime_error("Expected compiler diagnostic from "+std::string(names)+
                             " for "+std::string(message));
  doc.remove_prefix(pos+label.size()+message.size());
}

static void CheckParserCallers(std::string_view doc)
{
  for (const auto *outer:{"&LexStmt2Bin","CmpJoin"}) {
    CheckCompilerDiagnostic(doc,"&LexWarn MemberAdd PrsVarLst PrsStmt","Duplicate type at ");
    for (int i=0;i<5;++i)
      CheckCompilerDiagnostic(doc,"&LexWarn ParenWarning PrsExpression2 PrsExpression",
                              "Unnecessary parenthesis ");
    CheckCompilerDiagnostic(doc,"&LexWarn AsmStoreNum PrsAsmInst PrsAsmBlk",
                            "could use I8 displacement at ");
    const auto ins=std::string("PrsAsmInst PrsAsmBlk PrsStmt ")+outer;
    CheckCompilerDiagnostic(doc,ins,"no size specified at A:/Warn.PRJ,0033");
    CheckCompilerDiagnostic(doc,ins,"no size specified at A:/Warn.PRJ,0038");
    CheckCompilerDiagnostic(doc,"AsmResolve AOTLocalsResolve PrsAsmBlk PrsStmt",
                            "could use I8 displacement at line:0025 ASM_PW_BRANCH @@near");
  }
  Check(doc.find("WARNING:")==doc.npos && doc.find("ERROR:")==doc.npos,
        "Unexpected parser diagnostic");
}

static void CheckDirectCallers(std::string_view doc)
{
  CheckCompilerDiagnostic(doc,"&LexWarn &ParenWarning &PCInner &PCOuter",
                          "Unnecessary parenthesis \"test\" ");
  CheckCompilerDiagnostic(doc,"&LexWarn &AsmStoreNum &PCInner &PCOuter",
                          "could use I8 displacement at \"test\" ");
  constexpr auto resolve="&AsmResolve &PCInner &PCOuter &ParserCallerProbe"sv;
  CheckCompilerDiagnostic(doc,resolve,"could use I8 displacement at line:0037 scope near");
  CheckCompilerDiagnostic(doc,resolve,"Branch out of range at line:0037 far",true);
  constexpr auto near="could use I8 displacement at line:0004 PC_NEXT PC_NEXT"sv;
  CheckCompilerDiagnostic(doc,"&AsmResolve AOTGlblsResolve CmpJoin &CmpBuf",near);
  CheckCompilerDiagnostic(doc,"&AsmResolve AOTGlblsResolve CmpJoin PrsStmt",near);

  CheckCompilerDiagnostic(doc,"&LexExcept MemberAdd PrsVarLst PrsStmt",
                          "Duplicate member at \"=\" ",true);
  CheckCompilerDiagnostic(doc,"&LexExcept MemberAdd PrsDotDotDot PrsVarLst",
                          "Duplicate member at \")\" ",true);
  CheckCompilerDiagnostic(doc,"&LexExcept MemberAdd PrsVarLst PrsClass",
                          "Duplicate member at \";\" ",true);
  CheckCompilerDiagnostic(doc,"&LexWarn &Lex CmpJoin &CmpBuf","Assert Failed \"I64i\" ");
  CheckCompilerDiagnostic(doc,"&LexExcept MemberAdd PrsVarLst PrsFunJoin",
                          "Duplicate member at \")\" ",true);
  constexpr auto brace="Missing '}' at \"INT:1\" "sv;
  constexpr auto chars="Char const limited to 8 chars at \"T:0\" "sv;
  CheckCompilerDiagnostic(doc,"&LexExcept PrsStreamBlk &Lex CmpJoin",brace,true);
  CheckCompilerDiagnostic(doc,"&LexExcept &Lex CmpJoin &CmpBuf",chars,true);
  CheckCompilerDiagnostic(doc,"&LexExcept &Lex CmpJoin &CmpBuf",
                          "Ident limited to STR_LEN chars at \"T:0\" ",true);
  CheckCompilerDiagnostic(doc,"&LexExcept PrsStreamBlk &Lex &ExePutS",brace,true);
  CheckCompilerDiagnostic(doc,"&LexExcept &Lex &ExePutS &PCDeclarations",chars,true);
  CheckCompilerDiagnostic(doc,"&LexWarn &Lex &ExePutS &PCDeclarations","Assert Failed \"I64\" ");
  CheckCompilerDiagnostic(doc,"UndefinedExtern &PCRef &PCPair &PCDeclarations",
                          "Undefined Extern\nat $LK,\"&PCRef+0x0010\",A=\"AD:0x",true);
  Check(doc.find("WARNING:")==doc.npos && doc.find("ERROR:")==doc.npos,
        "Unexpected parser or external diagnostic");
}

static void CheckLabelCallers(std::string_view doc)
{
  constexpr auto direct="&COCDel &LCDelete &LCQueue &LabelCallerProbe"sv;
  CheckCompilerDiagnostic(doc,direct,"Unused label lc_asm\n");
  CheckCompilerDiagnostic(doc,"&LexWarn &COCDel &LCDelete &LCQueue","Unused label at \"test\" ");
  CheckCompilerDiagnostic(doc,direct,"Undefined goto label lc_last\n",true);
  CheckCompilerDiagnostic(doc,"&LexExcept &COCDel &LCDelete &LCQueue",
                          "Undefined goto label at \"test\" ",true);

  constexpr auto del="&COCDel COCCompile PrsFun PrsGlblVarLst"sv;
  constexpr auto warn="&LexWarn &COCDel COCCompile PrsFun"sv;
  CheckCompilerDiagnostic(doc,del,"Unused label lc_free\n");
  CheckCompilerDiagnostic(doc,warn,"Unused label at in fun 'LCBad'.");
  CheckCompilerDiagnostic(doc,del,"Undefined goto label lc_y\n",true);
  CheckCompilerDiagnostic(doc,"&LexExcept &COCDel COCCompile PrsFun",
                          "Undefined goto label at \"T:0\" ",true);
  CheckCompilerDiagnostic(doc,"&LexExcept PrsStmt PrsStmt PrsFun",
                          "Duplicate goto label at \"lc_d\" ",true);
  for (const auto *name:{"lc_a","lc_b"}) {
    CheckCompilerDiagnostic(doc,del,std::string("Unused label ")+name+"\n");
    CheckCompilerDiagnostic(doc,warn,"Unused label at in fun 'LCGood'.");
  }
  const char *token="789AB";
  for (const auto *branch:{"PrsIf","PrsWhile","PrsDoWhile","PrsFor","PrsSwitch"})
    CheckCompilerDiagnostic(doc,std::string("&LexExcept PrsStmt ")+branch+" PrsStmt",
                            std::string("Expecting identifier at \"INT:")+*token+++"\" ",true);
  for (int i=0;i<2;++i)
    CheckCompilerDiagnostic(doc,"&LexWarn PrsStmt PrsTryBlk PrsStmt",
                            "Function should NOT return val in fun 'LCTry'.");
  CheckCompilerDiagnostic(doc,del,"Unused label unused2\n");
  CheckCompilerDiagnostic(doc,warn,"Unused label at in fun 'Invalid'.");
  CheckCompilerDiagnostic(doc,del,"Undefined goto label missing2\n",true);
  CheckCompilerDiagnostic(doc,"&LexExcept &COCDel COCCompile PrsFun",
                          "Undefined goto label at \"T:0\" ",true);
  Check(doc.find("WARNING:")==doc.npos && doc.find("ERROR:")==doc.npos,
        "Unexpected diagnostic after label checks");
}
