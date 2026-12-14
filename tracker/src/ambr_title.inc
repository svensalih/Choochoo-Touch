// The title texture is 256 x 224. Draw each letter in horizontal strips.
static void ambrTitle() {
  auto bar=[](int x,int y,int w,bool cut=false) {
    auto color=cut ? touch::background:touch::amber;
    SDL_SetRenderDrawColor(renderer,color>>16,(color>>8)&255,color&255,255);
    SDL_RenderDrawLine(renderer,x,y+44,x+w-1,y+44);
  };
  for (int y=0;y<36;y++) {
    int a=19*y/35;
    bar(39-a,y,14+2*a);
    if (y>=11 && y<22) bar(46-(y-11)/2,y,1+y-11,true);
    if (y>=30) bar(34-(y-30)/2,y,24+y-30,true);
    bar(75,y,53);
    if (y<16) bar(86+y,y,31-2*y,true);
    if (y>=16) {
      int d=std::min(13,y-16);
      bar(88,y,d+1,true);
      bar(114-d,y,d+1,true);
    }
    int edge=std::min(y%18,17-y%18);
    bar(133,y,43+std::min(6,edge*2));
    if (y%18>=6 && y%18<12) bar(146,y,20,true);
    if (y<24) {
      bar(186,y,43+std::min(6,2*std::min(y,23-y)));
      if (y>=8 && y<16) bar(199,y,20,true);
    } else {
      bar(186,y,13);
      bar(207+y-24,y,16);
    }
  }
}
