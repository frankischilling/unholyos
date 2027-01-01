#include <array>
#include <cinttypes>
#include <cstddef>
#include <cstdint>
#include <cstdio>

// StrA.asm also contains raw output entries. These test-only stubs satisfy
// their relocations. This executable only exercises string operations.
extern "C" void PutHexHC()
{
}
extern "C" void PutCharsHC()
{
}
extern "C" void PutSHC()
{
}

struct Result
{
  int64_t value;
  uint64_t rbx, after, before, rdi, rsi;
};

static_assert(sizeof(Result) == 48);
static_assert(offsetof(Result, value) == 0);
static_assert(offsetof(Result, rbx) == 8);
static_assert(offsetof(Result, after) == 16);
static_assert(offsetof(Result, before) == 24);
static_assert(offsetof(Result, rdi) == 32);
static_assert(offsetof(Result, rsi) == 40);

extern "C" void CheckCompare(Result *, uint64_t, const char *, const char *,
                             int64_t);
extern "C" uint64_t CheckUpper(uint64_t);
extern "C" void CheckRawString(Result *, uint64_t, const char *, const char *);
extern "C" void StrCpyCpp(char *, const char *);

asm(R"(
.intel_syntax noprefix
.text
.global CheckCompare
.type CheckCompare,@function
CheckCompare:
  PUSH RBP
  MOV RBP,RSP
  PUSH RBX
  PUSH R12
  PUSH R13
  PUSH R14
  PUSH R15
  SUB RSP,8
  MOV R12,RDI
  MOV R13,RSI
  MOV RDI,RDX
  MOV RSI,RCX
  MOV RDX,R8
  MOV RBX,0x1122334455667788
  MOV R14,RSP
  TEST R13,R13
  JZ .LCheckICmp
  CMP R13,1
  JE .LCheckNCmp
  CMP R13,3
  JE .LCheckCmp
  CMP R13,4
  JE .LCheckIMatch
  CALL StrNICmpCpp
  JMP .LCheckDone
.LCheckNCmp:
  CALL StrNCmpCpp
  JMP .LCheckDone
.LCheckICmp:
  CALL StrICmpCpp
  JMP .LCheckDone
.LCheckCmp:
  CALL StrCmpCpp
  JMP .LCheckDone
.LCheckIMatch:
  CALL StrIMatchCpp
.LCheckDone:
  MOV [R12],RAX
  MOV [R12+8],RBX
  MOV [R12+16],RSP
  MOV [R12+24],R14
  MOV RSP,R14
  ADD RSP,8
  POP R15
  POP R14
  POP R13
  POP R12
  POP RBX
  POP RBP
  RET
.size CheckCompare,.-CheckCompare
.global CheckRawString
.type CheckRawString,@function
CheckRawString:
  PUSH RBP
  MOV RBP,RSP
  PUSH RBX
  PUSH R12
  PUSH R13
  PUSH R14
  MOV R12,RDI
  MOV R13,RSI
  MOV R14,RSP
  PUSH RCX
  PUSH RDX
  MOV RDI,0x123456789ABCDEF0
  MOV RSI,0xFEDCBA9876543210
  MOV RBX,0x1122334455667788
  TEST R13,R13
  JZ .LRawCopy
  CMP R13,1
  JE .LRawCmp
  CALL _STRIMATCH
  JMP .LRawDone
.LRawCopy:
  CALL _STRCPY
  JMP .LRawDone
.LRawCmp:
  CALL _STRCMP
.LRawDone:
  MOV [R12],RAX
  MOV [R12+8],RBX
  MOV [R12+16],RSP
  MOV [R12+24],R14
  MOV [R12+32],RDI
  MOV [R12+40],RSI
  MOV RSP,R14
  POP R14
  POP R13
  POP R12
  POP RBX
  POP RBP
  RET
.size CheckRawString,.-CheckRawString
.global CheckUpper
.type CheckUpper,@function
CheckUpper:
  SUB RSP,8
  MOV RAX,RDI
  CALL TO_UPPER
  ADD RSP,8
  RET
.size CheckUpper,.-CheckUpper
.att_syntax prefix
)");

int main()
{
  struct Case
  {
    const char *a, *b;
    int64_t n, i, c, ni;
  };
  const Case cases[]{
      {"", "", 0, 0, 0, 0},
      {"", "a", 3, -1, -1, -1},
      {"a", "", 3, 1, 1, 1},
      {"TempleOS", "tEMPLEos", 8, 0, -1, 0},
      {"a", "B", 1, -1, 1, -1},
      {"[", "`", 1, -1, -1, -1},
      {"Z", "[", 1, -1, -1, -1},
      {"`", "a", 1, 1, -1, 1},
      {"abc", "aBc", 3, 0, 1, 0},
      {"abc", "abd", 2, -1, 0, 0},
      {"abc", "abd", 3, -1, -1, -1},
      {"ab", "abc", 3, -1, -1, -1},
      {"Same", "sAME", -1, 0, -1, 0},
      {"abc", "ABD", -1, -1, 1, -1},
      {"abc", "ABC", INT64_MIN, 0, 1, 0},
      {"ab\0x", "ab\0y", 9, 0, 0, 0},
      {"aab", "ab", 3, -1, -1, -1},
      {"\x80", "\xFF", 1, -1, -1, -1},
      {"\xE0", "\xC0", -1, 1, 1, 1},
  };
  uint64_t calls = 0, bad = 0;
  auto run = [&](uint64_t which, const char *a, const char *b, int64_t n) {
    Result r{};
    CheckCompare(&r, which, a, b, n);
    calls++;
    if (r.rbx != 0x1122334455667788 || r.after != r.before) {
      std::printf("ABI failure: selector=%" PRIu64 " rbx=%016" PRIX64
                  " stack=%" PRId64 "\n",
                  which, r.rbx, int64_t(r.after - r.before));
      bad++;
    }
    return r.value;
  };
  for (const auto &c : cases) {
    bad += run(0, c.a, c.b, c.n) != c.i;
    bad += run(1, c.a, c.b, c.n) != c.c;
    bad += run(2, c.a, c.b, c.n) != c.ni;
  }
  auto raw = [&](uint64_t which, const char *a, const char *b) {
    Result r{};
    CheckRawString(&r, which, a, b);
    calls++;
    if (r.after != r.before || r.rdi != 0x123456789ABCDEF0 ||
        r.rsi != 0xFEDCBA9876543210) {
      std::printf("Raw string ABI failure: selector=%" PRIu64 "\n", which);
      bad++;
    }
    return r;
  };
  for (const auto &c : cases) {
    const auto r = raw(1, c.a, c.b);
    bad += r.value != run(3, c.a, c.b, 0);
    bad += r.rbx != 0x1122334455667788;
  }
  char copied[8] = "guard";
  raw(0, copied, "AB");
  bad += copied[0] != 'A' || copied[1] != 'B' || copied[2] ||
         copied[3] != 'r';
  raw(0, copied, nullptr);
  bad += copied[0] != 0 || copied[1] != 'B';
  raw(0, nullptr, nullptr);
  StrCpyCpp(copied, "ABCDE");
  StrCpyCpp(copied, copied + 2);
  bad += copied[0] != 'C' || copied[1] != 'D' || copied[2] != 'E' ||
         copied[3] != 0;
  StrCpyCpp(nullptr, nullptr);
  StrCpyCpp(nullptr, "text");
  StrCpyCpp(copied, nullptr);
  bad += copied[0] != 0 || copied[1] != 'D';
  // Compare the entire buffer, including bytes outside the copy.
  for (size_t n = 0; n <= 256; n++)
    for (size_t offset = 0; offset < 8; offset++) {
      std::array<char, 280> direct;
      direct.fill(char(0xA5));
      for (size_t i = 0; i < n; i++)
        direct[1 + offset + i] = char(i % 255 + 1);
      direct[1 + offset + n] = 0;
      auto native = direct;
      raw(0, direct.data() + 1, direct.data() + 1 + offset);
      StrCpyCpp(native.data() + 1, native.data() + 1 + offset);
      bad += native != direct;
    }
  const char match[] = "aaB";
  auto r = raw(2, "AB", match);
  bad += r.value != reinterpret_cast<int64_t>(match + 1);
  // The pinned raw entry uses BL for the uppercased needle byte.
  bad += r.rbx != 0x1122334455667742;
  bad += run(4, "AB", match, 0) != reinterpret_cast<int64_t>(match + 1);
  bad += raw(2, "", match).value != reinterpret_cast<int64_t>(match);
  bad += raw(2, "X", match).value != 0;
  bad += raw(2, nullptr, match).value != 0;
  bad += raw(2, "AB", nullptr).value != 0;
  bad += run(4, "AB", nullptr, 0) != 0;
  bad += run(4, nullptr, match, 0) != 0;
  // Try every pair in both the first-byte scan and the suffix comparison.
  for (unsigned i=0;i<256;i++)
    for (unsigned j=0;j<256;j++) {
      const char a[]{'A',char(i),'Z',0}, b[]{'a',char(j),'z',0};
      for (unsigned pos=0;pos<2;pos++)
        bad += run(4,a+pos,b+pos,0)!=raw(2,a+pos,b+pos).value;
    }
  bad += run(1, nullptr, nullptr, 0) != 0;
  bad += run(2, nullptr, nullptr, 0) != 0;
  uint64_t hashes[3]{0xCBF29CE484222325, 0xCBF29CE484222325,
                     0xCBF29CE484222325};
  uint64_t upper_hash = 0xCBF29CE484222325;
  uint64_t cmp_hash = 0xCBF29CE484222325;
  char a[2]{}, b[2]{};
  for (unsigned i = 0; i < 256; i++) {
    a[0] = i;
    for (unsigned j = 0; j < 256; j++) {
      b[0] = j;
      for (unsigned k = 0; k < 3; k++)
        hashes[k] = (hashes[k] ^ uint64_t(run(k, a, b, 1) + 1)) * 0x100000001B3;
      const auto cmp = raw(1, a, b);
      bad += cmp.rbx != 0x1122334455667788;
      bad += cmp.value != run(3, a, b, 0);
      cmp_hash = (cmp_hash ^ uint64_t(cmp.value + 1)) * 0x100000001B3;
    }
    uint64_t input = 0x123456789ABCDE00 | i;
    uint64_t expected = input - (i >= 'a' && i <= 'z' ? 0x20 : 0);
    uint64_t value = CheckUpper(input);
    bad += value != expected;
    upper_hash = (upper_hash ^ value) * 0x100000001B3;
  }
  // StringCompareProbe.HC produced these hashes in the reference guest.
  bad += hashes[0] != 0x562AF89B93749399;
  bad += hashes[1] != 0xE94E7B76B0C5E825;
  bad += cmp_hash != hashes[1];
  bad += hashes[2] != 0x562AF89B93749399;
  bad += upper_hash != 0xED25B86AE3E78265;
  std::printf("SC bytes %016" PRIX64 " %016" PRIX64 " %016" PRIX64 "\n",
              hashes[0], hashes[1], hashes[2]);
  std::printf("SC upper %016" PRIX64 "\n", upper_hash);
  std::printf("ABI calls=%" PRIu64 " upper=256 failures=%" PRIu64 "\n", calls,
              bad);
  return bad ? 1 : 0;
}
