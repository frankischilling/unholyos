#include "../Kernel/KernelA.UHPP"

#include <cinttypes>
#include <cstdio>

extern "C" int64_t Bcd2BinCpp(uint64_t value);
extern "C" uint64_t Struct2DateCpp(const CDateStruct *ds);
extern "C" void Date2StructCpp(CDateStruct *ds, uint64_t bits);
extern "C" int64_t YearStartDateCpp(int64_t year);
extern "C" int64_t DayOfWeekCpp(int64_t date);
extern "C" int64_t FirstDayOfMonCpp(int64_t date);
extern "C" int64_t LastDayOfMonCpp(int64_t date);
extern "C" int64_t FirstDayOfYearCpp(int64_t date);
extern "C" int64_t LastDayOfYearCpp(int64_t date);

int main()
{
  int failures = 0;
  auto check = [&](bool ok, const char *name) {
    if (!ok) {
      std::printf("KDate failure: %s\n", name);
      failures++;
    }
  };

  // The pinned Bcd2Bin reads all sixteen nibbles, including leading zeros.
  check(Bcd2BinCpp(0) == 0, "BCD zero");
  check(Bcd2BinCpp(0x0000000000000059) == 59, "BCD seconds");
  check(Bcd2BinCpp(0x0000000000002024) == 2024, "BCD year");
  check(Bcd2BinCpp(0x1234567890123456ULL) == 1234567890123456LL,
        "BCD sixteen digits");
  check(Bcd2BinCpp(0x000000000000000A) == 10, "BCD nondecimal nibble");

  check(YearStartDateCpp(2024) - YearStartDateCpp(2023) == 365,
        "2023 common year");
  check(YearStartDateCpp(2025) - YearStartDateCpp(2024) == 366,
        "2024 leap year");
  check(YearStartDateCpp(4001) - YearStartDateCpp(4000) == 365,
        "TempleOS 4000 year exception");
  check(DayOfWeekCpp(-1) == 6 && DayOfWeekCpp(-7) == 0 &&
            DayOfWeekCpp(0) == 0 && DayOfWeekCpp(8) == 1,
        "negative weekday wrapping");

  CDateStruct ds{};
  ds.year = 2024;
  ds.mon = 2;
  ds.day_of_mon = 29;
  ds.hour = 1;
  ds.min = 23;
  ds.sec = 45;
  ds.sec100 = 67;
  ds.sec10000 = 89;
  uint64_t date = Struct2DateCpp(&ds);
  check(int32_t(date >> 32) == YearStartDateCpp(2024) + 59,
        "leap day date encoding");
  CDateStruct decoded{};
  Date2StructCpp(&decoded, date);
  check(decoded.year == ds.year && decoded.mon == ds.mon &&
            decoded.day_of_mon == ds.day_of_mon && decoded.hour == ds.hour &&
            decoded.min == ds.min && decoded.sec == ds.sec &&
            decoded.sec100 == ds.sec100 &&
            decoded.sec10000 == ds.sec10000,
        "date fractional round trip");
  check(decoded.day_of_week == DayOfWeekCpp(decoded.day_of_mon - 1 +
                                              YearStartDateCpp(2024) + 31),
        "weekday in decoded record");

  int64_t leap = YearStartDateCpp(2024) + 59;
  check(FirstDayOfMonCpp(leap) == YearStartDateCpp(2024) + 31,
        "February first");
  check(LastDayOfMonCpp(leap) == leap, "February leap month end");
  check(FirstDayOfYearCpp(leap) == YearStartDateCpp(2024),
        "year beginning");
  check(LastDayOfYearCpp(leap) == YearStartDateCpp(2025) - 1,
        "year ending");

  ds = {};
  ds.year = 2023;
  ds.day_of_mon = 5;
  ds.hour = 6;
  auto zero_mon = DateFromBits(Struct2DateCpp(&ds));
  check(zero_mon.date == YearStartDateCpp(2023) + 4 &&
            zero_mon.time == 0x40000000,
        "reference common-year month zero");
  ds.year = 2024;
  zero_mon = DateFromBits(Struct2DateCpp(&ds));
  check(zero_mon.date == YearStartDateCpp(2024) + 338 &&
            zero_mon.time == 0x40000000,
        "reference leap-year month zero");
  check(LastDayOfMonCpp(YearStartDateCpp(2023) + 334) ==
            YearStartDateCpp(2024) + 333 &&
            LastDayOfMonCpp(YearStartDateCpp(2024) + 335) ==
                YearStartDateCpp(2025) - 1,
        "reference December month boundary");

  std::printf("KDate checks: %s (%d failures)\n",
              failures ? "FAIL" : "PASS", failures);
  return failures ? 1 : 0;
}
