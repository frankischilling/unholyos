#pragma once

static void VerifyAdamHelp(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"(Ed("HI:Ctrls");)");
  test.wait_text("To create a TempleOS graphic ctrl");
  test.snapshot("ctrls-help");
  test.key("esc");
  test.enter_setup(R"(Ed("HI:God");)");
  test.wait_text("can puppet you.");
  test.snapshot("god-help");
  std::cout<<"Ctrls and God help opened the original documents\n";
}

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
  std::cout<<"DolDoc help opened the original document\n";
}
