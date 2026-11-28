#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include "Steps.h"

// Synthetic signals check logic, not real-world accuracy.
struct Trial {
  Steps s;
  uint32_t now=0;
  void rest(int ms=2000){
    for(int t=0;t<ms;t+=20){s.sample(now,0,0,1.f+.005f*std::sin(t));now+=20;}
  }
  void walk(int cycles,int period=500,float amplitude=.3f,int axis=2,int dt=20,bool harmonic=false){
    for(int t=0;t<cycles*period;t+=dt){
      float phase=6.2831853f*t/period;
      float g=1.f+amplitude*(std::sin(phase)+(harmonic?.25f*std::sin(2*phase):0));
      s.sample(now,axis==0?g:0,axis==1?g:0,axis==2?g:0);now+=dt;
    }
  }
};
int main(){
  StepIdle idle;
  idle.sample(100,0,0,1,0,0,0);
  idle.sample(30099,.005f,0,1,0,0,.5f);assert(!idle.eco);
  idle.sample(30100,0,0,1,0,0,0);assert(idle.eco&&idle.interval()==100);
  idle.sample(30200,0,0,1,0,0,4);assert(!idle.eco&&idle.interval()==20);
  idle.sample(60200,0,0,1,0,0,0);assert(idle.eco);
  idle.sample(60300,.03f,0,1,0,0,0);assert(!idle.eco);
  idle.sample(90300,.03f,0,1,0,0,0);assert(idle.eco);
  idle.sample(90400,NAN,0,1,0,0,0);assert(!idle.eco&&!idle.ready);
  idle.sample(UINT32_MAX-100,0,0,1,0,0,0);
  idle.sample(29898,0,0,1,0,0,0);assert(!idle.eco);
  idle.sample(29899,0,0,1,0,0,0);assert(idle.eco);
  idle.wake(30000);assert(!idle.eco);
  // End-to-end: quiet polling then a weak walk, including its first few steps.
  Steps resumed;StepIdle monitor;uint32_t clock=0;
  for(;clock<31000;clock+=monitor.interval()){
    monitor.sample(clock,0,0,1,0,0,0);resumed.sample(clock,0,0,1);
  }
  assert(monitor.eco&&resumed.count==0);
  uint32_t start=clock;
  for(;clock-start<60000;clock+=monitor.interval()){
    float z=1.f+.09f*std::sin(6.2831853f*(clock-start)/600.f);
    monitor.sample(clock,0,0,z,0,0,0);resumed.sample(clock,0,0,z);
  }
  assert(!monitor.eco&&resumed.count>=99&&resumed.count<=100);
  std::puts("PASS: idle timeout, noise, gyro/accel wake, invalid input, wrap, walking after eco");
  Trial t;t.rest();assert(t.s.count==0);
  t.walk(1);t.rest(3000);assert(t.s.count==0);
  t.walk(100);assert(t.s.count==100);
  assert(t.s.cadence(t.now)>=118&&t.s.cadence(t.now)<=122);
  t.rest();assert(t.s.cadence(t.now)==0);
  std::puts("PASS: stationary noise, isolated impact, 100 regular steps, cadence timeout");

  for(int axis=0;axis<3;++axis)for(int dt:{5,20,40}){
    Trial a;a.rest();a.walk(100,600,.3f,axis,dt);assert(a.s.count==100);
  }
  for(int period:{400,600,1000}){
    Trial a;a.rest();a.walk(100,period,.09f);assert(a.s.count==100);
  }
  Trial harmonics;harmonics.rest();harmonics.walk(100,600,.3f,2,20,true);assert(harmonics.s.count==100);
  std::puts("PASS: 3 axes, 25/50/200 Hz, weak steps, slow/fast walking, secondary bumps");

  for(int period:{100,200,250}){
    Trial a;a.rest();a.walk(100,period);assert(a.s.count==0);
  }
  Trial irregular;irregular.rest();
  for(int i=0;i<40;++i){irregular.walk(1,400);irregular.walk(1,1200);}
  assert(irregular.s.count==0);
  Trial shortBouts;shortBouts.rest();shortBouts.walk(3);shortBouts.rest(3000);shortBouts.walk(3);
  assert(shortBouts.s.count==0);
  std::puts("PASS: fast vibration, irregular motion, separate short bouts");

  Trial pace;pace.rest();pace.walk(20,600);auto before=pace.s.count;
  pace.walk(20,400);assert(pace.s.count>=before+17&&pace.s.count<=before+20);
  assert(pace.s.cadence(pace.now)>=145&&pace.s.cadence(pace.now)<=155);
  Trial wrap;wrap.now=UINT32_MAX-1000;wrap.rest();wrap.walk(100);assert(wrap.s.count==100);
  wrap.s.sample(wrap.now,NAN,0,1);wrap.now+=20;wrap.walk(10);assert(wrap.s.count==110);
  wrap.s.sample(wrap.now,0,0,5);wrap.now+=20;wrap.walk(10);assert(wrap.s.count==120);
  wrap.s.sample(wrap.now,std::numeric_limits<float>::infinity(),0,0);
  wrap.now+=300;wrap.rest();wrap.walk(10);assert(wrap.s.count==130);
  wrap.s.count=UINT32_MAX-1;wrap.walk(10);assert(wrap.s.count==UINT32_MAX);
  std::puts("PASS: pace adaptation, timestamp wrap, invalid samples, overflow saturation");

  Trial gap;gap.rest();gap.walk(3);gap.now+=300;gap.walk(3);assert(gap.s.count==0);
  gap.s.count=42;gap.s.restart();assert(gap.s.count==42);
  assert(!gap.s.setSensitivity(3));assert(gap.s.sensitivity()==1);
  for(unsigned i=0;i<3;++i){
    assert(gap.s.setSensitivity(i));assert(gap.s.count==42);
    assert(std::isfinite(gap.s.threshold()));
  }
  gap.s.reset();assert(gap.s.count==0&&gap.s.sensitivity()==2);
  Trial duplicate;duplicate.rest();
  for(int i=0;i<1000;++i)duplicate.s.sample(duplicate.now,0,0,i%2?.5f:1.5f);
  assert(duplicate.s.count==0);
  std::puts("PASS: sample gaps, vibration interruption, sensitivity validation, reset, duplicate timestamps");
}
