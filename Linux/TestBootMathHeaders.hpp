#pragma once

// KernelB.HH binds intrinsics to the opcode numbers in Terry A. Davis's
// CompilerA.HH. The remaining functions have callable guest addresses.
namespace MathHeaders {
enum CSource { Header, Vector, Body };
struct CBinding {
  const char *name;
  unsigned line,argc,opcode;
  bool published;
  CSource source;
  const char *label;
};

constexpr CBinding bindings[]{
    {"ATan",95,1,0xB8,true,Header,nullptr},
    {"Abs",96,1,0xB3,true,Header,nullptr},
    {"AbsI64",97,1,0xA9,true,Header,nullptr},
    {"Cos",98,1,0xB6,true,Header,nullptr},
    {"MaxI64",99,2,0xAD,true,Header,nullptr},
    {"MaxU64",100,2,0xAE,true,Header,nullptr},
    {"MinI64",101,2,0xAB,true,Header,nullptr},
    {"MinU64",102,2,0xAC,true,Header,nullptr},
    {"ModU64",103,2,0xAF,true,Header,nullptr},
    {"SignI64",104,1,0xAA,true,Header,nullptr},
    {"Sin",105,1,0xB5,true,Header,nullptr},
    {"Sqr",106,1,0xB2,true,Header,nullptr},
    {"SqrI64",107,1,0xB0,true,Header,nullptr},
    {"SqrU64",108,1,0xB1,true,Header,nullptr},
    {"Sqrt",109,1,0xB4,true,Header,nullptr},
    {"SwapI64",111,2,0xA8,true,Header,nullptr},
    {"SwapU16",113,2,0xA6,true,Header,nullptr},
    {"SwapU32",115,2,0xA7,true,Header,nullptr},
    {"SwapU8",117,2,0xA5,true,Header,nullptr},
    {"Tan",118,1,0xB7,true,Header,nullptr},
    {"ToBool",119,1,0x1D,true,Header,nullptr},
    {"ToF64",120,1,0x1C,true,Header,nullptr},
    {"ToI64",121,1,0x1B,true,Header,nullptr},
    {"Arg",122,2,0,true,Header,"_ARG"},
    {"Ceil",123,1,0,true,Header,"_CEIL"},
    {"ClampI64",125,3,0,true,Header,"_CLAMP_I64"},
    {"ClampU64",127,3,0,true,Header,"_CLAMP_U64"},
    {"Exp",128,1,0,true,Header,"_EXP"},
    {"Fclex",129,0,0,false,Header,"_FCLEX"},
    {"Fldcw",130,1,0,false,Header,"_FLDCW"},
    {"Floor",131,1,0,true,Header,"_FLOOR"},
    {"Fstcw",132,0,0,false,Header,"_FSTCW"},
    {"Fstsw",133,0,0,false,Header,"_FSTSW"},
    {"Ln",134,1,0,true,Header,"_LN"},
    {"Log10",135,1,0,true,Header,"_LOG10"},
    {"Log2",136,1,0,true,Header,"_LOG2"},
    {"Pow",137,2,0,true,Header,"_POW"},
    {"Pow10",138,1,0,true,Header,"_POW10"},
    {"Round",139,1,0,true,Header,"_ROUND"},
    {"Sign",140,1,0,true,Header,"_SIGN"},
    {"Trunc",141,1,0,true,Header,"_TRUNC"},
    {"D3Add",145,3,0,true,Vector,"_D3_ADD"},
    {"D3AddEqu",146,2,0,true,Vector,"_D3_ADD_EQU"},
    {"D3Copy",147,2,0,true,Vector,"_D3_COPY"},
    {"D3Cross",148,3,0,true,Vector,"_D3_CROSS"},
    {"D3Dist",149,2,0,true,Vector,"_D3_DIST"},
    {"D3DistSqr",150,2,0,true,Vector,"_D3_DIST_SQR"},
    {"D3Div",151,3,0,true,Vector,"_D3_DIV"},
    {"D3DivEqu",152,2,0,true,Vector,"_D3_DIV_EQU"},
    {"D3Dot",153,2,0,true,Vector,"_D3_DOT"},
    {"D3Equ",155,4,0,true,Vector,"_D3_EQU"},
    {"D3Mul",156,3,0,true,Vector,"_D3_MUL"},
    {"D3MulEqu",157,2,0,true,Vector,"_D3_MUL_EQU"},
    {"D3Norm",158,1,0,true,Vector,"_D3_NORM"},
    {"D3NormSqr",159,1,0,true,Vector,"_D3_NORM_SQR"},
    {"D3Sub",160,3,0,true,Vector,"_D3_SUB"},
    {"D3SubEqu",161,2,0,true,Vector,"_D3_SUB_EQU"},
    {"D3Unit",162,1,0,true,Vector,"_D3_UNIT"},
    {"D3Zero",163,1,0,true,Vector,"_D3_ZERO"},
    {"Clamp",1,3,0,true,Body,nullptr},
    {"Min",10,2,0,true,Body,nullptr},
    {"Max",18,2,0,true,Body,nullptr},
    {"Pow10I64",26,1,0,true,Body,nullptr},
    {"FloorU64",36,2,0,true,Body,nullptr},
    {"CeilU64",41,2,0,true,Body,nullptr},
    {"RoundI64",47,2,0,true,Body,nullptr},
    {"FloorI64",52,2,0,true,Body,nullptr},
    {"CeilI64",62,2,0,true,Body,nullptr},
};

static bool Match(CMonitor &vm,const CBootSymbols &symbols,const std::string &name,
                  const std::array<uint64_t,21> &fun,std::set<std::string> &seen)
{
  for (const auto &entry:bindings) {
    if (name!=entry.name)
      continue;
    const bool body=entry.source==Body;
    const std::string link=body ? "FL:::/Kernel/KMathB.HC.Z," :
                                  "FL:::/Kernel/KernelB.HH,";
    const auto *index=entry.source==Vector ? "Math/CD3;Data Types/CD3" : "Math";
    const unsigned flags=(entry.argc ? FF_RET1 : 0) |
                         (entry.opcode ? FF_INTERNAL : body ? 0 : FF__EXTERN);
    const uint64_t address=entry.opcode ? entry.opcode :
                           symbols.exports.at(entry.label ? entry.label : entry.name);
    Check(uint32_t(fun[2])==(HTT_FUN|(entry.published ? HTF_PUBLIC : 0)) &&
              fun[3] && ReadGuestName(vm,fun[3])==
                symbols.HeaderLink(name,flags,link+std::to_string(entry.line)) &&
              fun[4] && ReadGuestName(vm,fun[4])==index && !fun[5] && !fun[6] &&
              (fun[10]>>48)==flags && uint32_t(fun[17])==entry.argc &&
              fun[19]==address && seen.insert(name).second,
          ("Invalid math binding "+name).c_str());
    return true;
  }
  return false;
}
}
