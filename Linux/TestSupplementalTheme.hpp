#pragma once

static void VerifySupplementalTheme(CCharacterGraphicsTest &test)
{
  auto &vm = test.vm;
  vm.ResetDeadline(300s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference) {
    const char *media = std::getenv("UNHOLYOS_SUPPLEMENTAL_MEDIA");
    Check(media,
          "Set UNHOLYOS_SUPPLEMENTAL_MEDIA to the original disc directory");
    test.enter_setup("CBlkDev *tbd=BlkDevNextFreeSlot('B',BDT_RAM);");
    test.enter_setup("tbd->max_blk=511;BlkDevAdd(tbd,,0,1);Drv('B');");
    ChangeDVD(vm, fs::path(media) / "TOS_Supplemental1.ISO.C");
    test.enter_setup("DskChg('T');Drv('B');");
  }
  test.cmd(R"("THDC %X %X %X\n",Fs,&winmgr.updates,&gr.fp_final_scrn_update;)");
  const auto [task, updates, final] =
      test.addresses("THDC ", {sizeof(CTask), 8, 8});
  test.cmd(
      R"("THMU %X %X %X\n",&scrncast.snd_head,&scrncast.ona,&music.tempo;)");
  const auto [head, ona, tempo] =
      test.addresses("THMU ", {sizeof(CSndData), 1, 16});
  auto read = [&](uint64_t address) { return ReadPhysical<1>(vm, address)[0]; };
  const auto draw = task + offsetof(CTask, draw_it);
  const auto end_cb = task + offsetof(CTask, task_end_cb);
  const auto settings = task + offsetof(CTask, next_settings);
  const auto old_end = read(end_cb);
  const auto old_draw = read(draw), old_settings = read(settings),
             old_final = read(final);
  test.cmd("ScrnCast(1,1);Seed(12345);");
  if (test.reference)
    test.cmd(R"(ExeFile("T:/Sup1Graphics/TOSTheme.HC.Z");)");
  else
    test.cmd(R"(ExeFile("T:/Home/Supplemental/Sup1Graphics/TOSTheme.HC.Z");)");
  test.wait(
      [&](const auto &) {
        return read(draw) != old_draw && read(settings) != old_settings &&
               !read(final);
      },
      "TOSTheme did not install its drawing callback", 500);
  const auto start = Clock::now();
  const auto initial = read(updates);
  std::this_thread::sleep_for(2s);
  test.snapshot("opening");
  const auto speed = std::bit_cast<double>(read(tempo));
  const auto staccato = std::bit_cast<double>(read(tempo + 8));
  Check(speed > 2.84999 && speed < 2.85001 && staccato > 0.90199 &&
            staccato < 0.90201,
        "Unexpected TOSTheme music settings");
  std::this_thread::sleep_for(5s);
  test.snapshot("title");
  test.wait(
      [&](const auto &) {
        return read(draw) == old_draw && read(settings) == old_settings &&
               read(final) == old_final && read(end_cb) == old_end;
      },
      "TOSTheme did not restore the desktop", 1800);
  const auto frames = read(updates) - initial;
  const auto elapsed =
      std::chrono::duration<double>(Clock::now() - start).count();
  std::cout << "Theme " << frames << " window updates in " << elapsed << " s"
            << std::endl;
  Check(frames > 1 && !ReadPhysical<1>(vm, ona, 'b')[0],
        "TOSTheme did not refresh or left a note playing");
  test.cmd("ScrnCast(0);");
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
  Bytes notes;
  auto previous = head;
  auto stamp = read(head + offsetof(CSndData, tS));
  for (auto node = read(head); node != head;) {
    Check(notes.size() < 512 && test.in_memory(node, sizeof(CSndData)),
          "Invalid TOSTheme sound queue");
    const auto [next, last, at] = ReadPhysical<3>(vm, node);
    Check(last == previous && at >= stamp,
          "Broken TOSTheme sound link or timestamp");
    notes.push_back(
        ReadPhysical<1>(vm, node + offsetof(CSndData, ona), 'b')[0]);
    previous = node;
    stamp = at;
    node = next;
  }
  // The original score plays each phrase twice in each of two passes.
  const Bytes first{65, 67, 68, 68, 67, 67, 68, 65, 63, 65, 65, 67, 63, 70, 68};
  const Bytes second{65, 63, 65, 67, 60, 60, 67, 67,
                     68, 67, 65, 70, 62, 65, 63, 68};
  Bytes expected{0, 0};
  for (int pass = 0; pass < 2; pass++)
    for (const auto *phrase : {&first, &first, &second, &second})
      for (auto note : *phrase) {
        expected.push_back(note);
        expected.push_back(0);
      }
  expected.insert(expected.end(), {0, 0});
  Check(read(head + offsetof(CSndData, last)) == previous && notes == expected,
        "TOSTheme speaker events differ from TempleOS");
  std::cout << "Theme matched " << notes.size() << " speaker events\n";

  // Replay DrawIt offscreen at fixed beats after normal playback has finished.
  // Reset the seven birds' offsets and random seed for each independent frame.
  // The original DVD gives different title rasters on KVM and TCG.
  // TestDistroBoot confirms the requested accelerator through QMP.
  const auto *accel=std::getenv("FRAME_ACCEL");
  const bool kvm=accel && std::string_view(accel)=="kvm";
  struct CThemeFrame
  {
    unsigned beat;
    uint64_t color, depth;
  };
  const CThemeFrame stock[]{
      {0, 0x8C964F57D5EE4151, 0x140818E65EE6A20C},
      {6, 0xC3204E66CBAB2B12, 0xFDD02582BBF9F76F},
      kvm ? CThemeFrame{12, 0x141FB5FE3CA9BAB3, 0xD9805D559013ECA7}
          : CThemeFrame{12, 0xF9DFC674CE18088B, 0x8A988A1B541EB42D},
      kvm ? CThemeFrame{28, 0x974B79028549726A, 0xF6920481C5799ABC}
          : CThemeFrame{28, 0x39FD4A934327C170, 0x23115AF62FE64E60}};
  test.cmd(
      "CTask *th=CAlloc(sizeof(CTask));th->pix_width=640;th->pix_height=480;");
  test.cmd("CDC *td;music.tempo=0.0;t0=100.0;");
  for (const auto &[beat, color_hash, depth_hash] : stock) {
    test.cmd("td=DCNew(640,480);MemSet(td->body,LTCYAN,640*480);");
    test.cmd("MemSet(bx,0,56);MemSet(by,0,56);Seed(12345);");
    test.cmd("music.last_Beat=" + std::to_string(100 + beat) +
             ".0;DrawIt(th,td);");
    const auto name = "TH" + std::to_string(beat);
    test.cmd("\"" + name + " %X %X %X\\n\",td->body,td->depth_buf,td;");
    const auto [body, depth, dc] =
        test.addresses(name + " ", {307200, 1228800, sizeof(CDC)}, 500);
    const auto hash = [&](uint64_t address, size_t size, const char *suffix) {
      const auto bytes = FileRead(
          CaptureGuestFile(vm, test.dir / (name + suffix), address, size));
      uint64_t sum = 0;
      for (auto b : bytes)
        sum = sum * 31 + b;
      return sum;
    };
    const auto pixels = hash(body, 307200, ".raw");
    const auto z = hash(depth, 1228800, ".depth");
    std::cout << name << " " << std::hex << pixels << " " << z << std::dec
              << std::endl;
    Check(pixels == color_hash && z == depth_hash,
          "TOSTheme color or depth mismatch");
    test.cmd("DCDel(td);");
  }
  test.cmd(R"(Free(th);MusicSettingsRst;"Theme done %d\n",6*7;)");
  test.wait_text("Theme done 42");
}
