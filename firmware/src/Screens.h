#pragma once
namespace aquarium {
enum class App { Dollar, Aquarium, Battery, Wifi, Pomodoro, Weather, Paradise, Location, Steps };
struct Screens {
  App app=App::Dollar;
  bool menu=false;
  int selected=0, first=0;
  static constexpr int count=9, visible=5, left=88, top=113, width=290, rowHeight=43, rowGap=8;
  void reveal(){
    if(selected<first)first=selected;
    if(selected>=first+visible)first=selected-visible+1;
  }
  void openMenu(){selected=static_cast<int>(app);reveal();menu=true;}
  void next(){selected=(selected+1)%count;reveal();}
  void scroll(int direction){
    first+=direction;
    if(first<0)first=0;
    if(first>count-visible)first=count-visible;
    if(selected<first)selected=first;
    if(selected>=first+visible)selected=first+visible-1;
  }
  void launch(){app=static_cast<App>(selected);menu=false;}
  int hit(int x,int y) const {
    if(x<left||x>=left+width||y<top)return -1;
    int row=(y-top)/(rowHeight+rowGap);
    return row<visible&&first+row<count&&(y-top)%(rowHeight+rowGap)<rowHeight?first+row:-1;
  }
  bool dollar() const {return !menu&&app==App::Dollar;}
  bool tank() const {return !menu&&app==App::Aquarium;}
  bool battery() const {return !menu&&app==App::Battery;}
  bool pomodoro() const {return !menu&&app==App::Pomodoro;}
  bool weather() const {return !menu&&app==App::Weather;}
  bool paradise() const {return !menu&&app==App::Paradise;}
  bool location() const {return !menu&&app==App::Location;}
  bool steps() const {return !menu&&app==App::Steps;}
  const char* name() const {
    if(menu)return "menu";
    switch(app){case App::Aquarium:return "aquarium";case App::Battery:return "battery";case App::Wifi:return "setup";case App::Pomodoro:return "pomodoro";case App::Weather:return "weather";case App::Paradise:return "paradise";case App::Location:return "location";case App::Steps:return "steps";default:return "fx";}
  }
};
}
