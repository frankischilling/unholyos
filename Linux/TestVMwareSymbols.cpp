#include "VMwareOnce.hpp"
#include "../Kernel/KernelA.UHPP"
#include "../Adam/DolDoc/DocLinkIndex.UHPP"
#include "Bootstrap/RedSeaMedia.hpp"

#include <charconv>
#include <cctype>
#include <map>
#include <set>
#include <sstream>
#include <utility>
#include <vector>

namespace {

using Rows=std::map<std::string,std::string>;

// Counts in the TempleOS 5.03 Home task, before running any applications.
// Functions defined by SymbolTables.HC are outside this inventory.
const std::map<std::string,size_t> stock_counts{
    {"FUN",1562},{"FRM",1562},{"ARG",3466},{"CLS",259},{"MBR",2002},{"MTA",200},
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
  uint64_t n=0;
  auto *end=word.data()+word.size();
  auto [last,ec]=std::from_chars(word.data(),end,n,16);
  Check(ec==std::errc{} && last==end,"Invalid hexadecimal field");
  return n;
}

#include "TestSymbolLinks.hpp"

// Ten stock definitions point into temporary Home documents. EdLinkCvt
// returns a filename for those entries, but Ed cannot open the document.
void CheckEditor(const std::string &name,std::string_view result,std::string_view target,
                 bool stock,bool editor)
{
  static const std::set<std::string> boot{
      "SYS_MEM_INIT_FLAG","SYS_MEM_INIT_VAL","SYS_VAR_INIT_FLAG","SYS_VAR_INIT_VAL",
      "SYS_HEAP_INIT_FLAG","SYS_HEAP_INIT_VAL","SYS_STAFF_MODE_FLAG","SYS_COMPILE_TIME"};
  bool open=true;
  if (stock) {
    if (boot.contains(name)) {
      Check(target=="3 1 T:/Home/T/Tmp.DD.Z","Unexpected stock boot setting link");
      open=false;
    } else if (name=="INS_REG_MACHINE_NUM" || name=="INS_REG_PERSONAL_INITIALS") {
      Check(target=="3 2 T:/Home/Tmp.DD.Z","Unexpected stock registration link");
      open=false;
    } else if (target=="-1 1 -")
      open=false;
  }
  if (result!=(editor ? (open ? "1" : "0") : "-1"))
    throw std::runtime_error("Unexpected editor result for "+name+": "+std::string(result));
}

Rows ReadTable(std::istream &in,bool stock,Rows *manual=nullptr,bool editor=false)
{
  std::map<std::string,size_t> counts;
  Rows rows;
  bool began=false,ended=false,guides=false;
  std::string line;
  while (std::getline(in,line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    if (line.starts_with("Guide paths ")) {
      const auto *expected=stock ? "Guide paths 96 1468 1384 5 0 DONE"
                                 : "Guide paths 189 1841 1757 5 0 DONE";
      Check(editor && began && !guides && !ended,"Unexpected guide report");
      if (line!=expected)
        throw std::runtime_error("Unexpected guide paths: "+line);
      guides=true;
      continue;
    }
    if (manual && line.starts_with("Manual ")) {
      Check(began && !ended,"Manual link outside the symbol walk");
      std::string_view data(line);
      data.remove_prefix(7);
      const std::string name(Word(data));
      const auto opened=Word(data);
      CheckEditor(name,opened,data,stock,editor);
      Check(!data.empty() && manual->emplace(name,data).second,"Empty or duplicate manual link");
      continue;
    }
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
  Check(!editor || guides,"Missing guide report");
  for (const auto &[kind,count]:stock_counts)
    if (counts[kind]<count || (stock && counts[kind]!=count))
      throw std::runtime_error("Unexpected "+kind+" count "+std::to_string(counts[kind])+
                               ", expected "+std::to_string(count));
  return rows;
}

CTable ReadLog(const fs::path &path,bool stock,bool editor=false)
{
  std::ifstream in(path);
  if (!in)
    throw std::runtime_error("Cannot open "+path.string());
  CTable table;
  table.rows=ReadTable(in,stock,&table.manual,editor);
  return table;
}

// Compare the installed help file and line. Its .Z suffix is optional.
std::string Help(std::string_view row)
{
  auto pos=row.rfind(" FL:");
  Check(pos!=row.npos,"Missing help source link");
  const std::string prefix(row.substr(0,pos+4));
  row.remove_prefix(pos+4);
  Check(row.starts_with("T:/") || row.starts_with("::/"),"Unexpected help drive");
  row.remove_prefix(3);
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

int64_t Decimal(std::string_view &line)
{
  auto field=Word(line);
  int64_t n=0;
  auto *end=field.data()+field.size();
  auto [last,ec]=std::from_chars(field.data(),end,n);
  Check(ec==std::errc{} && last==end,"Invalid frame field");
  return n;
}

// An assembly entry has a declaration with the argument slots from KernelA.HH.
// It has no HolyC local variables, stack reservation or assigned registers.
std::set<std::string> CheckFrames(const Rows &rows,bool stock)
{
  std::set<std::string> adapters;
  for (const auto &[key,row]:rows) {
    if (key.starts_with("FUN ") && !rows.contains("FRM "+key.substr(4)))
      throw std::runtime_error("Missing frame for "+key);
    if (!key.starts_with("FRM "))
      continue;
    const auto name=key.substr(4);
    const auto it=rows.find("FUN "+name);
    if (it==rows.end())
      throw std::runtime_error("Unexpected frame for "+name);
    std::string_view fun(it->second),data(row);
    Word(fun); // used registers
    Word(fun); // clobbered registers
    Word(fun); // flags
    const auto argc=Decimal(fun),adapter=Decimal(data),members=Decimal(data),
               size=Decimal(data),neg_offset=Decimal(data);
    if (argc<0 || members<argc || (adapter && (stock || adapter!=1 ||
        members!=argc || size || neg_offset)))
      throw std::runtime_error("Incorrect frame for "+name);
    for (int64_t i=0;i<argc;++i) {
      const auto reg=Decimal(data);
      if (reg<INT8_MIN || reg>INT8_MAX || (adapter && reg!=INT8_MIN))
        throw std::runtime_error("Incorrect argument register for "+name);
    }
    if (!data.empty())
      throw std::runtime_error("Extra argument registers for "+name);
    if (adapter)
      adapters.insert(name);
  }
  return adapters;
}

bool Matches(const std::string &key,std::string_view stock,std::string_view native,
             size_t &locals,bool adapter=false)
{
  if (key=="DEF FILEMASK_SRC")
    return SourceMask(stock,true) && SourceMask(native,false);
  if (key.starts_with("HLP "))
    return Help(stock)==Help(native);
  if (stock==native)
    return true;
  if (!adapter || !key.starts_with("FUN "))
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
  for (const auto *label:{"Bcd2Bin","NowDateTimeStruct","CFileNameTo","DirEntryCompareClus",
                          "DirEntryCompareName","DirFilesFlatten","DirFilesSort","RedSeaValidate",
                          "blkdev_text_attr","drv_text_attr"}) {
    const auto key=std::string("EXP ")+label;
    Check(rows.contains(key) && rows.at(key)=="8000001 - -",
          ("Expected a loader export for "+std::string(label)).c_str());
  }
  Check(SourceMask(rows.at("DEF FILEMASK_SRC"),false),"Invalid native source mask");
  for (const auto &[key,text]:rows) {
    std::string_view data(text);
    unsigned fields=0;
    if (key.starts_with("EXP ")) {
      const auto name=key.substr(4);
      Check(!rows.contains("FUN "+name) && !rows.contains("GLB "+name),
            ("Redundant loader export "+name).c_str());
    }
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
  CheckFrames(stock,true);
  const auto adapters=CheckFrames(native,false);
  size_t errors=0,locals=0,frames=0;
  for (const auto &[key,expected]:stock) {
    auto it=native.find(key);
    const bool adapter=(key.starts_with("FRM ") || key.starts_with("FUN ")) &&
                       adapters.contains(key.substr(4));
    if (adapter && key.starts_with("FRM ") && it!=native.end()) {
      // CheckFrames validated the native layout. Ignore the entry kind
      // when counting changes to the local frame and argument registers.
      if (expected.substr(1)!=it->second.substr(1))
        ++frames;
      continue;
    }
    if (it==native.end() || !Matches(key,expected,it->second,locals,adapter)) {
      if (++errors<=20)
        std::cerr<<key<<"\n  TempleOS "<<expected<<"\n  UnholyOS "
                 <<(it==native.end()?"<missing>":it->second)<<'\n';
    }
  }
  if (errors)
    throw std::runtime_error(std::to_string(errors)+" missing or different symbols");
  std::cout<<"Compared "<<stock.size()<<" records after MakeHome. UnholyOS added "
           <<native.size()-stock.size()<<" records. Local register masks differ in "
           <<locals<<" functions. Local frames or argument registers differ in "
           <<frames<<" functions with assembly entries.\n";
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

void TestOnce()
{
  auto source=FileRead("Once.HC");
  Check(!source.empty(),"Empty startup file");
  Bytes disc(512+source.size()+ARC_WRITE_OVERHEAD);
  Write64(disc,40,1);
  auto pack=[&]() {
    CArcEncodeCtrl ctrl{};
    const auto size=ArcCompressBuf(source.data(),source.size(),disc.data()+512,
                                   disc.size()-512,ctrl);
    Check(size,"Could not compress Once.HC");
    Write64(disc,48,size);
  };
  pack();
  CheckOnce(disc,0);
  source.back()^=1;
  pack();
  MustReject([&] { CheckOnce(disc,0); },"Unexpected Once");
  Write64(disc,48,disc.size());
  MustReject([&] { CheckOnce(disc,0); },"Invalid Once.HC.Z extent");
}

void TestComparison()
{
  TestOnce();
  size_t count=0;
  Check(!Matches("FUN Draw","7FFF 33F 0 2","33F 33F 0 2",count),
        "Ignored a used register in a HolyC body");
  Check(Matches("FUN Draw","7FFF 33F 0 2","33F 33F 0 2",count,true) &&
        Matches("FUN Rect","1FF 13F 0 2","13F 13F 0 2",count,true) && count==2,
        "Expected the local register differences to be counted");
  Check(!Matches("FUN Draw","7FFF 33F 0 2","13F 13F 0 2",count,true) &&
        !Matches("FUN Draw","36F 33F 0 2","33F 33F 0 2",count,true) &&
        !Matches("FUN Draw","7FFF 33F 0 2","33F 33F 0 3",count,true) &&
        !Matches("FUN Draw","7FFF 33F 0 2","13F 33F 0 2",count,true) &&
        !Matches("FUN Draw","7FFF 13F 0 2","13F 13F 0 2",count,true) &&
        !Matches("ARG Draw.00.00","ch I64*0","ch I64*1",count) &&
        !Matches("INS MOV.00","A1 0","A3 0",count) && count==2,
        "Accepted a different call contract or instruction");
  Rows frame{{"FUN Draw","33F 33F 0 2"},{"FRM Draw","1 2 0 0 -128 -128"}};
  Check(CheckFrames(frame,false).contains("Draw"),"Missing native entry");
  MustReject([&]{ CheckFrames(frame,true); },"Incorrect frame");
  frame.at("FRM Draw")="1 2 0 0 -128 6";
  MustReject([&]{ CheckFrames(frame,false); },"Incorrect argument register");
  frame.at("FRM Draw")="1 2 -8 0 -128 -128";
  MustReject([&]{ CheckFrames(frame,false); },"Incorrect frame");
  frame.at("FRM Draw")="1 3 0 0 -128 -128";
  MustReject([&]{ CheckFrames(frame,false); },"Incorrect frame");
  frame.at("FRM Draw")="0 3 -8 0 6 7";
  Check(CheckFrames(frame,true).empty(),"Treated a HolyC body as an adapter");
  Check(!Matches("FRM Draw","0 3 -8 0 6 7","0 3 -8 0 7 6",count),
        "Accepted a different HolyC argument register");
  frame.at("FRM Draw")="0 3 -8 0 6 7 10";
  MustReject([&]{ CheckFrames(frame,false); },"Extra argument registers");
  frame.at("FRM Draw")="0 3 -8 0 6";
  MustReject([&]{ CheckFrames(frame,false); },"Missing field");
  frame.at("FRM Draw")="0 3 -8x 0 6 7";
  MustReject([&]{ CheckFrames(frame,false); },"Invalid frame field");
  frame.at("FRM Draw")="0 3 -8 0 -129 7";
  MustReject([&]{ CheckFrames(frame,false); },"Incorrect argument register");
  frame.at("FRM Draw")="2 2 0 0 -128 -128";
  MustReject([&]{ CheckFrames(frame,false); },"Incorrect frame");
  frame.at("FRM Draw")="1 2 0 8 -128 -128";
  MustReject([&]{ CheckFrames(frame,false); },"Incorrect frame");
  frame.erase("FRM Draw");
  MustReject([&]{ CheckFrames(frame,false); },"Missing frame");
  frame.emplace("FRM Draw","0 3 -8 0 6 7");
  frame.erase("FUN Draw");
  MustReject([&]{ CheckFrames(frame,false); },"Unexpected frame");
  constexpr auto holy="4 -1 C55E9E6FD8913AD4 0 - File/FileNames";
  constexpr auto native="4 -1 691A81A6FC6658B0 0 - File/FileNames";
  Check(Matches("DEF FILEMASK_SRC",holy,native,count) &&
        !Matches("DEF FILEMASK_SRC",holy,holy,count) &&
        !Matches("DEF FILEMASK_SRC",native,native,count),
        "Accepted the wrong source extensions");
  Check(Matches("HLP Doc","Index FL:T:/Adam/Test.HC.Z,9",
                "Index FL:::/Adam/Test.HC,9",count) &&
        !Matches("HLP Doc","Index FL:T:/Adam/Test.HC.Z,9",
                 "Index FL:::/Doc/Source/Adam/Test.HC,9",count) &&
        !Matches("HLP Doc","Index FL:T:/Adam/Test.HC.Z,9",
                 "Index FL:::/Adam/Test.HC,10",count) &&
        !Matches("HLP Doc","Index FL:T:/Adam/Test.HC.Z,9",
                 "Index FL:::/Adam/Next.HC,9",count) &&
        !Matches("HLP Doc","Index FL:T:/Adam/Test.HC.Z,9",
                 "Other FL:::/Adam/Test.HC,9",count),
        "Incorrect help source comparison");
  MustReject([]{ Help("Index FL:T:/Adam/Test.HC.Z,9x"); },"Invalid help line");
  MustReject([]{ Hex("33G"); },"Invalid hexadecimal field");

  std::ostringstream table;
  table<<"Boot ready\r\nTable Begin\r\n";
  size_t records=0;
  for (const auto &[kind,n]:stock_counts)
    for (size_t i=0;i<n;i++,records++)
      table<<"Table "<<kind<<" Entry"<<i<<" 1\r\n";
  auto read=[&](const char *suffix,bool stock=true,bool editor=false) {
    std::istringstream in(table.str()+suffix);
    return ReadTable(in,stock,nullptr,editor).size();
  };
  Check(read("Table End\r\n")==records,"Lost a stock record");
  Check(read("Table FUN Extra 0\nTable End\n",false)==records+1,"Lost an extra native record");
  Check(read("Guide paths 96 1468 1384 5 0 DONE\r\nTable End\n",true,true)==records,
        "Lost a guide report");
  MustReject([&]{ read("Table End\n",true,true); },"Missing guide report");
  MustReject([&]{ read("Guide paths 189 1841 1757 5 1 DONE\nTable End\n",false,true); },
             "Unexpected guide paths");
  MustReject([&]{ read("Guide paths 96 1468 1384 5 0 DONE\n"
                       "Guide paths 96 1468 1384 5 0 DONE\nTable End\n",true,true); },
             "Unexpected guide report");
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
  CTable links{.rows={{"CLS A","1000010 0"},{"CLS I64i","20 0"},
                     {"FUN Draw","36F"},{"EXP Draw","1"}},.manual={}};
  Check(ManualNames(links.rows)==std::set<std::string>{"A","Draw"},
        "Incorrect visible manual names");
  MustReject([&]{ CheckManual(links,{}); },"number of manual links");
  links.manual={{"A","3 3 T:/A.HH"},{"Draw","3 0 T:/Draw.HC"}};
  MustReject([&]{ CheckManual(links,{}); },"Invalid manual line");
  links.manual["Draw"]="-1 1 -";
  MustReject([&]{ CheckManual(links,{}); },"stock link failures");
  MustReject([&]{
    std::istringstream duplicate(table.str()+"Manual Draw -1 3 1 T:/File\nManual Draw -1 3 2 T:/File\n");
    Rows manual;
    ReadTable(duplicate,false,&manual);
  },"duplicate manual link");
  CheckEditor("SYS_COMPILE_TIME","0","3 1 T:/Home/T/Tmp.DD.Z",true,true);
  CheckEditor("INS_REG_MACHINE_NUM","0","3 2 T:/Home/Tmp.DD.Z",true,true);
  CheckEditor("ST_RAINBOW_10","0","-1 1 -",true,true);
  CheckEditor("Draw","1","3 1 T:/File",false,true);
  MustReject([&]{ CheckEditor("Draw","0","3 1 T:/File",false,true); },"editor result");
  MustReject([&]{ CheckEditor("Draw","-1","3 1 T:/File",true,true); },"editor result");
  MustReject([&]{ CheckEditor("Draw","1","3 1 T:/File",true,false); },"editor result");
  MustReject([&]{ CheckEditor("SYS_MEM_INIT_VAL","1","3 3 T:/File",true,true); },"boot setting");
  constexpr auto index="Draw\tAdam/Draw.HC,4\n__unholyos_sysv.Draw\tAdam/Draw.UCPP,11\n";
  Check(AtDefinition(index,"Draw","Adam/Draw.HC.Z","4") &&
        !AtDefinition(index,"Draw","Doc/Source/Adam/Draw.HC.Z","4") &&
        !AtDefinition(index,"Draw","Adam/Draw.HC","5") &&
        AtDefinition(index,"__unholyos_sysv.Draw","Adam/Draw.UCPP","11") &&
        !AtDefinition(index,"__unholyos_sysv.Draw","Adam/Draw.UCPP","1") &&
        !AtDefinition(index,"__unholyos_sysv.Draw","Adam/Draw.asm","11"),
        "Incorrect source position comparison");
  const std::vector<std::string> lines{
      "DrawIt();","public U0 Draw(","I64 x)","U0 MyDraw(","I64 x)","Draw::","PUSH RBP"};
  Check(!AtDeclaration(lines,1,"Draw") && AtDeclaration(lines,2,"Draw") &&
        AtDeclaration(lines,3,"Draw") && !AtDeclaration(lines,4,"Draw") &&
        !AtDeclaration(lines,5,"Draw") && AtDeclaration(lines,7,"Draw"),
        "Incorrect HolyC declaration comparison");
  std::cout<<"Verified symbol comparison rules\n";
}

}

static std::string SymbolStartup(bool editor)
{
  auto startup=Source("SymbolTables.HC");
  if (editor) {
    startup+="\nTableProbe(TRUE);\n"+Source("GuideFiles.HC");
    startup+="\nTableProbeWrite(StrNew(guide_report));\n";
  } else
    startup+="\nTableProbe(FALSE);\n";
  startup+="TableProbeWrite(StrNew(\"Table End\\n\"));\n";
  // Customize.DD searches this file for the call to Type in the original Tmp.
  if (editor)
    startup+=Source("DocLinkSources/Once.HC");
  return startup;
}

int main(int argc,char **argv)
try {
  const std::string_view mode=argc>1?argv[1]:"";
  if (mode=="prepare" && argc==5) {
    const auto startup=SymbolStartup(true);
    const fs::path dir=argv[4];
    Check(fs::create_directories(dir),"Choose a new directory for the symbol comparison");
    WriteDVD(dir/"stock.iso",OnceDVD(argv[2],startup,true));
    WriteDVD(dir/"rewrite.iso",OnceDVD(argv[3],startup,false));
  } else if ((mode=="media" || mode=="editor-media") && argc==4) {
    const auto startup=SymbolStartup(mode=="editor-media");
    WriteDVD(argv[3],OnceDVD(argv[2],startup,false));
  } else if (mode=="check" && argc==4) {
    const auto table=ReadLog(argv[2],false);
    CheckManual(table,argv[3]);
    CheckNative(table.rows);
    CheckFrames(table.rows,false);
    std::cout<<"Checked "<<table.rows.size()<<" native records after MakeHome\n";
  } else if (mode=="compare" && argc==5) {
    const auto stock=ReadLog(argv[2],true,true),native=ReadLog(argv[3],false,true);
    CheckManual(stock,{});
    CheckManual(native,argv[4],stock.manual);
    Compare(stock.rows,native.rows);
    std::cout<<"Checked 96 TempleOS guides and 189 UnholyOS guides after the editor walk\n";
    std::cout<<"Ed opened "<<native.manual.size()<<" native names. The stock DVD had four "
                "lookup failures and ten temporary files that could not be opened\n";
  } else if (mode=="test" && argc==2)
    TestComparison();
  else
    throw std::runtime_error("Expected prepare, media, editor-media, check, compare or test");
  return 0;
} catch (const std::exception &e) {
  std::cerr<<"Symbol comparison failed: "<<e.what()<<'\n';
  return 1;
}
