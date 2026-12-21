#pragma once

static void VerifyDocDisplay(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/DitherDrawProbe.HC"),true,true,true);
  test.wait_text_at_column("Dither draw F DONE",1);
  std::cout << "Dither draw F DONE\n";
  test.cmd(R"(PutChars(0x447F431F4241);"\nRaw keys %d\n",6*7;)");
  const auto keys=test.visible(test.wait_text("Raw keys 42"));
  std::ofstream(test.dir/"raw-keys.txt")<<keys;
  Check(keys.find("AB CD")!=std::string::npos,
        "DolDoc did not keep shift-space and ignore 0x7F in PutChars");
  test.enter_setup(R"(Cd("T:/Demo/DolDoc");)");
  test.wait_text("T:/Demo/DolDoc>");
  test.enter_setup("DocClear(,1);");
  test.enter_setup(test.reference ? R"(ExeFile("CursorMove.HC.Z");)" :
                                    R"(ExeFile("CursorMove.HC");)");

  std::array<std::string,10> rows;
  for (size_t y=0;y<rows.size();y++) {
    for (size_t x=0;x<10;x++) {
      if (x)
        rows[y]+=' ';
      rows[y]+=std::to_string(1000+10*x+y).substr(1);
    }
  }
  test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    const auto start=screen.find(rows.front());
    if (start==std::string::npos || start+9*81+rows.back().size()>screen.size())
      return false;
    for (size_t y=1;y<rows.size();y++)
      if (screen.compare(start+y*81,rows[y].size(),rows[y]))
        return false;
    return true;
  },"The original CursorMove demo did not place all 100 numbers");
  test.snapshot("cursor-move");
  std::cout<<"CursorMove drew the 10 by 10 number grid\n";

  test.enter_setup("DocClear(,1);");
  test.enter_setup(test.reference ? R"(ExeFile("CallBack.HC.Z");)" :
                                    R"(ExeFile("CallBack.HC");)");
  const std::regex date(R"([0-9]{2}/[0-9]{2}/[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2})");
  const std::regex timer(R"(([0-9]+)=[0-9]{2}:[0-9]{2}:[0-9]{2})");
  uint64_t ticks=0;
  std::string date_text;
  test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    std::smatch count,clock;
    if (!std::regex_search(screen,count,timer) || !std::regex_search(screen,clock,date))
      return false;
    ticks=std::stoull(count[1]);
    date_text=clock[0];
    return true;
  },"The original CallBack demo did not show both clocks");
  test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    std::smatch count,clock;
    return std::regex_search(screen,count,timer) && std::stoull(count[1])>ticks &&
           std::regex_search(screen,clock,date) && clock[0]!=date_text;
  },"The original CallBack demo did not update both clocks");
  test.snapshot("tag-callback");

  test.enter_setup("UndoIt;");
  test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    return !std::regex_search(screen,timer) && std::regex_search(screen,date);
  },"UndoIt did not clear the border clock");
  std::cout<<"CallBack updated both clocks and cleared the border clock\n";
}
