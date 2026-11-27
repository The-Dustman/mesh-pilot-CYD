#pragma once
namespace display_tools {
inline int floorScale(int value,int numerator,int denominator){int n=value*numerator;return n>=0?n/denominator:-((-n+denominator-1)/denominator);}
inline int x(int value){return floorScale(value,3,2);}
inline int y(int value){return floorScale(value,4,3);}
// Native library callbacks already carry physical coordinates. A nested
// scope must preserve that state until the outer primitive has completed.
struct Coordinates {
  bool native=false;
  int x(int value)const{return native?value:display_tools::x(value);}
  int y(int value)const{return native?value:display_tools::y(value);}
};
struct NativeScope {Coordinates& coordinates;bool previous;
  explicit NativeScope(Coordinates& value):coordinates(value),previous(value.native){coordinates.native=true;}
  ~NativeScope(){coordinates.native=previous;}
  NativeScope(const NativeScope&)=delete;NativeScope& operator=(const NativeScope&)=delete;
};
inline bool selfTest(){
  if(x(0)||y(0)||x(320)!=480||y(240)!=320||x(-1)!=-2||y(-1)!=-2)return false;
  Coordinates coordinates;if(coordinates.x(12)!=18||coordinates.y(42)!=56)return false;
  {NativeScope outer(coordinates);if(coordinates.x(18)!=18||coordinates.y(56)!=56)return false;
    {NativeScope inner(coordinates);if(coordinates.x(462)!=462||coordinates.y(94)!=94)return false;}
    if(!coordinates.native)return false;
  }
  if(coordinates.native||coordinates.x(12)!=18||coordinates.y(42)!=56)return false;
  int pixels=0;for(int i=0;i<320;i++){int width=x(i+1)-x(i);if(width<1||width>2)return false;pixels+=width;}if(pixels!=480)return false;
  pixels=0;for(int i=0;i<240;i++){int height=y(i+1)-y(i);if(height<1||height>2)return false;pixels+=height;}
  return pixels==320&&x(308)-x(12)==444&&y(43+128)==228;
}
}
