#include "../KernelB.hpp"

static constexpr uint8_t NORMAL_KEY_SCAN_DECODE_TABLE[]{
    0x00, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 0x08, 0x09,
    0x71, 0x77, 0x65, 0x72, 0x74, 0x79, 0x75, 0x69, 0x6f, 0x70, 0x5b, 0x5d, 0x0a, 0x00, 0x61, 0x73,
    0x64, 0x66, 0x67, 0x68, 0x6a, 0x6b, 0x6c, 0x3b, 0x27, 0x60, 0x00, 0x5c, 0x7a, 0x78, 0x63, 0x76,
    0x62, 0x6e, 0x6d, 0x2c, 0x2e, 0x2f, 0x00, 0x2a, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2d, 0x00, 0x00, 0x00, 0x2b, 0x00,
};
static constexpr uint8_t SHIFT_KEY_SCAN_DECODE_TABLE[]{
    0x00, 0x1c, 0x21, 0x40, 0x23, 0x24, 0x25, 0x5e, 0x26, 0x2a, 0x28, 0x29, 0x5f, 0x2b, 0x08, 0x09,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x7b, 0x7d, 0x0a, 0x00, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3a, 0x22, 0x7e, 0x00, 0x7c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x3c, 0x3e, 0x3f, 0x00, 0x2a, 0x00, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2d, 0x00, 0x00, 0x00, 0x2b, 0x00,
};
static constexpr uint8_t CTRL_KEY_SCAN_DECODE_TABLE[]{
    0x00, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 0x08, 0x09,
    0x11, 0x17, 0x05, 0x12, 0x14, 0x19, 0x15, 0x09, 0x0f, 0x10, 0x5b, 0x5d, 0x0a, 0x00, 0x01, 0x13,
    0x04, 0x06, 0x07, 0x08, 0x0a, 0x0b, 0x0c, 0x3b, 0x27, 0x60, 0x00, 0x5c, 0x1a, 0x18, 0x03, 0x16,
    0x02, 0x0e, 0x0d, 0x2c, 0x2e, 0x2f, 0x00, 0x2a, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2d, 0x00, 0x00, 0x00, 0x2b, 0x00,
};
static constexpr uint8_t scan_code_map[]{
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1c, 0x1d, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x35, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47, 0x48, 0x49, 0x00, 0x4b, 0x00, 0x4d, 0x00, 0x4f,
    0x50, 0x51, 0x52, 0x53, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xdb, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static constexpr uint8_t num_lock_map[]{
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x09, 0x0a, 0x00, 0x05, 0x06, 0x07, 0x00, 0x02,
    0x03, 0x04, 0x0b, 0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1c, 0x1d, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x35, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47, 0x48, 0x49, 0x00, 0x4b, 0x00, 0x4d, 0x00, 0x4f,
    0x50, 0x51, 0x52, 0x53, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xdb, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static bool ready;

static void KbdStageByte(uint8_t raw_byte);
static uint64_t KbdBuildSC(uint8_t raw_byte, uint8_t &last_raw_byte,
                           uint64_t last_sc, bool in_irq);

bool KbdCmdSend(uint16_t port, uint8_t value)
{
  auto start = GetTSC();
  auto timeout = uint64_t(cnts.time_stamp_freq) / 8;
  do {
    if (!(InU8(KBD_CTRL) & 2)) {
      OutU8(port, value);
      return true;
    }
  } while (GetTSC() - start < timeout);
  return false;
}

bool KbdCmdRead(uint8_t &value, bool auxiliary)
{
  auto start = GetTSC();
  auto timeout = uint64_t(cnts.time_stamp_freq) / 8;
  do {
    auto status = InU8(KBD_CTRL);
    if (status & 1) {
      value = InU8(KBD_PORT);
      bool is_aux = status & 0x20;
      if (is_aux == auxiliary)
        return true;
      if (is_aux)
        MsHardStageByte(value);
      else
        KbdStageByte(value);
    }
  } while (GetTSC() - start < timeout);
  return false;
}

static void KbdStageByte(uint8_t raw_byte)
{
  auto now = GetTSC();
  auto &packet = *kbd.fifo;
  if (now - uint64_t(kbd.timestamp) > uint64_t(cnts.time_stamp_freq) / 8)
    packet.out_ptr = packet.in_ptr;
  kbd.timestamp = now;
  static uint8_t last_raw_byte;
  static uint64_t last_sc;
  last_sc = KbdBuildSC(raw_byte, last_raw_byte, last_sc, true);
  bool first = !FifoCnt(packet);
  FifoIns(packet, raw_byte);
  if (first && raw_byte == 0xE0)
    return;
  auto &raw = *kbd.fifo2;
  bool space = raw.mask - FifoCnt(raw) >= FifoCnt(packet);
  while (FifoRem(packet, raw_byte))
    if (space)
      FifoIns(raw, raw_byte);
}

static bool KbdKeyCmd(uint8_t value, bool report_ack = false)
{
  for (unsigned retry = 0; retry < 3 && KbdCmdSend(KBD_PORT, value); ++retry) {
    auto start = GetTSC();
    auto timeout = uint64_t(cnts.time_stamp_freq) / 8;
    uint8_t reply;
    while (GetTSC() - start < timeout && KbdCmdRead(reply)) {
      if (reply == 0xFA) {
        if (report_ack)
          KbdStageByte(reply);
        return true;
      }
      if (reply == 0xFE)
        break;
      KbdStageByte(reply);
    }
  }
  return false;
}

static void KbdLEDsSet(uint32_t sc, bool report_ack)
{
  uint8_t state = (sc >> 14) & 1;
  state |= (sc >> 12) & 2;
  state |= (sc >> 10) & 4;
  if (KbdKeyCmd(0xED, report_ack))
    KbdKeyCmd(state, report_ack);
}

extern "C" void KbdTypeMaticCpp(uint8_t delay)
{
  if (!ready)
    return;
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  if (KbdKeyCmd(0xF3, true))
    KbdKeyCmd(delay, true);
  SetRFlags(flags);
}

extern "C" int64_t Char2ScanCodeCpp(int64_t ch, int64_t sc_flags)
{
  if (sc_flags) {
    const auto *table = NORMAL_KEY_SCAN_DECODE_TABLE;
    if ((sc_flags & SCF_CTRL) || ch < 26)
      table = CTRL_KEY_SCAN_DECODE_TABLE;
    else if (bool(sc_flags & SCF_CAPS) !=
             (bool(sc_flags & SCF_SHIFT) || ('A' <= ch && ch <= 'Z')))
      table = SHIFT_KEY_SCAN_DECODE_TABLE;
    for (int64_t i = 0; i < 0x50; ++i)
      if (table[i] == ch)
        return i | sc_flags;
    return sc_flags;
  }
  const uint8_t *tables[]{NORMAL_KEY_SCAN_DECODE_TABLE,
                          SHIFT_KEY_SCAN_DECODE_TABLE,
                          CTRL_KEY_SCAN_DECODE_TABLE};
  constexpr uint32_t flags[]{0, SCF_SHIFT, SCF_CTRL};
  for (unsigned t = 0; t < 3; ++t)
    for (int64_t i = 0; i < 0x50; ++i)
      if (tables[t][i] == ch)
        return i | flags[t];
  return 0;
}

extern "C" uint8_t ScanCode2CharCpp(int64_t sc)
{
  if (sc & SCF_E0_PREFIX)
    return 0;
  auto *table = NORMAL_KEY_SCAN_DECODE_TABLE;
  if (sc & SCF_CTRL)
    table = CTRL_KEY_SCAN_DECODE_TABLE;
  else if (bool(sc & SCF_SHIFT) != bool(sc & SCF_CAPS))
    table = SHIFT_KEY_SCAN_DECODE_TABLE;
  auto code = sc & 0x7F;
  return code < 0x50 ? table[code] : 0;
}

extern "C" char *Char2KeyNameCpp(int64_t ch, uint8_t include_ctrl)
{
  char buf[16]{};
  const char *name = buf;
  if (0 <= ch && ch <= ' ') {
    switch (ch) {
    case '\n': name = "ENTER"; break;
    case CH_BACKSPACE: name = "BACKSPACE"; break;
    case '\t': name = "TAB"; break;
    case CH_ESC: name = "ESC"; break;
    case CH_SHIFT_ESC: name = "SHIFT_ESC"; break;
    case 0:
    case 29:
    case 30: break;
    case CH_SHIFT_SPACE: name = "SHIFT_SPACE"; break;
    case ' ': name = "SPACE"; break;
    default:
      if (include_ctrl)
        StrCpyCpp(buf, "CTRL ");
      buf[StrLen(buf)] = ch - 1 + 'a';
      break;
    }
  } else if (' ' < ch && ch <= UINT8_MAX &&
             (char_bmp_printable[ch / 32] & (1U << (ch % 32)))) {
    buf[0] = ch;
  }
  return StrNew(name, CurrentTask()->data_heap);
}

extern "C" char *ScanCode2KeyNameCpp(int64_t sc)
{
  char buf[32]{};
  auto append = [&](const char *text) { StrCpyCpp(buf + StrLen(buf), text); };
  if (sc & SCF_CTRL)
    append("CTRL ");
  if (sc & SCF_ALT)
    append("ALT ");
  if (sc & SCF_SHIFT)
    append("SHIFT ");
  if (sc & SCF_NO_SHIFT)
    append("      ");

  if (auto ch = ScanCode2CharCpp(sc & 255)) {
    auto *st = Char2KeyNameCpp(ch, false);
    append(st);
    Free(st);
  } else {
    constexpr struct
    {
      uint8_t code;
      const char *name;
    } keys[]{
        {0x0E, "BACK"},
        {SC_CAPS, "CAPS"},
        {SC_NUM, "NUM"},
        {SC_SCROLL, "SCROLL"},
        {SC_CURSOR_UP, "UP"},
        {SC_CURSOR_DOWN, "DOWN"},
        {SC_CURSOR_LEFT, "LEFT"},
        {SC_CURSOR_RIGHT, "RIGHT"},
        {SC_PAGE_UP, "PAGE_UP"},
        {SC_PAGE_DOWN, "PAGE_DOWN"},
        {SC_HOME, "HOME"},
        {SC_END, "END"},
        {SC_INS, "INS"},
        {SC_DELETE, "DELETE"},
        {0x3B, "F1"},
        {0x3C, "F2"},
        {0x3D, "F3"},
        {0x3E, "F4"},
        {0x3F, "F5"},
        {0x40, "F6"},
        {0x41, "F7"},
        {0x42, "F8"},
        {0x43, "F9"},
        {0x44, "F10"},
        {0x57, "F11"},
        {0x58, "F12"},
        {SC_GUI, "WINDOWS"},
        {SC_PRTSCRN1, "PRTSCRN1"},
        {0xB7, "PRTSCRN2"},
    };
    for (const auto &key : keys)
      if (key.code == (sc & 255)) {
        append(key.name);
        break;
      }
  }
  return StrNew(buf, CurrentTask()->data_heap);
}

static bool KbdCtrlAltDown(uint64_t sc)
{
  return (sc & (SCF_KEY_UP | SCF_CTRL | SCF_ALT)) == (SCF_CTRL | SCF_ALT);
}

static uint64_t KbdBuildSC(uint8_t raw_byte, uint8_t &last_raw_byte,
                           uint64_t last_sc, bool in_irq)
{
  if (raw_byte == 0xE0) {
    last_raw_byte = raw_byte;
    return last_sc & ~uint64_t{0x1FF};
  }
  uint32_t sc = (raw_byte & 0x7F) | ((raw_byte & 0x80) ? SCF_KEY_UP : 0);
  if (last_raw_byte == 0xE0)
    sc |= SCF_E0_PREFIX;
  last_raw_byte = raw_byte;

  auto sc_raw = sc;
  auto flags = uint32_t(last_sc) & ~0x1FFu;
  auto map = flags & SCF_NUM ? num_lock_map : scan_code_map;
  if (auto mapped = map[uint8_t(sc)])
    sc = (sc & ~0xFFu) | mapped;

  auto code = uint8_t(sc);
  auto new_key = SCF_NEW_KEY;
  bool set_leds = false;
  if (sc & SCF_KEY_UP) {
    switch (code) {
      case SC_SHIFT: flags &= ~SCF_SHIFT; break;
      case SC_CTRL: flags &= ~SCF_CTRL; break;
      case SC_ALT: flags &= ~SCF_ALT; break;
      case SC_DELETE: flags &= ~SCF_DELETE; break;
      case SC_INS: flags &= ~SCF_INS; break;
      case SC_CAPS: flags ^= SCF_CAPS; set_leds = true; break;
      case SC_NUM: flags ^= SCF_NUM; set_leds = true; break;
      case SC_SCROLL: flags ^= SCF_SCROLL; set_leds = true; break;
    }
  } else {
    switch (code) {
      case SC_SHIFT:
        if (flags & SCF_SHIFT)
          new_key = 0;
        flags |= SCF_SHIFT;
        break;
      case SC_CTRL:
        if (flags & SCF_CTRL)
          new_key = 0;
        flags |= SCF_CTRL;
        break;
      case SC_ALT:
        if (flags & SCF_ALT)
          new_key = 0;
        flags |= SCF_ALT;
        break;
      case SC_DELETE: flags |= SCF_DELETE; break;
      case SC_INS: flags |= SCF_INS; break;
    }
    if ((flags & (SCF_CTRL | SCF_ALT)) == (SCF_CTRL | SCF_ALT)) {
      auto ch = ScanCode2CharCpp(code);
      if (code == SC_ESC || code == SC_TAB || ('a' <= ch && ch <= 'z'))
        new_key = 0;
    }
  }
  flags |= new_key;
  const auto result = uint64_t(flags | sc) | (uint64_t(flags | sc_raw) << 32);
  if (in_irq && KbdCtrlAltDown(result))
    KbdCtrlAltKey(result, true);
  if (set_leds && !in_irq)
    KbdLEDsSet(flags, true);
  return result;
}

void Ps2PktRead(uintptr_t **ret_addr)
{
  auto status = InU8(KBD_CTRL);
  if (status & 1) {
    auto raw_byte = InU8(KBD_PORT);
    if (status & 0x20)
      MsHardStageByte(raw_byte);
    else {
      auto **previous = keydev.ctrl_alt_ret_addr;
      keydev.ctrl_alt_ret_addr = ret_addr;
      KbdStageByte(raw_byte);
      keydev.ctrl_alt_ret_addr = previous;
    }
  }
}

extern "C" void IRQKbd();
extern "C" void IRQKbdCpp(uintptr_t **ret_addr)
{
  OutU8(0x20, 0x20);
  kbd.irqs_working = true;
  Ps2PktRead(ret_addr);
}

bool KbdInit()
{
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  uint8_t config;
  bool okay = KbdCmdSend(KBD_CTRL, 0xA7) && KbdCmdSend(KBD_CTRL, 0xAD);
  if (okay) {
    for (unsigned i = 0; i < 32 && (InU8(KBD_CTRL) & 1); ++i)
      InU8(KBD_PORT);
    okay = KbdCmdSend(KBD_CTRL, 0x20) && KbdCmdRead(config) &&
           KbdCmdSend(KBD_CTRL, 0x60) &&
           KbdCmdSend(KBD_PORT, (config | 0x41) & ~2) &&
           KbdCmdSend(KBD_CTRL, 0xAE) && KbdKeyCmd(0xF0) &&
           KbdKeyCmd(0x02) && KbdKeyCmd(0xF4);
  }
  if (okay) {
    KbdLEDsSet(0, false);
    IntEntrySet(I_KBD, IRQKbd);
    ready = true;
    OutU8(0x21, InU8(0x21) & ~2);
  }
  SetRFlags(flags);
  return okay;
}

static bool KbdHndlr(bool dispatch_callbacks)
{
  static uint8_t last_raw_byte;
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  uint8_t raw_byte;
  if (!FifoRem(*kbd.fifo2, raw_byte)) {
    SetRFlags(flags);
    return false;
  }
  auto sc = KbdBuildSC(raw_byte, last_raw_byte, kbd.scan_code, false);
  if (raw_byte == 0xE0 && FifoRem(*kbd.fifo2, raw_byte))
    sc = KbdBuildSC(raw_byte, last_raw_byte, sc, false);
  if (dispatch_callbacks && KbdCtrlAltDown(sc)) {
    // Task callbacks can sleep or yield.
    SetRFlags(flags);
    KbdCtrlAltKey(sc, false);
    asm volatile("cli" : : : "memory");
  }
  if (sc & SCF_NEW_KEY) {
    kbd.new_key_timestamp = kbd.timestamp;
    sc &= ~(uint64_t{SCF_NEW_KEY} | (uint64_t{SCF_NEW_KEY} << 32));
    FifoIns(*kbd.scan_code_fifo, int64_t(sc));
    ++kbd.cnt;
    unsigned code = uint8_t(sc), raw = uint8_t(sc >> 32);
    if (!(sc & SCF_KEY_UP)) {
      kbd.last_down_scan_code = sc;
      kbd.down_bitmap[code / 32] |= 1U << (code % 32);
      kbd.down_bitmap2[raw / 32] |= 1U << (raw % 32);
    } else {
      kbd.down_bitmap[code / 32] &= ~(1U << (code % 32));
      kbd.down_bitmap2[raw / 32] &= ~(1U << (raw % 32));
    }
  }
  kbd.scan_code = sc;
  SetRFlags(flags);
  return true;
}

void KbdInputService(bool dispatch_callbacks)
{
  if (kbd.fifo2)
    while (KbdHndlr(dispatch_callbacks)) {
    }
}

extern "C" int64_t KbdMsgsQue()
{
  int64_t msg_code = MSG_NULL;
  if (auto *focus = sys_focus_task; focus && kbd.scan_code_fifo) {
    int64_t sc;
    while (FifoRem(*kbd.scan_code_fifo, sc)) {
      msg_code = sc & SCF_KEY_UP ? MSG_KEY_UP : MSG_KEY_DOWN;
      TaskMsgCpp(focus, nullptr, msg_code, ScanCode2CharCpp(sc), sc, 0);
    }
  }
  return msg_code;
}

extern "C" int64_t KbdMsEvtTimeCpp()
{
  if (ms_hard.timestamp > kbd.timestamp)
    return ms_hard.timestamp;
  return kbd.new_key_timestamp;
}

extern "C" void KbdMsService()
{
  if (!kbd.fifo2)
    return;
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  if (!sys_winmgr_task)
    KbdInputService(false);
  MsHardHndlr();
  WinMsInput();
  // Capture menu and grab gestures before queuing application input.
  if (WinMenuInput() || WinGrabScrollInput())
    kbd.scan_code_fifo->out_ptr = kbd.scan_code_fifo->in_ptr;
  else
    KbdMsgsQue();
  WinQueIPMsgs(true);
  SetRFlags(flags);
}

void KbdPoll()
{
  auto flags = GetRFlags();
  asm volatile("cli" : : : "memory");
  if (ready || ms_hard.installed)
    while (InU8(KBD_CTRL) & 1)
      Ps2PktRead();
  KbdInputService(true);
  KbdMsService();
  SetRFlags(flags);
}
