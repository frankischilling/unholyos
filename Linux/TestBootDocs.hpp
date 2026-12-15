#pragma once

static uint64_t VerifyAdamDocumentHeap(CMonitor &vm, uint64_t doc,
                                       uint64_t owner, uint64_t adam)
{
  Check(doc && ReadPhysical<1>(vm, doc + offsetof(CDoc, doc_signature), 'w')[0] ==
            DOC_SIGNATURE_VAL &&
        ReadPhysical<1>(vm, doc + offsetof(CDoc, mem_task))[0] == adam,
        "Invalid Adam document signature or owner");
  auto used = VerifyCompilerAllocation(vm, doc, owner, sizeof(CDoc));
  used += VerifyCompilerAllocation(
      vm, ReadPhysical<1>(vm, doc + offsetof(CDoc, find_replace))[0], owner,
      sizeof(CEdFindText));
  used += VerifyCompilerAllocation(
      vm, ReadPhysical<1>(vm, doc + offsetof(CDoc, dollar_buf))[0], owner, 84);
  return used;
}

static uint64_t VerifyAdamTerminalHeap(CMonitor &vm, uint64_t owner,
                                       uint64_t adam)
{
  const auto [put, display, border] =
      ReadPhysical<3>(vm, adam + offsetof(CTask, put_doc));
  Check(put == display && put != border, "Invalid Adam terminal documents");
  auto used = VerifyAdamDocumentHeap(vm, put, owner, adam) +
              VerifyAdamDocumentHeap(vm, border, owner, adam);
  unsigned titles = 0;
  for (auto doc : {put, border}) {
    Check(ReadPhysical<1>(vm, doc + offsetof(CDoc, win_task))[0] == adam,
          "Adam terminal document has the wrong window");
    const auto head = doc + offsetof(CDoc, head);
    const auto entry_size = doc == border ? sizeof(CDocEntry) : sizeof(CDocEntryBase);
    auto previous = head;
    auto entry = ReadPhysical<1>(vm, head)[0];
    for (unsigned count = 0; entry != head; count++) {
      Check(count < 64, "Invalid Adam terminal entry list");
      used += VerifyCompilerAllocation(vm, entry, owner, entry_size);
      const auto fields = ReadPhysical<5>(vm, entry);
      Check(fields[1] == previous, "Invalid Adam terminal back link");
      uint64_t tag_capacity = 0;
      if (fields[4] & DOCEF_AUX_STR) {
        const auto aux =
            ReadPhysical<1>(vm, entry + offsetof(CDocEntry, aux_str))[0];
        constexpr char format[] = "%s...";
        used += VerifyCompilerAllocation(vm, aux, owner, sizeof(format));
        const auto [width, length] =
            ReadPhysical<2>(vm, entry + offsetof(CDocEntry, scroll_len), 'w');
        constexpr auto title_flags = DOCEF_SCROLLING_X | DOCEF_TAG;
        Check(doc == border && uint8_t(fields[3]) == DOCT_DATA &&
                  (fields[4] & title_flags) == title_flags && width == 15 &&
                  length == STR_LEN - 1 && ReadGuestName(vm, aux) == format &&
                  ReadPhysical<1>(vm, entry + offsetof(CDocEntry, data))[0] ==
                      adam + offsetof(CTask, task_title),
              "Invalid Adam terminal title entry");
        titles++;
        tag_capacity = length + 2;
      }
      if (fields[4] & DOCEF_TAG) {
        const auto tag = ReadGuestName(vm, fields[2]);
        if (tag_capacity)
          Check(tag == "Adam Task CPU00...", "Invalid Adam terminal title tag");
        used += VerifyCompilerAllocation(
            vm, fields[2], owner, tag_capacity ? tag_capacity : tag.size() + 1);
      }
      previous = entry;
      entry = fields[0];
    }
    Check(ReadPhysical<2>(vm, head)[1] == previous,
          "Invalid Adam terminal entry tail");
  }
  Check(titles == 1, "Missing Adam terminal title field");

  const auto head = adam + offsetof(CTask, next_ctrl);
  const auto [horz, vert] = ReadPhysical<2>(vm, head);
  used += VerifyCompilerAllocation(vm, horz, owner, sizeof(CCtrl));
  used += VerifyCompilerAllocation(vm, vert, owner, sizeof(CCtrl));
  Check(ReadPhysical<4>(vm, horz) ==
            std::array<uint64_t, 4>{vert, head, adam, CTRLT_WIN_HSCROLL} &&
        ReadPhysical<4>(vm, vert) ==
            std::array<uint64_t, 4>{head, horz, adam, CTRLT_WIN_VSCROLL},
        "Invalid Adam terminal scroll controls");
  return used;
}

static uint64_t VerifyClipboardHeap(CMonitor &vm, uint64_t owner, uint64_t adam,
                                    const CBootSymbols &symbols)
{
  const auto doc = ReadPhysical<1>(vm, symbols.exports.at("sys_clip_doc"))[0];
  const auto used = VerifyAdamDocumentHeap(vm, doc, owner, adam);
  const auto head = doc + offsetof(CDoc, head);
  const auto bins = doc + offsetof(CDoc, bin_head);
  const auto undo = doc + offsetof(CDoc, undo_head);
  Check(ReadPhysical<2>(vm, head) == std::array<uint64_t, 2>{head, head} &&
            ReadPhysical<2>(vm, bins) == std::array<uint64_t, 2>{bins, bins} &&
            ReadPhysical<2>(vm, undo) == std::array<uint64_t, 2>{undo, undo} &&
            ReadPhysical<1>(vm, doc + offsetof(CDoc, cur_entry))[0] == head,
        "The startup clipboard is not empty");
  return used;
}

static uint64_t VerifyRegistryHeap(CMonitor &vm, uint64_t owner, uint64_t adam,
                                   const CBootSymbols &symbols)
{
  const auto doc = ReadPhysical<1>(vm, symbols.exports.at("sys_registry_doc"))[0];
  auto used = VerifyAdamDocumentHeap(vm, doc, owner, adam);
  const auto head = doc + offsetof(CDoc, head);
  auto last = head;
  auto entry = ReadPhysical<1>(vm, head)[0];
  std::set<std::string> trees;
  std::vector<std::string> branch;
  int64_t indent = 0;
  for (unsigned count = 0; entry != head; count++) {
    Check(count < 64 && entry >= 16, "Invalid registry entry list");
    auto links = ReadPhysical<4>(vm, entry);
    Check(links[1] == last, "Invalid registry back link");
    const auto type = uint8_t(links[3]);
    const auto flags = ReadPhysical<1>(vm, entry + offsetof(CDocEntryBase, de_flags))[0];
    const bool extended = type == DOCT_TREE || type == DOCT_INDENT;
    used += VerifyCompilerAllocation(vm, entry, owner,
        extended ? sizeof(CDocEntry) : sizeof(CDocEntryBase));
    if (links[2]) {
      Check(flags & DOCEF_TAG, "Unexpected registry tag");
      const auto tag = ReadGuestName(vm, links[2]);
      used += VerifyCompilerAllocation(vm, links[2], owner, tag.size() + 1);
      if (type == DOCT_TREE) {
        Check(tag.size() >= 3 && size_t(indent / 2) <= branch.size(),
              "Invalid registry tree nesting");
        branch.resize(indent / 2);
        auto path = branch.empty() ? tag.substr(3) : branch.back() + "/" + tag.substr(3);
        Check(trees.insert(path).second, ("Duplicate registry branch " + path).c_str());
        branch.push_back(std::move(path));
      }
    }
    if (type == DOCT_INDENT) {
      indent += int64_t(ReadPhysical<1>(vm, entry + offsetof(CDocEntry, attr))[0]);
      Check(indent >= 0 && !(indent & 1) && size_t(indent / 2) <= branch.size(),
            "Invalid registry indentation");
    }
    last = entry;
    entry = links[0];
  }
  // The first terminal may already have initialized its Once registry entries.
  trees.erase("Once");
  trees.erase("Once/Adam");
  trees.erase("Once/User");
  Check(!indent &&
            trees == std::set<std::string>{"Adam", "Adam/InsReg", "Adam/SysMsgFlags",
                                           "Adam/SysRegVer"} &&
            ReadPhysical<2>(vm, head)[1] == last,
        "Missing default registry branches");
  return used;
}
