#include "../../Kernel/KernelB.hpp"
#include "../AMathODE.hpp"
#include "MakeSnd.hpp"

#include <bit>

static constexpr int64_t SNDFILE_SAMPLE_RATE = 8000,
                         SND_FILE_DATA_MAX = 0x7FFFFF00;

struct [[gnu::packed]] CFileSND
{
  uint32_t signature, offset, data_size, coding, sample_rate, channels;
  int16_t body[1];
};

static_assert(sizeof(CFileSND) == 26 && offsetof(CFileSND, body) == 24);

static constexpr uint64_t F64(double value)
{
  return std::bit_cast<uint64_t>(value);
}

static int64_t ToI64(uint64_t value)
{
  return F64ToI64(value, 0x0C00);
}

static uint64_t SndSampleTime(uint64_t tS)
{
  return F64MulBits(tS, F64(SNDFILE_SAMPLE_RATE));
}

class CSndQueueLock
{
public:
  CSndQueueLock()
  {
    // Snd may hold the semaphore in a preempted task.
    while (__atomic_fetch_or(&flags, 1, __ATOMIC_ACQUIRE) & 1)
      SleepCpp(0);
  }

  ~CSndQueueLock()
  {
    __atomic_fetch_and(&flags, ~uint64_t{1}, __ATOMIC_RELEASE);
  }

  CSndQueueLock(const CSndQueueLock &) = delete;
  CSndQueueLock &operator=(const CSndQueueLock &) = delete;

private:
  uint64_t &flags = sys_semas[SEMA_SND].flags;
};

extern "C" int64_t SndFileCreateCpp(const char *base_filename,
                                    uint64_t normalized_vol, uint64_t averaging,
                                    int64_t waveform, uint64_t reverb_delay,
                                    uint64_t reverb_intensity,
                                    uint64_t time_shift)
{
  auto &queue = scrncast.snd_head;
  CSndData head;
  int64_t cnt;
  {
    CSndQueueLock lock;
    __atomic_store_n(&scrncast.record, false, __ATOMIC_RELEASE);
    auto dt = F64SubBits(queue.last->tS, queue.next->tS);
    auto samples = ToI64(SndSampleTime(dt));
    if (samples <= 0 ||
        uint64_t(samples) >= (SIZE_MAX - offsetof(CFileSND, body)) / 2)
      return 0;
    cnt = samples + 1; // Terminator.
    head = queue;
    head.next->last = &head;
    head.last->next = &head;
    queue.next = queue.last = &queue;
  }

  auto *heap = CurrentTask()->data_heap;
  auto *name = base_filename ? StrNew(base_filename, heap) : nullptr;
  auto *data = CAlloc(offsetof(CFileSND, body) + cnt * sizeof(int16_t), heap);
  auto *swc = SndWaveCtrlNewCpp(SNDFILE_SAMPLE_RATE, 16, 1, nullptr);
  if (!name || !data || !swc) {
    {
      CSndQueueLock lock;
      head.last->next = queue.next;
      queue.next->last = head.last;
      head.next->last = &queue;
      queue.next = head.next;
    }
    Free(name);
    Free(data);
    SndWaveCtrlDelCpp(swc);
    return 0;
  }
  FileExtRemCpp(name, nullptr);

  auto *s = reinterpret_cast<CFileSND *>(data);
  auto *body = reinterpret_cast<int16_t *>(data + offsetof(CFileSND, body));
  s->signature = 0x646e732e;
  s->offset = __builtin_bswap32(offsetof(CFileSND, body));
  s->coding = __builtin_bswap32(3);
  s->sample_rate = __builtin_bswap32(SNDFILE_SAMPLE_RATE);
  s->channels = __builtin_bswap32(1);

  auto *d = head.next;
  if (F64AbsBits(time_shift)) {
    d->tS = F64SubBits(d->tS, time_shift);
    while (d->next != &head && F64CompareBits(d->next->tS, d->tS) < 0) {
      auto *d1 = d->next;
      QueRem(*d1);
      Free(d1);
    }
  }

  int64_t k = 0, i = ToI64(SndSampleTime(d->tS));
  while (d->next != &head) {
    auto *d1 = d->next;
    auto i1 = ToI64(SndSampleTime(d1->tS));
    if (i1 > i && k < cnt - 1) {
      // The file length is set before the first event is shifted.
      auto span = uint64_t(i1) - uint64_t(i);
      auto room = uint64_t(cnt - 1 - k);
      auto samples = static_cast<int64_t>(span < room ? span : room);
      SndWaveAddBufCpp(swc, reinterpret_cast<uint8_t *>(body + k), samples,
                       Ona2FreqCpp(d->ona), waveform, normalized_vol, F64(1.0),
                       F64(1.0));
      k += samples;
    }
    i = i1;
    QueRem(*d);
    Free(d);
    d = d1;
  }

  if (F64AbsBits(averaging)) {
    uint64_t avg = 0;
    for (i = 0; i < cnt - 1; i++) {
      // The reference's chained assignment stores the I64 conversion in avg.
      auto sample =
          ToI64(LowPass1Cpp(averaging, avg, F64FromI64(body[i]), F64(1.0)));
      avg = static_cast<uint64_t>(sample);
      body[i] = static_cast<int16_t>(sample);
    }
  }

  if (F64AbsBits(reverb_intensity)) {
    auto dt = SndSampleTime(reverb_delay);
    auto delay = ToI64(dt);
    if (F64AbsBits(dt) && delay >= 0)
      for (i = delay; i < cnt; i++) {
        // HolyC converts the index after subtracting the fractional delay.
        auto index = ToI64(F64SubBits(F64FromI64(i), dt));
        auto echo = F64MulBits(reverb_intensity, F64FromI64(body[index]));
        body[i] =
            static_cast<int16_t>(ToI64(F64AddBits(F64FromI64(body[i]), echo)));
      }
  }

  for (k = 0; k < 3; k++) {
    uint64_t sum = 0;
    for (i = 0; i < cnt - 1; i++)
      sum += body[i];
    auto level = static_cast<int64_t>(sum) / (cnt - 1);
    for (i = 0; i < cnt - 1; i++) {
      auto sample = body[i] - level;
      body[i] = sample < INT16_MIN   ? INT16_MIN
                : sample > INT16_MAX ? INT16_MAX
                                     : sample;
    }
  }

  for (i = 0; i < cnt - 1; i++)
    body[i] = static_cast<int16_t>(__builtin_bswap16(body[i]));
  body[cnt - 1] = 0;
  QueRem(*d);
  Free(d);

  int64_t file_num = 0;
  for (auto cnt2 = cnt; cnt2 > 0; cnt2 -= i) {
    i = cnt2 < SND_FILE_DATA_MAX ? cnt2 : SND_FILE_DATA_MAX;
    s->data_size = __builtin_bswap32(i * sizeof(int16_t));
    if (file_num)
      MemCpy(body, body + file_num * SND_FILE_DATA_MAX, i * sizeof(int16_t));
    const uint64_t args[]{reinterpret_cast<uintptr_t>(name),
                          uint64_t(file_num++)};
    auto *name2 = MStrPrintCpp("%s%03d.SND", 2, args);
    if (name2)
      FileWriteCpp(name2, data, offsetof(CFileSND, body) + i * sizeof(int16_t),
                   0, 0);
    Free(name2);
  }
  Free(data);
  Free(name);
  SndWaveCtrlDelCpp(swc);
  return cnt;
}
