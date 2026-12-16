#pragma once

#include <fstream>
#include <stdexcept>
#include <string>

template<class Add>
static void CompressList(const std::string &path,Add add)
{
  std::ifstream in(path);
  std::string row;
  size_t line=0;
  while (std::getline(in,row)) {
    line++;
    if (row.ends_with('\r'))
      row.pop_back();
    const auto tab=row.find('\t');
    if (tab==row.npos || !tab || tab+1==row.size() ||
        row.find('\t',tab+1)!=row.npos || !row.substr(0,tab).ends_with(".Z"))
      throw std::runtime_error("Invalid compressed file pair in "+path+
                               " at line "+std::to_string(line));
    add(row.substr(0,tab),row.substr(tab+1));
  }
  if (!in.eof() || !line)
    throw std::runtime_error("Could not read compressed files from "+path);
}
