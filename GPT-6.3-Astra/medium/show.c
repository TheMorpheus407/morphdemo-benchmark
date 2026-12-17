#include "player.h"
#include "medium.h"
static U scene, print;
static void setup(void){
    scene=pass(world); print=pass(finish);
    texture(1,W,H,F16,1);
}
static void frame(float b){
    render(1,scene,b);
    mip(1);
    render(0,print,b);
}
