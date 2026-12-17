#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <sstream>
#include <iostream>
#include <orbis/libkernel.h>
#include "../../_common/log.h"
#include "../../_common/graphics.h"
#include "ps4_input.hpp"

#define WIDTH 1920
#define HEIGHT 1080
#define PIXELS (WIDTH * HEIGHT)

std::stringstream debugLogStream;
static float depthBuffer[PIXELS];
static uint32_t* frameBuffer = NULL;
static const uint32_t BACKGROUND = 0x800D121D;

struct Vec3 { float x,y,z; };
struct ScreenVertex { float x,y,z; };

static Vec3 rotateVertex(Vec3 p, float ax, float ay) {
    const float cx=cosf(ax), sx=sinf(ax), cy=cosf(ay), sy=sinf(ay);
    const float y=p.y*cx-p.z*sx, z1=p.y*sx+p.z*cx;
    return {p.x*cy+z1*sy, y, -p.x*sy+z1*cy+4.5f};
}
static ScreenVertex project(Vec3 p) {
    const float focal=720.0f;
    return {WIDTH*0.5f+(p.x*focal/p.z), HEIGHT*0.48f-(p.y*focal/p.z), p.z};
}
static float edge(float ax,float ay,float bx,float by,float px,float py) {
    return (px-ax)*(by-ay)-(py-ay)*(bx-ax);
}
static void triangle(ScreenVertex a, ScreenVertex b, ScreenVertex c, Color color) {
    float area=edge(a.x,a.y,b.x,b.y,c.x,c.y);
    if(fabsf(area)<0.001f) return;
    int minX=(int)fmaxf(0.0f,floorf(fminf(a.x,fminf(b.x,c.x))));
    int maxX=(int)fminf((float)WIDTH-1,ceilf(fmaxf(a.x,fmaxf(b.x,c.x))));
    int minY=(int)fmaxf(0.0f,floorf(fminf(a.y,fminf(b.y,c.y))));
    int maxY=(int)fminf((float)HEIGHT-1,ceilf(fmaxf(a.y,fmaxf(b.y,c.y))));
    for(int y=minY;y<=maxY;++y) for(int x=minX;x<=maxX;++x) {
        const float px=x+0.5f, py=y+0.5f;
        const float w0=edge(b.x,b.y,c.x,c.y,px,py)/area;
        const float w1=edge(c.x,c.y,a.x,a.y,px,py)/area;
        const float w2=1.0f-w0-w1;
        if(w0>=0.0f && w1>=0.0f && w2>=0.0f) {
            const float z=w0*a.z+w1*b.z+w2*c.z;
            const int index=y*WIDTH+x;
            if(z<depthBuffer[index]) { depthBuffer[index]=z; frameBuffer[index]=0x80000000u | ((uint32_t)color.r<<16) | ((uint32_t)color.g<<8) | color.b; }
        }
    }
}
static Color shade(Color c,float light) {
    return {(uint8_t)(c.r*light),(uint8_t)(c.g*light),(uint8_t)(c.b*light)};
}

int main() {
    setvbuf(stdout,NULL,_IONBF,0);
    DEBUGLOG << "PS4 software 3D scene prototype starting";
    Scene2D* scene=new Scene2D(WIDTH,HEIGHT,4);
    if(!scene->Init(0xC000000,2)) {
        DEBUGLOG << "VideoOut initialization failed";
        for(;;) sceKernelUsleep(1000000);
    }
    Ps4Input input;
    const bool inputReady=input.initialize();
    if(!inputReady) DEBUGLOG << "Controller unavailable; using automatic rotation";
    const Vec3 vertices[8]={
        {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
        {-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}
    };
    const int faces[12][3]={
        {0,2,1},{0,3,2},{4,5,6},{4,6,7},
        {0,1,5},{0,5,4},{3,7,6},{3,6,2},
        {0,4,7},{0,7,3},{1,2,6},{1,6,5}
    };
    const Color faceColors[6]={
        {220,75,65},{65,175,230},{85,205,125},
        {225,185,70},{160,105,220},{65,205,195}
    };
    ScreenVertex projected[8];
    float angle=0.0f;
    int frame=0;
    for(;;) {
        float ax=angle*0.63f, ay=angle;
        if(inputReady && input.poll()) {
            ax += input.rightY()*0.025f;
            ay += input.rightX()*0.025f;
        }
        for(int i=0;i<8;++i) projected[i]=project(rotateVertex(vertices[i],ax,ay));
        float minXF=(float)WIDTH, minYF=(float)HEIGHT, maxXF=0.0f, maxYF=0.0f;
        for(int i=0;i<8;++i) {
            if(projected[i].x<minXF) minXF=projected[i].x;
            if(projected[i].y<minYF) minYF=projected[i].y;
            if(projected[i].x>maxXF) maxXF=projected[i].x;
            if(projected[i].y>maxYF) maxYF=projected[i].y;
        }
        int clearMinX=(int)fmaxf(0.0f,floorf(minXF));
        int clearMaxX=(int)fminf((float)WIDTH-1,ceilf(maxXF));
        int clearMinY=(int)fmaxf(0.0f,floorf(minYF));
        int clearMaxY=(int)fminf((float)HEIGHT-1,ceilf(maxYF));
        frameBuffer=scene->GetActiveFrameBuffer();
        for(int i=0;i<PIXELS;++i) frameBuffer[i]=BACKGROUND;
        for(int y=clearMinY;y<=clearMaxY;++y) {
            float* row=depthBuffer+y*WIDTH;
            for(int x=clearMinX;x<=clearMaxX;++x) row[x]=100000.0f;
        }
        for(int f=0;f<12;++f) {
            const int face=f/2;
            const ScreenVertex a=projected[faces[f][0]];
            const ScreenVertex b=projected[faces[f][1]];
            const ScreenVertex c=projected[faces[f][2]];
            triangle(a,b,c,shade(faceColors[face],0.72f+0.045f*face));
        }
        scene->SubmitFlip(frame);
        scene->FrameWait(frame);
        scene->FrameBufferSwap();
        ++frame;
        angle+=0.012f;
        sceKernelUsleep(16000);
    }
    return 0;
}
