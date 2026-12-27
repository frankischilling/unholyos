#include "VMwareOnce.hpp"

#include <charconv>
#include <map>
#include <sstream>

namespace {

using Rows=std::map<std::string,std::string>;

// Counts in the TempleOS 5.03 Home task, before running any applications.
// Functions defined by SymbolTables.HC are outside this inventory.
const std::map<std::string,size_t> stock_counts{
    {"FUN",1562},{"ARG",3466},{"CLS",259},{"MBR",2002},{"MTA",200},
    {"DIM",277},{"PTR",58},{"GLB",159},{"DEF",2252},{"REG",106},
    {"OPC",374},{"INS",1043},
    {"KEY",73},{"HLP",42},{"EXP",671}};

std::string_view Word(std::string_view &line)
{
  auto word=line.substr(0,line.find(' '));
  Check(!word.empty(),"Missing field in a symbol record");
  line.remove_prefix(word.size()+(word.size()!=line.size()));
  return word;
}

uint64_t Hex(std::string_view word)
{
  uint64_t n;
  auto *end=word.data()+word.size();
  auto [last,ec]=std::from_chars(word.data(),end,n,16);
  Check(ec==std::errc{} && last==end,"Invalid hexadecimal field");
  return n;
}

Rows ReadTable(std::istream &in,bool stock)
{
  std::map<std::string,size_t> counts;
  Rows rows;
  bool began=false,ended=false;
  std::string line;
  while (std::getline(in,line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    if (!line.starts_with("Table "))
      continue;
    if (line=="Table Begin") {
      Check(!began,"Second table in serial log");
      began=true;
      continue;
    }
    Check(began && !ended,"Unexpected symbol outside the table");
    if (line=="Table End") {
      ended=true;
      continue;
    }
    std::string_view data(line);
    data.remove_prefix(6);
    std::string kind(Word(data));
    Check(stock_counts.contains(kind),"Unknown symbol category");
    const auto key=kind+" "+std::string(Word(data));
    if (data.empty() || !rows.emplace(key,data).second)
      throw std::runtime_error("Empty or duplicate record for "+key);
    ++counts[kind];
  }
  Check(in.eof() && ended,"Incomplete symbol table");
  for (const auto &[kind,count]:stock_counts)
    if (counts[kind]<count || (stock && counts[kind]!=count))
      throw std::runtime_error("Unexpected "+kind+" count "+std::to_string(counts[kind])+
                               ", expected "+std::to_string(count));
  return rows;
}

Rows ReadLog(const fs::path &path,bool stock)
{
  std::ifstream in(path);
  if (!in)
    throw std::runtime_error("Cannot open "+path.string());
  return ReadTable(in,stock);
}

// Keep the help index, source filename and line. The distribution can
// serve a compressed header or an archived copy of the original source.
std::string Help(std::string_view row)
{
  auto pos=row.rfind(" FL:");
  Check(pos!=row.npos,"Missing help source link");
  const std::string prefix(row.substr(0,pos+4));
  row.remove_prefix(pos+4);
  Check(row.starts_with("T:/") || row.starts_with("::/"),"Unexpected help drive");
  row.remove_prefix(3);
  if (row.starts_with("Doc/Source/"))
    row.remove_prefix(11);
  auto comma=row.rfind(',');
  Check(comma!=row.npos && comma && comma+1<row.size(),"Missing help line");
  const auto line=row.substr(comma+1);
  uint64_t number;
  auto [last,ec]=std::from_chars(line.data(),line.data()+line.size(),number);
  Check(ec==std::errc{} && last==line.data()+line.size() && number,"Invalid help line");
  auto name=row.substr(0,comma);
  if (name.ends_with(".Z"))
    name.remove_suffix(2);
  return prefix+std::string(name)+std::string(row.substr(comma));
}

constexpr uint64_t Hash(std::string_view text)
{
  uint64_t h=0xCBF29CE484222325;
  for (unsigned char ch:text)
    h=(h^ch)*0x100000001B3;
  return h*0x100000001B3;
}

bool SourceMask(std::string_view row,bool stock)
{
  constexpr auto holy=R"("*.HC*;*.HH*;*.IN*;*.PRJ*")";
  constexpr auto native=R"("*.HC*;*.HH*;*.IN*;*.PRJ*;*.UCPP;*.UHPP;*.UCPP.Z;*.UHPP.Z")";
  if (Word(row)!="4" || Word(row)!="-1")
    return false;
  return Hex(Word(row))==Hash(stock?holy:native) && row=="0 - File/FileNames";
}

bool Matches(const std::string &key,std::string_view stock,std::string_view native,size_t &locals)
{
  if (key=="DEF FILEMASK_SRC")
    return SourceMask(stock,true) && SourceMask(native,false);
  if (key.starts_with("HLP "))
    return Help(stock)==Help(native);
  if (stock==native)
    return true;
  if (!key.starts_with("FUN "))
    return false;
  const auto used=Hex(Word(stock)),actual=Hex(Word(native));
  if (stock!=native)
    return false;
  const auto clobbered=Hex(Word(stock));
  // Only a C++ body with no HolyC local allocation can omit those bits.
  // Keep the declaration mask (0x36F) and the full clobber contract exact.
  if (used==0x36F || used>0xFFFF || (clobbered!=0x33F && clobbered!=0x13F) ||
      actual!=clobbered || (used&0x33F)!=clobbered)
    return false;
  ++locals;
  return true;
}

void CheckNative(const Rows &rows)
{
  const Rows expected{
    {"FUN FarCall32","36F 33F A000 1 1 Bool*0 1000040 F - Call/FarCall32"},
    {"FUN LastFun","36F 33F A000 2 1 I64*0 1000040 F - Compiler"},
    {"FUN ArcEntryGet","36F 33F A000 1 1 U0*0 1000040 F - -"},
  };
  for (const auto &[key,value]:expected)
    if (!rows.contains(key) || rows.at(key)!=value)
      throw std::runtime_error("Incorrect _extern record for "+key);
  Check(SourceMask(rows.at("DEF FILEMASK_SRC"),false),"Invalid native source mask");
  for (const auto &[key,text]:rows) {
    std::string_view data(text);
    unsigned fields=0;
    if (key.starts_with("HLP "))
      Help(data);
    if (key.starts_with("FUN "))
      fields=7;
    else if (key.starts_with("CLS "))
      fields=8;
    else if (key.starts_with("PTR "))
      fields=6;
    else
      continue;
    for (unsigned i=0;i<fields;i++)
      Word(data);
    if (Word(data)!="F")
      throw std::runtime_error("Incorrect pointer records for "+key);
  }
}

void Compare(const Rows &stock,const Rows &native)
{
  CheckNative(native);
  size_t errors=0,locals=0;
  for (const auto &[key,expected]:stock) {
    auto it=native.find(key);
    if (it==native.end() || !Matches(key,expected,it->second,locals)) {
      if (++errors<=20)
        std::cerr<<key<<"\n  TempleOS "<<expected<<"\n  UnholyOS "
                 <<(it==native.end()?"<missing>":it->second)<<'\n';
    }
  }
  if (errors)
    throw std::runtime_error(std::to_string(errors)+" missing or different symbols");
  std::cout<<"Compared "<<stock.size()<<" records after MakeHome. UnholyOS added "
           <<native.size()-stock.size()<<" records. Local register masks differ in "
           <<locals<<" functions.\n";
}

template<class F>
void MustReject(F check,std::string_view reason)
{
  try {
    check();
  } catch (const std::runtime_error &e) {
    if (std::string_view(e.what()).find(reason)!=std::string_view::npos)
      return;
    throw;
  }
  throw std::runtime_error("Accepted invalid input, expected "+std::string(reason));
}

void TestComparison()
{
  size_t count=0;
  Check(Matches("FUN Draw","7FFF 33F 0 2","33F 33F 0 2",count) &&
        Matches("FUN Rect","1FF 13F 0 2","13F 13F 0 2",count) && count==2,
        "Expected the local register differences to be counted");
  Check(!Matches("FUN Draw","7FFF 33F 0 2","13F 13F 0 2",count) &&
        !Matches("FUN Draw","36F 33F 0 2","33F 33F 0 2",count) &&
        !Matches("FUN Draw","7FFF 33F 0 2","33F 33F 0 3",count) &&
        !Matches("FUN Draw","7FFF 33F 0 2","13F 33F 0 2",count) &&
        !Matches("FUN Draw","7FFF 13F 0 2","13F 13F 0 2",count) &&
        !Matches("ARG Draw.00.00","ch I64*0","ch I64*1",count) &&
        !Matches("INS MOV.00","A1 0","A3 0",count) && count==2,
        "Accepted a different call contract or instruction");
  constexpr auto holy="4 -1 C55E9E6FD8913AD4 0 - File/FileNames";
  constexpr auto native="4 -1 691A81A6FC6658B0 0 - File/FileNames";
  Check(Matches("DEF FILEMASK_SRC",holy,native,count) &&
        !Matches("DEF FILEMASK_SRC",holy,holy,count) &&
        !Matches("DEF FILEMASK_SRC",native,native,count),
        "Accepted the wrong source extensions");
  Check(Matches("HLP Doc","Index FL:T:/Adam/Test.HC.Z,9",
                "Index FL:::/Doc/Source/Adam/Test.HC,9",count) &&
        !Matches("HLP Doc","Index FL:T:/Adam/Test.HC.Z,9",
                 "Index FL:::/Doc/Source/Adam/Test.HC,10",count) &&
        !Matches("HLP Doc","Index FL:T:/Adam/Test.HC.Z,9",
                 "Index FL:::/Doc/Source/Adam/Next.HC,9",count) &&
        !Matches("HLP Doc","Index FL:T:/Adam/Test.HC.Z,9",
                 "Other FL:::/Doc/Source/Adam/Test.HC,9",count),
        "Incorrect help source comparison");
  MustReject([]{ Help("Index FL:T:/Adam/Test.HC.Z,9x"); },"Invalid help line");
  MustReject([]{ Hex("33G"); },"Invalid hexadecimal field");

  std::ostringstream table;
  table<<"Boot ready\r\nTable Begin\r\n";
  size_t records=0;
  for (const auto &[kind,n]:stock_counts)
    for (size_t i=0;i<n;i++,records++)
      table<<"Table "<<kind<<" Entry"<<i<<" 1\r\n";
  auto read=[&](const char *suffix,bool stock=true) {
    std::istringstream in(table.str()+suffix);
    return ReadTable(in,stock).size();
  };
  Check(read("Table End\r\n")==records,"Lost a stock record");
  Check(read("Table FUN Extra 0\nTable End\n",false)==records+1,"Lost an extra native record");
  MustReject([&]{ read(""); },"Incomplete symbol table");
  MustReject([&]{ read("Table FUN Entry0 2\nTable End\n",false); },"duplicate record");
  MustReject([&]{ read("Table End\nTable FUN Extra 0\n",false); },"outside the table");
  MustReject([&]{ read("Table FUN Extra 0\nTable End\n"); },"Unexpected FUN count");
  auto missing=table.str();
  auto pos=missing.find("Table INS ");
  missing.erase(pos,missing.find('\n',pos)+1-pos);
  MustReject([&]{
    std::istringstream in(missing+"Table End\n");
    ReadTable(in,false);
  },"Unexpected INS count");
  std::cout<<"Verified symbol comparison rules\n";
}

}

int main(int argc,char **argv)
try {
  const std::string_view mode=argc>1?argv[1]:"";
  if (mode=="prepare" && argc==5) {
    auto startup=Source("SymbolTables.HC");
    const fs::path dir=argv[4];
    Check(fs::create_directories(dir),"Choose a new directory for the symbol comparison");
    WriteDVD(dir/"stock.iso",OnceDVD(argv[2],startup,true));
    WriteDVD(dir/"rewrite.iso",OnceDVD(argv[3],startup,false));
  } else if (mode=="media" && argc==4)
    WriteDVD(argv[3],OnceDVD(argv[2],Source("SymbolTables.HC"),false));
  else if (mode=="check" && argc==3) {
    const auto rows=ReadLog(argv[2],false);
    CheckNative(rows);
    std::cout<<"Checked "<<rows.size()<<" native records after MakeHome\n";
  } else if (mode=="compare" && argc==4)
    Compare(ReadLog(argv[2],true),ReadLog(argv[3],false));
  else if (mode=="test" && argc==2)
    TestComparison();
  else
    throw std::runtime_error("Expected prepare, media, check, compare or test");
  return 0;
} catch (const std::exception &e) {
  std::cerr<<"Symbol comparison failed: "<<e.what()<<'\n';
  return 1;
}
