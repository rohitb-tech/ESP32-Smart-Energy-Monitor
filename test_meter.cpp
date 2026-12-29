#include "Monitor/meter.h"
#include <cassert>
#include <cmath>
int main(){
  Meter m;
  uint16_t bus=1250<<3;
  for(unsigned i=0;i<=3600;i++)m.update(i*1000,bus,1000,true);
  assert(m.valid && fabs(m.v-5)<1e-5 && fabs(m.a-.1)<1e-6);
  assert(fabs(m.wh-.5)<1e-6);
  double before=m.wh;
  m.update(3601000,bus,0,false); assert(!m.valid);
  m.update(3602000,bus,1000,true); assert(m.wh==before);
  m.update(3612000,bus,1000,true); assert(m.wh==before);
  m.update(3613000,bus,-1,true); assert(!m.valid);
  m.update(3614000,bus|1,1000,true); assert(!m.valid);
  m.update(3615000,1500<<3,1000,true); assert(!m.valid);
  Meter wrap;
  wrap.update(UINT32_MAX-499,bus,1000,true);
  wrap.update(500,bus,1000,true);
  assert(fabs(wrap.wh-.5/3600)<1e-9);
}
