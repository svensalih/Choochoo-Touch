# AMBR · Stabiliseringsanalys inför Preview 31c

Underlaget gäller [Preview 31b, 35eed6cb](https://github.com/svensalih/Choochoo-Touch/tree/35eed6cb4500b5a4a1e2cb5ac3bbb0bb5ab74aae). Det tillkommer ett fristående mätprov och dokumentation. Spelaren, redigeraren, CCT-formatet, testsvitens originalkod och APK-filen är oförändrade.

## 1. Få ett tillförlitligt byggresultat

[AMBR APK, jobb 160709307062](https://github.com/svensalih/Choochoo-Touch/actions/runs/51978504018/job/160709307062) byggde och laddade upp ARM64-paketet. Sista steget, kompileringen av Linux-proven, avbröts på [test_touch_rhythm.cpp, rad 65](../tracker/tests/test_touch_rhythm.cpp#L65). Den separata [CI-körningen](https://github.com/svensalih/Choochoo-Touch/actions/runs/51978503943) lyckades. En publicerad APK räcker alltså inte för att avgöra om hela kontrollen lyckades.

Jag kompilerade samma testfil med flaggorna från Makefile.test på en Linuxvärd. Varje kolumn avser ett eget objekt, med endast tilldelningen i den simulerade redigerarens konstruktor ändrad i två tillfälliga kopior.

| Kompilatorpaket | `batch={}` | `batch=Batch{}` | `batch=Batch()` |
| --- | --- | --- | --- |
| Ubuntu 24.04, GCC 13.3.0-6ubuntu2~24.04.2 | Samma fel som GitHub | Godkänd | Godkänd |
| Debian, GCC 13.3.0-16 | Godkänd | Godkänd | Godkänd |
| Debian, GCC 14.2.0-19 | Godkänd | Godkänd | Godkänd |

**Förslag.** Skriv `batch=Batch{}; batch.mask=5;` i testet. Behåll kompilatorvalet och alla kontroller. Kör hela AMBR APK på GitHub efter ändringen. Skilj på en lokal körning med Ubuntus kompilatorpaket och en ny körning på GitHubs värd. Skillnaden mellan paketen är reproducerad. Den enskilda orsaken inne i kompilatorn är inte utredd.

**Prov av den föreslagna ändringen.** Jag länkade om de lokala 31b-testobjekten med testfilen kompilerad av Ubuntus GCC 13 med `Batch{}`. Av 1 727 testfall klarade 1 725 första körningen. De två DX7-proven saknade filen `../tools/chip_banks/sources/dx7/yse-originals.syx` i den isolerade katalogen. Båda godkändes med den befintliga filen på plats, 660 kontroller. Ett förnyat urval för Beat, Transient, Free Chop, CCT 35 och Sample Start klarade 15 av 15 testfall, 8 790 kontroller. Ingen ny Actions-körning har startats.

## 2. Beat och ändrat låttempo

En 500 ms lång sampling på T1 med första slaget vid 10 ms använder **Whole Sample → Beat → Song beats**. Längden är ett projektslag. Källans tempo är 120 BPM. Testet byter projektets tempo under uppspelning med en vanlig projektuppdatering. Det läser av både rapporterat utsnitt och spelpositionen hos den aktiva rösten.

| Projekt | Önskad längd | Giltiga val | Rapporterat intervall | Längsta observerade position |
| --- | ---: | ---: | ---: | ---: |
| 150 BPM | 400 ms | 1 | 10–410 ms | 410 ms |
| 80 BPM | 750 ms | 0 | **10–410 ms** | **500 ms** |
| 180 BPM | 333,3 ms | 1 | 10–343,3 ms | 343,3 ms |

**Bekräftad avvikelse.** Vid 80 BPM fortsätter rösten förbi det gamla slutet ända till filslutet. Den tidigare markeringen ligger kvar i motorns status. Vid 180 BPM stämmer slutet igen. Detta gäller ett redan aktiverat urval där längden mäts i Song beats. Det finns inget belägg här för att själva tempoklockan drar sig eller att CCT-filen skadas.

[BeatGrid::make](../chipnomad_lib/beat_grid.h) kräver att hela utsnittet ryms. När det saknas ett giltigt val går [resolve](../chipnomad_lib/evolve_cut.h) tillbaka till radens fasta utsnitt eller dess vanliga uppspelning. [EvolveMemory](../chipnomad_lib/chipnomad_lib.cpp) behåller de tidigare rapporterade gränserna så länge fras, mönster och källmarkörer är lika. Låttempot ingår inte i den jämförelsen. [Vågformen och Freeze-räknaren](../tracker/src/touch_cut.inc) läser samma sparade gränser. Redigeraren kontrollerar redan om slaget ryms innan den godkänner ett nytt ofryst Beat-läge. Provet visar inte att användaren kan kringgå den kontrollen.

**Förslag.** Invalidera gamla visningsvärden för rörliga Song beats när den effektiva längden ändras. Vid nästa giltiga anslag uppdateras den aktuella raden. Låt frysningar, Grid, fasta millisekunder och övriga spår vara ifred. Behåll uppspelningsregeln tills vi har provlyssnat. Visa i den befintliga raden varför markeringen saknas, exempelvis **No full beat · original** när originalet spelas. Vid ett fast utsnitt på raden behöver texten ange det i stället. Inga nya permanenta knappar.

## 3. Freeze, Save as Phrase och projekt

- Ett stereosample med åtta chops används på raderna 01, 05, 09 och 13. Beat, slumpmässigt val per anslag, Velocity, Memory, Pitch och Timing körs samtidigt. Efter sex takter vid 120 BPM läses motorns senaste utsnitt. Provet använder samma fält som Freeze samt den ordinarie omvandlingen `renderFrozenPhrase` för en separat fras på nästa Chain-rad.
- Efter CCT 37-sparning och återöppning i ett nyinitierat spelartillstånd stämde alla fyra utsnitten i både den frysta frasen och kopian. Källa och lagrade Memory-värden stämde. Evolve var av i kopian. Se [råvärden](../tools/ambr_stability/preview31_analysis.txt). Det här verifierar de lagrade värdena. Det omfattar inte pekgester, Undo eller en lyssningsjämförelse.
- Det tidigare motorprovet `review25` godkändes för Memory, Unfreeze, Interaction Velocity och Activity, inklusive sparade kopior. Jämförelsen av två renderingar gav noll avvikande värden av 3 840 000. Separata kontroller av visad anslagsnivå stämde.
- Låt CCT 37 vara oförändrat. Använd **Save As** när du provar äldre projekt. Den som vill kunna öppna originalet i 31a behöver behålla det.

## 4. Belastning vid redigering

Sex körningar om vardera 60 sekunders ljud efter fyra sekunders uppvärmning. Åtta spår med 128 steg, 180 BPM, 48 kHz, stereodata, 256 ramar per buffert. Cycle, Drift, Age, Velocity, Timing, Pitch, Memory och Activity ingår i scenariot. Vid redigering skickades ett utkast var sjätte buffert på T2. Velocity ändrades i båda fallen, i Beat-fallet flyttades även första slaget. Testet mäter renderingen. Det innefattar varken grafiken eller bakgrundsanalysen.

| Läge, två körningar per rad | CPU-tid per sekund ljud | CPU-tid vid 99:e percentilen per buffert | Buffertar över 5,33 ms i väggtid |
| --- | ---: | ---: | ---: |
| Beat utan redigering | 8,57–9,28 % | 2,13–2,71 ms | 36 av 22 500 |
| Beat med redigering | 9,84–11,17 % | 2,58–3,06 ms | 54 av 22 500 |
| Utan Beat med redigering | 9,55–10,27 % | 2,43–2,86 ms | 44 av 22 500 |

**Utred topparna på telefon.** 134 av 67 500 buffertar passerade tidsbudgeten i väggtid på den delade Linuxvärden. Högsta uppmätta trådtid var 236 ms utan redigering. Resultaten varierade även vid identisk belastning. De räcker inte för att tillskriva Beat topparna eller hävda att Android tappar ljud. Enstaka toppar är viktiga även när medelvärdet är lågt. Nästa Androidprov bör räkna faktiska ljudavbrott och mäta både renderings- och väntetid.

De övervakade anropen till dynamisk minneshantering i renderingen gav noll allokeringar och noll frigöranden efter uppvärmning. Det gäller de anrop som fångas av [mätverktyget](../tools/ambr_stability/probe.cpp). Processens residenta minne var cirka 115 MiB och ökade högst 12 KiB mellan start- och slutmätningen i en körning. Det utesluter varken korta minnestoppar eller läckor över längre tid.

**Upprepa provet.** Kör `bash tools/ambr_stability/run.sh review31` på Linux med GCC och GNU ld. Kör separat `bash tools/ambr_stability/run.sh review25` för de äldre kontrollerna. Denna mätning använde samma audit.mk med separat byggkatalog i minnet, GCC 14.2, C++17, -O2 och 64 MiB stackgräns. [Provkod](../tools/ambr_stability/preview31_check.inc) och [mätvärden](../tools/ambr_stability/preview31_analysis.txt) ingår. Tempoprovet rapporterar avvikelsen utan att kräva att den ska finnas kvar. Lägg till ett automatiskt krav på tom markering vid noll giltiga val när felet åtgärdas.

### Minnesanvändning

På den här 64-bitarsvärden upptar ett Project 12 243 552 byte, en Phrase 10 968 byte och dess EvolveSettings 1 732 byte. Källans tempo och första slag har 128 platser à 12 byte i var och en av 1 024 fraser. Det motsvarar 1,5 MiB per projektstruktur även om Beat är avstängt. Med redigeringsprojekt, ljudprojekt och tre publiceringsplatser är fältens sammanlagda storlek 7,5 MiB. Det är en beräkning av reserverat utrymme. Operativsystemets faktiska minnesanvändning beror på vilka delar som används.

[Tempoanalysen](../tracker/src/touch_tempo_detect.h) kopierar högst 2 304 000 ljudramar, 8,79 MiB för stereo i 16 bitar. Kopieringen och kontrollen av att källan fortfarande är densamma körs utanför ljudtråden. Själva analysen sker i bakgrunden. Mät svarstiden för kopiering och jämförelse på telefon med flera långa ljud före en större ombyggnad. [Transient](../tracker/src/touch_onsets.h) läser mindre block och behåller högst 128 slutliga markörer.

### Nästa mätning

[applyRhythm](../chipnomad_lib/chipnomad_lib.cpp) tömmer beräknade grupper för samtliga spår när en frasändring tas emot. [EvolveGroup::prepare](../chipnomad_lib/phrase_evolve.h) går igenom upp till 128 rader. Mät tid för omräkningen per spår på Android. Pröva bara en mer avgränsad omräkning om mätningen visar att den behövs. Behåll uppdatering av alla förekomster av delade fraser och alla berörda spår när tonart eller globala inställningar ändras.

## 5. Korta telefonprov när det passar

- [ ] **Ändra tempo.** Använd ett kort ljud med tydlig attack. Prova Song beats, sänk låttempot tills ett slag inte får plats och höj det igen. Anteckna om markering och det du hör skiljer sig. Jämför samma förlopp med Grid.
- [ ] **Behåll en variation.** Spela fyra anslag, vänta på Freeze 4/4 och välj Freeze. Spara med Apply och Save As. Öppna kopian och använd Save as Phrase. Jämför attackerna med den frysta frasen. Kontrollera även Undo och att originalfrasen finns kvar.
- [ ] **Belasta uppspelningen.** Prova en lång stereoinspelning medan flera spår spelar. Dra i markören för första slaget och växla mellan Beat och Transient. Jämför med 30 sekunder utan redigering. Anteckna eventuella avbrott, sena slag eller en trög vågform.

Ingen emulator, fysisk telefon, ljudutgång eller Androidmätning har använts i analysen. De tidigare telefonproven för 31a och 31b återstår.
