#pragma once

static void VerifyKeyboardGame(CCharacterGraphicsTest &test,bool halogen)
{
  test.vm.ResetDeadline(120s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);Seed(12345);");
  test.cmd(R"("KEYGAME %X %X %X\n",Fs,&winmgr.updates,&Fs->draw_it;)");
  const auto [task,updates,draw]=test.addresses("KEYGAME ");
  const auto read=[&](uint64_t addr) { return ReadPhysical<1>(test.vm,addr)[0]; };
  const auto settings=task+offsetof(CTask,next_settings);
  const auto menu=task+offsetof(CTask,cur_menu);
  const auto song=task+offsetof(CTask,song_task);
  const auto old_draw=read(draw),old_settings=read(settings),
             old_menu=read(menu),old_song=read(song);
  const std::string path=halogen ? "::/Demo/Games/Halogen.HC" :
                                   "::/Demo/Games/TheDead.HC";
  test.cmd("ExeFile(\""+path+(test.reference ? ".Z" : "")+"\");");
  test.wait([&](const auto &) {
    return read(draw)!=old_draw && read(settings)!=old_settings &&
           read(menu)!=old_menu && (halogen || read(song)!=old_song);
  },"Original keyboard game did not start",400);
  const auto first=read(updates);
  if (halogen) {
    test.key("up",800ms);
    test.key("right",200ms);
  } else {
    test.key("up",200ms);
    test.key("spc",300ms);
  }
  test.wait([&](const auto &) { return read(updates)>first+3; },
            "Original keyboard game did not update its window",400);
  test.snapshot(halogen ? "halogen" : "the-dead");
  test.key("esc");
  test.wait([&](const auto &cells) {
    return read(draw)==old_draw && read(settings)==old_settings &&
           read(menu)==old_menu && read(song)==old_song &&
           test.visible(cells).find("T:/Home>")!=std::string::npos;
  },"Original keyboard game did not restore the terminal",400);
  if (halogen)
    test.cmd(R"("Game state %d %d %d\n",speed>0,car_x>0,road_ptr>0;)");
  else
    test.cmd(R"("Game state %d %d %d\n",y<GR_HEIGHT/2,bullets_in>0,dead_in>0;)");
  test.wait_text("Game state 1 1 1");
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout<<(halogen ? "Halogen accelerated and steered" :
                       "TheDead moved, fired and spawned an enemy")
           <<" and restored the original task state\n";
}
