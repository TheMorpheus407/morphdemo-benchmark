// The wind remembers
#include "player.h"
#include "grand.h"
#include "brush.c"
#include "garden.c"
#include "gate.c"
#include "flight.c"
#include "signature.c"
static U peaks,reflection,proof;
static void setup(void){
    peaks=pass(mountains);
    reflection=pass(lake);
    proof=pass(printBlock);
    texture(1,W,H,F16,0);
    texture(2,W,H,F16,0);
    brushSetup();
    paintGarden();
    signature();
}
static void frame(float b){
    render(1,peaks,b);
    drawFlock(b);
    render(2,reflection,b);
    drawForeground(b);
    render(0,proof,b);
}
