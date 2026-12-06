#include "StretchCore.h"
#include <signalsmith-stretch/signalsmith-stretch.h>

namespace emp
{
bool stretchExact (float* const* in, int inLen, float* const* out, int outLen,
                   int channels, float sampleRate, float semitones)
{
    signalsmith::stretch::SignalsmithStretch<float> stretch;
    stretch.presetDefault (channels, sampleRate);
    stretch.setTransposeSemitones (semitones);
    return stretch.exact (in, inLen, out, outLen);
}
}
