#include "doctest.h"
#include "touch_batch.h"
TEST_CASE("Batch fill, humanize, timing and EQ respect noncontiguous selection") {
  Phrase ph; phraseClear(&ph);
  touch::Batch b;
  b.range(15,0); b.mask^=1<<4;
  b.op=touch::BatchOp::fill;
  b.apply(ph.rows,120);
  for (int i=0;i<16;++i) CHECK(ph.rows[i].note==(i%4 || i==4 ? 255:48));
  b.op=touch::BatchOp::timing; b.delta=-2; b.apply(ph.rows,120);
  b.op=touch::BatchOp::humanize; b.jitter=2; b.velocity=0; b.apply(ph.rows,120);
  CHECK(ph.rows[8].timing>=-4); CHECK(ph.rows[8].timing<=0);
  CHECK(ph.rows[8].volume==100);
  CHECK(ph.rows[4].timing==0);
  b.op=touch::BatchOp::eq;
  instrumentEQDefaults(&b.eq); b.eq.bands[1].gain=8;
  b.apply(ph.rows,120);
  CHECK(ph.rows[8].noteEQ.gain[1]==8);
  CHECK(ph.rows[4].noteEQ.gain[1]==0);
  b.op=touch::BatchOp::fill; b.fill=5; b.fx={fxSPT,244};
  ph.rows[8].fx[0]={fxPAN,22}; b.apply(ph.rows,120);
  CHECK(ph.rows[8].fx[0].command==fxPAN);
  CHECK(ph.rows[12].fx[0].value==244);
}

#include "touch_stems.h"
TEST_CASE("Batch stem masks reconstruct unaligned mono and stereo clips") {
  for (int channels:{1,2}) {
    int frames=16037;
    std::vector<int16_t> input(frames*channels);
    for (int i=0;i<frames;i++) {
      int v=8000*std::sin(i*.009)+4000*std::sin(i*.13);
      input[i*channels]=v;
      if (channels==2) input[i*channels+1]=v+3000*std::sin(i*.88);
    }
    touch::StemSplit result(input.data(),frames,channels,48000);
    double energy[4]{};
    int worst=0;
    for (size_t i=0;i<input.size();i++) {
      int sum=0;
      for (int b=0;b<4;b++) {
        int value=result.pcm[b][i];
        sum+=value; energy[b]+=double(value)*value;
      }
      worst=std::max(worst,std::abs(input[i]-sum));
    }
    CHECK(worst==0);
    for (auto v:energy) CHECK(v>0);
    CHECK(energy[1]>energy[2]);
  }
}

TEST_CASE("Batch Humanize ideas vary individual steps and reproduce exactly on Apply") {
  Phrase source; phraseClear(&source);
  touch::Batch b;
  b.op=touch::BatchOp::humanize; b.mask=0x15;
  for (int i:{0,1,4}) { source.rows[i].note=48; source.rows[i].volume=100; }
  touch::HumanChoices ideas;
  ideas.open(b);
  CHECK(ideas.current==-1);
  for (int i=0;i<3;i++) ideas.shuffle(b);
  for (int n=0;n<100;n++) {
    for (int choice=0;choice<3;choice++) {
      ideas.choose(b,choice);
      auto preview=ideas.preview(source,120);
      CHECK(preview.rows[0].timing!=preview.rows[4].timing);
      CHECK(preview.rows[1].timing==0);
      CHECK(preview.rows[2].timing==0);
      auto applied=source;
      auto commit=b;
      commit.apply(applied.rows,120);
      for (int i:{0,4}) {
        CHECK(applied.rows[i].timing==preview.rows[i].timing);
        CHECK(applied.rows[i].volume==preview.rows[i].volume);
        CHECK(std::abs(applied.rows[i].timing)<=b.jitter);
      }
    }
    ideas.choose(b,-1);
    CHECK(ideas.preview(source,120).rows[0].volume==100);
    auto seed=b.seed;
    ideas.shuffle(b);
    CHECK(b.seed!=seed);
  }
}

#include "chipnomad_lib.h"
#include "project_utils.h"
TEST_CASE("Batch audition changes only the playback snapshot and restores original") {
  auto* state=chipnomadCreate();
  REQUIRE(state);
  projectInitAY(&state->project);
  auto& phrase=state->project.phrases[0];
  phrase.rows[0].note=48;
  phrase.rows[0].volume=100;
  chipnomadInitChips(state,44100,nullptr);
  auto preview=phrase;
  preview.rows[0].timing=-2;
  preview.rows[0].volume=78;
  REQUIRE(chipnomadAuditionPhrase(state,0,preview));
  float audio[512]{};
  chipnomadRender(state,audio,256);
  CHECK(state->audioProject.phrases[0].rows[0].timing==-2);
  CHECK(state->audioProject.phrases[0].rows[0].volume==78);
  CHECK(phrase.rows[0].timing==0);
  CHECK(phrase.rows[0].volume==100);
  REQUIRE(chipnomadQueueProjectRefresh(state));
  chipnomadRender(state,audio,256);
  CHECK(state->audioProject.phrases[0].rows[0].timing==0);
  CHECK(state->audioProject.phrases[0].rows[0].volume==100);
  chipnomadDestroy(state);
}

TEST_CASE("Batch Shuffle uses original timing, relative dynamics and existing OFF only") {
  Phrase source; phraseClear(&source);
  auto& r=source.rows[0]; r.note=48; r.volume=40; r.fx[0]={fxOFF,10};
  source.rows[1]=r; source.rows[1].fx[0]={fxPAN,123};
  touch::Batch b; b.op=touch::BatchOp::humanize; b.mask=3;
  b.jitter=3; b.velocity=10; b.eager=-100; b.duration=50;
  touch::HumanChoices ideas;
  ideas.open(b); ideas.shuffle(b);
  b.eager=100;
  auto early=ideas.preview(source,120).rows[0].timing;
  CHECK(early>=-3); CHECK(early<=0);
  ideas.shuffle(b);
  auto p=ideas.preview(source,120);
  CHECK(p.rows[0].timing>=0); CHECK(p.rows[0].timing<=3);
  CHECK(p.rows[0].volume>=36); CHECK(p.rows[0].volume<=44);
  CHECK(p.rows[0].fx[0].value>=5); CHECK(p.rows[0].fx[0].value<=15);
  CHECK(p.rows[1].fx[0].value==123);
  ideas.choose(b,1);
  CHECK(ideas.preview(source,120).rows[0].timing==early);
  b.jitter=b.velocity=b.duration=0;
  ideas.shuffle(b);
  auto dry=ideas.preview(source,120);
  CHECK(dry.rows[0].timing==0); CHECK(dry.rows[0].volume==40);
  CHECK(dry.rows[0].fx[0].value==10);
}

TEST_CASE("Humanize opens with three suggestions and adjusts a chosen take without rerolling") {
  touch::Batch b;
  b.op=touch::BatchOp::humanize;
  b.mask=0x1009;
  touch::HumanChoices ideas;
  ideas.suggest(b);
  REQUIRE(ideas.count==3);
  REQUIRE(ideas.current==0);
  CHECK(ideas.options[0].seed!=ideas.options[1].seed);
  ideas.choose(b,1);
  auto seed=b.seed;
  b.velocity=24;
  ideas.adjust(b);
  CHECK(ideas.options[1].velocity==24);
  CHECK(ideas.options[1].seed==seed);
  CHECK(ideas.options[0].velocity==8);
  ideas.choose(b,-1);
  CHECK(ideas.current==-1);
  b.jitter=3;
  ideas.adjust(b);
  CHECK(ideas.current==0);
  CHECK(ideas.options[0].jitter==3);
}

TEST_CASE("Visible swing ticks match the two playback divisions") {
  for (int n=50;n<=75;++n) {
    for (int i=0;i<16;++i) {
      int shift=n<55 ? 0:n<63 ? 1:n<71 ? 2:3;
      CHECK(swingTicks(n,i,6)==(i%2 ? shift:0));
      CHECK(swingTicks(n+100,i,6)==((i/2)%2 ? ((n-50)*24+50)/100:0));
    }
  }
  CHECK(swingTicks(0,1,6)==0);
}

TEST_CASE("Autofill count excludes holes and protected effects") {
  touch::Batch b;
  b.op=touch::BatchOp::fill;
  b.fill=5;
  b.fx={fxSPT,42};
  b.mask=0xfffd;
  b.interval=2;
  Phrase p; phraseClear(&p);
  p.rows[4].fx[0]={fxPAN,22};
  int count=0;
  for (int i=0;i<16;++i) count+=b.fillTarget(i,p.rows[i]);
  CHECK(count==7);
  b.apply(p.rows,120);
  for (int i=0;i<16;++i) if (p.rows[i].fx[0].command==fxSPT) --count;
  CHECK(count==0);
}

TEST_CASE("Humanize uses inclusive ranges and independent stable dimensions") {
  Phrase source; phraseClear(&source);
  auto& r=source.rows[0];
  r.note=48; r.volume=47; r.fx[0]={fxOFF,19}; r.fx[1]={fxOFF,0};
  source.rows[1]=r; source.rows[1].volume=0;
  source.rows[3]=r; source.rows[3].timing=-4;
  touch::Batch b; b.op=touch::BatchOp::humanize; b.mask=11;
  b.jitter=4; b.velocity=b.duration=20;
  for (int eager:{-100,0,100}) {
    unsigned seen=0;
    b.eager=eager;
    for (b.seed=1;b.seed<=256;b.seed++) {
      auto a=source,c=source;
      b.apply(a.rows,120);
      int timing=a.rows[0].timing;
      REQUIRE(std::abs(timing)<=4);
      seen|=1u<<(timing+4);
      CHECK(std::abs(int(a.rows[0].volume)-47)<=9);
      CHECK(std::abs(int(a.rows[0].fx[0].value)-19)<=3);
      CHECK(a.rows[0].fx[1].value==0);
      CHECK(a.rows[1].volume==0);
      CHECK(a.rows[3].timing>=-5);
      CHECK(a.rows[3].timing<=0);
      b.jitter=0; b.apply(c.rows,120); b.jitter=4;
      for (int i:{0,1,3}) {
        CHECK(a.rows[i].volume==c.rows[i].volume);
        CHECK(a.rows[i].fx[0].value==c.rows[i].fx[0].value);
      }
    }
    CHECK(seen==(eager==0 ? 511u:eager<0 ? 31u:496u));
  }
}

TEST_CASE("Rhythm drafts preserve originals across scope changes and single step timing") {
  auto* state=chipnomadCreate();
  auto& p=state->project;
  projectInitAY(&p);
  auto& rows=p.phrases[0].rows;
  rows[0].note=48; rows[1].note=48; rows[1].timing=-2; rows[2].note=48;
  p.grooveSettings.global=60;
  touch::Batch b; b.mask=5; b.delta=5;
  auto draft=[&](){return touch::RhythmPreview(p,0,1,b);};
  CHECK(draft().phrase.rows[0].timing==5);
  CHECK(draft().phrase.rows[1].timing==-2);
  CHECK(draft().phrase.rows[2].timing==5);
  b.single=true; b.mask=1;
  CHECK(draft().phrase.rows[0].timing==3);
  b.delta=-5;
  CHECK(draft().phrase.rows[0].timing==-5);
  b.single=false; b.op=touch::BatchOp::swing; b.division=1; b.amount=67;
  CHECK(draft().phrase.rows[0].swing==167);
  b.scope=1;
  CHECK(draft().phrase.rows[0].swing==0);
  CHECK(draft().groove.track[1]==167);
  b.scope=2;
  CHECK(draft().groove.track[1]==0);
  CHECK(draft().groove.global==167);
  CHECK(touch::RhythmPreview(p,0,1,b,true).groove.global==60);
  CHECK(rows[0].timing==0);
  CHECK(rows[0].swing==0);
  CHECK(p.grooveSettings.global==60);
  chipnomadDestroy(state);
}

TEST_CASE("Rhythm drag coalesces updates and cannot override cancel or a pending full refresh") {
  auto* state=chipnomadCreate();
  auto& p=state->project;
  projectInitAY(&p);
  p.phrases[0].rows[1].note=48;
  chipnomadInitChips(state,44100,nullptr);
  auto ph=p.phrases[0];
  auto g=p.grooveSettings;
  float buffer[1764]{};
  REQUIRE(chipnomadQueuePlaybackStartSong(state,0,0,1));
  CHECK_FALSE(chipnomadQueueRhythmPreview(state,-1,ph,g));
  for (int i=0;i<1000;++i) {
    ph.rows[1].timing=i%11-5; g.global=50+i%26;
    REQUIRE(chipnomadQueueRhythmPreview(state,0,ph,g));
  }
  chipnomadRender(state,buffer,882);
  CHECK(state->audioProject.grooveSettings.global==g.global);
  CHECK(state->audioProject.phrases[0].rows[1].timing==ph.rows[1].timing);
  CHECK(p.grooveSettings.global==0);
  CHECK(p.phrases[0].rows[1].timing==0);
  REQUIRE(chipnomadQueueRhythmPreview(state,0,ph,g));
  REQUIRE(chipnomadQueueProjectRefresh(state));
  CHECK_FALSE(chipnomadQueueRhythmPreview(state,0,ph,g));
  chipnomadRender(state,buffer,882);
  CHECK(state->audioProject.grooveSettings.global==0);
  CHECK(state->audioProject.phrases[0].rows[1].timing==0);
  REQUIRE(chipnomadAuditionPhrase(state,0,ph,&g));
  chipnomadRender(state,buffer,882);
  CHECK(state->audioProject.grooveSettings.global==g.global);
  CHECK(state->audioProject.phrases[0].rows[1].timing==ph.rows[1].timing);
  chipnomadDestroy(state);
}
