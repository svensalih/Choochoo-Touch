# AMBR · Drift med chops i Preview 19a

**Välj chop direkt i Phrase.** Drift och Follow fungerar även när du växlar 108 → 128 → 108. Med standardtabellen använder appen automatiskt Slice FX för nummer 109–128. SLI 0 på en lägre chop är ett giltigt val. Låt det stå kvar.

Ange not och instrument på varje anslag. Ett giltigt Slice-kommando per rad stöds. Undvik andra rad-FX, aktiva Tables, stretch och loopade instrument. Om du ser **Phrase bypassed**, kontrollera alla rader som kan spelas i frasen. Vid Cycle gäller det den del som upprepas.

Välj **Phrase → Menu → Drift** på källspåret. Öppna sedan samma meny på spåret som ska följa och välj **Follow**, källspår och 100 %. Spåren kan spela olika chops. Den gemensamma förskjutningen följer källspåret, medan Age har separat minne.

# AMBR · Drift i Preview 7

Välj spåret i **Phrase → Menu → Drift**. Välj **Behind** för att låta det släpa efter eller **Ahead** för att det ska gå före. Prova gärna med två spår som har ett tydligt gemensamt anslag. Låt det ena spela i vanlig takt. Använd korta one-shots eller chops med instrumentnummer på alla noter. Undvik rad-FX, aktiva Tables, stretch och loopade instrument.

## Låt spåren mötas igen

Välj **Full Cycle → Phrase → Cycle time 4 Bars → Repeat** på ett spår med en upprepad 16-stegsfras. Starta från Stop. Efter två takter skiljer det en halv takt. Efter fyra takter ligger spåren i fas igen. Vid 80 BPM tar fyra takter 12 sekunder. Repeat låter spåret fortsätta åt samma håll. Prova **32 Bars** för en långsammare rörelse.

| Välj | Spåret flyttar sig |
|---|---|
| 1 Bar | 16 steg |
| Phrase | Lika långt som frasen där du startar |
| Chain | Hela kedjan fram till första tomma raden, inklusive upprepningar |

Använd Chain när olika fraser bildar din återkommande loop. Längden visas i steg. Cycle time räknar låtens takter. En lång kedja behöver längre tid för jämn uppspelning. Den kortaste tillgängliga tiden anpassas automatiskt. Om arrangemanget fortsätter till ny musik kan spåren nå samma fas men spela olika saker.

## Ställ in hastighet och slutvärde var för sig

Välj **Behind → Rate**. Dra i **Rate** till **10 ms**, välj **Every 4 Bars** och **Limit 100 ms**. Tryck på **Bounce**. Med de värdena blir rörelsen så här.

| Efter | Spåret ligger |
|---|---|
| 4 takter | 10 ms efter |
| 8 takter | 20 ms efter |
| 40 takter | 100 ms efter och vänder |
| 80 takter | I takt igen och börjar om |

Öka Rate till 20 ms för att nå samma mål dubbelt så snabbt. Ändra bara Limit om du vill flytta vändpunkten. Övre enhetsraden styr Rate och den nedre styr Limit. Du kan kombinera ms med Beats och välja Phrase eller Chain som gräns. För en takt väljer du Beats och drar till 1 Bar.

**Hold** stannar vid målet. **Return** går tillbaka en gång och stannar i takt. **Bounce** pendlar mellan start och mål. **No end** fortsätter utan gräns i Rate. I Full Cycle heter motsvarande val **Repeat**.

Ändringar hörs under uppspelningen. **Apply** behåller inställningen och **Cancel** tar tillbaka tidigare inställningar. **Stop → Play** börjar från noll. **Classic** ger samma rörelse som tidigare versioner. För att flera spår ska följa samma rörelse väljer du **Follow** på de övriga spåren och ställer dem på 100 %.

Använd **Save As** och välj ett nytt namn. Projekt som använder Rate eller Full Cycle kräver Preview 7 eller senare.

# AMBR · Drift Link i Preview 6

Har du redan Drift på kicken på T1 kan du koppla basen på T2 direkt.

1. Öppna **Phrase** på T2.
2. Välj **Menu → Drift → Follow** och tryck **T1**.
3. Lyssna direkt. **Follow amount** börjar på 100 %. Dra i procentvärdet eller tryck på ett snabbvärde.
4. Tryck **Apply** och spara projektet under nytt namn.

Kicken och basen kan använda olika instrument, noter, fraser och kedjor. Länken påverkar bara tidsförskjutningen. Extra basnoter mellan två kickar följer kurvan även när T1 saknar en not på det steget. Tysta gärna T1 om du vill höra basen ensam. Stoppad källa eller avstängd Drift ger ingen fortsatt rörelse.

| Follow amount | När källan ligger 100 ms sent |
|---|---|
| 100 % | 100 ms sent |
| 50 % | 50 ms sent |
| 0 % | På ordinarie tid med länken kvar |
| −50 % | 50 ms tidigt |
| −100 % | 100 ms tidigt |

**Source** och **Now** anger klockornas aktuella rörelse i ms. Vid motsatt rörelse kan de för tillfället befinna sig på olika steg. Jämför samma steg på båda spåren. Efter ett stort byte kan det ta en stund att komma ikapp. Stop följt av Play börjar om från noll.

**Own T2** tar fram basens tidigare inställningar. Tryck Apply för att koppla loss. **Cancel** ångrar det pågående valet. **Bypass** ger en jämförelse med vanlig timing. **Apply off** tar bort länken och stänger av spårets egen Drift. För en vilande länk, använd 0 %.

**Fler följare.** Välj T1 även på T3 eller T4. Varje följare har en egen procentsats. Self och streck markerar otillgängliga val. Om källan redan styr andra spår behöver de kopplas loss innan den själv kan bli följare.

Börja med korta, tydliga ljud, samma Microtiming och Swing samt instrumentnummer på alla noter. Undvik radkommandon, aktiva Tables, stretch och loopade instrument. Använd Save As för att behålla den gamla versionen av låten.

# AMBR · Riktad Drift i Preview 5

Lägg en stadig kick på T1 och virvel på beat 2 och 4 på T2. Välj **T2 → Phrase → Menu → Drift**. Använd korta one-shots eller chops med instrumentnummer på varje not. Undvik rad-FX och Tables på det spåret.

Prova **Behind → Beats → 1/2 Beat → 2 Bars → Hold**. Tryck Play. Virveln kommer allt senare. Vid 80 BPM når den +375 ms och ligger kvar där. Byt till Ahead för att höra den gå före. **Now** visar spårets aktuella förskjutning i millisekunder. Ett minustecken betyder tidigare.

| Riktning | Rörelse |
|---|---|
| Free | Mjuk, reproducerbar slumpvandring. Return to grid drar nästa mål mot noll. |
| Ahead | Spåret går gradvis före. |
| Behind | Spåret släpar gradvis efter. |
| Pendulum | Från noll till sent, genom noll till tidigt och tillbaka igen. |

I Ahead och Behind väljer du vad som händer vid gränsen.

| Val | Efter första rörelsen |
|---|---|
| Hold | Stannar på valt avstånd och spelar i låtens tempo. |
| Return | Går tillbaka till noll en gång och stannar där. |
| Bounce | Rör sig mellan noll och valt avstånd om och om igen. |
| Continue | Lägger till samma avstånd för varje period. Fasförskjutningen fortsätter över fraser och kedjor. |

**Amount** anger avståndet. Dra i värdet under ms eller Beats. Noll stänger av. Ms ger 0–500 med finare kontroll nära noll. Beats ger 1/32, 1/16, 1/8, 1/4, 1/2, 1, 2 eller 4 beats och följer BPM. Vid byte avrundas till närmaste tillgängliga värde. Växla tillbaka före redigering för att återfå det gamla värdet i panelen.

**Travel time** mäts i spårets egna beats eller bars för en enkel resa från noll till valt avstånd. Ett spår som går före når målet tidigare i låtens tid. Vid stort avstånd höjs den kortaste möjliga tiden automatiskt. Ett beat är fyra steg vid normal hastighet. En bar är fyra beats.

Lyssna direkt medan du drar. **Apply** behåller inställningarna och **Cancel** tar tillbaka dem. **Bypass** går tillbaka mot pulsen. Efter en lång Continue kan du använda Stop och Play för att börja om direkt. Spara låten separat för att behålla ändringarna. Projekt med de nya valen behöver Preview 5.

## Mätning av två spår

I ett separat värdprov på `916563e7` mättes anslagen i den renderade stereomixen vid 48 kHz och 80 BPM. T1 spelade på beat 1 och 3, T2 på beat 2 och 4. Samma Phrase återanvändes i varje spårs kedja. T2 använde en halv beat, 2 Bars och Hold. T1 avvek med 0 ms i båda körningarna.

| Slag på T2 | Ahead i ms | Behind i ms |
|---|---:|---:|
| 1 | −46,875 | +46,875 |
| 2 | −140,625 | +140,625 |
| 3 | −234,375 | +234,375 |
| 4 | −328,125 | +328,125 |
| 5–8 | −375 | +375 |

# AMBR · Drift i Preview 4

## Ett spår, en rörelse

Välj **Phrase → Menu → Drift** på spåret där du har korta samplingar. Lyssna på en stadig kick på T1 och en hi-hat på vartannat steg på T2. Ändra bara T2. Använd inga radkommandon, Tables eller tidssträckning i det första provet.

Med Amount 12 ms, Speed 2 Beats och Return 35 % får spåret ett nytt mål vartannat slag. På två slag hinner fyra hi-hats spelas. Varje anslag använder kurvans läge just när det ska spelas. Anslagen kan ligga nära varandra i tid på kurvan även när nästa mål är långt bort. Lyssna över flera takter.

| T2 från Play vid 80 BPM | Steg 1 | 3 | 5 | 7 | 9 | 11 | 13 | 15 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Första takten, ms | 0 | +0,23 | +0,75 | +1,27 | +1,52 | +1,60 | +1,81 | +2,02 |
| Andra takten, ms | +2,13 | +2,65 | +3,81 | +4,96 | +5,48 | +5,25 | +4,75 | +4,25 |

Mätt på renderade anslag med en kort provsignal vid 48 kHz utan Swing och Microtiming. Plus är senare. Kurvan kan också bli negativ. Alla spår har egna frön. Andra spår och andra inställningar ger andra värden.

- **Cycle** bestämmer vilka rader som upprepas.
- **Microtiming** ger en vald not en fast förskjutning. **Humanize** kan ge varje not en egen variation som upprepas.
- **Drift** följer spåret även när frasen upprepas. Ett tidigare eller senare anslag flyttar aldrig hela projektklockan.
- **Bypass** ger fast puls. Tryck igen för att starta om rörelsen. **Apply off** tar bort Drift på spåret. **Cancel** tar tillbaka sparade inställningar. **Apply** bekräftar dem i projektet. Välj **Save As** för att behålla det äldre projektet.

[Provresultat och telefonlista](../TESTING.md) · [Teknik](../ARCHITECTURE.md) · [Begränsningar](../KNOWN_ISSUES.md)

# Förstudie inför Preview 4

Följande avsnitt beskriver läget före implementationen. Mätningarna i förstudien gjordes med Preview 3 eller med separata prov.

## 1. Vad ska Drift tillföra?

**Rekommendation.** Lyssna först. Om idén fungerar musikaliskt, prova sedan Drift på ett enda spår med korta samplingar. Behåll kicken som fast referens. Flytta hi-hatens anslag ett par millisekunder åt gången. Allt ska gå att stänga av och originalnoterna ska ligga kvar.

Tänk dig att du spelar samma rytm med två händer. Den ena håller pulsen. Den andra hinner lite före under några slag, glider tillbaka och hamnar lite efter. Taktens längd är densamma hela tiden. En lång sampling spelas i sin vanliga hastighet efter anslaget.

### Vilket verktyg passar?

- **Cycle** upprepar en figur, exempelvis fem steg mot sexton. Använd det när du vill ändra var accenterna hamnar i takten.
- **Microtiming** placerar en viss not tidigare eller senare. **Humanize** ger en vald uppsättning variationer som kan behållas i frasen.
- **Drift** låter nästa avvikelse bero på den förra. Två varv av samma fras kan därför kännas olika även med Cycle av. Stop och ny Play från samma start ska ge samma förlopp.
- **Fri hastighet** skulle låta spår glida isär obegränsat. Det är en egen framtida funktion.

### Lyssna på 24 sekunder

Öppna [lyssningsprovet](../tools/ambr_drift/listen.html) lokalt i en webbläsare. Tryck Spela. Det mörka klicket håller pulsen, det ljusa rör sig. Växla mellan Fast och Drift under åtta takter. Lyssna särskilt i takt 4 och 6. Prova sedan ditt eget korta ljud. Grafen visar beräknade tider, och tystnad i början av en fil påverkar det du hör.

Prova Hela ticks vid 12 ms och sedan vid 24 ms. Då hörs hur grov avrundning kan göra effekten först ohörbar och sedan plötsligt kraftig. Hela ticks är en jämförelse endast i provet.

**Beslutspunkt.** Om rörelsen tillför något vid 6–12 ms och du vill behålla den i en egen loop är nästa steg motiverat. Om det främst låter som dubbelslag, sänk Amount. Om den fasta versionen fungerar lika bra, prioritera Audio Aging eller befintliga musikverktyg.

## 2. Hur fin timing behövs?

AMBR har 24 ticks per fjärdedel. Nya projekt har normalt sex ticks per steg. En tick tar 2 500 delat med BPM millisekunder. Vid 80 BPM motsvarar ett steg 187,5 ms och en tick 31,25 ms. En ljudram vid 48 kHz är cirka 0,021 ms.

### Mätning i Preview 3

Vi renderade korta toner genom chipnomadRender på dator, på det andra steget i Cycle 5 med Continue över två 16-stegsfraser. Anslagen på låtsteg 2, 7, 12 och 17 jämfördes vid −1, 0 och +1 tick. Ljudblocken var 257 ramar. Tabellen visar största absolutfel i uppmätt skillnad mot en teoretisk tick.

| BPM | En tick | Fel vid 44,1 kHz | Fel vid 48 kHz |
| --- | --- | --- | --- |
| 80 | 31,250 ms | 0,875 ramar | 0 ramar |
| 120 | 20,833 ms | 0,750 ramar | 0 ramar |
| 160 | 15,625 ms | 0,938 ramar | 0 ramar |

**Separat prov av SampleVoice.** Vi delade renderingen precis vid det planerade anslaget och startade rösten där. Tolv korta toner från −12 till +12 ms fick samma relativa placering ned till en ljudram. Detekteringströskeln passerades fyra ramar efter respektive start. Ljuddata var identiska vid blockstorlek 64, 128, 257, 512 och 1 024 inom respektive samplingsfrekvens.

Provet använde kända starttider och en fristående samplerröst. Det visar att rösten klarar fin placering. För att spela en för tidig not i appen måste sequencern dessutom kunna bestämma vilken not som ska spelas innan den når raden.

### Varför hela ticks faller bort

Med lyssningsprovets frö vid 80 BPM och Amount 12 ms blev alla 32 avvikelser noll efter avrundning. Vid 24 ms blev sju av dem ett helt tick åt något håll. Det kan överskrida användarens gräns. Rekommendationen är att behålla tickklockan och placera anslagen med upplösning i ljudramar.

## 3. Hur ska det kännas och styras?

**Föreslagen väg i appen.** Öppna Drift från menyn för aktuellt spår i Phrase. Visa spårnumret och låt användaren växla mellan fast och rörlig rytm under uppspelning. Inga nya permanenta knappar. I första försöket styrs bara tidpunkten för samplingens start.

- **Amount** är största önskade avvikelse i ms. Börja med 0 ms i gamla och nya projekt. Prova 6–12 ms för en försiktig effekt. 24 ms är ett ytterläge i lyssningsprovet.
- **Speed** anger hur ofta rörelsen får ett nytt mål. Prova ett nytt mål vartannat slag. Fler Beats ger en långsammare rörelse.
- **Return** anger hur mycket föregående avvikelse dras mot noll före nästa slumpsteg. Vid 100 % försvinner den gamla avvikelsen ur nästa beräkning. Ny variation tillkommer fortfarande. Använd Amount 0 för helt fast puls.

### Algoritm i lyssningsprovet

Börja på noll. Vid varje nytt mål multipliceras förra målet med 1 − Return/100. Lägg till ett reproducerbart slumptal mellan −0,65 och +0,65. Spegla överskott vid gränserna −1 och +1. Mellan två mål används kurvan 3t² − 2t³, där t går från 0 till 1. Multiplicera med Amount för att få millisekunder. Återgång är en tendens och ger ingen garanti att varje enskilt slag kommer närmare noll.

I ett prov över 4 096 slag med 12 ms, 2 Beats och 35 % Return var ändringen mellan intilliggande slag 2,458 ms RMS. Samma avvikelser i blandad ordning gav 7,967 ms RMS. Detta mäter jämnhet. Den blandade serien är en kontroll och simulerar inte AMBR:s Humanize.

### Förebilder och avgränsning

[SuperCollider Pbrown](https://doc.sccode.org/Classes/Pbrown.html) beskriver begränsad slumpvandring. [Squarp Hapax](https://squarp.net/hapax/manual/) beskriver långsam fasförskjutning genom spårhastighet. [Mutable Instruments Marbles](https://pichenettes.github.io/mutable-instruments-documentation/modules/marbles/manual/) kombinerar klockvariation och minne. Dess [källkod](https://github.com/pichenettes/eurorack/blob/master/marbles/random/random_sequence.h#L166-L193) visar återanvändning av tidigare värden. AMBR:s förslag kombinerar kända principer. Det musikaliska värdet behöver bedömas med egna samplingar.

## 4. Säker väg till en Androidprototyp

### Kod som granskats i 1f167814

- [Projektklocka](../tracker/src/project_utils.h) och [groove](../chipnomad_lib/project.cpp) anger tempo och tickantal. [Batch](../tracker/src/touch_batch.h) styr befintlig Humanize. [Phrase](../chipnomad_lib/project.h) väljer källrad med sourceStep.
- [Playback](../chipnomad_lib/playback.cpp) kombinerar timing och swing i grooveOffset med gränser på ±5 ticks. timedNote begränsar när rader får flyttas. Tidiga och sena anslag hanteras separat. En sen not har företräde vid kollision.
- [Ljudmotorn](../chipnomad_lib/chipnomad_lib.cpp) uppdaterar röster, effekter och monitorer vid flera olika tillfällen. chipnomadRender delar redan ljudblock vid tickgränser. renderStereoVoiceTracks hoppar över inaktiva röster. En framtida kö måste väcka även en tyst röst vid rätt ljudram.

### Föreslagen första integration

1. **Behåll originalet.** Spara aktivering, Amount, Speed, Return och ett stabilt frö per spår separat från frasen. En delad Phrase kan då vara rak på T1 och röra sig på T2. Avstängt läge ska ge exakt samma ljud och filformat som tidigare.
2. **Låt spårets klocka gå.** Håll två mål och en position per spår. Gå framåt med musikens puls även under pauser och mute. Ändra aldrig förloppet vid provlyssning, omritning eller byte av Chain. Starta reproducerbart vid ny transportstart. Låt Cycle välja noter oberoende av Drift.
3. **Flytta ett anslag en gång.** Beräkna grundtiden efter Swing och Microtiming. Förbered enkla anslag högst en tick i förväg med ljudtrådens aktuella projektkopia. Reservera ett unikt händelsenummer. Läs aldrig raden med bieffekter två gånger. Dela bara berörd röst vid målet. Ingen extra väntan på övriga spår.
4. **Skydda rytmen.** Begränsa rörelsen till en tick minus en ljudram och 45 % av minsta kända avstånd till angränsande anslag. Ingen tidigare start före Play. Vid osäkerhet behåll ordinarie tid. Börja med korta, enkla samplingar och normal hastighet. Undanta hopp, villkor, retrigger, Tables, komplicerade FX, externa MIDI-noter och oklara notslut tills de testats.
5. **Verifiera innan utgåva.** Testa täta toner, tysta steg, stopp, tempobyte, liveändringar och samplebyte utan dubbelanslag. Jämför [WAV](../chipnomad_lib/export/export_wav.cpp), stems och realtid från samma start. [MIDI-export](../chipnomad_lib/export/export_midi.cpp) använder egna radtider. Mät avbrott, minne och CPU med åtta spår på telefon. Ingen ny allokering eller låsning får införas på ljudtråden.

## 5. Vad är verifierat?

### Genomfört på dator

- Två riktade C++-prov med 15 030 kontroller godkändes mot Preview 3. De 1 499 ordinarie testerna ingick inte i denna körning. Ingen appkod ändrades.
- Tidsmodellens kontroll omfattade 393 216 beräknade värden med åtta frön, fyra hastigheter och tre nivåer av Return. För samma start var värdena reproducerbara och inom gränserna.
- I ett separat räkneprov med 576 par motriktade förskjutningar bevarades ordningen. Taket begränsade 178 par. Urvalet var avsiktligt svårt och säger inget om hur ofta detta sker i musik.
- Webbsidan provades med automatiserad Chromium vid 320, 360 och 412 pixlars bredd. Vi provade reglage, lägesbyte, återställning och val av egen WAV. Vid offline-rendering av det ljusa klicket i 48 kHz hittades 32 av 32 anslag i varje läge. Största relativa avvikelse från planerad start var under en ljudram.

### Kvar att pröva

Lyssningsprovet använder Web Audio och en kort, förberäknad kurva. Vid ändring räknas kommande slag om. I appen bör ändringen utgå mjukt från aktuell position. Ett kort och stabilt intervall mellan anslag i en ljudfil bevisar varken låg Androidlatens eller naturlig musikalisk känsla. En webbläsare som läggs i bakgrunden kan avbryta provet.

C++-provet har inget transportintegrerat Drift-läge. Kö, förhandsberäkning, livespelning, projektsparning och export med Drift återstår. Ljudet har inte bedömts på fysisk telefon eller i ett musikaliskt lyssningstest. Ingen ny APK ingår.

### Upprepa mätningarna

Kör från projektroten på Linux med Node.js och en fungerande värdtestmiljö enligt [BUILD.md](../BUILD.md). Kommandona använder [tidsmodellen](../tools/ambr_drift/model.test.cjs) och [samplerprovet](../tools/ambr_drift/probe.cpp). Endast värdtesternas objekt behövs för att länka provet.

```sh
node tools/ambr_drift/model.test.cjs
make -C tracker -f ../tools/ambr_drift/probe.mk -j4 drift-probe
```
