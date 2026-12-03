#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv){
  Display *d=XOpenDisplay(":94"); if(!d)return 1;
  Window w=argc>2?(Window)strtoul(argv[2],0,0):RootWindow(d,0);
  XWindowAttributes a; XGetWindowAttributes(d,w,&a);
  int W=a.width,H=a.height;
  XImage *im=XGetImage(d,w,0,0,W,H,AllPlanes,ZPixmap);
  if(!im)return 2;
  FILE *f=fopen(argv[1],"wb"); fprintf(f,"P6\n%d %d\n255\n",W,H);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
    unsigned long p=XGetPixel(im,x,y); fputc(p>>16,f);fputc((p>>8)&255,f);fputc(p&255,f);}
  fclose(f);XDestroyImage(im);XCloseDisplay(d);return 0;
}
