#pragma once

#include "TestBootJobHeaders.hpp"

// Terry A. Davis's CompilerB.HH declarations bind to the following definitions.
namespace CompilerHeaders {
constexpr JobHeaders::CBinding bindings[]{
    {"LexPutToken","CExcept.HC.Z,1","Compiler/Lex",FF_RET1,1,true},
    {"LexPutLine","CExcept.HC.Z,22","Compiler/Lex",FF_RET1,2,true},
    {"LexPutPos","CExcept.HC.Z,50","Compiler/Lex",FF_RET1,1,true},
    {"LexWarn","CExcept.HC.Z,65","Compiler/Lex",FF_RET1,2,true},
    {"LexExcept","CExcept.HC.Z,81","Compiler/Lex",FF_RET1,2,true},
    {"HashEntrySize","CHash.HC.Z,1","Hash/System",FF_RET1,1,true},
    {"HashEntrySize2","CHash.HC.Z,33","Hash/System",FF_RET1,1,true},
    {"HashTableSize2","CHash.HC.Z,72","Hash/System",FF_RET1,1,true},
    {"LexStmt2Bin","CMain.HC.Z,1","Compiler/Lex",FF_RET1,3,true},
    {"Cmp","CMain.HC.Z,419","Compiler;Cmd Line (Typically)",FF_RET1,4,false},
    {"ExePutS","CMain.HC.Z,571","Compiler",FF_RET1,4,true},
    {"ExePrint","CMain.HC.Z,605","Compiler",FF_DOT_DOT_DOT,1,true},
    {"ExeFile","CMain.HC.Z,614","Compiler",FF_RET1,2,true},
    {"RunFile","CMain.HC.Z,625","Compiler",FF_DOT_DOT_DOT,2,true},
    {"ExePutS2","CMain.HC.Z,631","Compiler",FF_RET1,3,true},
    {"ExePrint2","CMain.HC.Z,648","Compiler",FF_DOT_DOT_DOT,1,true},
    {"ExeFile2","CMain.HC.Z,657","Compiler",FF_RET1,2,true},
    {"RunFile2","CMain.HC.Z,667","Compiler",FF_DOT_DOT_DOT,2,true},
    {"StreamExePrint","CMain.HC.Z,673","Compiler/Directive",FF_DOT_DOT_DOT,1,true},
    {"Option","CMisc.HC.Z,1","Compiler/Directive",FF_RET1,2,true},
    {"GetOption","CMisc.HC.Z,6","Compiler/Directive",FF_RET1,1,true},
    {"LastFun","CMisc.HC.Z,48","Compiler",FF_RET1|FF__EXTERN,2,true},
    {"PassTrace","CMisc.HC.Z,50","Compiler/Directive",FF_RET1,1,true},
    {"Trace","CMisc.HC.Z,58","Compiler/Directive",FF_RET1,1,true},
    {"Echo","CMisc.HC.Z,63","Compiler/Directive",FF_RET1,1,true},
    {"StreamPrint","CMisc.HC.Z,68","Compiler/Directive",FF_DOT_DOT_DOT,1,true},
    {"StreamDir","CMisc.HC.Z,82","Compiler/Directive",0,0,false},
    {"LexD2I32","CMisc.HC.Z,91","Compiler/Lex",FF_RET1,2,true},
    {"LexD3I32","CMisc.HC.Z,107","Compiler/Lex",FF_RET1,2,true},
    {"CmpCtrlNew","Lex.HC.Z,28","Compiler/Lex",FF_RET1,3,true},
    {"CmpCtrlDel","Lex.HC.Z,58","Compiler/Lex",FF_RET1,1,true},
    {"CmpCtrlSize","Lex.HC.Z,70","Compiler/Lex",FF_RET1,1,true},
    {"LexGetChar","Lex.HC.Z,107","Compiler/Lex",FF_RET1,1,true},
    {"LexSkipEol","Lex.HC.Z,264","Compiler/Lex",FF_RET1,1,true},
    {"LexFirstRem","Lex.HC.Z,271","Compiler/Lex",FF_RET1,3,true},
    {"LexAttachDoc","Lex.HC.Z,325","Compiler/Lex",FF_RET1,6,true},
    {"Lex","Lex.HC.Z,441","Compiler/Lex",FF_RET1,1,true},
    {"LexPush","LexLib.HC.Z,12","Compiler/Lex",FF_RET1,1,true},
    {"LexPopRestore","LexLib.HC.Z,23","Compiler/Lex",FF_RET1,1,true},
    {"LexPopNoRestore","LexLib.HC.Z,38","Compiler/Lex",FF_RET1,1,true},
    {"MemberMetaData","LexLib.HC.Z,45","Compiler/Lex",FF_RET1,2,true},
    {"MemberMetaFind","LexLib.HC.Z,56","Compiler/Lex",FF_RET1,2,true},
    {"MemberFind","LexLib.HC.Z,67","Compiler/Lex",FF_RET1,2,true},
    {"MemberClassBaseFind","LexLib.HC.Z,87","Compiler/Lex",FF_RET1,2,false},
    {"MemberLstDel","LexLib.HC.Z,183","Compiler/Lex",FF_RET1,1,false},
    {"ClassMemberLstDel","LexLib.HC.Z,209","Compiler/Lex",FF_RET1,1,false},
    {"LexExtStr","LexLib.HC.Z,248","Compiler/Lex",FF_RET1,3,true},
    {"OptClassFwd","OptLib.HC.Z,9","Compiler/Lex",FF_RET1,1,true},
    {"LexExpression2Bin","PrsExp.HC.Z,1117","Compiler/Lex",FF_RET1,2,true},
    {"IsLexExpression2Bin","PrsExp.HC.Z,1135","Compiler/Lex",FF_RET1,2,true},
    {"LexExpressionI64","PrsExp.HC.Z,1140","Compiler/Lex",FF_RET1,1,true},
    {"LexExpressionF64","PrsExp.HC.Z,1154","Compiler/Lex",FF_RET1,1,true},
    {"LexExpression","PrsExp.HC.Z,1168","Compiler/Lex",FF_RET1,1,true},
    {"PrsKeyWord","PrsLib.HC.Z,31","Compiler/Lex",FF_RET1,1,true},
    {"Ui","UAsm.HC.Z,245","Debugging/Unassemble",FF_RET1,5,true},
    {"U","UAsm.HC.Z,653","Debugging/Unassemble",FF_RET1,3,true},
    {"Un","UAsm.HC.Z,668","Debugging/Unassemble",FF_RET1,3,true},
};

static void CheckArguments(CMonitor &vm,const std::string &name,uint64_t member)
{
  auto arg=[&](unsigned skip,const char *label,const char *type,unsigned stars=0) {
    for (unsigned i=0;i<skip && member;i++)
      member=ReadPhysical<1>(vm,member)[0];
    Check(member!=0,"Missing compiler parameter");
    const auto m=ReadPhysical<7>(vm,member);
    Check(m[5] && ReadGuestName(vm,m[5])==label && m[6]>128*stars &&
              uint8_t(ReadPhysical<1>(vm,m[6]+80)[0]>>32)==stars &&
              ReadGuestName(vm,ReadPhysical<1>(vm,m[6]-128*stars+8)[0])==type,
          ("Invalid compiler parameter "+name+"."+label).c_str());
  };
  if (name=="ExePutS")
    arg(3,"htc","CLexHashTableContext",1);
  else if (name=="MemberMetaData" || name=="MemberMetaFind") {
    arg(0,"st","U8",1);
    arg(1,"ml","CMemberLst",1);
  } else if (name=="Option") {
    arg(0,"num","I64i");
    arg(1,"val","I8i");
  } else if (name=="Cmp")
    arg(3,"mapfile_drv_let","U8");
  else if (name=="LexFirstRem")
    arg(2,"_len","I64");
}

static bool Match(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,21> &fun,std::set<std::string> &found)
{
  for (const auto &entry:bindings)
    if (name==entry.name) {
      const auto source=std::string("FL:::/Doc/Source/Compiler/")+entry.source;
      const bool imported=name=="LastFun";
      Check(uint32_t(fun[2])==(HTT_FUN|(entry.published ? HTF_PUBLIC : 0)) &&
                fun[3] && ReadGuestName(vm,fun[3])==source &&
                fun[4] && ReadGuestName(vm,fun[4])==entry.index && !fun[5] &&
                (imported ? fun[6] && ReadGuestName(vm,fun[6])=="_LAST_FUN" : !fun[6]) &&
                (fun[10]>>48)==entry.flags && uint32_t(fun[17])==entry.argc &&
                fun[19]==symbols.exports.at(name) && found.insert(name).second,
            ("Invalid compiler binding "+name).c_str());
      CheckArguments(vm,name,fun[11]);
      return true;
    }
  return false;
}
} // namespace CompilerHeaders
