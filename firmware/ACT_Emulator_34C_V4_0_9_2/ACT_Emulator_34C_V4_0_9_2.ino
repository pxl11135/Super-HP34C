#include <Arduino.h>
#include <hardware/clocks.h>
#include <hardware/pll.h>
#include <hardware/structs/clocks.h>
#include <pico/platform.h>
#include <hardware/xosc.h>
#include <hardware/gpio.h>
#include <hardware/adc.h>
#include <hardware/structs/padsbank0.h>
#include <hardware/structs/iobank0.h>
#include <hardware/sync.h>
#include <hardware/structs/rosc.h>
#include <hardware/regs/rosc.h>
#include <tusb.h>
#include "hardware/powman.h"
#include "hardware/structs/powman.h"
#include <WiFi.h>
#include "safe_console.h"
#include <WebServer.h>
#include <Wire.h>
#include <LittleFS.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <Adafruit_SSD1306.h>
#include "act_core.h"
#include "rom34c.h"
#include "memory_image.h"
#include "engineering.h"
Adafruit_SH1106G sh(128,64,&Wire,-1,100000,100000);
Adafruit_SSD1306 ss(128,64,&Wire,-1,100000,100000);
Adafruit_SSD1306 ss32(128,32,&Wire,-1,100000,100000);
Adafruit_GFX *screen=nullptr;
int layout=33; // logical height; 33 = native SSD1306 128x32
bool useSSD=true;
bool wifiActive=false;
static uint32_t bootClockKHz=0;
static bool wifiTransition=false;
// 0=none, 1=start, 2=stop. Main-loop only.
static uint8_t wifiRequest=0;
static bool wifiWaitRelease=false;
static void queueWifi(uint8_t request, bool physical);
static void serviceWifiRequest();
static bool wifiBlocksAPO(){return wifiRequest!=0 || wifiActive || wifiTransition || WiFi.isPoweredOn();}
void libraryOpen(); void libraryDraw(); bool libraryKey(unsigned k); bool libraryCommand(String s);
void wifiStart(); void wifiStop(); void command(String s); void wifiPoll();
struct SeenStep { char code[12]; char mnemonic[12]; bool valid; };
SeenStep seen[1000]={};
void clearSeen(){memset(seen,0,sizeof(seen));}
const char* mnemonic(const char* code);

bool fsOK=false,haveSave=false,pending=false; int activeSlot=-1; uint32_t saves=0,skips=0,lastAction=0;
int ui=0, menuIndex=0, setupIndex=0; // 0 calculator, 1 menu, 2 stack, 3 setup, 4 info, 5 memory
uint8_t brightness=16;
bool turbo=true, running=true, prgm=false, matrix=false;
uint8_t addr=0x3c;
char shown[32]="";
bool shownTurbo=false, shownPrgm=false, shownFault=false, screenDirty=true;
unsigned oledUpdates=0;
void setup();
void loop();
const uint8_t cols[]={20,21,26,27,28};
static constexpr uint8_t PGM_RUN_PIN=2;
static constexpr bool PGM_SWITCH_HIGH=true; // open=PGM, GND=RUN; internal pull-up retained
static bool pgmRaw=false, pgmStable=false;
static uint32_t pgmChanged=0;
static uint32_t apoActivity=0;
static bool pgmSwitchMoved(){return bool(digitalRead(PGM_RUN_PIN))!=pgmStable;}

const char *names[]={"0","1","2","3","4","5","6","7","8","9","enter","+","-","*","/",".","rs","chs","clx","f","g","h","a","b","gsb","gto","sto","rcl","swap","eex"};
const uint8_t codes[]={0102,0322,0321,0320,0142,0141,0140,0242,0241,0240,0163,0143,0243,0323,0103,0101,0100,0162,0160,0061,0060,0220,0064,0063,0062,0223,0222,0221,0224,0161};
// Full HP34C physical matrix. K1..K7, Column 1..5.
// Wiring inferred from Spice matrix (HP33C schematic / HP31E) and HP34C ROM key positions.
// Upper two rows require verification on the actual HP34C keyboard.
const int keys[7][5]={
 {-1,0103,0102,0101,0100}, // K1: / 0 . R/S
 {-1,0323,0322,0321,0320}, // K2: * 1 2 3
 {-1,0143,0142,0141,0140}, // K3: + 4 5 6
 {-1,0243,0242,0241,0240}, // K4: - 7 8 9
 {-1,0163,0162,0161,0160}, // K5: ENTER CHS EEX CLX
 {0224,0223,0222,0221,0220}, // K6: swap GTO STO RCL h
 {0064,0063,0062,0061,0060}  // K7: A B GSB f g
};
void oled(bool ssd){useSSD=ssd;screen=nullptr;
  if(layout==33){if(ss32.begin(SSD1306_SWITCHCAPVCC,addr))screen=&ss32;}
  else if(ssd){if(ss.begin(SSD1306_SWITCHCAPVCC,addr))screen=&ss;}
  else if(sh.begin(addr,true))screen=&sh;
  if(screen)screen->setTextColor(1);screenDirty=true;Wire.setClock(100000);
}
void flushOLED(){if(screen==&sh)sh.display();else if(screen==&ss32)ss32.display();else if(screen==&ss)ss.display();}


static void previewNeighbors(int step);
void programLine(int step,int y,bool selected){
  if(step<0||step>=1000||!seen[step].valid)return;
  if(selected)screen->fillRect(0,y,128,10,1);
  screen->setTextColor(selected?0:1);screen->setTextSize(1);
  char n[5];snprintf(n,sizeof(n),"%03d",step);
  screen->setCursor(0,y+1);screen->print(n);
  screen->setCursor(72-6*strlen(seen[step].code),y+1);screen->print(seen[step].code);
  screen->setCursor(78,y+1);screen->print(seen[step].mnemonic);
  screen->setTextColor(1);
}
void textDisplay(char *b){unsigned n=0;if(!(act_reg->flags&F_DISPLAY_ON)){strcpy(b,"off");return;}if((act_reg->b[12]&4)||(act_reg->b[12]==2&&act_reg->a[12]==8))b[n++]='-';for(int i=12;i>=3;i--){unsigned a=act_reg->a[i]&15,v=act_reg->b[i];b[n++]=v==6?(a==9?'-':' '):"0123456789rHoPE "[a];if(v!=6&&(v&3))b[n++]=(v&3)==3?',':'.';}while(n&&b[n-1]==' ')n--;b[n]=0;}
// Thin 10x21 stroke font; one-pixel lines.
void thinDigit(char c,int x,int y,int height){
 switch(c){
 case '0':
  screen->drawLine(x+2,y+(0*height+10)/20,x+5,y+(0*height+10)/20,1);
  screen->drawLine(x+5,y+(0*height+10)/20,x+7,y+(2*height+10)/20,1);
  screen->drawLine(x+7,y+(2*height+10)/20,x+7,y+(18*height+10)/20,1);
  screen->drawLine(x+7,y+(18*height+10)/20,x+5,y+(20*height+10)/20,1);
  screen->drawLine(x+5,y+(20*height+10)/20,x+2,y+(20*height+10)/20,1);
  screen->drawLine(x+2,y+(20*height+10)/20,x+0,y+(18*height+10)/20,1);
  screen->drawLine(x+0,y+(18*height+10)/20,x+0,y+(2*height+10)/20,1);
  screen->drawLine(x+0,y+(2*height+10)/20,x+2,y+(0*height+10)/20,1);
  break;
 case '1':
  screen->drawLine(x+1,y+(4*height+10)/20,x+4,y+(0*height+10)/20,1);
  screen->drawLine(x+4,y+(0*height+10)/20,x+4,y+(20*height+10)/20,1);
  screen->drawLine(x+1,y+(20*height+10)/20,x+7,y+(20*height+10)/20,1);
  break;
 case '2':
  screen->drawLine(x+0,y+(3*height+10)/20,x+2,y+(0*height+10)/20,1);
  screen->drawLine(x+2,y+(0*height+10)/20,x+5,y+(0*height+10)/20,1);
  screen->drawLine(x+5,y+(0*height+10)/20,x+7,y+(2*height+10)/20,1);
  screen->drawLine(x+7,y+(2*height+10)/20,x+7,y+(7*height+10)/20,1);
  screen->drawLine(x+7,y+(7*height+10)/20,x+0,y+(18*height+10)/20,1);
  screen->drawLine(x+0,y+(18*height+10)/20,x+0,y+(20*height+10)/20,1);
  screen->drawLine(x+0,y+(20*height+10)/20,x+7,y+(20*height+10)/20,1);
  break;
 case '3':
  screen->drawLine(x+0,y+(2*height+10)/20,x+2,y+(0*height+10)/20,1);
  screen->drawLine(x+2,y+(0*height+10)/20,x+5,y+(0*height+10)/20,1);
  screen->drawLine(x+5,y+(0*height+10)/20,x+7,y+(2*height+10)/20,1);
  screen->drawLine(x+7,y+(2*height+10)/20,x+7,y+(7*height+10)/20,1);
  screen->drawLine(x+7,y+(7*height+10)/20,x+5,y+(10*height+10)/20,1);
  screen->drawLine(x+5,y+(10*height+10)/20,x+2,y+(10*height+10)/20,1);
  screen->drawLine(x+5,y+(10*height+10)/20,x+7,y+(12*height+10)/20,1);
  screen->drawLine(x+7,y+(12*height+10)/20,x+7,y+(18*height+10)/20,1);
  screen->drawLine(x+7,y+(18*height+10)/20,x+5,y+(20*height+10)/20,1);
  screen->drawLine(x+5,y+(20*height+10)/20,x+2,y+(20*height+10)/20,1);
  screen->drawLine(x+2,y+(20*height+10)/20,x+0,y+(18*height+10)/20,1);
  break;
 case '4':
  screen->drawLine(x+5,y+(20*height+10)/20,x+5,y+(0*height+10)/20,1);
  screen->drawLine(x+5,y+(0*height+10)/20,x+0,y+(13*height+10)/20,1);
  screen->drawLine(x+0,y+(13*height+10)/20,x+7,y+(13*height+10)/20,1);
  break;
 case '5':
  screen->drawLine(x+7,y+(0*height+10)/20,x+0,y+(0*height+10)/20,1);
  screen->drawLine(x+0,y+(0*height+10)/20,x+0,y+(9*height+10)/20,1);
  screen->drawLine(x+0,y+(9*height+10)/20,x+5,y+(9*height+10)/20,1);
  screen->drawLine(x+5,y+(9*height+10)/20,x+7,y+(11*height+10)/20,1);
  screen->drawLine(x+7,y+(11*height+10)/20,x+7,y+(18*height+10)/20,1);
  screen->drawLine(x+7,y+(18*height+10)/20,x+5,y+(20*height+10)/20,1);
  screen->drawLine(x+5,y+(20*height+10)/20,x+2,y+(20*height+10)/20,1);
  screen->drawLine(x+2,y+(20*height+10)/20,x+0,y+(18*height+10)/20,1);
  break;
 case '6':
  screen->drawLine(x+7,y+(2*height+10)/20,x+5,y+(0*height+10)/20,1);
  screen->drawLine(x+5,y+(0*height+10)/20,x+2,y+(0*height+10)/20,1);
  screen->drawLine(x+2,y+(0*height+10)/20,x+0,y+(4*height+10)/20,1);
  screen->drawLine(x+0,y+(4*height+10)/20,x+0,y+(18*height+10)/20,1);
  screen->drawLine(x+0,y+(18*height+10)/20,x+2,y+(20*height+10)/20,1);
  screen->drawLine(x+2,y+(20*height+10)/20,x+5,y+(20*height+10)/20,1);
  screen->drawLine(x+5,y+(20*height+10)/20,x+7,y+(18*height+10)/20,1);
  screen->drawLine(x+7,y+(18*height+10)/20,x+7,y+(11*height+10)/20,1);
  screen->drawLine(x+7,y+(11*height+10)/20,x+5,y+(9*height+10)/20,1);
  screen->drawLine(x+5,y+(9*height+10)/20,x+2,y+(9*height+10)/20,1);
  screen->drawLine(x+2,y+(9*height+10)/20,x+0,y+(11*height+10)/20,1);
  break;
 case '7':
  screen->drawLine(x+0,y+(0*height+10)/20,x+7,y+(0*height+10)/20,1);
  screen->drawLine(x+7,y+(0*height+10)/20,x+2,y+(20*height+10)/20,1);
  break;
 case '8':
  screen->drawLine(x+2,y+(10*height+10)/20,x+0,y+(8*height+10)/20,1);
  screen->drawLine(x+0,y+(8*height+10)/20,x+0,y+(2*height+10)/20,1);
  screen->drawLine(x+0,y+(2*height+10)/20,x+2,y+(0*height+10)/20,1);
  screen->drawLine(x+2,y+(0*height+10)/20,x+5,y+(0*height+10)/20,1);
  screen->drawLine(x+5,y+(0*height+10)/20,x+7,y+(2*height+10)/20,1);
  screen->drawLine(x+7,y+(2*height+10)/20,x+7,y+(8*height+10)/20,1);
  screen->drawLine(x+7,y+(8*height+10)/20,x+5,y+(10*height+10)/20,1);
  screen->drawLine(x+5,y+(10*height+10)/20,x+2,y+(10*height+10)/20,1);
  screen->drawLine(x+2,y+(10*height+10)/20,x+0,y+(12*height+10)/20,1);
  screen->drawLine(x+0,y+(12*height+10)/20,x+0,y+(18*height+10)/20,1);
  screen->drawLine(x+0,y+(18*height+10)/20,x+2,y+(20*height+10)/20,1);
  screen->drawLine(x+2,y+(20*height+10)/20,x+5,y+(20*height+10)/20,1);
  screen->drawLine(x+5,y+(20*height+10)/20,x+7,y+(18*height+10)/20,1);
  screen->drawLine(x+7,y+(18*height+10)/20,x+7,y+(12*height+10)/20,1);
  screen->drawLine(x+7,y+(12*height+10)/20,x+5,y+(10*height+10)/20,1);
  break;
 case '9':
  screen->drawLine(x+0,y+(18*height+10)/20,x+2,y+(20*height+10)/20,1);
  screen->drawLine(x+2,y+(20*height+10)/20,x+5,y+(20*height+10)/20,1);
  screen->drawLine(x+5,y+(20*height+10)/20,x+7,y+(16*height+10)/20,1);
  screen->drawLine(x+7,y+(16*height+10)/20,x+7,y+(2*height+10)/20,1);
  screen->drawLine(x+7,y+(2*height+10)/20,x+5,y+(0*height+10)/20,1);
  screen->drawLine(x+5,y+(0*height+10)/20,x+2,y+(0*height+10)/20,1);
  screen->drawLine(x+2,y+(0*height+10)/20,x+0,y+(2*height+10)/20,1);
  screen->drawLine(x+0,y+(2*height+10)/20,x+0,y+(9*height+10)/20,1);
  screen->drawLine(x+0,y+(9*height+10)/20,x+2,y+(11*height+10)/20,1);
  screen->drawLine(x+2,y+(11*height+10)/20,x+5,y+(11*height+10)/20,1);
  screen->drawLine(x+5,y+(11*height+10)/20,x+7,y+(9*height+10)/20,1);
  break;
 }
}
int glyphWidth(char c){return c=='.'||c==','?4:c=='-'||c==' '?8:11;}
int compactWidth(char c,int level){
 if(c=='.'||c==',')return level==2?2:3;
 if(c=='-'||c==' ')return level==2?7:8;
 return level==2?8:9;
}
void bigNumber(const char *v,int h){
 int width=0;bool numeric=true;for(const char *q=v;*q;q++){if(!isDigit(*q)&&*q!='.'&&*q!=','&&*q!='-'&&*q!=' ')numeric=false;width+=glyphWidth(*q);}
 int level=0;
 while(numeric&&width>128&&level<2){++level;width=0;for(const char *q=v;*q;q++)width+=compactWidth(*q,level);}
 if(!numeric||width>128){int n=strlen(v),scale=n<=10?2:1;screen->setTextSize(scale);screen->setCursor(max(0,128-n*6*scale),h-8*scale-(h==32?0:2));screen->print(v);return;}
 int height=h==32?17:20; int x=128-width,y=h-height-2;for(const char *q=v;*q;q++){char c=*q;if(isDigit(c)){thinDigit(c,x,y,height);}else if(c=='-')screen->fillRect(x,y+height/2,level==2?6:7,1,1);else if(c=='.'||c==','){screen->fillRect(x,y+height-2,2,2,1);if(c==',')screen->drawPixel(x,y+height,1);}x+=level?compactWidth(c,level):glyphWidth(c);}
}

void stackValue(const uint8_t *packed,char *out){
 uint8_t d[14];for(int i=0;i<7;i++){d[2*i]=packed[i]&15;d[2*i+1]=packed[i]>>4;}
 for(int i=0;i<13;i++)if(d[i]>9){strcpy(out,"?");return;}
 if(d[13]!=0&&d[13]!=9){strcpy(out,"?");return;}
 if(d[2]!=0&&d[2]!=9){strcpy(out,"?");return;}
 bool zero=true;for(int i=3;i<=12;i++)if(d[i])zero=false;
 if(zero){strcpy(out,"0");return;}
 int exp=d[1]*10+d[0];if(d[2]==9)exp-=100;
 char *q=out;if(d[13]==9)*q++='-';*q++='0'+d[12];*q++='.';for(int i=11;i>=3;i--)*q++='0'+d[i];while(q>out&&q[-1]=='0')q--;if(q[-1]=='.')q--;*q=0;if(exp)snprintf(q,8,"E%+d",exp);
}
const char *menuItems[]={"CALCULATOR","STACK VIEW","SETUP","SYSTEM INFO","MEMORY","ENGINEERING","Wi-Fi STUDIO","PROGRAM LIBRARY","BREAKOUT","TODAY","QUIZ"};
int engIndex=0,ePage=0,rIndex=0,rMax=3; char rInput[24]=""; const char *engItems[]={"E24 TABLE","R-FINDER","BACK"};
void rLine(int y,const char *v){screen->setCursor(0,y);screen->print(v);}
void showRSerial(){for(int i=0;i<countR;i++){char expr[64];exprR(bestR[i],expr,sizeof(expr));Console.printf("%d: %s = %.9g ohm, error %+.7f%%\r\n",i+1,expr,bestR[i].value,100*(bestR[i].value/targetR-1));}}

void uiLine(int y,const char *s,bool selected){if(selected)screen->fillRect(0,y,128,10,1);screen->setTextColor(selected?0:1);screen->setCursor(2,y+1);screen->print(s);screen->setTextColor(1);}
void renderUI(const char *b){
 screen->fillScreen(0);screen->setTextSize(1);screen->setTextWrap(false);screen->setTextColor(1);
 if(ui==1){for(int i=-1;i<=1;i++)uiLine((i+1)*11,menuItems[(menuIndex+i+11)%11],i==0);}
 else if(ui==2){const uint8_t *regs[]={act_reg->t,act_reg->z,act_reg->y};for(int i=0;i<4;i++){char v[32];if(i<3)stackValue(regs[i],v);else snprintf(v,sizeof(v),"%s",b);screen->setCursor(0,i*8);screen->print("TZYX"[i]);screen->print(':');screen->setCursor(max(18,128-6*(int)strlen(v)),i*8);screen->print(v);}}
 else if(ui==3){char a[24],c[24];snprintf(a,sizeof(a),"SPEED: %s",turbo?"TURBO":"ORIG");snprintf(c,sizeof(c),"BRIGHTNESS: %u",brightness);const char *v[]={a,c,"BACK"};for(int i=0;i<3;i++)uiLine(i*11,v[i],i==setupIndex);}
 else if(ui==4){uiLine(0,"34C SUPER V4.0.9.2",false);uiLine(11,turbo?"SPEED: TURBO":"SPEED: ORIGINAL",false);uiLine(22,"CLX: BACK",false);}
 else if(ui==5){uiLine(0,fsOK?"FLASH FS: OK":"FLASH FS: FAIL",false);uiLine(11,haveSave?"STATE: SAVED":"STATE: NONE",false);uiLine(22,"CLX: BACK",false);}
 else if(ui==11||ui==12){libraryDraw();}
 else if(ui==10){uiLine(0,wifiActive?"WiFi ON ENTER:OFF":"WiFi OFF ENTER:ON",false);uiLine(11,wifiRequest==1?"STARTING...":wifiRequest==2?"STOPPING...":wifiActive?WiFi.softAPIP().toString().c_str():"ENTER: START",false);uiLine(22,"CLX: BACK",false);}
 else if(ui==6){for(int i=0;i<3;i++)uiLine(i*11,engItems[i],i==engIndex);}
 else if(ui==7){char v[32];snprintf(v,sizeof(v),"E24 TABLE       %d/2",ePage+1);rLine(0,v);for(int j=0;j<3;j++){int i=ePage*12+j*4;snprintf(v,sizeof(v),"%d.%d %d.%d %d.%d %d.%d",e24[i]/10,e24[i]%10,e24[i+1]/10,e24[i+1]%10,e24[i+2]/10,e24[i+2]%10,e24[i+3]/10,e24[i+3]%10);rLine(8+j*8,v);}}
 else if(ui==8){rLine(0,"R-FINDER: OHMS");rLine(8,rInput);rLine(16,"ENTER: SEARCH");rLine(24,"CLX: CLEAR/BACK");}
 else if(ui==9 && countR){const auto &r=bestR[rIndex];char v[64],a[16],bb[16],c[16];fmtR(r.a,a);fmtR(r.b,bb);fmtR(r.c,c);snprintf(v,sizeof(v),"%d/%d %s",rIndex+1,countR,r.type==0?"SINGLE":r.type==1||r.type==3?"SERIES":r.type==2||r.type==4?"PARALLEL":r.type==5?"(A||B)+C":"(A+B)||C");rLine(0,v);snprintf(v,sizeof(v),"A:%s B:%s",a,r.n>=2?bb:"-");rLine(8,v);snprintf(v,sizeof(v),"C:%s =",r.n==3?c:"-");rLine(16,v);fmtR(r.value,a);snprintf(v,sizeof(v),"%s %+.4g%%",a,100*(r.value/targetR-1));rLine(24,v);}
 flushOLED();screenDirty=false;oledUpdates++;
}
// ROM 34c.asm: key_14 sets S7, key_15 sets S14, key_25 sets P=9; L17200 stores
// angle mode in sign nibble of RAM 0x1f (0 DEG, 1 RAD, 2 GRD).
// Pico 2 W: GPIO29 / ADC3 is shared with the CYW43 SPI clock.
// Only sample when the radio is fully powered off; restore pin configuration.
static int batteryLevel=-1; // -1 unavailable, 0..4 bars, 5 USB/high VSYS
static float batteryVolts=0;
static uint32_t batteryLast=0;
static bool batteryAttempted=false;
static float batteryRawVolts=0;
static void batteryPoll(){
  if(wifiBlocksAPO()){
    if(batteryLevel!=-1){batteryLevel=-1;screenDirty=true;}
    batteryAttempted=false;return;
  }
  uint32_t now=millis();
  if(batteryAttempted && now-batteryLast<500UL)return;
  batteryAttempted=true;
  batteryLast=now;
  // CYW43 CS must be high (deselected) to read VSYS on GPIO29.
  // Radio is powered off above. Preserve both pins and SIO state.
  uint32_t pad25=padsbank0_hw->io[25], ctrl25=iobank0_hw->io[25].ctrl;
  uint32_t pad29=padsbank0_hw->io[29], ctrl29=iobank0_hw->io[29].ctrl;
  bool out25=gpio_get_out_level(25), dir25=gpio_get_dir(25);
  gpio_put(25,1);gpio_set_dir(25,GPIO_OUT);gpio_set_function(25,GPIO_FUNC_SIO);
  gpio_disable_pulls(25);
  adc_init();adc_gpio_init(29);adc_select_input(3);
  delayMicroseconds(2000);
  (void)adc_read();
  uint32_t sum=0;for(unsigned i=0;i<16;i++)sum+=adc_read();
  padsbank0_hw->io[29]=pad29;iobank0_hw->io[29].ctrl=ctrl29;
  iobank0_hw->io[25].ctrl=ctrl25;
  gpio_set_dir(25,dir25);gpio_put(25,out25);padsbank0_hw->io[25]=pad25;
  float v=(sum/16.0f)*9.9f/4096.0f;
  batteryRawVolts=v;
  if(v<2.0f || v>5.6f){
    if(batteryLevel!=-1){batteryLevel=-1;screenDirty=true;}
    return;
  }
  batteryVolts=v;
  // 20 mV total hysteresis (+/-10 mV) around each threshold.
  static const float threshold[]={3.50f,3.65f,3.80f,4.00f,4.35f};
  int level=batteryLevel;
  if(level<0){
    level=0;
    while(level<5 && v>=threshold[level]) ++level;
  }else{
    while(level<5 && v>=threshold[level]+0.010f) ++level;
    while(level>0 && v<threshold[level-1]-0.010f) --level;
  }
  if(level!=batteryLevel){batteryLevel=level;screenDirty=true;}
}
static void drawBattery(){
  screen->drawRect(111,0,15,8,1);screen->drawFastVLine(126,2,4,1);
  if(batteryLevel<0 || batteryLevel==5){
    screen->setCursor(115,0);screen->write((uint8_t)(batteryLevel<0?'?':'U'));
  }else for(int i=0;i<batteryLevel;i++)screen->fillRect(113+3*i,2,2,4,1);
}
static char shownHeader[22]="";
static void calcHeader(char *out){
  char y[32]; stackValue(act_reg->y,y);
  // Fit Y in 8 characters (48 pixels); preserve exponent when shortening.
  char *e=strchr(y,'E');
  if(strlen(y)>8){
    if(e){char exponent[8];snprintf(exponent,sizeof(exponent),"%s",e);
      size_t keep=8-strlen(exponent);y[keep]=0;strcat(y,exponent);}
    else y[8]=0;
  }
  unsigned mode=act_reg->ram[0x1f][6]>>4;
  const char *angle=mode==0?"DEG":mode==1?"RAD":mode==2?"GRD":"???";
  // g may leave S7 set after f; prefer g when both are set.
  char shift=(act_reg->s&(1u<<14))?'g':(act_reg->s&(1u<<7))?'f':(act_reg->p==9)?'h':' ';
  if(prgm)snprintf(out,22,"%c PGM            %s",shift,angle);
  else snprintf(out,22,"%c y:%-8s %s",shift,y,angle);
}
static void drawCalcHeader(const char *header){
  screen->setCursor(0,0);
  if(header[0]!=' '){
    screen->fillRect(0,0,6,8,1);
    screen->setTextColor(0);
    screen->write((uint8_t)header[0]);
    screen->setTextColor(1);
  }else screen->write((uint8_t)' ');
  screen->print(header+1);
}
void render(const char *b, bool force) {
  if(!screen)return;
  if(ui && !prgm){if(force||screenDirty||ui==2)renderUI(b);return;}
  bool bad=fault>=0;
  char header[22];calcHeader(header);
  if(!force && !screenDirty && !strcmp(shown,b) && !strcmp(shownHeader,header) && shownTurbo==turbo && shownPrgm==prgm && shownFault==bad)return;
  Wire.beginTransmission(addr);
  if(Wire.endTransmission()!=0){screenDirty=true;return;}
  screen->fillScreen(0);
  screen->setTextWrap(false);
  screen->setTextColor(1);screen->setTextSize(1);
  int h=layout==64?64:32;
  if(prgm && !bad && strlen(b)>=3 && isDigit(b[0]) && isDigit(b[1]) && isDigit(b[2]) && (b[3]==' '||b[3]==0)){
    int step=(b[0]-'0')*100+(b[1]-'0')*10+b[2]-'0';
    char code[12];unsigned j=0;
    for(const char *p=b+3;*p&&j<sizeof(code)-1;p++)if(*p!=' '|| (j&&code[j-1]!=' '))code[j++]=*p;
    while(j&&code[j-1]==' ')j--;code[j]=0;
    snprintf(seen[step].code,sizeof(seen[step].code),"%s",code);
    snprintf(seen[step].mnemonic,sizeof(seen[step].mnemonic),"%.8s",step==0&&!j?"START":mnemonic(code));seen[step].valid=true;
    // Read neighbors through the original ROM on a reversible CPU snapshot.
    if(header[0]==' ')previewNeighbors(step);
    else {if(step>0)seen[step-1].valid=false;if(step<999)seen[step+1].valid=false;}
    programLine(step-1,0,false);programLine(step,11,true);programLine(step+1,22,false);
    if(header[0]!=' '){screen->fillRect(120,0,8,10,1);screen->setTextColor(0);screen->setCursor(121,1);screen->write((uint8_t)header[0]);screen->setTextColor(1);}
  }else{
    drawCalcHeader(header);
    if(!prgm)drawBattery();
    const char *v=bad?"ACT FAULT":b;unsigned len=strlen(v);
    bigNumber(v,h);
  }
  flushOLED();
  snprintf(shownHeader,sizeof(shownHeader),"%s",header);
  snprintf(shown,sizeof(shown),"%s",b);shownTurbo=turbo;shownPrgm=prgm;shownFault=bad;screenDirty=false;oledUpdates++;
}
void draw(){char b[32];textDisplay(b);render(b,false);}
static unsigned idleCycles=0;
static unsigned idleKind=0;
// Bank 1: normal/PGM key wait and ROM error key wait (34c.asm).
static unsigned apoWaitKind(){
  if(!(act_reg->flags & F_BANK))return 0;
  unsigned pc=act_reg->pc & 07777;
  if(pc>=02060 && pc<=02074)return 1;
  if(pc>=05342 && pc<=05353)return 2;
  return 0;
}
void words(unsigned n){while(n--&&fault<0){
  unsigned kind=apoWaitKind();
  if(kind!=idleKind){idleCycles=0;idleKind=kind;}
  if(kind){if(idleCycles<10000)++idleCycles;}else idleCycles=0;woodstock_set_ext_flag(3,!prgm);woodstock_execute_cycle();if(!turbo)delayMicroseconds(300);}}
// HP34C bank 1 ROM handshake: normal wait 02060..02074,
// error wait 05342..05353. Dispatch opcode 00020 (keys -> ROM address).
static bool keyPerf=false;
static bool previewActive=false;
static bool keyReady(unsigned limit){
  unsigned consecutive=0, kind=0;
  while(limit-- && fault<0){
    words(1);
    unsigned now=apoWaitKind();
    if(now && now==kind && !(act_reg->s & (1u<<15))) ++consecutive;
    else consecutive=0;
    kind=now;
    if(consecutive>=16) return true;
  }
  return false;
}
uint64_t matrixBits();
static bool keyHandshake(unsigned k, uint64_t physicalHold=0){
  if(!k || k>255 || fault>=0) return false;
  bool previousTurbo=turbo; turbo=true;
  unsigned long start=cycles, t=micros();
  woodstock_release_key();
  bool ready=keyReady(30000), ack=false, idle=false;
  unsigned long pre=cycles-start, held=0;
  if(ready){
    unsigned initialKind=apoWaitKind();
    act_reg->key_buf=k; act_reg->flags|=F_KEY;
    unsigned long h=cycles;
    for(unsigned n=0;n<30000 && fault<0;n++){
      unsigned pc=act_reg->pc & 07777;
      bool bank=act_reg->flags & F_BANK;
      unsigned idx=pc+((bank && pc>=1024)?4096:0);
      bool dispatch=act_reg->inst_state==norm && program[idx]==00020;
      unsigned target=((act_reg->flags&F_DEL_ROM)?(act_reg->del_rom<<8):((pc+1)&~0377u)) | k;
      bool errorExit=initialKind==2 && bank && pc==05353 && act_reg->inst_state==branch;
      words(1);
      if(fault>=0)break;
      if((dispatch && act_reg->pc==(target&07777)) || (errorExit && act_reg->pc==05354)){ack=true;break;}
    }
    // Only physical h+ENTER in RUN supplies physicalHold. Keep the ROM key
    // flag asserted until release; do not dispatch another key or web command.
    if(ack && physicalHold){
      uint32_t releasedAt=millis();
      uint32_t lastDraw=millis()-40;
      while(fault<0 && !pgmSwitchMoved()){
        uint32_t now=millis();
        if(matrixBits() & physicalHold) releasedAt=now;
        else if(now-releasedAt>=20) break;
        words(128);
        if(now-lastDraw>=40){lastDraw=now;draw();}
        apoActivity=now;
        yield();
      }
    }
    held=cycles-h;
    woodstock_release_key();
    idle=keyReady(30000);
  }
  turbo=previousTurbo;
  unsigned long total=cycles-start, elapsed=micros()-t;
  if(!previewActive && (keyPerf || !ready || !ack || !idle))
    Console.printf("[KEY] %04o PRE=%lu HOLD=%lu POST=%lu TOTAL=%lu TIME=%lu us READY=%d ACK=%d IDLE=%d\r\n",k,pre,held,total-pre-held,total,elapsed,ready,ack,idle);
  return ready && ack && idle && fault<0;
}
// Probe only in PGM, with no pending shift. All ACT state, including RAM,
// and execution bookkeeping are restored before returning to the real UI.
static void previewNeighbors(int step){
  if(step>0)seen[step-1].valid=false;
  if(step<999)seen[step+1].valid=false;
  if(!prgm || fault>=0 || !apoWaitKind())return;
  const act_reg_t snapshot=*act_reg;
  const uint32_t oldCycles=cycles;
  const uint16_t oldCRC=crc, oldOpcode=last_opcode;
  const int oldFault=fault;
  const unsigned oldIdle=idleCycles, oldKind=idleKind;
  const bool oldTurbo=turbo;
  previewActive=true;
  for(int dir=-1;dir<=1;dir+=2){
    int target=step+dir;
    if(target>=0 && target<1000 && keyHandshake(0220) && keyHandshake(dir<0?0222:0221)){
      char b[32];textDisplay(b);
      if(strlen(b)>=3 && isDigit(b[0]) && isDigit(b[1]) && isDigit(b[2]) && atoi(b)==target && (b[3]==' '||b[3]==0)){
        char code[12];unsigned j=0;
        for(const char *p=b+3;*p&&j<sizeof(code)-1;p++)if(*p!=' '||(j&&code[j-1]!=' '))code[j++]=*p;
        while(j&&code[j-1]==' ')--j;code[j]=0;
        snprintf(seen[target].code,sizeof(seen[target].code),"%s",code);
        snprintf(seen[target].mnemonic,sizeof(seen[target].mnemonic),"%.8s",target==0&&!j?"START":mnemonic(code));
        seen[target].valid=true;
      }
    }
    *act_reg=snapshot;cycles=oldCycles;crc=oldCRC;last_opcode=oldOpcode;fault=oldFault;
    idleCycles=oldIdle;idleKind=oldKind;turbo=oldTurbo;
  }
  previewActive=false;
}
void boot(){clearSeen();memset(act_reg,0,sizeof(*act_reg));woodstock_reset();fault=-1;cycles=0;memcpy(program,rom34c,sizeof(program));bool t=turbo;turbo=true;words(50000);turbo=t;}
// Persist CPU context without pointer fields; compare RAM for automatic saves.

MemoryImage saved={}, candidate={}, slotA={}, slotB={};

const char *memPaths[]={"/34c-a.bin","/34c-b.bin"};
uint32_t memCRC(const MemoryImage &m){uint32_t c=0xffffffffu;const uint8_t *p=(const uint8_t*)&m;for(size_t i=0;i<offsetof(MemoryImage,crc);i++){c^=p[i];for(int j=0;j<8;j++)c=(c>>1)^((c&1)?0xedb88320u:0);}return ~c;}
bool readMem(int slot,MemoryImage &m){File f=LittleFS.open(memPaths[slot],"r");if(!f)return false;bool ok=f.size()==sizeof(m)&&f.read((uint8_t*)&m,sizeof(m))==sizeof(m);f.close();return ok&&m.magic==0x3433434du&&m.version==1&&m.crc==memCRC(m);}
void captureMem(){memset(&candidate,0,sizeof(candidate));candidate.magic=0x3433434du;candidate.version=1;candidate.seq=haveSave?saved.seq+1:1;memcpy(candidate.cpu,act_reg,sizeof(candidate.cpu));candidate.ramAddr=act_reg->ram_addr;memcpy(candidate.ram,act_reg->ram,sizeof(candidate.ram));candidate.crc=memCRC(candidate);}
bool ramChanged(){return !haveSave||memcmp(saved.ram,act_reg->ram,sizeof(saved.ram))!=0;}
void restoreMem(){memcpy(act_reg,saved.cpu,sizeof(saved.cpu));act_reg->ram_addr=saved.ramAddr;memcpy(act_reg->ram,saved.ram,sizeof(saved.ram));woodstock_release_key();prgm=false;clearSeen();screenDirty=true;pending=false;}
// Cold start only: use original ROM key handling, not raw ACT register edits.
// CLX followed by three ENTERs fills the four RPN stack levels with zero.
void clearColdStack(){
  bool previousTurbo=turbo; turbo=true;
  const unsigned keysToClear[]={0160,0163,0163,0163,0160};
  for(unsigned k:keysToClear){
    if(!keyHandshake(k)) break;
  }
  turbo=previousTurbo; pending=false; screenDirty=true;
}
void initMem(){LittleFSConfig cfg;cfg.setAutoFormat(false);LittleFS.setConfig(cfg);fsOK=LittleFS.begin();if(!fsOK){Console.println("CM: FS unavailable; use memformat only on dedicated 34C Pico");return;}bool a=readMem(0,slotA),b=readMem(1,slotB);if(a||b){activeSlot=a&&(!b||(int32_t)(slotA.seq-slotB.seq)>0)?0:1;saved=activeSlot==0?slotA:slotB;haveSave=true;restoreMem();Console.println("CM: restored");}else Console.println("CM: no saved state");}
void saveMem(bool manual){if(!fsOK||fault>=0){Console.println("CM: save unavailable");return;}captureMem();if(haveSave&&!ramChanged()){skips++;pending=false;if(manual)Console.println("CM: unchanged");return;}int slot=activeSlot==0?1:0;File f=LittleFS.open(memPaths[slot],"w");if(!f){Console.println("CM: open failed");return;}size_t n=f.write((const uint8_t*)&candidate,sizeof(candidate));f.close();if(n!=sizeof(candidate)||!readMem(slot,slotA)||memcmp(&slotA,&candidate,sizeof(candidate))){Console.println("CM: verify failed");return;}saved=candidate;haveSave=true;activeSlot=slot;saves++;pending=false;Console.println("CM: saved");}
void memStatus(){Console.printf("CM FS=%s SAVED=%s RAM_CHANGED=%s SAVES=%lu SKIPS=%lu SEQ=%lu\r\n",fsOK?"OK":"FAIL",haveSave?"YES":"NO",ramChanged()?"YES":"NO",(unsigned long)saves,(unsigned long)skips,(unsigned long)(haveSave?saved.seq:0));}

void setBrightness(){if(screen==&sh)sh.setContrast(brightness);else if(screen==&ss||screen==&ss32){Adafruit_SSD1306 *d=screen==&ss?&ss:&ss32;d->ssd1306_command(0x81);d->ssd1306_command(brightness);}}
void setUI(int mode){ui=mode;apoActivity=millis();screenDirty=true;draw();}
bool startR(const char *input){char *end;double t=strtod(input,&end);if(*end=='k'&&end[1]==0){t*=1000;end++;}else if(*end=='m'&&end[1]==0){t*=1e6;end++;}if(end==input||*end||!isfinite(t)||t<1.0/3||t>3e7){Console.println("R: enter 0.333333334 to 30000000 ohm");return false;}Console.println("R: searching...");if(screen){screen->fillScreen(0);screen->setTextSize(1);rLine(0,"SEARCHING...");flushOLED();}searchR(t);rIndex=0;showRSerial();setUI(9);return true;}
void breakoutStart();
static void todayStart();
static bool todayRequested=false, quizRequested=false, breakoutRequested=false;
static void quizStart();
bool uiKey(unsigned k){
 if(!ui||ui==2)return false;
 if(ui==11||ui==12)return libraryKey(k);
 if(ui==10){if(k==0163){if(!wifiRequest&&!wifiTransition)queueWifi(wifiActive?2:1,true);}else if(k==0160){setUI(1);return true;}screenDirty=true;return true;}
 if(ui>=6){
 if(ui==8){if(k==0160){if(*rInput)rInput[0]=0;else setUI(6);}else if(k==0163){startR(rInput);return true;}else{char ch=0;for(int i=0;i<10;i++)if(k==codes[i])ch='0'+i;if(k==0101&&!strchr(rInput,'.'))ch='.';size_t n=strlen(rInput);if(ch&&n<sizeof(rInput)-1){rInput[n]=ch;rInput[n+1]=0;}}}
 else if(k==0160){setUI(ui==6?1:ui==9?8:6);return true;}
 else if(ui==6){if(k==0143)engIndex=(engIndex+1)%3;else if(k==0243)engIndex=(engIndex+2)%3;else if(k==0163){setUI(engIndex==0?7:engIndex==1?8:1);return true;}}
 else if(ui==7){if(k==0143||k==0243||k==0163)ePage^=1;}
 else if(ui==9&&countR){if(k==0143)rIndex=(rIndex+1)%countR;else if(k==0243)rIndex=(rIndex+countR-1)%countR;else if(k==0163)setUI(8);}
 screenDirty=true;draw();return true;}
 if(k==0160){setUI(ui==1?0:1);return true;}
 if(ui==1){if(k==0143)menuIndex=(menuIndex+1)%11;else if(k==0243)menuIndex=(menuIndex+10)%11;else if(k==0163){const int modes[]={0,2,3,4,5,6,10};if(menuIndex==10)quizRequested=true;else if(menuIndex==9)todayRequested=true;else if(menuIndex==8)breakoutRequested=true;else if(menuIndex==7)libraryOpen();else setUI(modes[menuIndex]);return true;}}
 else if(ui==3){if(k==0143)setupIndex=(setupIndex+1)%3;else if(k==0243)setupIndex=(setupIndex+2)%3;else if(k==0163&&setupIndex==2){setUI(1);return true;}else if(k==0163){if(setupIndex==0)turbo=!turbo;else if(setupIndex==1){int v=(int)brightness+16;brightness=(uint8_t)(v>255?15:v<15?255:v);setBrightness();}}}
 screenDirty=true;draw();return true;
}
static void setProgramMode(bool next){
  if(next==prgm)return;
  ui=0;
  woodstock_release_key();
  act_reg->s &= ~(1u<<15);
  if(next)clearSeen();
  prgm=next;
  woodstock_set_ext_flag(3,!prgm);
  // Allow original ROM to process the switch in both directions.
  bool t=turbo;turbo=true;words(60000);turbo=t;
  if(!next && fault<0)saveMem(false);
  screenDirty=true;apoActivity=millis();
}
void tap(unsigned k, uint64_t physicalHold=0){apoActivity=millis();if(uiKey(k))return;pending=true;lastAction=millis();keyHandshake(k,physicalHold);char b[32];textDisplay(b);Console.println(b);render(b,true);}
bool startupHeld=false;
uint64_t matrixBits(){uint64_t v=0;for(int r=0;r<10;r++){pinMode(10+r,OUTPUT);digitalWrite(10+r,LOW);delayMicroseconds(30);for(int c=0;c<5;c++)if(!digitalRead(cols[c]))v|=1ULL<<(r*5+c);pinMode(10+r,INPUT);}return v;}
// Decode a single physical key using the calculator matrix; reject chords and unused positions.
static int extensionKey(uint64_t raw){
 if(!raw||(raw&(raw-1)))return -1;
 unsigned i=0;while(!(raw&1)){raw>>=1;++i;}
 return i/5<7?keys[i/5][i%5]:-1;
}
// Startup eyes: display-only, no ACT or flash changes.
// Change to false to disable the cold-start animation permanently.
static bool eyesEnabled=true;
static void eyesFrame(int height,int dx,int dy,bool smile){
  const int h=layout==64?64:32;
  const int cy=h/2, ew=h==64?30:26;
  screen->fillScreen(0);
  for(int x=40;x<=88;x+=48){
    if(smile){
      for(int t=0;t<3;t++){
        screen->drawLine(x-10,cy+3+t,x-5,cy-3+t,1);
        screen->drawLine(x-5,cy-3+t,x,cy-5+t,1);
        screen->drawLine(x,cy-5+t,x+5,cy-3+t,1);
        screen->drawLine(x+5,cy-3+t,x+10,cy+3+t,1);
      }
    }else{
      int eh=height*(h==64?2:1);
      screen->fillRoundRect(x-ew/2,cy-eh/2,ew,eh,min(6,eh/2),1);
      if(height>=14){
        screen->fillRoundRect(x+dx-4,cy+dy-5,9,11,3,0);
        screen->fillRect(x+dx-2,cy+dy-3,2,2,1);
      }
    }
  }
  flushOLED();oledUpdates++;
}
static void playEyes(){
  if(!screen)return;
  Wire.beginTransmission(addr);if(Wire.endTransmission()!=0)return;
  const int frames[][5]={
    {2,0,0,0,100},{10,0,0,0,60},{24,0,0,0,230},
    {2,0,0,0,65},{24,0,0,0,130},{2,0,0,0,65},{24,0,0,0,130},
    {24,-7,0,0,220},{24,7,0,0,220},{24,0,-3,0,130},
    {24,0,0,0,100},{24,0,0,1,220}
  };
  for(const auto &f:frames){
    if(matrixBits() || Console.available())break;
    eyesFrame(f[0],f[1],f[2],f[3]!=0);
    uint32_t start=millis();
    while(millis()-start<(uint32_t)f[4]){
      Console.poll();
      if(matrixBits() || Console.available()){screenDirty=true;return;}
      delay(5);
    }
  }
  screenDirty=true;
}
// APO stage 1: preserve live ACT RAM, stop emulation and turn panel off.
static bool apoEnabled=true, apoSleeping=false;
static bool apoPowman=true; // POWMAN by default
static bool apoDeep=true; // DORMANT selected by apo deep; apo safe selects USB standby
static uint32_t apoSeconds=60;
static bool apoIdle();
static void panelPower(bool on){if(!screen)return;Wire.beginTransmission(addr);Wire.write(0x00);Wire.write(on?0xAF:0xAE);Wire.endTransmission();}
// Sleep expression: fixed eye outline, drooping lids and wandering pupils.
static void sleepyFrame(int lid,int gaze,int down,bool closed){
  const int h=layout==64?64:32, cy=h/2, scale=h==64?2:1;
  screen->fillScreen(0);
  for(int x=40;x<=88;x+=48){
    if(closed){
      screen->drawLine(x-13,cy+2,x-6,cy+5,1);
      screen->drawLine(x-6,cy+5,x+6,cy+5,1);
      screen->drawLine(x+6,cy+5,x+13,cy+2,1);
      continue;
    }
    const int top=cy-12*scale;
    screen->fillRoundRect(x-15,top,30,24*scale,6,1);
    screen->fillRoundRect(x+gaze-5,cy+down*scale-5*scale,11,11*scale,3,0);
    // Mask the pupil and eye together with a slightly sloping upper eyelid.
    for(int col=0;col<30;col++){
      int depth=(lid+(col*3)/29)*scale;
      if(depth>0)screen->drawFastVLine(x-15+col,top,depth,0);
    }
  }
  flushOLED();oledUpdates++;
}
static uint32_t eyesRng=0;
static unsigned lastSleepStyle=4;
static bool sleepyHold(int lid,int gaze,int down,bool closed,unsigned ms){
  if(wifiBlocksAPO()||matrixBits()||Console.available()||pgmSwitchMoved())return false;
  sleepyFrame(lid,gaze,down,closed);uint32_t start=millis();
  while(millis()-start<ms){if(wifiBlocksAPO()||matrixBits()||Console.available()||pgmSwitchMoved())return false;Console.poll();delay(5);}return true;
}
static bool sleepyEyes(){
  if(!screen)return true;
  if(!eyesRng)eyesRng=micros()|1u;
  eyesRng^=micros();if(!eyesRng)eyesRng=1;
  eyesRng^=eyesRng<<13;eyesRng^=eyesRng>>17;eyesRng^=eyesRng<<5;
  unsigned style=eyesRng%4;if(style==lastSleepStyle)style=(style+1+(eyesRng>>8)%3)%4;lastSleepStyle=style;
  const int common[][5]={{3,0,0,0,180},{9,0,3,0,300},{12,0,5,0,350}};
  const int variants[4][7][5]={
    {{15,0,5,0,300},{19,0,5,0,300},{0,0,0,1,550},{0,0,0,1,0}},
    {{11,-7,4,0,450},{11,7,4,0,500},{15,0,5,0,350},{20,0,5,0,250},{0,0,0,1,550},{0,0,0,1,0}},
    {{18,0,5,0,300},{0,0,0,1,600},{17,-4,5,0,450},{16,4,5,0,350},{0,0,0,1,600},{0,0,0,1,0}},
    {{19,0,5,0,350},{0,0,0,1,350},{5,0,1,0,230},{15,-5,5,0,400},{7,5,2,0,240},{19,0,5,0,350},{0,0,0,1,650}}
  };
  for(const auto &f:common)if(!sleepyHold(f[0],f[1],f[2],f[3],f[4]))goto cancelled;
  for(const auto &f:variants[style]){if(!f[4])break;if(!sleepyHold(f[0],f[1],f[2],f[3],f[4]))goto cancelled;}
  return true;
 cancelled: screenDirty=true;draw();return false;
}
// RP2350 hardware DORMANT: no low-clock waiting stage. SRAM stays powered.
// Matrix rows all LOW, columns pulled up; any physical key can wake the XOSC.
// Bench clock selection. USB and ADC clocks remain independent at 48 MHz.
static bool benchClock(uint32_t khz){
  if(khz==24000){
    // PLL_SYS: 12 MHz reference, 1200 MHz VCO, /5 /5 = 48 MHz.
    // Keep PLL_USB dedicated to USB/ADC; divide PLL_SYS by two for CPU.
    set_sys_clock_pll(1200000000u,5,5);
    if(!clock_configure(clk_sys,CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLKSRC_CLK_SYS_AUX,
        CLOCKS_CLK_SYS_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,48000000,24000000))return false;
  }else if(khz==12000){
    clock_configure(clk_sys,CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLK_REF,0,12000000,12000000);
    clock_configure(clk_peri,0,CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLK_SYS,12000000,12000000);
    pll_deinit(pll_sys);
  }else if(!set_sys_clock_khz(khz,false))return false;
  clock_configure(clk_peri,0,CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLK_SYS,khz*1000,khz*1000);
  return true;
}
static void apoDormant(){
  const uint32_t sysKHz=clock_get_hz(clk_sys)/1000;
  const uint32_t periHz=clock_get_hz(clk_peri);
  const uint32_t periAux=(clocks_hw->clk[clk_peri].ctrl & CLOCKS_CLK_PERI_CTRL_AUXSRC_BITS)>>CLOCKS_CLK_PERI_CTRL_AUXSRC_LSB;
  const uint32_t hstxCtrl=clocks_hw->clk[clk_hstx].ctrl;
  const uint32_t hstxDiv=clocks_hw->clk[clk_hstx].div;
  const uint32_t hstxHz=clock_get_hz(clk_hstx);
  const uint32_t roscCtrl=rosc_hw->ctrl;
  // Deliberate USB disconnect before removing its clock; host must re-open COM.
  Console.poll();tud_disconnect();delay(30);
  for(int r=10;r<=19;r++){digitalWrite(r,LOW);pinMode(r,OUTPUT);}
  for(auto p:cols){pinMode(p,INPUT_PULLUP);gpio_acknowledge_irq(p,GPIO_IRQ_EDGE_FALL);gpio_set_dormant_irq_enabled(p,GPIO_IRQ_LEVEL_LOW|GPIO_IRQ_EDGE_FALL,true);}
  uint32_t irqState=save_and_disable_interrupts();
  // Temporary XOSC clock is only the hardware entry/exit sequence, never a standby mode.
  clock_configure(clk_ref,CLOCKS_CLK_REF_CTRL_SRC_VALUE_XOSC_CLKSRC,0,12000000,12000000);
  clock_configure(clk_sys,CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLK_REF,0,12000000,12000000);
  clock_configure(clk_peri,0,CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLK_SYS,12000000,12000000);
  clock_stop(clk_adc);clock_stop(clk_usb);clock_stop(clk_hstx);
  pll_deinit(pll_sys);pll_deinit(pll_usb);
  rosc_hw->ctrl=(roscCtrl & ~ROSC_CTRL_ENABLE_BITS)|(ROSC_CTRL_ENABLE_VALUE_DISABLE<<ROSC_CTRL_ENABLE_LSB);
  bool pressed=false;for(auto p:cols)if(!gpio_get(p))pressed=true;
  if(!pressed)xosc_dormant(); // CPU and oscillator stop until a matrix column wakes us.
  rosc_hw->ctrl=roscCtrl;
  for(auto p:cols){gpio_set_dormant_irq_enabled(p,GPIO_IRQ_LEVEL_LOW|GPIO_IRQ_EDGE_FALL,false);gpio_acknowledge_irq(p,GPIO_IRQ_EDGE_FALL);}
  for(int r=10;r<=19;r++)pinMode(r,INPUT);
  pll_init(pll_usb,1,480000000,5,2);
  clock_configure(clk_usb,0,CLOCKS_CLK_USB_CTRL_AUXSRC_VALUE_CLKSRC_PLL_USB,48000000,48000000);
  clock_configure(clk_adc,0,CLOCKS_CLK_ADC_CTRL_AUXSRC_VALUE_CLKSRC_PLL_USB,48000000,48000000);
  benchClock(sysKHz);
  clock_configure(clk_peri,0,periAux,periHz,periHz);
  clocks_hw->clk[clk_hstx].div=hstxDiv;
  clocks_hw->clk[clk_hstx].ctrl=hstxCtrl;
  clock_set_reported_hz(clk_hstx,hstxHz);
  restore_interrupts(irqState);
  Wire.setClock(100000);
}

// Experimental POWMAN warm restart. No flash writes in this path.
struct PowSnapshot {
  MemoryImage image;
  uint32_t seconds, clockKHz;
  uint8_t turboMode, eyes, bright, enabled;
  uint32_t checksum;
};
struct PowStorage { uint8_t guard[32768]; PowSnapshot snapshot; };
static PowStorage powStore __attribute__((section(".uninitialized_data"),used,aligned(16)));
static uint32_t powWakeStack[256] __attribute__((section(".uninitialized_data"),used,aligned(8)));
static PowSnapshot powRecovered;
static bool powRestored=false;
static uint32_t powEarlyResult=0;
static uint32_t __attribute__((section(".time_critical.powChecksum"),noinline,no_stack_protector)) powChecksum(const PowSnapshot *p){
  const volatile uint8_t *b=(const volatile uint8_t*)p;
  uint32_t c=0xffffffffu;
  for(unsigned i=0;i<offsetof(PowSnapshot,checksum);++i){c^=b[i];for(unsigned j=0;j<8;++j)c=(c>>1)^((c&1)?0xedb88320u:0);}
  return ~c;
}
static void __attribute__((section(".time_critical.powEarly"),noinline,used,no_stack_protector)) powEarly(){
  powman_hw->scratch[1]=(powChecksum(&powStore.snapshot)==powStore.snapshot.checksum)?0x34c90002u:0x34c90003u;
  powman_hw->scratch[0]=0x34c90001u;
  __asm volatile("dmb" ::: "memory");
}
static void powReadBoot(){
  if(powman_hw->scratch[0]!=0x34c90001u)return;
  powEarlyResult=powman_hw->scratch[1];
  powman_hw->scratch[0]=0;powman_hw->scratch[1]=0;powman_hw->boot[0]=0;
  if(powEarlyResult==0x34c90002u && powChecksum(&powStore.snapshot)==powStore.snapshot.checksum && powStore.snapshot.image.magic==0x3433434du && powStore.snapshot.image.version==1 && memCRC(powStore.snapshot.image)==powStore.snapshot.image.crc){
    powRecovered=powStore.snapshot;powRestored=true;
  }
}
static bool apoPowerDown(){
  if(prgm || ui!=0 || wifiBlocksAPO())return false;
  const powman_power_state target=(1u<<POWMAN_POWER_DOMAIN_SRAM_BANK0)|(1u<<POWMAN_POWER_DOMAIN_SRAM_BANK1);
  const uintptr_t pc=(uintptr_t)&powEarly, sp=(uintptr_t)(powWakeStack+256);
  if(!(pc&1u)||(pc&~1u)<0x20000000u||(pc&~1u)>=0x20082000u||sp<0x20000000u||sp>0x20082000u)return false;
  captureMem(); memset(&powStore.snapshot,0,sizeof(PowSnapshot));
  powStore.snapshot.image=candidate;powStore.snapshot.seconds=apoSeconds;powStore.snapshot.clockKHz=clock_get_hz(clk_sys)/1000;
  powStore.snapshot.turboMode=turbo;powStore.snapshot.eyes=eyesEnabled;powStore.snapshot.bright=brightness;powStore.snapshot.enabled=apoEnabled;
  powStore.snapshot.checksum=powChecksum(&powStore.snapshot);
  powman_disable_all_wakeups();powman_set_debug_power_request_ignored(true);
  if(!powman_configure_wakeup_state(target,15u))return false;
  // Four hardware wake channels: columns 21,26,27,28; ENTER is column 21.
  for(int r=10;r<=19;r++){digitalWrite(r,LOW);pinMode(r,OUTPUT);}
  for(unsigned i=0;i<4;i++){pinMode(cols[i+1],INPUT_PULLUP);powman_enable_gpio_wakeup(i,cols[i+1],false,false);}
  for(auto p:cols)if(!digitalRead(p)){powman_disable_all_wakeups();for(int r=10;r<=19;r++)pinMode(r,INPUT);return false;}
  powman_hw->scratch[0]=0;powman_hw->scratch[1]=0;
  powman_hw->boot[0]=0;powman_hw->boot[1]=(uint32_t)pc^0x4ff83f2du;powman_hw->boot[2]=(uint32_t)sp;powman_hw->boot[3]=(uint32_t)pc;powman_hw->boot[0]=0xb007c0d3u;
  __dmb();
  Console.printf("APO POWMAN snapshot=%08lx bytes=%u CRC=%08lx; ENTER wake\r\n",(unsigned long)(uintptr_t)&powStore.snapshot,(unsigned)sizeof(PowSnapshot),(unsigned long)powStore.snapshot.checksum);
  Console.poll();delay(300);tud_disconnect();delay(100);
  uint32_t irq=save_and_disable_interrupts();int rc=powman_set_power_state(target);
  if(rc!=0){powman_hw->boot[0]=0;restore_interrupts(irq);powman_disable_all_wakeups();for(int r=10;r<=19;r++)pinMode(r,INPUT);tud_connect();return false;}
  while(true){__wfi();}
}

static void pollProgramSwitch();
static void apoWake(bool physical);
static void apoEnter(){
  if(!apoIdle()||matrixBits()||Console.available()||pgmSwitchMoved())return;
  if(eyesEnabled && !sleepyEyes()){apoActivity=millis();return;}
  if(!apoIdle()||wifiBlocksAPO()||matrixBits()||Console.available()||pgmSwitchMoved()){apoActivity=millis();screenDirty=true;draw();return;}
  panelPower(false);apoSleeping=true;
  if(apoPowman){if(!apoPowerDown()){Console.println("APO POWMAN refused; SAFE standby");}return;}
  if(apoDeep){
    const uint32_t previous=clock_get_hz(clk_sys)/1000;
    // Enter DORMANT from the original clock tree, not the USB PLL divided clock.
    if(previous!=bootClockKHz && !benchClock(bootClockKHz)){
      Console.println("APO: clock restore failed; using safe standby");return;
    }
    Wire.setClock(100000);
    Console.println("APO DORMANT - physical key to wake");
    apoDormant();
    if(previous!=bootClockKHz && !benchClock(previous))Console.println("APO: previous clock restore failed");
    Wire.setClock(100000);
    apoWake(true);
    // Attach only after the final clock and physical wake sequence.
    delay(30);
    tud_connect();
  }else Console.println("APO SAFE - key or USB to wake");
}
static void apoWake(bool physical){
  panelPower(true);apoSleeping=false;apoActivity=millis();
  if(physical)startupHeld=true; // wake key only; wait for release
  if(screen && eyesEnabled){eyesFrame(2,0,0,false);delay(70);eyesFrame(24,0,0,false);delay(140);}
  pollProgramSwitch();
  screenDirty=true;draw();Console.println("APO WAKE - ACT retained");
}
void scan(){static uint64_t prev=0,stable=0;static unsigned since=0;uint64_t v=matrixBits();if(startupHeld){prev=stable=0;since=millis();if(!v)startupHeld=false;return;}if(v!=prev){prev=v;since=millis();apoActivity=millis();}if(millis()-since<20||v==stable)return;stable=v;if(!v||(v&(v-1)))return;int i=0;while(!(v&1)){v>>=1;i++;}Console.printf("K%d Column %d\r\n",i/5+1,i%5+1);if(!matrix&&i/5<7&&keys[i/5][i%5]>=0){if(prgm)clearSeen();int k=keys[i/5][i%5];
  const bool mantHold=!prgm && ui==0 && k==0163 && act_reg->p==9 && !(act_reg->s & ((1u<<7)|(1u<<14)));
  tap(k,mantHold?(1ULL<<i):0);}}
void status(){char b[32];textDisplay(b);Console.printf("PC=%04o BANK=%d S=%04X FAULT=%d DISPLAY=[%s]\r\n",act_reg->pc,!!(act_reg->flags&F_BANK),act_reg->s,fault,b);}
struct ShiftKey { const char *name; uint8_t prefix, key; };
const ShiftKey shifted[]={
  {"sin",0061,0242},
  {"cos",0061,0241},
  {"tan",0061,0240},
  {"ln",0061,0322},
  {"log",0061,0321},
  {"sqrt",0061,0320},
  {"fix",0061,0064},
  {"sci",0061,0063},
  {"eng",0061,0062},
  {"rollup",0061,0223},
  {"rup",0061,0223},
  {"integrate",0061,0102},
  {"solve",0061,0101},
  {"sigma+",0061,0100},
  {"rect",0061,0142},
  {"to_deg",0061,0141},
  {"hms",0061,0140},
  {"clear_prefix",0061,0163},
  {"clear_prgm",0061,0162},
  {"clear_reg",0061,0161},
  {"clear_sigma",0061,0160},
  {"x<=y",0061,0243},
  {"x>y",0061,0143},
  {"x!=y",0061,0323},
  {"x=y",0061,0103},
  {"sto_i",0061,0222},
  {"rcl_i",0061,0221},
  {"swap_i",0061,0224},
  {"asin",0060,0242},
  {"acos",0060,0241},
  {"atan",0060,0240},
  {"exp",0060,0322},
  {"10^x",0060,0321},
  {"x^2",0060,0320},
  {"deg",0060,0064},
  {"rad",0060,0063},
  {"grad",0060,0062},
  {"roll",0060,0223},
  {"rolldown",0060,0223},
  {"rdn",0060,0223},
  {"rdown",0060,0223},
  {"sigma-",0060,0100},
  {"polar",0060,0142},
  {"to_rad",0060,0141},
  {"to_h",0060,0140},
  {"mem",0060,0163},
  {"dse",0060,0222},
  {"isg",0060,0221},
  {"x<0",0060,0243},
  {"x>0",0060,0143},
  {"x!=0",0060,0323},
  {"x=0",0060,0103},
  {"1/x",0220,0321},
  {"y^x",0220,0320},
  {"factorial",0220,0322},
  {"lastx",0220,0102},
  {"pi",0220,0101},
  {"rtn",0220,0063},
  {"lbl",0220,0062},
  {"bst",0220,0222},
  {"sst",0220,0221},
  {"del",0220,0223},
  {"pause",0220,0100},
  {"pse",0220,0100},
  {"abs",0220,0160},
  {"int",0220,0162},
  {"frac",0220,0161},
  {"mant",0220,0163},
  {"percent",0220,0243},
  {"delta%",0220,0242},
  {"mean",0220,0241},
  {"stddev",0220,0240},
  {"sf",0220,0143},
  {"cf",0220,0323},
  {"flag?",0220,0103},
  {"linest",0220,0142},
  {"corr",0220,0141},
  {"lr",0220,0140},
  {"dsp_i",0220,0064},
  {"swap_indirect",0220,0224},
};
const char* mnemonic(const char* code){
  static char result[12];
  int v[3]={0};int n=0;const char *p=code;
  while(*p&&n<3){while(*p==' '||*p==',')p++;if(!*p)break;if(!isDigit(*p))return "?";char *end;v[n++]=strtol(p,&end,10);p=end;}
  if(*p||!n)return "?";
  const int pos[]={0,1,2,3,4,5,6,7,8,9,31,51,41,61,71,73,74,32,34,14,15,25,11,12,13,22,23,24,21,33};
  if(n==1){for(unsigned i=0;i<sizeof(codes);i++)if(pos[i]==v[0]){snprintf(result,sizeof(result),"%s",names[i]);for(char *q=result;*q;q++)*q=toupper(*q);return result;}}
  if(n>=2){int prefix=v[0]==14?0061:v[0]==15?0060:v[0]==25?0220:-1;
    for(const auto &k:shifted)if(k.prefix==prefix){for(unsigned i=0;i<sizeof(codes);i++)if(codes[i]==k.key&&pos[i]==v[1]){
      if(n==3){const char *arg=nullptr;for(unsigned j=0;j<sizeof(codes);j++)if(pos[j]==v[2]){arg=names[j];break;}if(!arg)return "?";snprintf(result,sizeof(result),"%s %s",k.name,arg);}
      else snprintf(result,sizeof(result),"%s",k.name);
      for(char *q=result;*q;q++)*q=toupper(*q);return result;
    }}
    if(n==2){for(unsigned i=0;i<sizeof(codes);i++)if(pos[i]==v[0]&&(v[0]==13||v[0]==22||v[0]==23||v[0]==24)){for(unsigned j=0;j<sizeof(codes);j++)if(pos[j]==v[1]){snprintf(result,sizeof(result),"%s %s",names[i],names[j]);for(char *q=result;*q;q++)*q=toupper(*q);return result;}}}
  }return "?";
}
#include "breakout32.h"
#include "jp_test.h"
#include "today.h"
#include "quiz.h"
static bool apoIdle(){
  if(wifiBlocksAPO() || matrix || fault>=0 || quizActive || jpActive || todayActive || breakoutActive)return false;
  // Static UI screens freeze ACT execution and can sleep independently of ROM PC.
  if(ui>=1 && ui<=12 && ui!=2 && !prgm)return true;
  return idleCycles>=100 && apoWaitKind()!=0 && (act_reg->flags & F_DISPLAY_ON);
}
void command(String s){s.trim();apoActivity=millis();
 if(s=="battery"){batteryPoll();if(wifiBlocksAPO())Console.println("BAT: unavailable (WiFi)");else if(batteryLevel<0)Console.printf("BAT: invalid VSYS=%.3f V\r\n",batteryRawVolts);else Console.printf("BAT: VSYS=%.3f V level=%d (5=high VSYS/USB)\r\n",batteryVolts,batteryLevel);return;}
 if(s=="keyperf on" || s=="keyperf off"){keyPerf=s.endsWith("on");Console.println(keyPerf?"KEY PERF ON":"KEY PERF OFF");return;}
 if(s=="keyperf status"){Console.println(keyPerf?"KEY PERF ON":"KEY PERF OFF");return;}
 if(quizActive){quizCommand(s);return;}
 if(jpCommand(s))return;
 if(todayCommand(s))return;
 if(quizCommand(s))return;
 s.toLowerCase();
 if(s=="contrast" || s=="contrast status"){Console.printf("CONTRAST=%u\r\n",(unsigned)brightness);return;}
 if(s.startsWith("contrast ")){
   String arg=s.substring(9);arg.trim();bool valid=arg.length()>0 && arg.length()<=3;
   for(unsigned i=0;i<arg.length();i++)if(arg[i]<'0'||arg[i]>'9')valid=false;
   int value=arg.toInt();if(!valid||value>255){Console.println("contrast 0..255 / status");return;}
   brightness=(uint8_t)value;setBrightness();Console.printf("CONTRAST=%u\r\n",(unsigned)brightness);return;
 }
 if(s=="clock" || s=="clock status"){
   Console.printf("SYS=%lu kHz PERI=%lu kHz BOOT=%lu kHz\r\n",(unsigned long)(clock_get_hz(clk_sys)/1000),(unsigned long)(clock_get_hz(clk_peri)/1000),(unsigned long)bootClockKHz);return;
 }
 if(s.startsWith("clock ")){
   if(wifiBlocksAPO()){Console.println("CLOCK: turn WiFi OFF first");return;}
   uint32_t khz=0;
   if(s=="clock default")khz=bootClockKHz;
   else if(s=="clock 150" || s=="clock 100" || s=="clock 48" || s=="clock 24" || s=="clock 12")khz=s.substring(6).toInt()*1000UL;
   else {Console.println("clock 150 / 100 / 48 / 24 / 12 / default / status");return;}
   if(!benchClock(khz)){Console.println("CLOCK: unsupported frequency");return;}
   Wire.setClock(100000);apoActivity=millis();
   Console.printf("SYS=%lu kHz PERI=%lu kHz\r\n",(unsigned long)(clock_get_hz(clk_sys)/1000),(unsigned long)(clock_get_hz(clk_peri)/1000));return;
 }
 if(s=="panel off" || s=="panel on"){panelPower(s=="panel on");Console.println(s=="panel on"?"PANEL ON":"PANEL OFF");return;}

 if(s=="sw status" || s=="version"){
   Console.printf("HP34C V4.0.9.2 GP2=%d STABLE=%d MODE=%s EXT3=%d S3=%d\r\n",digitalRead(PGM_RUN_PIN),int(pgmStable),prgm?"PGM":"RUN",!!(act_reg->ext_flag&(1u<<3)),!!(act_reg->s&(1u<<3)));return;
 }
 if(s=="prgm" || s=="run"){
   Console.println("Use physical PGM/RUN switch");return;
 }
 if(breakoutCommand(s))return;
 if(s=="apo powman"){apoPowman=true;Console.println("APO POWMAN experimental; RUN calculator only; ENTER wake");return;}
 if(s=="apo report"){Console.printf("POWMAN early=%08lx restore=%s\r\n",(unsigned long)powEarlyResult,powRestored?"PASS":"FAIL / cold boot");return;}
 if(s=="apo safe" || s=="apo deep"){apoPowman=false;apoDeep=(s=="apo deep");Console.println(apoDeep?"APO DORMANT experimental":"APO SAFE");return;}
 if(s=="apo on"){apoEnabled=true;Console.println("APO ON");return;}
 if(s=="apo off"){apoEnabled=false;Console.println("APO OFF");return;}
 if(s=="apo status"){Console.printf("APO %s %lu sec idle=%d cycles=%u (RAM only)\r\n",apoEnabled?"ON":"OFF",(unsigned long)apoSeconds,apoIdle(),idleCycles);Console.printf("APO wait=%u PC=%04o BANK=%d PGM=%d UI=%d FAULT=%d WIFI=%d\r\n",apoWaitKind(),act_reg->pc,!!(act_reg->flags&F_BANK),prgm,ui,fault,wifiActive);Console.println(apoPowman?"APO mode=POWMAN experimental":apoDeep?"APO mode=DORMANT experimental; physical key wake; USB reconnect":"APO mode=SAFE; physical key or USB wake");return;}
 if(s=="apo now"){if(!apoIdle())Console.println("APO refused: ACT not at safe wait or active service");else apoEnter();return;}
 if(s=="eyes sleep"){if(wifiActive){Console.println("Switch Wi-Fi OFF first");return;}sleepyEyes();screenDirty=true;draw();return;}
 if(s.startsWith("apo time ")){String v=s.substring(9);long n=v.toInt();if(n<5||n>3600){Console.println("APO time: 5..3600 seconds");return;}apoSeconds=n;Console.printf("APO time %lu sec\r\n",(unsigned long)apoSeconds);return;}

 if(s=="eyes on"){eyesEnabled=true;Console.println("EYES ON (RAM only)");return;}
 if(s=="eyes off"){eyesEnabled=false;Console.println("EYES OFF (RAM only)");return;}
 if(s=="eyes test"){if(wifiActive){Console.println("Switch Wi-Fi OFF before eyes test");return;}playEyes();draw();return;}
 if(s=="eyes status"){Console.println(eyesEnabled?"EYES ON":"EYES OFF");return;}
 if(libraryCommand(s))return;
 if(s=="wifi on"){if(prgm){Console.println("Switch to RUN first");return;}queueWifi(1,false);return;}if(s=="wifi off"){queueWifi(2,false);return;}if(s=="usb status"){Console.report();return;}if(s=="wifi status"){Console.println(wifiActive?WiFi.softAPIP().toString():String("OFF"));Console.printf("WIFI active=%d transition=%d request=%u powered=%d mode=%d APO block=%d UI=%d\r\n",wifiActive,wifiTransition,(unsigned)wifiRequest,(int)WiFi.isPoweredOn(),WiFi.isPoweredOn()?(int)WiFi.getMode():-1,wifiBlocksAPO(),ui);return;}
 if(s=="engineering"||s=="e24"||s=="rfinder"||s.startsWith("rfind ")){if(prgm){Console.println("Switch to RUN first");return;}if(s.startsWith("rfind ")){startR(s.c_str()+6);return;}setUI(s=="engineering"?6:s=="e24"?7:8);return;}
 if(ui==8 && s!="calc" && s!="menu" && s!="clx" && s!="back" && s!="enter"){if(s.length()==1 && (isDigit(s[0])||s==".")){uiKey(s=="."?0101:codes[s[0]-'0']);return;}if(s.length()<sizeof(rInput)){snprintf(rInput,sizeof(rInput),"%s",s.c_str());screenDirty=true;draw();return;}}
 if(s=="menu"||s=="stack"||s=="calc"){if(prgm&&s!="calc"){Console.println("Switch to RUN first");return;}setUI(s=="menu"?1:s=="stack"?2:0);return;}
 if(ui&&ui!=2){if(s=="sst"||s=="down")uiKey(0143);else if(s=="bst"||s=="up")uiKey(0243);else if(s=="enter")uiKey(0163);else if(s=="clx"||s=="back")uiKey(0160);else if(s=="+")uiKey(0143);else if(s=="-")uiKey(0243);else Console.println("Menu: + - enter clx calc");return;}
 if(s=="prgm")ui=0;
 if(s=="help")Console.println("clock 150 / 100 / 48 / 24 / 12 / default / status | panel on / off | contrast 0..255 / status");
 if(s=="help")Console.println("sw status | version | physical PGM/RUN switch");
 if(s=="help")Console.println("quiz | + | 2 | enter | calc");
 if(s=="help")Console.println("today | today MMDD | enter | calc");
 if(s=="help")Console.println("jp test | jp show UTF-8 | jp next | calc");
 if(s=="help")Console.println("apo on/off/status/now/safe/deep/powman/report | apo time SECONDS | eyes sleep");
 if(s=="help")Console.println("eyes test / on / off / status (RAM only)");
 if(s=="help")Console.println("engineering e24 rfinder rfind OHMS | menu stack calc | menu: sst bst enter clx + -");
if(prgm && s!="bst" && s!="sst" && s!="status" && s!="display" && s!="run" && !s.startsWith("oled ")){
  if(s=="clear_prgm"||s=="del"||s=="gto"||s.startsWith("key "))clearSeen();
  else {char b[32];textDisplay(b);if(strlen(b)>=3&&isDigit(b[0])&&isDigit(b[1])&&isDigit(b[2])){int n=atoi(b);if(n>=0&&n<1000)for(int i=n+1;i<1000;i++)seen[i].valid=false;}}
}
if(s=="memstatus"){memStatus();return;}if(s=="save"){if(prgm){Console.println("CM: switch to RUN first");return;}saveMem(true);return;}if(s=="load"){if(haveSave){restoreMem();draw();Console.println("CM: restored");}else Console.println("CM: no saved state");return;}if(s=="memformat confirm"){if(fsOK){Console.println("CM: FS already mounted; format refused");return;}if(LittleFS.format()){initMem();}else Console.println("CM: format failed");return;}if(s=="boot")boot();else if(s=="status"||s=="display")status();else if(s=="oled test"){render("1234567890",true);delay(1500);screenDirty=true;}else if(s=="oled status"){Wire.beginTransmission(addr);int e=Wire.endTransmission();Console.printf("OLED=%s ADDR=0x%02X I2C=%d UPDATES=%u LAST=[%s]\r\n",screen==&sh?"SH1106":screen==&ss32?"SSD1306-32":screen==&ss?"SSD1306-64":"NONE",addr,e,oledUpdates,shown);}else if(s=="oled 32sim"){layout=32;oled(useSSD);}else if(s=="oled 32"){layout=33;oled(true);}else if(s=="oled 64"){layout=64;oled(useSSD);}else if(s=="oled ssd1306"){oled(true);}else if(s=="oled sh1106"){if(layout==33)layout=32;oled(false);}else if(s=="speed original"){turbo=false;Console.println("SPEED ORIGINAL");}else if(s=="speed turbo"){turbo=true;Console.println("SPEED TURBO");}else if(s=="matrix on")matrix=true;else if(s=="matrix off")matrix=false;else if(s=="romcheck"){for(int p=0;p<8192;p+=1024)if(p!=4096){unsigned c=1023;for(int i=p;i<p+1024;i++){unsigned w=program[i];for(int j=0;j<10;j++,w>>=1){unsigned b=c&1;c>>=1;if(b^(w&1))c^=0x331;}}Console.printf("%05o CRC=%04o %s\r\n",p,c,c==0x78?"PASS":"FAIL");}}else if(s.startsWith("key "))tap(strtoul(s.c_str()+4,nullptr,8));else{if(s=="r/s")s="rs";if(s=="x<>y")s="swap";for(const auto &k:shifted){if(s==k.name){tap(k.prefix);tap(k.key);return;}}for(unsigned i=0;i<sizeof(codes);i++)if(s==names[i]){tap(codes[i]);return;}Console.println("save load memstatus | memformat confirm (only if FS unavailable)");Console.println("boot status display romcheck | oled 32sim / 32 / 64 / ssd1306 / sh1106 / test / status | speed original / turbo | matrix on / off | prgm / run | key OCTAL");Console.println("0..9 enter + - * / . clx chs eex f g h a b sto rcl gto gsb rs swap");Console.println("Shifted commands (enter operands separately):");for(const auto &k:shifted){Console.print(k.name);Console.print(" ");}Console.println();}draw();}

#include "studio.h"
static void queueWifi(uint8_t request, bool physical){
  wifiRequest=request;wifiWaitRelease=physical;apoActivity=millis();screenDirty=true;
  Console.printf("[WiFi] queued %s source=%s\r\n",request==1?"ON":"OFF",physical?"KEY":"USB");
}
static void serviceWifiRequest(){
  if(!wifiRequest || wifiTransition)return;
  if(wifiWaitRelease && matrixBits())return;
  uint8_t request=wifiRequest;wifiRequest=0;wifiWaitRelease=false;
  Console.println("[WiFi] dispatch from loop");Console.poll();
  if(request==1){
    if(!wifiActive && !prgm){
      if(clock_get_hz(clk_sys)/1000!=bootClockKHz){
        if(!benchClock(bootClockKHz)){Console.println("WiFi: clock restore failed");screenDirty=true;return;}
        Wire.setClock(100000);
      }
      wifiStart();
    }else if(prgm)Console.println("Switch to RUN first");
  }else wifiStop();
  // Only lower SYS after the radio is fully powered off.
  if(!wifiActive && !wifiTransition && !WiFi.isPoweredOn()){
    if(clock_get_hz(clk_sys)/1000!=48000){
      if(!benchClock(48000))Console.println("WiFi: 48MHz restore failed");
      Wire.setClock(100000);
    }
  }
  apoActivity=millis();screenDirty=true;
  Console.printf("[WiFi] dispatch returned active=%d\r\n",wifiActive);Console.poll();
}
static void pollProgramSwitch(){
  bool raw=digitalRead(PGM_RUN_PIN);
  uint32_t now=millis();
  if(raw!=pgmRaw){pgmRaw=raw;pgmChanged=now;apoActivity=now;}
  if(now-pgmChanged<20)return;
  bool changed=raw!=pgmStable;
  pgmStable=raw;
  if(!changed && prgm==(pgmStable==PGM_SWITCH_HIGH))return;
  if(quizActive)quizExit();
  if(todayActive)todayExit();
  if(jpActive)jpExit();
  if(breakoutActive)brExit();
  setProgramMode(raw==PGM_SWITCH_HIGH);
  Console.println(prgm?"SW: PGM":"SW: RUN");draw();
}
void setup(){
  powReadBoot();powman_disable_all_wakeups();
  bootClockKHz=clock_get_hz(clk_sys)/1000;
  Console.begin(9600);
  Wire.setSDA(4);Wire.setSCL(5);Wire.begin();Wire.setClock(100000);
  Wire.beginTransmission(0x3c);if(Wire.endTransmission()!=0)addr=0x3d;
  oled(true); // native SSD1306 128x32
  if(screen){panelPower(false);setBrightness();screen->fillScreen(0);flushOLED();}
  if(WiFi.isPoweredOn()){WiFi.mode(WIFI_OFF);WiFi.powerOff();}
  for(int i=10;i<=19;i++)pinMode(i,INPUT);
  for(auto p:cols)pinMode(p,INPUT_PULLUP);
  pinMode(PGM_RUN_PIN,INPUT_PULLUP);
  delay(30);startupHeld=matrixBits()==(1ULL<<(4*5+1));
  boot();initMem();
  if(powRestored && fault<0){
    memcpy(act_reg,powRecovered.image.cpu,sizeof(powRecovered.image.cpu));act_reg->ram_addr=powRecovered.image.ramAddr;memcpy(act_reg->ram,powRecovered.image.ram,sizeof(powRecovered.image.ram));
    turbo=powRecovered.turboMode;eyesEnabled=powRecovered.eyes;brightness=powRecovered.bright;apoEnabled=powRecovered.enabled;apoSeconds=powRecovered.seconds;apoPowman=true;startupHeld=true;setBrightness();
  }else if(haveSave && fault<0)clearColdStack();
  else if(fault<0 && apoWaitKind()==2){
    char msg[32];textDisplay(msg);
    if(strstr(msg,"Pr") && strstr(msg,"Error")){
      if(keyHandshake(0160)){
        clearColdStack();
        Console.println("CM: cold-start Pr Error acknowledged");
      }
    }
  }
  pgmRaw=pgmStable=digitalRead(PGM_RUN_PIN);pgmChanged=millis();
  setProgramMode(pgmStable==PGM_SWITCH_HIGH);
  if(powRestored){ui=0;draw();panelPower(true);}
  else if(startupHeld && !prgm){ui=1;draw();panelPower(true);}
  else if(eyesEnabled && fault<0 && screen){
    eyesFrame(2,0,0,false);panelPower(true);playEyes();draw();
  }else{draw();panelPower(true);}
  if(!benchClock(powRestored?powRecovered.clockKHz:48000))Console.println("CLOCK: startup clock failed");
  Wire.setClock(100000);
  Console.printf("POWMAN early=%08lx restore=%s\r\n",(unsigned long)powEarlyResult,powRestored?"PASS":"FAIL / cold boot");
  Console.println("HP34C V4.0.9.2 - type help");status();Console.print("> ");apoActivity=millis();
}
void loop(){

  Console.poll();
  if(apoSleeping){
    bool key=matrixBits()!=0;
    if(key || Console.available() || pgmSwitchMoved())apoWake(key);
    else {delay(10);return;}
  }
  if(!apoSleeping)pollProgramSwitch();
  static String line;
  static unsigned last=0;
  while(Console.available()){
    char c=Console.read();apoActivity=millis();
    if(c=='\r'||c=='\n'){
      if(line.length()){Console.print("\r\n");command(line);line="";Console.print("> ");}
    }else if(c==8||c==127){if(line.length()){line.remove(line.length()-1);Console.print("\b \b");}}
    else if((uint8_t)c>=32&&line.length()<100){line+=c;Console.write(c);}
  }
  if(apoSleeping)return;
  pollProgramSwitch();
  serviceWifiRequest();
  batteryPoll();
  wifiPoll();
  if(wifiActive)yield();
  Console.poll();
  if(quizActive){quizTick();return;}
  if(jpActive){jpTick();return;}
  if(quizRequested||breakoutRequested){
    if(matrixBits())return;
    bool q=quizRequested;quizRequested=breakoutRequested=false;
    if(ui==1&&!prgm){if(q)quizStart();else breakoutStart();}
    if(quizActive||breakoutActive)return;
  }
  if(todayRequested){
    if(matrixBits())return;
    todayRequested=false;
    if(ui==1 && !prgm){Console.println("TODAY: menu dispatch");todayStart();}
    if(todayActive)return;
  }
  if(todayActive){todayTick();return;}
  if(breakoutActive){breakoutTick();return;}
  scan();if(breakoutActive||todayActive||quizActive)return;if(ui==0||ui==2)words(turbo?500:10);
  if(wifiActive){wifiPoll();yield();}
  if(!apoIdle()||startupHeld||matrixBits())apoActivity=millis();
  else if(apoEnabled && millis()-apoActivity>=apoSeconds*1000UL){apoEnter();if(apoSleeping)return;}
  // No idle flash writes. Save explicitly or on PRGM -> RUN.
  if(millis()-last>=150){last=millis();draw();}
}
