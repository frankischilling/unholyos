#pragma once

#include <numbers>

static std::string DungeonGameName(std::string_view mode)
{
  return mode.starts_with("--dun-gen") ? "DunGen" :
      mode.starts_with("--castle-frankenstein") ? "CastleFrankenstein" : "BlackDiamond";
}

static void VerifyDungeonGame(CCharacterGraphicsTest &test,std::string_view mode)
{
  test.vm.ResetDeadline(240s);
  const auto name=DungeonGameName(mode);
  const bool dungeon=name=="DunGen",castle=name=="CastleFrankenstein";
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);Seed(12345);");
  test.enter_setup("CBlkDev *dgbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("dgbd->max_blk=1023;BlkDevAdd(dgbd,,FALSE,TRUE);");
  test.enter_setup("CDoc *dgsaved=sys_registry_doc;");
  test.enter_setup(R"(sys_registry_doc=DocNew("B:/DungeonRegistry.HC.Z");)");
  test.enter_setup(R"("DG %X %X %X\n",Fs,&winmgr.updates,gr.dc;)");
  const auto [task,updates,dc]=test.addresses("DG ");
  const auto read=[&](uint64_t addr) { return ReadPhysical<1>(test.vm,addr)[0]; };
  const auto global=[&](std::string_view n) { return SpriteGameGlobal(test,task,n); };
  const auto draw=task+offsetof(CTask,draw_it),settings=task+offsetof(CTask,next_settings),
             menu=task+offsetof(CTask,cur_menu),animate=task+offsetof(CTask,animate_task),
             song=task+offsetof(CTask,song_task);
  const auto old_draw=read(draw),old_settings=read(settings),old_menu=read(menu),
             old_animate=read(animate),old_song=read(song);
  const bool profile=!castle && std::getenv("SCHEDULED_PROFILE");
  const bool scheduled=profile || (!castle && std::getenv("SCHEDULED_FRAMES"));
  std::array<uint64_t,3> observations{};
  std::array<uint64_t,2> profiler{};
  uint64_t starts=0;
  if (scheduled) {
    if (test.reference)
      test.upload("Linux/Fixtures/ScheduledFramesProbe.HC");
    else
      test.cmd(R"(ExeFile("::/Linux/Fixtures/ScheduledFramesProbe.HC");)");
    test.cmd(R"("SFADDR %X %X %X\n",&sf_count,sf_times,sf_updates;)");
    observations=test.addresses("SFADDR ",{8,91*8,91*8});
    test.cmd(R"("SFSTART %X %X %X\n",sf_starts,&pf_array,&pf_buf_in_ptr;)");
    const auto fields=test.addresses("SFSTART ",{91*8,8,8});
    starts=fields[0];
    if (profile)
      profiler={fields[1],fields[2]};
    test.cmd(profile ? "SFArm(2,TRUE);" : "SFArm(2,FALSE);");
  }
  test.cmd("ExeFile(\"T:/Demo/Games/"+name+".HC"+(test.reference ? ".Z" : "")+"\");");
  test.wait([&](const auto &) {
    return read(draw)!=old_draw && read(settings)!=old_settings && read(menu)!=old_menu &&
           (!(dungeon || castle) || read(animate)!=old_animate) &&
           (!castle || read(song)!=old_song);
  },"Original game did not install its draw and task state",1000);
  const auto first=read(updates);
  if (dungeon || castle) {
    const auto x=global(dungeon ? "man_x" : "man_xx"),
               y=global(dungeon ? "man_y" : "man_yy");
    const auto width=read(global("map_width")),height=read(global("map_height"));
    const auto map=global("map"),body=read(map);
    Check(width>4 && width<512 && height>4 && height<512 &&
          test.in_memory(body,width*height),"Invalid original dungeon map");
    const auto tiles=CaptureCompilerMemory(test.vm,test.dir/"dungeon-map.bin",body,width*height);
    uint64_t hash=14695981039346656037ULL;
    for (auto c:tiles) hash=(hash^c)*1099511628211ULL;
    std::cout<<name<<" map "<<width<<"x"<<height<<" hash "<<std::hex<<hash<<std::dec<<'\n';
    Check(dungeon ? width==34 && height==26 && hash==0xce36a7dc29bd67d6ULL :
                    width==36 && height==32 && hash==0xd3c9468976f63d1aULL,
          "Original dungeon map differs from stock TempleOS");
    const auto monsters=global("monsters_left");
    Check(read(monsters)==10,"Original dungeon monster count differs");
    const auto old_x=read(x),old_y=read(y);
    if (dungeon) {
      Check(old_x==0 && old_y==4,"DunGen start position differs");
      Check(tiles[old_y*width+old_x+1]==DKGRAY,"DunGen start corridor differs");
      if (scheduled)
        ScheduledFrameReport(test,"dun-gen",observations,starts,updates,profiler);
      test.key("right");
      test.wait([&](const auto &) {return read(x)==old_x+1 && read(y)==old_y;},
                "DunGen did not move into the corridor",800);
      const auto attack=global("man_attack"),dx=global("man_dx"),dy=global("man_dy"),
                 t0=global("man_attack_t0");
      KeyboardKey(test.vm,"spc",true);
      test.wait([&](const auto &) {return ReadPhysical<1>(test.vm,attack,'b')[0]!=0;},
                "DunGen did not enter attack mode",800);
      test.key("right");
      test.wait([&](const auto &) {
        return read(dx)==1 && read(dy)==0 && read(t0)!=0 && read(x)==old_x+1;
      },"DunGen did not attack instead of walking",800);
      KeyboardKey(test.vm,"spc",false);
      test.wait([&](const auto &) {return !ReadPhysical<1>(test.vm,attack,'b')[0];},
                "DunGen did not release attack mode",800);
    } else {
      const auto angle=global(std::string_view("man_\xE9"));
      Check(std::bit_cast<double>(read(angle))==0.0,"CastleFrankenstein initial angle differs");
      test.key("up");
      test.wait([&](const auto &) {return read(x)>old_x && read(y)==old_y;},
                "CastleFrankenstein did not move forward",800);
      test.key("right");
      test.wait([&](const auto &) {
        return std::abs(std::bit_cast<double>(read(angle))-std::numbers::pi/32)<1e-12;
      },"CastleFrankenstein did not finish its four-step rotation",800);
    }
    test.snapshot("dungeon-playing");
    test.key("ret");
    test.wait([&](const auto &) {
      return read(x)==old_x && read(y)==old_y && read(monsters)==10;
    },"Dungeon restart did not restore its starting state",800);
  } else {
    const auto x=global("x"),y=global("y"),top=global("scrn_top_y");
    // BlackDiamond installs DrawIt before Init sorts the obstacles and
    // bd_restart centers the skier. The globals can still be zero here.
    const auto center=read(task+offsetof(CTask,pix_width))/2;
    const auto old_y=read(y),old_top=read(top);
    test.wait([&](const auto &) {
      return center && read(x)==center && read(y)>old_y && read(top)>old_top;
    },"BlackDiamond did not start downhill from the center",800);
    test.key("right");
    test.wait([&](const auto &) {return read(x)==center+10;},
              "BlackDiamond did not move right",800);
    test.key("left");
    test.wait([&](const auto &) {return read(x)==center;},
              "BlackDiamond did not move left",800);
    test.snapshot("black-diamond-playing");
    const auto objects=global("obj_saved_y");
    const auto data=CaptureCompilerMemory(test.vm,test.dir/"ski-objects.bin",objects,128*8);
    uint64_t hash=14695981039346656037ULL;
    for (auto c:data) hash=(hash^c)*1099511628211ULL;
    Check(hash==0x31152e0527e10699ULL,"Seeded ski obstacles differ from stock TempleOS");
    for (size_t i=1;i<128;i++)
      Check(ReadLE(data,i*8,8)>=ReadLE(data,(i-1)*8,8) && ReadLE(data,i*8,8)<3000,
            "BlackDiamond obstacle ordering differs");
  }
  const auto rgb=ReadVGA(test.dir/((dungeon || castle) ? "dungeon-playing.ppm" : "black-diamond-playing.ppm"));
  size_t foreground=0;
  // Exclude the terminal decorations; require the original game world colors.
  for (size_t y=40;y<440;y++)
    for (size_t x=40;x<600;x++) {
      const auto p=(y*640+x)*3;
      if (dungeon || castle)
        foreground+=rgb[p]>=80 && rgb[p]<200 && rgb[p]==rgb[p+1] && rgb[p]==rgb[p+2];
      else
        foreground+=rgb[p+1]>=160 && rgb[p+1]>rgb[p] && rgb[p+1]>rgb[p+2];
    }
  Check(foreground>(dungeon ? 1000U : castle ? 20000U : 10000U),
        "Original game world was not rendered in VGA");
  if (scheduled && !dungeon)
    ScheduledFrameReport(test,"black-diamond",observations,starts,updates,profiler);
  Check(read(updates)>first && read(draw)!=old_draw,"Original game stopped updating");
  test.key("esc");
  test.wait([&](const auto &cells) {
    return read(draw)==old_draw && read(settings)==old_settings && read(menu)==old_menu &&
           read(animate)==old_animate && read(song)==old_song &&
           test.visible(cells).find("T:/Home>")!=std::string::npos;
  },"Original game did not restore its task state",800);
  if (scheduled) {
    test.cmd(R"(SFRestore;"SF restored %d\n",gr.fp_final_scrn_update==sf_old_final;)");
    test.wait_text("SF restored 1");
  }
  if (dungeon || castle)
    Check(!read(global("map")),"Original dungeon retained its map after cleanup");
  test.cmd(R"(U8 *dgdata=FileRead("B:/DungeonRegistry.HC.Z");)");
  test.cmd(R"("        DG saved %d DONE\n",dgdata && !!StrMatch("best_score=",dgdata);)");
  test.wait_text("DG saved 1 DONE");
  test.cmd("Free(dgdata);DocDel(sys_registry_doc);sys_registry_doc=dgsaved;");
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout<<name<<" processed movement, drew frames, saved its score and restored the terminal\n";
}
