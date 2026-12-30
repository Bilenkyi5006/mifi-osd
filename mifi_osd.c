#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <stdint.h>
#define FB "/dev/fb0"
#define VP "/sys/class/power_supply/bq27520-battery/voltage_now"
#define NP "/proc/net/dev"
static const uint8_t F[][5]={{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0},{8,8,8,8,8},{0,96,96,0,0},{32,16,8,4,2},{62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},{24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},{54,73,73,73,54},{6,73,73,41,30},{0,54,54,0,0}};
static const uint8_t* gl(char c){if(c>=32&&c<=58)return F[c-32];static const uint8_t V[]={31,32,64,32,31},D[]={127,65,65,34,28},U[]={63,64,64,64,63},M[]={127,2,12,2,127},K[]={127,8,20,34,65},B[]={127,73,73,73,54};return c==86?V:c==68?D:c==85?U:c==77?M:c==75?K:c==66?B:F[0];}
static void px(uint8_t*b,int s,int x,int y,uint8_t r,uint8_t g,uint8_t bl){if(x>=0&&x<320&&y>=0&&y<240){int o=y*s+x*3;b[o]=bl&0x3F;b[o+1]=g&0x3F;b[o+2]=r&0x3F;}}
static void rc(uint8_t*b,int s,int x,int y,int w,int h){for(int j=0;j<h;j++)for(int i=0;i<w;i++)px(b,s,x+i,y+j,0,0,0);}
static void tx(uint8_t*b,int s,int x,int y,const char*t){for(;*t;t++,x+=6){const uint8_t*g=gl(*t);for(int c=0;c<5;c++)for(int r=0;r<7;r++)if(g[c]&(1<<r))px(b,s,x+c,y+r,0,63,0);}}
static int rn(unsigned long long*rx,unsigned long long*tx){FILE*f=fopen(NP,"r");if(!f)return 0;char l[256];while(fgets(l,256,f)){char*p=strstr(l,"rmnet_data0:");if(p){unsigned long long d;sscanf(p+12,"%llu %llu %llu %llu %llu %llu %llu %llu %llu",rx,&d,&d,&d,&d,&d,&d,&d,tx);fclose(f);return 1;}}fclose(f);return 0;}
int main(){int fd=open(FB,O_RDWR);if(fd<0){perror("open");return 1;}struct fb_var_screeninfo v;struct fb_fix_screeninfo fi;if(ioctl(fd,FBIOGET_VSCREENINFO,&v)||ioctl(fd,FBIOGET_FSCREENINFO,&fi)){perror("ioctl");return 1;}printf("fb %ux%u bpp=%u stride=%u\n",v.xres,v.yres,v.bits_per_pixel,fi.line_length);uint8_t*fb=mmap(0,fi.line_length*v.yres_virtual,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);if(fb==MAP_FAILED){perror("mmap");return 1;}unsigned long long r1=0,t1=0,r2=0,t2=0;rn(&r1,&t1);while(1){sleep(1);rn(&r2,&t2);long uv=0;FILE*f=fopen(VP,"r");if(f){fscanf(f,"%ld",&uv);fclose(f);}char sd[16],su[16],buf[64];unsigned long long dr=r2>=r1?r2-r1:0,dt=t2>=t1?t2-t1:0;r1=r2;t1=t2;if(dr>=1048576)sprintf(sd,"%.1fM",dr/1048576.0);else sprintf(sd,"%.0fK",dr/1024.0);if(dt>=1048576)sprintf(su,"%.1fM",dt/1048576.0);else sprintf(su,"%.0fK",dt/1024.0);snprintf(buf,64,"B:%.2fV D:%s U:%s",uv/1e6,sd,su);rc(fb,fi.line_length,0,0,320,11);tx(fb,fi.line_length,4,2,buf);v.yoffset=0;v.activate=FB_ACTIVATE_NOW|FB_ACTIVATE_FORCE;if(ioctl(fd,FBIOPAN_DISPLAY,&v)<0)perror("pan");}}
