#include "doctest.h"
#include "touch_recording.h"
TEST_CASE("Recording normalization uses a shared stereo peak and protects silence") {
  int16_t stereo[]={0,4000,-8000,2000};
  REQUIRE(touch::normalizeTake(stereo,4));
  CHECK(stereo[1]==14602);
  CHECK(stereo[2]==-29204);
  CHECK(stereo[3]==7301);
  CHECK_FALSE(touch::normalizeTake(stereo,4));
  int16_t full[]={-32768,32767};
  CHECK(touch::normalizeTake(full,2));
  CHECK(full[0]==-29204);
  int16_t quiet[]={0,-55,90};
  CHECK_FALSE(touch::normalizeTake(quiet,3));
  CHECK(quiet[2]==90);
  int16_t low[]={200};
  CHECK(touch::normalizeTake(low,1));
  CHECK(low[0]<1600);
}
