#include "synth.h"

#include <Audio.h>
#include <effect_platereverb_i16.h>

#include "chorus.h"
#include "defaults.h"
#include "lfo_waveform.h"
#include "params.h"
#include "supersaw.h"

// Pans a mono input to two outputs, left and right, like a balance: centered, both are at full,
// and panning turns the far side down. A mixer's gain jumps straight to a new value, which clicks
// when it moves much between blocks; this ramps to each new position across the next block.
class AudioEffectPan : public AudioStream
{
public:
  AudioEffectPan() : AudioStream(1, inputQueueArray) {}

  // -1 hard left, 0 center, 1 hard right.
  void pan(float position)
  {
    target = constrain(position, -1.0f, 1.0f);
  }

  virtual void update()
  {
    const float from = current;
    const float to = target;
    current = to;

    audio_block_t *in = receiveReadOnly(0);
    if (!in)
    {
      return;
    }
    audio_block_t *left = allocate();
    audio_block_t *right = allocate();
    if (left && right)
    {
      for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i)
      {
        const float position = from + (to - from) * (i + 1) / AUDIO_BLOCK_SAMPLES;
        left->data[i] = static_cast<int16_t>(in->data[i] * min(1.0f, 1.0f - position));
        right->data[i] = static_cast<int16_t>(in->data[i] * min(1.0f, 1.0f + position));
      }
      transmit(left, 0);
      transmit(right, 1);
    }
    if (left)
    {
      release(left);
    }
    if (right)
    {
      release(right);
    }
    release(in);
  }

private:
  audio_block_t *inputQueueArray[1];
  volatile float target = 0.0f; // set from the loop, read in the audio interrupt
  float current = 0.0f;
};

// clang-format off: the Audio System Design Tool only reads "//xy=" with no space
// GUItool: begin automatically generated code
AudioSynthWaveformModulated waveform1; //xy=100,90
AudioSynthWaveformModulated waveform2; //xy=100,200
AudioSynthWaveformModulated waveform3; //xy=100,310
AudioSynthWaveformModulated waveform4; //xy=100,420
AudioSynthWaveformModulated waveform5; //xy=100,530
AudioSynthWaveformModulated waveform6; //xy=100,640
// waveform1-6 and detune1-6 are each voice's two oscillators. Their input 0 takes the LFOs, through
// lfoToOsc1 and lfoToOsc2, for pitch modulation, and input 1 takes pwmMod1 or pwmMod2, the pulse width.
AudioSynthWaveformModulated detune1; //xy=100,125
AudioSynthWaveformModulated detune2; //xy=100,235
AudioSynthWaveformModulated detune3; //xy=100,345
AudioSynthWaveformModulated detune4; //xy=100,455
AudioSynthWaveformModulated detune5; //xy=100,565
AudioSynthWaveformModulated detune6; //xy=100,675
// Each voice's supersaw, which plays in osc 1's place when osc 1 is Supersaw (waveform1-6 are then
// silent). Input 0 takes lfoToOsc1, like waveform1-6.
AudioSynthSupersaw supersaw1; //xy=100,145
AudioSynthSupersaw supersaw2; //xy=100,255
AudioSynthSupersaw supersaw3; //xy=100,365
AudioSynthSupersaw supersaw4; //xy=100,475
AudioSynthSupersaw supersaw5; //xy=100,585
AudioSynthSupersaw supersaw6; //xy=100,695
// Pink noise, shared by every voice: each mixes in its own amount (Noise, scaled by velocity).
AudioSynthNoisePink pinkNoise; //xy=100,740
// Each voice's oscillator pair and the noise, summed before its filter (an input only takes one
// connection): ch0 osc 1, ch1 osc 2, ch2 noise, ch3 the supersaw (osc 1 when it's Supersaw).
AudioMixer4 oscMix1; //xy=280,105
AudioMixer4 oscMix2; //xy=280,215
AudioMixer4 oscMix3; //xy=280,325
AudioMixer4 oscMix4; //xy=280,435
AudioMixer4 oscMix5; //xy=280,545
AudioMixer4 oscMix6; //xy=280,655
// The LFOs, and how much of each reaches each oscillator's pitch: ch0 LFO 1, ch1 LFO 2.
AudioSynthLfo lfo1; //xy=280,30
AudioSynthLfo lfo2; //xy=280,60
AudioMixer4 lfoToOsc1; //xy=440,0
AudioMixer4 lfoToOsc2; //xy=440,40
// A steady 1, shaped by the filter envelopes and offsetting the tremolo and the pulse width.
AudioSynthWaveformDc constantOne; //xy=100,30
// Each oscillator's pulse width, which only Square uses: -1 is 0%, 0 is 50%, 1 is 100%. pwmMod1
// is osc 1's, pwmMod2 osc 2's, which the LFOs swing the opposite way.
// ch0 constantOne (the Pulse Width param), ch1 LFO 1, ch2 LFO 2.
AudioMixer4 pwmMod1; //xy=280,0
AudioMixer4 pwmMod2; //xy=280,15
// Each voice's filter, with its own envelope. The envelope shapes constantOne into a control
// signal, which filterMod mixes with the LFOs into the filter's cutoff input.
AudioEffectEnvelope filterEnv1; //xy=280,165
AudioEffectEnvelope filterEnv2; //xy=280,275
AudioEffectEnvelope filterEnv3; //xy=280,385
AudioEffectEnvelope filterEnv4; //xy=280,495
AudioEffectEnvelope filterEnv5; //xy=280,605
AudioEffectEnvelope filterEnv6; //xy=280,715
// Env Amt, as a signal the LFOs can swing: filterEnvAmount mixes ch0 constantOne (the Env Amt
// param), ch1 LFO 1 and ch2 LFO 2, filterEnvAmountFloor stops it at 0 so the envelope never turns
// upside down, and each filterEnvScale multiplies its voice's envelope by it.
AudioMixer4 filterEnvAmount; //xy=280,100
AudioEffectWaveshaper filterEnvAmountFloor; //xy=360,100
AudioEffectMultiply filterEnvScale1; //xy=360,165
AudioEffectMultiply filterEnvScale2; //xy=360,275
AudioEffectMultiply filterEnvScale3; //xy=360,385
AudioEffectMultiply filterEnvScale4; //xy=360,495
AudioEffectMultiply filterEnvScale5; //xy=360,605
AudioEffectMultiply filterEnvScale6; //xy=360,715
// filterMod: ch0 filter envelope, scaled by Env Amt, ch1 LFO 1, ch2 LFO 2
AudioMixer4 filterMod1; //xy=440,160
AudioMixer4 filterMod2; //xy=440,270
AudioMixer4 filterMod3; //xy=440,380
AudioMixer4 filterMod4; //xy=440,490
AudioMixer4 filterMod5; //xy=440,600
AudioMixer4 filterMod6; //xy=440,710
AudioFilterStateVariable voiceFilter1; //xy=600,120
AudioFilterStateVariable voiceFilter2; //xy=600,230
AudioFilterStateVariable voiceFilter3; //xy=600,340
AudioFilterStateVariable voiceFilter4; //xy=600,450
AudioFilterStateVariable voiceFilter5; //xy=600,560
AudioFilterStateVariable voiceFilter6; //xy=600,670
AudioEffectEnvelope envelope1; //xy=760,115
AudioEffectEnvelope envelope2; //xy=760,225
AudioEffectEnvelope envelope3; //xy=760,335
AudioEffectEnvelope envelope4; //xy=760,445
AudioEffectEnvelope envelope5; //xy=760,555
AudioEffectEnvelope envelope6; //xy=760,665
AudioMixer4 voiceMixA; //xy=930,280
AudioMixer4 voiceMixB; //xy=930,590
AudioMixer4 voiceMixMain; //xy=1090,435
// Drive: the whole mix through a waveshaper, then toneFilter, the Tone low-pass. It's a
// state-variable filter, like the voices', so the LFOs can sweep it every sample through toneMod
// (ch0 LFO 1, ch1 LFO 2); stepping a biquad's coefficients from the loop crackled.
AudioEffectWaveshaper waveshape1; //xy=1250,435
AudioMixer4 toneMod; //xy=1090,500
AudioFilterStateVariable toneFilter; //xy=1250,480
// Tremolo: the mix multiplied by tremoloMod: ch0 a steady level, ch1 LFO 1, ch2 LFO 2.
AudioMixer4 tremoloMod; //xy=1090,560
AudioEffectMultiply tremolo; //xy=1250,520
AudioAmplifier amp1; //xy=1400,435
// reverbSend: level into the reverb
AudioAmplifier reverbSend; //xy=1550,380
// hexefx's plate reverb: stereo in and out, with reverbSend feeding both inputs.
AudioEffectPlateReverb_i16 plateReverb; //xy=1700,380
// Delay: delayFeedback mixes the input (ch0) with the delay's own output (ch1), so each echo
// repeats quieter. The repeats go through delayTone, a low-pass that darkens each pass, and
// everything entering the line goes through delayLimiter, which rounds off long, loud tails. When the time changes, delayFade0 and delayFade1 crossfade between the line's
// taps 0 and 1, and delayTaps sums them.
AudioMixer4 delayFeedback; //xy=1400,560
AudioEffectWaveshaper delayLimiter; //xy=1550,560
AudioFilterBiquad delayTone; //xy=1850,640
AudioEffectDelay delayLine; //xy=1700,500
AudioEffectFade delayFade0; //xy=1850,500
AudioEffectFade delayFade1; //xy=1850,560
AudioMixer4 delayTaps; //xy=2020,700
// The dry sound and the delay are mixed in pannedMix (ch0 dry, ch1 delay), panned together and
// chorused, each side on its own; the reverb stays spread across both sides. outMixLeft and
// outMixRight, a side each: ch0 the chorused dry and delay, ch1 the reverb. outMixLeft also takes
// the right side's two, on ch2 and ch3, for mono.
AudioMixer4 pannedMix; //xy=1700,450
AudioEffectPan panner; //xy=1850,450
AudioEffectJunoChorus chorus; //xy=1950,450
AudioMixer4 outMixLeft; //xy=1850,400
AudioMixer4 outMixRight; //xy=1850,470
// The click skips the effects: clickMixLeft adds it to outMixLeft (ch0 the synth, ch1 the click),
// and outMixRight takes it on ch2. The scope still shows outMixLeft, without it.
AudioSynthSimpleDrum click; //xy=1700,380
AudioMixer4 clickMixLeft; //xy=1950,400
AudioOutputI2S i2s1; //xy=2020,380
AudioOutputUSB usb1; //xy=2020,440
AudioConnection patchCord1(waveform1, 0, oscMix1, 0);
AudioConnection patchCord2(waveform2, 0, oscMix2, 0);
AudioConnection patchCord3(waveform3, 0, oscMix3, 0);
AudioConnection patchCord4(waveform4, 0, oscMix4, 0);
AudioConnection patchCord5(waveform5, 0, oscMix5, 0);
AudioConnection patchCord6(waveform6, 0, oscMix6, 0);
AudioConnection patchCord7(detune1, 0, oscMix1, 1);
AudioConnection patchCord8(detune2, 0, oscMix2, 1);
AudioConnection patchCord9(detune3, 0, oscMix3, 1);
AudioConnection patchCord10(detune4, 0, oscMix4, 1);
AudioConnection patchCord11(detune5, 0, oscMix5, 1);
AudioConnection patchCord12(detune6, 0, oscMix6, 1);
AudioConnection patchCordNoise1(pinkNoise, 0, oscMix1, 2);
AudioConnection patchCordNoise2(pinkNoise, 0, oscMix2, 2);
AudioConnection patchCordNoise3(pinkNoise, 0, oscMix3, 2);
AudioConnection patchCordNoise4(pinkNoise, 0, oscMix4, 2);
AudioConnection patchCordNoise5(pinkNoise, 0, oscMix5, 2);
AudioConnection patchCordNoise6(pinkNoise, 0, oscMix6, 2);
AudioConnection patchCordSupersaw1(supersaw1, 0, oscMix1, 3);
AudioConnection patchCordSupersaw2(supersaw2, 0, oscMix2, 3);
AudioConnection patchCordSupersaw3(supersaw3, 0, oscMix3, 3);
AudioConnection patchCordSupersaw4(supersaw4, 0, oscMix4, 3);
AudioConnection patchCordSupersaw5(supersaw5, 0, oscMix5, 3);
AudioConnection patchCordSupersaw6(supersaw6, 0, oscMix6, 3);
AudioConnection patchCordOscMix1(oscMix1, 0, voiceFilter1, 0);
AudioConnection patchCordOscMix2(oscMix2, 0, voiceFilter2, 0);
AudioConnection patchCordOscMix3(oscMix3, 0, voiceFilter3, 0);
AudioConnection patchCordOscMix4(oscMix4, 0, voiceFilter4, 0);
AudioConnection patchCordOscMix5(oscMix5, 0, voiceFilter5, 0);
AudioConnection patchCordOscMix6(oscMix6, 0, voiceFilter6, 0);
AudioConnection patchCordFilterEnv1(constantOne, filterEnv1);
AudioConnection patchCordFilterEnv2(constantOne, filterEnv2);
AudioConnection patchCordFilterEnv3(constantOne, filterEnv3);
AudioConnection patchCordFilterEnv4(constantOne, filterEnv4);
AudioConnection patchCordFilterEnv5(constantOne, filterEnv5);
AudioConnection patchCordFilterEnv6(constantOne, filterEnv6);
AudioConnection patchCordFilterEnvAmountDc(constantOne, 0, filterEnvAmount, 0);
AudioConnection patchCordFilterEnvAmountLfo1(lfo1, 0, filterEnvAmount, 1);
AudioConnection patchCordFilterEnvAmountLfo2(lfo2, 0, filterEnvAmount, 2);
AudioConnection patchCordFilterEnvAmountFloor(filterEnvAmount, 0, filterEnvAmountFloor, 0);
AudioConnection patchCordFilterEnvScale1(filterEnv1, 0, filterEnvScale1, 0);
AudioConnection patchCordFilterEnvScale2(filterEnv2, 0, filterEnvScale2, 0);
AudioConnection patchCordFilterEnvScale3(filterEnv3, 0, filterEnvScale3, 0);
AudioConnection patchCordFilterEnvScale4(filterEnv4, 0, filterEnvScale4, 0);
AudioConnection patchCordFilterEnvScale5(filterEnv5, 0, filterEnvScale5, 0);
AudioConnection patchCordFilterEnvScale6(filterEnv6, 0, filterEnvScale6, 0);
AudioConnection patchCordFilterEnvAmountScale1(filterEnvAmountFloor, 0, filterEnvScale1, 1);
AudioConnection patchCordFilterEnvAmountScale2(filterEnvAmountFloor, 0, filterEnvScale2, 1);
AudioConnection patchCordFilterEnvAmountScale3(filterEnvAmountFloor, 0, filterEnvScale3, 1);
AudioConnection patchCordFilterEnvAmountScale4(filterEnvAmountFloor, 0, filterEnvScale4, 1);
AudioConnection patchCordFilterEnvAmountScale5(filterEnvAmountFloor, 0, filterEnvScale5, 1);
AudioConnection patchCordFilterEnvAmountScale6(filterEnvAmountFloor, 0, filterEnvScale6, 1);
AudioConnection patchCordFilterEnvMod1(filterEnvScale1, 0, filterMod1, 0);
AudioConnection patchCordFilterEnvMod2(filterEnvScale2, 0, filterMod2, 0);
AudioConnection patchCordFilterEnvMod3(filterEnvScale3, 0, filterMod3, 0);
AudioConnection patchCordFilterEnvMod4(filterEnvScale4, 0, filterMod4, 0);
AudioConnection patchCordFilterEnvMod5(filterEnvScale5, 0, filterMod5, 0);
AudioConnection patchCordFilterEnvMod6(filterEnvScale6, 0, filterMod6, 0);
AudioConnection patchCordFilterMod1(filterMod1, 0, voiceFilter1, 1);
AudioConnection patchCordFilterMod2(filterMod2, 0, voiceFilter2, 1);
AudioConnection patchCordFilterMod3(filterMod3, 0, voiceFilter3, 1);
AudioConnection patchCordFilterMod4(filterMod4, 0, voiceFilter4, 1);
AudioConnection patchCordFilterMod5(filterMod5, 0, voiceFilter5, 1);
AudioConnection patchCordFilterMod6(filterMod6, 0, voiceFilter6, 1);
AudioConnection patchCordVoiceFilter1(voiceFilter1, 0, envelope1, 0);
AudioConnection patchCordVoiceFilter2(voiceFilter2, 0, envelope2, 0);
AudioConnection patchCordVoiceFilter3(voiceFilter3, 0, envelope3, 0);
AudioConnection patchCordVoiceFilter4(voiceFilter4, 0, envelope4, 0);
AudioConnection patchCordVoiceFilter5(voiceFilter5, 0, envelope5, 0);
AudioConnection patchCordVoiceFilter6(voiceFilter6, 0, envelope6, 0);
AudioConnection patchCord13(envelope1, 0, voiceMixA, 0);
AudioConnection patchCord14(envelope2, 0, voiceMixA, 1);
AudioConnection patchCord15(envelope3, 0, voiceMixA, 2);
AudioConnection patchCord16(envelope4, 0, voiceMixA, 3);
AudioConnection patchCord17(envelope5, 0, voiceMixB, 0);
AudioConnection patchCord18(envelope6, 0, voiceMixB, 1);
AudioConnection patchCord19(voiceMixA, 0, voiceMixMain, 0);
AudioConnection patchCord20(voiceMixB, 0, voiceMixMain, 1);
AudioConnection patchCord21(voiceMixMain, waveshape1);
AudioConnection patchCordLfo1ToOsc1(lfo1, 0, lfoToOsc1, 0);
AudioConnection patchCordLfo2ToOsc1(lfo2, 0, lfoToOsc1, 1);
AudioConnection patchCordLfo1ToOsc2(lfo1, 0, lfoToOsc2, 0);
AudioConnection patchCordLfo2ToOsc2(lfo2, 0, lfoToOsc2, 1);
AudioConnection patchCordLfoOsc1(lfoToOsc1, 0, waveform1, 0);
AudioConnection patchCordLfoOsc2(lfoToOsc1, 0, waveform2, 0);
AudioConnection patchCordLfoOsc3(lfoToOsc1, 0, waveform3, 0);
AudioConnection patchCordLfoOsc4(lfoToOsc1, 0, waveform4, 0);
AudioConnection patchCordLfoOsc5(lfoToOsc1, 0, waveform5, 0);
AudioConnection patchCordLfoOsc6(lfoToOsc1, 0, waveform6, 0);
AudioConnection patchCordLfoSupersaw1(lfoToOsc1, 0, supersaw1, 0);
AudioConnection patchCordLfoSupersaw2(lfoToOsc1, 0, supersaw2, 0);
AudioConnection patchCordLfoSupersaw3(lfoToOsc1, 0, supersaw3, 0);
AudioConnection patchCordLfoSupersaw4(lfoToOsc1, 0, supersaw4, 0);
AudioConnection patchCordLfoSupersaw5(lfoToOsc1, 0, supersaw5, 0);
AudioConnection patchCordLfoSupersaw6(lfoToOsc1, 0, supersaw6, 0);
AudioConnection patchCordLfoDetune1(lfoToOsc2, 0, detune1, 0);
AudioConnection patchCordLfoDetune2(lfoToOsc2, 0, detune2, 0);
AudioConnection patchCordLfoDetune3(lfoToOsc2, 0, detune3, 0);
AudioConnection patchCordLfoDetune4(lfoToOsc2, 0, detune4, 0);
AudioConnection patchCordLfoDetune5(lfoToOsc2, 0, detune5, 0);
AudioConnection patchCordLfoDetune6(lfoToOsc2, 0, detune6, 0);
AudioConnection patchCordLfo1Mod1(lfo1, 0, filterMod1, 1);
AudioConnection patchCordLfo1Mod2(lfo1, 0, filterMod2, 1);
AudioConnection patchCordLfo1Mod3(lfo1, 0, filterMod3, 1);
AudioConnection patchCordLfo1Mod4(lfo1, 0, filterMod4, 1);
AudioConnection patchCordLfo1Mod5(lfo1, 0, filterMod5, 1);
AudioConnection patchCordLfo1Mod6(lfo1, 0, filterMod6, 1);
AudioConnection patchCordLfo2Mod1(lfo2, 0, filterMod1, 2);
AudioConnection patchCordLfo2Mod2(lfo2, 0, filterMod2, 2);
AudioConnection patchCordLfo2Mod3(lfo2, 0, filterMod3, 2);
AudioConnection patchCordLfo2Mod4(lfo2, 0, filterMod4, 2);
AudioConnection patchCordLfo2Mod5(lfo2, 0, filterMod5, 2);
AudioConnection patchCordLfo2Mod6(lfo2, 0, filterMod6, 2);
AudioConnection patchCordPwmDc1(constantOne, 0, pwmMod1, 0);
AudioConnection patchCordPwmLfo1To1(lfo1, 0, pwmMod1, 1);
AudioConnection patchCordPwmLfo2To1(lfo2, 0, pwmMod1, 2);
AudioConnection patchCordPwmDc2(constantOne, 0, pwmMod2, 0);
AudioConnection patchCordPwmLfo1To2(lfo1, 0, pwmMod2, 1);
AudioConnection patchCordPwmLfo2To2(lfo2, 0, pwmMod2, 2);
AudioConnection patchCordPwmOsc1(pwmMod1, 0, waveform1, 1);
AudioConnection patchCordPwmOsc2(pwmMod1, 0, waveform2, 1);
AudioConnection patchCordPwmOsc3(pwmMod1, 0, waveform3, 1);
AudioConnection patchCordPwmOsc4(pwmMod1, 0, waveform4, 1);
AudioConnection patchCordPwmOsc5(pwmMod1, 0, waveform5, 1);
AudioConnection patchCordPwmOsc6(pwmMod1, 0, waveform6, 1);
AudioConnection patchCordPwmDetune1(pwmMod2, 0, detune1, 1);
AudioConnection patchCordPwmDetune2(pwmMod2, 0, detune2, 1);
AudioConnection patchCordPwmDetune3(pwmMod2, 0, detune3, 1);
AudioConnection patchCordPwmDetune4(pwmMod2, 0, detune4, 1);
AudioConnection patchCordPwmDetune5(pwmMod2, 0, detune5, 1);
AudioConnection patchCordPwmDetune6(pwmMod2, 0, detune6, 1);
AudioConnection patchCordTremoloDc(constantOne, 0, tremoloMod, 0);
AudioConnection patchCordTremoloLfo1(lfo1, 0, tremoloMod, 1);
AudioConnection patchCordTremoloLfo2(lfo2, 0, tremoloMod, 2);
AudioConnection patchCord22(waveshape1, 0, toneFilter, 0);
AudioConnection patchCordToneLfo1(lfo1, 0, toneMod, 0);
AudioConnection patchCordToneLfo2(lfo2, 0, toneMod, 1);
AudioConnection patchCordToneMod(toneMod, 0, toneFilter, 1);
AudioConnection patchCordToneFilter(toneFilter, 0, tremolo, 0);
AudioConnection patchCordTremoloMod(tremoloMod, 0, tremolo, 1);
AudioConnection patchCordTremolo(tremolo, 0, amp1, 0);
AudioConnection patchCord25(amp1, reverbSend);
AudioConnection patchCordReverbInLeft(reverbSend, 0, plateReverb, 0);
AudioConnection patchCordReverbInRight(reverbSend, 0, plateReverb, 1);
AudioConnection patchCordDry(amp1, 0, pannedMix, 0);
AudioConnection patchCordPanner(pannedMix, 0, panner, 0);
AudioConnection patchCordChorusLeft(panner, 0, chorus, 0);
AudioConnection patchCordChorusRight(panner, 1, chorus, 1);
AudioConnection patchCordPannedLeft(chorus, 0, outMixLeft, 0);
AudioConnection patchCordPannedRight(chorus, 1, outMixRight, 0);
AudioConnection patchCordReverbLeft(plateReverb, 0, outMixLeft, 1);
AudioConnection patchCordReverbRight(plateReverb, 1, outMixRight, 1);
AudioConnection patchCordMonoPanned(chorus, 1, outMixLeft, 2);
AudioConnection patchCordMonoReverb(plateReverb, 1, outMixLeft, 3);
AudioConnection patchCordDelayIn(amp1, 0, delayFeedback, 0);
AudioConnection patchCordDelayLimiter(delayFeedback, 0, delayLimiter, 0);
AudioConnection patchCordDelayLine(delayLimiter, 0, delayLine, 0);
AudioConnection patchCordDelayTap0(delayLine, 0, delayFade0, 0);
AudioConnection patchCordDelayTap1(delayLine, 1, delayFade1, 0);
AudioConnection patchCordDelayFade0(delayFade0, 0, delayTaps, 0);
AudioConnection patchCordDelayFade1(delayFade1, 0, delayTaps, 1);
AudioConnection patchCordDelayTone(delayTaps, 0, delayTone, 0);
AudioConnection patchCordDelayRepeat(delayTone, 0, delayFeedback, 1);
AudioConnection patchCordDelayOut(delayTaps, 0, pannedMix, 1);
AudioConnection patchCordClickSynth(outMixLeft, 0, clickMixLeft, 0);
AudioConnection patchCordClickLeft(click, 0, clickMixLeft, 1);
AudioConnection patchCordClickRight(click, 0, outMixRight, 2);
AudioConnection patchCord30(clickMixLeft, 0, i2s1, 0);
AudioConnection patchCord31(outMixRight, 0, i2s1, 1);
AudioConnection patchCord32(clickMixLeft, 0, usb1, 0);
AudioConnection patchCord33(outMixRight, 0, usb1, 1);
AudioRecordQueue scopeQueue; //xy=2020,560
AudioConnection patchCord34(outMixLeft, 0, scopeQueue, 0); // the face's scope shows the left side
AudioControlSGTL5000 sgtl5000_1; //xy=2020,640
// GUItool: end automatically generated code
// clang-format on

AudioSynthWaveformModulated *const oscillators[NUM_VOICES] = {
    &waveform1, &waveform2, &waveform3, &waveform4, &waveform5, &waveform6};
AudioSynthWaveformModulated *const detuneOscillators[NUM_VOICES] = {
    &detune1, &detune2, &detune3, &detune4, &detune5, &detune6};
AudioSynthSupersaw *const supersaws[NUM_VOICES] = {
    &supersaw1, &supersaw2, &supersaw3, &supersaw4, &supersaw5, &supersaw6};
AudioMixer4 *const oscMixes[NUM_VOICES] = {&oscMix1, &oscMix2, &oscMix3, &oscMix4, &oscMix5, &oscMix6};
AudioEffectEnvelope *const envelopes[NUM_VOICES] = {
    &envelope1, &envelope2, &envelope3, &envelope4, &envelope5, &envelope6};
AudioEffectEnvelope *const filterEnvelopes[NUM_VOICES] = {
    &filterEnv1, &filterEnv2, &filterEnv3, &filterEnv4, &filterEnv5, &filterEnv6};
AudioMixer4 *const filterMods[NUM_VOICES] = {
    &filterMod1, &filterMod2, &filterMod3, &filterMod4, &filterMod5, &filterMod6};
AudioFilterStateVariable *const voiceFilters[NUM_VOICES] = {
    &voiceFilter1, &voiceFilter2, &voiceFilter3, &voiceFilter4, &voiceFilter5, &voiceFilter6};

struct WaveShape
{
  const char *name;
  short type;
};

const WaveShape waveShapes[] = {
    {"Square", WAVEFORM_PULSE}, // a pulse, so its width can move; at 50% it's a square
    {"Saw", WAVEFORM_SAWTOOTH},
    {"Tri", WAVEFORM_TRIANGLE},
    {"Sine", WAVEFORM_SINE},
    {"Supersaw", WAVE_SUPERSAW}, // osc 1 only, played by supersaws[] instead of oscillators[]
};

constexpr int NUM_WAVE_SHAPES = sizeof(waveShapes) / sizeof(waveShapes[0]);
constexpr int SHAPE_SUPERSAW = NUM_WAVE_SHAPES - 1;
// The shapes osc 2 can play: all but Supersaw.
constexpr int NUM_OSC2_SHAPES = NUM_WAVE_SHAPES - 1;

struct WaveCombo
{
  int primary;
  int detune;
};

// Every pair of the shapes osc 2 can play, either way round and including doubles (Saw+Square,
// Square+Saw, Sine+Sine, ...), then Supersaw with each of them.
constexpr int NUM_WAVE_COMBOS = NUM_OSC2_SHAPES * NUM_OSC2_SHAPES + NUM_OSC2_SHAPES;
WaveCombo waveCombos[NUM_WAVE_COMBOS];
int waveComboIndex = 0;

void buildWaveCombos()
{
  int n = 0;
  for (int a = 0; a < NUM_OSC2_SHAPES; ++a)
  {
    for (int b = 0; b < NUM_OSC2_SHAPES; ++b)
    {
      waveCombos[n++] = {a, b};
    }
  }
  for (int b = 0; b < NUM_OSC2_SHAPES; ++b)
  {
    waveCombos[n++] = {SHAPE_SUPERSAW, b};
  }
}

bool supersawOn()
{
  return waveCombos[waveComboIndex].primary == SHAPE_SUPERSAW;
}

void setVoiceLevels(int voice);

void applyWaveCombo(int comboIndex)
{
  const WaveCombo &combo = waveCombos[comboIndex];
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    if (combo.primary != SHAPE_SUPERSAW)
    {
      oscillators[i]->begin(waveShapes[combo.primary].type);
    }
    detuneOscillators[i]->begin(waveShapes[combo.detune].type);
    setVoiceLevels(i);
  }
}

static int wrapIndex(int index, int count)
{
  return (index % count + count) % count;
}

void synthStepWaveCombo(int32_t steps)
{
  waveComboIndex = wrapIndex(waveComboIndex + steps, NUM_WAVE_COMBOS);
  applyWaveCombo(waveComboIndex);
}

int synthWaveCombo()
{
  return waveComboIndex;
}

void synthSetWaveCombo(int combo)
{
  if (combo != waveComboIndex)
  {
    waveComboIndex = wrapIndex(combo, NUM_WAVE_COMBOS);
    applyWaveCombo(waveComboIndex);
  }
}

// The CPU use of a group of audio objects, added up.
template <typename T, size_t N>
float processorUsage(T *const (&objects)[N])
{
  float total = 0.0f;
  for (T *object : objects)
  {
    total += object->processorUsage();
  }
  return total;
}

SynthCpu synthCpu()
{
  SynthCpu cpu;
  cpu.voices = pinkNoise.processorUsage() + processorUsage(oscillators) + processorUsage(detuneOscillators) +
               processorUsage(supersaws) + processorUsage(oscMixes) +
               processorUsage(filterEnvelopes) + processorUsage(filterMods) + processorUsage(voiceFilters) +
               processorUsage(envelopes);
  cpu.reverb = reverbSend.processorUsage() + plateReverb.processorUsage();
  cpu.delay = delayFeedback.processorUsage() + delayLimiter.processorUsage() + delayLine.processorUsage() +
              delayFade0.processorUsage() + delayFade1.processorUsage() + delayTaps.processorUsage() +
              delayTone.processorUsage();
  return cpu;
}

WaveReadout synthWaveReadout()
{
  const WaveCombo &combo = waveCombos[waveComboIndex];
  return {waveShapes[combo.primary].name, waveShapes[combo.primary].type,
          waveShapes[combo.detune].name, waveShapes[combo.detune].type};
}

void synthWaveText(char *buf, size_t len)
{
  const WaveCombo &combo = waveCombos[waveComboIndex];
  snprintf(buf, len, "%s+%s", waveShapes[combo.primary].name, waveShapes[combo.detune].name);
}

int shapeFromName(const char *name, size_t length)
{
  for (int i = 0; i < NUM_WAVE_SHAPES; ++i)
  {
    if (strlen(waveShapes[i].name) == length && strncmp(waveShapes[i].name, name, length) == 0)
    {
      return i;
    }
  }
  return -1;
}

void synthSetWaveText(const char *text)
{
  waveComboIndex = 0;
  const char *plus = strchr(text, '+');
  if (plus != nullptr)
  {
    const int primary = shapeFromName(text, plus - text);
    const int detune = shapeFromName(plus + 1, strlen(plus + 1));
    for (int i = 0; i < NUM_WAVE_COMBOS; ++i)
    {
      if (waveCombos[i].primary == primary && waveCombos[i].detune == detune)
      {
        waveComboIndex = i;
      }
    }
  }
  applyWaveCombo(waveComboIndex);
}

// Voices are handed out to notes as they start; with all six busy, the oldest is taken.
struct Voice
{
  bool active;
  int note;
  float frequency;    // before the octave shift
  float velocityGain; // 1 at full velocity
  uint32_t stamp;     // when it started, for stealing the oldest
};

Voice voices[NUM_VOICES] = {};
uint32_t voiceStampCounter = 0;

// Set by synthUpdate(), for notes that start between updates.
float currentOctaveShift = 0.0f;
float currentOsc2Ratio = 1.0f;
float currentNoiseGain = 0.0f;
float currentCutoffHz = 1000.0f;
float currentResonance = 0.707f; // before stableResonance()
float currentFilterModOctaves = 0.0f; // the furthest the envelope and LFOs open the filter

float stableResonance(float resonance, float peakHz);

// The cutoff, moved by KEY_TRACK for the voice's note. A released voice keeps its note, so its
// tail keeps its cutoff.
void setVoiceFilter(int voice)
{
  const float noteOctaves = (voices[voice].note - KEY_TRACK_CENTER_NOTE) / 12.0f + currentOctaveShift;
  const float cutoff = currentCutoffHz * powf(2.0f, KEY_TRACK * noteOctaves);
  // The filter mixers clip at full scale, which is FILTER_ENV_OCTAVES.
  const float peakHz = cutoff * powf(2.0f, min(currentFilterModOctaves, FILTER_ENV_OCTAVES));
  voiceFilters[voice]->frequency(cutoff);
  voiceFilters[voice]->resonance(stableResonance(currentResonance, peakHz));
}

void setVoiceNoise(int voice)
{
  oscMixes[voice]->gain(2, currentNoiseGain * voices[voice].velocityGain);
}

void setVoicePitch(int voice)
{
  const float freq = voices[voice].frequency * powf(2.0f, currentOctaveShift);
  oscillators[voice]->frequency(freq);
  supersaws[voice]->frequency(freq);
  detuneOscillators[voice]->frequency(freq * currentOsc2Ratio);
}

// Osc 1 is either its oscillator or its supersaw, and the other stays silent, which skips its work.
void setVoiceLevels(int voice)
{
  const float level = OSC_LEVEL * voices[voice].velocityGain;
  oscillators[voice]->amplitude(supersawOn() ? 0.0f : level);
  supersaws[voice]->amplitude(supersawOn() ? level : 0.0f);
  detuneOscillators[voice]->amplitude(level);
}

void stopVoice(int voice)
{
  envelopes[voice]->noteOff();
  filterEnvelopes[voice]->noteOff();
  voices[voice].active = false;
}

int allocateVoice()
{
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    if (!voices[i].active)
    {
      return i;
    }
  }

  int oldest = 0;
  for (int i = 1; i < NUM_VOICES; ++i)
  {
    if (voices[i].stamp < voices[oldest].stamp)
    {
      oldest = i;
    }
  }
  stopVoice(oldest);
  return oldest;
}

constexpr int MIDI_NOTE_A4 = 69;

void synthNoteOn(int note, float velocity)
{
  const float shaped = velocityOn ? powf(velocity, VELOCITY_CURVE) : 1.0f;
  const float velocityGain = powf(10.0f, -VELOCITY_RANGE_DB * (1.0f - shaped) / 20.0f);
  const float frequency = TUNING_A4_HZ * powf(2.0f, (note - MIDI_NOTE_A4) / 12.0f);
  const int voice = allocateVoice();
  voices[voice] = {true, note, frequency, velocityGain, ++voiceStampCounter};
  setVoicePitch(voice);
  setVoiceFilter(voice);
  setVoiceNoise(voice);
  setVoiceLevels(voice);
  envelopes[voice]->noteOn();
  filterEnvelopes[voice]->noteOn();
}

void synthNoteOff(int note)
{
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    if (voices[i].active && voices[i].note == note)
    {
      stopVoice(i);
    }
  }
}

// delayFeedback runs both its inputs at half level, and delayLimiter doubles them back: linear up
// to the knee, then easing into full scale. That gives the sum room to go over full scale without
// the mixer hard-clipping it. Built once, since shape() reallocates its table under the audio
// interrupt.

void buildDelayLimiter()
{
  constexpr int TABLE_SIZE = 257;
  static float table[TABLE_SIZE];
  for (int i = 0; i < TABLE_SIZE; i++)
  {
    const float x = (((float)i / (TABLE_SIZE - 1)) * 2.0f - 1.0f) * 2.0f;
    const float magnitude = fabsf(x);
    const float shaped =
        (magnitude <= DELAY_LIMITER_KNEE)
            ? magnitude
            : DELAY_LIMITER_KNEE + (1.0f - DELAY_LIMITER_KNEE) * tanhf((magnitude - DELAY_LIMITER_KNEE) / (1.0f - DELAY_LIMITER_KNEE));
    table[i] = copysignf(shaped, x);
  }
  delayLimiter.shape(table, TABLE_SIZE);
}

// Moving a tap's delay time jumps its read position, which clicks. So a new time goes on the tap
// that isn't being heard, and the two taps' fades cross over DELAY_FADE_MS. The fades ramp in the
// audio code, so they stay smooth even when the loop is slowed by screen redraws.
constexpr uint32_t DELAY_FADE_MS = 50;
// Unconnected, but held at the longest time so the line always keeps a full DELAY_MAX_MS of
// history: a tap moved to a longer time then reads real audio rather than a gap.
constexpr int DELAY_HISTORY_TAP = 7;

AudioEffectFade *const delayFades[2] = {&delayFade0, &delayFade1};

void updateDelayTime(float ms)
{
  static int heardTap = 0;
  static float tapMs[2] = {-1.0f, -1.0f};
  static bool fading = false;
  static uint32_t fadeStartMs = 0;

  if (fading)
  {
    // The fades themselves run in the audio code; this just waits for them to finish.
    if (millis() - fadeStartMs >= DELAY_FADE_MS + 5)
    {
      delayLine.disable(heardTap);
      heardTap = 1 - heardTap;
      fading = false;
    }
  }
  else if (tapMs[heardTap] < 0.0f)
  {
    // The first time, nothing is playing yet, so set it directly.
    delayLine.delay(heardTap, ms);
    tapMs[heardTap] = ms;
    delayFades[1 - heardTap]->fadeOut(0);
  }
  else if (fabsf(ms - tapMs[heardTap]) > 0.01f * ms) // ignore knob noise
  {
    const int nextTap = 1 - heardTap;
    delayLine.delay(nextTap, ms);
    tapMs[nextTap] = ms;
    delayFades[heardTap]->fadeOut(DELAY_FADE_MS);
    delayFades[nextTap]->fadeIn(DELAY_FADE_MS);
    fadeStartMs = millis();
    fading = true;
  }
}

// target rounded to a whole step, with hysteresis so a knob resting on a boundary doesn't flip
// between two steps. The screen rounds plainly, so right at a boundary it can be one off.
int stickyRound(float target, int &current)
{
  if (fabsf(target - current) > 0.6f)
  {
    current = static_cast<int>(lroundf(target));
  }
  return current;
}

int osc2Semitones(float value)
{
  static int current = 0;
  return stickyRound(value * 2.0f * OSC2_TUNE_RANGE - OSC2_TUNE_RANGE, current);
}

int wholeOctaves(float value)
{
  static int current = 0;
  return stickyRound((value * 2.0f - 1.0f) * OCTAVE_RANGE, current);
}

int pitchSemitones(float value)
{
  static int current = 0;
  return stickyRound((value * 2.0f - 1.0f) * PITCH_RANGE, current);
}

int driveType = DEFAULT_DRIVE_TYPE;

// Drive's curve before scaling, by type (see DriveType).
float driveShape(int type, float x)
{
  switch (type)
  {
  case DRIVE_ASYM:
    return tanhf(x + DRIVE_ASYMMETRY) - tanhf(DRIVE_ASYMMETRY);
  case DRIVE_HARD:
    return constrain(x, -1.0f, 1.0f);
  case DRIVE_FOLD:
    return sinf(x);
  default:
    return tanhf(x);
  }
}

// Puts Drive's curve for gain on waveshape1: the shape across -gain to gain, scaled so its peak
// is gain^-DRIVE_LEVEL_COMPENSATION (but no more than full scale). A small gain is as good as a
// straight line.
void setDriveCurve(int type, float gain)
{
  constexpr int TABLE_SIZE = 513; // a power of two plus one, as the waveshaper needs
  static float table[TABLE_SIZE];
  float peak = 0.0f;
  for (int i = 0; i < TABLE_SIZE; i++)
  {
    const float x = ((float)i / (TABLE_SIZE - 1)) * 2.0f - 1.0f;
    table[i] = driveShape(type, gain * x);
    peak = max(peak, fabsf(table[i]));
  }
  const float scale = min(1.0f, powf(gain, -DRIVE_LEVEL_COMPENSATION)) / peak;
  for (int i = 0; i < TABLE_SIZE; i++)
  {
    table[i] *= scale;
  }
  // The waveshaper frees its old curve as it takes the new one, so the audio code mustn't be
  // reading it meanwhile.
  AudioNoInterrupts();
  waveshape1.shape(table, TABLE_SIZE);
  AudioInterrupts();
}

// Rebuilds Drive's curve when its gain or type changes, ignoring knob noise.
void updateDrive(float drive)
{
  static int lastType = -1;
  static float lastGain = -1.0f;
  const float gain = DRIVE_MIN_GAIN * powf(DRIVE_MAX_GAIN / DRIVE_MIN_GAIN, drive);
  const bool typeChanged = driveType != lastType;
  lastType = driveType;
  if (typeChanged || fabsf(gain - lastGain) > 0.01f * gain)
  {
    setDriveCurve(driveType, gain);
    lastGain = gain;
  }
}

// The voice and Tone filters turn into full-scale noise when their cutoff gets too high for their
// damping. Each is a Chamberlin filter run twice a sample, stable only while f^2 + 2f/Q < 4, where
// f is pi * cutoff / sample rate, and the library stops f at about 1.28 (around 18kHz), which needs
// a Q of 1.09. This raises Q, when it has to, so the highest cutoff the modulation can reach,
// peakHz, stays stable.
// What the voice filters were last given at KEY_TRACK_CENTER_NOTE, for synthPrintFilter().
float sentCutoffHz = 0.0f;
float sentResonance = 0.0f;
float sentPeakHz = 0.0f;

float stableResonance(float resonance, float peakHz)
{
  constexpr float MAX_F = 1.282f; // AudioFilterStateVariable's cap
  // The library rounds the damping down, so the real edge sits a hair above the formula's (1.0885
  // against 1.0881 at the cap). 1% clears it; up to about 1.2 the output is the same as at 1.09.
  constexpr float MARGIN = 1.01f;
  const float f = min(MAX_F, (float)M_PI * peakHz / AUDIO_SAMPLE_RATE_EXACT);
  return max(resonance, MARGIN * 2.0f * f / (4.0f - f * f));
}

// How far the Tone filter's control input reaches at full scale: the whole span of the Tone knob,
// so full LFO Amount swings it across the range, as it does the params nudged in software.
const float TONE_OCTAVES = log2f(TONE_MAX_HZ / TONE_MIN_HZ);

void synthPrintFilter(Print &out)
{
  out.printf("Filter at middle C: cutoff %.0fHz, Q %.3f, highest reachable cutoff %.0fHz\n", sentCutoffHz, sentResonance,
             sentPeakHz);
}

void synthBegin()
{
  // Most of this is the delay line: DELAY_MAX_MS needs about 345 blocks of 2.9ms each.
  AudioMemory(AUDIO_MEMORY_BLOCKS);

  sgtl5000_1.enable();
  // The headphone amp sits at 0dB; the Volume param works through the DAC, which ramps smoothly.
  sgtl5000_1.volume(0.8f);
  sgtl5000_1.dacVolumeRamp();

  buildWaveCombos();
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    // Their levels come from applyWaveCombo() and each note: osc 1 and osc 2 match, and Osc Mix
    // balances them.
    oscillators[i]->frequencyModulation(LFO_PITCH_OCTAVES);
    supersaws[i]->frequencyModulation(LFO_PITCH_OCTAVES);
    detuneOscillators[i]->frequencyModulation(LFO_PITCH_OCTAVES);
    voiceFilters[i]->octaveControl(FILTER_ENV_OCTAVES);
  }
  toneFilter.octaveControl(TONE_OCTAVES);
  chorus.dryAndWetGain(CHORUS_GAIN);
  click.length(CLICK_MS);
  click.pitchMod(0.5f); // a steady pitch
  clickMixLeft.gain(0, 1.0f);
  clickMixLeft.gain(1, CLICK_LEVEL);
  applyWaveCombo(waveComboIndex);

  for (int ch = 0; ch < 4; ++ch)
  {
    voiceMixA.gain(ch, 0.35f);
    voiceMixB.gain(ch, 0.35f);
    voiceMixMain.gain(ch, 0.80f);
  }

  updateDrive(0.0f); // the waveshaper passes nothing until it has a curve

  constantOne.amplitude(1.0f);
  // 0 below 0, and the same above: shape() reallocates the table, so the audio code mustn't be
  // reading it meanwhile.
  static float floorTable[] = {0.0f, 0.0f, 1.0f};
  AudioNoInterrupts();
  filterEnvAmountFloor.shape(floorTable, 3);
  AudioInterrupts();

  amp1.gain(0.90f);
  reverbSend.gain(0.0f);
  // The plate reverb starts bypassed, passing its input straight through, so it's switched on here.
  // It puts out only its reverb unless told otherwise, as a send effect should.
  // Bypassed, the reverb skips its processing and puts out silence: while Reverb Mix is at 0, it
  // costs nothing.
  plateReverb.bypass_setMode(BYPASS_MODE_OFF);
  plateReverb.bypass_set(false);
  if (!plateReverb.isInitialized())
  {
    Serial.println("Plate reverb failed to start (out of memory?); it will be silent");
  }
  plateReverb.hidamp(REVERB_DAMPING);

  delayFeedback.gain(0, 0.5f);
  buildDelayLimiter();
  delayTone.setLowpass(0, DELAY_TONE_HZ, 0.707f);
  delayLine.delay(DELAY_HISTORY_TAP, DELAY_MAX_MS);
}

bool monoOut = DEFAULT_MONO_OUT;
bool velocityOn = DEFAULT_VELOCITY_ON;

AudioSynthLfo *const lfos[NUM_LFOS] = {&lfo1, &lfo2};
uint32_t lfoLastPeakMs[NUM_LFOS] = {};

void synthClick(bool downbeat)
{
  click.frequency(downbeat ? CLICK_DOWNBEAT_HZ : CLICK_BEAT_HZ);
  click.noteOn();
}

uint32_t synthLfoLastPeakMs(int lfo)
{
  return lfoLastPeakMs[lfo];
}

void synthUpdate()
{
  // The LFOs. Cutoff, the pitches, Amplitude, PWM, Tone and Filter Env take them through their mod
  // inputs; the rest are nudged here from where each LFO is, as of its last block. The sound uses
  // a copy of the values with the nudges, while the knobs, screen and patches keep the unmodulated
  // ones.
  static uint32_t lastPeaks[NUM_LFOS] = {};
  float lfoValue[NUM_LFOS] = {};
  // How far each LFO reaches each destination. Both targets on one destination add up.
  float lfoDepth[NUM_LFOS][NUM_LFO_DESTS] = {};
  for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
  {
    float hz = lfoHzFromParam(paramValues[lfoRateParams[lfo]]);
    float amount = paramValues[lfoAmountParams[lfo]];
    // LFO 1 can swing LFO 2's Rate and Amount, so LFO 2 comes second. The rate never swings off,
    // since an off LFO resets its phase.
    if (lfo == 1)
    {
      if (hz > 0.0f)
      {
        const float rate = paramValues[lfoRateParams[lfo]] + 0.5f * lfoDepth[0][LFO_DEST_LFO2_RATE] * lfoValue[0];
        hz = max(lfoHzFromParam(constrain(rate, 0.0f, 1.0f)), LFO_MIN_HZ);
      }
      amount = constrain(amount + 0.5f * lfoDepth[0][LFO_DEST_LFO2_AMOUNT] * lfoValue[0], 0.0f, 1.0f);
    }
    lfos[lfo]->frequency(hz);
    lfos[lfo]->shape(lfoShapes[lfo]);
    lfoValue[lfo] = lfos[lfo]->value();
    const uint32_t peaks = lfos[lfo]->peaks();
    if (peaks != lastPeaks[lfo])
    {
      lastPeaks[lfo] = peaks;
      lfoLastPeakMs[lfo] = max(millis(), 1UL);
    }

    for (int slot = 0; slot < NUM_LFO_TARGETS; ++slot)
    {
      lfoDepth[lfo][lfoTargets[lfo][slot]] += lfoDepthFromParam(amount);
    }
    lfoToOsc1.gain(lfo, lfoDepth[lfo][LFO_DEST_PITCH]);
    lfoToOsc2.gain(lfo, lfoDepth[lfo][LFO_DEST_PITCH] + lfoDepth[lfo][LFO_DEST_OSC2_PITCH]);
  }

  // A steady level plus each LFO, scaled back if together they'd swing it past silence.
  const float tremoloDepth = lfoDepth[0][LFO_DEST_AMPLITUDE] + lfoDepth[1][LFO_DEST_AMPLITUDE];
  const float tremoloScale = (tremoloDepth > 1.0f) ? 1.0f / tremoloDepth : 1.0f;
  tremoloMod.gain(0, 1.0f - 0.5f * tremoloDepth * tremoloScale);
  for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
  {
    tremoloMod.gain(1 + lfo, 0.5f * lfoDepth[lfo][LFO_DEST_AMPLITUDE] * tremoloScale);
  }

  // The params nudged in software, and their destinations. Each swings across its whole range at
  // full Amount.
  static constexpr struct
  {
    int param;
    int dest;
  } softwareTargets[] = {
      {PARAM_OSC_MIX, LFO_DEST_OSC_MIX},
      {PARAM_RESONANCE, LFO_DEST_RESONANCE},
      {PARAM_SUPERSAW_SPREAD, LFO_DEST_SUPERSAW_SPREAD},
      {PARAM_PAN, LFO_DEST_PAN},
      {PARAM_NOISE, LFO_DEST_NOISE},
  };
  float soundValues[NUM_PARAMS];
  memcpy(soundValues, paramValues, sizeof(soundValues));
  for (const auto &target : softwareTargets)
  {
    float &value = soundValues[target.param];
    for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
    {
      value += 0.5f * lfoDepth[lfo][target.dest] * lfoValue[lfo];
    }
    value = constrain(value, 0.0f, 1.0f);
  }

  // The pulse width, as the oscillators' shape input reads it: the param as a steady offset, and
  // each LFO swinging it up to LFO_PWM_DEPTH either way: osc 1 one way, osc 2 the other.
  const float pulseWidth = pulseWidthPercentFromParam(soundValues[PARAM_PULSE_WIDTH]) / 50.0f - 1.0f;
  pwmMod1.gain(0, pulseWidth);
  pwmMod2.gain(0, pulseWidth);
  for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
  {
    const float depth = 2.0f * LFO_PWM_DEPTH * lfoDepth[lfo][LFO_DEST_PULSE_WIDTH];
    pwmMod1.gain(1 + lfo, depth);
    pwmMod2.gain(1 + lfo, -depth);
  }

  float cutoff = cutoffHzFromParam(soundValues[PARAM_CUTOFF]);
  float reverbMix = reverbMixFromParam(soundValues[PARAM_REVERB]);
  const float room = reverbRoomFromParam(soundValues[PARAM_REVERB_ROOM]);
  currentOctaveShift = wholeOctaves(soundValues[PARAM_OCTAVE]) + pitchSemitones(soundValues[PARAM_PITCH]) / 12.0f +
                       bendOctavesFromParam(soundValues[PARAM_BEND]);
  currentOsc2Ratio = powf(2.0f, osc2Semitones(soundValues[PARAM_OSC2_TUNE]) / 12.0f) *
                     detuneRatioFromParam(soundValues[PARAM_DETUNE]);

  const float osc2Level = osc2LevelFromParam(soundValues[PARAM_OSC_MIX]);
  for (AudioMixer4 *mix : oscMixes)
  {
    mix->gain(0, 1.0f - osc2Level);
    mix->gain(1, osc2Level);
    mix->gain(3, 1.0f - osc2Level);
  }
  for (AudioSynthSupersaw *saw : supersaws)
  {
    saw->spread(supersawSpreadFromParam(soundValues[PARAM_SUPERSAW_SPREAD]));
    saw->mix(supersawMixFromParam(soundValues[PARAM_SUPERSAW_MIX]));
  }
  currentNoiseGain = NOISE_MAX_GAIN * noiseLevelFromParam(soundValues[PARAM_NOISE]);
  // At 0 amplitude the noise skips its work and sends nothing, and the voice mixers skip it too.
  pinkNoise.amplitude(currentNoiseGain > 0.0f ? 1.0f : 0.0f);

  // The filters' control input spans FILTER_ENV_OCTAVES, so scale each source's octaves into it.
  // Env Amt goes in as filterEnvAmount's level, which each LFO swings up to half the range either
  // way at full Amount, as the params nudged in software swing theirs. The mixer stops it at full
  // scale, and filterEnvAmountFloor at 0.
  const float filterEnvGain = filterEnvOctavesFromParam(soundValues[PARAM_FILTER_ENV_AMOUNT]) / FILTER_ENV_OCTAVES;
  filterEnvAmount.gain(0, filterEnvGain);
  float filterEnvPeakGain = filterEnvGain;
  for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
  {
    filterEnvAmount.gain(1 + lfo, 0.5f * lfoDepth[lfo][LFO_DEST_FILTER_ENV_AMOUNT]);
    filterEnvPeakGain += 0.5f * lfoDepth[lfo][LFO_DEST_FILTER_ENV_AMOUNT];
  }
  float modOctaves = min(filterEnvPeakGain, 1.0f) * FILTER_ENV_OCTAVES;
  for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
  {
    modOctaves += lfoDepth[lfo][LFO_DEST_CUTOFF] * LFO_CUTOFF_OCTAVES;
  }
  currentCutoffHz = cutoff;
  currentResonance = resonanceFromParam(soundValues[PARAM_RESONANCE]);
  currentFilterModOctaves = modOctaves;
  // The filter mixers clip at full scale, which is FILTER_ENV_OCTAVES.
  sentPeakHz = cutoff * powf(2.0f, min(modOctaves, FILTER_ENV_OCTAVES));
  sentCutoffHz = cutoff;
  sentResonance = stableResonance(currentResonance, sentPeakHz);
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    setVoiceFilter(i);
    filterMods[i]->gain(0, 1.0f);
    for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
    {
      filterMods[i]->gain(1 + lfo, lfoDepth[lfo][LFO_DEST_CUTOFF] * LFO_CUTOFF_OCTAVES / FILTER_ENV_OCTAVES);
    }
  }
  // size() also resets the reverb's input level, so it's only called when the room changes.
  static float lastRoom = -1.0f;
  if (room != lastRoom)
  {
    plateReverb.size(room);
    lastRoom = room;
  }
  reverbSend.gain(reverbMix > 0.0f ? REVERB_SEND_GAIN : 0.0f);
  if (plateReverb.bypass_get() != (reverbMix <= 0.0f))
  {
    plateReverb.bypass_set(reverbMix <= 0.0f);
  }
  // Each effect pulls the dry level down a little as it comes up, as the reverb always has.
  const float delayMix = delayMixFromParam(soundValues[PARAM_DELAY_MIX]);
  pannedMix.gain(0, (1.0f - 0.5f * reverbMix) * (1.0f - 0.5f * delayMix));
  pannedMix.gain(1, delayMix);
  // In mono, both sides average into the left and the right is silent. Pan does nothing there, so
  // it stays centered and the level matches stereo.
  panner.pan(monoOut ? 0.0f : panFromParam(soundValues[PARAM_PAN]));
  const float chorusHz = chorusHzFromParam(soundValues[PARAM_CHORUS]);
  chorus.mix(chorusHz > 0.0f ? CHORUS_MIX : 0.0f);
  if (chorusHz > 0.0f)
  {
    chorus.sweep(chorusHz, CHORUS_MIN_MS, CHORUS_MAX_MS, CHORUS_MAX_WOBBLE);
  }
  const float leftLevel = monoOut ? 0.5f : 1.0f;
  const float crossLevel = monoOut ? 0.5f : 0.0f;
  const float rightLevel = monoOut ? 0.0f : 1.0f;
  outMixLeft.gain(0, leftLevel);
  outMixLeft.gain(1, leftLevel * reverbMix);
  outMixLeft.gain(2, crossLevel);
  outMixLeft.gain(3, crossLevel * reverbMix);
  outMixRight.gain(0, rightLevel);
  outMixRight.gain(1, rightLevel * reverbMix);
  outMixRight.gain(2, rightLevel * CLICK_LEVEL);

  updateDrive(soundValues[PARAM_DRIVE]);
  // Tone: each LFO swings it up to half the knob's span either way at full Amount, as the params
  // nudged in software swing theirs. Butterworth's Q, unless it has to go higher to stay stable.
  const float toneHz = toneHzFromParam(soundValues[PARAM_TONE]);
  float toneModOctaves = 0.0f;
  for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
  {
    toneMod.gain(lfo, 0.5f * lfoDepth[lfo][LFO_DEST_TONE]);
    toneModOctaves += 0.5f * lfoDepth[lfo][LFO_DEST_TONE] * TONE_OCTAVES;
  }
  toneFilter.frequency(toneHz);
  toneFilter.resonance(stableResonance(0.707f, toneHz * powf(2.0f, min(toneModOctaves, TONE_OCTAVES))));
  updateDelayTime(delayMsFromParam(soundValues[PARAM_DELAY_TIME]));
  delayFeedback.gain(1, 0.5f * delayFeedbackFromParam(soundValues[PARAM_DELAY_FEEDBACK])); // see buildDelayLimiter()

  // Each call is a few I2C transfers, so ignore single-step jitter from the knob.
  static int lastVolumeStep = -1;
  const int volumeStep = dacVolumeStepFromParam(soundValues[PARAM_VOLUME]);
  if (lastVolumeStep < 0 || abs(volumeStep - lastVolumeStep) >= 2 || (volumeStep == 0) != (lastVolumeStep == 0))
  {
    lastVolumeStep = volumeStep;
    sgtl5000_1.dacVolume(static_cast<float>(volumeStep) / DAC_VOLUME_MAX_STEP);
  }

  float attackMs = attackMsFromParam(soundValues[PARAM_ATTACK]);
  float decayMs = decayMsFromParam(soundValues[PARAM_DECAY]);
  float sustainLevel = sustainLevelFromParam(soundValues[PARAM_SUSTAIN]);
  float releaseMs = releaseMsFromParam(soundValues[PARAM_RELEASE]);
  float filterAttackMs = attackMsFromParam(soundValues[PARAM_FILTER_ATTACK]);
  float filterDecayMs = decayMsFromParam(soundValues[PARAM_FILTER_DECAY]);
  float filterSustainLevel = sustainLevelFromParam(soundValues[PARAM_FILTER_SUSTAIN]);
  float filterReleaseMs = releaseMsFromParam(soundValues[PARAM_FILTER_RELEASE]);

  for (int i = 0; i < NUM_VOICES; ++i)
  {
    envelopes[i]->attack(attackMs);
    envelopes[i]->decay(decayMs);
    envelopes[i]->sustain(sustainLevel);
    envelopes[i]->release(releaseMs);
    filterEnvelopes[i]->attack(filterAttackMs);
    filterEnvelopes[i]->decay(filterDecayMs);
    filterEnvelopes[i]->sustain(filterSustainLevel);
    filterEnvelopes[i]->release(filterReleaseMs);

    if (voices[i].active)
    {
      setVoicePitch(i);
    }
    // A released note's noise keeps its level, so its envelope's release still has it to fade.
    setVoiceNoise(i);
  }
}
