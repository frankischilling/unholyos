#pragma once

static void VerifyBitmapTransform(CCharacterGraphicsTest &test,bool upload)
{
  test.vm.ResetDeadline(120s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference || upload) {
    test.enter_setup("CBlkDev *btbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.enter_setup("btbd->max_blk=511;BlkDevAdd(btbd,,0,1);Drv('B');");
    test.upload(fs::absolute("Linux/Fixtures/BitmapTransformProbe.HC"),false,false);
    test.enter_setup(R"(FileWrite("BT.HC",cgprobe,StrLen(cgprobe));Free(cgprobe);)");
    test.enter_setup(R"(DocClear(,1);ExeFile("BT.HC");)");
  } else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/BitmapTransformProbe.HC");)");
  std::string screen;
  const std::regex last(R"(Bitmap time 2 [0-9A-F]{16} [0-9]+ DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,last);
  },"Transformed bitmap probe did not finish",1000);
  const std::regex cases(R"(Bitmap cases 7F DONE)");
  std::smatch match;
  Check(std::regex_search(screen,match,cases),"Bitmap state or return values differ");
  const std::regex detail(R"(Bitmap case [0-6] [0-9A-F]{16} -?[0-9]+ [0-9A-F]{16})");
  constexpr std::string_view stock[]{
      "Bitmap case 0 98441BCA1906377F 7 0123456789ABCDEF",
      "Bitmap case 1 CFCDBAC6FA29A467 77 0123456789ABCDEF",
      "Bitmap case 2 7528E42C833C6ADE 9 0123456789ABCDEF",
      "Bitmap case 3 7534F21145C02726 7 0123456789ABCDEF",
      "Bitmap case 4 29967ABFAE3A5DFA 5 0123456789ABCDEF",
      "Bitmap case 5 F0C5FA96911C873C 7 3635594FE4FE007F",
      "Bitmap case 6 03744259D2E60865 9 0123456789ABCDEF"};
  unsigned cases_seen=0;
  for (std::sregex_iterator i(screen.begin(),screen.end(),detail),end;i!=end;++i) {
    Check(cases_seen<std::size(stock) && i->str()==stock[cases_seen],
          "Bitmap color/depth raster, db_z, random state or extents differ from TempleOS");
    std::cout<<i->str()<<'\n';
    cases_seen++;
  }
  Check(cases_seen==std::size(stock),"Missing transformed bitmap cases");
  const std::regex timings(R"(Bitmap time ([0-2]) ([0-9A-F]{16}) ([0-9]+) DONE)");
  unsigned count=0;
  for (std::sregex_iterator i(screen.begin(),screen.end(),timings),end;i!=end;++i) {
    Check(std::stoul((*i)[1])==count,"Bitmap timing sequence differs");
    Check((*i)[2]=="9D4554EE66350D2C","Transformed bitmap benchmark raster differs from TempleOS");
    std::cout<<"Bitmap time "<<(*i)[1]<<' '<<(*i)[2]<<' '<<(*i)[3]<<" us\n";
    count++;
  }
  Check(count==3,"Missing transformed bitmap timing samples");
}
