#pragma once

static void VerifyDolDocHelp(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"("DDH %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("DDH ",{16,1,1});
  test.enter_setup(R"(Ed("HI:DolDoc");)");
  const auto heading=test.visible(test.wait([](const auto &cells) {
    return CCharacterGraphicsTest::visible(cells).find("DolDoc in memory")!=std::string::npos;
  },"Missing DolDoc help heading",900));
  test.click_cell(heading.find("DolDoc in memory"),mouse);
  test.wait_text("DolDoc Overview");
  test.wait_text("DolDoc is a TempleOS document type");
  test.snapshot("doldoc-overview");
  std::cout<<"DolDoc help opened the original overview from its index heading\n";
}
