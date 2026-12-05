#include "Adam/Opt/Utils/Find.hpp"
#include "HomeSys.hpp"

extern "C" int64_t FCpp(const char *needle_str, const char *fu_flags)
{
  return FindCpp(needle_str, "/*", fu_flags, nullptr);
}

extern "C" int64_t RCpp(const char *needle_str, const char *replace_text,
                        const char *fu_flags)
{
  return FindCpp(needle_str, "/*", fu_flags, replace_text);
}

extern "C" int64_t FDCpp(const char *needle_str, const char *fu_flags)
{
  return FindCpp(needle_str, "*", fu_flags, nullptr);
}

extern "C" int64_t RDCpp(const char *needle_str, const char *replace_text,
                         const char *fu_flags)
{
  return FindCpp(needle_str, "*", fu_flags, replace_text);
}

extern "C" void FHC(), RHC(), FDHC(), RDHC();

bool HomeWrappers()
{
  const CHomeExport exports[]{
      {"F", FHC}, {"R", RHC}, {"FD", FDHC}, {"RD", RDHC}};
  return HomeExports(exports, 4,
                     "#help_index \"Cmd Line (Typically)\"\n"
                     "public extern I64 F(U8 *needle_str,U8 *fu_flags=NULL);"
                     "public extern I64 R(U8 *needle_str,U8 "
                     "*replace_text=NULL,U8 *fu_flags=\"+l-i\");"
                     "public extern I64 FD(U8 *needle_str,U8 *fu_flags=NULL);"
                     "public extern I64 RD(U8 *needle_str,U8 "
                     "*replace_text=NULL,U8 *fu_flags=\"+l-i\");");
}
