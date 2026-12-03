#pragma once

static void RunRawGraphicsDemo(CCharacterGraphicsTest &test,
                               std::string_view name,std::string_view marker)
{
  std::string command="ExeFile(\"";
  command+=name;
  command+=test.reference?".HC.Z\");\"":".HC\");\"";
  command+=marker;
  command+=" %d\\n\",6*7;";
  test.enter_setup(command);
}

static void VerifyGraphicsCPULoad(CCharacterGraphicsTest &test)
{
  RunRawGraphicsDemo(test,"GraphicsCPULoad","Load result");
  const auto terminal=test.visible(test.wait_text("Load result 42"));
  std::ofstream(test.dir/"graphics-cpu-load.txt") << terminal;
  Check(terminal.find("001 Cores")!=std::string::npos,
        "GraphicsCPULoad did not report the single CPU");
  const std::regex entry(R"(Rate: *([0-9]+\.[0-9]) FPS  Load@30Hz: *([0-9]+\.[0-9])%)");
  std::vector<double> rates;
  for (auto i=std::sregex_iterator(terminal.begin(),terminal.end(),entry);
       i!=std::sregex_iterator();++i) {
    const auto rate=std::stod((*i)[1]);
    const auto load=std::stod((*i)[2]);
    constexpr double rounding=0.051;
    Check(rate>0 && (rate+rounding)*(load+rounding)>=3000 &&
                     (rate-rounding)*std::max(0.0,load-rounding)<=3000,
          "GraphicsCPULoad reported an inconsistent rate and 30 Hz load");
    rates.push_back(rate);
  }
  Check(rates.size()==32,"GraphicsCPULoad did not report 32 VGA transfers");
  std::sort(rates.begin(),rates.end());
  std::cout << "GraphicsCPULoad reported 32 VGA transfers at a median "
            << (rates[15]+rates[16])/2 << " full-screen writes/s\n";
}

static void VerifyRawGraphicsPicture(CCharacterGraphicsTest &test,
                                     const char *name,uint64_t expected)
{
  const auto path=test.dir/(std::string(name)+".ppm");
  const auto deadline=Clock::now()+6s;
  do {
    test.vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
                    path.string()+R"("}})");
    uint64_t hash=14695981039346656037ULL;
    for (auto byte:ReadVGA(path))
      hash=(hash^byte)*1099511628211ULL;
    if (hash==expected)
      return;
    std::this_thread::sleep_for(25ms);
  } while (Clock::now()<deadline);
  throw std::runtime_error(std::string(name)+" did not draw its VGA pattern");
}

static void VerifyRawGraphicsDemos(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);ms.show=FALSE;");
  test.enter_setup(R"(Cd("T:/Demo/Lectures");)");
  test.wait_text("T:/Demo/Lectures>");
  test.enter_setup("DocClear(,1);");
  VerifyGraphicsCPULoad(test);

  // FNV-1a of each 640 by 480 RGB image captured from the stock DVD.
  RunRawGraphicsDemo(test,"MiniGrLib","Mini result");
  VerifyRawGraphicsPicture(test,"mini-graphics",0xCDE0E797B5C6DF6DULL);
  test.wait_text("Mini result 42");

  RunRawGraphicsDemo(test,"ScrnMemory","Screen result");
  VerifyRawGraphicsPicture(test,"screen-memory",0x832B426D40E98465ULL);
  test.wait_text("Screen result 42");
  std::cout << "MiniGrLib and ScrnMemory matched the stock VGA images and returned to the prompt\n";
}
