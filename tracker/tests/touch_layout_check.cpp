#include "touch_panel.h"
#include <cassert>
int main() {
  for (touch::Layout l : {touch::Layout{320,568}, {360,800}, {720,1560}, {800,800}, {960,540}}) {
    assert(l.hit(0,l.top()-1)==-1 && l.hit(0,l.bottom())==-1);
    assert(l.hit(-1,l.top())==-1 && l.hit(l.width,l.top())==-1);
    for (int r=0; r<touch::rows; ++r) {
      assert(l.y(r+1)>l.y(r));
      for (int c=0; c<touch::columns(r); ++c) {
        assert(l.hit(l.x(r,c),l.y(r))==r*5+c);
        assert(l.hit(l.x(r,c+1)-1,l.y(r+1)-1)==r*5+c);
      }
    }
  }
}
