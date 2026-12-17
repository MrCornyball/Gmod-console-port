#include <sstream>
#include <iostream>
#include <cstdint>
#include <cmath>
#include <orbis/libkernel.h>
#include "../../_common/log.h"
#include "../../_common/graphics.h"
#include "ps4_input.hpp"
#define FRAME_WIDTH 1920
#define FRAME_HEIGHT 1080
#define FRAME_DEPTH 4
std::stringstream debugLogStream;

static const uint8_t* glyph(char c) {
 static const uint8_t blank[7]={0,0,0,0,0,0,0};
 static const uint8_t f[][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},{0,0,0,31,0,0,0},{0,0,0,0,0,6,6},{0,4,4,0,4,4,0}};
 if(c>='A'&&c<='Z') return f[c-'A']; if(c>='0'&&c<='9') return f[26+c-'0']; if(c=='-') return f[36]; if(c=='.') return f[37]; if(c==':') return f[38]; return blank;
}
static void drawText(Scene2D* s,int x,int y,const char* v,int scale,Color color) {
 for(;*v;++v,x+=6*scale){const uint8_t* r=glyph(*v>='a'&&*v<='z'?*v-32:*v);for(int j=0;j<7;++j)for(int i=0;i<5;++i)if(r[j]&(1<<(4-i)))s->DrawRectangle(x+i*scale,y+j*scale,scale,scale,color);}
}
static void drawAxisBar(Scene2D* s,int x,int y,int w,float value,Color color){
 s->DrawRectangle(x,y,w,18,{35,43,58});
 int center=x+w/2,n=(int)((w/2)*fabsf(value));if(n>w/2)n=w/2;
 s->DrawRectangle(value<0?center-n:center,y,n,18,color);
 s->DrawRectangle(center-2,y-4,4,26,{190,200,215});
}
static void drawTriggerBar(Scene2D* s,int x,int y,int w,float value,Color color){
 s->DrawRectangle(x,y,w,18,{35,43,58});int n=(int)(w*value);if(n<0)n=0;if(n>w)n=w;
 s->DrawRectangle(x,y,n,18,color);
}
int main(){
 setvbuf(stdout,NULL,_IONBF,0);DEBUGLOG<<"Native PS4 graphics/input diagnostic";
 Scene2D* scene = new Scene2D(FRAME_WIDTH,FRAME_HEIGHT,FRAME_DEPTH);
 if(!scene->Init(0xC000000,2)){DEBUGLOG<<"VideoOut init failed";for(;;)sceKernelUsleep(1000000);}
 Ps4Input input;bool ready=input.initialize();if(!ready)DEBUGLOG<<"Controller init failed: "<<input.lastError();
 const Color bg={12,17,27},panel={24,32,46},white={235,240,248},cyan={35,190,220},green={70,210,135},orange={245,165,65};
 int frame=0;
 for(;;){
  if(ready)input.poll();scene->FrameBufferClear();scene->DrawRectangle(0,0,FRAME_WIDTH,FRAME_HEIGHT,bg);scene->DrawRectangle(0,0,FRAME_WIDTH,112,{18,28,43});scene->DrawRectangle(0,108,FRAME_WIDTH,4,cyan);
  drawText(scene,72,38,"PS4 NATIVE INPUT TEST",6,white);
  drawText(scene,74,145,input.connected()?"DUALSHOCK 4 CONNECTED":"CONTROLLER NOT CONNECTED",3,input.connected()?green:orange);
  scene->DrawRectangle(72,220,850,360,panel);drawText(scene,112,255,"LEFT STICK",4,white);drawText(scene,112,325,"X",3,cyan);drawAxisBar(scene,180,326,620,input.leftX(),cyan);drawText(scene,112,390,"Y",3,cyan);drawAxisBar(scene,180,391,620,input.leftY(),cyan);drawText(scene,112,485,"L2",3,orange);drawTriggerBar(scene,180,486,620,input.leftTrigger(),orange);
  scene->DrawRectangle(998,220,850,360,panel);drawText(scene,1038,255,"RIGHT STICK",4,white);drawText(scene,1038,325,"X",3,cyan);drawAxisBar(scene,1106,326,620,input.rightX(),cyan);drawText(scene,1038,390,"Y",3,cyan);drawAxisBar(scene,1106,391,620,input.rightY(),cyan);drawText(scene,1038,485,"R2",3,orange);drawTriggerBar(scene,1106,486,620,input.rightTrigger(),orange);
  scene->DrawRectangle(72,630,1776,300,panel);drawText(scene,112,665,"BUTTON STATUS",4,white);
  const uint32_t masks[]={ORBIS_PAD_BUTTON_CROSS,ORBIS_PAD_BUTTON_CIRCLE,ORBIS_PAD_BUTTON_SQUARE,ORBIS_PAD_BUTTON_TRIANGLE,ORBIS_PAD_BUTTON_L1,ORBIS_PAD_BUTTON_R1,ORBIS_PAD_BUTTON_OPTIONS,ORBIS_PAD_BUTTON_TOUCH_PAD};
  const char* names[]={"CROSS","CIRCLE","SQUARE","TRIANGLE","L1","R1","OPTIONS","TOUCHPAD"};
  for(int i=0;i<8;++i){int x=112+(i%4)*420,y=745+(i/4)*82;scene->DrawRectangle(x,y,360,58,input.down(masks[i])?green:Color{45,55,70});drawText(scene,x+18,y+17,names[i],3,white);}
  drawText(scene,74,985,"BUILD: OPENORBIS  |  INPUT + VIDEOOUT",2,{145,160,180});scene->SubmitFlip(frame);scene->FrameWait(frame);scene->FrameBufferSwap();++frame;sceKernelUsleep(16000);
 }
 return 0;
}