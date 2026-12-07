#pragma once
#include "quiz_data.h"
#include "quiz_four_data.h"
static bool quizFour=false;
static uint8_t quizOption=0;
static bool quizActive=false,quizRelease=true;
static uint8_t quizLevel=0,quizState=0,quizNumber=0,quizScore=0;
static uint16_t quizChosen[10];
static uint64_t quizRaw=0,quizStable=0;
static uint32_t quizChanged=0,quizTime=0;
static unsigned quizOffset=0,quizNext=0;
static bool quizCorrect=false;
static const char* quizQuestion(){return quizFour?(const char*)fourBlob+fourOffsets[quizChosen[quizNumber]]:(const char*)quizBlob+quizOffsets[quizChosen[quizNumber]];}
static const char* quizField(unsigned n){const char* q=quizQuestion();while(n--)q+=strlen(q)+1;return q;}
static const char* quizNote(){return quizField(quizFour?5:1);}
static String quizResultText(){String t;if(quizFour){t="正解：";t+=char('A'+fourAnswers[quizChosen[quizNumber]]);t+=" ";t+=quizField(1+fourAnswers[quizChosen[quizNumber]]);t+=" ";}else t=quizAnswers[quizChosen[quizNumber]]?"正解：○ ":"正解：× ";t+=*quizNote()?quizNote():"解説なし";return t;}
static void quizText(const String &t){unsigned i=quizOffset;int x=0,y=8;while(i<t.length()){unsigned old=i;uint32_t c=jpDecode(t,i);int w=jpWidth(c);if(x+w>128){x=0;y+=12;}if(y+12>32){i=old;break;}jpGlyph(x,y,c);x+=w;}quizNext=i;}
static void quizDraw(){screen->fillScreen(0);screen->setTextSize(1);screen->setTextColor(1);screen->setTextWrap(false);screen->setCursor(0,0);char h[32];
 if(quizState==5){screen->print("QUIZ / AOTERA");quizText(quizFour?"四択クイズ  +/-切替":"○×クイズ  +/-切替");}
 else if(quizState==0){screen->print(quizFour?"QUIZ 4 CHOICE":"QUIZ / AOTERA");quizText(quizLevel?String("難易度 ")+String(quizLevel)+"  +/-で選択":String("全難易度  +/-で選択"));}
 else if(quizState==1){snprintf(h,sizeof(h),"Q%02u/10 %s",quizNumber+1,quizOffset?"CONT":"ENTER>");screen->print(h);quizText(String(quizQuestion()));}
 else if(quizState==2){if(quizFour){snprintf(h,sizeof(h),"%c/ D +/- ENT",'A'+quizOption);screen->print(h);quizText(String(quizField(1+quizOption)));}else{screen->print("ANSWER");quizText("＋：○ 正しい －：× 間違い");}}
 else if(quizState==3){snprintf(h,sizeof(h),"%s %u/%u",quizCorrect?"CORRECT":"WRONG",quizScore,quizNumber+1);screen->print(h);String t=quizResultText();quizText(t);}
 else{screen->print("QUIZ RESULT");quizText(String("１０問中")+String(quizScore)+"問正解 得点 "+String(quizScore*10)+"点");}flushOLED();}
static void quizExit(){quizActive=false;startupHeld=true;ui=0;apoActivity=millis();screenDirty=true;draw();}
static void quizStart(){if(!screen||wifiActive||prgm||matrix||fault>=0||layout==64||breakoutActive||jpActive||todayActive){Console.println("QUIZ requires RUN, Wi-Fi OFF, 32 layout");return;}ui=0;quizActive=true;quizRelease=true;quizRaw=quizStable=0;quizChanged=quizTime=millis();quizState=5;quizOffset=0;quizDraw();Console.println("Aotera Quiz Dataset https://github.com/ihayato/aotera-quiz CC BY-SA 4.0");}
static void quizBegin(){uint16_t lo=quizLevel?quizBounds[quizLevel-1]:0,hi=quizLevel?quizBounds[quizLevel]:quizBounds[5];if(quizFour){lo=quizLevel?(quizLevel-1)*200:0;hi=quizLevel?quizLevel*200:1000;}randomSeed(micros());for(int i=0;i<10;i++){bool dup;do{quizChosen[i]=random(lo,hi);dup=false;for(int j=0;j<i;j++)if(quizChosen[j]==quizChosen[i])dup=true;}while(dup);}quizNumber=quizScore=0;quizState=1;quizOffset=0;quizDraw();}
static void quizKey(int k){quizTime=millis();if(k==0160){quizExit();return;}if(quizState==5){if(k==0143||k==0243)quizFour=!quizFour;else if(k==0163)quizState=0;}else if(quizState==0){if(k==0143)quizLevel=(quizLevel+1)%6;else if(k==0243)quizLevel=(quizLevel+5)%6;else if(k==0163){quizBegin();return;}}
 else if(quizState==1&&k==0163){if(quizNext<strlen(quizQuestion()))quizOffset=quizNext;else{quizState=2;quizOffset=0;quizOption=0;}}
 else if(quizState==2&&quizFour){if(k==0143||k==0243){quizOption=(quizOption+(k==0143?1:3))%4;quizOffset=0;}else if(k==0163){if(quizNext<strlen(quizField(1+quizOption)))quizOffset=quizNext;else{quizCorrect=quizOption==fourAnswers[quizChosen[quizNumber]];if(quizCorrect)quizScore++;quizState=3;quizOffset=0;}}}
 else if(quizState==2&&(k==0143||k==0243)){quizCorrect=(k==0143)==bool(quizAnswers[quizChosen[quizNumber]]);if(quizCorrect)quizScore++;quizState=3;quizOffset=0;}
 else if(quizState==3&&k==0163){String t=quizResultText();if(quizNext<t.length())quizOffset=quizNext;else{quizOffset=0;if(++quizNumber==10)quizState=4;else quizState=1;}}
 else if(quizState==4&&k==0163){quizState=5;quizOffset=0;}quizDraw();}
static bool quizCommand(const String &s){if(!quizActive){if(s!="quiz")return false;quizStart();return true;}if(s=="calc"||s=="clx"||s=="back")quizExit();else if(s=="enter"||s=="next")quizKey(0163);else if(s=="+"||s=="true")quizKey(0143);else if(s=="-"||s=="false")quizKey(0243);else Console.println("QUIZ: + / - / enter / calc");return true;}
static void quizTick(){uint32_t now=millis();if(now-quizTime>=60000UL){quizExit();return;}uint64_t raw=matrixBits();if(quizRelease){if(raw)return;quizRelease=false;quizRaw=quizStable=0;quizChanged=now;return;}if(raw!=quizRaw){quizRaw=raw;quizChanged=now;}if(now-quizChanged>=20&&quizStable!=quizRaw){quizStable=quizRaw;int k=extensionKey(raw);if(k==0143||k==0243||k==0163||k==0160)quizKey(k);}}
