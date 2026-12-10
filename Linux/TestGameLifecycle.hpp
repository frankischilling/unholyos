#pragma once

#include <cmath>

static void VerifyGameLifecycle(CCharacterGraphicsTest &test,bool circle)
{
  test.vm.ResetDeadline(150s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  if (circle) {
    test.cmd("CBlkDev *ctbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.cmd("ctbd->max_blk=511;BlkDevAdd(ctbd,,FALSE,TRUE);");
    test.cmd("CDoc *ctsaved=sys_registry_doc;");
    test.cmd(R"(sys_registry_doc=DocNew("B:/CircleRegistry.HC.Z");)");
    test.cmd(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  }
  const auto mouse=circle ? test.addresses("MOUSE ",{16,1,1}) :
                           decltype(test.addresses("MOUSE ",{16,1,1})){};
  test.cmd(R"("GAME %X %X %X\n",Fs,&winmgr.updates,&Fs->draw_it;)");
  const auto [task,updates,draw]=test.addresses("GAME ");
  const auto read=[&](uint64_t addr) { return ReadPhysical<1>(test.vm,addr)[0]; };
  const auto song=task+offsetof(CTask,song_task);
  const auto animate=task+offsetof(CTask,animate_task);
  const auto menu=task+offsetof(CTask,cur_menu);
  const auto settings=task+offsetof(CTask,next_settings);
  const auto old_song=read(song),old_animate=read(animate),old_menu=read(menu),
             old_draw=read(draw),old_settings=read(settings);
  const std::string path=circle ? "::/Demo/Games/CircleTrace.HC" :
                                 "::/Demo/Templates/Game1.HC";
  test.cmd("ExeFile(\""+path+(test.reference ? ".Z" : "")+"\");");
  test.wait([&](const auto &) {
    return read(song) && read(song)!=old_song && read(draw)!=old_draw &&
           read(settings)!=old_settings &&
           (circle || (read(animate) && read(animate)!=old_animate &&
                       read(menu)!=old_menu));
  },"Original game did not install its task settings and callbacks",400);
  const auto first=read(updates);
  if (circle) {
    const auto box=ReadPhysical<8>(test.vm,task+offsetof(CTask,pix_left));
    const auto cx=static_cast<int>(box[0]+box[2]/2+box[6]);
    const auto cy=static_cast<int>(box[3]+box[5]/2+box[7]);
    Check(cx>=100 && cx+100<640 && cy>=100 && cy+100<480,
          "CircleTrace circle is outside the visible window");
    test.move_pointer(cx+100,cy,mouse);
    test.pointer_button(true,mouse);
    for (int i=1;i<=32;i++) {
      const double angle=i*6.283185307179586/32;
      test.move_pointer(cx+static_cast<int>(std::lround(100*std::cos(angle))),
                        cy+static_cast<int>(std::lround(100*std::sin(angle))),mouse);
      std::this_thread::sleep_for(80ms);
    }
    test.pointer_button(false,mouse);
    std::this_thread::sleep_for(1800ms);
    test.snapshot("circle-trace");
  } else {
    test.key("ret");
    test.key("left");
    test.key("right");
    test.key("up");
    test.key("down");
    test.snapshot("game-template");
  }
  Check(read(updates)>first && read(draw)!=old_draw,
        "Original game stopped processing window updates");
  test.key("esc");
  test.wait([&](const auto &cells) {
    return read(song)==old_song && read(animate)==old_animate &&
           read(menu)==old_menu && read(draw)==old_draw &&
           read(settings)==old_settings &&
           test.visible(cells).find("T:/Home>")!=std::string::npos;
  },"Original game did not restore the terminal",400);
  if (circle) {
    test.cmd(R"(U8 *ctbody=FileRead("B:/CircleRegistry.HC.Z");)");
    test.cmd(R"(U8 *ctexpected=MStrPrint("F64 best_score=%5.4f;",best_score);)");
    test.cmd(R"(Bool ctsaved_ok=ctbody && !!StrMatch(ctexpected,ctbody);)");
    test.cmd(R"("Circle saved %d %d\n",best_score<999,ctsaved_ok;)");
    test.wait_text("Circle saved 1 1");
    test.cmd("Free(ctbody);Free(ctexpected);");
    test.cmd("DocDel(sys_registry_doc);sys_registry_doc=ctsaved;");
  }
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout << (circle ? "CircleTrace saved a traced circle score" :
                        "Game1 processed restart and directional keys")
            << " and restored the original task settings\n";
}
