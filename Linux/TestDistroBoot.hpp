#pragma once
#include "TestDesktopBoot.hpp"

#include "../Adam/Gr/GrGlbls.UHPP"
#include "TestRainDrops.hpp"
#include "TestStackGrowth.hpp"
#include "TestMassSpring.hpp"
#include "TestSpan.hpp"
#include "TestPhysicsGames.hpp"
#include "TestKeyboardGames.hpp"
#include "TestSupplemental.hpp"
#include "TestSupplementalRaw.hpp"
#include "TestSupplementalBoot.hpp"
#include "TestSupplementalBinRep.hpp"
#include "TestSupplementalWords.hpp"
#include "TestCompilerHeaders.hpp"
#include "TestTourPrograms.hpp"
#include "TestSupplementalRuntime.hpp"
#include "TestSupplementalDebugAdam.hpp"
#include "TestStartOS.hpp"
#include "TestSupplementalBMPView.hpp"
#include "TestSpriteGames.hpp"
#include "TestBoardGames.hpp"
#include "TestOriginalApps.hpp"
#include "TestNeoFetch.hpp"
#include "TestElijah.hpp"
#include "TestDungeonGames.hpp"
#include "TestSupplementalGames.hpp"
#include "TestGameLifecycle.hpp"
#include "TestVoidArgs.hpp"
#include "TestToTheFront.hpp"
#include "TestDistroMaps.hpp"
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
#include "TestOSTestSuite.hpp"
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
#include "TestHomeSnippets.hpp"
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
#include "TestHeapLog.hpp"
#include "TestDirectoryReports.hpp"
#include "TestMouseState.hpp"
#include "TestWindowOverlays.hpp"
#include "TestWindowPump.hpp"
#include "TestWindowStartup.hpp"
#include "TestTaskCleanup.hpp"
#include "TestDistroModes.hpp"
#include "TestDocList.hpp"
#include "TestDolDocHelp.hpp"
#include "TestDocSearchLinks.hpp"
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
  // TempleOS waits out all three deadlines before the final READ(12).
  test.vm.ResetDeadline(90s);
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd(std::string(R"(CFile *dvd_file=FOpen("::/Adam/AutoComplete/)") +
           name + R"(","r");)");
  test.cmd("U8 *dvd_data=CAlloc(" + std::to_string(DVD_BLK_SIZE) + ");");
  test.cmd("I64 dvd_ok=dvd_file && FBlkRead(dvd_file,dvd_data," +
           std::to_string(fault_block - first) + "," + std::to_string(blocks) + ");");
  test.cmd(R"("DVDREAD %X %X %X\n",dvd_data,&dvd_ok,dvd_file;)");
  const auto fields = test.addresses("DVDREAD ", {DVD_BLK_SIZE, 8, sizeof(CFile)},2000);
  const auto stats = test.vm.Command(R"({"execute":"query-blockstats"})");
  Check(std::regex_search(stats, std::regex(
            R"("failed_rd_operations"\s*:\s*3\b)")),
        "QEMU did not report three failed optical reads");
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
  std::cout << "Recovered three ATAPI read errors and verified the DVD sector\n";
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

#include "TestDistroStartup.hpp"
#include "TestAccountHome.hpp"
#include "TestDistroStorage.hpp"
#include "TestCatalog.hpp"

static int TestDistroBoot(const char *qemu, const fs::path &media,
                          const fs::path &dir, bool hard_drive, bool reference,
                          std::string_view mode, const char *cpus="1",
                          const char *catalog=nullptr,bool first_boot=true)
{
  try {
    const int chapter=TourChapter(mode);
    const bool programs=mode=="--tour-programs" || mode=="--tour-macros";
    if (programs || mode=="--tour-source" || (chapter && !reference))
      VerifyTourFiles(media);
    if (programs) {
      VerifyHostModuleMedia(media,"Demo/Games/CastleFrankenstein.HC",
                            "CastleFrankenstein.HC","Demo/Games");
    }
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
    const auto verify_game=[&](std::string_view app) {
      const auto directory="Apps/"+std::string(app);
      for (auto name:{"Run.HC","Load.HC"})
        VerifyHostModuleMedia(media,fs::path(directory)/name,name,directory.c_str());
      const auto name=std::string(app)+".HC";
      VerifyHostModuleMedia(media,fs::path(directory)/name,name.c_str(),directory.c_str());
      if (app=="X-Caliber")
        VerifyHostModuleMedia(media,fs::path(directory)/"XCCtrls.HC","XCCtrls.HC",directory.c_str());
    };
    if (mode=="--keep-away" || mode=="--titanium" || mode=="--x-caliber")
      verify_game(mode=="--keep-away" ? "KeepAway" : mode=="--titanium" ? "Titanium" : "X-Caliber");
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
    if (mode == "--strut" || mode == "--ostest-apps")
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
    if (mode == "--to-the-front" || mode == "--ostest-apps") {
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
    if (!reference && !hard_drive && mode.starts_with("--ostest-")) {
      VerifyHostModuleMedia(media,"Misc/OSTestSuite.HC","OSTestSuite.HC","Misc");
      if (mode=="--ostest-apps") {
        const auto disc=FileRead(media);
        const auto root=ReadLE(disc,88*BLK_SIZE+24,8);
        const auto apps=FindRedSeaEntry(disc,root,"Apps");
        const auto entry=FindRedSeaEntry(disc,ReadLE(disc,apps+40,8),"Psalmody");
        const auto dir=ReadLE(disc,entry+40,8);
        const auto examples=ReadLE(disc,FindRedSeaEntry(disc,dir,"Examples")+40,8);
        for (const auto *name:{"childish.HC.Z","night.HC.Z","prosper.HC.Z"})
          DistroArchiveRead(disc,examples,name,FileRead(fs::path("Apps/Psalmody/Examples")/name));
        // The DVD originals include inline sprites that differ from the Git sources.
        for (const auto *name:{"JukeBox.HC.Z","Psalmody.HC.Z","PsalmodyDraw.HC.Z",
                               "PsalmodyFile.HC.Z","PsalmodyMain.HC.Z"})
          DistroArchiveRead(disc,dir,name,FileRead(fs::path("Apps/Psalmody")/name));
        for (const auto *name:{"Run.HC","Load.HC","JukePuppet.HC","PsalmodyCtrls.HC"})
          if (DistroArchiveRead(disc,dir,std::string(name)+".Z")!=
              FileRead(fs::path("Apps/Psalmody")/name))
            throw std::runtime_error(std::string("Psalmody source differs on DVD: ")+name);
      } else if (!mode.starts_with("--ostest-build")) {
        for (const auto *name:{"BlackDiamond.HC","Talons.HC","FlatTops.HC",
                               "DunGen.HC","CastleFrankenstein.HC","ZoneOut.HC",
                               "Varoom.HC","Rocket.HC","RocketScience.HC","BattleLines.HC",
                               "BomberGolf.HC","RawHide.HC","Squirt.HC","Wenceslas.HC",
                               "TheDead.HC","TreeCheckers.HC"})
          VerifyHostModuleMedia(media,fs::path("Demo/Games")/name,name,"Demo/Games");
        verify_game("KeepAway");
        verify_game("X-Caliber");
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
    if (mode == "--account-home") {
      VerifyHostModuleMedia(media,"Linux/Fixtures/AccountHomeProbe.HC","AccountHomeProbe.HC");
      VerifyHostModuleMedia(media,"Linux/Fixtures/AccountTools.HC","AccountTools.HC");
    }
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
    if (mode == "--core-language-demos")
      VerifyHostModuleMedia(media,"Demo/CompileDemo.HC","CompileDemo.HC","Demo");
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
      for (const auto *name:{"FileExtensionProbe.HC","FileMaskHeapProbe.HC","FileMaskRetryProbe.HC"})
        VerifyHostModuleMedia(media,fs::path("Linux/Fixtures")/name,name,"Linux/Fixtures");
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
    if (mode == "--word-defaults") {
      VerifyHostModuleMedia(media,"Linux/Fixtures/WordDefaultProbe.HC",
                            "WordDefaultProbe.HC","Linux/Fixtures");
      VerifyHostModuleMedia(media,"Linux/Fixtures/IntrinsicDefaults.HC",
                            "IntrinsicDefaults.HC","Linux/Fixtures");
    }
    if (mode == "--float-equality")
      VerifyHostModuleMedia(media,"Linux/Fixtures/FloatEqualityProbe.HC",
                            "FloatEqualityProbe.HC","Linux/Fixtures");
    if (mode == "--flood-spans")
      VerifyHostModuleMedia(media,"Linux/Fixtures/FloodSpanBench.HC",
                            "FloodSpanBench.HC","Linux/Fixtures");
    if (mode == "--dictionary-marker") {
      VerifyHostModuleMedia(media,"Demo/SuggestSpelling.HC","SuggestSpelling.HC","Demo");
      for (auto name:{"DictionaryMarkerProbe.HC","ACReloadProbe.HC","EdPages.HC","ACWordFrames.HC","ACLargeScan.HC"})
        VerifyHostModuleMedia(media,fs::path("Linux/Fixtures")/name,name,"Linux/Fixtures");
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
    if (mode=="--span" || mode=="--ostest-apps")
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
      disc = FileRead(media);
      first = DictionaryExtent(disc, dictionary);
      fault_block = (first + 4096 + 3) & ~uint64_t(3);
      optical_fault=dir/"optical-error.conf";
      WriteQemuDiskFault(optical_fault,"read_aio",fault_block,true,nullptr,3);
    }
    const bool supplemental_install=mode=="--supplemental-install";
    const bool supplemental_raw=mode.starts_with("--supplemental-raw");
    const auto *accel=catalog?"kvm":std::getenv("FRAME_ACCEL");
    const char *machine=FrameMachine(accel);
    const bool suite_disk=mode=="--ostest-disk";
    const bool debugcon=
                reference || mode=="--keyboard-lookup" || mode=="--dirty-vga" ||
                    mode=="--dc-callback-identity" || DolDocHelpMode(mode) || DolDocMediaMode(mode) ||
                    mode=="--distro-hd-boot" || mode=="--distro-hd-startup" || mode=="--supplemental-boot" ||
                    mode=="--text-foreground" || mode=="--tour-programs" ||
                    mode=="--tour-source" || chapter==8 || mode=="--supplemental-words" ||
                    (mode=="--horizontal-lines" && (std::getenv("COVERED_SPAN_BENCH") ||
                                                     std::getenv("THIN_LINE3_BENCH") ||
                                                     std::getenv("THIN_PLOT_BENCH"))) ||
                    (mode=="--screen-compose" && std::getenv("GLYPH_BENCH")) ||
                    (mode=="--rotate-tank" && (std::getenv("TANK_FRAME_BENCH") ||
                                               std::getenv("TANK_FRAME_PROFILE"))) ||
                    mode=="--marker-membership" || mode=="--bitmap-points" ||
                    mode=="--bmp-codecs" ||
                    mode=="--assignment-address" ||
                    mode=="--register-arithmetic" ||
                    mode=="--help-symbols" || mode=="--debugger-demos" ||
                    mode=="--compiler-headers" || mode=="--life-aot" ||
                    mode=="--sprite-outline" || mode=="--void-args" ||
                    mode=="--word-defaults" || mode.starts_with("--ostest-") ||
                    mode=="--float-branches" ||
                    mode=="--adam-math-native" ||
                    mode=="--training-native" ||
                    mode=="--memory-report" ||
                    mode=="--heap-log-native" ||
                    mode=="--directory-reports" ||
                    mode=="--mouse-state" ||
                    mode=="--window-overlays" ||
                    mode=="--window-pump" ||
                    mode=="--window-startup" ||
                    mode=="--doc-display" ||
                    mode=="--task-cleanup" ||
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
                    mode=="--supplemental-point-records" ||
                    mode=="--supplemental-hd-compile" ||
                    mode=="--supplemental-synth" ||
                    mode=="--adam-heap" ||
                    mode.starts_with("--supplemental-hymns") ||
                    mode=="--supplemental-awake" ||
                    mode=="--supplemental-hymn-interpolation" ||
                    mode=="--window-points" ||
                    mode=="--bitmap-transform-upload";
    const bool plain_dvd=!reference && !catalog && !hard_drive && !suite_disk &&
                         !supplemental_install && !supplemental_raw &&
                         optical_fault.empty() && !CommMode(mode) && std::string_view(cpus)=="1";
    CDesktopBoot start(media,mode,machine,debugcon,plain_dvd);
    CMonitor vm(qemu, hard_drive ? fs::path{} : media, dir, {machine,start.resume},
                suite_disk?"1024":"512", false,
                hard_drive ? media : (supplemental_install || supplemental_raw) ? dir/"owned.img" : fs::path{},
                supplemental_install, debugcon, false, {}, cpus, optical_fault, CommMode(mode));
    const bool distro_boot=mode=="--distro-boot" || mode=="--distro-hd-boot" || mode=="--distro-hd-startup";
    // The full distribution loads Adam and its dictionary before the prompt.
    // Keep that startup budget independent of the test's interaction budget.
    if (mode=="--original-startup" || mode=="--original-startup-hd")
      vm.ResetDeadline(180s);
    else if (supplemental_raw || mode.starts_with("--supplemental-rezip") ||
             mode.starts_with("--supplemental-memory") || catalog)
      vm.ResetDeadline(120s);
    else if (!reference || mode.starts_with("--sup1-") || supplemental_install ||
             mode.starts_with("--sprite-raw") || mode.starts_with("--mouse-demo") ||
             distro_boot ||
             mode.starts_with("--adam-help") || mode.starts_with("--doldoc-help") ||
             mode.starts_with("--range-demos") || mode=="--mass-spring" ||
             mode=="--predator-prey" || mode=="--flood-spans" ||
             mode=="--game-template")
      vm.ResetDeadline(90s);
    vm.Connect(accel);
    if (hard_drive)
      ChooseHDBoot(vm, dir);
    if (mode=="--invalid-startup-global")
      return TestInvalidStartupGlobal(vm,dir/"serial.log");
    const auto boot = reference ? "" : start.Boot(vm,dir/"serial.log");
    CCharacterGraphicsTest test{
        .vm = vm, .dir = dir, .boot = boot,
        .reference = reference, .tic = false, .breaks = false,
        .screen_capture = false, .spline = false, .flood_fill = false,
        .blot = false, .sprite_flood = false, .music_demo = false,
        .text_probes = {}, .module_files = {}, .memory_limit = suite_disk?0x40000000U:0x20000000U,
        .startup_output = {}, .stock = CStockStartup::None,
        .desktop = CDesktopTest::None};
    if (mode=="--distro-tour" || mode=="--distro-hd-tour") {
      WaitDistroDesktop(test,hard_drive ? "D:/Home>" : "T:/Home>");
      test.RunTourBasics(hard_drive);
      test.cmd(R"("After tour %d DONE\n",6*7;)");
      test.wait_text("After tour 42 DONE");
      test.snapshot("tour-return");
      vm.Quit();
      return 0;
    }
    DistroStartup(test,media,mode,hard_drive,distro_boot);
    if (catalog) {
      ObserveCatalog(test,catalog);
      vm.Quit();
      return 0;
    }
    if (!reference)
      vm.ResetDeadline(distro_boot ? 90s : 30s);
    if (mode=="--neofetch" || mode=="--neofetch-reference") {
      VerifyNeoFetch(test);
      vm.Quit();
      return 0;
    }
    if (mode=="--elijah" || mode=="--elijah-hd") {
      VerifyElijah(test);
      vm.Quit();
      return 0;
    }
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
      // This private IDE disk can accept a whole CopySingle buffer per request.
      // The installer wizard still copies both partitions at the default limit.
      test.enter_setup("CBlkDev *target=Let2Drv('C')->bd;I64 orig=target->max_writes;");
      test.cmd(R"(target->max_writes=128;I64 copied=CopyTree("::/","C:/");)"
               R"(target->max_writes=orig;"SUPPLEMENTAL INSTALL %d DONE\n",)"
               R"(copied>0 && orig==1 && target->max_writes==1;)");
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
    if (DolDocMediaMode(mode) || DolDocHelpMode(mode)) {
      if (DolDocMediaMode(mode) || mode=="--doldoc-help")
        VerifyDocSearchLinks(test,media,mode);
      if (DolDocHelpMode(mode))
        VerifyDolDocHelp(test,hard_drive,mode);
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
    if (mode.starts_with("--task-cleanup")) {
      VerifyTaskCleanup(test,std::stoul(cpus));
      vm.Quit();
      return 0;
    }
    if (mode=="--multicore-load") {
      VerifyMulticoreLoad(test);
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
      test.upload(fs::absolute("Linux/Fixtures/DebugInputProbe.HC"),true,true,true);
      test.wait_text("Debug input 3F DONE");
      std::cout<<"Debug input 3F DONE\n";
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
    if (mode=="--home-snippets") {
      VerifyHomeSnippets(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--bling")) {
      VerifyBling(test,mode.ends_with("-include"));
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
    if (mode.starts_with("--window-startup")) {
      VerifyWindowStartup(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--window-pump")) {
      VerifyWindowPump(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--window-overlays")) {
      VerifyWindowOverlays(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--mouse-state")) {
      VerifyMouseState(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--directory-reports")) {
      VerifyDirectoryReports(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--heap-log-native")) {
      VerifyHeapLog(test);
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
      test.prepare_graphics_upload();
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
    if (mode.starts_with("--supplemental-boot"))
      return VerifySupplementalBoot(test,qemu);
    if (mode.starts_with("--supplemental-memory")) {
      VerifySupplementalMemory(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-rezip")) {
      VerifySupplementalRezip(test);
      vm.Quit();
      return 0;
    }
    if (chapter) {
      test.RunTourChapter(chapter);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--tour-source")) {
      test.RunTourSource();
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--tour-programs") || mode.starts_with("--tour-macros")) {
      test.RunTourPrograms(mode.starts_with("--tour-macros"));
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--compiler-headers")) {
      VerifyCompilerHeaders(test);
      vm.Quit();
      return 0;
    }
    if (mode.starts_with("--supplemental-words")) {
      VerifySupplementalWords(test);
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
      VerifySupplementalHDCompile(test,media);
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
    // These compiler checks wait for the command echo before tapping Enter.
    test.compiler_commands=!reference && (mode.starts_with("--aot-") ||
                                          mode.starts_with("--asm-label-"));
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
    if (mode.starts_with("--help-symbols")) {
      test.vm.ResetDeadline(120s);
      test.enter_setup("WinMax;AutoComplete(0);");
      test.upload(fs::absolute("Linux/Fixtures/HelpSymbolsProbe.HC"),false,false,true);
      test.enter_setup("DocClear(,1);");
      test.cmd("ExePutS(cgprobe);Free(cgprobe);");
      test.wait_text("Help symbols 1FF DONE");
      test.upload(fs::absolute("Linux/Fixtures/HelpCommentProbe.HC"),false,false,true);
      test.enter_setup("DocClear(,1);");
      test.cmd("ExePutS(cgprobe);Free(cgprobe);");
      test.wait_text("Help comments FF DONE");
      std::cout<<"Help comments FF DONE\n";
      std::cout<<"Help symbols and source comments matched\n";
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
    if (CommMode(mode)) {
      if (mode.starts_with("--comm-example")) VerifyCommExample(test);
      else VerifyComm(test);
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
      VerifyStackGrowDemo(test,reference);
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
      vm.ResetDeadline(120s);
      test.wait_text("AutoComplete is in StandBy");
      test.cmd(R"("Adam startup %d %d\n",40+2,Bt(&sys_run_level,RLf_HOME);)");
      test.wait_text("Adam startup 42 1");
      if (hard_drive) {
        test.cmd(R"("Adam Tmp %d\n",DrvIsWritable && IsDir("/Tmp");)");
        test.wait_text("Adam Tmp 1");
      }
      test.cmd(R"(CHashFun *opt=HashFind("Option",Fs->hash_table,HTT_FUN);)");
      test.cmd(R"("Option %d %d %d\n",opt->arg_cnt,Bt(&opt->flags,Cf_EXTERN),)"
               R"(Bt(&opt->flags,Ff__EXTERN);)");
      test.wait_text("Option 2 0 0");
      test.cmd(R"(CHashGlblVar *gg=HashFind("gr",Fs->hash_table,HTT_GLBL_VAR);)");
      test.cmd(R"(CHashGlblVar *dd=HashFind("doldoc",Fs->hash_table,HTT_GLBL_VAR);)");
      test.cmd(R"("Adam globals %d %d %d %d %d\n",gg->data_addr==&gr,dd->data_addr==&doldoc,)"
               R"(gg->size,dd->size,!gg->flags&&!dd->flags&&!gg->import_name&&!dd->import_name;)");
      test.wait_text("Adam globals 1 1 10507 588 1");
      if (!reference) {
        test.cmd(R"("Shared %d %d\n",&gr==)"+std::to_string(ReadBootExport(vm,"gr"))+
                 ",&doldoc=="+std::to_string(ReadBootExport(vm,"doldoc"))+";");
        test.wait_text("Shared 1 1");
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
    if (!reference && distro_boot) {
      VerifySupplementalGuest(test);
      VerifyNativeBuildTools(test,media);
      if (mode=="--distro-boot")
        VerifyInstalledConfig(test);
    }
    if (distro_boot && hard_drive)
      VerifyRegistryLinks(test);
    if (mode=="--distro-hd-boot")
      VerifyDolDocHelp(test,true,mode);
    vm.Quit();
    std::cout << (reference ? "TempleOS" : "UnholyOS") << " distribution "
              << (hard_drive ? "hard drive" : "DVD")
              << " boot opened AutoComplete and reached the HolyC prompt (42)\n";
    return 0;
  } catch (const CStrutExit &) {
    std::cerr<<"Evidence: "<<dir<<'\n';
    const auto *ci=std::getenv("CI_SHARD");
    if (!first_boot || mode!="--ostest-apps" || !ci || std::string_view(ci)!="1")
      return 1;
    std::cerr<<"Repeating all five applications on a fresh DVD boot\n";
    return TestDistroBoot(qemu,media,dir/"repeat",hard_drive,reference,mode,cpus,catalog,false);
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
