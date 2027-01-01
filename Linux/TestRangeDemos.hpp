#pragma once

static void VerifyRangeDemos(CCharacterGraphicsTest &test,std::string_view cpus)
{
  Check(cpus=="1" || cpus=="4","The range demos expect one or four vCPUs");
  const auto cpu_count=std::stoul(std::string(cpus));
  test.vm.ResetDeadline(240s);
  test.cmd("WinMax;AutoComplete(0);");
  auto run=[&](const std::string &path,const std::string &marker) {
    // DocClear can still be queued when the host reads the previous frame.
    const auto done=marker+" 42";
    test.cmd("DocClear(,1);");
    test.cmd("ExeFile(\"::/"+path+(test.reference ? ".Z" : "")+
             "\");\""+marker+" %d\\n\",6*7;");
    const auto cells=test.wait([&](const auto &frame) {
      const auto screen=test.visible(frame);
      return screen.find(done)!=screen.npos ||
             screen.find("ERROR:")!=screen.npos;
    },"The range demo did not return",6500);
    const auto screen=test.visible(cells);
    Check(screen.find("ERROR:")==screen.npos && screen.find(done)!=screen.npos,
          ("The original range demo failed\n"+screen).c_str());
    return screen;
  };

  const auto split=run("Demo/Templates/MultiCore1.HC","Range done");
  std::ofstream(test.dir/"multicore-template.txt")<<split;
  Check(split.find("Grand total:4950")!=split.npos,
        "MultiCore1 computed the wrong total");
  for (size_t cpu=0;cpu<cpu_count;cpu++) {
    const auto lo=100*cpu/cpu_count, hi=100*(cpu+1)/cpu_count-1;
    const auto sum=(lo+hi)*(hi-lo+1)/2;
    const auto record="Core#"+std::to_string(cpu)+":"+std::to_string(lo)+"-"+
                      std::to_string(hi)+":"+std::to_string(sum);
    Check(split.find(record)!=split.npos,"MultiCore1 omitted a core's range or sum");
  }

  const auto pairs=run("Demo/MagicPairs.HC","Pairs done");
  std::ofstream(test.dir/"magic-pairs.txt")<<pairs;
  Check(pairs.find("N:1000000 SqrtPrimes:168 CbrtPrimes:25 PowersOfPrimes:404")!=
        pairs.npos,"MagicPairs changed its prime table report");
  const std::regex record(R"(^. *([0-9]+):([0-9]+) *$)",std::regex_constants::multiline);
  using Pair=std::pair<unsigned long,unsigned long>;
  std::vector<Pair> actual;
  for (auto it=std::sregex_iterator(pairs.begin(),pairs.end(),record);
       it!=std::sregex_iterator();++it)
    actual.emplace_back(std::stoul((*it)[1]),std::stoul((*it)[2]));
  std::sort(actual.begin(),actual.end());
  constexpr Pair expected[]{
      {48,75},{140,195},{1050,1925},{1575,1648},{2024,2295},{5775,6128},
      {8892,16587},{9504,20735},{62744,75495},{186615,206504},
      {196664,219975},{199760,309135},{266000,507759},{312620,549219},
      {526575,544784},{573560,817479}};
  Check(std::equal(actual.begin(),actual.end(),std::begin(expected),std::end(expected)),
        "MagicPairs differs from the stock pair list");
  const std::regex result(R"(Found:16 Time: *([0-9]+\.[0-9]+))");
  std::smatch match;
  Check(std::regex_search(pairs,match,result),"MagicPairs did not report a count and time");
  std::cout<<"MagicPairs found 16 pairs in "<<match[1]<<" s on "
           <<cpus<<" vCPUs\n";
}
