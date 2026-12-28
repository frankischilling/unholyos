#pragma once

static void VerifyMemoryReport(CCharacterGraphicsTest &test, unsigned cpus)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/MemRepNativeProbe.HC"), true, true,
              true);
  test.cmd("    MRRun;");
  constexpr size_t bytes = 64 * 4 * 8;
  const auto [values, entries, doc] =
      test.addresses("MRSIZE ", {bytes, 9 * 8, 65536}, 1600);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "sizes.bin", values, bytes));
  const auto text =
      FileRead(CaptureGuestFile(vm, test.dir / "report.bin", doc, 65536));
  if (!test.reference) {
    const auto code = ReadPhysical<9>(vm, entries);
    const char *names[]{"TSSSize",     "PenBrushesSize", "ScrnZoomTablesSize",
                        "TaskStkSize", "TaskQueSize",    "BlkDevsSize",
                        "DrvsSize",    "MemRepTask",     "MemRep"};
    for (size_t i = 0; i < std::size(names); ++i)
      Check(code[i] == ReadBootExport(vm,"__unholyos_holyc." +
                                          std::string(names[i]) + "Guest"),
            (std::string("Unexpected entry for ") + names[i]).c_str());
  }
  uint64_t hash = 0;
  for (auto b : data)
    hash = hash * 31 + b;
  std::cout << "MemRep sizes " << std::hex << hash << std::dec << std::endl;
  for (size_t i = 0; i < 64; ++i)
    Check(ReadLE(data, i * 32 + 24, 8) == 1,
          "MemRep changed the queue lock, interrupts or task validation");
  Check(hash == 0x75ec184e07334ecbULL,
        "Task stack, TSS or job queue totals differ from TempleOS");
  const std::string_view report(reinterpret_cast<const char *>(text.data()),
                                text.size());
  for (auto label :
       {"$FG,0$Low Memory\t:0000100000$FG$\n", "High Memory",
        "$LK,\"SYS_FIXED_AREA\",A=\"MN:CSysFixedArea\"$"
        "\t:0000100000-0000101FFF\n",
        "HeapCtrls", "TSSes", "HashTable", "AutoComplete",
        "FPU\t\t:0000000228\n", "RAMDsk B\t:000000F400/0004000200\n",
        "BlkDevs\t:0000000DE8\n", "Drvs\t:0000001608\n",
        "DskCache\t:0004020810\n", "CmpCtrl",
        "CMathODE\t:00000004E0\n", "gr.pen_brushes\t:000007D900\n",
        "gr.scrn_zoom_tbles\t:0000002BB8\n", "gr.win_z_buf\t:00000047D0\n",
        "gr.zoomed_dc\t:0000080590\n"})
    Check(report.find(label) != report.npos,
          (std::string("MemRep omitted ") + label).c_str());
  std::ostringstream tss;
  tss << "TSSes\t:" << std::uppercase << std::hex << std::setfill('0')
      << std::setw(10) << cpus * 0xC2DA0 << '\n';
  Check(report.find(tss.str()) != report.npos, "Wrong TSS allocation total");
  for (unsigned i = 0; i < cpus; i++)
    Check(report.find("$FG,5$CPU" + std::to_string(i) + "$FG$\n") !=
              report.npos,
          "MemRep omitted a CPU");
  test.cmd("DefineLoad(\"DISK_TRACE_MEM\",\"1\");");
  test.upload(fs::absolute("Linux/Fixtures/DiskCallers.HC"),true,true,true);
  test.wait_text("Disk callers F F 1 0 41 BB320CA0FC2A5C7E DONE",450);
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
