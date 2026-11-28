#include <cassert>
#include <string>
#include "Battery.h"
#include "Screens.h"
#include "Quote.h"
#include "Energy.h"
#include "Portal.h"
#include "Location.h"
int main(){
 Energy energy;energy.wake(100);
 assert(energy.brightness(15099,50,false)==80);
 assert(energy.brightness(15100,50,false)==15);
 assert(energy.brightness(30100,50,false)==0);
 assert(energy.brightness(30100,50,true)==120);
 assert(energy.refresh(20,false)==15000&&energy.refresh(10,false)==0&&energy.refresh(50,false)==5000);
 assert(energy.refresh(10,true)==5000);
 energy.wake(UINT32_MAX-100);assert(energy.brightness(100,50,false)==80);
 energy.wake(1005);assert(energy.brightness(1000,50,false)==80);
 energy.wake(1);assert(energy.brightness(UINT32_MAX,50,false)==80);
 PortalTimer portal;
 assert(!portal.expired(0)&&!portal.expired(200000));
 portal.start(50002);
 assert(!portal.expired(50000)&&!portal.expired(50001)&&!portal.expired(50002));
 assert(!portal.expired(170001)&&portal.expired(170002));
 portal.start(UINT32_MAX-1000);
 assert(!portal.expired(100)&&portal.expired(119000));
 portal.start(1);
 assert(!portal.expired(UINT32_MAX));
 portal.stop();
 assert(!portal.expired(500000));
 portal.touch(100000);
 assert(!portal.expired(220000));
 portal.start(1);
 portal.touch(100000);
 assert(!portal.expired(219999)&&portal.expired(220000));
 setenv("TZ","UTC",1);tzset();
 aquarium::Screens s;assert(s.dollar());
 for(int app=0;app<aquarium::Screens::count;++app){
   s.openMenu();assert(s.menu&&!s.dollar()&&!s.tank());
   s.selected=app;s.launch();assert(!s.menu&&static_cast<int>(s.app)==app);
   s.openMenu();assert(s.selected==app);
 }
 s.selected=aquarium::Screens::count-1;s.next();assert(s.selected==0);
 for(int first=0;first<=s.count-s.visible;++first){
   s.first=first;
   for(int row=0;row<s.visible;++row)assert(s.hit(233,s.top+row*(s.rowHeight+s.rowGap))==first+row);
   assert(s.hit(87,130)==-1&&s.hit(378,130)==-1&&s.hit(233,s.top+s.rowHeight)==-1&&s.hit(233,s.top+s.visible*(s.rowHeight+s.rowGap))==-1);
 }
 s.selected=7;s.launch();assert(s.location()&&!s.dollar());
 s.openMenu();s.selected=8;s.launch();assert(s.steps()&&!s.location());
 s.openMenu();assert(s.first==4&&s.selected==8);
 s.next();assert(s.first==0&&s.selected==0);
 for(int i=0;i<20;++i)s.scroll(1);
 assert(s.first==4&&s.selected>=4&&s.selected<9);
 for(int i=0;i<20;++i)s.scroll(-1);
 assert(s.first==0&&s.selected<5);
 s.selected=2;s.launch();assert(s.battery()&&!s.dollar());
 s.openMenu();s.selected=1;s.launch();assert(s.tank()&&!s.battery());
 s.openMenu();s.selected=5;s.launch();assert(s.weather()&&!s.dollar()&&!s.pomodoro());
 s.openMenu();s.selected=6;s.launch();assert(s.paradise()&&!s.weather()&&!s.pomodoro());
 aquarium::Battery b;assert(b.update(-1,false)==-1);assert(b.update(70,false)==70);assert(b.update(75,false)==70);assert(b.update(80,true)==80);assert(b.update(101,true)==80);
 std::string valid=R"({"symbol":"USD_JPY","bid":"153.490","ask":"153.587","timestamp":"2026-09-09T22:04:38.478Z","status":"OPEN"})";
 Quote q;assert(parseQuote((const uint8_t*)valid.data(),valid.size(),100,q));assert(q.open&&q.bid==153.49);
 assert(!quoteStale(q,101,q.epoch));assert(quoteStale(q,15101,q.epoch));assert(quoteStale(q,101,q.epoch+31));
 q.received=UINT32_MAX-100;assert(!quoteStale(q,100,q.epoch));
 for(auto change:{std::make_pair("153.490","nan"),std::make_pair("153.490","153x"),std::make_pair("153.587","100"),std::make_pair("USD_JPY","EUR_JPY"),std::make_pair("OPEN","BOGUS")}){
 auto bad=valid;bad.replace(bad.find(change.first),strlen(change.first),change.second);assert(!parseQuote((const uint8_t*)bad.data(),bad.size(),100,q));}
 assert(!parseQuote((const uint8_t*)"{}",2,100,q));
 assert(location::validBssid("00:11:22:33:44:55"));
 assert(!location::validBssid("02:11:22:33:44:55"));
 assert(!location::validBssid("ff:ff:ff:ff:ff:ff"));
 assert(!location::validBssid("00:00:5e:12:34:56"));
 location::Fix fix;
 std::string position=R"({"lat":35.681236,"lng":139.767125,"accuracy":42.5})";
 assert(location::parseFix((const uint8_t*)position.data(),position.size(),fix));
 assert(fix.valid&&fix.lat==35.681236&&fix.lng==139.767125&&fix.accuracy==42.5);
 const char* invalidPosition="{\"lat\":91,\"lng\":0,\"accuracy\":1}";
 assert(!location::parseFix((const uint8_t*)invalidPosition,strlen(invalidPosition),fix));
}
