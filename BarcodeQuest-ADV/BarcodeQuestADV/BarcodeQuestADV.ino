#include <M5Cardputer.h>
#include <M5UnitQRCode.h>
#include <Preferences.h>
#include "engine.h"

Preferences saves;
M5UnitQRCodeI2C reader;
bool active=false;
uint32_t deadline, lastFrame;
void setup(){
 auto cfg=M5.config();
 M5Cardputer.begin(cfg,true);
 M5Cardputer.Display.setRotation(1);
 M5Cardputer.Display.setSwapBytes(true);
 saves.begin("bquest",false);
 saves.getBytes("eclipse",&quest::book,sizeof quest::book);
 saves.getBytes("pantry",quest::pantryPtr(),sizeof quest::book);
 quest::restoreTheme(saves.getBool("mayhem",false));
 quest::validate();
 quest::randomize(esp_random());
 M5Cardputer.Speaker.setVolume(55);
}
void loop(){
 M5Cardputer.update();
 auto &kb=M5Cardputer.Keyboard;
 if(kb.isChange()&&kb.isPressed()){
  auto &keys=kb.keysState();
  if(keys.enter)quest::press(13);
  else if(keys.del)quest::press(8);
  else if(!keys.word.empty())quest::press(keys.word.back());
 }
 if(quest::reading&&!active){
  active=reader.begin(&Wire,UNIT_QRCODE_ADDR,2,1,100000U);
  if(active){
   reader.setTriggerMode(MANUAL_SCAN_MODE);
   reader.setDecodeTrigger(true);
   deadline=millis()+12000;
  }else quest::failed();
 }
 if(active&&!quest::reading){reader.setDecodeTrigger(false);active=false;}
 if(quest::changed()){
  saves.putBytes(quest::theme()?"pantry":"eclipse",&quest::book,sizeof quest::book);
  saves.putBool("mayhem",quest::theme());
 }
 if(millis()-lastFrame<40){delay(1);return;}
 lastFrame=millis();
 if(active){
  if(reader.getDecodeReadyStatus()==1){
   uint16_t n=reader.getDecodeLength();
   uint8_t code[98]={};
   // Reject incomplete I2C reads instead of filling missing bytes with 0xff.
   bool ok=false;
   if(n&&n<=sizeof code){
    Wire.beginTransmission(UNIT_QRCODE_ADDR);
    Wire.write(uint8_t(UNIT_QRCODE_DATA_REG & 255));
    Wire.write(uint8_t(UNIT_QRCODE_DATA_REG >> 8));
    if(Wire.endTransmission(false)==0 && Wire.requestFrom(uint8_t(UNIT_QRCODE_ADDR),size_t(n))==n){
     for(int i=0;i<n;i++)code[i]=Wire.read();
     ok=quest::submitCode(code,n);
    }
   }
   if(!ok)quest::failed();
  }else if(int32_t(millis()-deadline)>=0)quest::failed();
 }
 quest::step();
 int toneId=quest::audioEvent();
 const int hz[]={0,640,988,330,130,220,98,1320};
 if(auto pcm=quest::combatPCM(toneId))M5Cardputer.Speaker.playRaw(pcm,quest::combatSize(),quest::combatRate(),false,1,0,true);
 else if(toneId>0&&toneId<8)M5Cardputer.Speaker.tone(hz[toneId],toneId==1?24:125);
 M5Cardputer.Display.pushImage(0,0,240,135,quest::render());
}
