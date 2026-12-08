#include "../ASnd.hpp"
#include "../../Kernel/KernelB.hpp"

#include <bit>

extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" void SndTaskEndCBHC();

static constexpr uint64_t F64(double value)
{
  return std::bit_cast<uint64_t>(value);
}

static int64_t ToI64(uint64_t value)
{
  return F64ToI64(value, 0x0C00);
}

CMusicGlbls music{nullptr, nullptr, 4, F64(1.0), {0, 2, 3, 5, 7, 8, 10},
                  false, 4, 4, F64(2.5), F64(0.9), 0, 0, 0, 0};

static_assert(offsetof(CCntsGlbls,jiffies)==0);
extern "C" const uint64_t MusicJiffyRate=F64(JIFFY_FREQ);

static uint64_t MusicClockLock()
{
  auto flags=GetRFlags();
  asm volatile("cli" : : : "memory");
  if (__atomic_load_n(&mp_cnt,__ATOMIC_ACQUIRE)>1) {
    auto &sema=sys_semas[SEMA_TMBEAT].flags;
    asm volatile("jmp 2f; 1: pause; 2: lock btsq $0,%0; jc 1b"
                 : "+m"(sema) : : "cc","memory");
  }
  return flags;
}

static void MusicClockUnlock(uint64_t flags)
{
  auto &sema=sys_semas[SEMA_TMBEAT].flags;
  asm volatile("lock btrq $0,%0; pushq %1; popfq"
               : "+m"(sema) : "r"(flags) : "cc","memory");
}

extern "C" uint64_t MusicAdvanceBeat(uint64_t beat,uint64_t now,
                                    uint64_t last,uint64_t tempo);

extern "C" uint64_t BeatCpp()
{
  auto flags=MusicClockLock();
  auto cur_tM = tMCpp(), res = music.last_Beat;
  if (music.tempo)
    res=MusicAdvanceBeat(res,cur_tM,music.last_tM,music.tempo);
  music.last_tM = cur_tM;
  music.last_Beat = res;
  MusicClockUnlock(flags);
  return res;
}

static bool Digit(char ch)
{
  return ch >= '0' && ch <= '9';
}

extern "C" const char *MusicSetOctaveCpp(const char *st)
{
  while (Digit(*st))
    music.octave = *st++ - '0';
  return st;
}

extern "C" const char *MusicSetMeterCpp(const char *st)
{
  while (*st == 'M') {
    st++;
    if (Digit(*st))
      music.meter_top = *st++ - '0';
    if (*st == '/')
      st++;
    if (Digit(*st))
      music.meter_bottom = *st++ - '0';
  }
  return st;
}

extern "C" const char *MusicSetNoteLenCpp(const char *st)
{
  for (;; st++) {
    switch (*st) {
    case 'w': music.note_len = F64(4.0); break;
    case 'h': music.note_len = F64(2.0); break;
    case 'q': music.note_len = F64(1.0); break;
    case 'e': music.note_len = F64(0.5); break;
    // Adam/ASnd.HC's 0.25 literal rounds one binary64 step above C++'s.
    case 's': music.note_len = 0x3FD0000000000001; break;
    case 't':
      music.note_len = F64DivBits(F64MulBits(F64(2.0), music.note_len), F64(3.0));
      break;
    case '.':
      music.note_len = F64MulBits(F64(1.5), music.note_len);
      break;
    default: return st;
    }
  }
}

extern "C" int64_t Note2OnaCpp(int64_t note, int64_t octave)
{
  return static_cast<int8_t>((uint64_t(octave) + (note < 3)) * 12 + note);
}

extern "C" int64_t Ona2NoteCpp(int8_t ona)
{
  return ona % 12;
}

extern "C" int64_t Ona2OctaveCpp(int8_t ona)
{
  return ona / 12 - (ona % 12 < 3);
}

extern "C" void MusicNoteTicks(uint64_t note_len,uint64_t tempo,uint64_t stacatto,
                               int64_t rate,uint64_t *ticks);
extern "C" int64_t MusicNoteEnd(int64_t start,uint64_t interval);
extern "C" uint64_t MusicAddCorrection(uint64_t correction,uint64_t interval);

extern "C" void PlayCpp(const char *st, const char *words)
{
  int64_t i = 0;
  music.play_note_num = 0;
  while (*st) {
    int64_t timeout_val = cnts.jiffies;
    bool tie = false;
    const char *last_st;
    do {
      last_st = st;
      if (*st == '(') {
        tie = true;
        st++;
      } else {
        st = MusicSetMeterCpp(st);
        st = MusicSetOctaveCpp(st);
        st = MusicSetNoteLenCpp(st);
      }
    } while (last_st != st);
    if (!*st)
      break;
    int64_t note = *st++ - 'A', ona = 0;
    if (note >= 0 && note < 7) {
      note = music.note_map[note];
      int64_t octave = music.octave;
      if (*st == 'b') {
        if (--note == 2)
          octave--;
        st++;
      } else if (*st == '#') {
        if (++note == 3)
          octave++;
        st++;
      }
      ona = Note2OnaCpp(note, octave);
    }
    if (words) {
      auto *word = LstSub(i++, words);
      if (word && StrCmpCpp(reinterpret_cast<const uint8_t *>(word),
                           reinterpret_cast<const uint8_t *>(" "))) {
        uint64_t arg = reinterpret_cast<uintptr_t>(word);
        PrintCpp("%s", 1, &arg);
      }
    }
    uint64_t ticks[2];
    MusicNoteTicks(music.note_len,music.tempo,music.stacatto_factor,JIFFY_FREQ,ticks);
    const auto on=ticks[0],off=ticks[1];
    timeout_val = ToI64(F64AddBits(F64FromI64(timeout_val), on));
    auto timeout_val2=MusicNoteEnd(timeout_val,off);
    if (!music.mute)
      SndCpp(ona);
    SleepUntilCpp(timeout_val);
    music.tM_correction=MusicAddCorrection(music.tM_correction,on);
    if (!music.mute && !tie)
      SndCpp(0);
    SleepUntilCpp(timeout_val2);
    music.tM_correction=MusicAddCorrection(music.tM_correction,off);
    music.play_note_num++;
  }
}

extern "C" void MusicSettingsRstCpp()
{
  music.play_note_num = 0;
  music.stacatto_factor = F64(0.9);
  music.tempo = F64(2.5);
  music.octave = 4;
  music.note_len = F64(1.0);
  music.meter_top = music.meter_bottom = 4;
  SndRstCpp();
  auto flags=MusicClockLock();
  music.last_tM = tMCpp();
  music.last_Beat = 0;
  MusicClockUnlock(flags);
}

extern "C" [[noreturn]] void CurSongTaskCpp()
{
  auto *task = CurrentTask();
  task->task_end_cb = SndTaskEndCBHC;
  for (;;) {
    // A refresh may replace the score while Play sleeps between notes.
    auto *song =
        music.cur_song ? StrNew(music.cur_song, task->data_heap) : nullptr;
    if (song) {
      PlayCpp(song, nullptr);
      Free(song);
      if (music.play_note_num)
        continue;
    }
    SleepCpp(1);
  }
}
