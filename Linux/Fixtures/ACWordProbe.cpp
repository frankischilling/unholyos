#include "../../Kernel/KernelB.UHPP"
#include "../../Adam/AutoComplete/AutoComplete.UHPP"

#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

CAutoCompleteDictGlbls acd{};

namespace {

int Upper(uint8_t ch)
{
  if (ch>='a' && ch<='z')
    return ch-32;
  return ch;
}

int Compare(const char *word,const uint8_t *p)
{
  while (*p && Upper(*p)==Upper(*word)) {
    word++;
    p++;
  }
  return Upper(*word)-Upper(*p);
}

// Scalar translation of Terry A. Davis's Adam/AutoComplete/ACFill.HC.
// The midpoint can land in either byte of the definition block number.
uint8_t *Marker(uint8_t *list,size_t offset)
{
  auto *r=list+offset;
  for (;;) {
    while (r>list && *r!=ACD_WORD_CHAR)
      r--;
    if (r-list<=3 || (r[1]!=ACD_WORD_CHAR && r[2]!=ACD_WORD_CHAR))
      return r;
    r--;
  }
}

uint8_t *Lookup(const char *word)
{
  auto *list=acd.word_lst;
  if (!word || !*word || !acd.word_lst_size)
    return list;
  int64_t start=0,end=acd.word_lst_size;
  while (start+3<end) {
    auto *r=Marker(list,(start+end)/2);
    if (*r!=ACD_WORD_CHAR)
      break;
    auto order=Compare(word,r+1);
    if (order<0)
      end=r-list-1;
    else if (order>0)
      start=r-list+std::strlen(reinterpret_cast<char *>(r))+3;
    else
      return r;
  }
  if (start+end<0)
    return list;
  auto *r=Marker(list,(start+end)/2);
  if (*r==ACD_WORD_CHAR && Compare(word,r+1)>0)
    r+=std::strlen(reinterpret_cast<char *>(r))+3;
  return *r==ACD_WORD_CHAR ? r : list;
}

size_t checks=0;

void Check(const char *query)
{
  auto *expected=Lookup(query);
  auto *actual=ACDWordPtAtCpp(query);
  if (expected!=actual)
    throw std::runtime_error("Expected dictionary offset "+std::to_string(expected-acd.word_lst)+
                             ", got "+std::to_string(actual-acd.word_lst)+
                             " at query "+std::to_string(checks));
  checks++;
}

void CheckList(const char *filename)
{
  std::ifstream input(filename,std::ios::binary);
  if (!input)
    throw std::runtime_error("Cannot open word list");
  std::vector<uint8_t> list(std::istreambuf_iterator<char>{input},{});
  const auto size=list.size();
  // Supply a zero sentinel for the scalar routine's final lookahead.
  list.resize(size+4);
  acd.word_lst=list.data();
  acd.word_lst_size=size;
  Check(nullptr);
  Check("");
  size_t count=0;
  for (size_t i=0;i<size;) {
    // ACInit.HC accepts an optional marker and skips empty records.
    if (list[i]==ACD_WORD_CHAR)
      i++;
    std::string word(reinterpret_cast<char *>(list.data()+i));
    i+=word.size()+3;
    if (word.empty())
      continue;
    count++;
    Check(word.c_str());
    for (auto &ch:word)
      if (ch>='A' && ch<='Z')
        ch+=32;
    Check(word.c_str());
    word.pop_back();
    Check(word.c_str());
    word.push_back(char(0xFF));
    Check(word.c_str());
  }
  if (count!=95293)
    throw std::runtime_error("Unexpected dictionary word count");
}

void CheckBoundaries()
{
  for (size_t len=0;len<40;len++) {
    std::vector<uint8_t> record(len+4,'X');
    record[0]=ACD_WORD_CHAR;
    acd.word_lst=record.data();
    acd.word_lst_size=record.size();
    if (ACDWordNext(record.data()) || ACDWordPtAtCpp("Y")!=record.data())
      throw std::runtime_error("Unterminated dictionary word");
    for (size_t i=1;i<record.size();i++) {
      record[i]=0;
      auto *expected=i+3<record.size() ? record.data()+i+3 : nullptr;
      if (ACDWordNext(record.data())!=expected)
        throw std::runtime_error("Wrong offset after dictionary word");
      record[i]='X';
      checks++;
    }
  }
}

}

int main(int argc,char **argv)
{
  if (argc!=2)
    return 2;
  CheckList(argv[1]);
  CheckBoundaries();
  std::cout<<"Dictionary search and record boundaries: "<<checks<<" checks passed\n";
}
