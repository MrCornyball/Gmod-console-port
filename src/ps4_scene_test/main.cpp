#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <sstream>
#include <iostream>
#include <orbis/libkernel.h>
#include "../../_common/log.h"
#include "../../_common/graphics.h"
#include "ps4_input.hpp"

#define WIDTH 1280
#define HEIGHT 720
#define PIXELS (WIDTH * HEIGHT)

std::stringstream debugLogStream;
static float depthBuffer[PIXELS];
static uint32_t* frameBuffer = NULL;
static const uint32_t SKY = 0x800D1828;

struct Vec3 { float x,y,z; };
struct ScreenVertex { float x,y,z; };
struct Camera { float x,y,z,yaw,pitch; };

static Vec3 cameraSpace(Vec3 p,const Camera& c) {
    const float dx=p.x-c.x, dy=p.y-c.y, dz=p.z-c.z;
    const float cy=cosf(c.yaw), sy=sinf(c.yaw);
    const float x=dx*cy-dz*sy;
    const float z0=dx*sy+dz*cy;
    const float cp=cosf(c.pitch), sp=sinf(c.pitch);
    return {x,dy*cp-z0*sp,dy*sp+z0*cp};
}
static bool project(Vec3 p,const Camera& c,ScreenVertex& out) {
    Vec3 v=cameraSpace(p,c);
    if(v.z<0.20f) return false;
    const float focal=540.0f;
    out={WIDTH*0.5f+v.x*focal/v.z,HEIGHT*0.5f-v.y*focal/v.z,v.z};
    return true;
}
static float edge(float ax,float ay,float bx,float by,float px,float py) {
    return (px-ax)*(by-ay)-(py-ay)*(bx-ax);
}
static void triangle(ScreenVertex a,ScreenVertex b,ScreenVertex c,Color color) {
    float area=edge(a.x,a.y,b.x,b.y,c.x,c.y);
    if(fabsf(area)<0.001f) return;
    int minX=(int)fmaxf(0.0f,floorf(fminf(a.x,fminf(b.x,c.x))));
    int maxX=(int)fminf((float)WIDTH-1,ceilf(fmaxf(a.x,fmaxf(b.x,c.x))));
    int minY=(int)fmaxf(0.0f,floorf(fminf(a.y,fminf(b.y,c.y))));
    int maxY=(int)fminf((float)HEIGHT-1,ceilf(fmaxf(a.y,fmaxf(b.y,c.y))));
    for(int y=minY;y<=maxY;++y) for(int x=minX;x<=maxX;++x) {
        const float px=x+0.5f,py=y+0.5f;
        const float w0=edge(b.x,b.y,c.x,c.y,px,py)/area;
        const float w1=edge(c.x,c.y,a.x,a.y,px,py)/area;
        const float w2=1.0f-w0-w1;
        if(w0>=0.0f && w1>=0.0f && w2>=0.0f) {
            const float z=w0*a.z+w1*b.z+w2*c.z;
            const int index=y*WIDTH+x;
            if(z<depthBuffer[index]) {
                depthBuffer[index]=z;
                frameBuffer[index]=0x80000000u|((uint32_t)color.r<<16)|((uint32_t)color.g<<8)|color.b;
            }
        }
    }
}
static Color shade(Color c,float k) {
    return {(uint8_t)(c.r*k),(uint8_t)(c.g*k),(uint8_t)(c.b*k)};
}
static void drawTriangle3D(Vec3 a,Vec3 b,Vec3 c,const Camera& camera,Color color) {
    ScreenVertex pa,pb,pc;
    if(!project(a,camera,pa)||!project(b,camera,pb)||!project(c,camera,pc)) return;
    triangle(pa,pb,pc,color);
}
static void drawCube(float cx,float cy,float cz,float size,const Camera& camera) {
    const float h=size*0.5f;
    const Vec3 v[8]={
        {cx-h,cy-h,cz-h},{cx+h,cy-h,cz-h},{cx+h,cy+h,cz-h},{cx-h,cy+h,cz-h},
        {cx-h,cy-h,cz+h},{cx+h,cy-h,cz+h},{cx+h,cy+h,cz+h},{cx-h,cy+h,cz+h}
    };
    const int faces[12][3]={
        {0,2,1},{0,3,2},{4,5,6},{4,6,7},
        {0,1,5},{0,5,4},{3,7,6},{3,6,2},
        {0,4,7},{0,7,3},{1,2,6},{1,6,5}
    };
    const Color colors[6]={
        {190,75,65},{65,145,210},{80,175,105},
        {205,165,65},{145,90,195},{55,175,170}
    };
    for(int i=0;i<12;++i) {
        const int f=i/2;
        drawTriangle3D(v[faces[i][0]],v[faces[i][1]],v[faces[i][2]],camera,shade(colors[f],0.78f+0.035f*f));
    }
}
static void drawGridLine(Vec3 a,Vec3 b,const Camera& camera,Color color) {
    Vec3 ca=cameraSpace(a,camera),cb=cameraSpace(b,camera);
    if(ca.z<0.20f && cb.z<0.20f) return;
    if(ca.z<0.20f || cb.z<0.20f) return;
    const float focal=540.0f;
    const float ax=WIDTH*0.5f+ca.x*focal/ca.z, ay=HEIGHT*0.5f-ca.y*focal/ca.z;
    const float bx=WIDTH*0.5f+cb.x*focal/cb.z, by=HEIGHT*0.5f-cb.y*focal/cb.z;
    const int steps=(int)fmaxf(fabsf(bx-ax),fabsf(by-ay));
    if(steps<=0 || steps>4000) return;
    for(int i=0;i<=steps;++i) {
        const float t=(float)i/steps;
        const int x=(int)(ax+(bx-ax)*t),y=(int)(ay+(by-ay)*t);
        if(x<0||x>=WIDTH||y<0||y>=HEIGHT) continue;
        const float z=ca.z+(cb.z-ca.z)*t;
        const int index=y*WIDTH+x;
        if(z<depthBuffer[index]+0.025f) {
            frameBuffer[index]=0x80000000u|((uint32_t)color.r<<16)|((uint32_t)color.g<<8)|color.b;
        }
    }
}
static void drawWorld(const Camera& camera) {
    const Color ground={48,58,67};
    drawTriangle3D({-30,0,-12},{30,0,-12},{30,0,38},camera,ground);
    drawTriangle3D({-30,0,-12},{30,0,38},{-30,0,38},camera,ground);
    const Color grid={78,91,101};
    for(int x=-20;x<=20;++x) drawGridLine({(float)x,0,-10},{(float)x,0,35},camera,grid);
    for(int z=-10;z<=35;++z) drawGridLine({-20,0,(float)z},{20,0,(float)z},camera,grid);
    drawCube(0,1.0f,5,2.0f,camera);
    drawCube(-3,1.0f,9,2.0f,camera);
    drawCube(3,1.0f,11,2.0f,camera);
    drawCube(-5,1.0f,16,2.0f,camera);
    drawCube(5,1.0f,18,2.0f,camera);
    drawCube(0,2.0f,22,4.0f,camera);
}
int main() {
    setvbuf(stdout,NULL,_IONBF,0);
    DEBUGLOG << "PS4 first-person 3D world test starting";
    Scene2D* scene=new Scene2D(WIDTH,HEIGHT,4);
    if(!scene->Init(0xC000000,2)) {
        DEBUGLOG << "VideoOut initialization failed";
        for(;;) sceKernelUsleep(1000000);
    }
    Ps4Input input;
    const bool inputReady=input.initialize();
    if(!inputReady) DEBUGLOG << "Controller unavailable; camera remains at spawn";
    Camera camera={0.0f,1.7f,-6.0f,0.0f,0.0f};
    int frame=0;
    for(;;) {
        if(inputReady && input.poll()) {
            camera.yaw += input.rightX()*0.045f;
            camera.pitch += input.rightY()*0.035f;
            if(camera.pitch>1.15f) camera.pitch=1.15f;
            if(camera.pitch< -1.15f) camera.pitch= -1.15f;
            const float forward=input.leftY()*0.13f;
            const float strafe=input.leftX()*0.13f;
            camera.x += sinf(camera.yaw)*forward + cosf(camera.yaw)*strafe;
            camera.z += cosf(camera.yaw)*forward - sinf(camera.yaw)*strafe;
            if(camera.x>18) camera.x=18; if(camera.x< -18) camera.x= -18;
            if(camera.z>30) camera.z=30; if(camera.z< -9) camera.z= -9;
        }
        frameBuffer=scene->GetActiveFrameBuffer();
        for(int i=0;i<PIXELS;++i) { frameBuffer[i]=SKY; depthBuffer[i]=100000.0f; }
        drawWorld(camera);
        scene->SubmitFlip(frame);
        scene->FrameWait(frame);
        scene->FrameBufferSwap();
        ++frame;
        sceKernelUsleep(16000);
    }
    return 0;
}
