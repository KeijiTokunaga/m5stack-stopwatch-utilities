#pragma once
#include "WeatherClock.h"
// 112px icons, centered at x=87/233/379, matching the approved 24cqw preview.
void weatherIcon(int cx,int cy,int code,bool available){
  const uint16_t cloud=rgb(179,182,185),sun=rgb(229,193,80),rain=rgb(93,183,211);
  auto line=[&](float x,float y,float xx,float yy,uint16_t color){frame.drawWideLine(cx+x,cy+y,cx+xx,cy+yy,5,color);};
  if(!available){line(-15,0,15,0,rgb(100,104,108));return;}
  if(code<=2){
    int sx=code?cx-17:cx,sy=code?cy-15:cy;
    frame.fillCircle(sx,sy,28,sun);frame.fillCircle(sx,sy,18,TFT_BLACK);
    for(int i=0;i<8;++i){float a=i*3.14159265f/4;
      frame.drawWideLine(sx+39*cosf(a),sy+39*sinf(a),sx+47*cosf(a),sy+47*sinf(a),4.5f,sun);
    }
    if(code==0)return;
  }
  bool wet=code>=51;
  uint16_t color=(code>=51&&code<=67)||(code>=80&&code<=82)?rain:cloud;
  int y=wet?-10:0;
  // Cubic cloud outline, stroked with round segments.
  auto curve=[&](float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3){
    float px=x0,py=y0;
    for(int i=1;i<=16;++i){float t=i/16.f,u=1-t;
      float x=u*u*u*x0+3*u*u*t*x1+3*u*t*t*x2+t*t*t*x3;
      float yy=u*u*u*y0+3*u*u*t*y1+3*u*t*t*y2+t*t*t*y3;
      line(px,py+y,x,yy+y,color);px=x;py=yy;
    }
  };
  if(code<=2)frame.fillRoundRect(cx-48,cy-20,96,47,20,TFT_BLACK);
  curve(-26,24,-56,24,-56,-15,-29,-18);
  curve(-29,-18,-25,-51,24,-48,29,-16);
  curve(29,-16,56,-16,57,24,30,24);
  line(-26,24+y,30,24+y,color);
  if((code>=51&&code<=67)||(code>=80&&code<=82)){
    for(int x=-24;x<=24;x+=24)line(x,30,x-6,46,rain);
  }else if((code>=71&&code<=77)||code==85||code==86){
    for(int x=-24;x<=24;x+=24){line(x-4,37,x+4,37,cloud);line(x,33,x,41,cloud);}
  }else if(code>=95){line(6,22,-7,36,sun);line(-7,36,8,36,sun);line(8,36,-5,49,sun);
  }else if(code==45||code==48){line(-33,37,33,37,cloud);line(-23,51,23,51,cloud);}
}
void paintWeatherFace(){
  frame.fillSprite(TFT_BLACK);frame.setTextDatum(middle_center);frame.setTextSize(1);
  auto clock=weather::clockJst(time(nullptr));
  frame.setFont(&fonts::Font2);frame.setTextColor(rgb(150,155,158));frame.drawString("OSAKA",233,49);
  frame.setTextColor(rgb(202,202,205));frame.setFont(&fonts::FreeSans24pt7b);frame.setTextSize(2.4f);
  frame.drawString(String(clock.hour)+":"+clock.minute,233,144);
  frame.setTextSize(1);
  bool today=weather::sameDay(forecast,time(nullptr));
  for(int i=0;i<3;++i)weatherIcon(87+i*146,280,forecast.periods[i],today&&forecast.periods[i]>=0);
  frame.setTextDatum(middle_center);frame.setFont(&fonts::Font2);
  const char* state=!clock.valid?"SYNCING TIME / JST":weatherBusy?"UPDATING":
    networkState==1?"CONNECTING":networkState==4?"NO WI-FI":weatherResult==3?"UPDATE FAILED / LAST DATA":
    !forecast.valid?"WAITING FOR WEATHER":!today?"WAITING FOR TODAY":weather::stale(forecast,millis(),time(nullptr))?"STALE WEATHER":"";
  frame.setTextColor(rgb(143,122,90));frame.drawString(state,233,368);
  frame.setTextColor(rgb(132,137,140));frame.drawString("Open-Meteo",233,425);
  frame.pushSprite(0,0);
}
