#pragma once

#include <stdexcept>
#include <string_view>

// Consume the plain DolDoc links after the numbered debugger attachments.
template<typename Visit>
static void MapLabels(std::string_view text,Visit visit)
{
  constexpr std::string_view prefix="$LK,\"",middle="\",A=\"FL:::/",suffix="\"$";
  while (!text.empty()) {
    const auto end=text.find('\n');
    const auto row=text.substr(0,end);
    const auto split=row.find(middle,prefix.size());
    if (end==text.npos || !row.starts_with(prefix) || split==row.npos ||
        split==prefix.size() || !row.ends_with(suffix) ||
        split+middle.size()+suffix.size()>=row.size())
      throw std::runtime_error("Invalid plain DolDoc source link");
    const auto start=split+middle.size();
    visit(row.substr(prefix.size(),split-prefix.size()),
          row.substr(start,row.size()-start-suffix.size()));
    text.remove_prefix(end+1);
  }
}
