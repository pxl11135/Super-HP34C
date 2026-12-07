#pragma once
#include "today_data.h"
static bool todayActive=false,todaySelect=true,todayRelease=true;
static int todayMonth=1,todayDay=1,todayDigit=0;
static uint16_t todayItem=0,todayEnd=0,todayFirst=0;
static unsigned todayOffset=0,todayNext=0;
static uint64_t todayRaw=0,todayStable=0;
static uint32_t todayChanged=0,todayTime=0;
static int todayMax(int m){static const uint8_t d[]={31,29,31,30,31,30,31,31,30,31,30,31};return d[m-1];}
static void todayDraw(){
 screen->fillScreen(0);screen->setTextSize(1);screen->setTextColor(1);screen->setTextWrap(false);screen->setCursor(0,0);
 char h[32];
 if(todaySelect){snprintf(h,sizeof(h),"TODAY   %02d/%02d",todayMonth,todayDay);screen->print(h);screen->drawFastHLine(48+6*(todayDigit+(todayDigit>=2)),7,6,1);screen->setCursor(0,12);screen->print("+: UP   -: DOWN");screen->setCursor(0,24);screen->print("ENTER: NEXT DIGIT");}
 else {snprintf(h,sizeof(h),"%02d/%02d %u/%u",todayMonth,todayDay,(unsigned)(todayItem<todayEnd?todayItem-todayFirst+1:0),(unsigned)(todayEnd-todayFirst));screen->print(h);
 String t=todayItem<todayEnd?String((const char*)todayBlob+todayOffsets[todayItem]):String("登録データなし");unsigned i=todayOffset;int x=0,y=8;
 while(i<t.length()){unsigned old=i;uint32_t c=jpDecode(t,i);if(c==0xFF5E)c=0x301C;int w=jpWidth(c);if(x+w>128){x=0;y+=12;}if(y+12>32){i=old;break;}jpGlyph(x,y,c);x+=w;}todayNext=i;
 }
 flushOLED();
}
static void todaySearch(){int n=(todayMonth-1)*31+todayDay-1;todayFirst=todayItem=todayDays[n];todayEnd=todayDays[n+1];todayOffset=0;todaySelect=false;todayDraw();}
static void todayExit(){todayActive=false;startupHeld=true;ui=0;apoActivity=millis();screenDirty=true;draw();}
static void todayStart(){if(!screen||wifiActive||prgm||matrix||fault>=0||layout==64||breakoutActive||jpActive){Console.println("TODAY requires RUN, Wi-Fi OFF, 32 layout");return;}ui=0;todayActive=true;todaySelect=true;todayDigit=0;todayRelease=true;todayRaw=todayStable=0;todayChanged=todayTime=millis();todayDraw();}
static void todayKey(int k){todayTime=millis();if(k==0160){if(todaySelect)todayExit();else{todaySelect=true;todayDigit=0;todayDraw();}return;}
 if(todaySelect){if(k==0163){if(++todayDigit>=4){todayDigit=0;todaySearch();return;}}else if(k==0143||k==0243){int delta=k==0143?1:-1;int &v=todayDigit<2?todayMonth:todayDay;int maxv=todayDigit<2?12:todayMax(todayMonth);int step=todayDigit%2==0?10:1;v+=delta*step;if(v>maxv)v=1;if(v<1)v=maxv;if(todayDay>todayMax(todayMonth))todayDay=todayMax(todayMonth);}todayDraw();return;}
 if(k==0163){if(todayItem<todayEnd){unsigned len=strlen((const char*)todayBlob+todayOffsets[todayItem]);if(todayNext<len)todayOffset=todayNext;else{todayItem++;if(todayItem>=todayEnd)todayItem=todayFirst;todayOffset=0;}}}else if(k==0143||k==0243){if(todayFirst<todayEnd){if(k==0143)todayItem=todayItem+1>=todayEnd?todayFirst:todayItem+1;else todayItem=todayItem==todayFirst?todayEnd-1:todayItem-1;todayOffset=0;}}todayDraw();}
static bool todayCommand(const String &s){if(s=="today"||s.startsWith("today ")){if(s=="today"){todayStart();return true;}String v=s.substring(6);if(v.length()!=4||!isDigit(v[0])||!isDigit(v[1])||!isDigit(v[2])||!isDigit(v[3])){Console.println("today MMDD");return true;}int m=v.substring(0,2).toInt(),d=v.substring(2).toInt();if(m<1||m>12||d<1||d>todayMax(m)){Console.println("Invalid date");return true;}todayStart();if(todayActive){todayMonth=m;todayDay=d;todaySearch();for(unsigned i=todayFirst;i<todayEnd;i++)Console.println((const char*)todayBlob+todayOffsets[i]);}return true;}if(!todayActive)return false;if(s=="calc")todayExit();else if(s=="clx"||s=="back")todayKey(0160);else if(s=="enter"||s=="next")todayKey(0163);else if(s=="+"||s=="up")todayKey(0143);else if(s=="-"||s=="down")todayKey(0243);else Console.println("TODAY: enter / + / - / clx / calc");return true;}
static void todayTick(){uint32_t now=millis();if(now-todayTime>=60000UL){todayExit();return;}uint64_t raw=matrixBits();if(todayRelease){if(raw)return;todayRelease=false;todayRaw=todayStable=0;todayChanged=now;return;}if(raw!=todayRaw){todayRaw=raw;todayChanged=now;}if(now-todayChanged>=20&&todayStable!=todayRaw){todayStable=todayRaw;int k=extensionKey(raw);if(k==0143||k==0243||k==0163||k==0160)todayKey(k);}}
