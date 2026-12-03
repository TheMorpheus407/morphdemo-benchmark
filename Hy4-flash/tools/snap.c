#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
int main(int argc,char **argv){
  Display *d=XOpenDisplay(":94");
  if(!d){printf("no display\n");return 1;}
  Window r=RootWindow(d,0);
  XImage *im=XGetImage(d,r,0,0,1920,1080,AllPlanes,ZPixmap);
  if(!im){printf("no image\n");return 2;}
  FILE *f=fopen(argv[1],"wb");
  fprintf(f,"P6\n1920 1080\n255\n");
  for(int y=0;y<1080;y++)for(int x=0;x<1920;x++){
    unsigned long p=XGetPixel(im,x,y);
    fputc(p>>16,f);fputc((p>>8)&255,f);fputc(p&255,f);
  }
  fclose(f); XDestroyImage(im); XCloseDisplay(d); return 0;
}
