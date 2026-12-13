#pragma once

#include "../Adam/Gr/GrGlbls.hpp"
#include "TestRainDrops.hpp"
#include "TestMassSpring.hpp"
#include "TestSpan.hpp"
#include "TestPhysicsGames.hpp"
#include "TestKeyboardGames.hpp"
#include "TestSupplemental.hpp"
#include "TestSupplementalRaw.hpp"
#include "TestSupplementalBinRep.hpp"
#include "TestSupplementalRuntime.hpp"
#include "TestSupplementalDebugAdam.hpp"
#include "TestSupplementalBMPView.hpp"
#include "TestSpriteGames.hpp"
#include "TestBoardGames.hpp"
#include "TestOriginalApps.hpp"
#include "TestDungeonGames.hpp"
#include "TestSupplementalGames.hpp"
#include "TestGameLifecycle.hpp"
#include "TestVoidArgs.hpp"
#include "TestToTheFront.hpp"
#include "TestOSTestSuite.hpp"
#include "TestGrModels.hpp"
#include "TestBudget.hpp"
#include "TestPsalmody.hpp"
#include "TestRawGraphicsDemos.hpp"
#include "TestTransformDemo.hpp"
#include "TestGraphicsAnimations.hpp"
#include "TestHanoiMouse.hpp"
#include "TestMathAudioDemo.hpp"
#include "TestDiskDemos.hpp"
#include "TestFileTemplates.hpp"
#include "TestLanguageTemplates.hpp"
#include "TestHorizontalLines.hpp"
#include "TestBitmapPoints.hpp"
#include "TestWindowPoints.hpp"
#include "TestBMPCodecs.hpp"
#include "TestBitmapTransform.hpp"
#include "TestDictionaryMarker.hpp"
#include "TestSunMoon.hpp"
#include "TestFloodSpans.hpp"
#include "TestPrimes.hpp"
#include "TestRangeDemos.hpp"
#include "TestSearchDemos.hpp"
#include "TestWebLogDemos.hpp"
#include "TestDebuggerDemos.hpp"
#include "TestMulticoreDemos.hpp"
#include "TestMPRadix.hpp"
#include "TestCompilerLectures.hpp"
#include "TestAssemblerDemos.hpp"
#include "TestInFileDemos.hpp"
#include "TestF64FileDemos.hpp"
#include "TestCarryDemo.hpp"
#include "TestTimeIns.hpp"
#include "TestInterruptDemo.hpp"
#include "TestPCIInterrupts.hpp"
#include "TestDolDocConversion.hpp"
#include "TestDolDocDemos.hpp"
#include "TestDolDocSpriteMenu.hpp"
#include "TestStatementDiagnostics.hpp"
#include "TestCoreLanguageDemos.hpp"
#include "TestGlobalInitializers.hpp"
#include "TestWordDefaults.hpp"
#include "TestStaticInitializers.hpp"
#include "TestAOTModuleOrder.hpp"
#include "TestPointerRight.hpp"
#include "TestAssignmentAddress.hpp"
#include "TestRegisterArithmetic.hpp"
#include "TestFloatEquality.hpp"
#include "TestComm.hpp"
#include "TestFontEditor.hpp"
#include "TestPickingDemos.hpp"
#include "TestLightTable.hpp"
#include "TestScrollBars.hpp"
#include "TestZoomPlanes.hpp"
#include "TestTextForeground.hpp"
#include "TestWallPaperFish.hpp"
#include "TestWallPaperCtrl.hpp"
#include "TestSliderDemo.hpp"
#include "TestBling.hpp"
#include "TestSupplementalTheme.hpp"
#include "TestSupplementalHymns.hpp"
#include "TestFillTri.hpp"
#include "TestFloatBranches.hpp"
#include "TestAdamMathNative.hpp"
#include "TestTrainingNative.hpp"
#include "TestODESteps.hpp"
#include "TestMatrixNative.hpp"
#include "TestCurveNative.hpp"
#include "TestDCNative.hpp"
#include "TestFaceNative.hpp"
#include "TestInkNative.hpp"
#include "TestCellsNative.hpp"
#include "TestShapeNative.hpp"
#include "TestBitmapNative.hpp"
#include "TestSpriteProbes.hpp"
#include "TestAdamHeap.hpp"
#include "TestDriveReports.hpp"
#include "TestCartesian.hpp"
#include "TestPoleZeros.hpp"
#include "TestPredatorPrey.hpp"
#include "TestTaskReport.hpp"
#include "TestMemoryReport.hpp"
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
  vm.ResetDeadline(180s);
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/DiagonalLineProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/DiagonalLineProbe.HC");)");
  const std::regex result(R"(Diagonal screen (76BFB251E30AFEE2) ([0-9]+) DONE)");
  std::smatch match;
  std::string terminal;
  test.wait([&](const auto &cells) {
    terminal=test.visible(cells);
    return std::regex_search(terminal,match,result);
  },"Diagonal screen raster differs from TempleOS",1000);
  std::cout<<"Diagonal screen checksum "<<match[1]<<" in "<<match[2]<<" us\n";
  Check(terminal.find("Diagonal checks 1F DONE")!=terminal.npos,
        "Diagonal line checks failed");
  Check(std::regex_search(terminal,match,
        std::regex(R"(Diagonal offscreen (9E6D9B3BF9562AD1) ([0-9]+) DONE)")),
        "Diagonal offscreen raster differs from TempleOS");
  std::cout<<"Diagonal offscreen checksum "<<match[1]<<" in "<<match[2]<<" us\n";
  test.wait_text("Diagonal window 1 DONE");
}

static void VerifyNetOfDots(CCharacterGraphicsTest &test)
{
  EnterGraphicsDemo(test);
  // GrUpdateScrn clears and repaints dc2 on each pass. DCBlotColor4
  // records all eight bits of the composed pixels before packing VGA.
  test.cmd(
      R"("DOT %X %X %X\n",gr.dc->body,gr.dc_cache->body,&winmgr.updates;)");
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
  // DCFill clears the canvas before the window manager copies the background.
  const auto after_clear=ReadPhysical<1>(test.vm,updates)[0];
  test.wait([&](const auto &) {
    return ReadPhysical<1>(test.vm,updates)[0]>after_clear+2;
  },"Window manager did not redraw after NetOfDots cleared");
  const auto background=pixels(composed+offset,length,"canvas-background");
  test.enter_setup("U8 *dotp=gr.dc->body+640*340;I64 doti;");
  test.enter_setup("for(doti=32;doti<64;doti++) dotp[doti]=doti&15;");
  test.enter_setup("for(doti=0;doti<256;doti++) dotp[64+doti]=doti;");
  test.enter_setup("for(doti=320;doti<384;doti+=3) dotp[doti]=0x80+doti%64;");
  Bytes source(length, 0xFF);
  for (size_t i = 32; i < 64; i++)
    source[i] = i & 15;
  for (size_t i = 0; i < 256; i++)
    source[64 + i] = i;
  for (size_t i = 320; i < 384; i += 3)
    source[i] = 0x80 + i % 64;
  test.wait(
      [&](const auto &) {
        return pixels(canvas + offset, length, "canvas-source") == source;
      },
      "The terminal did not finish writing the indexed pixels", 100);
  auto wanted = background;
  for (size_t i = 0; i < length; i++)
    if (source[i] != 0xFF)
      wanted[i] = source[i];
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
#include "TestPostInstall.hpp"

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

static bool DistroHardDrive(std::string_view mode)
{
  return mode == "--distro-hd-boot" || mode == "--original-startup-hd" ||
         mode == "--supplemental-hymns-hd";
}

static bool IsDistroBootMode(std::string_view mode)
{
  return mode == "--to-the-front" || mode == "--to-the-front-reference" ||
      mode == "--ostest-build" || mode == "--ostest-build-reference" ||
      mode == "--ostest-run" || mode == "--ostest-run-reference" ||
      mode == "--ostest-prefix" || mode == "--ostest-prefix-reference" ||
      mode == "--ostest-prefix-titanium" || mode == "--ostest-prefix-titanium-reference" ||
      mode == "--void-args" || mode == "--void-args-reference" ||
      mode == "--account-home" || mode == "--account-home-reference" ||
      mode == "--digital-logic" || mode == "--digital-logic-reference" ||
      mode == "--raindrops" || mode == "--raindrops-reference" ||
      mode == "--mass-spring" || mode == "--mass-spring-reference" ||
      mode == "--span" || mode == "--span-reference" ||
      mode == "--game-collision" || mode == "--game-collision-reference" ||
      mode == "--whap" || mode == "--whap-reference" ||
      mode == "--halogen" || mode == "--halogen-reference" ||
      mode == "--the-dead" || mode == "--the-dead-reference" ||
      mode == "--flap-bat" || mode == "--flap-bat-reference" ||
      mode == "--keep-away" || mode == "--keep-away-reference" ||
      mode == "--titanium" || mode == "--titanium-reference" ||
      mode == "--x-caliber" || mode == "--x-caliber-reference" ||
      mode == "--big-guns" || mode == "--big-guns-reference" ||
      mode == "--dun-gen" || mode == "--dun-gen-reference" ||
      mode == "--castle-frankenstein" || mode == "--castle-frankenstein-reference" ||
      mode == "--black-diamond" || mode == "--black-diamond-reference" ||
      mode == "--tree-checkers" || mode == "--tree-checkers-reference" ||
      mode == "--strut" || mode == "--strut-reference" ||
      mode == "--zing" || mode == "--zing-reference" ||
      mode == "--elephant-walk" || mode == "--elephant-walk-reference" ||
      mode == "--sup1-b17" || mode == "--sup1-b17-reference" ||
      mode == "--sup1-coach" || mode == "--sup1-coach-reference" ||
      mode == "--sup1-flappy" || mode == "--sup1-flappy-reference" ||
      mode == "--sup1-missile-defense" || mode == "--sup1-missile-defense-reference" ||
      mode == "--sup1-rocks" || mode == "--sup1-rocks-reference" ||
      mode == "--sup1-chess" || mode == "--sup1-chess-reference" ||
      mode == "--sup1-dining-stars" || mode == "--sup1-dining-stars-reference" ||
      mode == "--sup1-pilgrims" || mode == "--sup1-pilgrims-reference" ||
      mode == "--sup1-after-egypt" || mode == "--sup1-after-egypt-reference" ||
      mode == "--game-template" || mode == "--game-template-reference" ||
      mode == "--circle-trace" || mode == "--circle-trace-reference" ||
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
      mode == "--bling" || mode == "--bling-reference" ||
      mode == "--supplemental-theme" || mode == "--supplemental-theme-reference" ||
      mode == "--supplemental-hymns" || mode == "--supplemental-hymns-reference" ||
      mode == "--supplemental-awake" || mode == "--supplemental-awake-reference" ||
      mode == "--supplemental-hymns-hd" ||
      mode == "--fill-tri" || mode == "--fill-tri-reference" ||
      mode == "--float-branches" || mode == "--float-branches-reference" ||
      mode == "--adam-math-native" || mode == "--adam-math-native-reference" ||
      mode == "--training-native" || mode == "--training-native-reference" ||
      mode == "--ode-steps" || mode == "--ode-steps-reference" ||
      mode == "--matrix-native" || mode == "--matrix-native-reference" ||
      mode == "--curve-native" || mode == "--curve-native-reference" ||
      mode == "--dc-native" || mode == "--dc-native-reference" ||
      mode == "--face-native" || mode == "--face-native-reference" ||
      mode == "--ink-native" || mode == "--ink-native-reference" ||
      mode == "--cells-native" || mode == "--cells-native-reference" ||
      mode == "--shape-native" || mode == "--shape-native-reference" ||
      mode == "--bitmap-native" || mode == "--bitmap-native-reference" ||
      SpriteProbe(mode) ||
      mode == "--supplemental-hymn-interpolation" ||
      mode == "--supplemental-hymn-interpolation-reference" ||
      mode == "--adam-heap" || mode == "--adam-heap-reference" ||
      mode == "--cartesian" || mode == "--cartesian-reference" ||
      mode == "--task-report" || mode == "--task-report-reference" ||
      mode == "--memory-report" || mode == "--memory-report-reference" ||
      mode == "--doc-list" || mode == "--doc-list-reference" ||
      mode == "--doldoc-help" || mode == "--doldoc-help-reference" ||
      mode == "--adam-help" || mode == "--adam-help-reference" ||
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
      mode == "--dirty-vga" || mode == "--dirty-vga-reference" ||
      mode == "--dc-callback-identity" || mode == "--dc-callback-identity-reference" ||
      mode == "--screen-overlay" || mode == "--screen-overlay-reference" ||
      mode == "--screen-compose" || mode == "--screen-compose-reference" ||
      mode == "--horizontal-lines" || mode == "--horizontal-lines-reference" ||
      mode == "--bitmap-points" || mode == "--bitmap-points-reference" ||
      mode == "--window-points" || mode == "--window-points-reference" ||
      mode == "--bmp-codecs" || mode == "--bmp-codecs-reference" ||
      mode == "--marker-membership" || mode == "--marker-membership-reference" ||
      mode == "--bitmap-transform" || mode == "--bitmap-transform-reference" ||
      mode == "--bitmap-transform-upload" ||
      mode == "--math-audio-demo" || mode == "--math-audio-demo-reference" ||
      mode == "--keyboard-sound-demos" || mode == "--keyboard-sound-demos-reference" ||
      mode == "--sun-moon" || mode == "--sun-moon-reference" ||
      mode == "--flood-spans" || mode == "--flood-spans-reference" ||
      mode == "--vga-sprite-animations" || mode == "--vga-sprite-animations-reference" ||
      mode == "--compiler-lectures" || mode == "--compiler-lectures-reference" ||
      mode == "--mini-compiler" || mode == "--mini-compiler-reference" ||
      mode == "--fixed-point-lecture" || mode == "--fixed-point-lecture-reference" ||
      mode == "--assembler-demos" || mode == "--assembler-demos-reference" ||
      mode == "--infile-demos" || mode == "--infile-demos-reference" ||
      mode == "--f64-file-demos" || mode == "--f64-file-demos-reference" ||
      mode == "--carry-demo" || mode == "--carry-demo-reference" ||
      mode == "--time-ins" || mode == "--time-ins-reference" ||
      mode == "--interrupt-demo" || mode == "--interrupt-demo-reference" ||
      mode == "--doldoc-conversion" || mode == "--doldoc-conversion-reference" ||
      mode == "--doldoc-demos" || mode == "--doldoc-demos-reference" ||
      mode == "--doldoc-sprite-menu" || mode == "--doldoc-sprite-menu-reference" ||
      mode == "--disk-demos" || mode == "--disk-demos-reference" ||
      mode == "--file-templates" || mode == "--file-templates-reference" ||
      mode == "--supplemental-raw" || mode == "--supplemental-raw-reference" ||
      mode == "--supplemental-binrep" || mode == "--supplemental-binrep-reference" ||
      mode == "--supplemental-runtime" || mode == "--supplemental-runtime-reference" ||
      mode == "--supplemental-editing" || mode == "--supplemental-editing-reference" ||
      mode == "--supplemental-movie-bmp" || mode == "--supplemental-movie-bmp-reference" ||
      mode == "--supplemental-bmp-view" || mode == "--supplemental-bmp-view-reference" ||
      mode == "--supplemental-cyrillic-font" || mode == "--supplemental-cyrillic-font-reference" ||
      mode == "--supplemental-reindent" || mode == "--supplemental-reindent-reference" ||
      mode == "--supplemental-processor-defines" || mode == "--supplemental-processor-defines-reference" ||
      mode == "--supplemental-point-records" || mode == "--supplemental-point-records-reference" ||
      mode == "--supplemental-sprite-conversion" || mode == "--supplemental-sprite-conversion-reference" ||
      mode == "--supplemental-key-help" || mode == "--supplemental-key-help-reference" ||
      mode == "--supplemental-hd-compile" || mode == "--supplemental-hd-compile-reference" ||
      mode == "--supplemental-synth" || mode == "--supplemental-synth-reference" ||
      mode == "--supplemental-debug-adam" || mode == "--supplemental-debug-adam-reference" ||
      mode == "--language-templates" || mode == "--language-templates-reference" ||
      mode == "--search-demos" || mode == "--search-demos-reference" ||
      mode == "--web-log-demos" || mode == "--web-log-demos-reference" ||
      mode == "--debugger-demos" || mode == "--debugger-demos-reference" ||
      mode == "--dictionary-marker" || mode == "--dictionary-marker-reference" ||
      mode == "--autocomplete-reset" || mode == "--autocomplete-reset-reference" ||
      mode == "--statement-diagnostics" || mode == "--statement-diagnostics-reference" ||
      mode == "--core-language-demos" || mode == "--core-language-demos-reference" ||
      mode == "--keyboard-lookup" || mode == "--keyboard-lookup-reference" ||
      mode == "--global-initializers" || mode == "--global-initializers-reference" ||
      mode == "--word-defaults" || mode == "--word-defaults-reference" ||
      mode == "--static-initializers" || mode == "--static-initializers-reference" ||
      mode == "--aot-module-order" || mode == "--aot-module-order-reference" ||
      mode == "--aot-import-calls" || mode == "--aot-import-calls-reference" ||
      mode == "--aot-import-data" || mode == "--aot-import-data-reference" ||
      mode == "--aot-import-power" || mode == "--aot-import-power-reference" ||
      mode == "--aot-asm-import-expr" || mode == "--aot-asm-import-expr-reference" ||
      mode == "--aot-typed-asm-import" || mode == "--aot-typed-asm-import-reference" ||
      mode == "--aot-asm-label-distances" || mode == "--aot-asm-label-distances-reference" ||
      mode == "--asm-label-sums" || mode == "--asm-label-sums-reference" ||
      mode == "--asm-label-chains" || mode == "--asm-label-chains-reference" ||
      mode == "--asm-label-products" || mode == "--asm-label-products-reference" ||
      mode == "--asm-label-layout" || mode == "--asm-label-layout-reference" ||
      mode == "--pointer-right" || mode == "--pointer-right-reference" ||
      mode == "--assignment-address" || mode == "--assignment-address-reference" ||
      mode == "--register-arithmetic" || mode == "--register-arithmetic-reference" ||
      mode == "--float-equality" || mode == "--float-equality-reference" ||
      mode == "--comm" || mode == "--comm-reference" ||
      mode == "--scroll-bars" || mode == "--scroll-bars-reference" ||
      mode == "--raw-graphics-demos" || mode == "--raw-graphics-demos-reference" ||
      mode == "--distro-boot" || mode == "--distro-hd-boot" || mode == "--supplemental-install" ||
      mode == "--atapi-retry-read" || mode == "--atapi-retry-read-reference" ||
      mode == "--distro-boot-reference" || mode.starts_with("--ring3-demo") ||
      mode == "--stack-grow-demo" || mode == "--stack-grow-demo-reference" ||
      mode == "--home-default-tools" || mode == "--home-default-tools-reference" ||
      mode == "--post-install" || mode == "--post-install-reference" ||
      mode == "--original-startup" || mode == "--original-startup-reference" ||
      mode == "--original-startup-hd";
}

static bool IsDistroBootCpuMode(std::string_view mode)
{
  if (mode.ends_with("-reference"))
    mode.remove_suffix(sizeof("-reference")-1);
  return mode=="--transform-demo" || mode=="--pole-zeros" ||
         mode=="--predator-prey" || mode=="--primes" || mode=="--mp-radix" ||
         mode=="--multicore-demos" || mode=="--range-demos" ||
         mode=="--pci-interrupts" || mode=="--flood-spans" ||
         mode=="--shadow-demo" || mode=="--task-report" || mode=="--memory-report";
}

static void WaitDistroDesktop(CCharacterGraphicsTest &test,const char *prompt,
                             bool optional_tour=false)
{
  if (test.reference) {
    test.WaitDesktop(prompt,false,optional_tour);
    return;
  }
  Check(test.boot.find("UnholyOS: PS/2 heap FIFOs") == std::string::npos &&
            test.boot.find("UnholyOS: text base") == std::string::npos,
        "Distribution kernel ran fixture instrumentation");
  test.base = ReadPhysical<1>(
      test.vm, ReadBootExport(test.vm,"gr") + offsetof(CGrGlbls, text_base))[0];
  Check(test.in_memory(test.base, sizeof(CCharacterGraphicsTest::Cells)),
        "Invalid distribution graphics text layer");
  test.wait_text(prompt);
}

static void VerifyNativeBuildTools(CCharacterGraphicsTest &test,
                                   const fs::path &media)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;DocClear(,1);");
  test.cmd("I64 native_len;U8 *native_data;");
  const auto directory=media.parent_path()/"Compiler/Native";
  constexpr const char *names[]{"NativeLink.BIN","NativeKernelImage.BIN"};
  for (size_t i=0;i<std::size(names);i++) {
    const auto expected=FileRead(directory/names[i]);
    const auto marker="NATIVETOOL"+std::to_string(i)+" ";
    test.cmd((i?std::string("Free(native_data);"):std::string{})+
             "native_data=FileRead(\"::/Compiler/Native/"+names[i]+"\",&native_len);\""+
             marker+R"(%X %X %X\n",native_data,&native_len,&native_data;)");
    const auto fields=test.addresses(marker,{1,8,8});
    const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
    Check(!expected.empty() && size==expected.size() && test.in_memory(fields[0],size),
          "Invalid native build tool extent");
    const auto captured=CaptureGuestFile(test.vm,test.dir/names[i],fields[0],size);
    Check(FileRead(captured)==expected,"Packaged native build tool differs from host image");
  }
  test.cmd("Free(native_data);");
  std::cout<<"Guest read both native build tools under Compiler/Native\n";
}

#include "TestAccountHome.hpp"
#include "TestDistroStorage.hpp"

static int TestDistroBoot(const char *qemu, const fs::path &media,
                          const fs::path &dir, bool hard_drive, bool reference,
                          std::string_view mode, const char *cpus="1")
{
  try {
    if (mode == "--supplemental-reindent")
      VerifyHostModuleMedia(media,"Linux/Fixtures/SupplementalReindentProbe.HC",
                            "SupplementalReindentProbe.HC","Linux/Fixtures");
    if (mode == "--supplemental-sprite-conversion")
      VerifyHostModuleMedia(media,"Linux/Fixtures/SupplementalSpriteProbe.HC",
                            "SupplementalSpriteProbe.HC","Linux/Fixtures");
    if (mode == "--supplemental-key-help")
      VerifyHostModuleMedia(media,"Linux/Fixtures/SupplementalKeyHelpProbe.HC",
                            "SupplementalKeyHelpProbe.HC","Linux/Fixtures");
    if (mode == "--raindrops")
      VerifyHostModuleMedia(media, "Demo/Games/RainDrops.HC", "RainDrops.HC",
                            "Demo/Games");
    if (mode == "--game-collision")
      VerifyHostModuleMedia(media,"Demo/Games/Collision.HC","Collision.HC","Demo/Games");
    if (mode == "--whap")
      VerifyHostModuleMedia(media,"Demo/Games/Whap.HC","Whap.HC","Demo/Games");
    if (mode == "--halogen")
      VerifyHostModuleMedia(media,"Demo/Games/Halogen.HC","Halogen.HC","Demo/Games");
    if (mode == "--the-dead")
      VerifyHostModuleMedia(media,"Demo/Games/TheDead.HC","TheDead.HC","Demo/Games");
    if (mode == "--flap-bat")
      VerifyHostModuleMedia(media, "Demo/Games/FlapBat.HC",
                             "FlapBat.HC", "Demo/Games");
    if (mode == "--keep-away" || mode == "--titanium" || mode == "--x-caliber") {
      const auto app=mode=="--keep-away" ? "KeepAway" :
          mode=="--titanium" ? "Titanium" : "X-Caliber";
      const auto directory=std::string("Apps/")+app;
      for (auto name:{"Run.HC","Load.HC"})
        VerifyHostModuleMedia(media,fs::path(directory)/name,name,directory.c_str());
      const auto name=std::string(app)+".HC";
      VerifyHostModuleMedia(media,fs::path(directory)/name,name.c_str(),directory.c_str());
      if (mode=="--x-caliber")
        VerifyHostModuleMedia(media,fs::path(directory)/"XCCtrls.HC","XCCtrls.HC",directory.c_str());
    }
    if (mode == "--big-guns")
      VerifyHostModuleMedia(media,"Demo/Games/BigGuns.HC","BigGuns.HC","Demo/Games");
    if (mode=="--dun-gen" || mode=="--castle-frankenstein" || mode=="--black-diamond") {
      const auto name=DungeonGameName(mode)+".HC";
      VerifyHostModuleMedia(media,fs::path("Demo/Games")/name,name.c_str(),"Demo/Games");
    }
    if (mode == "--tree-checkers") {
      VerifyHostModuleMedia(media,"Demo/Games/TreeCheckers.HC","TreeCheckers.HC","Demo/Games");
      if (std::getenv("SCHEDULED_FRAMES") || std::getenv("SCHEDULED_PROFILE"))
        VerifyHostModuleMedia(media,"Linux/Fixtures/ScheduledFramesProbe.HC",
                              "ScheduledFramesProbe.HC","Linux/Fixtures");
    }
    if (mode == "--strut")
      for (const auto *name:{"Load.HC","Run.HC","Strut.HC"})
        VerifyHostModuleMedia(media,fs::path("Apps/Strut")/name,name,"Apps/Strut");
    if (mode == "--zing")
      VerifyHostModuleMedia(media,"Demo/Games/Zing.HC","Zing.HC","Demo/Games");
    if (mode == "--elephant-walk")
      VerifyHostModuleMedia(media,"Demo/Games/ElephantWalk.HC","ElephantWalk.HC","Demo/Games");
    if (mode == "--game-template")
      VerifyHostModuleMedia(media,"Demo/Templates/Game1.HC","Game1.HC","Demo/Templates");
    if (mode == "--circle-trace")
      VerifyHostModuleMedia(media,"Demo/Games/CircleTrace.HC","CircleTrace.HC","Demo/Games");
    if (mode == "--to-the-front") {
      if (std::getenv("SCHEDULED_FRAMES") || std::getenv("SCHEDULED_PROFILE") ||
          std::getenv("SCHEDULED_LOS"))
        VerifyHostModuleMedia(media,"Linux/Fixtures/ScheduledFramesProbe.HC",
                              "ScheduledFramesProbe.HC","Linux/Fixtures");
      for (const auto *name:{"Load.HC","Run.HC","Install.HC","TTFGlbls.HC",
            "TTFLib.HC","TTFInit.HC","TTFVis.HC","TTFFire.HC","TTFMove.HC",
            "TTFDraw.HC","ToTheFront.HC"})
        VerifyHostModuleMedia(media,fs::path("Apps/ToTheFront")/name,name,
                              "Apps/ToTheFront");
      for (const auto *name:{"Human.HC","SimpleAI.HC"})
        VerifyHostModuleMedia(media,fs::path("Apps/ToTheFront/AIs")/name,name,
                              "Apps/ToTheFront/AIs");
    }
    if (!reference && mode.starts_with("--ostest-")) {
      VerifyHostModuleMedia(media,"Misc/OSTestSuite.HC","OSTestSuite.HC","Misc");
      if (!mode.starts_with("--ostest-build")) {
        for (const auto *name:{"BlackDiamond.HC","Talons.HC","FlatTops.HC",
                               "DunGen.HC","CastleFrankenstein.HC","ZoneOut.HC",
                               "Varoom.HC","Rocket.HC","RocketScience.HC","BattleLines.HC",
                               "BomberGolf.HC","RawHide.HC","Squirt.HC","Wenceslas.HC"})
          VerifyHostModuleMedia(media,fs::path("Demo/Games")/name,name,"Demo/Games");
        for (const auto *name:{"Stadium.HC","StadiumBG.GR","StadiumGen.HC"})
          VerifyHostModuleMedia(media,fs::path("Demo/Games/Stadium")/name,name,"Demo/Games/Stadium");
        VerifyHostModuleMedia(media,"Demo/MultiCore/LoadTest.HC","LoadTest.HC","Demo/MultiCore");
        VerifyHostModuleMedia(media,"Demo/Templates/InEdUtil.IN","InEdUtil.IN","Demo/Templates");
      }
    }
    if (mode == "--void-args") {
      VerifyHostModuleMedia(media,"Linux/Fixtures/VoidArgsProbe.HC",
                            "VoidArgsProbe.HC","Linux/Fixtures");
      for (const auto *name:{"Load.HC","TTFFire.HC","TTFMove.HC"})
        VerifyHostModuleMedia(media,fs::path("Apps/ToTheFront")/name,
                              name,"Apps/ToTheFront");
    }
    if (mode == "--comm") {
      VerifyHostModuleMedia(media,"Doc/Comm.HC","Comm.HC","Doc");
      VerifyHostModuleMedia(media,"Linux/Fixtures/CommProbe.HC","CommProbe.HC");
    }
    if (mode=="--pci-interrupts") {
      VerifyHostModuleMedia(media,"Demo/Lectures/PCIInterrupts.HC",
                            "PCIInterrupts.HC","Demo/Lectures");
      VerifyHostModuleMedia(media,"Linux/Fixtures/PCIInterruptsProbe.HC",
                            "PCIInterruptsProbe.HC","Linux/Fixtures");
    }
    if (mode=="--interrupt-demo")
      VerifyHostModuleMedia(media,"Demo/Lectures/InterruptDemo.HC",
                            "InterruptDemo.HC","Demo/Lectures");
    if (mode == "--home-default-tools")
      VerifyHostModuleMedia(media,"Linux/Fixtures/HomeDefaultToolsProbe.HC",
                            "HomeDefaultToolsProbe.HC");
    if (mode == "--post-install")
      VerifyHostModuleMedia(media,"Linux/Fixtures/PostInstallProbe.HC","PostInstallProbe.HC");
    if (mode == "--account-home")
      VerifyHostModuleMedia(media,"Linux/Fixtures/AccountHomeProbe.HC","AccountHomeProbe.HC");
    if (mode == "--pan-text")
      VerifyHostModuleMedia(media,"Demo/Graphics/PanText.HC","PanText.HC",
                            "Demo/Graphics");
    if (mode == "--palette-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/Palette.HC","Palette.HC",
                            "Demo/Graphics");
    if (mode == "--grid-demo")
      VerifyHostModuleMedia(media,"Demo/Graphics/Grid.HC","Grid.HC",
                            "Demo/Graphics");
    if (mode == "--lines-demo") {
      VerifyHostModuleMedia(media,"Demo/Graphics/Lines.HC","Lines.HC",
                            "Demo/Graphics");
      VerifyHostModuleMedia(media,"Linux/Fixtures/DiagonalLineProbe.HC",
                            "DiagonalLineProbe.HC","Linux/Fixtures");
    }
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
    if (mode == "--multicore-demos")
      for (const auto *name:{"MPAdd.HC","Palindrome.HC"})
        VerifyHostModuleMedia(media,fs::path("Demo/MultiCore")/name,name,"Demo/MultiCore");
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
    if (mode == "--doldoc-sprite-menu")
      for (const auto *name:{"MenuSprite.HC","NumBible.HC"})
        VerifyHostModuleMedia(media,fs::path("Demo/DolDoc")/name,name,"Demo/DolDoc");
    if (mode == "--disk-demos") {
      for (const auto *name:{"DskRaw.HC","FPrintF.HC"})
        VerifyHostModuleMedia(media,fs::path("Demo/Dsk")/name,name,"Demo/Dsk");
      VerifyHostModuleMedia(media,"Linux/Fixtures/DiskBlockExceptionProbe.HC",
                            "DiskBlockExceptionProbe.HC","Linux/Fixtures");
      VerifyHostModuleMedia(media,"Linux/Fixtures/DiskDumpProbe.HC",
                            "DiskDumpProbe.HC","Linux/Fixtures");
    }
    if (mode == "--file-templates") {
      for (const auto *name:{"Util1.HC","Util2.HC"})
        VerifyHostModuleMedia(media,fs::path("Demo/Templates")/name,name,"Demo/Templates");
      VerifyHostModuleMedia(media,"Linux/Fixtures/FileMaskRetryProbe.HC",
                            "FileMaskRetryProbe.HC","Linux/Fixtures");
    }
    if (mode == "--language-templates") {
      for (const auto *name:{"Lex1.HC","Registry1.HC"})
        VerifyHostModuleMedia(media,fs::path("Demo/Templates")/name,name,"Demo/Templates");
      VerifyHostModuleMedia(media,"Linux/Fixtures/LanguageTemplatesProbe.HC",
                            "LanguageTemplatesProbe.HC","Linux/Fixtures");
    }
    if (mode=="--range-demos") {
      VerifyHostModuleMedia(media,"Demo/MagicPairs.HC","MagicPairs.HC","Demo");
      VerifyHostModuleMedia(media,"Demo/Templates/MultiCore1.HC","MultiCore1.HC",
                            "Demo/Templates");
    }
    if (mode=="--debugger-demos") {
      VerifyHostModuleMedia(media,"Demo/DbgDemo.HC","DbgDemo.HC","Demo");
      VerifyHostModuleMedia(media,"Demo/Spy.HC","Spy.HC","Demo");
    }
    if (mode=="--search-demos") {
      VerifyHostModuleMedia(media,"Demo/PhoneNumWords.HC","PhoneNumWords.HC","Demo");
      VerifyHostModuleMedia(media,"Demo/DolDoc/UnusedDefine.HC","UnusedDefine.HC","Demo/DolDoc");
      VerifyHostModuleMedia(media,"Demo/WordSearch.HC","WordSearch.HC","Demo");
      for (const auto *name:{"Load.HC","Run.HC","VocabQuiz.HC"})
        VerifyHostModuleMedia(media,std::string("Apps/Vocabulary/")+name,name,"Apps/Vocabulary");
      VerifyHostModuleMedia(media,"Linux/Fixtures/SearchDemosProbe.HC",
                            "SearchDemosProbe.HC","Linux/Fixtures");
    }
    if (mode=="--web-log-demos") {
      for (const auto *name:{"WebLogRep.HC","WebLogScramble.HC","access_150211.LOG",
                             "access_150212.LOG","access_150213.LOG","access_170605.log",
                             "access_170606.log","access_170622.log"})
        VerifyHostModuleMedia(media,std::string("Demo/WebLogDemo/")+name,name,"Demo/WebLogDemo");
      VerifyHostModuleMedia(media,"Linux/Fixtures/WebLogDemoProbe.HC",
                            "WebLogDemoProbe.HC","Linux/Fixtures");
    }
    if (mode == "--horizontal-lines" && !std::getenv("COVERED_SPAN_BENCH") &&
        !std::getenv("THIN_LINE3_BENCH") && !std::getenv("THIN_PLOT_BENCH"))
      VerifyHostModuleMedia(media,"Linux/Fixtures/HorizontalLinesProbe.HC",
                            "HorizontalLinesProbe.HC","Linux/Fixtures");
    if (mode == "--bitmap-transform")
      VerifyHostModuleMedia(media,"Linux/Fixtures/BitmapTransformProbe.HC",
                            "BitmapTransformProbe.HC","Linux/Fixtures");
    if (mode == "--word-defaults")
      VerifyHostModuleMedia(media,"Linux/Fixtures/WordDefaultProbe.HC",
                            "WordDefaultProbe.HC","Linux/Fixtures");
    if (mode == "--float-equality")
      VerifyHostModuleMedia(media,"Linux/Fixtures/FloatEqualityProbe.HC",
                            "FloatEqualityProbe.HC","Linux/Fixtures");
    if (mode == "--flood-spans")
      VerifyHostModuleMedia(media,"Linux/Fixtures/FloodSpanBench.HC",
                            "FloodSpanBench.HC","Linux/Fixtures");
    if (mode == "--dictionary-marker") {
      VerifyHostModuleMedia(media,"Demo/SuggestSpelling.HC","SuggestSpelling.HC","Demo");
      VerifyHostModuleMedia(media,"Linux/Fixtures/DictionaryMarkerProbe.HC",
                            "DictionaryMarkerProbe.HC","Linux/Fixtures");
    }
    if (mode == "--statement-diagnostics")
      VerifyHostModuleMedia(media,"Demo/GlblVars.HC","GlblVars.HC","Demo");
    if (mode == "--mp-radix") {
      VerifyHostModuleMedia(media,"Demo/MultiCore/MPRadix.HC","MPRadix.HC","Demo/MultiCore");
      VerifyHostModuleMedia(media,"Linux/Fixtures/QSort4Probe.HC","QSort4Probe.HC");
      VerifyHostModuleMedia(media,"Linux/Fixtures/ScaledIncDecProbe.HC","ScaledIncDecProbe.HC");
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
    if (mode=="--span")
      for (auto name:{"Install.HC","Load.HC","Run.HC","Span.HH","SpanBridge.HC",
                       "SpanDerive.HC","SpanMain.HC","SpanNew.HC"})
        VerifyHostModuleMedia(media,fs::path("Apps/Span")/name,name,"Apps/Span");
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
    const bool supplemental_install=mode=="--supplemental-install";
    const bool supplemental_raw=mode.starts_with("--supplemental-raw");
    CMonitor vm(qemu, hard_drive ? fs::path{} : media, dir, "pc", "512", false,
                hard_drive ? media : (supplemental_install || supplemental_raw) ? dir/"owned.img" : fs::path{},
                supplemental_install,
                reference || mode=="--dirty-vga" || mode=="--dc-callback-identity" ||
                    (mode=="--horizontal-lines" && (std::getenv("COVERED_SPAN_BENCH") ||
                                                     std::getenv("THIN_LINE3_BENCH") ||
                                                     std::getenv("THIN_PLOT_BENCH"))) ||
                    (mode=="--screen-compose" && std::getenv("GLYPH_BENCH")) ||
                    mode=="--marker-membership" || mode=="--bitmap-points" ||
                    mode=="--bmp-codecs" ||
                    mode=="--assignment-address" ||
                    mode=="--register-arithmetic" ||
                    mode=="--float-branches" ||
                    mode=="--adam-math-native" ||
                    mode=="--training-native" ||
                    mode=="--memory-report" ||
                    mode=="--ode-steps" ||
                    mode=="--matrix-native" ||
                    mode=="--curve-native" ||
                    mode=="--dc-native" ||
                    mode=="--face-native" ||
                    mode=="--ink-native" ||
                    mode=="--cells-native" ||
                    mode=="--shape-native" ||
                    mode=="--flood-spans" ||
                    mode=="--bitmap-native" ||
                    SpriteProbe(mode) ||
                    mode=="--supplemental-sprite-conversion" ||
                    mode=="--supplemental-movie-bmp" ||
                    mode=="--supplemental-cyrillic-font" ||
                    mode=="--supplemental-hd-compile" ||
                    mode=="--supplemental-synth" ||
                    mode=="--adam-heap" ||
                    mode.starts_with("--supplemental-hymns") ||
                    mode=="--supplemental-awake" ||
                    mode=="--supplemental-hymn-interpolation" ||
                    mode=="--window-points" ||
                    mode=="--bitmap-transform-upload", false, {},
                cpus, optical_fault, mode=="--comm" || mode=="--comm-reference");
    const bool distro_boot=mode=="--distro-boot" || mode=="--distro-hd-boot";
    // The full distribution loads Adam and its dictionary before the prompt.
    // Keep that startup budget independent of the test's interaction budget.
    if (supplemental_raw)
      vm.ResetDeadline(120s);
    else if (!reference || mode.starts_with("--sup1-") || supplemental_install ||
             mode.starts_with("--sprite-raw") || mode.starts_with("--mouse-demo") ||
             distro_boot ||
             mode.starts_with("--adam-help") || mode.starts_with("--doldoc-help") ||
             mode.starts_with("--range-demos") || mode=="--mass-spring" ||
             mode=="--predator-prey" || mode=="--flood-spans" ||
             mode=="--game-template")
      vm.ResetDeadline(90s);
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
    WaitDistroDesktop(test,hard_drive && !reference ? "D:/Home>" : "T:/Home>",
                     mode=="--account-home-reference");
    if (!reference)
      vm.ResetDeadline(distro_boot ? 90s : 30s);
    if (mode.starts_with("--to-the-front")) {
      VerifyToTheFront(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--ostest-")) {
      VerifyOSTestSuiteBuild(test,mode);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--void-args")) {
      VerifyVoidArgs(test);
      vm.Quit();
      return 0;
    }
    if (supplemental_install) {
      test.vm.ResetDeadline(300s);
      test.cmd("WinMax;AutoComplete(0);");
      test.enter_setup("if(!Let2Drv('C',0))ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);");
      test.cmd(R"("SUPPLEMENTAL INSTALL %d DONE\n",CopyTree("::/","C:/")>0;)");
      test.wait([&](const auto &cells) {
        return test.visible(cells).find("SUPPLEMENTAL INSTALL 1 DONE")!=std::string::npos;
      },"Supplemental installation did not finish",6000);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--account-home")) {
      VerifyAccountHome(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--doldoc-help")) {
      vm.ResetDeadline(90s);
      VerifyDolDocHelp(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--adam-help")) {
      vm.ResetDeadline(90s);
      VerifyAdamHelp(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--dc-callback-identity")) {
      VerifyDCCallbackIdentity(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--hanoi") || mode.starts_with("--mouse-demo") ||
        mode.starts_with("--clean-vga") || mode.starts_with("--dirty-vga") ||
        mode.starts_with("--screen-overlay") || mode.starts_with("--screen-compose")) {
      if (mode.starts_with("--screen-compose"))
        MeasureScreenCompose(test);
      else if (mode.starts_with("--screen-overlay"))
        MeasureScreenOverlay(test);
      else if (mode.starts_with("--clean-vga"))
        MeasureCleanVGA(test);
      else if (mode.starts_with("--dirty-vga"))
        MeasureDirtyVGA(test);
      else if (mode.starts_with("--hanoi"))
        VerifyHanoi(test);
      else {
        vm.ResetDeadline(90s);
        VerifyMouseDemo(test);
      }
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--predator-prey")) {
      VerifyPredatorPrey(test,cpus);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--keyboard-sound-demos")) {
      VerifyKeyboardSoundDemos(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--math-audio-demo")) {
      VerifyMathAudioDemo(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--vga-sprite-animations")) {
      VerifyVGASpriteAnimations(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--sun-moon")) {
      VerifySunMoon(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--flood-spans")) {
      VerifyFloodSpans(test, cpus);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--primes")) {
      VerifyPrimes(test,cpus);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--range-demos")) {
      VerifyRangeDemos(test,cpus);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--multicore-demos")) {
      VerifyMulticoreDemos(test,cpus);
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
    if (mode.starts_with("--pci-interrupts")) {
      VerifyPCIInterrupts(test,cpus);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--interrupt-demo")) {
      VerifyInterruptDemo(test);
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
    if (mode.starts_with("--doldoc-sprite-menu")) {
      VerifyDolDocSpriteMenu(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--disk-demos")) {
      VerifyDiskDemos(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--file-templates")) {
      VerifyFileTemplates(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--language-templates")) {
      VerifyLanguageTemplates(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--debugger-demos")) {
      VerifySpyDemo(test);
      test.RunDebuggerSession(true);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--search-demos")) {
      VerifySearchDemos(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--game-collision") || mode.starts_with("--whap")) {
      VerifyPhysicsGame(test,mode.starts_with("--whap"));
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--halogen") || mode.starts_with("--the-dead")) {
      VerifyKeyboardGame(test,mode.starts_with("--halogen"));
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--strut") || mode.starts_with("--zing") ||
        mode.starts_with("--elephant-walk")) {
      VerifySpriteGame(test,mode);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--flap-bat")) {
      VerifyFlapBat(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--keep-away") || mode.starts_with("--titanium") ||
        mode.starts_with("--x-caliber")) {
      VerifyOriginalApp(test,mode);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--big-guns") || mode.starts_with("--tree-checkers")) {
      VerifyBoardGame(test,mode.starts_with("--big-guns"));
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--dun-gen") || mode.starts_with("--castle-frankenstein") ||
        mode.starts_with("--black-diamond")) {
      VerifyDungeonGame(test,mode);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--sup1-after-egypt")) {
      VerifyAfterEgypt(test,media);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--sup1-")) {
      VerifySupplementalGame(test,mode);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--game-template") || mode.starts_with("--circle-trace")) {
      VerifyGameLifecycle(test,mode.starts_with("--circle-trace"));
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--web-log-demos")) {
      VerifyWebLogDemos(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--bling")) {
      VerifyBling(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-theme")) {
      VerifySupplementalTheme(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--fill-tri")) {
      VerifyFillTri(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--float-branches")) {
      VerifyFloatBranches(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--adam-heap")) {
      VerifyAdamHeap(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--memory-report")) {
      VerifyMemoryReport(test, std::stoul(cpus));
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--training-native")) {
      VerifyTrainingNative(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--adam-math-native")) {
      VerifyAdamMathNative(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--ode-steps")) {
      VerifyODESteps(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--matrix-native")) {
      VerifyMatrixNative(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--curve-native")) {
      VerifyCurveNative(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--dc-native")) {
      VerifyDCNative(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--face-native")) {
      VerifyFaceNative(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--ink-native")) {
      VerifyInkNative(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--shape-native")) {
      VerifyShapeNative(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--bitmap-native")) {
      VerifyBitmapNative(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-hymn-interpolation")) {
      VerifyHymnInterpolation(test);
      vm.Quit();
      return 0;
    }
    if (auto probe = SpriteProbe(mode)) {
      probe(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--cells-native")) {
      VerifyCellsNative(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-awake")) {
      VerifySupplementalAwake(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-hymns")) {
      VerifySupplementalHymns(test,media);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--bmp-codecs")) {
      VerifyBMPCodecs(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--window-points")) {
      VerifyWindowPoints(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--bitmap-points")) {
      VerifyBitmapPoints(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--horizontal-lines")) {
      VerifyHorizontalLines(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--marker-membership")) {
      test.vm.ResetDeadline(180s);
      test.type("WinMax;AutoComplete(0);",false);
      test.key("ret");
      test.upload(fs::absolute("Linux/Fixtures/MarkerMembershipProbe.HC"),true,true,true);
      const auto fields=test.addresses("MMRESULT ",{48,200,8},4000);
      const auto results=ReadPhysical<6>(test.vm,fields[0]);
      const auto times=ReadPhysical<25>(test.vm,fields[1]);
      Check(fields[2]==fields[0]+40,"Invalid marker benchmark result extent");
      // Captured from the pinned stock TempleOS DVD using the same probe.
      constexpr std::array<uint64_t,6> expected{
          0x39e000,0x398000,0x39d000,0x3ae000,0x15e000,0xbbfb6c434404da81ULL};
      Check(results==expected,"Marker search or overlapping removal differs from TempleOS");
      for (unsigned mode=0;mode<5;mode++) {
        std::cout<<"marker "<<mode<<" result "<<std::hex<<results[mode]<<std::dec<<" us";
        for (unsigned sample=0;sample<5;sample++) {
          const auto time=times[mode*5+sample];
          Check(time>0 && time<10000000,"Invalid marker benchmark time");
          std::cout<<' '<<time;
        }
        std::cout<<'\n';
      }
      std::cout<<"marker alias "<<std::hex<<results[5]<<std::dec<<'\n';
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--bitmap-transform")) {
      VerifyBitmapTransform(test,mode=="--bitmap-transform-upload");
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--dictionary-marker")) {
      VerifyDictionaryMarker(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--autocomplete-reset")) {
      VerifyAutoCompleteReset(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--keyboard-lookup")) {
      VerifyKeyboardLookup(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--core-language-demos")) {
      VerifyCoreLanguageDemos(test);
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
    if (mode.starts_with("--word-defaults")) {
      VerifyWordDefaults(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-raw")) {
      VerifySupplementalRaw(test,media);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-binrep")) {
      if (!reference)
        VerifyHostModuleMedia(media,"Linux/Fixtures/BinRepPatchProbe.HC",
                              "BinRepPatchProbe.HC","Linux/Fixtures");
      VerifySupplementalBinRep(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-runtime")) {
      VerifySupplementalRuntime(test,media);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-bmp-view")) {
      VerifySupplementalBMPView(test,media);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-movie-bmp")) {
      VerifySupplementalMovieBMP(test,media);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-cyrillic-font")) {
      VerifySupplementalCyrillicFont(test,media);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-editing")) {
      VerifySupplementalEditing(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-reindent")) {
      VerifySupplementalReindent(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-processor-defines")) {
      VerifySupplementalProcessorDefines(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-point-records")) {
      VerifySupplementalPointRecords(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-sprite-conversion")) {
      VerifySupplementalSpriteConversion(test,media);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-key-help")) {
      VerifySupplementalKeyHelp(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-debug-adam")) {
      VerifySupplementalDebugAdam(test,media);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-hd-compile")) {
      VerifySupplementalHDCompile(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-synth")) {
      VerifySupplementalSynth(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--static-initializers")) {
      VerifyStaticInitializers(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--aot-module-order")) {
      VerifyAOTModuleOrder(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--aot-import-calls")) {
      VerifyAOTImportCalls(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--aot-import-data")) {
      VerifyAOTImportData(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--aot-import-power")) {
      VerifyAOTImportPower(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--aot-asm-import-expr")) {
      VerifyAOTAsmImportExpr(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--aot-typed-asm-import")) {
      VerifyAOTTypedAsmImport(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--aot-asm-label-distances")) {
      VerifyAOTAsmLabelDistances(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--asm-label-sums")) {
      VerifyAsmLabelSums(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--asm-label-chains")) {
      VerifyAsmLabelChains(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--asm-label-products")) {
      VerifyAsmLabelProducts(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--asm-label-layout")) {
      VerifyAsmLabelLayout(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--assignment-address")) {
      VerifyAssignmentAddress(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--register-arithmetic")) {
      VerifyRegisterArithmetic(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--pointer-right")) {
      VerifyPointerRight(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--float-equality")) {
      VerifyFloatEquality(test);
      vm.Quit();
      return 0;
    }
    if (mode == "--comm" || mode == "--comm-reference") {
      VerifyComm(test);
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
    if (mode.starts_with("--post-install")) {
      VerifyPostInstall(test);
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
      test.wait_text("Adam startup 42 1");
      if (hard_drive) {
        test.cmd(R"("Adam Tmp %d\n",DrvIsWritable && IsDir("/Tmp");)");
        test.wait_text("Adam Tmp 1");
      }
      // TermBttnNew gets these bounds from the sprite in WallPaper.HC.
      test.cmd(
          "CCtrl *term_ctrl=CtrlFindUnique(sys_winmgr_task,CTRLT_GENERIC);");
      test.cmd(R"("Term %d %d %d %d\n",term_ctrl->left,term_ctrl->top,)"
               "term_ctrl->right,term_ctrl->bottom;");
      const auto cells = test.wait_text("Term 599 455 639 479");
      std::ofstream(dir/"original-startup.txt") << test.visible(cells);
      test.snapshot("original-startup");
      vm.Quit();
      std::cout << "Original Adam startup reached Home and evaluated 40+2 to 42\n";
      return 0;
    }
    if (mode.starts_with("--digital-logic") || mode.starts_with("--raindrops") ||
        mode.starts_with("--mass-spring") || mode.starts_with("--gr-models") ||
        mode.starts_with("--span") ||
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
      else if (mode.starts_with("--span"))
        VerifySpan(test);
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
    if (distro_boot || mode == "--distro-boot-reference")
      VerifyDistroStorage(test);
    if (!reference && (mode=="--distro-boot" || mode=="--distro-hd-boot")) {
      VerifySupplementalGuest(test);
      VerifyNativeBuildTools(test,media);
    }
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
