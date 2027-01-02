#include "VMwareOnce.hpp"

static std::string AccountTools(bool stock)
{
  // The stock DVD has Psalmody but omits the optional account sources.
  std::string script="\nDirMk(\"B:/TOS\");\n";
  if (stock) {
    for (const char *name:{"MakeTOS","TOSExt","TOSCfg","TOSMisc","TOSDistro","TOSNIST",
                          "TOSToHtml","TOSBlog","TOSHolySpirit","TOSIns"}) {
      const auto file=std::string(name)+".HC";
      script+=StockFile(("Demo/AcctExample/TOS/"+file).c_str(),("B:/TOS/"+file).c_str());
    }
    script+=StockFile("Demo/AcctExample/HomeWrappers.HC","B:/HomeWrappers.HC");
    script+=StockFile("Demo/AcctExample/LightTable.HC","B:/LightTable.HC");
    script+=StockFile("Home/Supplemental/Sup1Utils/FileBMP.HC","B:/FileBMP.HC");
    script+="\nExeFile2(\"B:/FileBMP\");\n";
  } else {
    script+=R"(
Copy("::/Demo/AcctExample/TOS/*.HC.Z","B:/TOS");
Copy("::/Demo/AcctExample/HomeWrappers.HC.Z","B:/HomeWrappers.HC.Z");
)";
  }
  script+=R"(
ExeFile2("::/Apps/Psalmody/Load");
ExeFile2("~/HomeWrappers");
ExeFile2("~/TOS/MakeTOS");
)";
  script+=StockFile("Linux/Fixtures/AccountTools.HC","B:/AccountTools.HC");
  script+=StockFile("Linux/Fixtures/AccountPrograms.HC","B:/AccountPrograms.HC");
  script+=R"(
ExeFile2("B:/AccountTools.HC");
FreshNote(MStrPrint("Fresh account %X DONE\n",account_mask));
ExeFile2("B:/AccountPrograms.HC");
)";
  return script+(stock ? "I64 fresh_programs=AccountPrograms(\"B:/LightTable.HC\");\n" :
                         "I64 fresh_programs=AccountPrograms;\n");
}

static std::string FirstRun(bool stock)
{
  auto script=Source("FreshXCaliber.HC")+"\n";
  // During boot LexExcept enters the debugger. Home runs this probe
  // after Adam can handle jobs and the game has returned.
  if (stock)
    for (const char *name:{"KUSB.HC","USB.HC","DocIDE.HC"})
      script+=StockFile((std::string("Home/Supplemental/Sup1CodeScraps/")+name).c_str(),
                        (std::string("B:/")+name).c_str());
  script+="\n"+Source("SupplementalScraps.HC");
  script+=R"(
FreshNote(MStrPrint("Fresh drafts %X DONE\n",drafts_mask));
)";
  script+=AccountTools(stock);
  script+=R"(
FreshNote(MStrPrint("Fresh programs %X DONE\n",fresh_programs));
FreshNote(MStrPrint("Fresh XCaliber end %d %d %d %d\n",
    fresh_popup,fresh_help,fresh_registry,6*7));
)";
  return script;
}

// DoXCaliber looks for the first-run tip once, after Sleep(100).
// Keep a later dismissal visible in the results even if the game exits.
struct CFreshRun
{
  int64_t popup=-1,help=-1;
};

static CFreshRun ReadFresh(std::istream &in)
{
  CFreshRun run;
  std::string line,extra;
  bool began=false,drafts=false,account=false,programs=false,ended=false;
  while (std::getline(in,line)) {
    if (!line.empty() && line.back()=='\r')
      line.pop_back();
    if (line.starts_with("Fresh drafts ")) {
      Check(began && !drafts && !ended && line=="Fresh drafts 3FFFFFF DONE",
            "Unexpected supplemental compiler results");
      drafts=true;
      continue;
    }
    if (line.starts_with("Fresh account ")) {
      Check(drafts && !account && !ended && line=="Fresh account 7FF DONE",
            "Unexpected account tool results");
      account=true;
      continue;
    }
    if (line.starts_with("Fresh programs ")) {
      Check(account && !programs && !ended && line=="Fresh programs FFF DONE",
            "Unexpected installer or account LightTable result");
      programs=true;
      continue;
    }
    if (!line.starts_with("Fresh XCaliber "))
      continue;
    if (line=="Fresh XCaliber start 0") {
      Check(!began,"Duplicate X-Caliber start");
      began=true;
    } else {
      Check(programs && !ended && line.starts_with("Fresh XCaliber end "),
            "Unexpected X-Caliber record");
      std::istringstream fields(line.substr(sizeof("Fresh XCaliber end ")-1));
      int64_t entries,answer;
      Check((fields>>run.popup>>run.help>>entries>>answer) && !(fields>>extra) &&
            entries==6 && answer==42,"Missing registry entry or terminal result");
      Check(run.popup>=0 && run.popup<=30000000,"No first-run tip");
      Check(run.help==-1 || (run.help>=3000000 && run.help>=run.popup && run.help<=30000000),
            "Invalid time for additional input");
      ended=true;
    }
  }
  Check(ended && in.eof(),"Missing X-Caliber result");
  return run;
}

static void TestFresh()
{
  constexpr auto start="Fresh XCaliber start 0\r\nFresh drafts 3FFFFFF DONE\n";
  constexpr auto account="Fresh account 7FF DONE\nFresh programs FFF DONE\n";
  constexpr auto end="Fresh XCaliber end 24100 -1 6 42\r\n";
  auto read=[&](std::string tail) {
    std::istringstream in("Boot\n"+std::string(start)+tail);
    return ReadFresh(in);
  };
  Check(read(std::string(account)+end).help==-1 &&
        read(std::string(account)+"Fresh XCaliber end 160000 3001200 6 42\n").help==3001200,
        "X-Caliber samples were misclassified");
  for (auto bad:{"",start,"Fresh drafts BAD DONE","Fresh XCaliber start 1",
                 "Fresh account 7FF DONE\nFresh account 7FF DONE",
                 "Fresh account 7FE DONE\nFresh programs FFF DONE",
                 "Fresh account 7FF DONE extra\nFresh programs FFF DONE",
                 "Fresh account 7FF DONE","Fresh programs FFF DONE",
                 "Fresh account 7FF DONE\nFresh programs FFE DONE",
                 "Fresh account 7FF DONE\nFresh programs FFF DONE extra",
                 "Fresh account 7FF DONE\nFresh programs FFF DONE\nFresh programs FFF DONE"}) {
    try {
      read(std::string(bad)+"\n"+end);
    } catch (const std::runtime_error &) {
      continue;
    }
    throw std::runtime_error("Accepted an invalid account result");
  }
  for (auto tail:{"","Fresh XCaliber end -1 -1 6 42",
                  "Fresh XCaliber end 25000 2999999 6 42","Fresh XCaliber end 25000 -1 0 42",
                  "Fresh XCaliber end 25000 -1 6 4","Fresh XCaliber end 25000 -1 6 42 1",
                  "Fresh XCaliber end 25000 -1 6 42\nFresh XCaliber end 24100 -1 6 42"}) {
    try {
      read(std::string(account)+tail);
    } catch (const std::runtime_error &) {
      continue;
    }
    throw std::runtime_error("Accepted an invalid X-Caliber sample");
  }
  std::cout<<"Verified fresh registry, supplemental diagnostics, account programs and first-run tip checks\n";
}

int main(int argc,char **argv)
try {
  const std::string_view mode=argc>1 ? argv[1] : "";
  if (mode=="prepare" && argc==5) {
    const fs::path dir=argv[4];
    Check(fs::create_directories(dir),"Choose a new directory for the first-run test");
    WriteDVD(dir/"stock.iso",OnceDVD(argv[2],FirstRun(true),true));
    WriteDVD(dir/"rewrite.iso",OnceDVD(argv[3],FirstRun(false),false));
  } else if ((mode=="report" || mode=="unassisted") && argc>=3) {
    bool helped=false;
    for (int i=2;i<argc;i++) {
      std::ifstream in(argv[i]);
      auto result=ReadFresh(in);
      std::cout<<argv[i]<<": first tip at "<<result.popup<<" us";
      if (result.help>=0) {
        std::cout<<", repeated keys at "<<result.help<<" us\n";
        helped=true;
      } else
        std::cout<<", returned unassisted\n";
    }
    Check(mode!="unassisted" || !helped,"One or more runs required additional input");
  } else if (mode=="test" && argc==2)
    TestFresh();
  else
    throw std::runtime_error("Expected prepare, report, unassisted or test");
  return 0;
} catch (const std::exception &error) {
  std::cerr<<"X-Caliber test failed: "<<error.what()<<'\n';
  return 1;
}
