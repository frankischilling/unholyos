#pragma once

static void TraceATACommands(CMonitor &vm)
{
  vm.Command(R"({"execute":"trace-event-set-state","arguments":{"name":"ide_bus_exec_cmd","enable":true}})");
}

// DskATA.HC waits for the final write to leave BSY. A subsequent
// FLUSH CACHE changes last_time even if all sectors reach the disk.
static void CheckATAWriteCommands(const fs::path &log,size_t expected)
{
  std::ifstream trace(log);
  size_t writes=0,flushes=0;
  for (std::string line;std::getline(trace,line);) {
    if (line.find("ide_bus_exec_cmd")==std::string::npos) continue;
    if (line.ends_with(" cmd 0x30") || line.ends_with(" cmd 0xc5") ||
        line.ends_with(" cmd 0x34") || line.ends_with(" cmd 0x39"))
      writes++;
    if (line.ends_with(" cmd 0xe7") || line.ends_with(" cmd 0xea"))
      flushes++;
  }
  std::cout << "IDE commands included " << writes << " writes and "
            << flushes << " cache flushes\n";
  Check(writes==expected && !flushes,"Unexpected PIO write count or cache flush");
}
