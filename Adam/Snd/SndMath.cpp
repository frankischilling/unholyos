#include "MakeSnd.hpp"
#include "../../Kernel/KernelB.hpp"

#include <bit>

static constexpr uint64_t F64(double value)
{
  return std::bit_cast<uint64_t>(value);
}

static constexpr uint64_t PI=F64(3.14159265358979323846), TAU=F64(6.28318530717958647692);

static bool F64Less(uint64_t a,uint64_t b)
{
  return F64CompareBits(a,b)<0;
}

static bool F64AtLeast(uint64_t a,uint64_t b)
{
  const auto cmp=F64CompareBits(a,b);
  return cmp==0 || cmp==1;
}

static int64_t ToI64(uint64_t value)
{
  return F64ToI64(value,0x0C00);
}

extern "C" int64_t RandI16Cpp();
extern "C" uint64_t SndWavePhaseStep(int64_t sample_rate,uint64_t freq);
extern "C" uint64_t SndWaveTrianglePhase(uint64_t phase);
extern "C" uint64_t SndWaveNoiseY(uint64_t amplitude,int64_t random);

static uint64_t SinPhaseCont(uint64_t last_y,uint64_t last_dydt,
  uint64_t current_amp,uint64_t phase_offset)
{
  uint64_t phase=F64DivBits(last_y,current_amp);
  if (F64Less(F64(1.0),phase)) phase=F64(1.0);
  if (F64Less(phase,F64(-1.0))) phase=F64(-1.0);

  // AMath.HC::ASin returns pi/2 at both endpoints.
  uint64_t c=F64MulBits(phase,phase);
  if (F64AtLeast(c,F64(1.0)))
    phase=F64(1.57079632679489661923);
  else {
    c=F64SqrtBits(F64SubBits(F64(1.0),c));
    phase=F64ArgBits(F64(1.0),F64DivBits(phase,c));
  }
  if (F64Less(last_dydt,0))
    phase=F64SubBits(PI,phase);
  return F64SubBits(phase,phase_offset);
}

extern "C" CSndWaveCtrl *SndWaveCtrlNewCpp(int64_t sample_rate,int64_t sample_bits,
  int64_t channels,CTask *mem_task)
{
  auto *swc=reinterpret_cast<CSndWaveCtrl *>(CAllocCpp(sizeof(CSndWaveCtrl),mem_task));
  if (swc) {
    swc->freq_multiplier=F64(1.0);
    swc->amp_multiplier=F64(1.0);
    swc->sample_rate=sample_rate;
    swc->sample_bits=sample_bits;
    swc->channels=channels;
    swc->last_dydt=F64(1.0);
  }
  return swc;
}

extern "C" void SndWaveCtrlDelCpp(CSndWaveCtrl *swc)
{
  Free(swc);
}

static void SndWaveAddSample(uint8_t *buf,int64_t i,int64_t bits,int64_t k)
{
  if (bits==16) {
    uint16_t sample;
    MemCpy(&sample,buf+i*sizeof(sample),sizeof(sample));
    sample+=uint16_t(k>>16);
    MemCpy(buf+i*sizeof(sample),&sample,sizeof(sample));
  } else {
    uint32_t sample;
    MemCpy(&sample,buf+i*sizeof(sample),sizeof(sample));
    sample+=bits==24 ? uint32_t(k)&0xFFFFFF00U : uint32_t(k);
    MemCpy(buf+i*sizeof(sample),&sample,sizeof(sample));
  }
}

extern "C" void SndWaveAddBufCpp(CSndWaveCtrl *swc,uint8_t *buf,int64_t num_samples,
  uint64_t freq,int64_t waveform,uint64_t amp,uint64_t left,uint64_t right)
{
  if (!swc) return;
  freq=F64MulBits(freq,swc->freq_multiplier);
  amp=F64MulBits(amp,swc->amp_multiplier);
  if (!freq || !amp) {
    swc->last_y=swc->phase=0;
    swc->last_dydt=F64(1.0);
    return;
  }

  uint64_t phase=swc->phase,a=0;
  amp=F64MulBits(F64(2147483647.0),amp);
  if (F64AtLeast(amp,F64(2147483647.0)))
    amp=F64(2147483647.0);
  const uint64_t f=SndWavePhaseStep(swc->sample_rate,freq);
  switch (waveform) {
    case WF_NOISE:
      a=F64MulBits(F64DivBits(F64(2.0),PI),amp);
      break;
    case WF_SAWTOOTH:
      a=F64DivBits(amp,PI);
      break;
    case WF_SINE:
      phase=SinPhaseCont(swc->last_y,swc->last_dydt,amp,0);
      break;
  }
  while (F64Less(phase,0))
    phase=F64AddBits(phase,TAU);
  while (F64AtLeast(phase,TAU))
    phase=F64SubBits(phase,TAU);
  num_samples=int64_t(uint64_t(num_samples)*swc->channels);
  for (int64_t i=0;i<num_samples;) {
    // The reference assigns j only for the five audio waveforms.
    int64_t j=0;
    switch (waveform) {
      case WF_SQUARE:
        j=ToI64(F64AtLeast(phase,PI) ? amp^(uint64_t{1}<<63) : amp);
        break;
      case WF_SINE:
        j=ToI64(F64MulBits(amp,F64SinBits(phase)));
        break;
      case WF_TRI:
        if (F64AtLeast(phase,PI)) {
          swc->last_y=swc->next_y;
          const auto sign=F64CompareBits(swc->last_y,0);
          uint64_t y=sign==1 ? amp^(uint64_t{1}<<63) : sign<0 ? amp : 0;
          swc->next_y=F64AddBits(y,F64(0.00001));
          phase=SndWaveTrianglePhase(phase);
        }
        j=ToI64(F64DivBits(F64AddBits(F64MulBits(swc->last_y,F64SubBits(PI,phase)),
          F64MulBits(swc->next_y,phase)),PI));
        break;
      case WF_SAWTOOTH:
        j=ToI64(F64MulBits(a,F64SubBits(phase,PI)));
        break;
      case WF_NOISE: {
        const bool first=F64Less(phase,PI);
        const auto offset=first ? phase : F64SubBits(phase,PI);
        if (F64Less(offset,f)) {
          swc->last_y=swc->next_y;
          swc->next_y=SndWaveNoiseY(a,RandI16Cpp());
        }
        j=ToI64(F64AddBits(F64MulBits(swc->last_y,F64SubBits(first ? PI : TAU,phase)),
          F64MulBits(swc->next_y,offset)));
        break;
      }
    }
    SndWaveAddSample(buf,i++,swc->sample_bits,ToI64(F64MulBits(F64FromI64(j),left)));
    if (swc->channels==2)
      SndWaveAddSample(buf,i++,swc->sample_bits,ToI64(F64MulBits(F64FromI64(j),right)));
    phase=F64AddBits(phase,f);
    while (F64AtLeast(phase,TAU))
      phase=F64SubBits(phase,TAU);
  }
  if (waveform==WF_SINE) {
    swc->last_y=F64MulBits(amp,F64SinBits(phase));
    swc->last_dydt=F64CosBits(phase);
  }
  swc->phase=phase;
}
