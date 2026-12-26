#pragma once

#include "CatalogFrames.hpp"

static int TestCatalogMedia(const char *qemu,const fs::path &image,const fs::path &dir)
try {
  fs::create_directories(dir);
  CMonitor vm(qemu,image,dir,"pc","512",false);
  vm.Connect();
  vm.ResetDeadline(90s);
  vm.Boot(dir/"serial.log");
  CatalogSample(dir,dir,"Demo/Graphics/WallPaperCtrl",[&](uint64_t address,size_t bytes) {
    Check(address && address<=0x20000000-bytes,"Invalid saved catalog frame address");
    const auto file=dir/(std::to_string(address)+".bin");
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+std::to_string(address)+
               R"(,"size":)"+std::to_string(bytes)+R"(,"filename":")"+file.string()+R"("}})");
    return FileRead(file);
  });
  vm.Quit();
  return 0;
} catch (const std::exception &e) {
  std::cerr<<e.what()<<"\nEvidence: "<<dir<<'\n';
  return 1;
}

// Run a single catalog entry in a fresh VM. Some of these programs end
// after drawing once. Never attribute subsequent terminal updates to them.
static void ObserveCatalog(CCharacterGraphicsTest &test, std::string source)
{
  CatalogSource(source);
  const auto seconds=CatalogSeconds();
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
  const bool controls=CatalogMouse(file);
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
  CatalogInput(file,key,click,[&](const std::string &s){test.wait_text(s);},
               [&](const char *s){test.type(s);});
  std::this_thread::sleep_for(350ms);
  if (CatalogWaitForDraw(file)) {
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
    CatalogCheckScreen(screen);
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
  const auto changed=CatalogDelta(first,last);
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
