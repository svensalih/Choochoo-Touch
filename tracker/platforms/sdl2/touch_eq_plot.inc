// The response is the transfer function of the selected stage. The darker
// spectrum is the stereo mix measured at the output, including other tracks.
static void drawTouchEQ(const touch::Surface& panel) {
  const auto display=touch::displayEQ();
  const int w=panel.width,rate=display.rate>0 ? display.rate:48000;
  const touch::EQGraph plot(panel);
  const int height=plot.bottom-plot.top,width=plot.right-plot.left;
  if (width<20 || height<20) return;
  static touch::MixSpectrum spectrum;
  static unsigned visit;
  if (visit!=touch::eqVisit) {
    std::fill_n(spectrum.levels,spectrum.bins,0.f);
    visit=touch::eqVisit;
  }
  if (display.stereo) spectrum.update(display.stereo,rate);
  SDL_Rect area{plot.left,plot.top,width+1,height+1};
  setColor(0x21190e);
  SDL_RenderFillRect(renderer,&area);
  setColor(0x704819);
  for (int i=0;i<spectrum.bins;++i) {
    const int left=plot.left+width*i/spectrum.bins;
    int barHeight=int(spectrum.levels[i]*height);
    if (!barHeight) continue;
    SDL_Rect bar{left,plot.bottom-barHeight,std::max(1,plot.left+width*(i+1)/spectrum.bins-left-w/600),barHeight};
    SDL_RenderFillRect(renderer,&bar);
  }
  int rowHeight=panel.y(10)-panel.y(9);
  for (int db=-15;db<=15;db+=5) {
    int py=plot.y(db);
    setColor(db ? 0x50381d:touch::line);
    SDL_RenderDrawLine(renderer,plot.left,py,plot.right,py);
    if (db==0 || std::abs(db)==15)
      panelText({0,py-rowHeight/2,plot.left-w/80,rowHeight},db<0 ? "-15":db>0 ? "+15":"0",touch::amber);
  }
  const int hz[]={20,100,1000,5000,20000};
  const char* labels[]={"20","100","1k","5k","20k"};
  for (int i=0;i<5;i++) {
    int px=plot.x(hz[i]);
    setColor(0x50381d);
    SDL_RenderDrawLine(renderer,px,plot.top,px,plot.bottom);
    panelText({px-w/14,panel.y(9),w/7,rowHeight},labels[i],touch::amber);
  }
  // The axis stays fixed from 20 Hz to 20 kHz. Redraw the actual RBJ
  // response only after an edit, rotation, or audio sample rate change.
  static std::vector<SDL_Point> curve;
  static InstrumentEQ previous{};
  static int lastW,lastH,lastRate;
  static bool lastBypass;
  if (w!=lastW || panel.height!=lastH || lastRate!=rate ||
      lastBypass!=display.bypass || !instrumentEQSame(previous,display.eq)) {
    previous=display.eq;
    lastW=w; lastH=panel.height; lastRate=rate; lastBypass=display.bypass;
    curve.clear();
    for (int x=0;x<=width;++x) {
      float f=touch::EQGraph::hz(float(x)/width);
      if (f>rate*.5f) break;
      float db=display.bypass ? 0.f:instrumentEQResponseDb(display.eq,f,rate);
      curve.push_back({plot.left+x,plot.y(db)});
    }
  }
  setColor(display.bypass ? touch::line:touch::bright);
  int thickness=std::max(2,w/230);
  for (int i=0;i<thickness;i++) {
    if (curve.size()>1) SDL_RenderDrawLines(renderer,curve.data(),int(curve.size()));
    if (i+1<thickness) for (auto& point:curve) ++point.y;
  }
  for (auto& point:curve) point.y-=thickness-1;

  // Draw selected handle last, so coincident points are reachable by tab.
  for (int n=1;n<=3;++n) {
    int index=(display.band+n)%3;
    auto& band=display.eq.bands[index];
    int px=plot.x(band.frequency),py=plot.y(instrumentEQGainDb(band.gain));
    // Shelf controls represent gain, which differs from the response at
    // the corner. Link the handle to the composite response at this Hz.
    int half=w/27;
    if (!display.bypass && px>=plot.left && px-plot.left<int(curve.size())) {
      int end=curve[px-plot.left].y;
      setColor(touch::amber);
      for (int y=std::min(py,end);y<std::max(py,end);y+=std::max(3,w/100))
        SDL_RenderDrawLine(renderer,px,y,px,y+std::max(1,w/200));
    }
    SDL_Rect point{px-half,py-half,2*half,2*half};
    bool active=display.band==index;
    setColor(active ? touch::bright:touch::background);
    SDL_RenderFillRect(renderer,&point);
    setColor(touch::amber);
    SDL_RenderDrawRect(renderer,&point);
    panelText(point,index==0 ? "1":index==1 ? "2":"3",active ? touch::background:touch::bright);
    if (active) {
      SDL_Rect border{point.x-3,point.y-3,point.w+6,point.h+6};
      SDL_RenderDrawRect(renderer,&border);
    }
  }
}
