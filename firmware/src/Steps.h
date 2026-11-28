#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Pocket walking detector inspired by Sensors 2015, doi:10.3390/s151027230.
// This is a small streaming adaptation, not a reproduction of the published method.
// See docs/steps-algorithm.md for evidence, parameter choices and validation limits.
struct Steps {
  uint32_t count=0;
  // Hardware calibration: higher sensitivity lowers the noise floor in g.
  bool setSensitivity(unsigned value){
    if(value>2)return false;
    sensitivity_=value;restart();return true;
  }
  unsigned sensitivity() const {return sensitivity_;}
  float threshold() const {
    const float floors[]={.025f,.035f,.050f};
    return std::clamp(.55f*std::sqrt(power_),floors[sensitivity_],.20f);
  }
  unsigned cadence(uint32_t now) const {
    return streak_>=4&&now-lastPeak_<=1800&&period_>0
      ?unsigned(60000.f/period_+.5f):0;
  }
  // A missing sample / vibration interruption invalidates only the current bout.
  void restart(){
    ready_=false;positive_=false;streak_=0;period_=0;power_=0;
  }
  void reset(){count=0;restart();}
  void sample(uint32_t now,float x,float y,float z){
    float magnitude=std::sqrt(x*x+y*y+z*z);
    if(!std::isfinite(magnitude)||magnitude<.1f||magnitude>4.f){restart();return;}
    if(!ready_||now-previous_>200){
      restart();ready_=true;gravity_=magnitude;filtered_=0;previous_=now;return;
    }
    uint32_t dt=now-previous_;
    if(dt==0)return;
    previous_=now;
    // Time-based filters handle the aquarium's faster loop and render jitter.
    gravity_+=(magnitude-gravity_)*float(dt)/(600.f+dt);
    filtered_+=(magnitude-gravity_-filtered_)*float(dt)/(40.f+dt);
    power_+=(filtered_*filtered_-power_)*float(dt)/(1000.f+dt);
    float gate=threshold();
    if(!positive_){
      if(filtered_>=gate){positive_=true;peak_=filtered_;peakAt_=now;}
      return;
    }
    if(filtered_>peak_){peak_=filtered_;peakAt_=now;}
    if(now-peakAt_>1000){positive_=false;streak_=0;return;}
    // Require the opposite half-wave, not just a positive threshold crossing.
    if(filtered_>-gate)return;
    positive_=false;
    uint32_t halfWave=now-peakAt_;
    if(halfWave<60||halfWave>1000){streak_=0;return;}
    candidate(peakAt_);
  }
private:
  unsigned sensitivity_=1,streak_=0;
  uint32_t previous_=0,peakAt_=0,lastPeak_=0;
  float gravity_=1,filtered_=0,power_=0,peak_=0,period_=0;
  bool ready_=false,positive_=false;

  void candidate(uint32_t at){
    uint32_t interval=at-lastPeak_;lastPeak_=at;
    // 40–200 steps/min is an engineering walking envelope, not a demographic fit.
    if(!streak_||interval<300||interval>1500){streak_=1;period_=0;return;}
    if(streak_==1){streak_=2;period_=float(interval);return;}
    // Reject irregular impacts; abrupt pace changes must establish a fresh bout.
    // Every candidate updates lastPeak_, so fast vibration is not divided into gait.
    if(interval<period_*.65f||interval>period_*1.45f){streak_=1;period_=0;return;}
    period_+=.25f*(float(interval)-period_);
    unsigned added=streak_==3?4:streak_>=4?1:0;
    streak_=std::min(streak_+1,4u);
    count+=std::min(uint32_t(added),UINT32_MAX-count);
  }
  // ponytail: regular shaking/vehicle motion can resemble gait; use labeled pocket
  // recordings and a validated activity classifier if this ambiguity matters.
};

// Quiet IMU polling: thresholds are hardware tuning values (g and degrees/s).
struct StepIdle {
  static constexpr uint32_t quietMs=30000,activeMs=20,ecoMs=100;
  static constexpr float accelGate=.02f,gyroGate=3.f;
  bool eco=false,ready=false;
  uint32_t lastMotion=0;
  float x=0,y=0,z=0;
  void wake(uint32_t now){eco=false;ready=false;lastMotion=now;}
  uint32_t interval() const {return eco?ecoMs:activeMs;}
  void sample(uint32_t now,float ax,float ay,float az,float gx,float gy,float gz){
    if(!std::isfinite(ax)||!std::isfinite(ay)||!std::isfinite(az)||
       !std::isfinite(gx)||!std::isfinite(gy)||!std::isfinite(gz)){
      wake(now);return;
    }
    float dx=ax-x,dy=ay-y,dz=az-z;
    if(!ready||dx*dx+dy*dy+dz*dz>=accelGate*accelGate||
       gx*gx+gy*gy+gz*gz>=gyroGate*gyroGate){
      x=ax;y=ay;z=az;ready=true;lastMotion=now;eco=false;
    }else eco=uint32_t(now-lastMotion)>=quietMs;
  }
  // ponytail: polling reduces I2C/CPU work, not IMU chip power; use a verified
  // motion interrupt and sensor low-power mode if measured battery life needs it.
};
