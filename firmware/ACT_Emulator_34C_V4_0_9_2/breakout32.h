#pragma once
// Uses the existing display object and its existing logical top 32 rows.
static bool breakoutActive=false, brLaunched=false, brOver=false, brRelease=false;
static int brPad=42, brLives=3, brStage=1, brScore=0, brBest=0;
static float brX=50,brY=26,brDX=.65f,brDY=-.85f;
static bool brBlocks[3][9];
static uint32_t brFrame=0,brKeyTime=0; static uint64_t brRaw=0,brStable=0;
static void brResetBall(){brLaunched=false;brX=brPad+8;brY=26;brDX=.65f;brDY=-.85f;}
static void brFill(){for(auto &row:brBlocks)for(auto &b:row)b=true;brResetBall();}
static void brDraw(){
 screen->fillScreen(0);screen->setTextSize(1);screen->setTextWrap(false);screen->setTextColor(1);
 for(int r=0;r<3;r++)for(int c=0;c<9;c++)if(brBlocks[r][c])screen->fillRect(2+c*11,2+r*4,9,3,1);
 screen->drawFastVLine(101,0,32,1);screen->fillRect(brPad,29,17,2,1);screen->fillRect((int)brX,(int)brY,2,2,1);
 screen->setCursor(104,0);screen->print("PTS");screen->setCursor(104,8);screen->print(brScore%10000);
 screen->setCursor(104,16);screen->print("L");screen->print(brLives);screen->setCursor(104,24);screen->print("S");screen->print(brStage%100);
 if(!brLaunched){screen->fillRect(0,15,100,9,0);screen->setCursor(2,15);screen->print(brOver?"OVER: ENTER":"ENTER: START");}
 flushOLED();
}
void breakoutStart(){
 if(!screen||wifiActive||prgm||matrix||fault>=0||layout==64){Console.println("BREAKOUT: requires OLED 32 layout, RUN, Wi-Fi OFF, matrix OFF");return;}
 breakoutActive=true;brRelease=true;brRaw=brStable=0;brKeyTime=brFrame=millis();brPad=42;brLives=3;brStage=1;brScore=0;brOver=false;brFill();brDraw();
 Console.println("BREAKOUT: - left, + right, ENTER launch, CLX exit");
}
static void brExit(){breakoutActive=false;startupHeld=true;ui=0;apoActivity=millis();screenDirty=true;draw();Console.println("BREAKOUT exit");}
static void brMove(int d){brPad=constrain(brPad+d,0,83);if(!brLaunched)brX=brPad+8;}
static void brEnter(){if(brOver){brPad=42;brLives=3;brStage=1;brScore=0;brOver=false;brFill();}brLaunched=true;}
static bool breakoutCommand(const String &s){
 if(!breakoutActive){if(s=="game"||s=="game 1"||s=="breakout"){breakoutStart();return true;}return false;}
 if(s=="calc"||s=="clx"||s=="back")brExit();else if(s=="-"||s=="left")brMove(-5);else if(s=="+"||s=="right")brMove(5);else if(s=="enter")brEnter();else Console.println("BREAKOUT: + / - / enter / calc");return true;
}
static void breakoutTick(){
 uint32_t now=millis();uint64_t raw=matrixBits();
 if(brRelease){if(!raw){brRelease=false;brRaw=brStable=0;brKeyTime=now;}raw=0;}
 if(raw!=brRaw){brRaw=raw;brKeyTime=now;}
 if(now-brKeyTime>=20 && brStable!=brRaw){brStable=brRaw;if(extensionKey(brStable)==0160){brExit();return;}if(extensionKey(brStable)==0163)brEnter();}
 if(now-brFrame<45)return;brFrame=now;
 if(extensionKey(brStable)==0243)brMove(-3);else if(extensionKey(brStable)==0143)brMove(3);
 if(brLaunched){
 float speed=1.0f+min(1.5f,brScore*.0015f);int steps=3;
 for(int i=0;i<steps&&brLaunched;i++){
 float oldY=brY;brX+=brDX*speed/steps;brY+=brDY*speed/steps;
 if(brX<0){brX=0;brDX=fabsf(brDX);}if(brX>98){brX=98;brDX=-fabsf(brDX);}if(brY<0){brY=0;brDY=fabsf(brDY);}
 bool hit=false;for(int r=0;r<3&&!hit;r++)for(int c=0;c<9&&!hit;c++){int x=2+c*11,y=2+r*4;if(brBlocks[r][c]&&brX+2>x&&brX<x+9&&brY+2>y&&brY<y+3){brBlocks[r][c]=false;brY=oldY;brDY=-brDY;brScore+=10;if(brScore>brBest)brBest=brScore;hit=true;}}
 if(brDY>0&&oldY+2<=29&&brY+2>=29&&brX+2>brPad&&brX<brPad+17){brY=27;brDY=-fabsf(brDY);brDX=constrain((brX+1-brPad-8)*.13f,-1.1f,1.1f);if(fabsf(brDX)<.25f)brDX=brDX<0?-.25f:.25f;}
 if(brY>=32){if(--brLives<=0)brOver=true;brResetBall();}
 bool any=false;for(auto &row:brBlocks)for(bool b:row)any|=b;if(!any){brStage++;brFill();}
 }
 }
 brDraw();
}
