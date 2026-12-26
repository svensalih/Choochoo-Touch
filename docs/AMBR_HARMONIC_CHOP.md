# Harmonic Chop i AMBR

**Förstudie inför Preview 31f · High · Bas [Preview 31e](https://github.com/svensalih/Choochoo-Touch/tree/e1452d0f)**

[Hämta lyssningsprov och PDF från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31f-study-zip/AMBR-Preview-31f-Forstudie.zip) · [Mätvärden](../tools/ambr_harmonic_study/results.txt) · [Så fungerar Beat och Smart Beat i appen](AMBR_EVOLVE.md#beat-chop)

**Rekommendation.** Prova först om förslagen sparar tid på egna samplingar. Om nyttan håller, bygg ett val för harmoniska snitt i den befintliga vågformen. Vänta med automatisk tonartsändring och automatiskt urval i Evolve. App, ljudmotor, projektformat, versionsnummer och APK är kvar på 31e.

## Vad skulle det ge i praktiken?

Tänk dig att ett piano byter ackord 180 ms efter ett trumslag. Beat skär på slaget. Smart Beat söker ett närliggande anslag inom högst 40 ms. Båda kan lämna början på det nya ackordet en bit in i en chop. Ett harmoniskt snitt kan i stället hamna där pianot byter klang. Det gör det lättare att spela just den klangen från en not i Phrase. För trummor och rak rytm är de befintliga verktygen en bra utgångspunkt.

| Det du vill hitta | Förstahandsval |
| --- | --- |
| En eller två takter per del | Beat med 1 Bar eller 2 Bars |
| Slag som ligger lite vid sidan om pulsen | Smart Beat |
| Separata attacker utan regelbunden puls | Threshold |
| Längre, uthållna klanger med svaga anslag | Prova Försiktig och jämför med Fler snitt |
| Precis den frasering du hör i en tät mix | Lazy eller Manual |

**Fyra skilda frågor.** Ett snitt anger när klangen ändras. Ett ackord beskriver toner som hörs tillsammans i en del. En tonart beskriver hur tonerna förhåller sig över ett längre stycke. Root Note anger en bestämd ton med oktav för ett instrument. Ett enstaka D-mollackord kan passa i flera tonarter. Därför bör ett snitt varken ändra Sample Key, projektets tonart eller Root Note. Ett ackordbyte räcker heller inte för att avgöra att musiken bytt tonart.

## Prova utan att installera något

1. Packa upp ZIP och öppna HTML-filen i en webbläsare med JavaScript och stöd för lokala webbarbetare. En filförhandsvisning kan sakna stödet. Välj en egen PCM-WAV, 16 eller 24 bitar, mono eller stereo, 8–192 kHz. Lyssning vid höga samplingsfrekvenser beror på webbläsaren.
2. Börja med ett utsnitt på 8–16 sekunder som har en tydlig ackordväxling. Vill du byta avsnitt, ange start och längd i sekunder och tryck på Analysera. Tiderna över vågformen räknas från filens början.
3. I **Försiktig**, tryck i en del för att höra den. Prova **Upprepa delen**. Jämför samma avsnitt i **Fler snitt**. Båda får ge noll snitt. Ett streck vid Klangförslag betyder att provet avstår. Frågetecken markerar en enkel dur- eller mollgissning.
4. I **Beat**, ange källtempo och första slaget i ms från utsnittets början. 120 BPM är ett manuellt startvärde. Återgå till Försiktig och slå på **Följ slag**. Det flyttar förslag som ligger inom 50 ms från vald indelning. Testa om anslaget blir bättre eller om den avsiktliga förskjutningen försvinner.
5. Jämför med **Sample → Chop → Smart Beat** i 31e på samma ljud. Provsidan visar Beat och de två harmoniska varianterna. Smart Beat finns i appen. Provsidan spelar dina lokala utsnitt och skriver aldrig till WAV, projekt eller AMBR. Den saknar Apply, dragning av markörer, export och automatisk BPM-detektion.

## Vad som redan finns i 31e

- [Sample info](../tracker/src/touch_sample_music.h) ger ett källtempo, ett första slag och högst en sparad dur- eller molltonart per instrument. Identiteten bygger bland annat på format, trim och PCM-stickprov. Den påverkas inte av ändrade snitt.
- [Indata](../tracker/src/touch_key_input.h) tar högst 40 fönster på 200 ms. [Tonartsanalysen](../tracker/src/touch_key_detect.h) väger samman tonklasser och kan flagga olika resultat i tidig och sen del. Den avstår bland annat vid för få olika toner eller för liten variation. Den kan inte tala om var ett specifikt byte sker. En 16-sekunders loop behöver här 396 överlappande fönster. Återanvänd spektrumberäkningen men behåll separat tidslinje.
- [BeatChop](../tracker/src/touch_beat_chop.h) använder absoluta ljudramar. [ChopEditor](../tracker/src/touch_chop.inc) har redan utkast, provlyssning, Apply, Cancel och Undo. [Vågformen](../tracker/src/touch_direct.inc) kan zooma och flytta snitt. Det behövs ingen ny typ av inspelning, kopia per ljuddel eller egen rad i Phrase.
- [Slice-valet](../tracker/src/touch_note.h) kan nå 128 delar med ledig Slice FX när notområdet inte räcker. [Pitch](../chipnomad_lib/phrase_pitch.h) håller isär notval och transponering. [Evolve Sample Start](../chipnomad_lib/evolve_cut.h) väljer i dag en del inom ett sammanhängande intervall. En grupp som består av del 2, 6 och 9 kräver uttryckliga index. Ett intervall från 2 till 9 skulle också ta med fel delar.

## Försök och resultat

[Fristående beräkning](../tools/ambr_harmonic_study/analysis.js) med FFT, WAV-läsare och tonklassprofil från [förstudien om Sample Key](AMBR_MUSICAL_KEY.md). Inget externt ljud eller ny körbibliotekslicens behövs. Mätningarna använder enbart syntetiska testsignaler. Inga användarfiler har analyserats.

**Hur ett förslag uppstår.** Var 40:e ms analyseras ett 200 ms långt fönster. Kanalerna kombineras som spektral effekt för att klara motfas. Fönster med för svag eller oklar tonhöjd väljs bort. Analysen jämför de tolv tonklasserna i fyra fönster på vardera sidan av en möjlig gräns. Minst tre giltiga fönster per sida krävs. Skillnaden är halva summan av profilernas absoluta avvikelser, minskad med variationen inom vardera sidan. Tröskel 0,28. Närliggande toppar grupperas. Förslag närmare varandra än 320 ms konkurrerar om samma plats.

**Fler snitt** använder skillnaden direkt. **Försiktig** kräver även två olika tydliga treklangsmallar. Minst 76 procent av profilvikten ska passa mallen, svagaste tonen minst 10,5 procent och avståndet till näst bästa mall minst 9 procentenheter. Detta är preliminära trösklar. Visat klangförslag beräknas separat över den färdiga delen. En kort del, varierad mix eller komplex klang kan få ett snitt utan ett namn.

### Separat kontrastprov

[120 nya syntetiska stereoblandningar](../tools/ambr_harmonic_study/contrast.cjs) med varierade faser, lägen, anslagsfördröjningar, stämning, deltoner, nivåer och brus. I hälften byttes treklangen. I resten varierades färg och läge medan ackordet låg kvar. Samma inställningar användes hela vägen. En referens och ett föreslaget snitt får matcha högst en gång. Gränser vid filens ändar räknas bort.

| Metod | Träffar inom 50 ms av 60 | Extra förslag | Missade | Träffar inom 20 ms |
| --- | ---: | ---: | ---: | ---: |
| Försiktig | 51 | 2 | 9 | 25 |
| Fler snitt | 58 | 0 | 2 | 30 |
| Försiktig med Följ slag | 50 | 3 | 10 | 25 |

Över 50 ms räknas en förskjutning som både ett missat byte och ett extra snitt. Försiktig gjorde inga snitt i de 60 statiska fallen. Vid namngivning utifrån de **kända** regionerna blev 230 av 240 rätt och 10 obesvarade. De består av avsiktligt konstruerade dur- och molltreklanger. Testets referensetiketter korrigerades från G2 till C-baserad numrering utan att ändra ljud eller detektor. Resultatet visar varken säkerhet för en verklig mix eller träffsäkerhet för automatiskt placerade regioner.

### Där metoden går fel

- I [separata stresstester](../tools/ambr_harmonic_study/probe.cjs) skapade en stark meloditon eller bas över ett kvarliggande ackord 48 falska snitt på 48 exempel i Fler snitt och noll i Försiktig. I gengäld missade Försiktig alla 24 byten med en tillagd fjärde ton. Fler snitt hittade dem alla. Därför behövs en lättillgänglig jämförelse.
- Vid en övertoning på 300 ms låg 15 av 24 snitt inom 50 ms från mitten. Den musikaliskt bästa gränsen kan ligga på annan plats. Ett mellanparti på 120 ms gav ingen av två rätta gränser. Vid 240 ms hittades en. Vid 360, 480 och 600 ms hittades båda i det enskilda försöket. Snabba förlopp är en begränsning.
- I kontrollerna med ett byte 40 ms före eller efter slaget bevarade fri analys båda lägena. Följ slag flyttade dem till pulsen. Därför är alternativet avstängt från början. Vid ett byte 180 ms efter slaget hamnade den fria analysen på 1,18 s och 31e:s Beat och Smart Beat på 1,00 s. [C++-provet](../tools/ambr_harmonic_study/native.cpp) använder 31e:s egna metoder och motsvarande testklanger. Signalerna har olika nivå och avrundning i JS och C++. Det är en jämförelse av funktion, ingen rangordning på en musiksamling.
- [Grupperingsförsöket](../tools/ambr_harmonic_study/grouping.cjs) gav samma namn vid ändrat tonläge i 24 av 24 fall. Med en svag extra liten septima blev namnet också oförändrat i 24 av 24 fall. En stark septima gav ingen likadan etikett. Likadant namn garanterar varken samma innehåll eller att delarna fungerar med basen.

### Resurser och säkerhet

Nativeprovet kördes på Linux x86-64 med GCC 14.2 och -O2. Det mätte kopiering av ett fönster, AMBR:s befintliga spektrumberäkning och tonklassprofil, 396 gånger per 16 sekunder stereo. Tre körningar per frekvens. Vid 48 kHz var medianen 394 ms. Vid 192 kHz var den 980 ms. Buffertarna för ett PCM-fönster och de sex synliga FFT-arrayerna var tillsammans 371 712 byte respektive 1 486 848 byte. Detta är delkostnader. Bland annat FFT-bibliotekets interna minne, filinläsning, slutsatser och användargränssnitt tillkommer. Varken Android, faktisk ljudlatens eller maximal minnesåtgång har mätts.

Provsidan bearbetar vald del i en lokal webbarbetare. Den behåller högst 16 sekunder som flyttal för lyssning. Vid 192 kHz stereo motsvarar det cirka 23,4 MiB före temporära kopior. I appen bör man i stället använda små ljudblock från ett säkert ögonblicksfoto och avbryta vid byte av källa. Kör enbart när musikern väljer funktionen. Inga FFT-anrop, filoperationer eller lås på ljudtråden.

## Om lyssningsproven motiverar en appversion

1. **Sample → Chop → Harmony.** Ett val i den befintliga menyn. Öppna med försiktigt förslag. Vid utebliven träff erbjud ett friare förslag. Använd den befintliga vågformen för lyssning, dragning och nypzoom. Visa antal delar. Behåll original och trim. Ge en uppmaning vid färre än två eller fler än 128 delar. Klipp aldrig tyst bort en svans.
2. **Bekräfta först vid Apply.** Om det finns äldre chops ska det vara tydligt att deras positioner ersätts på alla fraser med samma instrument. Samma Undo, Cancel, Stretch-regel och snittformat som Beat. Lägg inga obligatoriska fält i CCT eller CNI. Knyt tillfälliga namn till instrument, ljudrevision, trim och exakta snitt. Räkna om berörda delar när ett snitt flyttas.
3. **Vänta med tonartsbyten och Evolve.** En senare analys av tonartsbyte kräver längre harmoniskt sammanhang på båda sidor av gränsen, flera ackord, exempel med och utan modulation och möjlighet att avstå. För Evolve kan musikern senare godkänna en grupp av chops genom att lyssna på föreslagna delar. Behåll originaldelen om inget annat val passar. Använd befintlig reproducerbar rörelse och kräv att Freeze, Save as Phrase, Undo och återöppning bevarar valet. Validera mot senare flyttade gränser. Ingen sådan integration gjordes i studien.

**Nästa beslutsprov.** Välj exempelvis två uthållna klanger med byten, två blandade inspelningar med stark bas eller melodi och två trumloopar. Märk de önskade startpunkterna på gehör först. Räkna användbara delar, oönskade och saknade snitt samt tid till spelbar del i jämförelse med 31e. Den fristående sidan visar förslag, så själva redigeringstiden behöver slutligen mätas i en appversion. Prioritera en prototyp om flera verkliga samplingar kräver färre rättningar. Om vinsten är liten, prioritera Activity. Inget nytt utvecklingssteg startar utan klartecken.

## Källor och reproduktion

- [FMP, Template-Based Chord Recognition](https://www.audiolabs-erlangen.de/resources/MIR/FMP/C5/C5S2_ChordRec_Templates.html) ger bakgrund till tonklasser och ackordmallar.
- [FMP, Novelty-Based Segmentation](https://www.audiolabs-erlangen.de/resources/MIR/FMP/C4/C4S4_NoveltySegmentation.html) beskriver gränser mellan avsnitt med olika egenskaper. Provet använder en egen kort jämförelse utan full likhetsmatris.
- [mir_eval.segment.detection](https://github.com/mir-evaluation/mir_eval/blob/main/mir_eval/segment.py) beskriver entydig matchning inom ett tidsfönster. [mir_eval.chord.majmin](https://github.com/mir-evaluation/mir_eval/blob/main/mir_eval/chord.py) visar begränsningar i dur/moll-klassning. Våra toleranser och trösklar är egna. Inga nya beroenden har lagts till i AMBR.
- Kör nedan från repots rot med Bash, Node, Python 3, C++17 och projektets befintliga beroenden. Webbprovet kräver även Playwright och Chromium. Beräkningstider varierar med maskin och belastning.

~~~sh
tools/ambr_harmonic_study/run.sh
python3 tools/ambr_harmonic_study/build.py /tmp/harmonic.html
python3 tools/ambr_harmonic_study/check_web.py /tmp/harmonic.html
~~~

Webbprovet laddade sidans innehåll i en isolerad offlineflik eftersom miljön blockerar direkt öppning av lokala filsökvägar. Det verifierade fyra bredder, 320, 390, 450 och 591 pixlar, WAV-format, stereo i motfas, val av region, uppspelningsbuffert, loop, stopp, manuellt tempo, första slag, trim av provutsnitt, tystnad, felhantering och filbyte. Ljudet var avstängt. Direkt filöppning och lyssning på användarens telefon återstår.
