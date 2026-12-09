#include "DolDoc.hpp"

extern "C" int64_t HashDefineLstAddCpp(const char *dname,int64_t type,
                                       CHashTable *table);

bool DocInit()
{
  constexpr const char *commands =
      "TX\0CR\0SR\0TB\0PB\0CU\0MK\0PT\0CL\0PL\0LM\0RM\0HD\0FO\0ID\0FG\0"
      "BG\0FD\0BD\0WW\0HL\0BK\0IV\0UL\0SX\0SY\0CM\0AN\0LK\0BT\0"
      "DA\0CB\0LS\0MA\0MU\0HX\0TR\0SP\0IB\0IS\0SO\0HC\0ER\0";
  constexpr const char *flags =
      "T\0LEN\0A\0D\0HTML\0LE\0LM\0RE\0RM\0BI\0BP\0RT\0SX\0SY\0SCX\0U\0"
      "LC\0LIS\0RC\0RIS\0LX\0CX\0RX\0TY\0CY\0BY\0"
      "HL\0WW\0BK\0IV\0SEL\0UL\0"
      "TC\0PRY\0MRX\0WR\0L\0X\0Q\0FST\0B\0S\0BD\0C\0CA\0RD\0UD\0P\0M\0"
      "TRM\0Z\0H\0TR\0LS\0SK\0PU\0SIF\0FS\0NC\0DD\0DL\0DRT\0";
  constexpr const char *links =
      "FI\0FA\0FF\0FL\0MN\0PI\0PF\0PL\0BF\0DN\0HI\0AD\0AI\0AA\0AF\0AL\0";
  if (!DefineLstLoadCpp("ST_DOC_CMDS", commands, nullptr) ||
      !DefineLstLoadCpp("ST_DOC_FLAGS", flags, nullptr) ||
      !DefineLstLoadCpp("ST_LINK_TYPES", links, nullptr) ||
      !DefineLstLoadCpp("DD_OS_NAME_VERSION", "UnholyOS\0", nullptr))
    return false;
  auto *hash=HashTableNew(512,CurrentTask()->data_heap);
  if (!hash)
    return false;
  if (HashDefineLstAddCpp("ST_DOC_CMDS",1,hash)!=DOCT_TYPES_NUM ||
      HashDefineLstAddCpp("ST_DOC_FLAGS",2,hash)!=62 ||
      HashDefineLstAddCpp("ST_COLORS",4,hash)!=16) {
    HashTableDelCpp(hash);
    return false;
  }
  doldoc.hash=hash;
  DocInitDefaults();
  doldoc.type_flags_chk_dup[0]=
      1ull<<DOCT_LEFT_MARGIN | 1ull<<DOCT_RIGHT_MARGIN |
      1ull<<DOCT_HEADER | 1ull<<DOCT_FOOTER |
      1ull<<DOCT_FOREGROUND | 1ull<<DOCT_BACKGROUND |
      1ull<<DOCT_DFT_FOREGROUND | 1ull<<DOCT_DFT_BACKGROUND |
      1ull<<DOCT_WORD_WRAP | 1ull<<DOCT_HIGHLIGHT |
      1ull<<DOCT_BLINK | 1ull<<DOCT_INVERT | 1ull<<DOCT_UNDERLINE |
      1ull<<DOCT_SHIFTED_X | 1ull<<DOCT_SHIFTED_Y;
  doldoc.type_flags_nontag_invis[0]=doldoc.type_flags_chk_dup[0] |
      1ull<<DOCT_PMT | 1ull<<DOCT_PAGE_LEN | 1ull<<DOCT_INDENT | 1ull<<DOCT_SPRITE;
  doldoc.type_flags_data[0]=1ull<<DOCT_DATA | 1ull<<DOCT_HEX_ED | 1ull<<DOCT_CHECK_BOX;
  constexpr uint8_t scan_codes[]{
      SC_CURSOR_RIGHT, SC_CURSOR_LEFT, SC_CURSOR_UP, SC_CURSOR_DOWN,
      SC_PAGE_UP, SC_PAGE_DOWN, SC_ALT, SC_CTRL, SC_SHIFT, SC_CAPS,
      SC_NUM, SC_SCROLL, SC_HOME, SC_END, SC_GUI, SC_BACKSPACE};
  for (auto sc : scan_codes)
    doldoc.clean_scan_codes[sc / 64] |= 1ull << (sc % 64);
  return true;
}

bool DocCleanScanCode(uint8_t sc)
{
  return doldoc.clean_scan_codes[sc / 64] & (1ull << (sc % 64));
}
