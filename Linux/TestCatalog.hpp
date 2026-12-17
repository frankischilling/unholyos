#pragma once

#include <charconv>

// A long document can scroll its include command off the top. Only the
// terminal body has an idle prompt. The title and status can contain paths.
static bool CatalogPrompt(std::string_view screen)
{
  constexpr std::string_view prompt="T:/Home>";
  constexpr size_t stride=81;
  if (screen.size()<3*stride)
    return false;
  const auto pos=screen.rfind(prompt,screen.size()-stride-1);
  return pos!=screen.npos && pos>=2*stride && pos%stride==1 &&
         screen.find_first_not_of(' ',pos+prompt.size())==screen.find('\n',pos);
}

// Run a single catalog entry in a fresh VM. Some of these programs end
// after drawing once. Never attribute subsequent terminal updates to them.
static void ObserveCatalog(CCharacterGraphicsTest &test, std::string source)
{
  Check(std::regex_match(source,std::regex(
      R"((Demo/(Games/(Stadium/)?|Graphics/|Lectures/)|Apps/[A-Za-z-]+/)[A-Za-z0-9-]+\.HC)")) &&
      fs::is_regular_file(source),"Invalid catalog source");
  unsigned seconds=3;
  if (const auto *setting=std::getenv("CATALOG_SECONDS")) {
    const std::string_view value(setting);
    const auto end=setting+value.size();
    const auto result=std::from_chars(setting,end,seconds);
    Check(result.ec==std::errc{} && result.ptr==end && seconds,
          "CATALOG_SECONDS must be a positive whole number");
  }
  test.vm.ResetDeadline(90s+std::chrono::seconds(seconds));
  std::ofstream sample(test.dir/"sample.tsv");
  Check(bool(sample),"Cannot create the catalog record");
  auto enter=[&](const std::string &line) {
    TypeGuestText(test.vm,line,true);
    test.wait_text(line,90);
    test.key("ret");
  };
  enter("WinMax;AutoComplete(0);");
  enter("DocClear(,1);");
  enter(R"("CAT %X %X %X\n",Fs,&winmgr.updates,&sys_focus_task;)");
  auto [owner,updates,focus]=test.addresses("CAT ",{sizeof(CTask),8,8});
  auto read=[&](uint64_t address){return ReadPhysical<1>(test.vm,address)[0];};
  const auto draw=owner+offsetof(CTask,draw_it);
  const auto settings=owner+offsetof(CTask,next_settings);
  const auto popup=owner+offsetof(CTask,popup_task);
  const auto old_draw=read(draw),old_settings=read(settings);
  const auto file=source.substr(0,source.size()-3);
  const bool controls=file=="Apps/X-Caliber/Run" || file=="Apps/GrModels/Run" ||
                      file=="Apps/ToTheFront/Run";
  std::array<uint64_t,3> mouse{};
  if (controls) {
    enter(R"("PTR %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
    mouse=test.addresses("PTR ",{16,1,1});
  }
  auto click=[&](const char *label) {
    const auto screen=test.visible(test.wait_text(label));
    test.click_cell(screen.find(label),mouse);
  };
  enter("Seed(12345);DocClear(,1);");
  // These two programs attach to the desktop for the life of the session.
  // A terminal include prints a warning and returns without drawing.
  const bool fish=file=="Demo/Graphics/WallPaperFish";
  const bool slider=file=="Demo/Graphics/WallPaperCtrl";
  uint64_t link=0,installed_hook=0,critter=0;
  if (fish) {
    const auto wallpaper=InstallWallPaperFish(test);
    link=wallpaper.callback;
    installed_hook=read(link);
    critter=wallpaper.critter;
  } else if (slider) {
    const auto control=InstallWallPaperCtrl(test);
    link=control.link;
    installed_hook=control.control;
  } else
    enter("#include \"::/"+file+"\";");
  std::this_thread::sleep_for(650ms);

  auto key=[&](const char *name) {
    test.key(name);
    std::this_thread::sleep_for(300ms);
  };
  if (file=="Apps/ToTheFront/Run") {
    test.wait_text("GameSeed(0x");
    test.type("12345");
    key("ret");
    for (int player=1;player<=2;player++) {
      test.wait_text("Player "+std::to_string(player)+" Type");
      click("Human");
    }
    test.wait_text("to move or fire units.");
    click("OKAY");
  } else if (file=="Apps/GrModels/Run") {
    test.wait_text("Make a CSprite model");
    click("Ball");
    test.wait_text("Longitude Faces");
    key("esc");
    test.wait_text("Single-Sided");
    click("BLUE");
    test.wait_text("Vertices:");
  } else if (file=="Apps/X-Caliber/Run") {
    test.wait_text("Face away from Sun in solar storm.");
    click("OKAY");
  }
  if (file=="Demo/Games/TreeCheckers" || file=="Demo/Games/RocketScience")
    key("spc");
  if (file=="Demo/Graphics/LightTable")
    key("ret");
  if (!controls) {
    // Large games can still be compiling when the first frame appears.
    // Require a visible button before acknowledging an instruction page.
    const int pages=file=="Demo/Games/Wenceslas" ? 3 : file=="Demo/Games/BigGuns" ? 2 :
        (file=="Demo/Games/BattleLines" || file=="Demo/Games/FlapBat" ||
         file=="Demo/Games/FlatTops" || file=="Demo/Games/MassSpring" ||
         file=="Demo/Games/RawHide" || file=="Demo/Games/TreeCheckers" ||
         file=="Demo/Games/ZoneOut" || file=="Apps/KeepAway/Run" ||
         file=="Apps/Span/Run" || file=="Demo/Graphics/PoleZeros" ||
         file=="Demo/Graphics/PredatorPrey");
    for (int i=0;i<pages;i++) {
      test.wait_text("OKAY");
      key("spc");
    }
  }
  if (file=="Apps/Titanium/Run" || file=="Apps/Strut/Run" ||
      file=="Demo/Games/Digits" || file=="Demo/Games/Rocket" ||
      file=="Demo/Games/RocketScience")
    key("spc");
  std::this_thread::sleep_for(350ms);
  if (file=="Apps/X-Caliber/Run" || file=="Apps/ToTheFront/Run" ||
      file=="Demo/Games/Talons") {
    // Talons installs DrawIt only after PreInit and Init. The first
    // completed frame can still belong to the initialization screen.
    test.wait([&](const auto &){return !read(popup) && read(draw)!=old_draw;},
              "Game did not install its drawing callback");
    const auto installed=read(updates);
    test.wait([&](const auto &){return read(updates)-installed>=2;},
              "Game did not finish drawing its first frame");
  }

  auto state=[&](const char *name) {
    const auto screen=test.visible(test.capture());
    test.snapshot(name);
    Check(screen.find("Exception in WinMgr")==screen.npos &&
          screen.find("Compiler Error")==screen.npos &&
          screen.find("ERR:")==screen.npos && screen.find("Unhandled Exception")==screen.npos &&
          screen.find("File not found")==screen.npos,"Guest reported an error");
    if (read(popup) || read(focus)!=owner)
      return std::string("popup");
    if (link) {
      Check(installed_hook && read(link)==installed_hook,"Desktop callback was removed");
      return std::string(fish ? "wallpaper" : "control");
    }
    if (read(draw)!=old_draw)
      return std::string("draw");
    if (read(settings)!=old_settings)
      return std::string("settings");
    if (CatalogPrompt(screen))
      return std::string("returned");
    return std::string("screen");
  };
  const auto initial=state("first");
  const auto old_x=fish ? read(critter) : 0;
  const auto start=Clock::now();
  const auto count=read(updates);
  std::this_thread::sleep_for(std::chrono::seconds(seconds));
  const auto end=read(updates);
  const auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();
  const auto final=state("last");
  if (fish)
    Check(read(critter)!=old_x,"Wallpaper animation stopped");
  const auto first=ReadVGA(test.dir/"first.ppm");
  const auto last=ReadVGA(test.dir/"last.ppm");
  // Ignore the clock and the terminal border.
  size_t changed=0;
  for (size_t y=16;y<464;y++)
    for (size_t x=16;x<624;x++) {
      const auto p=(640*y+x)*3;
      changed+=first[p]!=last[p] || first[p+1]!=last[p+1] || first[p+2]!=last[p+2];
    }
  const auto status=initial==final ? final : initial+"-"+final;
  if (fish)
    Check(changed,"No wallpaper motion visible in the catalog captures");
  Check(end>count,"Window updates stopped");
  std::cout<<"Catalog "<<source<<" "<<status<<" "<<changed<<" changed pixels"
           <<" "<<end-count<<" window updates in "<<elapsed<<" s, "
           <<(end-count)/elapsed<<" updates/s\n";
  Check(initial!="popup" && final!="popup","Catalog entry still has a popup or lost focus");
  sample<<source<<'\t'<<status<<'\t'<<changed<<'\t'<<end-count<<'\t'<<elapsed<<'\n';
  sample.close();
  Check(bool(sample),"Could not write the catalog record");
}
