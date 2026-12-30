#pragma once

#include "../Adam/Gr/Gr.UHPP"
#include "../Kernel/SerialDev/HostPasteProtocol.UHPP"
#include "TestComm.hpp"

static std::string VerifyHostPaste(CCharacterGraphicsTest &test)
{
  using namespace HostPaste;
  CCommTestPeer peer(test.vm.PasteSocketPath());
  constexpr uint8_t ack[]{acknowledge}, nak[]{reject};
  const auto start=[&](size_t size) {
    test.key("ctrl-shift-v");
    peer.Expect(request);
    const uint8_t header[]{uint8_t(size),uint8_t(size>>8)};
    peer.Send(header);
  };
  const auto start_extended=[&](uint32_t size) {
    start(extended_header);
    peer.Expect(ack);
    const uint8_t length[]{uint8_t(size),uint8_t(size>>8),
                           uint8_t(size>>16),uint8_t(size>>24)};
    peer.Send(length);
  };
  const auto send_text=[&](std::string_view text) {
    for (size_t i=0;i<text.size();i+=block_size) {
      peer.Expect(ack);
      peer.Send({reinterpret_cast<const uint8_t *>(text.data()+i),
                 std::min(block_size,text.size()-i)});
    }
    peer.Expect(ack);
  };
  constexpr std::string_view sample="$FG,2$ % \"[]\"\n\tHost line 2";
  start(sample.size());
  send_text(sample);
  test.wait_text("abcdefab$FG,2$ % \"[]\"");
  test.wait_text("Host line 2");

  start(legacy_max_size+1);
  peer.Expect(nak);
  start_extended(max_size+1);
  peer.Expect(nak);
  start(2);
  peer.Expect(ack);
  const uint8_t invalid[]{'X',0};
  peer.Send(invalid);
  peer.Expect(nak);

  // Deliver one byte first. A bad second block must discard the first one.
  std::array<uint8_t,block_size> prefix;
  prefix.fill('x');
  start(prefix.size()+sizeof(invalid));
  peer.Expect(ack);
  peer.Send(prefix.front());
  std::this_thread::sleep_for(5ms);
  peer.Send(std::span(prefix).subspan(1));
  peer.Expect(ack);
  peer.Send(invalid);
  peer.Expect(nak);
  start(2);
  peer.Expect(ack);
  peer.Send('X');
  peer.Expect(nak);
  test.wait_text("Host line 2  ");
  start(1);
  peer.Expect(ack);
  peer.Send('!');
  peer.Expect(ack);
  test.wait_text("Host line 2!");
  test.snapshot("host-pasted");
  std::cout<<"Host paste preserved literal multiline text and recovered from invalid and incomplete transfers\n";

  std::string large(48*1024,'a');
  for (size_t i=0;i<large.size();i+=64) {
    large[i]='\n';
    large[i+1]='A'+(i/64)%26;
  }
  constexpr std::string_view end="\nHost paste end";
  large.replace(large.size()-end.size(),end.size(),end);
  test.vm.ResetDeadline(90s);
  const auto begin=Clock::now();
  start_extended(large.size());
  send_text(large);
  std::cout<<"Host paste inserted "<<large.size()<<" bytes in "
           <<std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-begin).count()<<" ms\n";
  test.wait_text("Host paste end");
  return large;
}

inline void CCharacterGraphicsTest::RunDocClipboard()
{
  cmd("WinMax;ClipDel;0;");
  cmd(R"("SCZ %X %X %X\n",&gr.scrn_zoom,&ms.scale.x,&gr.sx;)");
  const auto zoom=addresses("SCZ ",{8,24,16});
  Check(ReadPhysical<1>(vm,zoom[0])[0]==1,"Unexpected initial screen zoom");
  const auto scale=ReadPhysical<3>(vm,zoom[1]);
  auto half_scale=scale;
  for (auto &axis:half_scale)
    axis=std::bit_cast<uint64_t>(std::bit_cast<double>(axis)*0.5);
  key("ctrl-alt-z");
  wait([&](const Cells &) {
    return ReadPhysical<1>(vm,zoom[0])[0]==2 && ReadPhysical<3>(vm,zoom[1])==half_scale;
  },"Ctrl+Alt+Z did not zoom in and rescale the mouse");
  key("ctrl-alt-shift-z");
  wait([&](const Cells &) {
    return ReadPhysical<1>(vm,zoom[0])[0]==1 && ReadPhysical<3>(vm,zoom[1])==scale &&
           ReadPhysical<2>(vm,zoom[2])==std::array<uint64_t,2>{};
  },"Ctrl+Alt+Shift+Z did not restore zoom and mouse scale");
  std::cout << "Zoom shortcuts doubled and restored the screen scale\n";

  cmd(R"(CDoc *cb=DocNew;DocPrint(cb,"abcdef");DocTop(cb);DocEd(cb);)");
  wait_text("abcdef  ");
  key("shift-right");
  key("shift-right");
  key("ctrl-insert");
  key("end");
  key("shift-insert");
  wait_text("abcdefab  ");
  key("shift-left");
  key("shift-left");
  key("shift-delete");
  wait_text("abcdef  ");
  key("ctrl-v");
  wait_text("abcdefab  ");
  snapshot("clipboard-pasted");
  std::string large;
  if (!reference)
    large=VerifyHostPaste(*this);
  key("esc");
  wait_text("T:/Home>");
  if (!reference) {
    cmd("U8 *dout;I64 dsz;");
    const auto saved=save_diagnostic("large-host-paste.dd",false,"cb");
    Check(saved.find(large)!=std::string::npos,"Large host paste changed the text");
    std::cout<<"Host pasted and saved "<<large.size()<<" bytes unchanged\n";
  }
  cmd(R"hc(DocRst(cb,1);if(cb->head.next==cb)"CLR %X\n",1;0;)hc");
  wait_text("CLR 1");
  std::cout << "Clipboard shortcuts selected, copied, cut and pasted text\n";

  cmd(R"("SCB %X %X %X\n",&sys_clip_doc->head,&cb->head,&cb;)");
  const auto heads = addresses("SCB ");
  const auto sprite_bin = [&](uint64_t head) -> uint64_t {
    const auto entry = ReadPhysical<1>(vm, head)[0];
    if (entry == head || !in_memory(entry, sizeof(CDocEntry)) ||
        ReadPhysical<1>(vm, entry)[0] != head ||
        uint8_t(ReadPhysical<1>(vm, entry + offsetof(CDocEntryBase, type))[0]) !=
            DOCT_SPRITE)
      return 0;
    return ReadPhysical<1>(vm, entry + offsetof(CDocEntry, bin_data))[0];
  };
  const auto read_sprite = [&](uint64_t bin, const char *filename) {
    Check(in_memory(bin, sizeof(CDocBin)), "Missing clipboard sprite attachment");
    const auto size = uint32_t(ReadPhysical<1>(vm, bin + offsetof(CDocBin, size))[0]);
    const auto data = ReadPhysical<1>(vm, bin + offsetof(CDocBin, data))[0];
    constexpr size_t extent = sizeof(CSpritePtWH) + 640 * 480 + sizeof(CSpriteBase);
    Check(size == extent && in_memory(data, size), "Invalid screenshot sprite extent");
    const auto path = dir / filename;
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(data) + R"(,"size":)" + std::to_string(size) +
               R"(,"filename":")" + path.string() + R"("}})");
    return FileRead(path);
  };

  if (reference)
    upload("Linux/Fixtures/ScreenProbe.HC");
  else
    enter_setup(R"(ExeFile("::/Linux/Fixtures/ScreenProbe.HC");)");
  wait_text("screen normal");
  key("n");
  wait_text("screen delta");
  key("d");
  wait_text("screen zoom");
  key("ctrl-alt-s");
  uint64_t bin = 0;
  wait([&](const Cells &) { return (bin = sprite_bin(heads[0])); },
       "Ctrl+Alt+S did not replace the clipboard with a sprite");
  const auto image = read_sprite(bin, "clipboard-screenshot.bin");
  Check(image.front() == SPT_BITMAP && ReadLE(image, sizeof(CSpriteBase), 8) == 0 &&
            ReadLE(image, offsetof(CSpritePtWH, width), 4) == 640 &&
            ReadLE(image, offsetof(CSpritePtWH, height), 4) == 480 &&
            image.back() == SPT_END,
        "The screenshot sprite header differs from TempleOS");
  const auto pixel = [&](size_t x, size_t y) {
    return image[sizeof(CSpritePtWH) + y * 640 + x];
  };
  for (unsigned color = 0; color < 16; ++color)
    for (size_t x = 2 + color * 22; x < 2 + (color + 1) * 22; ++x)
      Check(pixel(x, 2) == color && pixel(x, 3) == color,
            "The clipboard sprite lost the zoomed color strip");
  Check(pixel(112, 18) == 13 && pixel(113, 19) == 13 && pixel(112, 20) == 5,
        "The clipboard sprite lost the changed zoomed row");
  key("z");
  wait_text("screen restored");
  cmd("ClipPaste(cb);0;");
  uint64_t pasted = 0;
  wait([&](const Cells &) { return (pasted = sprite_bin(heads[1])); },
       "Pasting the clipboard did not attach the screenshot sprite");
  Check(read_sprite(pasted, "clipboard-screenshot-pasted.bin") == image,
        "Pasting the screenshot changed the sprite bytes");
  std::cout << "Ctrl+Alt+S captured the zoomed screen and pasted its sprite\n";
}

inline void CCharacterGraphicsTest::RunRevFile()
{
  cmd("WinMax;0;");
  cmd("I64 rn=0;U8 *rp=NULL;0;");
  cmd(R"("RVP %X %X %X\n",&rp,&rn,&rn;0;)");
  const auto result = addresses("RVP ");
  cmd("CBlkDev *rbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  cmd("rbd->max_blk=4095;BlkDevAdd(rbd,,0,1);");
  cmd(R"(HomeSet("B:/");)");
  cmd(R"(ExeFile2("::/Demo/RevFileDemo/Rev");0;)");
  enter_setup(R"(rp=FileRead("~/DemoPoemFwd.DD.Z",&rn);0;)");
  uint64_t data = 0;
  wait([&](const Cells &) { return (data = ReadPhysical<1>(vm, result[0])[0]); },
       "Rev.HC did not create the reversed poem");
  const auto size = ReadPhysical<1>(vm, result[1])[0];
  Check(size && size < 4096 && in_memory(data, size), "Invalid reversed poem");
  const auto output = dir / "reversed-poem.dd";
  vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
             std::to_string(data) + R"(,"size":)" + std::to_string(size) +
             R"(,"filename":")" + output.string() + R"("}})");

  const auto bytes = FileRead("Demo/RevFileDemo/DemoPoemBwd.DD");
  std::vector<std::string> lines;
  std::string line;
  for (auto ch : bytes) {
    if (ch == '\n') {
      lines.push_back(line);
      line.clear();
    } else if (ch != '\r') {
      line += char(ch);
    }
  }
  Check(line.empty() && lines.size() == 42, "Unexpected original poem layout");
  constexpr uint8_t dol_doc_cursor = 0x05;
  std::vector<uint8_t> expected;
  for (auto it = lines.rbegin(); it != lines.rend(); ++it) {
    if (it == lines.rbegin() + 1)
      expected.push_back(dol_doc_cursor);
    expected.insert(expected.end(), it->begin(), it->end());
    expected.push_back('\n');
  }
  Check(FileRead(output) == expected,
        "Rev.HC output differed from the 42 reversed lines and saved cursor");
  std::cout << "Original Rev.HC reversed all 42 lines and saved the cursor before the byline\n";
}

static int TestDocClipboard(int argc, char **argv, bool reference)
{
  char path[] = "/tmp/unholyos-clipboard-XXXXXX";
  if (argc == 4 && !mkdtemp(path))
    return 1;
  const fs::path dir = argc == 5 ? fs::absolute(argv[4]) : fs::path(path);
  try {
    if (!reference)
      VerifyHostModuleMedia(argv[3], "Demo/RevFileDemo/Rev.HC", "Rev.HC",
                            "Demo/RevFileDemo");
    const auto *accel=reference?nullptr:std::getenv("FRAME_ACCEL");
    for (auto action : {CDesktopTest::DocClipboard, CDesktopTest::RevFile}) {
      const auto run = dir / (action == CDesktopTest::DocClipboard ? "keys" : "rev");
      fs::create_directories(run);
      CMonitor vm(argv[2],argv[3],run,FrameMachine(accel),"512",false,{},false,reference,
                  false,{},"1",{},false,!reference && action==CDesktopTest::DocClipboard);
      vm.Connect(accel);
      DriveCharacterGraphics(vm, run, reference ? "" : vm.Boot(run / "serial.log"),
                             reference, false, false, false, false, false,
                             false, false, false, {}, {}, 0x20000000, {},
                             CStockStartup::None, action);
      vm.Quit();
    }
    if (argc == 4)
      fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n' << "Evidence: " << dir << '\n';
    return 1;
  }
}
