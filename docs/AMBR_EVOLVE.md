# Evolve i AMBR 0.3.0 Preview 14

**Activity** låter vissa anslag vila. **Velocity** ändrar anslagsstyrkan. **Timing** låter enskilda noter gradvis gå före eller släpa efter. Använd dem var för sig eller tillsammans. Duration och Recovery är gemensamma. Frasens noter, Volume och Microtiming behåller sina sparade värden. Drift flyttar spårets puls. Evolve låter dig röra enstaka slag i förhållande till den pulsen.

## Hör Activity på telefonen

1. Använd en loop på 16 steg med ett kort engångsljud på 01, 03, 05, 07, 09, 11, 13 och 15. Ange samma instrument på alla åtta rader och Volume 100. Börja med Cycle, Drift, Swing och Age av.
2. Öppna **Phrase → Menu → Evolve** med alla åtta slag valda. Sätt **Velocity Off**, **Timing Off**, **Activity 75 %**, **Duration 1 Bar** och **Recovery Off**. Panelen ska visa **At peak 2 of 8 play**.
3. Tryck Stop och Play. Efter en takt, tre sekunder vid 80 BPM, hörs bara 01 och 09 på det spåret. Växla Bypass för att höra alla åtta igen. Vid 100 % blir ett slag kvar.
4. Prova **Duration 8 Bars** och **Recovery 8 Bars**. Börja om. Efter 0, 4, 8, 12 och 16 takter är målet 8 → 5 → 2 → 5 → 8 spelande slag. Det ändras under taktens gång. Slagen kommer tillbaka i omvänd ordning.
5. Välj **Cancel** för att ångra eller **Apply** för att behålla. Använd **Save As** och öppna kopian igen. Activity kräver CCT 22 och Preview 14 eller senare. Med Activity av används det äldre format som övriga inställningar kräver.

### Vilka slag vilar först?

Activity räknar bara valda slag som Cycle kan nå. Ange minst två. Slaget med lägst Volume i frasen vilar först. Om du bekräftar nya volymer med Humanize räknas de med. Tillfällig Evolve Velocity, instrumentvolym, mixern och ljudeffekter påverkar inte ordningen. Därför kan ett slag med Volume 60 vila före ett slag med 100 även om slaget med 100 just då låter svagare. Vid lika styrka sparas första slaget och resten sprids över urvalet.

Omarkerade slag spelar vidare. En vilande rad låter föregående ljud klinga ut. Age i Hits får vila om inga andra anslag använder samma ljud på samma spår. Behövs raden för att ge nästa not ärvd volym eller instrument kan den få spela ändå.

### Hur hänger Evolve, Age och Track FX ihop?

Activity avgör om ett nytt anslag ska spelas. Velocity styr anslagsstyrkan och Timing flyttar anslaget i tid. Om Activity låter en chop vila får **Age → Hits** längre tid för återhämtning fram till nästa anslag med samma chop på spåret. Aktivera Recovery i Hits för att höra det. I **Age → Time** fortsätter klockan under vilan.

För att bearbeta ljudet i två led, gå till **Mixer → Track FX** och välj spår. Välj **1 Empty → Saturation** följt av **2 Empty → Bitcrusher** om platserna är lediga. Ljudet från plats 1 går vidare till plats 2. Tryck på respektive plats och växla **Bypass** för att höra skillnaden. Effekterna ändrar inte vilka slag Activity väljer.

## Hör Timing på telefonen

1. Öppna en 16-stegsfras med två korta samplingar eller chops på olika rader. Båda behöver egna instrumentnummer och angiven volym. Välj gärna ett annat spår som håller en stadig puls. Börja med Drift av.
2. Välj **Phrase → Menu → Evolve**. Använd **Velocity Off**, **Timing 30 ms**, **Duration 1 Bar** och **Recovery Off**. Dra direkt på värdet för respektive reglage. Lyssna före Apply.
3. Tryck Stop, sedan Play för att höra från början. Vid 80 BPM tar det tre sekunder att nå målet. Vid nästa varv ligger det första valda slaget 30 ms senare och det andra 30 ms tidigare om det finns plats. Avståndet mellan slagen kan då minska med 60 ms.
4. Växla **Bypass** mitt i uppspelningen. Med Bypass ska du höra frasens vanliga rytm. Dra Timing till 5–10 ms för en försiktigare rörelse. Prova sedan Velocity 50 % samtidigt.
5. Välj **Recovery 1 Bar**. Efter ytterligare en takt har förskjutningen gått tillbaka till noll. Vid nästa förlopp byter de första två slagen riktning. **Recovery Off** håller kvar målet. Övriga valda noter har individuella mål. Omarkerade noter behåller sin placering.
6. **Cancel** tar tillbaka tidigare inställningar. **Apply** bekräftar. Använd **Save As** för en egen kopia. Kontrollera värdena efter återöppning. För Velocity, Timing och Activity till Off och välj **Apply off** för att ta bort Evolve.

Timing är ett högsta önskat värde. Vid tät rytm och högre tempo minskar rörelsen för att ge anslagen plats. Ett tick är cirka 31 ms vid 80 BPM och 21 ms vid 120 BPM. Det är gränsen för den lokala rörelsen. Timing kräver normal spårhastighet och sex tick per steg. Drift Link följer fortfarande spårets Drift. Den lokala variationen hör till frasen.

Projekt före Preview 13 öppnas med Timing avstängt. När Timing används utan Activity sparas projektet i CCT 21, som kräver Preview 13 eller senare.

## Hör Velocity efter en takt

1. Välj en återkommande Phrase med minst två korta anslag på olika rader. Använd gärna samma sampling, instrument och Volume 100 på båda. Lyssna på spåret i Solo om övriga ljud täcker skillnaden.
2. Öppna **Phrase → Menu → Evolve** uppe till höger vid frasnumret. Första gången väljs alla lämpliga noter. Vid nästa besök visas det sparade urvalet.
3. Dra **Velocity** till **75 %**, **Duration** till **1 Bar** och **Recovery** till **Off**. Tryck Stop och Play för att börja vid noll. Lyssna under uppspelning i Evolve. Du kan vänta med Apply.
4. Vid 80 BPM når förloppet 100 % efter tre sekunder. När de valda raderna spelas igen har den första 10 % av sin ursprungliga amplitud och den andra 100 %. De stannar där med Recovery Off. I en längre fras kan du behöva vänta ett helt varv för att höra båda igen.
5. Tryck **Bypass** för att höra de kommande anslagen med ursprunglig styrka och timing. Tiden fortsätter att gå. Tryck igen för att jämföra. **Apply** sparar inställningarna i frasen. Bypass är tillfälligt. **Cancel** tar tillbaka tidigare inställningar.

## Välj vilka noter som får förändras

Dra över radnumren i Phrase. Tryck på rader för att lägga till eller ta bort enskilda steg i markeringen. Tryck **Evolve** bredvid **All**. En ny markering ersätter tidigare urval för frasen när du trycker Apply. Alla andra rader behåller sin styrka. **Shared** betyder att samma fras används flera gånger. Använd **Make unique** i Chain först om du vill ändra inställningarna för en enda förekomst.

## Velocity och Softest

Velocity styr hur stor skillnaden kan bli. **Softest** visar lägsta mål avrundat till hela procent när alla valda noter kan påverkas. Nivåerna avser varje anslags egen amplitud före spår- och mastereffekter. Hur starkt de upplevs beror även på ljudet och mixen.

| Velocity | Svagaste mål | Starkaste mål vid flera anslag |
| --- | --- | --- |
| 0 % | 100 % | 100 % |
| 25 % | 70 % | 100 % |
| 50 % | 35 % | 100 % |
| 75 % | 10 % | 100 % |
| 100 % | 1 % | 100 % |

Dra Velocity och Timing till 0 och tryck **Apply off** för att ta bort Evolve. En ny inställning börjar på Velocity 50 %, Timing Off, Duration 4 Bars och Recovery 4 Bars. Projekt från Preview 12 behåller sina sparade inställningar och använder den nya dynamikkurvan i Preview 12a.

## Hur förändringen rör sig

- **Duration** väljer 1, 2, 4, 8, 16, 32, 64, 128 eller 256 aktiva takter. En takt motsvarar fyra beats. Med en fyrataktersloop och Duration 16 Bars tar det fyra varv att nå målet. Välj 64 Bars för sexton varv.
- **Recovery** väljer samma tider för återgången. **Off** håller kvar slutläget. Nya tider tillämpas på den tid som redan gått, så procenttalet kan ändras direkt. **Progress** visar hur långt förloppet har kommit.

Anslagen rör sig i olika takt mot sina mål. Efter en hel återgång får de nya mål. Den svagaste platsen flyttas till nästa spelbara rad i urvalet. Har du valt exakt två anslag växlar de roller. En ensam vald rad når alltid den lägsta nivån och får ny hastighetskurva. Med **Recovery Off** behåller anslagen sina mål tills du startar om eller ändrar inställningarna.

## När en fras återkommer

Inställningarna hör till frasen. Tiden är separat på varje spår för varje fras. Vid följden 20, 20, 21, 20 fortsätter 20 där den stannade före 21. Tomma rader och Mute räknas medan frasen är aktiv. Cycle upprepar samma urval av källrader. Med Stop följt av Play börjar förloppet om. Spara med **Save As** för att behålla det äldre projektet.

## Om du inte hör någon skillnad

Kontrollera antalet träffar i panelen. Prova korta engångsljud eller chops med egna instrumentnummer och angiven volym över noll. Låt en vald not återkomma flera gånger innan du bedömer effekten. En ensam not på frasens första steg med en återgång lika lång som halva frasen kan alltid träffa precis när förloppet är tillbaka på noll. Öka i så fall Duration eller välj Recovery Off.

Rader med egna FX, aktiva Tables, modulation, loopade eller stretchade samplingar samt ärvda instrument eller volymer lämnas utanför. Även en Table som är aktiv på spåret kan undanta enskilda anslag. Evolve styr nya anslag under sequenceruppspelning. Provlyssning av en enskild cell använder ursprunglig styrka och timing. En redan klingande ton behåller sin styrka tills nästa anslag.
