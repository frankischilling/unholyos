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
  Check(doc.find("WARNING:")==doc.npos && doc.find("ERROR:")==doc.npos,
        "Unexpected diagnostic after global label resolution");
}
