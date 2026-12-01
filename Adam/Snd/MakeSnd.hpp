#pragma once

#include "../../Kernel/KernelA.hpp"

struct CSndWaveCtrl
{
  int64_t sample_rate,sample_bits,channels;
  uint64_t freq_multiplier,amp_multiplier;
  uint64_t phase,last_y,last_dydt,next_y;
};

static_assert(sizeof(CSndWaveCtrl)==72 &&
  offsetof(CSndWaveCtrl,sample_rate)==0 &&
  offsetof(CSndWaveCtrl,sample_bits)==8 &&
  offsetof(CSndWaveCtrl,channels)==16 &&
  offsetof(CSndWaveCtrl,freq_multiplier)==24 &&
  offsetof(CSndWaveCtrl,amp_multiplier)==32 &&
  offsetof(CSndWaveCtrl,phase)==40 &&
  offsetof(CSndWaveCtrl,last_y)==48 &&
  offsetof(CSndWaveCtrl,last_dydt)==56 &&
  offsetof(CSndWaveCtrl,next_y)==64);

enum : int64_t
{
  WF_NULL,
  WF_SQUARE,
  WF_SINE,
  WF_TRI,
  WF_SAWTOOTH,
  WF_NOISE,
  WF_WAVEFORMS_NUM
};

extern "C" CSndWaveCtrl *SndWaveCtrlNewCpp(int64_t sample_rate,
                                           int64_t sample_bits,
                                           int64_t channels, CTask *mem_task);
extern "C" void SndWaveCtrlDelCpp(CSndWaveCtrl *swc);
extern "C" void SndWaveAddBufCpp(CSndWaveCtrl *swc, uint8_t *buf,
                                 int64_t num_samples, uint64_t freq,
                                 int64_t waveform, uint64_t amp, uint64_t left,
                                 uint64_t right);
