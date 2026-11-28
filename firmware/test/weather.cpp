#include "Weather.h"
#include "Energy.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
#include <cstdio>
int main(int argc,char** argv){
  setenv("TZ","UTC",1);tzset();
  std::string body=R"JSON({"utc_offset_seconds":32400,"current":{"time":"2026-09-20T12:00","temperature_2m":27.3,"weather_code":3}})JSON";
  JsonDocument hourly;deserializeJson(hourly,body);
  for(int h=0;h<24;++h){
    char stamp[17];snprintf(stamp,sizeof(stamp),"2026-09-20T%02d:00",h);
    hourly["hourly"]["time"].add(stamp);
    hourly["hourly"]["weather_code"].add(h==6?0:h==12?3:h==18?61:1);
  }
  body.clear();serializeJson(hourly,body);
  Energy energy;energy.wake(100);
  assert(energy.brightness(30099,50,false)==15);
  assert(energy.brightness(30100,50,false)==0);
  energy.wake(30101);assert(energy.brightness(30101,50,false)==80);
  assert(strstr(weather::url,"daily=")==nullptr);
  weather::Forecast f;
  assert(weather::parse(body.c_str(),body.size(),100,f));
  assert(f.valid&&f.temperature>27&&f.code==3);
  assert(f.periods[0]==0&&f.periods[1]==3&&f.periods[2]==61);
  assert(weather::sameDay(f,f.observed));
  assert(!weather::sameDay(f,f.observed+86400));
  assert(!weather::stale(f,101,f.observed));
  assert(weather::stale(f,100+weather::refreshMs,f.observed));
  assert(weather::stale(f,101,f.observed+7201));
  assert(weather::stale(f,101,f.observed-3601));
  f.received=UINT32_MAX-100;assert(!weather::stale(f,100,f.observed));
  weather::Refresh schedule;
  assert(!schedule.due(f,100,f.observed));
  assert(schedule.due(f,100,f.observed,true));schedule.requested(100);
  assert(!schedule.due(f,101,f.observed,true));
  assert(schedule.due(f,101,f.observed,false,true)); // Wake bypasses retry and fresh cache.
  assert(schedule.due(f,60100,f.observed,true));
  weather::Forecast empty;
  assert(!schedule.due(empty,60100-1,f.observed));
  assert(schedule.due(empty,60100,f.observed));
  schedule.requested(UINT32_MAX-100);
  assert(!schedule.due(empty,100,f.observed));
  assert(schedule.due(empty,60000,f.observed));
  std::string altered;
  auto reject=[&](const std::string& bad){
    auto old=f;assert(!weather::parse(bad.c_str(),bad.size(),300,f));
    assert(f.received==old.received&&f.temperature==old.temperature);
  };
  for(const auto& mutation:{std::pair<const char*,const char*>("27.3","null"),{"27.3",R"("27.3")"},{"27.3","999"},{"32400","0"},{"2026-09-20T12:00","2026-09-20T25:00"}}){
    altered=body;auto pos=altered.find(mutation.first);assert(pos!=std::string::npos);
    altered.replace(pos,strlen(mutation.first),mutation.second);reject(altered);
  }
  for(int h:{6,12,18}){
    JsonDocument bad;deserializeJson(bad,body);bad["hourly"]["weather_code"][h]=nullptr;
    altered.clear();serializeJson(bad,altered);reject(altered);
  }
  JsonDocument bad;deserializeJson(bad,body);
  bad["hourly"]["time"][6]="2026-09-21T06:00";
  altered.clear();serializeJson(bad,altered);reject(altered);
  deserializeJson(bad,body);bad["hourly"]["weather_code"][18]=100;
  altered.clear();serializeJson(bad,altered);reject(altered);
  reject("{}");reject(body.substr(0,body.size()/2));reject(std::string(12289,' '));
  assert(weather::codeValid(99)&&!weather::codeValid(100));
  assert(std::string(weather::description(95))=="Thunderstorm");
  if(argc>1){
    std::ifstream file(argv[1]);assert(file.good());std::string live((std::istreambuf_iterator<char>(file)),{});
    assert(weather::parse(live.c_str(),live.size(),400,f));
    printf("LIVE: %.1f C, %s, %s JST\n",f.temperature,weather::description(f.code),f.localTime);
  }
  puts("PASS: forecast parsing, missing/invalid data, cache preservation, freshness, retry throttling, rollover");
}
