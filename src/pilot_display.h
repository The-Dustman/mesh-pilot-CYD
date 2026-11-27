#pragma once
#include <TFT_eSPI.h>
#include "display_tools.h"
#ifdef MESH_PILOT_ESP32_035
constexpr int PILOT_BACKLIGHT=27;
constexpr const char* PILOT_BOARD="ESP32-035 / ST7796 / 480x320";
#else
constexpr int PILOT_BACKLIGHT=21;
constexpr const char* PILOT_BOARD="E32R28T / ILI9341 / 320x240";
#endif
// The UI retains its tested logical coordinates. The larger board scales
// primitives, fonts and chat strips, without allocating a full-screen image.
class PilotDisplay:public TFT_eSPI {
#ifdef MESH_PILOT_ESP32_035
  display_tools::Coordinates coordinates;
#endif
public:
  void pushLogicalSprite(TFT_eSprite& source,int x,int y){
#ifdef MESH_PILOT_ESP32_035
    int left=max(0,display_tools::x(x)),right=min(480,display_tools::x(x+source.width()));if(right<=left)return;
    display_tools::NativeScope native(coordinates);
    uint16_t row[480];bool oldSwap=getSwapBytes();setSwapBytes(true);startWrite();
    for(int sy=0;sy<source.height();sy++){
      int top=max(0,display_tools::y(y+sy)),bottom=min(320,display_tools::y(y+sy+1));if(bottom<=top)continue;
      for(int sx=0;sx<source.width();sx++){int a=max(left,display_tools::x(x+sx)),b=min(right,display_tools::x(x+sx+1));if(b<=a)continue;
        uint16_t colour=source.readPixel(sx,sy);for(int px=a;px<b;px++)row[px-left]=colour;}
      for(int py=top;py<bottom;py++)TFT_eSPI::pushImage(left,py,right-left,1,row);
    }
    endWrite();setSwapBytes(oldSwap);
#else
    source.pushSprite(x,y);
#endif
  }
#ifdef MESH_PILOT_ESP32_035
  void fillScreen(uint32_t colour){display_tools::NativeScope native(coordinates);TFT_eSPI::fillScreen(colour);}
  void fillRect(int32_t x,int32_t y,int32_t w,int32_t h,uint32_t colour)override{
    int px=coordinates.x(x),py=coordinates.y(y),pw=coordinates.x(x+w)-px,ph=coordinates.y(y+h)-py;
    display_tools::NativeScope native(coordinates);TFT_eSPI::fillRect(px,py,pw,ph,colour);
  }
  void drawRect(int32_t x,int32_t y,int32_t w,int32_t h,uint32_t colour){
    int px=coordinates.x(x),py=coordinates.y(y),pw=coordinates.x(x+w)-px,ph=coordinates.y(y+h)-py;
    display_tools::NativeScope native(coordinates);TFT_eSPI::drawRect(px,py,pw,ph,colour);
  }
  void fillRoundRect(int32_t x,int32_t y,int32_t w,int32_t h,int32_t r,uint32_t colour){
    int px=coordinates.x(x),py=coordinates.y(y),pw=coordinates.x(x+w)-px,ph=coordinates.y(y+h)-py,pr=coordinates.y(r);
    display_tools::NativeScope native(coordinates);TFT_eSPI::fillRoundRect(px,py,pw,ph,pr,colour);
  }
  void drawFastHLine(int32_t x,int32_t y,int32_t w,uint32_t colour)override{fillRect(x,y,w,1,colour);}
  void drawFastVLine(int32_t x,int32_t y,int32_t h,uint32_t colour)override{fillRect(x,y,1,h,colour);}
  void drawLine(int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t colour){
    int px0=coordinates.x(x0),py0=coordinates.y(y0),px1=coordinates.x(x1),py1=coordinates.y(y1);
    display_tools::NativeScope native(coordinates);TFT_eSPI::drawLine(px0,py0,px1,py1,colour);
  }
  int16_t drawString(const String& value,int32_t x,int32_t y,uint8_t font=0){
    if(!font)font=textfont;int width=TFT_eSPI::textWidth(value,font),height=TFT_eSPI::fontHeight(font);if(width<=0||height<=0)return 0;
    uint8_t datum=textdatum;if(datum%3==1)x-=width/2;else if(datum%3==2)x-=width;if(datum>=6)y-=height;else if(datum>=3)y-=height/2;
    int padding=getTextPadding();if(padding)fillRect(x,y,max(width,padding),height,textbgcolor);
    TFT_eSprite tile(this);tile.setColorDepth(16);int tileWidth=min(width,320),tileHeight=min(height,8);
    if(!tile.createSprite(tileWidth,tileHeight)){display_tools::NativeScope native(coordinates);uint8_t saved=textdatum;setTextDatum(TL_DATUM);TFT_eSPI::drawString(value,display_tools::x(x),display_tools::y(y),font);setTextDatum(saved);return width;}
    tile.setTextSize(textsize);tile.setTextDatum(TL_DATUM);tile.setTextColor(textcolor,textbgcolor);
    for(int top=0;top<height;top+=tileHeight){tile.fillSprite(textbgcolor);tile.drawString(value,0,-top,font);pushLogicalSprite(tile,x,y+top);}
    tile.deleteSprite();return width;
  }
  int16_t drawCentreString(const String& value,int32_t x,int32_t y,uint8_t font){uint8_t saved=textdatum;setTextDatum(TC_DATUM);int16_t width=drawString(value,x,y,font);setTextDatum(saved);return width;}
#endif
};
