#pragma once

#include "../Adam/Menu.hpp"
#include "../Compiler/CompilerA.hpp"
#include "../HomeSys.hpp"
#include "KernelB.hpp"

struct CDocHexResult;

// Native C++ entries for the compiler imports in Kernel/Kernel.PRJ.
struct CCompilerImports
{
  decltype(&::AsmHashLoad) AsmHashLoad;
  decltype(&::LexStmt2Bin) LexStmt2Bin;
  decltype(&::ExePutS) ExePutS;
  decltype(&::ClassMemberLstDel) ClassMemberLstDel;
  decltype(&::CmpAsmHashLoad) CmpAsmHashLoad;
  decltype(&::LexSourceInit) LexSourceInit;
  decltype(&::LexSourceDel) LexSourceDel;
  int64_t (*Lex)(CCmpState &state);
  decltype(&::LexTypedExpression2Bin) LexTypedExpression2Bin;
  decltype(&::MemberMetaDataCpp) MemberMetaDataCpp;
  decltype(&::AsmHashFind) AsmHashFind;
  decltype(&::CmpAsmHashNew) CmpAsmHashNew;
  decltype(&::LexAttachDoc) LexAttachDoc;
  decltype(&::LexRaw) LexRaw;
  decltype(&::LexExpression2Bin) LexExpression2Bin;
  decltype(&::ExeFile) ExeFile;
  decltype(&::LexExceptReport) LexExceptReport;
  const CCmpGlbls *cmp;
  void (*EdCodeToolsCpp)(CDoc *doc);
  void (*DocSpriteResourceCpp)(CDoc *doc);
  void (*DocKeyCommandCpp)(int64_t ch, int64_t sc);
  void (*DocPlainToggleCpp)(CDoc *doc, bool entry);
  char *(*DocPickNameCpp)(bool directory);
  void (*EdInsWidgetWizCpp)(CDoc *doc);
  decltype(&::MakeAdam) MakeAdam;
  CDocHexResult (*DocRecalcHexCpp)(CDoc *,CDocEntry *,int32_t,int32_t,uint32_t,bool,bool);
  void (*DocHexXYCpp)(CDoc *);
  void (*EdHexInsCpp)(CDoc *,uint8_t);
  void (*DocDump)(CDoc *,int64_t);
  decltype(&::MakeHome) MakeHome;
  decltype(&::CmpCtrlNew) CmpCtrlNew;
  decltype(&::CmpCtrlDelCpp) CmpCtrlDelCpp;
  decltype(&::ExeCmdLineRun) ExeCmdLineRun;
  decltype(&::MenuParseCpp) MenuParseCpp;
};

static_assert(sizeof(CCompilerImports) == 272);
static_assert(offsetof(CCompilerImports, AsmHashLoad) == 0);
static_assert(offsetof(CCompilerImports, LexStmt2Bin) == 8);
static_assert(offsetof(CCompilerImports, ExePutS) == 16);
static_assert(offsetof(CCompilerImports, ClassMemberLstDel) == 24);
static_assert(offsetof(CCompilerImports, CmpAsmHashLoad) == 32);
static_assert(offsetof(CCompilerImports, LexSourceInit) == 40);
static_assert(offsetof(CCompilerImports, LexSourceDel) == 48);
static_assert(offsetof(CCompilerImports, Lex) == 56);
static_assert(offsetof(CCompilerImports, LexTypedExpression2Bin) == 64);
static_assert(offsetof(CCompilerImports, MemberMetaDataCpp) == 72);
static_assert(offsetof(CCompilerImports, AsmHashFind) == 80);
static_assert(offsetof(CCompilerImports, CmpAsmHashNew) == 88);
static_assert(offsetof(CCompilerImports, LexAttachDoc) == 96);
static_assert(offsetof(CCompilerImports, LexRaw) == 104);
static_assert(offsetof(CCompilerImports, LexExpression2Bin) == 112);
static_assert(offsetof(CCompilerImports, ExeFile) == 120);
static_assert(offsetof(CCompilerImports, LexExceptReport) == 128);
static_assert(offsetof(CCompilerImports, cmp) == 136);
static_assert(offsetof(CCompilerImports, EdCodeToolsCpp) == 144);
static_assert(offsetof(CCompilerImports, DocSpriteResourceCpp) == 152);
static_assert(offsetof(CCompilerImports, DocKeyCommandCpp) == 160);
static_assert(offsetof(CCompilerImports, DocPlainToggleCpp) == 168);
static_assert(offsetof(CCompilerImports, DocPickNameCpp) == 176);
static_assert(offsetof(CCompilerImports, EdInsWidgetWizCpp) == 184);
static_assert(offsetof(CCompilerImports, MakeAdam) == 192);
static_assert(offsetof(CCompilerImports, DocRecalcHexCpp) == 200);
static_assert(offsetof(CCompilerImports, DocHexXYCpp) == 208);
static_assert(offsetof(CCompilerImports, EdHexInsCpp) == 216);
static_assert(offsetof(CCompilerImports, DocDump) == 224);
static_assert(offsetof(CCompilerImports, MakeHome) == 232);
static_assert(offsetof(CCompilerImports, CmpCtrlNew) == 240);
static_assert(offsetof(CCompilerImports, CmpCtrlDelCpp) == 248);
static_assert(offsetof(CCompilerImports, ExeCmdLineRun) == 256);
static_assert(offsetof(CCompilerImports, MenuParseCpp) == 264);
static_assert(sizeof(CExeResult) == 24 && offsetof(CExeResult, value) == 0 &&
              offsetof(CExeResult, exception) == 8 &&
              offsetof(CExeResult, okay) == 16 &&
              offsetof(CExeResult, parse_error) == 17);

extern "C" const CCompilerImports *compiler_imports;
bool CompilerImportsPublish(const CCompilerImports &imports);

// Imports supplied by Adam's DolDoc implementation.
struct CDocImports
{
  uintptr_t DocUnlock, DocBottom, DocGetStr2, PopUpPickLst;
  void (*DocPrintPartialData)(CDoc *doc,const char *text);
};

extern CDocImports doc_imports;
bool DocImportsBind(CHashTable *table);
