#pragma once
#include <array>
namespace condense {
struct Params {
 int style=0;
 float threshold=-18, ratio=4, attack=10, release=150, knee=6, range=60, mix=100, makeup=0, output=0, hp=100, lp=8000;
 bool hpOn=false, lpOn=false, external=false, listen=false, bypass=false, autoGain=false;
};
struct Meter {float input=-100,det=-100,gr=0,out=-100,autoDb=0;};
float reduction(const Params&, float db) noexcept;
class Engine {
public:
 void prepare(double sampleRate) noexcept;
 // Clears the audio state. The Auto Gain estimate survives, so a render started
 // after a transport stop or a new prepare matches what was playing before.
 void reset() noexcept;
 Meter process(float* const* audio,int channels,const float* const* side,int sideChannels,int samples,const Params&) noexcept;
private:
 void restartEstimate(const Params&) noexcept;
 struct BiquadState { double z1=0, z2=0; };
 struct ChannelState {
  BiquadState hp{}, lp{};
  double previous=0;

 };
 struct Filter {
  double frequency=-1, b0=0,b1=0,b2=0,a1=0,a2=0;
  void tune(double hz,double rate,bool high) noexcept;
  float tick(float x,BiquadState&) const noexcept;
 };
 Filter hp_,lp_;
 double dryPower_=0,wetPower_=0; // Auto Gain energies.
 std::array<ChannelState,2> channel_{};
 double sampleRate_=44100.0;
 Params smoothed_{};
 bool initialized_=false;
 float bypassMix_=0, opticalMix_=0, fetMix_=0;
 float listenMix_=0,autoMix_=0,colour_=0;
 double power_=0, envelope_=0, opticalSlow_=0;
 double autoDb_=0, autoAge_=0; // Correction in dB, seconds of programme behind it.
 Params estimated_{};          // Settings the Auto Gain estimate was measured with.
};
}
