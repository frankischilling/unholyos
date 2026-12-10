#pragma once

static void VerifyHorizontalLines(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/HorizontalLinesProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/HorizontalLinesProbe.HC");)");

  const std::regex result(R"((^|\n). *Horizontal lines (6A14D004C93F7AA5) ([0-9]+) DONE)");
  std::smatch match;
  std::string screen;
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,result);
  },"The horizontal line benchmark did not produce the reference checksum",1000);
  Check(screen.find("Horizontal line checks 1F DONE")!=screen.npos,
        "Horizontal lines changed the raster, depth buffer, extents or dither");
  std::cout<<"Horizontal line checksum "<<match[2]<<" in "<<match[3]<<" us\n";

  const std::regex depth(R"((^|\n). *Horizontal depth (6A14D004C93F7AA5) ([0-9]+) DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,depth);
  },"The depth line benchmark did not produce the reference checksum",1000);
  Check(screen.find("Horizontal depth checks 3F DONE")!=screen.npos,
        "Horizontal spans changed depth tests, interpolation, dither or row padding");
  std::cout<<"Horizontal depth checksum "<<match[2]<<" in "<<match[3]<<" us\n";

  const std::regex vertical(R"((^|\n). *Vertical lines (411B8D7ACBC50BA5) ([0-9]+) DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,vertical);
  },"The vertical line benchmark did not produce the expected checksum",1000);
  Check(screen.find("Axis line checks 7F DONE")!=screen.npos,
        "Axis lines changed clipping, depth, XOR, extents or dither");
  std::cout<<"Vertical line checksum "<<match[2]<<" in "<<match[3]<<" us\n";

  const std::regex xor_lines(R"((^|\n). *Axis XOR (BFF773B20ECF6325) ([0-9]+) DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,xor_lines);
  },"The axis XOR benchmark did not produce the expected checksum",1000);
  std::cout<<"Axis XOR checksum "<<match[2]<<" in "<<match[3]<<" us\n";

  const std::regex gradient_h(R"((^|\n). *Gradient horizontal (3D72FD39F1490325) ([0-9]+) DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,gradient_h);
  },"The horizontal gradient span did not produce the expected checksum",1000);
  Check(screen.find("Depth span checks 7F DONE")!=screen.npos,
        "Depth spans changed clipping, interpolation, depth tests or fallback drawing");
  std::cout<<"Horizontal gradient checksum "<<match[2]<<" in "<<match[3]<<" us\n";

  const std::regex gradient_v(R"((^|\n). *Gradient vertical (94F3B7CD19817325) ([0-9]+) DONE)");
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,gradient_v);
  },"The vertical gradient span did not produce the expected checksum",1000);
  std::cout<<"Vertical gradient checksum "<<match[2]<<" in "<<match[3]<<" us\n";
  test.wait_text("Window dither 1 DONE");
  std::cout<<"Window depth dither matched clipped pixels and RNG state\n";
  test.wait_text("Offscreen dither 1 DONE");
  std::cout<<"Offscreen depth dither matched both axes, padding and RNG state\n";
}
