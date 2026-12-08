#pragma once

#include "TestDontProbe.hpp"

#include "../Adam/Gr/GrGlbls.hpp"
#include "TestRainDrops.hpp"
#include "TestMassSpring.hpp"
#include "TestGrModels.hpp"
#include "TestBudget.hpp"
#include "TestPsalmody.hpp"
#include "TestRawGraphicsDemos.hpp"
#include "TestTransformDemo.hpp"
#include "TestGraphicsAnimations.hpp"
#include "TestHanoiMouse.hpp"
#include "TestMathAudioDemo.hpp"
#include "TestSunMoon.hpp"
#include "TestPrimes.hpp"
#include "TestMPRadix.hpp"
#include "TestCompilerLectures.hpp"
#include "TestAssemblerDemos.hpp"
#include "TestInFileDemos.hpp"
#include "TestF64FileDemos.hpp"
#include "TestCarryDemo.hpp"
#include "TestTimeIns.hpp"
#include "TestDolDocConversion.hpp"
#include "TestDolDocDemos.hpp"
#include "TestStatementDiagnostics.hpp"
#include "TestGlobalInitializers.hpp"
#include "TestFontEditor.hpp"
#include "TestPickingDemos.hpp"
#include "TestLightTable.hpp"
#include "TestScrollBars.hpp"
#include "TestZoomPlanes.hpp"
#include "TestTextForeground.hpp"
#include "TestWallPaperFish.hpp"
#include "TestWallPaperCtrl.hpp"
#include "TestSliderDemo.hpp"
#include "TestDriveReports.hpp"
#include "TestCartesian.hpp"
#include "TestPoleZeros.hpp"
#include "TestPredatorPrey.hpp"
#include "TestTaskReport.hpp"
#include "TestDocList.hpp"
#include "TestDolDocHelp.hpp"
#include "TestLife.hpp"
#include "TestClickCallBack.hpp"
#include "TestDocDisplay.hpp"

static void VerifyGridDemo(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  test.cmd("WinMax;AutoComplete(0);MsSet(160,160);");
  test.enter_setup(R"(Cd("T:/Demo/Graphics");)");
  test.wait_text("T:/Demo/Graphics>");
  test.enter_setup(R"("GRID %X %X %X\n",&gr.fp_draw_ms,&ms_grid.snap,&ms_grid.x;)");
  const auto [draw,snap,spacing] = test.addresses("GRID ",{8,1,16});
  const auto previous_draw = ReadPhysical<1>(vm,draw);
  const auto previous_snap = ReadPhysical<1>(vm,snap,'b');
  const auto previous_spacing = ReadPhysical<2>(vm,spacing);
  constexpr auto five = std::bit_cast<uint64_t>(5.0);
  test.enter_setup(test.reference ? R"(ExeFile("Grid.HC.Z");)" :
                                    R"(ExeFile("Grid.HC");)");
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,draw)!=previous_draw &&
           ReadPhysical<1>(vm,snap,'b')[0] &&
           ReadPhysical<2>(vm,spacing)==std::array<uint64_t,2>{five,five};
  },"Grid did not install its five-pixel snap grid",300);
  MouseButton(vm,"left",true);
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,draw)==previous_draw &&
           ReadPhysical<1>(vm,snap,'b')==previous_snap &&
           ReadPhysical<2>(vm,spacing)==previous_spacing;
  },"Grid did not restore the prior cursor and spacing",300);
  MouseButton(vm,"left",false);
  std::cout << "Grid installed its five-pixel snap grid and restored the cursor\n";
}

static void VerifyLinesDemo(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"(Cd("T:/Demo/Graphics");)");
  test.wait_text("T:/Demo/Graphics>");
  test.enter_setup(R"("LINE %X %X %X\n",gr.dc->body,Fs,Fs;)");
  const auto canvas = test.addresses("LINE ",{640*480,8,8})[0];
  const auto file = test.dir / "lines-canvas.bin";
  auto layer = [&] {
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
               std::to_string(canvas)+R"(,"size":307200,"filename":")"+
               file.string()+R"("}})");
    return FileRead(file);
  };
  const auto empty = layer();
  Check(empty.size()==640*480 &&
            std::all_of(empty.begin(),empty.end(),[](uint8_t pixel) {
              return pixel==255;
            }),"Expected a transparent graphics layer");
  test.enter_setup(test.reference ? R"(ExeFile("Lines.HC.Z");)" :
                                    R"(ExeFile("Lines.HC");)");
  test.wait([&](const auto &) {return layer()!=empty;},
            "Lines did not draw into the graphics layer",300);
  test.key("x");
  test.wait([&](const auto &) {return layer()==empty;},
            "Lines did not clear the graphics layer",300);
  test.enter_setup(R"("Lines result %d\n",6*7;)");
  test.wait_text("Lines result 42");
  std::cout << "Lines drew, cleared, and returned to the HolyC prompt\n";
}

static void VerifyNetOfDots(CCharacterGraphicsTest &test)
{
  EnterGraphicsDemo(test);
  test.enter_setup(R"("DOT %X %X %X\n",gr.dc->body,gr.dc2->body,&winmgr.updates;)");
  constexpr size_t screen_bytes=640*480;
  const auto [canvas,composed,updates]=test.addresses("DOT ",{screen_bytes,screen_bytes,8});
  auto pixels=[&](uint64_t addr,size_t size,std::string_view name) {
    auto path=test.dir/(std::string(name)+".bin");
    test.vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
                    std::to_string(addr)+R"(,"size":)"+std::to_string(size)+
                    R"(,"filename":")"+path.string()+R"("}})");
    auto bytes=FileRead(path);
    Check(bytes.size()==size,"Incomplete canvas capture");
    return bytes;
  };
  const auto empty=pixels(canvas,screen_bytes,"net-of-dots-empty");
  Check(std::all_of(empty.begin(),empty.end(),[](auto p) {return p==0xFF;}),
        "Expected a transparent graphics canvas");
  test.enter_setup(test.reference ? R"(ExeFile("NetOfDots.HC.Z");)" :
                                    R"(ExeFile("NetOfDots.HC");)");
  test.wait_text("PRESS A KEY");
  const auto drawing=pixels(canvas,screen_bytes,"net-of-dots-canvas");
  uint64_t hash=14695981039346656037ULL;
  for (auto pixel:drawing)
    hash=(hash^pixel)*1099511628211ULL;
  Check(hash==0xFF9D751C4FF51C65ULL,
        "NetOfDots canvas differs from the pinned TempleOS DVD");
  test.wait([&](const auto &) {
    const auto rgb=CaptureDemoVGA(test,"net-of-dots");
    const auto &red=vga_colors[4];
    for (size_t i=0;i<drawing.size();i++)
      if (drawing[i]==4 && !std::equal(red.begin(),red.end(),rgb.begin()+3*i))
        return false;
    return true;
  },"Not all NetOfDots pixels reached VGA",70);
  test.key("x");
  test.wait([&](const auto &) {
    return pixels(canvas,screen_bytes,"net-of-dots-cleared")==empty;
  },"NetOfDots did not clear the canvas",70);
  test.wait_text("T:/Demo/Graphics>");

  // Check a transparent span, an opaque palette span, and mixed byte values.
  constexpr size_t offset=640*340, length=384;
  const auto background=pixels(composed+offset,length,"canvas-background");
  test.enter_setup("U8 *dotp=gr.dc->body+640*340;I64 doti;");
  test.enter_setup("for(doti=32;doti<64;doti++) dotp[doti]=doti&15;");
  test.enter_setup("for(doti=0;doti<256;doti++) dotp[64+doti]=doti;");
  test.enter_setup("for(doti=320;doti<384;doti+=3) dotp[doti]=0x80+doti%64;");
  auto wanted=background;
  for (size_t i=32;i<64;i++)
    wanted[i]=i&15;
  for (size_t i=0;i<255;i++)
    wanted[64+i]=i;
  for (size_t i=320;i<384;i+=3)
    wanted[i]=0x80+i%64;
  const auto first=ReadPhysical<1>(test.vm,updates)[0];
  test.wait([&](const auto &) {
    return ReadPhysical<1>(test.vm,updates)[0]>first+2 &&
        pixels(composed+offset,length,"canvas-composed")==wanted;
  },"Canvas did not preserve the exact indexed pixels",100);
  std::cout << "NetOfDots drew through VGA, cleared and returned to the prompt\n"
               "Canvas preserved transparent, opaque and mixed indexed pixels\n";
}

static void VerifyPaletteDemo(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.cmd("WinMax;AutoComplete(0);ms.show=FALSE;");
  test.enter_setup("CBGR48 pda[16],pdb[16];");
  test.enter_setup("GrPaletteGet(pda);");
  test.enter_setup(R"(Cd("T:/Demo/Graphics");)");
  test.wait_text("T:/Demo/Graphics>");
  test.enter_setup(test.reference ? R"(ExeFile("Palette.HC.Z");)"
                                  : R"(ExeFile("Palette.HC");)");

  auto capture = [&](const char *phase, auto match) {
    const auto path = test.dir / (std::string(phase)+".ppm");
    const auto deadline = Clock::now()+8s;
    do {
      test.vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
                      path.string()+R"("}})");
      if (match(ReadVGA(path)))
        return;
      std::this_thread::sleep_for(50ms);
    } while (Clock::now()<deadline);
    throw std::runtime_error(std::string("Palette demo did not show ")+phase);
  };
  capture("gray",[](const Bytes &rgb) {
    std::set<uint8_t> shades;
    for (size_t i=0;i<rgb.size();i+=3) {
      if (rgb[i]!=rgb[i+1] || rgb[i]!=rgb[i+2])
        return false;
      shades.insert(rgb[i]);
    }
    return shades.size()==16;
  });
  test.key("spc");
  capture("yellow",[](const Bytes &rgb) {
    for (size_t i=0;i<rgb.size();i+=3)
      if (rgb[i]==255 && rgb[i+1]==255 && !rgb[i+2])
        return true;
    return false;
  });
  test.key("spc");
  test.enter_setup("GrPaletteGet(pdb);");
  test.enter_setup(R"("Palette restored %d\n",!MemCmp(pda,pdb,128);)");
  test.wait_text("Palette restored 1");
  std::cout << "Palette showed 16 grays, changed white to yellow and restored all 16 colors\n";
}

static void VerifyPanText(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd(R"("PANADDR %X %X %X\n",&gr.pan_text_x,&gr.pan_text_y,&winmgr.updates;)");
  const auto [x,y,updates] = test.addresses("PANADDR ");
  Check(y==x+8,"Text pan fields are not consecutive");
  const auto before = ReadPhysical<1>(test.vm,updates)[0];
  test.type(R"PAN(ExeFile("::/Demo/Graphics/PanText.HC");"Pan result %d\n",6*7;)PAN");
  test.vm.Hmp("sendkey ret 35");

  // Poll across the animation without requiring a sample at every Sleep.
  unsigned directions = 0;
  const auto deadline = Clock::now()+8s;
  while (Clock::now()<deadline) {
    const auto offsets = ReadPhysical<2>(test.vm,x);
    const int64_t dx = offsets[0], dy = offsets[1];
    Check(dx>=-7 && dx<=7 && dy>=-7 && dy<=7 && !(dx && dy),
          "PanText left the reference offset range");
    if (dx>0) directions |= 1;
    if (dx<0) directions |= 2;
    if (dy>0) directions |= 4;
    if (dy<0) directions |= 8;
    if (directions==15 && !dx && !dy)
      break;
    std::this_thread::sleep_for(3ms);
  }
  Check(directions==15,"PanText did not pan in all four directions");
  test.wait_text("Pan result 42");
  Check(ReadPhysical<2>(test.vm,x)==std::array<uint64_t,2>{0,0},
        "PanText did not restore the text origin");
  Check(ReadPhysical<1>(test.vm,updates)[0]>before,
        "The window manager did not refresh during PanText");
  std::cout << "PanText panned both axes and restored the text origin\n";
}

static void VerifyDigitalLogic(CCharacterGraphicsTest &test)
{
  test.cmd(R"(ExeFile("T:/Apps/Logic/Run.HC");)");
  test.wait_text("0 Gate:");
  test.cmd("not");
  test.wait_text("1 Gate:");
  test.key("ret");
  test.wait_text("Table size in hex");
  test.cmd("0x10");
  test.wait_text("Input A:");
  test.cmd("0xA");
  test.wait_text("Input B:");
  test.key("ret");
  test.wait_text("Output A:");
  test.cmd("5");
  test.wait_text("Output B:");
  test.key("ret");
  const auto screen = test.dir / "logic-not.ppm";
  // FNV-1a of the stock DVD's NOT gate, wire and labels in 24-bit RGB.
  bool matched = false;
  for (unsigned frame = 0; frame < 100 && !matched; frame++) {
    test.vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
                    screen.string() + R"("}})");
    const auto rgb = ReadVGA(screen);
    uint64_t hash = 14695981039346656037ULL;
    for (unsigned y = 19; y < 49; y++)
      for (unsigned i = (640*y+40)*3; i < (640*y+155)*3; i++)
        hash = (hash ^ rgb[i]) * 1099511628211ULL;
    matched = hash == 0x28F880A33E11F3D1ULL;
    if (!matched)
      std::this_thread::sleep_for(30ms);
  }
  Check(matched, "Digital Logic's NOT circuit differs from the stock DVD");
  test.key("spc");
  test.wait_text("T:/Apps/Logic>");
  test.cmd(R"("Logic result %d %d %d\n",output_found,passes,num_sel_gates;)");
  test.wait_text("Logic result 5 2 1");
  std::cout << "Digital Logic solved the NOT truth table and returned to the prompt\n";
}

static uint64_t DictionaryExtent(const Bytes &disc, const char *name)
{
  auto root = ReadLE(disc, 88 * BLK_SIZE + 24, 8);
  for (const auto *directory : {"Adam", "AutoComplete"})
    root = ReadLE(disc, FindRedSeaEntry(disc, root, directory) + 40, 8);
  const auto entry = FindRedSeaEntry(disc, root, name);
  Check(ReadLE(disc, entry + 48, 8) > 4096 * BLK_SIZE + 2 * DVD_BLK_SIZE,
        "Dictionary is too small for the DVD error probe");
  return ReadLE(disc, entry + 40, 8);
}

static void VerifyAtapiRetry(CCharacterGraphicsTest &test, const Bytes &disc,
                              const char *name, uint64_t first,
                              uint64_t fault_block)
{
  constexpr auto blocks = DVD_BLK_SIZE / BLK_SIZE;
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd(std::string(R"(CFile *dvd_file=FOpen("::/Adam/AutoComplete/)") +
           name + R"(","r");)");
  test.cmd("U8 *dvd_data=CAlloc(" + std::to_string(DVD_BLK_SIZE) + ");");
  test.cmd("I64 dvd_ok=dvd_file && FBlkRead(dvd_file,dvd_data," +
           std::to_string(fault_block - first) + "," + std::to_string(blocks) + ");");
  test.cmd(R"("DVDREAD %X %X %X\n",dvd_data,&dvd_ok,dvd_file;)");
  const auto fields = test.addresses("DVDREAD ", {DVD_BLK_SIZE, 8, sizeof(CFile)});
  const auto stats = test.vm.Command(R"({"execute":"query-blockstats"})");
  Check(std::regex_search(stats, std::regex(
            R"("failed_rd_operations"\s*:\s*[1-9][0-9]*)")),
        "QEMU did not report the injected optical read error");
  Check(ReadPhysical<1>(test.vm, fields[1])[0] == 1,
        "ATAPI did not recover the interrupted DVD read");
  const auto capture = test.dir / "dvd-read.bin";
  test.vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
                  std::to_string(fields[0]) + R"(,"size":)" +
                  std::to_string(DVD_BLK_SIZE) + R"(,"filename":")" +
                  capture.string() + R"("}})");
  const auto actual = FileRead(capture);
  Check(actual.size() == DVD_BLK_SIZE &&
            fault_block + blocks <= disc.size() / BLK_SIZE &&
            std::equal(actual.begin(), actual.end(), disc.begin() + fault_block * BLK_SIZE),
        "ATAPI retry returned different DVD bytes");
  test.cmd("FClose(dvd_file);Free(dvd_data);");
  std::cout << "Recovered an ATAPI read error and verified the DVD sector\n";
}

#include "TestHomeDefaultTools.hpp"

static void VerifyRing3Demo(CCharacterGraphicsTest &test)
{
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("I64 ring3_tr=Gs->tss->tr_ring3;");
  test.enter_setup("U8 *ring3_entry=(&sys_gdt)(U8 *)+ring3_tr+4;");
  test.enter_setup("TSSBusy(ring3_tr,ON);I64 ring3_busy=Bt(ring3_entry,9);");
  test.enter_setup(R"(TSSBusy(ring3_tr);"TSS bit %d %d\n",ring3_busy,Bt(ring3_entry,9);)");
  test.wait_text("TSS bit 1 0");
  test.enter_setup("I64 r3n=progress1;U8 *r3gp=IntEntryGet(13);");
  test.enter_setup(test.reference ?
      R"(ExeFile("::/Demo/Lectures/Ring3.HC.Z");)" :
      R"(ExeFile("::/Demo/Lectures/Ring3.HC");)");
  test.wait_text("Progress1 After :");
  test.enter_setup(
      R"("Ring3 run %d %d\n",progress1-r3n,IntEntryGet(13)==r3gp;)");
  test.wait_text("Ring3 run 2 1");
  test.enter_setup("Ring3Demo;");
  test.enter_setup(
      R"("Ring3 repeat %d %d\n",progress1-r3n,IntEntryGet(13)==r3gp;)");
  const auto cells=test.wait_text("Ring3 repeat 4 1");
  std::ofstream(test.dir/"ring3-demo.txt") << test.visible(cells);
  std::cout << "Ring3.HC completed two round trips and restored the GP handler\n";
}

static bool IsDistroBootMode(std::string_view mode)
{
  return mode == "--digital-logic" || mode == "--digital-logic-reference" ||
      mode == "--raindrops" || mode == "--raindrops-reference" ||
      mode == "--mass-spring" || mode == "--mass-spring-reference" ||
      mode == "--gr-models" || mode == "--gr-models-reference" ||
      mode == "--budget" || mode == "--budget-reference" ||
      mode == "--psalmody" || mode == "--psalmody-reference" ||
      mode == "--pan-text" || mode == "--pan-text-reference" ||
      mode == "--text-foreground" || mode == "--text-foreground-reference" ||
      mode == "--zoom-planes" || mode == "--zoom-planes-reference" ||
      mode == "--palette-demo" || mode == "--palette-demo-reference" ||
      mode == "--grid-demo" || mode == "--grid-demo-reference" ||
      mode == "--lines-demo" || mode == "--lines-demo-reference" ||
      mode == "--net-of-dots" || mode == "--net-of-dots-reference" ||
      mode == "--wallpaper-fish" || mode == "--wallpaper-fish-reference" ||
      mode == "--wallpaper-ctrl" || mode == "--wallpaper-ctrl-reference" ||
      mode == "--slider-demo" || mode == "--slider-demo-reference" ||
      mode == "--cartesian" || mode == "--cartesian-reference" ||
      mode == "--task-report" || mode == "--task-report-reference" ||
      mode == "--doc-list" || mode == "--doc-list-reference" ||
      mode == "--doldoc-help" || mode == "--doldoc-help-reference" ||
      mode == "--life-demo" || mode == "--life-demo-reference" ||
      mode == "--life-aot" ||
      mode == "--click-callback" || mode == "--click-callback-reference" ||
      mode == "--doc-display" || mode == "--doc-display-reference" ||
      mode == "--drive-reports" || mode == "--drive-reports-reference" ||
      mode == "--shadow-demo" || mode == "--shadow-demo-reference" ||
      mode == "--char-animation" || mode == "--char-animation-reference" ||
      mode == "--font-editor" || mode == "--font-editor-reference" ||
      mode == "--sprite-plot-3d" || mode == "--sprite-plot-3d-reference" ||
      mode == "--sprite-outline" || mode == "--sprite-outline-reference" ||
      mode == "--sprite-collision" || mode == "--sprite-collision-reference" ||
      mode == "--lattice" || mode == "--lattice-reference" ||
      mode == "--rotate-tank" || mode == "--rotate-tank-reference" ||
      mode == "--common-ancestor" || mode == "--common-ancestor-reference" ||
      mode == "--speedline-demo" || mode == "--speedline-demo-reference" ||
      mode == "--wait-cursor" || mode == "--wait-cursor-reference" ||
      mode == "--pick-demo" || mode == "--pick-demo-reference" ||
      mode == "--pick-3d" || mode == "--pick-3d-reference" ||
      mode == "--light-table" || mode == "--light-table-reference" ||
      mode == "--sprite-raw" || mode == "--sprite-raw-reference" ||
      mode == "--low-pass-filter" || mode == "--low-pass-filter-reference" ||
      mode == "--bounce" || mode == "--bounce-reference" ||
      mode == "--hanoi" || mode == "--hanoi-reference" ||
      mode == "--mouse-demo" || mode == "--mouse-demo-reference" ||
      mode == "--clean-vga" || mode == "--clean-vga-reference" ||
      mode == "--math-audio-demo" || mode == "--math-audio-demo-reference" ||
      mode == "--sun-moon" || mode == "--sun-moon-reference" ||
      mode == "--compiler-lectures" || mode == "--compiler-lectures-reference" ||
      mode == "--mini-compiler" || mode == "--mini-compiler-reference" ||
      mode == "--fixed-point-lecture" || mode == "--fixed-point-lecture-reference" ||
      mode == "--assembler-demos" || mode == "--assembler-demos-reference" ||
      mode == "--infile-demos" || mode == "--infile-demos-reference" ||
      mode == "--f64-file-demos" || mode == "--f64-file-demos-reference" ||
      mode == "--carry-demo" || mode == "--carry-demo-reference" ||
      mode == "--time-ins" || mode == "--time-ins-reference" ||
      mode == "--doldoc-conversion" || mode == "--doldoc-conversion-reference" ||
      mode == "--doldoc-demos" || mode == "--doldoc-demos-reference" ||
      mode == "--statement-diagnostics" || mode == "--statement-diagnostics-reference" ||
      mode == "--global-initializers" || mode == "--global-initializers-reference" ||
      mode == "--scroll-bars" || mode == "--scroll-bars-reference" ||
      mode == "--raw-graphics-demos" || mode == "--raw-graphics-demos-reference" ||
      mode == "--distro-boot" || mode == "--distro-hd-boot" ||
      mode == "--atapi-retry-read" || mode == "--atapi-retry-read-reference" ||
      mode == "--distro-boot-reference" || mode.starts_with("--ring3-demo") ||
      mode == "--stack-grow-demo" || mode == "--stack-grow-demo-reference" ||
      mode == "--home-default-tools" || mode == "--home-default-tools-reference" ||
      mode == "--original-startup" || mode == "--original-startup-reference" ||
      mode == "--original-startup-hd";
}

static bool IsDistroBootCpuMode(std::string_view mode)
{
  if (mode.ends_with("-reference"))
    mode.remove_suffix(sizeof("-reference")-1);
  return mode=="--transform-demo" || mode=="--pole-zeros" ||
         mode=="--predator-prey" || mode=="--primes" || mode=="--mp-radix" ||
         mode=="--shadow-demo" || mode=="--task-report";
}

static int TestDistroBoot(const char *qemu, const fs::path &media,
                          const fs::path &dir, bool hard_drive, bool reference,
                          std::string_view mode, const char *cpus="1")
{
  try {
    if (mode == "--raindrops")
      VerifyHostModuleMedia(media, "Demo/Games/RainDrops.HC", "RainDrops.HC",
                            "Demo/Games");
    if (mode == "--home-default-tools")
      VerifyHostModuleMedia(media,"Linux/Fixtures/HomeDefaultToolsProbe.HC",
                            "HomeDefaultToolsProbe.HC");
    if (mode == "--pan-text")
      VerifyHostModuleMedia(media,"Demo/Graphics/PanText.HC","PanText.HC",
                            "Demo/Graphics");
    if (mode == "--palette-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/Palette.HC","Palette.HC",
                            "Demo/Graphics");
    if (mode == "--grid-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/Grid.HC","Grid.HC",
                            "Demo/Graphics");
    if (mode == "--lines-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/Lines.HC","Lines.HC",
                            "Demo/Graphics");
    if (mode == "--net-of-dots")
      VerifyHostModuleMedia(media,"Demo/Graphics/NetOfDots.HC","NetOfDots.HC",
                            "Demo/Graphics");
    if (mode=="--life-demo" || mode=="--life-aot")
      VerifyHostModuleMedia(media,"Demo/Graphics/Life.HC","Life.HC","Demo/Graphics");
    if (mode == "--wallpaper-fish")
      VerifyHostModuleMedia(media,"Demo/Graphics/WallPaperFish.HC",
                            "WallPaperFish.HC","Demo/Graphics");
    if (mode == "--wallpaper-ctrl")
      VerifyHostModuleMedia(media,"Demo/Graphics/WallPaperCtrl.HC",
                            "WallPaperCtrl.HC","Demo/Graphics");
    if (mode == "--slider-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/Slider.HC","Slider.HC",
                            "Demo/Graphics");
    if (mode == "--cartesian")
      VerifyHostModuleMedia(media,"Demo/Graphics/Cartesian.HC","Cartesian.HC",
                            "Demo/Graphics");
    if (mode == "--doc-list")
      VerifyHostModuleMedia(media,"Demo/DolDoc/Form.HC","Form.HC","Demo/DolDoc");
    if (mode == "--click-callback")
      VerifyHostModuleMedia(media,"Demo/DolDoc/ClickCallBack.HC","ClickCallBack.HC",
                            "Demo/DolDoc");
    if (mode == "--doc-display") {
      for (const char *name : {"CursorMove.HC","CallBack.HC"})
        VerifyHostModuleMedia(media,std::string("Demo/DolDoc/")+name,name,"Demo/DolDoc");
    }
    if (mode=="--predator-prey")
      VerifyHostModuleMedia(media,"Demo/Graphics/PredatorPrey.HC","PredatorPrey.HC",
                            "Demo/Graphics");
    if (mode == "--pole-zeros")
      VerifyHostModuleMedia(media,"Demo/Graphics/PoleZeros.HC","PoleZeros.HC",
                            "Demo/Graphics");
    if (mode == "--drive-reports")
      for (const auto *name:{"BlkDevRep.HC","UnusedSpaceRep.HC"})
        VerifyHostModuleMedia(media,fs::path("Demo/Dsk")/name,name,"Demo/Dsk");
    if (mode == "--transform-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/Transform.HC","Transform.HC",
                            "Demo/Graphics");
    if (mode == "--shadow-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/Shadow.HC","Shadow.HC",
                            "Demo/Graphics");
    if (mode == "--char-animation")
      VerifyHostModuleMedia(media,"Demo/Graphics/CharAnimation.HC","CharAnimation.HC",
                            "Demo/Graphics");
    if (mode == "--ring3-demo")
      VerifyHostModuleMedia(media,"Demo/Lectures/Ring3.HC","Ring3.HC","Demo/Lectures");
    if (mode == "--stack-grow-demo")
      VerifyHostModuleMedia(media,"Demo/StkGrow.HC","StkGrow.HC","Demo");
    if (mode == "--font-editor")
      VerifyHostModuleMedia(media,"Demo/Graphics/FontEd.HC","FontEd.HC","Demo/Graphics");
    if (mode == "--sprite-plot-3d")
      VerifyHostModuleMedia(media,"Demo/Graphics/SpritePlot3D.HC","SpritePlot3D.HC",
                            "Demo/Graphics");
    if (mode=="--sprite-collision")
      VerifyHostModuleMedia(media,"Demo/Graphics/Collision.HC","Collision.HC","Demo/Graphics");
    if (mode=="--lattice")
      VerifyHostModuleMedia(media,"Demo/Graphics/Lattice.HC","Lattice.HC","Demo/Graphics");
    if (mode == "--rotate-tank")
      VerifyHostModuleMedia(media,"Demo/Graphics/RotateTank.HC","RotateTank.HC",
                            "Demo/Graphics");
    if (mode == "--common-ancestor")
      VerifyHostModuleMedia(media,"Demo/Graphics/CommonAncestor.HC","CommonAncestor.HC",
                            "Demo/Graphics");
    if (mode == "--speedline-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/Speedline.HC","Speedline.HC",
                            "Demo/Graphics");
    if (mode == "--pick-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/Pick.HC","Pick.HC","Demo/Graphics");
    if (mode == "--pick-3d")
      VerifyHostModuleMedia(media,"Demo/Graphics/Pick3D.HC","Pick3D.HC","Demo/Graphics");
    if (mode == "--light-table")
      VerifyHostModuleMedia(media,"Demo/Graphics/LightTable.HC","LightTable.HC","Demo/Graphics");
    if (mode == "--sprite-raw")
      for (const auto *name : {"SpriteRaw.HC", "SpritePlot.HC"})
        VerifyHostModuleMedia(media,fs::path("Demo/Graphics")/name,name,"Demo/Graphics");
    if (mode == "--low-pass-filter")
      VerifyHostModuleMedia(media,"Demo/Graphics/LowPassFilter.HC",
                            "LowPassFilter.HC","Demo/Graphics");
    if (mode == "--bounce")
      VerifyHostModuleMedia(media,"Demo/Graphics/Bounce.HC","Bounce.HC","Demo/Graphics");
    if (mode == "--hanoi")
      VerifyHostModuleMedia(media,"Demo/Graphics/Hanoi.HC","Hanoi.HC","Demo/Graphics");
    if (mode == "--mouse-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/MouseDemo.HC","MouseDemo.HC","Demo/Graphics");
    if (mode == "--math-audio-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/MathAudioDemo.HC","MathAudioDemo.HC",
                            "Demo/Graphics");
    if (mode == "--sun-moon")
      VerifyHostModuleMedia(media,"Demo/Graphics/SunMoon.HC","SunMoon.HC","Demo/Graphics");
    if (mode == "--primes")
      VerifyHostModuleMedia(media,"Demo/MultiCore/Primes.HC","Primes.HC","Demo/MultiCore");
    if (mode == "--compiler-lectures")
      for (auto name:{"NegDisp.HC","Optimization.HC","FixedPointAdvanced.HC","AndNotMod.HC"})
        VerifyHostModuleMedia(media,fs::path("Demo/Lectures")/name,name,"Demo/Lectures");
    if (mode == "--mini-compiler")
      VerifyHostModuleMedia(media,"Demo/Lectures/MiniCompiler.HC","MiniCompiler.HC","Demo/Lectures");
    if (mode == "--fixed-point-lecture") {
      VerifyHostModuleMedia(media,"Demo/Lectures/FixedPoint.HC","FixedPoint.HC","Demo/Lectures");
      VerifyHostModuleMedia(media,"Demo/SubIntAccess.HC","SubIntAccess.HC","Demo");
    }
    if (mode == "--assembler-demos")
      for (const auto &demo:assembler_demos)
        VerifyHostModuleMedia(media,fs::path("Demo/Asm")/demo.file,demo.file,"Demo/Asm");
    if (mode == "--infile-demos")
      for (const auto *name:infile_demos)
        VerifyHostModuleMedia(media,fs::path("Demo/InFile")/name,name,"Demo/InFile");
    if (mode == "--f64-file-demos")
      for (const auto *name:f64_file_demos)
        VerifyHostModuleMedia(media,fs::path("Demo/SortFileDemo")/name,name,"Demo/SortFileDemo");
    if (mode == "--carry-demo")
      VerifyHostModuleMedia(media,"Demo/Carry.HC","Carry.HC","Demo");
    if (mode == "--time-ins")
      VerifyHostModuleMedia(media,"Demo/TimeIns.HC","TimeIns.HC","Demo");
    if (mode == "--doldoc-conversion")
      for (const auto *name:{"HtmlGen.HC","TXTGen.HC","ToHtml.HC"})
        VerifyHostModuleMedia(media,fs::path("Demo/ToHtmlToTXTDemo")/name,name,"Demo/ToHtmlToTXTDemo");
    if (mode == "--doldoc-demos")
      for (const auto *name:doldoc_demos)
        VerifyHostModuleMedia(media,fs::path("Demo/DolDoc")/name,name,"Demo/DolDoc");
    if (mode == "--statement-diagnostics")
      VerifyHostModuleMedia(media,"Demo/GlblVars.HC","GlblVars.HC","Demo");
    if (mode == "--mp-radix") {
      VerifyHostModuleMedia(media,"Demo/MultiCore/MPRadix.HC","MPRadix.HC","Demo/MultiCore");
      VerifyHostModuleMedia(media,"Linux/Fixtures/QSort4Probe.HC","QSort4Probe.HC");
    }
    if (mode == "--scroll-bars")
      VerifyHostModuleMedia(media,"Demo/Graphics/ScrollBars.HC","ScrollBars.HC","Demo/Graphics");
    if (mode=="--raw-graphics-demos")
      for (auto name:{"GraphicsCPULoad.HC","MiniGrLib.HC","ScrnMemory.HC"})
        VerifyHostModuleMedia(media,fs::path("Demo/Lectures")/name,name,
                              "Demo/Lectures");
    if (mode == "--mass-spring")
      VerifyHostModuleMedia(media, "Demo/Games/MassSpring.HC", "MassSpring.HC",
                            "Demo/Games");
    if (mode=="--gr-models")
      for (auto name:{"Run.HC","Load.HC","ManGen.HC","BallGen.HC","Models.HC"})
        VerifyHostModuleMedia(media,fs::path("Apps/GrModels")/name,name,"Apps/GrModels");
    fs::create_directories(dir);
    fs::path optical_fault;
    Bytes disc;
    uint64_t first = 0, fault_block = 0;
    const auto *dictionary = reference ? "ACDefs.DATA.Z" : "ACDefs.DATA";
    if (mode.starts_with("--atapi-retry-read")) {
      optical_fault = dir / "optical-error.conf";
      disc = FileRead(media);
      first = DictionaryExtent(disc, dictionary);
      fault_block = (first + 4096 + 3) & ~uint64_t(3);
      WriteQemuDiskFault(optical_fault, "read_aio", fault_block, true);
    }
    CMonitor vm(qemu, hard_drive ? fs::path{} : media, dir, "pc", "512", false,
                hard_drive ? media : fs::path{}, false, reference, false, {},
                cpus, optical_fault);
    vm.Connect();
    if (hard_drive)
      ChooseHDBoot(vm, dir);
    const auto boot = reference ? "" : vm.Boot(dir / "serial.log");
    CCharacterGraphicsTest test{
        .vm = vm, .dir = dir, .boot = boot,
        .reference = reference, .tic = false, .breaks = false,
        .screen_capture = false, .spline = false, .flood_fill = false,
        .blot = false, .sprite_flood = false, .music_demo = false,
        .text_probes = {}, .module_files = {}, .memory_limit = 0x20000000,
        .startup_output = {}, .stock = CStockStartup::None,
        .desktop = CDesktopTest::None};
    if (reference) {
      test.WaitDesktop("T:/Home>");
    } else {
      Check(boot.find("UnholyOS: PS/2 heap FIFOs") == std::string::npos &&
                boot.find("UnholyOS: text base") == std::string::npos,
            "Distribution kernel ran fixture instrumentation");
      const auto symbols = ReadBootSymbols(vm);
      test.base = ReadPhysical<1>(
          vm, symbols.exports.at("gr") + offsetof(CGrGlbls, text_base))[0];
      Check(test.in_memory(test.base, sizeof(CCharacterGraphicsTest::Cells)),
            "Invalid distribution graphics text layer");
      test.wait_text(hard_drive ? "D:/Home>" : "T:/Home>");
    }
    if (mode.starts_with("--doldoc-help")) {
      VerifyDolDocHelp(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--hanoi") || mode.starts_with("--mouse-demo") ||
        mode.starts_with("--clean-vga")) {
      if (mode.starts_with("--clean-vga"))
        MeasureCleanVGA(test);
      else if (mode.starts_with("--hanoi"))
        VerifyHanoi(test);
      else
        VerifyMouseDemo(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--predator-prey")) {
      VerifyPredatorPrey(test,cpus);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--math-audio-demo")) {
      VerifyMathAudioDemo(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--sun-moon")) {
      VerifySunMoon(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--primes")) {
      VerifyPrimes(test,cpus);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--compiler-lectures")) {
      VerifyCompilerLectures(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--mini-compiler")) {
      VerifyMiniCompiler(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--fixed-point-lecture")) {
      VerifyFixedPoint(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--assembler-demos")) {
      VerifyAssemblerDemos(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--infile-demos")) {
      VerifyInFileDemos(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--f64-file-demos")) {
      VerifyF64FileDemos(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--carry-demo")) {
      VerifyCarryDemo(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--time-ins")) {
      VerifyTimeIns(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--doldoc-conversion")) {
      VerifyDolDocConversion(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--doldoc-demos")) {
      VerifyDolDocDemos(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--statement-diagnostics")) {
      VerifyStatementDiagnostics(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--global-initializers")) {
      VerifyGlobalInitializers(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--mp-radix")) {
      VerifyMPRadix(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--life-demo") || mode.starts_with("--life-aot")) {
      VerifyLife(test,mode.starts_with("--life-aot"));
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--stack-grow-demo")) {
      vm.ResetDeadline(90s);
      test.cmd("WinMax;AutoComplete(0);");
      test.cmd(reference ?
          R"(DocClear(,1);ExeFile2("::/Demo/StkGrow.HC.Z");"Stack demo %X\n",0xD0AE;)" :
          R"(DocClear(,1);ExeFile2("::/Demo/StkGrow.HC");"Stack demo %X\n",0xD0AE;)");
      const auto output=test.visible(test.wait_text("Stack demo D0AE"));
      constexpr std::string_view depth="200000:200000";
      const size_t first=output.find(depth);
      const size_t second=first==std::string::npos ? first :
                          output.find(depth,first+depth.size());
      Check(second!=std::string::npos && output.find("200000:3E8",second)!=std::string::npos,
            "The original stack-growth demo's three recursion results differed");
      std::ofstream(dir/"stack-grow-demo.txt")<<output;
      vm.Quit();
      std::cout<<"StkGrow.HC returned both full depths and the 1000-frame range\n";
      return 0;
    }
    if (mode.starts_with("--ring3-demo")) {
      vm.ResetDeadline(90s);
      VerifyRing3Demo(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--home-default-tools")) {
      VerifyHomeDefaultTools(test);
      vm.Quit();
      return 0;
    }
    if (!optical_fault.empty()) {
      VerifyAtapiRetry(test, disc, dictionary, first, fault_block);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--original-startup")) {
      Check(reference || boot.find("UnholyOS: Original StartOS.HC returned")!=std::string::npos,
            "Original StartOS.HC did not return to the kernel");
      test.wait_text("AutoComplete is in StandBy");
      test.cmd(R"("Adam startup %d %d\n",40+2,Bt(&sys_run_level,RLf_HOME);)");
      auto cells=test.wait_text("Adam startup 42 1");
      if (hard_drive) {
        test.cmd(R"("Adam Tmp %d\n",DrvIsWritable && IsDir("/Tmp");)");
        cells=test.wait_text("Adam Tmp 1");
      }
      std::ofstream(dir/"original-startup.txt") << test.visible(cells);
      test.snapshot("original-startup");
      vm.Quit();
      std::cout << "Original Adam startup reached Home and evaluated 40+2 to 42\n";
      return 0;
    }
    if (mode.starts_with("--digital-logic") || mode.starts_with("--raindrops") ||
        mode.starts_with("--mass-spring") || mode.starts_with("--gr-models") ||
        mode.starts_with("--budget") || mode.starts_with("--psalmody") ||
        mode.starts_with("--pan-text") || mode.starts_with("--palette-demo") ||
        mode.starts_with("--text-foreground") ||
        mode.starts_with("--zoom-planes") ||
        mode.starts_with("--grid-demo") || mode.starts_with("--lines-demo") ||
        mode.starts_with("--net-of-dots") ||
        mode.starts_with("--wallpaper-fish") ||
        mode.starts_with("--wallpaper-ctrl") ||
        mode.starts_with("--slider-demo") ||
        mode.starts_with("--cartesian") || mode.starts_with("--pole-zeros") ||
        mode.starts_with("--drive-reports") || mode.starts_with("--task-report") ||
        mode.starts_with("--doc-list") || mode.starts_with("--click-callback") ||
        mode.starts_with("--doc-display") ||
        mode.starts_with("--transform-demo") ||
        mode.starts_with("--shadow-demo") || mode.starts_with("--char-animation") ||
        mode.starts_with("--font-editor") ||
        mode.starts_with("--sprite-plot-3d") || mode.starts_with("--rotate-tank") ||
        mode.starts_with("--sprite-outline") ||
        mode.starts_with("--sprite-collision") ||
        mode.starts_with("--lattice") ||
        mode.starts_with("--common-ancestor") ||
        mode.starts_with("--speedline-demo") ||
        mode.starts_with("--wait-cursor") || mode.starts_with("--pick-demo") ||
        mode.starts_with("--pick-3d") || mode.starts_with("--light-table") ||
        mode.starts_with("--sprite-raw") || mode.starts_with("--low-pass-filter") ||
        mode.starts_with("--bounce") || mode.starts_with("--scroll-bars") ||
        mode.starts_with("--raw-graphics-demos")) {
      vm.ResetDeadline(90s);
      if (mode.starts_with("--digital-logic"))
        VerifyDigitalLogic(test);
      else if (mode.starts_with("--raindrops"))
        VerifyRainDrops(test);
      else if (mode.starts_with("--gr-models"))
        VerifyGrModels(test);
      else if (mode.starts_with("--budget"))
        VerifyBudget(test);
      else if (mode.starts_with("--psalmody"))
        VerifyPsalmody(test);
      else if (mode.starts_with("--pan-text"))
        VerifyPanText(test);
      else if (mode.starts_with("--text-foreground"))
        VerifyTextForeground(test);
      else if (mode.starts_with("--zoom-planes"))
        VerifyZoomPlanes(test);
      else if (mode.starts_with("--palette-demo"))
        VerifyPaletteDemo(test);
      else if (mode.starts_with("--grid-demo"))
        VerifyGridDemo(test);
      else if (mode.starts_with("--lines-demo"))
        VerifyLinesDemo(test);
      else if (mode.starts_with("--net-of-dots"))
        VerifyNetOfDots(test);
      else if (mode.starts_with("--wallpaper-fish"))
        VerifyWallPaperFish(test);
      else if (mode.starts_with("--wallpaper-ctrl"))
        VerifyWallPaperCtrl(test);
      else if (mode.starts_with("--slider-demo"))
        VerifySliderDemo(test);
      else if (mode.starts_with("--cartesian"))
        VerifyCartesian(test);
      else if (mode.starts_with("--pole-zeros"))
        VerifyPoleZeros(test);
      else if (mode.starts_with("--task-report"))
        VerifyTaskReport(test,std::stoul(cpus));
      else if (mode.starts_with("--doc-list"))
        VerifyDocList(test);
      else if (mode.starts_with("--click-callback"))
        VerifyClickCallBack(test);
      else if (mode.starts_with("--doc-display"))
        VerifyDocDisplay(test);
      else if (mode.starts_with("--drive-reports"))
        VerifyDriveReports(test);
      else if (mode.starts_with("--transform-demo"))
        VerifyTransformDemo(test);
      else if (mode.starts_with("--shadow-demo"))
        VerifyShadowDemo(test);
      else if (mode.starts_with("--char-animation"))
        VerifyCharAnimation(test);
      else if (mode.starts_with("--font-editor"))
        VerifyFontEditor(test);
      else if (mode.starts_with("--sprite-plot-3d"))
        VerifySpritePlot3D(test);
      else if (mode.starts_with("--sprite-outline"))
        VerifySpriteOutline(test);
      else if (mode.starts_with("--sprite-collision"))
        VerifySpriteCollision(test);
      else if (mode.starts_with("--lattice"))
        VerifyLattice(test);
      else if (mode.starts_with("--rotate-tank"))
        VerifyRotateTank(test);
      else if (mode.starts_with("--common-ancestor"))
        VerifyCommonAncestor(test);
      else if (mode.starts_with("--speedline-demo"))
        VerifySpeedlineDemo(test);
      else if (mode.starts_with("--wait-cursor"))
        VerifyWaitCursor(test);
      else if (mode.starts_with("--pick-demo"))
        VerifyPickDemo(test);
      else if (mode.starts_with("--pick-3d"))
        VerifyPick3D(test);
      else if (mode.starts_with("--light-table"))
        VerifyLightTable(test);
      else if (mode.starts_with("--sprite-raw"))
        VerifySpriteRaw(test);
      else if (mode.starts_with("--low-pass-filter"))
        VerifyLowPassFilter(test);
      else if (mode.starts_with("--bounce"))
        VerifyBounce(test);
      else if (mode.starts_with("--scroll-bars"))
        VerifyScrollBars(test);
      else if (mode.starts_with("--raw-graphics-demos"))
        VerifyRawGraphicsDemos(test);
      else
        VerifyMassSpring(test);
      vm.Quit();
      return 0;
    }
    test.wait_text("AutoComplete is in StandBy");
    test.snapshot("startup-autocomplete");
    test.cmd(R"("ACBOOT %X %X %X\n",&ac.task,&ac.num_words,&acd.num_words;)");
    const auto fields = test.addresses("ACBOOT ");
    const auto pane = ReadPhysical<1>(vm, fields[0])[0];
    Check(test.in_memory(pane, sizeof(CTask)) &&
              ReadPhysical<1>(vm, fields[1])[0] > 0 &&
              ReadPhysical<1>(vm, fields[2])[0] == 95293,
          "AutoComplete startup did not index source and dictionary words");
    test.cmd("AutoComplete(0);");
    test.cmd(R"("Distro boot %d\n",6*7;)");
    test.wait_text("Distro boot 42");
    test.cmd(R"("Startup Tmp %d %d %d\n",DrvIsWritable>0,IsDir("/Tmp"),IsDir("/Tmp/ScrnShots");)");
    const auto terminal = test.visible(test.wait([&](const auto &cells) {
      const auto screen = test.visible(cells);
      return screen.find("Startup Tmp 0 ") != std::string::npos ||
             screen.find("Startup Tmp 1 ") != std::string::npos;
    }, "Missing the boot drive temporary directory result"));
    std::ofstream(dir / "distro-terminal.txt") << terminal;
    test.snapshot("distro-terminal");
    Check(terminal.find(hard_drive ? "Startup Tmp 1 1 0" : "Startup Tmp 0 1 1") !=
              std::string::npos,
          "Unexpected temporary directory state for the boot drive");
    if (mode=="--distro-hd-boot")
      VerifyDolDocHelp(test);
    vm.Quit();
    std::cout << (reference ? "TempleOS" : "UnholyOS") << " distribution "
              << (hard_drive ? "hard drive" : "DVD")
              << " boot opened AutoComplete and reached the HolyC prompt (42)\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}

static void VerifyGuestISO(const char *qemu, CMonitor &vm,
                           const fs::path &dir, const fs::path &source,
                           const fs::path &kernel, const char *memory,
                           const std::string &output)
{
  auto report=ProgramOutput(output,"/RedSeaISOProbe.HC",'1');
  constexpr std::string_view result="ISO probe 1 1 0 0 0\n";
  Check(report.ends_with(result),"Guest ISO builder result differed");
  report.remove_suffix(result.size());
  size_t copied=0;
  while (!report.empty()) {
    auto end=report.find('\n');
    Check(end!=std::string_view::npos,"Incomplete ISO copy diagnostic");
    auto line=report.substr(0,end);
    if (line.starts_with("Copying ")) {
      Check(line.find(" to Q:/")!=std::string_view::npos,
            "ISO copy did not target mounted writable image");
      copied++;
    } else
      Check(line.starts_with("Make Directory:"),"Unexpected ISO copy diagnostic");
    report.remove_prefix(end+1);
  }
  Check(copied>0,"Guest ISO builder did not copy through mounted image");
  auto image = CaptureGuestFile(vm, dir, output, "GuestBuild.ISO.C");
  auto media = VerifyMedia(image, kernel);
  auto original = VerifyMedia(source, kernel);
  VerifyCopiedTree(FileRead(source), original.root, FileRead(image), media.root);
  VerifyGuestDataISO(CaptureGuestFile(vm, dir, output, "GuestData.ISO.C"));
  if (std::string_view(memory) == "512") {
    auto reboot = dir / "reboot";
    fs::create_directory(reboot);
    fs::path serial = reboot / "serial.log";
    CMonitor rebuilt(qemu, image, reboot, "pc", memory, false);
    rebuilt.Connect();
    DriveStartupInput(rebuilt, serial);
    auto boot = rebuilt.Boot(serial);
    CheckProgramOutput(boot, "/DCProbe.HC", dc_output, '1');
    CheckProgramOutput(boot, "/BitmapDiffProbe.HC", "bitmap diff 7F E76D01B74919B2D4\n", '1');
    CheckProgramOutput(boot, "/CaptureProbe.HC", "capture probe 7F\n", '1');
    CheckProgramOutput(boot, "/RasterProbe.HC", raster_output, '1');
    CheckProgramOutput(boot, "/Blot3Probe.HC", blot3_output, '1');
    CheckProgramOutput(boot, "/DepthSpansProbe.HC", depth_spans_output, '1');
    CheckProgramOutput(boot, "/MatrixProbe.HC", matrix_output, '1');
    CheckProgramOutput(boot, "/PenProbe.HC", pen_output, '1');
    CheckProgramOutput(boot, "/ArrowProbe.HC", arrow_output, '1');
    CheckProgramOutput(boot, "/ArcProbe.HC", arc_output, '1');
    CheckProgramOutput(boot, "/SplineProbe.HC", spline_output, '1');
    CheckProgramOutput(boot, "/FloodFillProbe.HC", flood_fill_output, '1');
    CheckProgramOutput(boot, "/SpriteFloodProbe.HC", sprite_flood_output, '1');
    CheckProgramOutput(boot, "/TaskSettingsProbe.HC", task_settings_output,
                       '1');
    CheckProgramOutput(boot, "/WinScrollProbe.HC", win_scroll_output, '1');
    CheckProgramOutput(boot, "/ScrollControlsProbe.HC", scroll_controls_output,
                       '1');
    CheckProgramOutput(boot, "/DocRefreshProbe.HC", doc_refresh_output, '1');
    CheckProgramOutput(boot, "/ViewAnglesProbe.HC", view_angles_output, '1');
    CheckProgramOutput(boot, "/MenuProbe.HC", menu_output, '1');
    CheckProgramOutput(boot, "/CursorProbe.HC", cursor_output, '1');
    CheckProgramOutput(boot, "/CursorExcept.HC", "cursor exception 1\n", '1');
    CheckProgramOutput(boot, "/FunctionPtrProbe.HC", function_ptr_output, '1');
    CheckProgramOutput(boot, "/FunctionPtrProbe.BIN.Z", function_ptr_output,
                       '1');
    CheckProgramOutput(boot, "/VariadicProbe.HC", variadic_output, '1');
    CheckProgramOutput(boot, "/VariadicProbe.BIN.Z", variadic_output, '1');
    CheckProgramOutput(boot, "/VariadicPtrProbe.HC", variadic_ptr_output, '1');
    CheckProgramOutput(boot, "/VariadicPtrProbe.BIN.Z", variadic_ptr_output, '1');
    CheckProgramOutput(boot, "/DocFrame.HC", doc_frame_output, '1');
    CheckProgramOutput(boot, "/DocButton.HC", doc_button_output, '1');
    CheckProgramOutput(boot, "/DirectoryProbe.HC",
                       "Make Directory:DirProbe\nMake Directory:Sub\nDirectory probe 1FF\n",
                       '1');
    CheckProgramOutput(boot, "/DirContextProbe.HC",
                       "Make Directory:DirScope\nMake Directory:Nested\nDir context FF\n", '1');
    CheckProgramOutput(boot, "/FileStreamProbe.HC", "File stream probe 3FF\n", '1');
    CheckProgramOutput(boot, "/FileCopyProbe.HC", file_copy_output, '1');
    CheckProgramOutput(boot, "/Doc/QueueProbe.HC", "Queue probe FF\n", '1');
    CheckProgramOutput(boot, "/QueueProbe.BIN.Z", "Queue probe FF\n", '1');
    CheckProgramOutput(boot, "/MathHelpersProbe.HC", math_helpers_output, '1');
    CheckProgramOutput(boot, "/MathHelpersProbe.BIN.Z", math_helpers_output,
                       '1');
    CheckProgramOutput(boot, "/MusicPrecision.HC", music_precision_output, '1');
    CheckProgramOutput(boot, "/MusicPrecision.BIN.Z", music_precision_output, '1');
    CheckTextProbes(boot, string_probes);
    CheckProgramOutput(boot, "/FifoProbe.HC", "FIFO probe 1FF\n", '1');
    Check(boot.find("UnholyOS: FIFO heap cleanup 0x0000000000000001") !=
          std::string::npos, "FIFO allocations leaked");
    CheckProgramOutput(boot, "/TimeClockProbe.HC", time_clock_output, '1');
    CheckProgramOutput(boot, "/FileOperationsProbe.HC", file_operations_output, '1');
    CheckProgramOutput(boot, "/MemberMetaProbe.HC", "Member metadata 7F\n", '1');
    CheckProgramOutput(boot, "/ClassMeta.HC", class_meta_output, '1');
    CheckProgramOutput(boot, "/MemSetProbe.HC", "Memory set probe 3FF\n", '1');
    CheckProgramOutput(boot, "/ClassReportProbe.HC", class_report_output, '1');
    CheckProgramOutput(boot, "/LastClassProbe.HC", last_class_output, '1');
    CheckProgramOutput(boot, "/LastClassProbe.BIN.Z", last_class_output, '1');
    CheckProgramOutput(boot, "/DateOffsetProbe.HC",
                       "date fraction EE4120D\n"
                       "date local 02/29/24 00:00:00 utc B47ECC0000000\n"
                       "date negative 02/29/24 00:00:00 utc B47ED40000000\n"
                       "Date offset 3FF\n", '1');
    CheckProgramOutput(boot, "/DocBinLinkProbe.HC", "Doc bin links 1F\n", '1');
    CheckProgramOutput(boot, "/SpriteProbe.HC", "sprite bitmap 12546 0 0 4\n",
                       '1');
    CheckProgramOutput(boot, "/DocCallback.HC", doc_callback_output, '1');
    CheckTry(boot);
    if (boot.find("UnholyOS: document callback propagation 0x0000000000000001") ==
        std::string::npos)
      throw std::runtime_error("DolDoc callback exception did not propagate");
    CheckProgramOutput(boot, "/ScreenProbe.HC", screen_output, '1');
    CheckFontText(boot);
    auto registers = StopAtIdle(rebuilt);
    rebuilt.ResetDeadline(60s);
    const auto pml2=VerifyNativeBootStorage(boot);
    VerifyHandoff(rebuilt,boot,media,registers,true,pml2);
    VerifyBootDrive(rebuilt, boot, media, true, false);
    VerifyCompiler(rebuilt, reboot, boot, media, CBootPhase::Desktop,
                   ReadBootSymbols(rebuilt),pml2);
    rebuilt.Command(R"({"execute":"cont"})");
    DriveUserTask(rebuilt, reboot, boot, true);
    rebuilt.Command(R"({"execute":"quit"})");
    fs::copy_file(image, source.parent_path() / "unholyos-guest-built.iso",
                  fs::copy_options::overwrite_existing);
  }
}

static void VerifyDVDSearch(std::string_view output,bool q35,bool slave)
{
  std::string expected;
  if (!q35)
    expected="Subcode:0x80 Bus:0x0 Dev:0x1 Fun:0x1\n";
  expected+="Port: 01F0,0000 Unit: 00   Nope\n"
            "Port: 01F0,0000 Unit: 01   Nope\n";
  if (q35)
    expected+="Port: 0170,0000 Unit: 00   Nope\n"
              "Port: 0170,0000 Unit: 01   Nope\n";
  else if (slave)
    expected+="Port: 0170,0000 Unit: 00   ATAPI Started NoRead NoRead Nope\n"
              "Port: 0170,0000 Unit: 01   ATAPI Started Found\n";
  else
    expected+="Port: 0170,0000 Unit: 00   ATAPI Started Found\n";
  Check(output.find(expected)!=std::string_view::npos,
        "DVD search messages differ from TempleOS");
}

static void TestBoot(const char *qemu, const fs::path &iso,
                     const fs::path &kernel, const char *machine,
                     const char *memory, uint32_t host_bridge,
                     bool hpet_enabled, bool secondary_slave = false,
                     bool startup = false,
                     CBootPhase phase = CBootPhase::Desktop,
                     bool modified_media = false,
                     std::string_view failed_adam_source = {})
{
  const bool desktop = phase == CBootPhase::Desktop;
  auto media = VerifyMedia(iso, kernel,
                           modified_media ? phase : CBootPhase::Desktop);
  char path[] = "/tmp/unholyos-boot-XXXXXX";
  Check(mkdtemp(path), "Cannot create a temporary QEMU directory");
  fs::path dir = path, serial = dir / "serial.log", screen = dir / "screen.ppm";
  try {
    CMonitor vm(qemu, iso, dir, machine, memory, secondary_slave);
    vm.Connect();
    if (std::string_view(machine)=="q35") {
      CheckDVDPrompt(vm,dir,DVD_PORT_PROMPT,"port.ppm");
      vm.Hmp("sendkey ret 35");
    }
    if (startup)
      DriveStartupInput(vm, serial);
    std::string output = desktop
                             ? vm.Boot(serial)
                             : vm.WaitSerial(serial, CompilerFailureMarker(phase));
    if (desktop)
      WaitForOnceStartup(vm);
    std::string registers = StopAtIdle(vm);
    vm.ResetDeadline(60s);
    if (!desktop) {
      output = ReadText(serial);
      if (std::string_view(machine)=="q35")
        Check(output.find(DVD_UNIT_PROMPT)==std::string::npos,
              "An empty port selection reached the unit prompt");
      Check(output.find(BOOT_MARKER) == std::string::npos &&
                output.find("UnholyOS: text base ") == std::string::npos,
            "Compiler failure reported completed startup");
    }
    for (auto marker : {COMPILER_FAILURE_MARKER, COMPILER_BIND_FAILURE_MARKER,
                         COMPILER_INIT_FAILURE_MARKER, ADAM_SOURCE_FAILURE_MARKER})
      Check((output.find(marker) != std::string::npos) ==
                (!desktop && marker == CompilerFailureMarker(phase)),
            "Compiler stopped at the wrong startup phase");
    if (phase == CBootPhase::AdamSourceFailed)
      Check(output.find("UnholyOS: Adam source ready") == std::string::npos &&
                output.find("UnholyOS: Adam source failed /Adam/" +
                            std::string(failed_adam_source) + "\r\n") != std::string::npos &&
                output.find("UnholyOS: Adam source rollback, code bytes 0x0000000000000000, data bytes 0x0000000000000000\r\n") != std::string::npos,
            "Failed Adam startup did not discard its private source namespace");
    const auto pml2=VerifyNativeBootStorage(output);
    uint64_t heap = VerifyHandoff(vm,output,media,registers,desktop,pml2);
    const auto symbols = ReadBootSymbols(vm);
    const auto compiler = VerifyCompiler(vm, dir, output, media, phase, symbols,pml2);
    if (!startup)
      VerifyFixedArea(vm, media, dir, heap, registers, output, desktop, compiler,symbols);
    VerifyUncachedAlias(vm, output, pml2);
    VerifyKernelGlobals(vm, output);
    VerifyInterrupts(vm, output, registers, startup, desktop);
    VerifyClock(vm, output, host_bridge, hpet_enabled,
                desktop || phase==CBootPhase::AdamSourceFailed);
    VerifyDVDSearch(output,host_bridge==0x29C08086,secondary_slave);
    VerifyBootDrive(vm, output, media, host_bridge == 0x12378086,
                    secondary_slave);

    if (startup) {
      Check(output.find("UnholyOS: opcode resource checks "
                        "0x0000000000000007\r\n") != std::string::npos,
            "Opcode resource first load, retry, or cache checks failed");
      CheckAssertWarning(output);
      CheckProgramOutput(output, "/DCProbe.HC", dc_output, '1');
      CheckProgramOutput(output, "/BitmapDiffProbe.HC", "bitmap diff 7F E76D01B74919B2D4\n", '1');
      CheckProgramOutput(output, "/CaptureProbe.HC", "capture probe 7F\n", '1');
      CheckProgramOutput(output, "/RasterProbe.HC", raster_output, '1');
      CheckProgramOutput(output, "/Blot3Probe.HC", blot3_output, '1');
      CheckProgramOutput(output, "/DepthSpansProbe.HC", depth_spans_output, '1');
      CheckProgramOutput(output, "/MatrixProbe.HC", matrix_output, '1');
      CheckProgramOutput(output, "/PenProbe.HC", pen_output, '1');
      CheckProgramOutput(output, "/ArrowProbe.HC", arrow_output, '1');
      CheckProgramOutput(output, "/ArcProbe.HC", arc_output, '1');
      CheckProgramOutput(output, "/SplineProbe.HC", spline_output, '1');
      CheckProgramOutput(output, "/FloodFillProbe.HC", flood_fill_output, '1');
      CheckProgramOutput(output, "/SpriteFloodProbe.HC", sprite_flood_output, '1');
      CheckProgramOutput(output, "/TaskSettingsProbe.HC", task_settings_output,
                         '1');
      CheckProgramOutput(output, "/WinScrollProbe.HC", win_scroll_output, '1');
      CheckProgramOutput(output, "/ScrollControlsProbe.HC", scroll_controls_output,
                         '1');
      CheckProgramOutput(output, "/DocRefreshProbe.HC", doc_refresh_output, '1');
      CheckProgramOutput(output, "/ViewAnglesProbe.HC", view_angles_output, '1');
      CheckProgramOutput(output, "/MenuProbe.HC", menu_output, '1');
      CheckProgramOutput(output, "/CursorProbe.HC", cursor_output, '1');
      CheckProgramOutput(output, "/CursorExcept.HC", "cursor exception 1\n",
                         '1');
      CheckProgramOutput(output, "/FunctionPtrProbe.HC", function_ptr_output,
                         '1');
      CheckProgramOutput(output, "/FunctionPtrProbe.BIN.Z", function_ptr_output,
                         '1');
      CheckProgramOutput(output, "/VariadicProbe.HC", variadic_output, '1');
      CheckProgramOutput(output, "/VariadicProbe.BIN.Z", variadic_output, '1');
      CheckProgramOutput(output, "/VariadicPtrProbe.HC", variadic_ptr_output, '1');
      CheckProgramOutput(output, "/VariadicPtrProbe.BIN.Z", variadic_ptr_output,
                         '1');
      CheckProgramOutput(output, "/DocFrame.HC", doc_frame_output, '1');
      CheckProgramOutput(output, "/DocButton.HC", doc_button_output, '1');
      CheckProgramOutput(output, "/DirectoryProbe.HC",
                         "Make Directory:DirProbe\nMake Directory:Sub\nDirectory probe 1FF\n",
                         '1');
      CheckProgramOutput(output, "/DirContextProbe.HC",
                         "Make Directory:DirScope\nMake Directory:Nested\nDir context FF\n",
                         '1');
      CheckProgramOutput(output, "/FileStreamProbe.HC", "File stream probe 3FF\n",
                         '1');
      CheckProgramOutput(output, "/FileCopyProbe.HC", file_copy_output, '1');
      CheckProgramOutput(output, "/Doc/QueueProbe.HC", "Queue probe FF\n", '1');
      CheckProgramOutput(output, "/QueueProbe.BIN.Z", "Queue probe FF\n", '1');
      CheckProgramOutput(output, "/MathHelpersProbe.HC", math_helpers_output,
                         '1');
      CheckProgramOutput(output, "/MathHelpersProbe.BIN.Z", math_helpers_output,
                         '1');
      CheckProgramOutput(output, "/MusicPrecision.HC", music_precision_output,
                         '1');
      CheckProgramOutput(output, "/MusicPrecision.BIN.Z", music_precision_output,
                         '1');
      CheckTextProbes(output, string_probes);
      CheckProgramOutput(output, "/FifoProbe.HC", "FIFO probe 1FF\n", '1');
      Check(output.find("UnholyOS: FIFO heap cleanup 0x0000000000000001") !=
            std::string::npos, "FIFO allocations leaked");
      CheckProgramOutput(output, "/TimeClockProbe.HC", time_clock_output, '1');
      CheckProgramOutput(output, "/FileOperationsProbe.HC", file_operations_output, '1');
      CheckProgramOutput(output, "/MemberMetaProbe.HC", "Member metadata 7F\n", '1');
      CheckProgramOutput(output, "/ClassMeta.HC", class_meta_output, '1');
      CheckProgramOutput(output, "/MemSetProbe.HC", "Memory set probe 3FF\n", '1');
      CheckProgramOutput(output, "/ClassReportProbe.HC", class_report_output, '1');
      CheckProgramOutput(output, "/LastClassProbe.HC", last_class_output, '1');
      CheckProgramOutput(output, "/LastClassProbe.BIN.Z", last_class_output, '1');
      CheckProgramOutput(output, "/DateOffsetProbe.HC",
                         "date fraction EE4120D\n"
                         "date local 02/29/24 00:00:00 utc B47ECC0000000\n"
                         "date negative 02/29/24 00:00:00 utc B47ED40000000\n"
                         "Date offset 3FF\n", '1');
      CheckProgramOutput(output, "/DocBinLinkProbe.HC", "Doc bin links 1F\n",
                         '1');
      CheckProgramOutput(output, "/SpriteProbe.HC", "sprite bitmap 12546 0 0 4\n",
                         '1');
      CheckProgramOutput(output, "/DocCallback.HC", doc_callback_output, '1');
      CheckTry(output);
      if (output.find("UnholyOS: document callback propagation 0x0000000000000001") ==
          std::string::npos)
        throw std::runtime_error("DolDoc callback exception did not propagate");
      CheckProgramOutput(output, "/ScreenProbe.HC", screen_output, '1');
      CheckFontText(output);
      CheckProgramOutput(output, "/PaletteProbe.HC",
                         "palette focus exit 7 AAAA00000000 AAAA00000000 0 1\n"
                         "palette exit teardown 1 3 1\n"
                         "palette exit flush 0 1\n"
                         "palette tables 8 AAAA55550000 777777777777 12 BROWN LTRED\n"
                         "palette start 0 AAAA55550000 FFFFFFFFFFFF\n"
                         "palette gray 16 75D675D675D6\n"
                         "palette channels CF3C 5555 1040 0\n"
                         "palette yellow FFFFFFFF0000\n"
                         "palette restored FFFFFFFFFFFF AAAA\n", '1');
      CheckProgramOutput(output, "/MouseProbe.HC",
                         "mouse update 639 199 -3 79 24 1 0 5\n"
                         "mouse ready 168 131 80 1 1 4\n"
                         "mouse msg 4 170 154 0 0\n"
                         "mouse msg 5 170 154 1 0\n"
                         "mouse msg 6 170 154 0 0\n"
                         "mouse msg 9 170 154 0 1\n"
                         "mouse msg 10 170 154 0 0\n"
                         "mouse wheel ready\n"
                         "mouse wheel -1\n"
                         "mouse wheel back\n"
                         "mouse irq 1\n"
                         "mouse snap 168 152 171 157\n"
                         "mouse double ready\n"
                         "mouse double 7 160 160\n"
                         "mouse double 8 160 160\n", '1');
      CheckProgramOutput(output, "/MouseOverlapProbe.HC", "Mouse overlap F DONE\n", '1');
      CheckProgramOutput(output, "/WinDerivedPassProbe.HC", "Win derived pass 7 DONE\n", '1');
      CheckProgramOutput(output, "/WinInputCycleProbe.HC", "Input cycle 1F DONE\n", '1');
      CheckProgramOutput(output, "/KeyboardProbe.HC",
                         "kbd map 21E 41E 33 0 130\n"
                         "kbd empty 0\n"
                         "kbd wait key\n"
                         "kbd key 0 000000C800000048\n"
                         "kbd wait char\n"
                         "kbd char 65 0000021E0000021E\n"
                         "kbd irq 1\n", '1');
      constexpr std::string_view msg_loop =
          "CMD:02 ARG1:00000062 ARG2:0000003000000030\n"
          "CMD:03 ARG1:00000062 ARG2:0000013000000130\n"
          "CMD:02 ARG1:00000000 ARG2:0000022A0000022A\n"
          "CMD:02 ARG1:00000043 ARG2:0000022E0000022E\n"
          "CMD:03 ARG1:00000043 ARG2:0000032E0000032E\n"
          "CMD:03 ARG1:00000000 ARG2:0000012A0000012A\n"
          "CMD:02 ARG1:00000000 ARG2:000000CD0000004D\n"
          "CMD:03 ARG1:00000000 ARG2:000001CD0000014D\n"
          "CMD:02 ARG1:00000000 ARG2:0000003A0000003A\n"
          "CMD:03 ARG1:00000000 ARG2:0000113A0000113A\n"
          "CMD:03 ARG1:00000000 ARG2:0000117A0000117A\n"
          "CMD:03 ARG1:00000000 ARG2:0000117A0000117A\n"
          "CMD:02 ARG1:00000044 ARG2:0000102000001020\n"
          "CMD:03 ARG1:00000044 ARG2:0000112000001120\n"
          "CMD:02 ARG1:00000000 ARG2:0000103A0000103A\n"
          "CMD:03 ARG1:00000000 ARG2:0000013A0000013A\n"
          "CMD:03 ARG1:00000000 ARG2:0000017A0000017A\n"
          "CMD:03 ARG1:00000000 ARG2:0000017A0000017A\n"
          "CMD:02 ARG1:00000064 ARG2:0000002000000020\n"
          "CMD:03 ARG1:00000064 ARG2:0000012000000120\n"
          "CMD:02 ARG1:0000001B ARG2:0000000100000001\n";
      Check(output.find(msg_loop) != std::string::npos &&
                output.find("UnholyOS: finished /MsgLoop.HC, checks "
                            "0x0000000000000001") != std::string::npos,
            "The original message loop did not match TempleOS");
      Check(output.find("StartOS.HC size 0x0000000000000486, hash "
                        "0x68b531597d446b26") != std::string::npos,
            "The guest did not expand StartOS.HC.Z to the expected source");
      Check(output.find("source lexer 0x8676a65fcd40fc3d, "
                        "lexer flags 0xbf6dea4d260e4444") != std::string::npos,
            "The source lexer token stream differed from TempleOS");
      Check(output.find("source directives 0x488c2a2299a5649f "
                        "0x3c00b321bf773ea3, heap 0x0000000000000001, "
                        "symbols 0x0000000000000001") != std::string::npos,
            "The compiler source directive probe did not match TempleOS");
      Check(output.find("DolDoc source 0x5bdc53a30085a3c4, "
                        "text 0x22cc259f6558ab8f, sprite 0xc37e51fd8b8a58ba, "
                        "heap 0x0000000000000001") != std::string::npos,
            "The DolDoc source probe did not match TempleOS");
      Check(output.find("native expressions 0x000000000000002a, "
                        "hash 0x452a7a6d75541fd2, heap 0x0000000000000001, "
                        "rejected 0x0000000000000001") != std::string::npos &&
                output.find(R"(WARNING: Assert Failed "INT:1" )"
                            "/ExpressionProbe.HC,21 1 + 2 * 3;") != std::string::npos,
            "The native expression probe did not match TempleOS");
      Check(output.find("native functions 0x000000000000001b, hash "
                        "0x6ebe7d79f6232350, checks "
                        "0x000000000000000f") != std::string::npos,
            "The native HolyC function results or stack ABI differed");
      constexpr std::string_view print_output =
          "123.45679M\n12.345000K\n123456.79K\n12.345000K\n\n"
          "With the ',' flag:\n123,456.8K\n 12.345,0K\n\n"
          "Floating Point:\n1.2345678900000m\n12.345000000000K\n"
          "        1234.57\xe6\n 12345000000.00\xe6\n\n"
          "xxxxxxxxxxxxxxxxxxxxxxxxx\nyyyyyyyyyyyyyyyyyyyyyyyyy\nzzzz\n\n";
      CheckProgramOutput(output, "/Print.HC", print_output, '1');
      CheckProgramOutput(output, "/PrintSourceProbe.HC",
                         "join ab 1 2  -2.50\nparen 7 kept %\nraw B\n"
                         "100% raw\norder 21\n");
      CheckProgramOutput(output, "/StreamProbe.HC",
                         "load 1 0\nstream 87 77 11 46\n", '1');
      Check(output.find("source file result 0x00000000000000a4") !=
                    std::string::npos &&
                output.find("stream checks 0x000000000000000f") !=
                    std::string::npos,
            "The source file result or compile-time stream cleanup failed");
      CheckProgramOutput(output, "/MemoryProbe.HC",
                         "grid 12 -280 2 1100000\nptr 2 2 24 8\n"
                         "local 5492 narrow 255\nbyte -1 187 255 -1\n"
                         "cast 0123456789ABCDF1 -15 CDF1 3FF0000000000000\n"
                         "text ABC B byte -1\n", '1');
      CheckProgramOutput(output, "/SubIntAccess.HC",
                         "q\t\t=FEDCBA9876543210\nq.i16[2]\t=FFFFFFFFFFFFBA98\n"
                         "q.u8[5]\t\t=00000000000000BA\n"
                         "q.i32[1].u8[2]\t=00000000000000DC\n"
                         "q.i32[0].i8[1]\t=0000000000000032\n", '1');
      Check(output.find("memory type checks 0x000000000000000f") !=
                std::string::npos,
            "Typed memory declarations, result types, or heap cleanup failed");
      CheckProgramOutput(output, "/AggregateProbe.HC",
                         "node 9 1 -3 7\nclass 9 1 11 9 127\n"
                         "union 6 1 5 5678 EF B2 A1B2\n"
                         "init 12 1 12 18 one two\narray 24 60 4 hi!\n"
                         "omitted 0 0\nlocal 274 static 33\nstatic 34\n", '1');
      Check(output.find("aggregate checks 0x000000000000000f") !=
                std::string::npos,
            "Class initialization, forward declaration, or cleanup failed");
      CheckProgramOutput(output, "/CompoundProbe.HC",
                         "alias 33\norder 12 store 33\nchain 29\nmath 29 15 1\n"
                         "byte -127\nbyte store -127 shift 60\n"
                         "bits BC\nbits B0\nbits A2\nbits 288\nbits store 88\n"
                         "pointer 13\npointer 33\nfloat 15.00\nfloat 2.25\n"
                         "float 1.12\nmixed 27\nsigned shift -2\n"
                         "signed divide -5\nfloat shift 4\nfloat bits -1.00\n"
                         "narrow runtime 129\nnarrow store -127\n", '1');
      Check(output.find("compound checks 0x0000000000000001") !=
                std::string::npos,
            "Invalid compound assignment published a symbol or leaked memory");
      Check(output.find("Unresolved Reference:LoadProbe") != std::string::npos,
            "The caller import was not deferred");
      Check(output.find("TOSB probe 0x0000000000000028, caller "
                        "0x000000000000001c, relocated 0x0000000000000001, "
                        "aligned 0x0000000000000001, kernel copy "
                        "0x0000000000000001, heap value "
                        "0x0000000000000028") != std::string::npos,
            "The guest did not run both native TOSB fixtures");
      Check(output.find("runtime probe 0x00000000000000ff") !=
                std::string::npos,
            "The native HolyC runtime probe did not pass all checks");
      Check(output.find("file probe 0x000000000000007f") != std::string::npos,
            "The native HolyC file probe did not pass all checks");
      Check(output.find("write probe 0x000000000000007f") != std::string::npos,
            "The native HolyC file-write probe did not pass all checks");
      Check(output.find("exception probe 0x000000000000007f") !=
                    std::string::npos &&
                output.find("Except:Print:0x") != std::string::npos &&
                output.find("Except:Leaf:") == std::string::npos,
            "The native HolyC exception probe did not pass all checks");
      Check(
          output.find("format probe 0x00000000000001ff") != std::string::npos &&
              output.find("FORMAT-PRINT abc:29\nTAB\n") != std::string::npos &&
              output.find("ERROR: FORMAT-ERR 7E\n") != std::string::npos &&
              output.find("WARNING: FORMAT-WARN xy\n") != std::string::npos &&
              output.find(
                  "ERROR: Undefined Define: 'ST_FORMAT_PROBE_MISSING'.\n") !=
                  std::string::npos &&
              output.find("FORMAT-SILENT") == std::string::npos &&
              output.find("SILENT!") == std::string::npos,
          "The native HolyC formatter probe did not pass all checks");
      Check(output.find("hash probe 0x000000000000003f") != std::string::npos &&
                output.find("Unresolved Reference:HashTargetFn") !=
                    std::string::npos &&
                output.find("Unresolved Reference:HashTargetVar") !=
                    std::string::npos &&
                output.find("UnholyOS: typed imports resolved") !=
                    std::string::npos,
            "The native HolyC symbol probe did not pass all checks");
      Check(output.find("document probe 0x000000000000007f") !=
                    std::string::npos &&
                output.find("DOC-LINE\n") != std::string::npos,
            "The native HolyC document probe did not pass all checks");
      Check(output.find("compiler runtime probe 0x000000000000003f") !=
                    std::string::npos &&
                output.find("RAW-LOCATION.HC,0027\n") != std::string::npos,
            "The native HolyC compiler runtime probe did not pass all checks");
      auto isolated = output.find("UnholyOS: AOT symbols isolated");
      Check(output.find("cmp compile 0\n") != std::string::npos &&
                output.find("cmp reject 2\n") != std::string::npos &&
                output.find("cmp print 0\n") != std::string::npos &&
                isolated != std::string::npos &&
                output.find("UnholyOS: AOT source map") != std::string::npos &&
                output.find("$LK,\"CmpProbeSum\",A=\"FL:::/CmpProbe.PRJ.Z,") !=
                    std::string::npos &&
                output.find("cmp module 32 ready\n") != std::string::npos &&
                output.find("cmp module 32 ready\n") > isolated &&
                output.find("UnholyOS: AOT result 0x0000000000000020") !=
                    std::string::npos,
            "Guest Cmp failed to build or load the HolyC module");
      CheckProgramOutput(output, "/CmpPrint.BIN.Z", print_output, '1');
      if (std::string_view(memory) == "512")
        fs::copy_file(CaptureGuestFile(vm, dir, output, "CmpOutput.BIN.Z"),
                      iso.parent_path() / "CmpOutput.BIN.Z",
                      fs::copy_options::overwrite_existing);
      Check(output.find("native link build 0 0\n") != std::string::npos &&
                output.find("Unresolved Reference:NativeLinkAdd") !=
                    std::string::npos &&
                output.find("Unresolved Reference:NativeLinkBias") !=
                    std::string::npos &&
                output.find("native link 34\n") != std::string::npos &&
                output.find("native late build 0\n") != std::string::npos &&
                output.find("Unresolved Reference:NativeLateFn") !=
                    std::string::npos &&
                output.find("Unresolved Reference:NativeLateData") !=
                    std::string::npos &&
                output.find("native late 34\n") != std::string::npos &&
                output.find("UnholyOS: AOT system alias matched") !=
                    std::string::npos &&
                output.find("UnholyOS: extern and import rejection matched") !=
                    std::string::npos,
            "Guest-built imports or extern declarations failed to link");
      CheckProgramOutput(output, "/ImportExtern.HC",
                         "native extern 15 34 49\nnative extern date 1\n", '1');
      if (std::string_view(memory) == "512")
        for (auto *name : {"ImportCaller.BIN.Z", "ImportProvider.BIN.Z"})
          fs::copy_file(CaptureGuestFile(vm, dir, output, name),
                        iso.parent_path() / name,
                        fs::copy_options::overwrite_existing);
      Check(
          output.find("asm build 0 0 0 0 0 0 0\n") != std::string::npos &&
              output.find("UnholyOS: asm rejected unresolved local") !=
                  std::string::npos &&
              output.find("UnholyOS: asm opcode modes and alignment matched") !=
                  std::string::npos,
          "Guest assembly build, label cleanup, or opcode check failed");
      CheckProgramOutput(output, "/DivByHand.HC", "123456/10=12345\n", '1');
      CheckProgramOutput(output, "/AsmHelloWorld.HC",
                         "0A Hello World\n09 Hello World\n08 Hello World\n"
                         "07 Hello World\n06 Hello World\n05 Hello World\n"
                         "04 Hello World\n03 Hello World\n02 Hello World\n"
                         "01 Hello World\n", '1');
      CheckProgramOutput(output, "/MulByHand.HC",
                         "2*7   =0xE\n100*10=0x3E8\n"
                         "0x0123466789ABCDEF*0x1000001=0x000000000001234568ACF13578ABCDEF\n", '1');
      CheckProgramOutput(output, "/PutDec.HC", "122333221\n", '1');
      CheckProgramOutput(
          output, "/AsmAndC3.HC",
          "Meaning of life:42\nMeaning of life:42\nMeaning of life:42\n", '1');
      CheckProgramOutput(output, "/InlineAsmProbe.HC",
                         "inline import\ninline asm 42\ninline counters 1\n",
                         '1');
      CheckProgramOutput(output, "/InlineAsmProbe.BIN.Z",
                         "inline import\ninline asm 42\ninline counters 1\n",
                         '1');
      Check(
          output.find("UnholyOS: goto rejected missing and duplicate labels") !=
              std::string::npos,
          "Compiler accepted an invalid goto label");
      CheckProgramOutput(output, "/GotoProbe.HC", "goto 42 5\n", '1');
      CheckProgramOutput(output, "/GotoProbe.BIN.Z", "goto 42 5\n", '1');
      Check(output.find("UnholyOS: opcode table mode bytes matched") !=
                std::string::npos,
            "Opcode table emitted unexpected mode prefixes");
      std::ostringstream buzz_fizz;
      buzz_fizz << std::hex << std::uppercase << std::setfill('0');
      for (unsigned n = 1; n <= 100; n++) {
        buzz_fizz << std::setw(16) << n << ' ';
        if (n % 6 == 0)
          buzz_fizz << "FIZZ ";
        if (n % 7 == 0)
          buzz_fizz << "BUZZ ";
        buzz_fizz << '\n';
      }
      CheckProgramOutput(output, "/BuzzFizz.HC", buzz_fizz.str(), '1');
      CheckProgramOutput(output, "/OpcodeProbe.HC", "opcode table 42 2 2 42\n",
                         '1');
      CheckProgramOutput(output, "/OpcodeProbe.BIN.Z",
                         "opcode table 42 2 2 42\n", '1');
      for (const char *msg :
           {"UnholyOS: JIT branch values and bytes matched",
            "UnholyOS: AOT branch values and bytes matched",
            "UnholyOS: short and near branch imports matched",
            "UnholyOS: short branches rejected out-of-range targets",
            "Branch out of range at line:"})
        Check(output.find(msg) != std::string::npos,
              "Assembly branch values, bytes, or range checks differed");
      constexpr std::string_view listing =
          "                        00000000 _ASM_LIST_VALUES::\n"
          "B8 0000002A             00000000 \tMOV RAX,42\n"
          "                        00000000   RET\n"
          "C3                      00000005 \n"
          "                        00000005   // Values use both byte and "
          "scalar columns.\n"
          "AB 00                   00000006   DU8 0xAB,0;\n"
          "34 12                   00000008   DU16 0x1234;\n"
          "11223344                0000000A   DU32 0x11223344;\n"
          "1122334455667788        0000000E   DU64 0x1122334455667788;\n"
          "                        0000000E   NOLIST\n"
          "                        00000017 _ASM_LIST_TAIL::\n"
          "90 90 90 90 90 90 90 90 \n"
          "90 90                   00000017   DU8 10 DUP (0x90);\n"
          "EB DD                   00000021   JMP @@done\n"
          "00                      00000023   DU8 0;\n"
          "                        00000024 @@done:\n"
          "                        00000024   RET\n"
          "C3 ";
      CheckProgramOutput(output, "/AsmListingProbe.HC", listing, '1');
      auto cmp_listing = "UnholyOS: executing listing Cmp\r\n" +
                         std::string(listing) + "Errs:0 Warns:0 ";
      Check(output.find(cmp_listing) != std::string::npos &&
                output.find("UnholyOS: listed module returned 42") !=
                    std::string::npos,
            "DolDoc assembly listing or the loaded code differed");
      CheckProgramOutput(
          output, "/AsmListingScope.HC",
          "44 33 22 11             0000FFFC   DU32 0x11223344;\n"
          "1122334455667788        00010000   DU64 0x1122334455667788;\n"
          "                        00010000   NOLIST\n"
          "90 B8 0000002F             00000000     MOV RAX,47\n"
          "                        00000000     NOP\n"
          "90                      00000005     NOLIST\n"
          "inline listing 47\n",
          '1');
      CheckProgramOutput(output, "/SoundProbe.HC",
                         "sound notes 0000000000000000 407B800000000000 "
                         "407EDE22007F791A 4029F4E00A91D08E\n"
                         "sound keys 0 60 60 1 127\n",
                         '1');
      for (const char *msg :
           {"UnholyOS: beeps completed and stopped",
            "UnholyOS: speaker gate, mute and reset matched",
            "UnholyOS: sound event queue and default format matched"})
        Check(output.find(msg) != std::string::npos,
              "The speaker, timing, or sound event recording failed");
      VerifyAU(vm, dir, output);
      VerifyMusic(vm, dir, output);
      CheckProgramOutput(output, "/FixedAsm.HC", "fixed jit 1 42\n", '1');
      CheckProgramOutput(output, "/FixedImage.BIN", "fixed load 42\n", '1');
      Check(output.find("UnholyOS: invalid ORG left the destination intact") !=
                std::string::npos,
            "Invalid ORG modified its destination or published a symbol");
      Check(output.find(
                "UnholyOS: BINFILE checked missing file and terminator") !=
                std::string::npos,
            "BINFILE missing-file or terminator behavior changed");
      Check(
          output.find(
              "UnholyOS: rejected malformed fixed image before copying") !=
              std::string::npos,
          "Invalid fixed image modified its destination or published a symbol");
      Check(output.find("switch build 0\n") != std::string::npos &&
                output.find("UnholyOS: switch rejected duplicate case") !=
                    std::string::npos,
            "Guest switch build or duplicate case check failed");
      CheckProgramOutput(output, "/NullCase.HC",
                         "Zero\nOne\nTwo\nThree\nTen\nEleven\n", '1');
      CheckProgramOutput(output, "/SubSwitch.HC",
                         "Zero [One] Two [Three] Four [Five] \n", '1');
      for (const char *name : {"/SwitchProbe.HC", "/SwitchProbe.BIN.Z"})
        CheckProgramOutput(output, name, "switch 12 2 -1 99 17 34\n", '1');
      for (const char *name : {"/SchedulerProbe.HC", "/SchedulerProbe.BIN.Z"})
        CheckProgramOutput(output, name, "sched 1234 1 1 1 1\n", '1');
      for (const char *name : {"/JobProbe.HC", "/JobProbe.BIN.Z"})
        CheckProgramOutput(output, name,
                           "jobs masks 2 65 3 30 0 0 0\n"
                           "jobs result 42 47 1 77 22\n"
                           "jobs servant 93 0\n", '1');
      Check(output.find("UnholyOS: dead tasks reaped") != std::string::npos,
            "Terminated tasks remain in the scheduler queues");
      CheckProgramOutput(output, "/DivByHand.BIN.Z", "123456/10=12345\n", '1');
      CheckProgramOutput(output, "/AsmProbe.BIN.Z",
                         "asm import\nasm result 42\n", '1');
      if (std::string_view(memory) == "512") {
        for (auto *name :
             {"AsmProbe.BIN.Z", "DivByHand.BIN.Z", "InlineAsmProbe.BIN.Z",
              "GotoProbe.BIN.Z", "SwitchProbe.BIN.Z", "OpcodeProbe.BIN.Z",
              "FixedImage.BIN", "AsmBranchProbe.BIN.Z",
              "AsmBranchImport.BIN.Z", "AsmListingProbe.BIN.Z",
              "SchedulerProbe.BIN.Z", "JobProbe.BIN.Z", "SoundRecord.BIN.Z"})
          fs::copy_file(CaptureGuestFile(vm, dir, output, name),
                        iso.parent_path() / name,
                        fs::copy_options::overwrite_existing);
        constexpr struct
        {
          const char *name;
          size_t size;
          uint64_t hash;
        } graphics_files[]{
            {"DCProbe.GR.Z", 118, 0x1F9B24E015B471C5},
            {"RasterProbe.GR.Z", 137, 0x707AB6E911CC6482},
        };
        for (const auto &expected : graphics_files) {
          auto path = CaptureGuestFile(vm, dir, output, expected.name);
          const auto archive = FileRead(path);
          uint64_t hash = 0xCBF29CE484222325;
          for (uint8_t byte : archive)
            hash = (hash ^ byte) * 0x100000001B3;
          Check(archive.size() == expected.size && hash == expected.hash,
                "The GR.Z disk file differs from pinned TempleOS");
          fs::copy_file(path, iso.parent_path() / expected.name,
                        fs::copy_options::overwrite_existing);
        }
      }
      VerifyGuestISO(qemu, vm, dir, iso, kernel, memory, output);
      vm.ResetDeadline(5s);
      if (std::string_view(memory) == "4608") {
        std::smatch address;
        Check(std::regex_search(output, address,
                                std::regex(R"(heap address (0x[0-9a-f]+))")) &&
                  std::stoull(address[1].str(), nullptr, 16) >= (1ULL << 32),
              "The module's data allocation did not use RAM above 4 GiB");
      }
    }
    if (desktop && !startup && std::string_view(machine) == "pc" &&
        std::string_view(memory) == "512" && !secondary_slave) {
      vm.Command(R"({"execute":"cont"})");
      DriveUserTask(vm, dir, output);
    }
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
               screen.string() + R"("}})");
    VerifyVGA(screen);
    vm.Command(R"({"execute":"quit"})");
    std::cout << "QEMU " << machine << " with " << memory << " MiB\n" << output;
    if (desktop)
      std::cout
          << "Verified RedSea, BIOS handoff, long mode, VGA, kernel "
             "tables, interrupt gates, PIT, PCI, and the boot DVD.\n"
          << (startup
                  ? "Verified StartOS.HC expansion, native HolyC compilation, "
                    "TOSB execution, runtime calls, and guest-built ISO "
                    "contents.\n"
                  : "Verified Adam startup, allocator pools, and device "
                    "memory.\n");
    else
      std::cout
          << "Verified BIOS handoff, long mode, VGA, kernel tables, "
             "interrupt gates, PIT, PCI, allocator pools, and device memory.\n"
             "Compiler startup stopped before Adam graphics and terminal tasks.\n";
  } catch (...) {
    std::cerr << ReadText(serial) << ReadText(dir / "qemu.log");
    const auto reboot_log=dir / "reboot" / "serial.log";
    if (fs::exists(reboot_log))
      std::cerr << "Guest-built DVD serial log\n" << ReadText(reboot_log);
    std::cerr << "Evidence: " << dir << '\n';
    throw;
  }
  fs::remove_all(dir);
}

static void TestCompilerFailures(const char *qemu, const fs::path &iso,
                                  const fs::path &kernel,
                                  std::string_view group = {})
{
  const auto original = FileRead(iso);
  const auto media = VerifyMedia(iso, kernel);
  const auto directory = FindRedSeaEntry(original, media.root, "Compiler");
  const auto compiler_dir = ReadLE(original, directory + 40, 8);
  const auto module_entry = FindRedSeaEntry(original, compiler_dir, "Compiler.BIN");
  const auto opcode_entry = FindRedSeaEntry(original, compiler_dir, "OpCodes.DD");
  const auto module_start = ReadLE(original, module_entry + 40, 8) * 512;
  const auto opcode_start = ReadLE(original, opcode_entry + 40, 8) * 512;
  const auto adam_entry = FindRedSeaEntry(original, media.root, "Adam");
  const auto adam_dir = ReadLE(original, adam_entry + 40, 8);
  const auto taskrep_entry = FindRedSeaEntry(original, adam_dir, "TaskRep.HC");
  const auto taskrep_start = ReadLE(original, taskrep_entry + 40, 8) * 512;
  struct CCase
  {
    const char *name;
    std::string_view group;
    CBootPhase phase;
    std::string_view adam_source{};
  };
  constexpr CCase cases[]{
      {"missing-module", "module", CBootPhase::CompilerUnavailable},
      {"corrupt-module", "module", CBootPhase::CompilerInvalid},
      {"missing-export", "module", CBootPhase::CompilerMissingExport},
      {"invalid-export", "module", CBootPhase::CompilerInvalidExport},
      {"unresolved-import", "module", CBootPhase::CompilerUnresolvedImport},
      {"missing-opcodes", "opcodes", CBootPhase::OpcodeUnavailable},
      {"malformed-opcodes", "opcodes", CBootPhase::OpcodeInvalid},
      {"missing-adam-source", "adam", CBootPhase::AdamSourceFailed, "TaskRep.HC"},
      {"malformed-adam-source", "adam", CBootPhase::AdamSourceFailed, "TaskRep.HC"},
      {"invalid-ode-factor", "adam", CBootPhase::AdamSourceFailed, "AMathODE.HC"},
      {"failed-graphics-init", "adam", CBootPhase::AdamSourceFailed, "Gr/GrInitB.HC"},
      {"malformed-graphics-math", "adam", CBootPhase::AdamSourceFailed, "Gr/GrMath.HC"},
      {"boot-without-native-adam-sources", "desktop", CBootPhase::Desktop}};
  Check(group.empty() || std::ranges::any_of(cases, [&](const CCase &test) {
    return test.group == group;
  }), "Unknown compiler failure test group");
  char path[] = "/tmp/unholyos-compiler-failures-XXXXXX";
  Check(mkdtemp(path), "Cannot create compiler failure-test directory");
  const fs::path dir = path;
  try {
    for (const auto &test : cases) {
      if (!group.empty() && test.group != group)
        continue;
      auto image = original;
      if (test.phase==CBootPhase::Desktop) {
        const auto gr=FindRedSeaEntry(original,adam_dir,"Gr");
        const auto gr_dir=ReadLE(original,gr+40,8);
        for (auto entry:{FindRedSeaEntry(original,adam_dir,"ASnd.HC"),
                         FindRedSeaEntry(original,gr_dir,"GrEnd.HC"),
                         FindRedSeaEntry(original,gr_dir,"GrScrn.HC"),
                         FindRedSeaEntry(original,gr_dir,"ScrnCast.HC")})
          image[entry+2]='_';
      } else if (test.phase == CBootPhase::AdamSourceFailed) {
        if (std::string_view(test.name) == "missing-adam-source") {
          constexpr std::string_view name = "Unavailable.HC";
          std::fill(image.begin() + taskrep_entry + 2,
                    image.begin() + taskrep_entry + 40, 0);
          std::copy(name.begin(), name.end(), image.begin() + taskrep_entry + 2);
        } else if (test.adam_source == "AMathODE.HC") {
          const auto entry = FindRedSeaEntry(original, adam_dir, "AMathODE.HC");
          const auto begin = image.begin() + ReadLE(original, entry + 40, 8) * 512;
          const auto end = begin + ReadLE(original, entry + 48, 8);
          constexpr std::string_view definition = "F64 ode_alloced_factor";
          const auto type = std::search(begin, end, definition.begin(), definition.end());
          Check(type != end, "Missing source definition of the ODE time budget");
          *type = 'I';
        } else if (test.adam_source == "Gr/GrInitB.HC") {
          const auto gr = FindRedSeaEntry(original, adam_dir, "Gr");
          const auto gr_dir = ReadLE(original, gr + 40, 8);
          const auto entry = FindRedSeaEntry(original, gr_dir, "GrInitB.HC");
          const auto start = ReadLE(original, entry + 40, 8) * 512;
          const auto size = ReadLE(original, entry + 48, 8);
          constexpr std::string_view tail = "}\n\nGrInit2;";
          constexpr std::string_view failure = "  throw('AdamGr');\n}\n\nGrInit2;\n";
          const auto begin = image.begin() + start;
          const auto end = begin + size;
          const auto pos = std::search(begin, end, tail.begin(), tail.end());
          const auto new_size = pos - begin + failure.size();
          Check(pos != end, "Missing end of the graphics initializer");
          Check(new_size <= CeilDiv(size, 512) * 512,
                "No room after the graphics initializer in its disk extent");
          std::copy(failure.begin(), failure.end(), pos);
          WriteLE(image, entry + 48, new_size, 8);
        } else {
          // Preserve the extent and the earlier successful source files.
          constexpr std::string_view malformed = "U0 AdamBad( {";
          auto start = taskrep_start;
          if (test.adam_source == "Gr/GrMath.HC") {
            const auto gr = FindRedSeaEntry(original, adam_dir, "Gr");
            const auto entry = FindRedSeaEntry(original, ReadLE(original, gr + 40, 8),
                                               "GrMath.HC");
            start = ReadLE(original, entry + 40, 8) * 512;
          }
          std::copy(malformed.begin(), malformed.end(), image.begin() + start);
          image[start + malformed.size()] = 0;
        }
      } else if (test.phase == CBootPhase::CompilerUnavailable ||
          test.phase == CBootPhase::OpcodeUnavailable) {
        const auto entry = test.phase == CBootPhase::CompilerUnavailable
                               ? module_entry : opcode_entry;
        constexpr std::string_view name = "Unavailable.BIN";
        std::fill(image.begin() + entry + 2, image.begin() + entry + 40, 0);
        std::copy(name.begin(), name.end(), image.begin() + entry + 2);
      } else if (test.phase == CBootPhase::OpcodeInvalid) {
        image[opcode_start] = ';';
        image[opcode_start + 1] = 0;
      } else {
        const auto module = CompilerVariant(media.compiler, test.phase);
        Check(module.size() == media.compiler.size(),
              "Compiler failure mutation changed the file extent");
        std::copy(module.begin(), module.end(), image.begin() + module_start);
      }
      const auto variant = dir / (std::string(test.name) + ".iso");
      std::ofstream file(variant, std::ios::binary);
      file.write(reinterpret_cast<const char *>(image.data()), image.size());
      file.close();
      Check(bool(file), "Could not write private compiler failure image");
      std::cout << "Compiler failure case: " << test.name << '\n';
      TestBoot(qemu, variant, kernel, "pc", "512", 0x12378086, true, false,
                false, test.phase, true, test.adam_source);
    }
  } catch (...) {
    std::error_code ignored;
    fs::remove_all(dir, ignored);
    throw;
  }
  fs::remove_all(dir);
}

static void VerifyDatabaseRecords(const Bytes &disk)
{
  constexpr size_t fat = 2080 * 512, data = 3102 * 512, cluster_bytes = 1024;
  constexpr uint32_t eoc = 0x0FFFFFF8;
  constexpr std::string_view alias = "DATABASEDEM";
  Check(disk.size() == 68699136, "Wrong database disk geometry");
  auto offset = [](uint32_t cluster) {
    Check(cluster >= 2 && cluster < 65538, "Invalid database cluster");
    return data + cluster * cluster_bytes;
  };
  auto next = [&](uint32_t cluster) {
    return uint32_t(ReadLE(disk, fat + cluster * 4, 4)) & 0x0FFFFFFF;
  };
  uint32_t first = 0;
  std::set<uint32_t> visited;
  for (uint32_t c = 2; c < eoc && !first; c = next(c)) {
    size_t begin = offset(c);
    Check(visited.insert(c).second, "Database root chain loops");
    for (size_t p = begin; p < begin + cluster_bytes; p += 32) {
      if (!disk[p]) break;
      if (disk[p] == 0xE5 || (disk[p + 11] & 0x18) ||
          !std::equal(alias.begin(), alias.end(), disk.begin() + p))
        continue;
      Check(ReadLE(disk, p + 28, 4) == 100 * 512,
            "Wrong on-disk database size");
      first = uint32_t(ReadLE(disk, p + 20, 2) << 16 |
                       ReadLE(disk, p + 26, 2));
      break;
    }
  }
  Check(first != 0, "Missing on-disk database entry");
  Bytes actual;
  visited.clear();
  uint32_t c = first;
  for (size_t i = 0; i < 50; ++i) {
    size_t begin = offset(c);
    Check(visited.insert(c).second, "Database allocation chain loops");
    actual.insert(actual.end(), disk.begin() + begin,
                  disk.begin() + begin + cluster_bytes);
    c = next(c);
  }
  Check(c >= eoc, "Database allocation chain has wrong length");
  Bytes expected(100 * 512, 0);
  auto record = [&](size_t n, std::string_view name, std::string_view address) {
    std::copy(name.begin(), name.end(), expected.begin() + n * 512);
    std::copy(address.begin(), address.end(), expected.begin() + n * 512 + 32);
  };
  record(7, "Ada", "13 Pine");
  record(8, "Bob", "45 Elm");
  Check(actual == expected, "Database record bytes differ from saved forms");
}

#include "TestTextDesktop.hpp"

static void TestKernelCfgBoot(const char *qemu,const fs::path &iso,
                              const fs::path &disk,std::string_view profile,
                              const char *memory,const fs::path &dir)
{
  bool text=profile=="text",alt=profile=="alt",explicit_ide=profile=="ide-explicit";
  bool auto_ide=profile=="ide-auto" || explicit_ide;
  Check(text || alt || auto_ide || profile=="default","Unknown kernel configuration profile");
  fs::create_directories(dir);
  auto serial=dir/"serial.log";
  CMonitor vm(qemu,iso,dir,"pc",memory,false,disk);
  vm.Connect();
  vm.ResetDeadline(90s);
  auto output=vm.Boot(serial);
  VerifyNativeBootStorage(output);
  auto require=[&](std::string_view marker) {
    if (output.find(marker)==std::string::npos)
      throw std::runtime_error("Missing kernel configuration evidence: "+
                               std::string(marker));
  };
  require("UnholyOS: kernel cfg checks 0x00000000000000ff");
  require(text?"VGA 0x0000000000000000, rows 0x0000000000000019":
               "VGA 0x0000000000000001, rows 0x000000000000003c");
  if (auto_ide) {
    require("mem flag/value 0x0000000000000001/0x00000000000000a5");
    require("heap flag/value 0x0000000000000001/0x0000000000000000");
    require("boot 0x0000000000000055, HD 0x0000000000000044, mounted HD 0x0000000000000001");
    require("home U:/Account, cache request 0x0000000000008000, cache bytes 0x0000000000007600");
    require("IDE auto count 0x0000000000000002, first DVD 0x0000000000000055, "
            "boot command port 0x0000000000000170");
    require(explicit_ide?"boot control port 0x0000000000000374, boot unit 0x0000000000000000, "
                         "shared control port 0x0000000000000000":
                         "boot control port 0x0000000000000000, boot unit 0x0000000000000000, "
                         "shared control port 0x0000000000000374");
    if (explicit_ide)
      require("next DVD command port 0x0000000000000170, control port 0x0000000000000000, "
              "unit 0x0000000000000000");
  } else if (alt) {
    require("mem flag/value 0x0000000000000001/0x000000000000006b");
    require("heap flag/value 0x0000000000000001/0x00000000000000a5");
    require("var flag/value 0x0000000000000001/0x000000000000003c");
    require("var bytes 0x000000003c3c3c3c");
    require("boot 0x0000000000000055, HD 0x0000000000000044, mounted HD 0x0000000000000001");
    require("home U:/Account, cache request 0x0000000000008000, cache bytes 0x0000000000007600");
  } else if (text) {
    require("mem flag/value 0x0000000000000001/0x0000000000000000");
    require("heap flag/value 0x0000000000000001/0x0000000000000000");
    require("var flag/value 0x0000000000000001/0x0000000000000000");
    require("var bytes 0x0000000000000000");
    require("boot 0x0000000000000056, HD 0x0000000000000044, mounted HD 0x0000000000000000");
    require("home V:/Home, cache request 0x0000000000000000, cache bytes 0x0000000000000000");
    require("raw screen 0x0000000000000000");
    VerifyTextDesktop(vm,dir,"V:/Home>");
  } else {
    require("mem flag/value 0x0000000000000000/0x0000000000000000");
    require("heap flag/value 0x0000000000000000/0x0000000000000000");
    require("var flag/value 0x0000000000000000/0x0000000000000000");
    require("boot 0x0000000000000054, HD 0x0000000000000043, mounted HD 0x0000000000000001");
    require("home T:/Home");
    const std::regex cache(
        R"(cache request (0x[0-9a-f]+), cache bytes 0x[0-9a-f]+, cache pool (0x[0-9a-f]+))");
    std::smatch match;
    Check(std::regex_search(output,match,cache),"Missing default cache report");
    const auto request=std::stoull(match[1].str(),nullptr,16);
    const auto pool=std::stoull(match[2].str(),nullptr,16);
    constexpr uint64_t min=2048,max=0x40000,limit=0x80000000;
    Check(pool && request==(pool>=limit?max:min+(max-min)*pool/limit),
          "Default cache request did not scale with the available pool");
  }
  require("UnholyOS: text base ");
  Check(output.find("Could not start the user task")==std::string::npos,
        "Adam startup failed");
  vm.ResetDeadline(10s);
  vm.Quit();
  std::cout << "Kernel configuration " << profile << ", " << memory
            << " MiB: passed\n" << output;
}

static int TestStartupBoot(const char *qemu, const char *iso, const char *kernel,
                           const char *memory)
{
  try {
    const std::string_view size = memory;
    Check(size == "512" || size == "3072" || size == "4608",
          "Startup test memory must be 512, 3072, or 4608 MiB");
    TestBoot(qemu, iso, kernel, "pc", memory, 0x12378086, true, false, true);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}

static constexpr const char *boot_cases[]{"512", "3072", "4608", "no-hpet", "secondary-slave", "q35"};

static void RunBootCase(const char *qemu, const char *iso, const char *kernel,
                        std::string_view name)
{
  if (name == "q35")
    TestBoot(qemu, iso, kernel, "q35", "512", 0x29C08086, true, false, false,
             CBootPhase::CompilerUnavailable);
  else if (name == "no-hpet")
    TestBoot(qemu, iso, kernel, "pc,hpet=off", "512", 0x12378086, false);
  else if (name == "secondary-slave")
    TestBoot(qemu, iso, kernel, "pc", "512", 0x12378086, true, true);
  else {
    Check(name == "512" || name == "3072" || name == "4608", "Unknown boot case");
    TestBoot(qemu, iso, kernel, "pc", name.data(), 0x12378086, true);
  }
}
