#pragma once
#include <Arduino.h>
// Main-loop-only buffered USB output. Drop excess logs rather than wait for host.
class SafeConsole : public Print {
  static constexpr unsigned N=16384;
  uint8_t buf[N]; unsigned head=0,tail=0; uint32_t dropped=0; bool connected=false;
public:
  using Print::write;
  void begin(unsigned baud){Serial.begin(baud);}
  int available(){return Serial.available();}
  int read(){return Serial.read();}
  size_t write(uint8_t c) override {
    unsigned next=(head+1)%N;
    if(next==tail){dropped++;return 1;}
    buf[head]=c;head=next;return 1;
  }
  void poll(){
    if(!Serial){connected=false;return;}
    if(!connected){connected=true;}
    int room=Serial.availableForWrite();
    if(room<=0||head==tail)return;
    unsigned n=head>tail?head-tail:N-tail;
    if(n>(unsigned)room)n=room;if(n>64)n=64;
    size_t sent=Serial.write(buf+tail,n);if(sent<=n)tail=(tail+sent)%N;
  }
  void report(){printf("USB queued=%u dropped=%lu DTR/open=%d\r\n",(head+N-tail)%N,(unsigned long)dropped,(int)(bool)Serial);}
};
static SafeConsole Console;
