#pragma once

#include <string_view>

// Kernel/KMathB.asm gives both calling conventions the same entry address.
static inline std::string_view RandomEntry(std::string_view row)
{
  row=row.substr(0,row.find(';'));
  const auto start=row.find_first_not_of(" \t");
  if (start==row.npos)
    return {};
  row.remove_prefix(start);
  constexpr std::string_view macro="RAND_ENTRY";
  if (!row.starts_with(macro) || row.find_first_of(" \t")!=macro.size())
    return {};
  const auto name=row.find_first_not_of(" \t",macro.size());
  if (name==row.npos)
    return {};
  row=row.substr(name,row.find_last_not_of(" \t\r")-name+1);
  if (row=="Rand" || row=="RandI16" || row=="RandU16" || row=="RandI32" ||
      row=="RandU32" || row=="RandI64" || row=="RandU64")
    return row;
  return {};
}
