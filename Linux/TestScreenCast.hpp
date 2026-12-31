#pragma once

inline void CCharacterGraphicsTest::RunScreenCastVideo()
{
  if (reference)
    upload(fs::absolute("Linux/Fixtures/WallPaperProbe.HC"), true);
  else
    cmd(R"hc(ExeFile2("::/WallPaperProbe.HC");0;)hc");
  wait_text("Wallpaper hook 7");
  std::cout << "Wallpaper callback drew the top cell in window manager context\n";
  cmd("CBlkDev *scvbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  cmd("scvbd->max_blk=131071;BlkDevAdd(scvbd,,0,1);");
  cmd(R"(Cd("B:/");)");
  wait_text("B:/>");
  if (reference)
    upload(fs::absolute("Linux/Fixtures/ScreenCastClockProbe.HC"), true);
  else
    cmd(R"hc(ExeFile2("::/ScreenCastClockProbe.HC");0;)hc");
  constexpr std::string_view diff_timing="Bitmap diff timing ";
  const auto timings=visible(wait_text(diff_timing));
  const auto row=timings.find(diff_timing);
  Check(timings.compare(row+diff_timing.size(),2,"1 ")==0,
        ("Incorrect bitmap diff\n"+timings).c_str());
  std::cout << timings.substr(row,timings.find('\n',row)-row) << '\n';
  wait_text_at_column("SC clock 1 ",1,
                      "Screen capture timestamp preceded the drawing callback");
  if (reference)
    upload(fs::absolute("Linux/Fixtures/ScreenCastDiffProbe.HC"), true);
  else
    cmd(R"hc(ExeFile2("::/ScreenCastDiffProbe.HC");0;)hc");
  wait_text_at_column("SC bounds 729 DONE",1,
                      "Bitmap difference bounds differ at a word boundary");
  if (reference)
    upload(fs::absolute("Linux/Fixtures/ScreenCastVideoProbe.HC"), true);
  else
    cmd(R"hc(ExeFile2("::/ScreenCastVideoProbe.HC");0;)hc");
  const auto result = wait_text("SC video ");
  Check(visible(result).find("SC video FF ") != std::string::npos,
        ("Video capture probe failed\n" + visible(result)).c_str());
  auto save = [&](std::string_view marker, const fs::path &file) {
    const auto fields = addresses(marker, {1, 8, 8});
    const auto size = ReadPhysical<1>(vm, fields[1])[0];
    Check(size > 49 && size <= 307200 * 2 && in_memory(fields[0], size),
          "Invalid captured movie buffer");
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" +
               std::to_string(size) + R"(,"filename":")" +
               file.string() + R"("}})");
  };
  cmd(R"("SCMV %X %X %X\n",scv_movie,&scv_movie_size,&scv_movie;)");
  const auto saved = dir / "screencast.mv";
  save("SCMV ", saved);
  auto movie = FileRead(saved);
  Check(ReadLE(movie, 8, 8) == 0 && ReadLE(movie, 16, 4) == 640 &&
            ReadLE(movie, 24, 4) == 480 && ReadLE(movie, 28, 4) == 1,
        "Invalid full frame");
  const auto packed = ReadLE(movie, 32, 8);
  Check(movie.size() >= 98 && packed >= 17 && packed <= movie.size() - 81,
        "The movie should contain a full frame and one delta");
  const auto full_size = 32 + packed;
  Check(ReadLE(movie, full_size + 8, 4) == 41 &&
            ReadLE(movie, full_size + 12, 4) == 31 &&
            ReadLE(movie, full_size + 16, 4) == 2 &&
            ReadLE(movie, full_size + 24, 4) == 2 &&
            ReadLE(movie, full_size + 28, 4) == 1 &&
            ReadLE(movie, full_size + 32, 8) == movie.size() - full_size - 32 &&
            ReadLE(movie, full_size, 8) > ReadLE(movie, 0, 8),
        "Invalid video delta");
  std::fill_n(movie.begin(), 8, 0);
  std::fill_n(movie.begin() + full_size, 8, 0);
  std::ofstream normalized(dir / "screencast-normalized.mv", std::ios::binary);
  normalized.write(reinterpret_cast<const char *>(movie.data()), movie.size());
  normalized.close();
  Check(bool(normalized), "Could not save movie comparison bytes");
  std::cout << "Captured one full frame and one delta in " << movie.size()
            << " movie bytes, then deleted the input frames\n";
  vm.ResetDeadline(240s);
  cmd("SCVSplit;0;");
  const auto split = wait(
      [&](const Cells &cells) {
        return visible(cells).find("SC split ") != std::string::npos;
      },
      "Movie split did not finish", 6000);
  Check(visible(split).find("SC split 7 ") != std::string::npos,
        ("Incorrect movie split\n" + visible(split)).c_str());
  cmd(R"("SCKF %X %X %X\n",scv_keyframe,&scv_keyframe_size,&scv_keyframe;)");
  save("SCKF ", dir / "screencast-keyframe.mv");
  std::cout << "Split the movie at the reference limit and rebuilt its next keyframe\n";
  vm.ResetDeadline(90s);
  if (reference)
    upload(fs::absolute("Linux/Fixtures/ScreenCastAudioProbe.HC"), true);
  else
    cmd(R"hc(ExeFile2("::/ScreenCastAudioProbe.HC");0;)hc");
  wait_text_at_column("SC audio 54 DONE",1,"Could not write the AU timing fixtures");
  wait_text_at_column("SC shift 0 1 DONE",1,"Audio queue boundary checks differ");
  cmd(R"("SCAT %X %X %X\n",sca_ticks,&sca_ticks_size,&sca_ticks;)");
  const auto ticks_file=dir/"screencast-ticks.au";
  save("SCAT ",ticks_file);
  const auto ticks=FileRead(ticks_file);
  constexpr int64_t origin=0x123456789ABC;
  constexpr int64_t expected[]{0,1,1,-1,-1,0};
  constexpr int notes[]{0,60,61,62,63,-3};
  Check(ticks.size()==std::size(expected)*sizeof(CAUData),"Invalid AU timing fixture size");
  for (size_t i=0;i<std::size(expected);i++) {
    const auto offset=i*sizeof(CAUData);
    const auto delta=int64_t(ReadLE(ticks,offset,8))-origin;
    Check(delta==expected[i] && ticks[offset+8]==uint8_t(notes[i]),
          ("AU event " + std::to_string(i) + " has tick offset " +
           std::to_string(delta) + ", expected " + std::to_string(expected[i])).c_str());
  }
  std::cout << "AU timestamps matched both sides of a tick and the sub-tick bias\n";
  if (reference)
    upload(fs::absolute("Linux/Fixtures/ScreenCastCalls.HC"),true);
  else
    cmd(R"hc(ExeFile2("::/ScreenCastCalls.HC");0;)hc");
  wait_text_at_column("SC callers F 75 0 DONE",1,
                      "Screen capture heap calls or file results differ");
  std::cout << "Checked 75 capture heap events and their HolyC callers\n";
  cmd("SCVProtected;0;");
  wait_text_at_column("SC protected 7FF DONE",1,
                      "Capture errors, frame deletion or retry differed");
  std::cout << "Checked protected GR, screen, sound and movie writes and retry\n";
  if (!reference) {
    cmd("SCVWriteFailure;0;");
    wait_text_at_column("SC failure 7 ", 1,
                        "Failed video writes damaged the recording");
    // The failed movie write selected the DVD. Resume on the RAM drive.
    wait_text("T:/> ");
    cmd(R"(Cd("B:/");0;)");
    std::cout << "Preserved the video base and inputs after failed writes\n";
  }
  vm.ResetDeadline(45s);
  wait_text("B:/> ");
  enter_setup(R"("WPF %X %X %X\n",&sys_focus_task,Fs,sys_winmgr_task;)");
  auto [focus, previous, manager] = addresses("WPF ", {8, sizeof(CTask), sizeof(CTask)});
  constexpr auto ready = TASKF_IDLE | TASKF_CMD_LINE_PMT;
  auto prompt_ready = [&](uint64_t task) {
    return in_memory(task, sizeof(CTask)) &&
           (ReadPhysical<1>(vm, task + offsetof(CTask, task_flags), 'w')[0] &
            ready) == ready;
  };
  auto wait_prompt = [&] {
    wait([&](const Cells &) { return prompt_ready(previous); },
         "Wallpaper setup command did not return to its prompt");
  };
  wait_prompt();
  enter_setup(R"("WPM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  auto mouse = addresses("WPM ", {16, 1, 1});
  wait_prompt();
  auto right = ReadPhysical<1>(vm, previous + offsetof(CTask, last_task))[0];
  Check(in_memory(right, sizeof(CTask)) && right != manager && right != previous,
        "Could not find the right terminal to expose the wallpaper");
  auto resize = [&](std::string_view command, uint64_t task) {
    enter_setup(command);
    wait([&](const Cells &) {
      return ReadPhysical<1>(vm, task + offsetof(CTask, win_bottom))[0] == 20 &&
             prompt_ready(previous);
    }, "Terminal still covers the wallpaper");
  };
  resize("WinVert(2,20,Fs->last_task);", right);
  resize("WinVert(2,20);", previous);
  wait([&](const Cells &cells) {
    auto screen = visible(cells);
    auto top = std::string_view(screen).substr(0, 80);
    return top.find("FPS:") != std::string_view::npos &&
           top.find(" Mem:") != std::string_view::npos &&
           top.substr(40, 4) == " CPU" && (cells[0] >> 8) == 0x1F &&
           screen.find("ProgressBars:") != std::string::npos &&
           screen.find("ContextSwaps/s:") != std::string::npos &&
           screen.find("___Lines___ ___Reads___") != std::string::npos;
  }, "Wallpaper did not draw its status rows");
  snapshot("wallpaper");
  click_cell(58 * 81 + 77, mouse);
  wait([&](const Cells &) {
    auto task = ReadPhysical<1>(vm, focus)[0];
    return task != previous && task != right && task != manager &&
           prompt_ready(task);
  }, "Term did not open a command prompt");
  snapshot("wallpaper-terminal");
  std::cout << "Wallpaper showed system status and Term opened a new terminal\n";
}
