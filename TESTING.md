<a id="step-51"></a>

# Preview 51 · Step Editor och Evolve

[Telefonprov](docs/AMBR-Preview-51-Testlista.html) · [Spelguide](docs/AMBR_EVOLVE.md#step-51) · [Bygge](BUILD.md#step-51) · [Begränsningar](KNOWN_ISSUES.md#step-51)

- **Hela testsviten på Linux** omfattade 1 926 godkända fall och 144 142 171 kontroller utan överhoppade fall. Kör `make -C tracker -f Makefile.test -j3 all` i en separat byggkatalog med `-std=c++17 -Wall -g0 -O1 -DTEST -DTEST_PORTMASTER_INPUT`. Stretch och Beads klarade även minnesproven.
- **Riktad körning** gav 36 godkända fall och 33 297 kontroller med `--test-case='*Step Editor*,*per-note send*,*Evolve Apply to Phrase*,Evolve Sample Start*,*Evolve editor commits*,Evolve Freeze Unfreeze*,Memory Apply*'`. Byte av not under sifferinmatning, ändring över flera rader, Cancel, Undo och Redo, chop, full FX-rad, noll och ärvd sändning ingick.
- **Evolve** behöll samma detaljvy och originalnoter. Apply på 58 och därefter 72 gav två bekräftelser. Ett upprepat tryck på 58 lade inte till någon. Cancel efter förhandslyssning av 92 behöll 72. Done lämnade den senast bekräftade versionen kvar. Se även telefonprov 09.
- **Ljud och filformat.** Vid 8 kHz hamnade ett slag flyttat ±1/8 Beat på rätt ljudram vid 80 och 160 BPM i två blockstorlekar med båda sändningarna aktiva. Returerna var neddragna i detta tidstest. Separat kontroll av sändningar under pågående ton och efter Cancel. CCT 46 sparades och återlästes. Äldre absoluta värden bevarades och felaktiga tidsvärden avvisades.
- **Övriga kontroller på datorn.** `bash scripts/test-touch-input.sh`, ProjectReplace, WavTap, AudioImport, AudioExtract och webbens lagring godkända. I Chromium fungerade testlistans nio kryssrutor och anteckningar även efter omladdning. Ingen horisontell överrinning vid fem bredder från 320 till 768 CSS-pixlar.
- **Lokalt Androidbygge** för ARM64 med NDK 27.2.12479018, SDK 36 och JDK 17. Kontrollerat paketnamn, versionskod 136, startaktivitet, signatur v2/v3, 16 KiB-justering, båda biblioteken, ZIP-innehåll och kontrollsummor.
- **Återstår på telefon.** Ingen Androidemulator eller fysisk telefon har använts. Kontrollera hörbara returer, tajmingen vid tempobyte, pekytorna, snabba växlingar mellan noter samt upprepade Apply under uppspelning i Evolve. Använd en projektkopia.

<a id="pattern-50"></a>

# Preview 50 · Human i Autofill

[Telefonprov](docs/AMBR-Preview-50-Testlista.html) · [Spelguide](docs/AMBR_AUTOFILL.md#pattern-50) · [Bygge](BUILD.md#pattern-50) · [Begränsningar](KNOWN_ISSUES.md#pattern-50)

- **1 919 av 1 919 fall godkända** på Linux med 144 141 384 kontroller och inga överhoppade fall. `make -C tracker -f Makefile.test -j3 all` i separat katalog med `-std=c++17 -Wall -g0 -O1 -DTEST -DTEST_PORTMASTER_INPUT`. Även Stretch och Beads klarade minnesproven.
- **67 riktade fall godkända**, 71 957 kontroller med `--test-case='Pattern *,Suggest rhythm*,Reference rhythm*,*Humanize*'`. Testat förvalt urval, 0 och 100 %, numerisk inmatning, ytor vid 320, 360 och 540 pixlars bredd, egna noter, delmarkering, X, oberoende urval för Groove och Human, Shuffle och Previous, Original och A/B, tappad kontrast, ändrad klocka, ärvd swing och volym, krock från 16 till 01 i loop och mot annan fras, chop 128 och gemensam Undo och Redo.
- **Ljud och projekt.** I ett prov vid 8 kHz stämde de individuella tidsförskjutningarna ovanpå Swing 1/8 inom två ljudramar. Human A/B återgav ursprunglig swing. Efter Apply var anslagstiderna desamma som under förhandslyssningen. I ett återöppnat CCT-projekt stämde nivåer, fin timing och swing.
- **Jämförelse med förstudien.** `sh tools/ambr_groove/human/run.sh --web` godkänt. Verktyget jämför nu appens faktiska redigering med studiemodellen innan 120 renderingar. Högst fyra ljudramars avvikelse vid 44,1 och 48 kHz. Provet för chop 128 kontrollerar metadata. En separat Chromium-kontroll utan nätverk jämförde 32 tids- och nivåpar mot C++ och provade 288 kombinationer. `timing/run.sh --web` och skripten i patterns, reference, shift och accent godkända.
- **Androidrelaterade kontroller på datorn.** `bash scripts/test-touch-input.sh` samt ProjectReplace, WavTap, AudioImport och AudioExtract godkända. Avprickningslistans nio kryssrutor, anteckningar och omladdning provades i Chromium. Inga överskjutande rader vid fem bredder mellan 320 och 768 CSS-pixlar.
- **Lokalt ARM64-bygge.** NDK 27.2.12479018, SDK 36 och JDK 17. Kontrollerat versionskod 135, paketnamn, startaktivitet, v2/v3-signering, 16 KiB zipalign, ZIP-innehåll och kontrollsummor. Tillfällig testnyckel.
- **Återstår.** Ingen Androidemulator eller fysisk telefon har använts. Installation, pekkomfort, upplevd variation, klick och eventuella avbrott under längre redigering behöver provas med egna samplingar.

<a id="human-50"></a>

# Förstudie inför Preview 50 · Human i Autofill

[Beslutsunderlag och lyssningsprov](docs/AMBR_AUTOFILL_HUMAN.md) · [Jämförelsedata](tools/ambr_groove/human/results.txt) · [Källkod för mätning](tools/ambr_groove/human/probe.cpp)

**Avgränsning.** Fristående verktyg mot Preview 49, commit `6eee4060`. Inga ändringar i app, ljudmotor, Androidbygge, projektformat eller ordinarie tester. Inga användarljud ingår. Kör från projektroten på Linux med byggberoendena från Preview 49.

```sh
sh tools/ambr_groove/human/run.sh
# Samma prov plus webbsidan med Python, Playwright och Chromium på PATH
sh tools/ambr_groove/human/run.sh --web
```

Skriptet bygger i en tillfällig katalog om inte `AMBR_TIMING_BUILD` anger en absolut separat byggkatalog. Här återanvändes objekt från `sh tools/ambr_groove/timing/run.sh` på samma commit. Programmet körs i en egen tom katalog och jämför resultatet med `results.txt`. Rådata anger mikrosekunder och nivå. Modellerna 0–4 är grundrytm, Humanize över hela takten, Human med jämn fördelning, Human med fler små avvikelser och Humanize med rätt fyra rader markerade. Modell 4 är huvudjämförelsen.

## Kontroller på värddatorn

- **Urval och variation.** Åtta jämna slag vid 80 BPM, nivå 100, Accent Beat 50 %, egen not på 01. Jämförelse med första tre förslag från `HumanChoices` och 4 096 startvärden per metod. Den egna noten bevarades i samtliga fall med rätt urval i både Human och Humanize. Variation på 03, 07, 11 och 15 gav 2,462 ms RMS för Human med fler små avvikelser och 25,637 ms för Humanize ±1 tick. Separat kontroll av X, delmarkering, 0 %, byte och återställning av förslag, otillgänglig klocka och Soft only utan mål.
- **Nivåer och mönster.** 127 källnivåer × 101 Accent-värden på testfiguren gav varken nollor, överskridanden eller omkastade accenter. Tre scenarier med vardera 528 inställningar, fem namngivna figurer och Euclidean med Grid 4, 8, 16, alla tillåtna antal slag och Shift −8 till +7. Random i Accent med samma startvärde. Från tom fras, med egen not på 01 respektive med egen 01 och X på 07 fanns svaga mål med Beat i 260, 249 respektive 247 fall.
- **Gränsfall som ska styra implementationen.** Med 5,5 ms mellan sista slaget och nästa 01 vid 80 BPM hittade beräkningen 36 tidskrockar av 256 möjliga förslag i både en loop och en övergång till en annan fras. Diagnostik före uppspelning. Ingen sådan spärr för Human är införd i appen. I ett annat prov med Flat ändrades sista nivån i 245 av 256 kontrollfall. När nästa not ärvde nivån skyddade provet sista slagets nivå i samtliga fall.
- **Uppspelning.** 120 renderingar med korta testimpulser genom AMBR. 80, 120 och 160 BPM × 44,1 och 48 kHz × Straight, Swing 1/8, Swing 1/16, Laid Back och Ahead × två urval × 117 och 256 ljudramar. 16 steg × tre takter, Human 100 %. Alla 48 anslag fanns i varje körning. Största tidsfel i andra takten fyra ljudramar. Relativa toppnivåer följde skrivna nivåer med fel under 0,00001. Andra och tredje takten låg inom två ramar från en takts avstånd. Separat tom fras med tidig 01 gav +0,02 ms vid start och −10,71 ms vid upprepning.
- **Förhandslyssning och projekt.** `chipnomadQueueRhythmPreview` och `chipnomadQueueProjectRefresh` gav förväntade anslag vid växling, återgång till variation och uppdatering. Jämfört på hela takter efter övergången. CCT tur och retur med SLI 128, nivå 48, swingvärde 159, −1 062 μs och aktiv fintiming. Endast metadata för chop 128. Proverna i `patterns`, `reference`, `shift`, `accent` och `timing` återgav tidigare resultat.
- **Fristående webbsida.** Chromium utan nätverk, sidinnehåll inläst med Playwright. Direkt öppning av lokala filadresser var spärrad av webbläsarens policy i testmiljön. Fem bredder från 320 till 768 CSS-pixlar, 32 tids- och nivåpar mot C++, 288 inställningskombinationer, byte av förslag, återgång, avvisad ljudfil, tysta WAV-buffertar och Web Audio-starttider godkända. Detta testar schemaläggningen. Provet spelar genom webbläsarens egen motor och byter vid taktgräns.
- **Kvar före beslut om appversion.** Lyssna på egna ljud. Kontrollera om användaren föredrar Human eller redan får önskat resultat med Accent och Swing. Ingen APK, emulator, fysisk telefon, uppmätt pekhastighet eller subjektiv lyssningsbedömning ingår. Efter eventuell implementation behöver vi verifiera en enda Undo, Cancel, A/B under dragning, delade fraser, ändrad klocka, ärvd swing och långa chops vid övergång till ny Chain.

<a id="pattern-49"></a>

# Preview 49 · Swing i Autofill

[Telefonprov](docs/AMBR-Preview-49-Testlista.html) · [Spelguide](docs/AMBR_AUTOFILL.md#pattern-49) · [Bygge](BUILD.md#pattern-49) · [Begränsningar](KNOWN_ISSUES.md#pattern-49)

- **1 911 av 1 911 testfall godkända** på Linux med 144 138 226 kontroller. Inga fall hoppades över i den fullständiga sviten. `make -C tracker -f Makefile.test -j3 all` i separat byggkatalog med `-std=c++17 -Wall -g0 -O1 -DTEST -DTEST_PORTMASTER_INPUT`. Stretch och Beads klarade minnesproven.
- **55 riktade fall godkända** med 55 878 kontroller för `--test-case="Pattern *,Suggest rhythm*,Reference rhythm*"`. Sju nya fall omfattar bland annat markering, reserverade pauser, val av delning efter Shift, alla 101 inmatningsvärden per delning, sifferinmatning, båda ändlägen, bytt tempo, Soft only, ärvd swing och en kollision över taktstrecket. Testet av Undo och Redo omfattar även swing.
- **Renderat ljud vid 80 BPM.** 16 träffar i samma fras vid 8 kHz. Vid 50 % flyttades de avsedda slagen med exakt 500 ljudramar för 1/8 och 250 för 1/16. Övriga låg kvar. Straight A/B, återgång till den nya rytmen och Apply gav förväntade anslag. Ett sparat projekt lästes om med rätt swing och volymer utan extra tidsvärden.
- **Jämförelse med förstudien.** `sh tools/ambr_groove/timing/run.sh --web` godkänt. Provet jämför nu även den faktiska redigerarens swing för 1/8 och 1/16 med den fristående beräkningen. Alla 42 kombinationerna med två blockstorlekar samt tre urval med 528 inställningar vardera återgav förstudiens mätdata. Steg 03 med 1/8 och 50 % skapat vid 80 BPM spelades 31,31 ms efter pulsen vid 160 BPM. Human och Follow i provet är fristående modeller. Proverna i `patterns`, `reference`, `shift` och `accent` godkända.
- **Androidrelaterade kontroller på värddatorn.** `bash scripts/test-touch-input.sh` och Java-proven ProjectReplace, WavTap, AudioImport och AudioExtract godkända. I Chromium utan nätverk kontrollerades checklistans nio rutor, anteckningar, omladdning och fem bredder från 320 till 768 CSS-pixlar.
- **Lokalt Androidbygge.** NDK 27.2.12479018, SDK 36, JDK 17. Kontrollerat ARM64, version 134, startaktivitet, APK-signatur v2/v3, zipalign 16 KiB, ZIP-innehåll och SHA-256. Tillfällig testnyckel.
- **Återstår.** Ingen Androidemulator eller fysisk telefon har använts. Kontrollera installation, touch, upplevt sväng, klick vid svep och eventuella avbrott vid normal användning.

<a id="pattern-48"></a>

# Preview 48 · Groove i Autofill

[Telefonprov](docs/AMBR-Preview-48-Testlista.html) · [Spelguide](docs/AMBR_AUTOFILL.md#pattern-48) · [Bygge](BUILD.md#pattern-48) · [Begränsningar](KNOWN_ISSUES.md#pattern-48)

- **1 904 av 1 904 testfall godkända** på Linux med 144 134 926 kontroller. Inga fall hoppades över i den fullständiga sviten. `make -C tracker -f Makefile.test -j3 all` i separat byggkatalog med `-std=c++17 -Wall -g0 -O1 -DTEST -DTEST_PORTMASTER_INPUT`. Stretch och Beads klarade minnesproven.
- **48 riktade fall godkända** med 52 578 kontroller för `--test-case="Pattern *,Suggest rhythm*,Reference rhythm*"`. Nio nya fall omfattar bland annat simulerade pekytor vid 320, 360 och 540 × 800, sifferinmatning, båda ändlägen, A/B-lägen, Cancel, förlorad kontrast, klockbyte, skydd för Chop 128 och X, kollisionsspärr, taktskarvar och ångring.
- **Renderat ljud.** Vid 8 kHz gav 50 % en förskjutning på precis 80 ljudramar åt vardera hållet på de svaga slagen. De starka låg kvar. Straight A/B och Original jämfördes via förhandslyssningskön under uppspelning. Tiderna efter Apply stämde med de förhandslyssnade. Projektfilen återlästes med rätt nivåer och fin timing. Testet med ärvd swing gav ett enda swingbidrag och skydd för sista nivån inför nästa fras.
- **Jämförelse med förstudien.** `sh tools/ambr_groove/timing/run.sh --web` godkänt. Provet jämför ordinarie appkod för Straight, Laid Back och Ahead med den fristående beräkningen. Alla 42 kombinationerna med två blockstorlekar återgav förstudiens mätdata. Swing, Human och Follow i just detta prov är fristående modeller. Proverna i `patterns`, `reference`, `shift` och `accent` godkända.
- **Androidrelaterade kontroller på värddatorn.** `bash scripts/test-touch-input.sh` och Java-proven ProjectReplace, WavTap, AudioImport och AudioExtract godkända. I Chromium utan nätverk kontrollerades checklistans nio rutor, anteckningar, omladdning och fem bredder från 320 till 768 CSS-pixlar.
- **Lokalt Androidbygge.** NDK 27.2.12479018, SDK 36, JDK 17. Kontrollerat ARM64, version 133, startaktivitet, APK-signatur v2/v3, zipalign 16 KiB, ZIP-innehåll och SHA-256. Tillfällig testnyckel.
- **Återstår.** Ingen Androidemulator eller fysisk telefon har använts. Kontrollera installation, touch, upplevd skillnad mellan valen, klick vid svep, längre ljud och eventuella avbrott vid normal användning.

<a id="timing-48"></a>

# Förstudie inför Preview 48 · Groove och Timing i Autofill

[Rapport](docs/AMBR_AUTOFILL_TIMING.md) · [Mätkod](tools/ambr_groove/timing/probe.cpp) · [Mätdata](tools/ambr_groove/timing/results.txt) · [Fristående lyssningsprov](tools/ambr_groove/timing/try.html)

## Upprepa på Linux

Från projektroten med C++17, GNU Make och samma källor som i Preview 47, `d87773f7`. Verktyget använder `tracker/Makefile.test` och en egen byggkatalog. Bibliotek, temporära filer och renderade impulser ingår inte i appen. Välj ett TMPDIR med gott om plats för kompileringen. Ange vid behov en separat absolut katalog i `AMBR_TIMING_BUILD` för återanvändning av objektfiler från samma källversion.

```sh
sh tools/ambr_groove/timing/run.sh
# Samma motorprov och därefter webbläsarkontroll med Python 3, Playwright och chromium
sh tools/ambr_groove/timing/run.sh --web
```

Båda jämför utdata med sparade mätdata. Exakt utskrift kan skilja sig mellan plattformar. Jämför i så fall tidsvärdena och undersök skillnaden. För att prova själv, öppna HTML-filen lokalt med egna korta WAV-filer. Provet har inga medföljande ljud. En ändrad inställning visas direkt och börjar spelas vid nästa takt. Webbläsaren använder Web Audio och ett förenklat exempel med två spår.

## Verifierat i förstudien

- **Anslag.** Euclidean med Grid 1/16, åtta nya slag, Shift 0, Beat 50 % och rörelse 50 %. Sju fall med de två swingdelningarna, tre tempon vid 80, 120 och 160 BPM samt 44,1 och 48 kHz. Varje fall renderades med 117 och 256 ljudramar per block. Alla 42 par gav identiska listor av anslag. Största felet under andra takten var tre ljudramar mot beräknad tid. Mätningen använder korta impulser i vänster kanal och 12,5 ms spärr mot dubbelräkning. Den mäter inte tätare anslag, faktisk högtalarlatens eller musikalisk kvalitet.
- **Timing.** Vid 80 BPM flyttade Beat + Laid Back med Soft only enbart 03, 07, 11 och 15 med +10 ms. Ahead på 01 klipptes vid start och kom 9,98 ms tidigt vid upprepning. När tempot ändrades till 160 före uppspelning motsvarade Swing 1/8 två ticks eller cirka 31,25 ms. Laid Back låg kvar på +10 ms. Med ärvd swing gav ett avsiktligt felprov +125 ms i stället för +62,5 ms. Förslaget avstår från att dubblera swing.
- **Avstånd.** Ett nominellt fönster på 350 ms gav ingen Tail risk med raka åttondelar vid 80 BPM. Vid Swing 1/8 uppmättes med separata impulser 312,46 ms mellan både 03–05 och 15–01. Risken för en avbruten svans är härledd från avstånden. Testet lyssnar inte på en 350 ms lång inspelning.
- **Urval.** Fem namngivna figurer samt 4 + 8 + 16 val av Euclidean Hits, alla med 16 Shift-lägen, ger 528 inställningar. Prova tom fras, egen 01 samt egen 01 med X på 07. På tom fras kunde Swing 1/8 flytta minst ett nytt slag i 432 fall, 1/16 i 368 och någon av dem i 480. Beat med Soft only gav förskjutning i 260 fall. Follow gav effekt i 294 fall med förvald referens. Testet kopierade radtider från en separat fras på samma 16-stegsrutnät. Ingen ljudanalys eller automatisk spårkoppling ingår.
- **Skydd och redigering.** Kontroll av egna nivåer och tider, FX, swing, Evolve, X, markering, Human med stabilt slumpfrö, ändrad hastighet, loop och Cycle på referensen. Förhandslyssningskön provades vid 8 kHz på hela varv efter bytet. Anslagen stämde efter återgång till förslaget och efter att kopian förts över till projektet. StepEditor läste +10 ms och kunde ändra kopian till −5 ms. Projektfilen bevarade Slice 128, nivå 50 och −10 ms. Den sista kontrollen gäller metadata, inte ljud från ett 128-delat sample.
- **Webbläsare.** Chromium offline vid 320, 360, 390, 430 och 768 CSS-pixlar. 56 tidsskillnader i grundexemplet jämfördes med motorprovet inom 0,1 ms. Kontrollerna täcker även val av grupp, tappad betoning, A/B, intervall över taktstreck, filfel och schemalagda Web Audio-anrop med tysta WAV-data. De fristående provsviterna i `patterns`, `shift`, `reference` och `accent` gick också igenom.

## Återstår efter beslut om implementation

Ingen ny APK eller Androidvy har byggts. Inga emulatorprov eller telefonprov har utförts för förstudien. Kontrollera verkliga ljud och snabba byten under uppspelning, last och klick, skydd för spårens olika swing och hastigheter, första anslaget, eventuella kollisioner, högsta tillåtna tempo, volymarv, delade fraser, Cancel, Undo och Redo. Kontrollera även att vald förhandslyssning överensstämmer med sparat och återöppnat projekt.

<a id="pattern-47"></a>

# Preview 47 · Accent och dynamik i Pattern

[Telefonprov](docs/AMBR-Preview-47-Testlista.html) · [Spelguide](docs/AMBR_AUTOFILL.md#pattern-47) · [Bygge](BUILD.md#pattern-47) · [Begränsningar](KNOWN_ISSUES.md#pattern-47)

- **1 895 av 1 895 testfall godkända** på Linux med 144 130 611 kontroller. Inga fall hoppades över i den konfigurerade sviten. Separat byggkatalog i delat minne, `make -C tracker -f Makefile.test -j3 all` och `-std=c++17 -Wall -g0 -O1 -DTEST -DTEST_PORTMASTER_INPUT`. Stretch och Beads klarade minnesproven.
- Riktad körning med `--test-case="Pattern *,Suggest rhythm*,Reference rhythm*"` gav 39 godkända fall och 48 263 kontroller. Sju nya fall omfattar bland annat simulerade pekytor vid 320, 360 och 540 × 800, sifferinmatning och dragning, jämförelselyssning, skydd för befintligt Chop 128 och X, Shuffle, Cancel, ångring, Redo samt sparning och återöppning.
- I renderat ljud från två takter hade Beat och Flat samma anslagstider. Steg 15 behöll nivå 100 när nästa fras började med ärvd volym. Hela andra takten var identisk i de två renderingarna. I ett annat prov halverade Amount 50 % toppnivån på avsedda nya slag under spelning. Offbeat bytte vilka slag som dämpades. En loop efter Apply var identisk med förhandslyssningen.
- `sh tools/ambr_groove/accent/run.sh` jämför appens sex lägen med förstudien i 1 584 fall, sammanlagt 9 504 fördelningar, och kontrollerar 12 827 kombinationer av nivå och mängd. Även tidigare prov i `patterns`, `reference` och `shift` godkända. I [ursprungsstudien](#accent-47) beskrivs risken som nu provats över frasgränsen.
- `bash scripts/test-touch-input.sh` och Java-kontrollerna för ProjectReplace, WavTap, AudioImport och AudioExtract godkända. Checklistans nio rutor, anteckningar, omladdning och fem skärmbredder kontrollerade i Chromium offline.
- **Lokalt Androidbygge godkänt** med NDK 27.2.12479018, SDK 36 och JDK 17. Kontrollerat ARM64, version 132, startaktivitet, APK-signatur v2/v3, zipalign 16 KiB, ZIP- och APK-innehåll samt SHA-256. Tillfällig testnyckel.
- **Återstår på telefon.** Installation, verklig pekprecision, upplevd dynamik med egna samplingar, latens och längre användning. Ingen Androidemulator eller fysisk enhet har använts.

<a id="accent-47"></a>

# Inför Preview 47 · Förstudie av Accent och dynamik i Autofill

[Rapport och lyssningsfrågor](docs/AMBR_AUTOFILL_ACCENT.md) · [Fristående lyssningsprov](tools/ambr_groove/accent/try.html) · [Mätvärden](tools/ambr_groove/accent/results.txt)

**Reproducera från projektroten** på Linux med g++ och C++17. Kör `sh tools/ambr_groove/accent/run.sh` för C++ och jämförelsen mot sparade värden. Lägg till `--web` för offlineprovet med Python 3, Playwright och Chromium. Underlaget är Preview 46 vid `e912586c8f`.

- **Godkänt i C++** på kopior av frasdata. Tre situationer med 528 inställningar var gav 1 584 fall. Med eget slag på 01 fanns minst två nya slag i 472 fall. Beat, Offbeat och 3+3+2 gav tillsammans minst ett val med kontrast i 325 av dem. Spread ensamt gav 468 och de fyra tillsammans 472. Kontrast betyder två olika nivåer på de nya slagen. Antalet mäter varken unika rytmer eller upplevt groove.
- **Godkänt i SampleVoice** med en isolerad impuls vid 44,1 och 48 kHz. Vid 50 % sänktes obetonade slag från 100 till 50, omkring 6 dB. Alla 12 827 kombinationer av nivå 1–127 och Amount 0–100 gav samma avrundning som Evolve Accent vid full verkan.
- **Godkänt i Chromium** med nätet avstängt. Alla 14 256 fördelningar stämde mot C++ inklusive Flat. Kontroller vid fem bredder från 320 till 768 pixlar, jämförelse med Flat, eget slag, X, Shuffle, WAV-inläsning och stopp gick igenom. Med tysta testfiler kontrollerades schemalagda tider, längder och nivåer under två takter vid byte från Beat till Offbeat.
- **Tidigare prov godkända.** Skripten `run.sh` i `tools/ambr_groove/patterns`, `reference` och `shift` gav förväntade resultat.
- **Öppen risk.** När sista tillagda nivån gick från 100 till 50 flaggade `RhythmReference::inheritsNext` en efterföljande not med tom volym och släppte igenom uttrycklig 73. Före integration behövs uppspelning över frasgränser, delade fraser och loopar samt kontroll att inget senare slag dämpas oavsiktligt.
- **Återstår.** Lyssna på egna samplingar och bedöm lägena. Studien omfattar inga ändringar i Androidappen, inget nytt APK-bygge, ingen fullständig testsvit och inga emulator- eller telefonprov. Ångring, sparning och jämförelse med Original i appen behöver provas vid implementation.

<a id="pattern-46"></a>

# Preview 46 · Shift, Grid och Euclidean i Pattern

[Telefonprov](docs/AMBR-Preview-46-Testlista.html) · [Spelguide](docs/AMBR_AUTOFILL.md#pattern-46) · [Bygge](BUILD.md#pattern-46) · [Begränsningar](KNOWN_ISSUES.md#pattern-46)

- **1 888 av 1 888 testfall godkända** på Linux med 144 127 515 kontroller. Inga fall hoppades över. Separat byggkatalog med `make -C tracker -f Makefile.test -j3 all` och `-std=c++17 -Wall -g0 -O1 -DTEST -DTEST_PORTMASTER_INPUT`. Stretch och Beads klarade minnesproven.
- Riktad körning `--test-case="Pattern *,Suggest rhythm*,Reference rhythm*"` gav 32 godkända fall med 45 167 kontroller. Sex nya fall provar alla förskjutningar, skydd, urval med luckor, ljudets spelfönster, förändring i en spelande loop och redigering via den simulerade pekytan.
- `sh tools/ambr_groove/shift/run.sh` jämför nu även den faktiska förslagskoden med referensberäkningen. Alla 448 val stämde, inklusive 752 640 kombinationer med två egna slag och X samt 60 928 delmarkeringar. För 800 ms på en upprepad takt vid 80 BPM gav tre slag på 1/8 varning 13 → 01. På 1/16 uteblev varningen. Även `patterns/run.sh` och `reference/run.sh` i samma verktygskatalog godkända.
- I renderat ljud gav 1/8 med tre slag, Shift +1, eget 01 och X07 anslag på 01, 02, 08 och 14. Original och återgång fungerade under uppspelning. Den provade takten efter Apply var identisk med förhandslyssningen.
- Simulerade pekytor vid 320, 360 och 540 × 800. Direktval, dragning, skydd mot oavsiktlig Apply, delad fras, känd och okänd taktskarv testade. Åtta kontroller i `bash scripts/test-touch-input.sh` och fyra Java-prov för ProjectReplace, WavTap, AudioImport och AudioExtract godkända.
- Offline i Chromium testades rytmprovet med 448 jämförelser samt checklistans nio rutor, anteckningar och återläsning. Inget vågrätt spill i listan på 320, 360, 390, 430 och 768 CSS-pixlar.
- Lokal Android ARM64-APK byggd. Paket, versionskod 131, startaktivitet, signatur v2/v3 och 16 KiB-justering verifierade. ZIP-integritet och identisk uppackad APK godkända. Ingen emulator, fysisk installation eller subjektiv lyssning genomförd.

<a id="shift-46"></a>

## Förstudie inför Preview 46 · Shift, Grid och Euclidean

[Rapport och källor](docs/AMBR_PATTERN_SHIFT.md) · [Resultat](tools/ambr_groove/shift/results.txt) · [Fristående jämförelse](tools/ambr_groove/shift/try.html)

Kontrollerna utgår från Preview 45, `9fa5d84d`. Kör från projektroten.

- `sh tools/ambr_groove/shift/run.sh` bygger C++17-provet med g++ och jämför med sparade resultat. Godkänt. Appens `Euclid::pulse` jämfördes med en oberoende beräkning av varje anslag. Preview 45:s Even gav samma placering i en tom 16-stegsfras för alla 16 tätheter. 448 kombinationer med 16 förskjutningar per Grid och Hits gav 243 olika målmasker. −8 och +8 är samma läge.
- Den fristående modellen kontrollerade 752 640 kombinationer med två egna slag och en annan rad med X samt 60 928 sammanhängande markeringar. En andra tillämpning gav inga extra slag. Jämförelse med Preview 45:s `RhythmSuggestions::rebuild` och `toggleRest` gav överensstämmelse för alla 8 400 prov med de fem fasta figurerna vid Shift 0. Urval och skydd injicerades som masker. Ingen ändring gjordes i riktiga projekt.
- `sh tools/ambr_groove/shift/run.sh --web` kräver Python med Playwright samt Chromium. Godkänt offline med sex val på 320, 360, 390, 430 och 768 CSS-pixlar. Alla 448 målmasker jämfördes med C++-provet. Provade även negativa förskjutningar, spärrat Grid, X, egen 01, 06–16, Original, nollställning, trasig fil, långt filnamn och stopp.
- Web Audio schemalade två tysta 800 ms WAV-filer vid 80 BPM. Vid byte från 1/8 till 1/16 kontrollerades 01, 07, 13 följt av 01, 07, 12 samt oförändrad fjärdedelspuls. Övergången 13 → 01 begränsade 800 ms till 750 ms i modellen. Appens `checkTails` provades separat med syntetiska längder. Resultat gäller beräkning och schemaläggning.
- Ingen ny APK, Androidemulator, fysisk enhet eller hörselbedömning. När telefonprov passar, använd en egen kopia med kort och långt ljud. Jämför Preview 45:s Original, Tresillo, Apply och Undo med utkastet på 1/8. Bedöm om förflyttning med ett steg och ändring av Grid är begripliga och värda platsen.

<a id="pattern-45"></a>

# Preview 45 · Pattern i Autofill

[Avkryssningsbar telefonlista](docs/AMBR-Preview-45-Testlista.html) · [Guide](docs/AMBR_AUTOFILL.md) · [Bygge](BUILD.md#pattern-45)

- **1 882 av 1 882 testfall godkända** på Linux med 144 124 193 kontroller, inga överhoppade fall. `make -C tracker -f Makefile.test -j3 all` kördes med separat byggkatalog och flaggorna `-std=c++17 -Wall -g0 -O1 -DTEST -DTEST_PORTMASTER_INPUT` i en kompletterande makefil. Stretch och Beads klarade livslängdsproven.
- Lokalt ARM64-bygge för Android 8 eller senare. Paketnamn, version, startaktivitet, menytexter, APK-signatur v2/v3 och `zipalign -c -P 16 4` verifierade. ZIP-arkivet klarade integritetsprovet och den uppackade APK:n var byteidentisk med bygget.
- Riktad körning med `--test-case="Pattern *,Suggest rhythm*,Reference rhythm*"` gav 26 godkända fall och 41 845 kontroller. Nio nya testfall omfattar bland annat alla 8 400 kombinationer av två egna slag, en spärrad plats och fem mönster. Exakta mål jämfördes med oberoende förväntade steg.
- Kontrollerat med simulerad pekyta på 320, 360 och 540 × 800. Delmarkering 06–16 behöll taktstarten. Även eget slag, X vid byte, utanför markering, Chop 128, skydd för FX, timing, EQ och Evolve, inaktuellt utkast, Cancel, Undo/Redo samt sparning och återläsning i CCT kontrollerades. Pattern avvisade 8, 32 och 128 steg samt Cycle 5 på 16 steg. Suggest rhythm förblev tillgängligt.
- Renderingen med två spår växlade Tresillo, Offbeat och Original i samma uppspelning. Efter Apply var ljuddata för den provade takten identiska med förhandslyssningen. `sh tools/ambr_groove/patterns/run.sh` och `sh tools/ambr_groove/reference/run.sh` godkända, inklusive 8 256 jämförelser av Even med Euclid och 1 820 referenser per läge för Between och With.
- Vid första samkörningen hade en pågående kompilering läst den äldre utformningen av `RhythmSuggestions`. Det gav avvikande värden och SIGFPE i `test_touch_batch.cpp`. Omkompilering av bara den filen med oförändrad källkod räckte för att alla elva berörda testfall skulle gå igenom. Sviten byggdes därefter om separat från en tom byggkatalog.
- Åtta kontroller genom `bash scripts/test-touch-input.sh` och fyra Java-prov för ProjectReplace, WavTap, AudioImport och AudioExtract godkända. Testlistan kontrollerades offline i Chromium på 320, 360, 390, 430 och 768 CSS-pixlar. Alla nio rutor, anteckningar och omladdning provades.
- Ingen emulator, fysisk Androidtelefon eller musikalisk lyssningsbedömning. Prova främst 01–04 på telefon, sedan Undo, projektkopia och hur längre samplingar klingar ut.

<a id="rhythm-patterns"></a>

## Förstudie inför Preview 45 · Mönster och rytm

[Studie](docs/AMBR_RHYTHM_PATTERNS.md) · [Lyssningsprov](tools/ambr_groove/patterns/listen.html) · [Förväntade resultat](tools/ambr_groove/patterns/results.txt)

- `sh tools/ambr_groove/patterns/run.sh` godkänt med g++ C++17 på Preview 44, `709f2994`. Even jämfördes med appens egen Euclid-funktion på 8 256 tomma sammanhängande markeringar med olika längd och antal slag. 707 264 rotationer kontrollerades. Dagens AccentGroups markerade 01, 07 och 13.
- Fristående modell av fasta målplatser med två skrivna slag och en spärrad plats på 16 steg. Sex mönster × 1 680 fall. Egna steg kvar, X tomt och samma resultat vid andra tillämpningen. Modellen mäter tillåtna placeringar. Den skriver inte till projekt.
- `python3 tools/ambr_groove/patterns/check.py` godkänt i Chromium med Playwright offline. HTML-innehållet kontrollerades på 320, 360, 390, 430 och 768 CSS-pixlar. Nio A/B-par, båda valen, anslagsrutor, lång filtext, trasig fil, tyst läge, två tysta WAV-filer och stopp. I prov 01 kontrollerades schemalagda Web Audio-anrop för 01, 07, 12 följt av 01, 07, 13 med stabil referens vid byte av varv.
- Befintligt referensprov med `sh tools/ambr_groove/reference/run.sh` godkänt igen. 1 820 fall per metod för Between och With samt 16 384 längdpar.
- Kvar att bedöma med egna ljud är musikalisk nytta, timing ut till högtalare, Androids filöppning, pekgester och ljudsvansar. Ingen ändring av Androidkod, APK eller projektformat. Inget nytt emulator- eller telefonprov.

<a id="reference-44"></a>

# Preview 44 · Between och With

[Testlista för telefon](docs/AMBR-Preview-44-Testlista.html) · [Guide](docs/AMBR_AUTOFILL.md) · [Bygge](BUILD.md#reference-44)

- **1 873 av 1 873 testfall godkända** på Linux med 144 114 226 kontroller. Hela `make -C tracker -f Makefile.test -j4 all` kördes med samma flaggor som för Preview 43. Stretch och Beads klarade separata livslängdsprov.
- Filtret `--test-case="Suggest rhythm*,Reference rhythm*"` gav 16 godkända fall med 31 873 kontroller. Där ingår nio nya fall för spårval, samtidiga anslag, luckor, ärvda parametrar, avbruten referens, gemensam fras, Cycle, andra Song-rader, högsta steget, ogiltiga ändringar och sammanhållen Undo/Redo. I det renderade tvåspårsprovet växlade Between, With och Original utan omstart. Topparna vid de fyra gemensamma anslagen fördubblades med With. Det bekräftade resultatet matchade förhandslyssningens PCM.
- `bash tools/ambr_groove/reference/run.sh` jämför nu även den faktiska appberäkningen med förstudien på varje steg. Godkänt för 1 820 referenser i vardera läget och 16 384 par av fraslängder med 16 avlästa steg per par. Även tidigare `bash tools/ambr_groove/run.sh` godkänt.
- Åtta lokala kontroller via `scripts/test-touch-input.sh` och fyra Java-prov för ProjectReplace, WavTap, AudioImport och AudioExtract godkända. Bygge för arm64-v8a, Android 8+, API 36, paketnamn, version, startaktivitet, nya menytexter, APK-signatur v2/v3 och `zipalign -c -P 16 4` verifierade. ZIP-arkivet klarade integritetsprov och uppackad APK var byteidentisk med bygget.
- Testlistan provades offline i Chromium på 320, 360, 390 och 430 CSS-pixlar. Alla nio rutor, anteckningar, omladdning och sidbredd godkända.
- Ingen Androidemulator eller fysisk telefon har använts. Testa installation, verkliga pekgester, uppspelning, projektkopia och musikalisk nytta med egna ljud.

<a id="autofill-reference"></a>

## Inför Preview 44 · Fristående försök med referensspår

[Förstudie](docs/AMBR_AUTOFILL_REFERENCE_STUDY.md) · [Förväntade resultat](tools/ambr_groove/reference/results.txt)

- Kör `bash tools/ambr_groove/reference/run.sh` från roten med g++ för C++17 och Node. Provet använder uppspelningskod från Preview 43 i en separat process. Det läser inga användarprojekt. Båda lägena för Chain och Pattern, en övergång i Song, avslutad loop, 8 mot 16 steg, Cycle 5 med och utan Continue samt 16 384 längdpar godkända.
- Jämför 1 820 referenser med förra modellen. Strikt Between gav noll sammanfallande tillägg och With gav 6 370 av 6 370 på rätt steg. Ytterligare 163 840 fall kontrollerar skydd och antal samt att en ökning behåller redan föreslagna slag.
- Skapa HTML-filen med `python3 -B tools/ambr_groove/reference/demo.py /tmp/ambr-reference`. Lägg till `--check` med Playwright och Chromium installerade. Offlineprov godkänt vid 320, 360, 390, 430 och 768 CSS-pixlar. Två tysta WAV-filer, ogiltig WAV, schemalagda anslag, ändring under uppspelning, tempobyte, egna slag, pauser, tom referens, Original och återställning kontrollerade. Provet mäter inga högtalare.
- Manuell kontroll med egna ljud. Välj With, ta bort 01 på T1 och kontrollera att T2 behåller 03 och 11. Skydda 07 på T2. Bara 09 och 12 ska tillkomma. Jämför med Between och Original och lyssna efter avklippta svansar. Ingen Androidversion har byggts eller provats för den här förstudien.

<a id="suggest-43"></a>

# Preview 43 · Autofill

[Telefonprov med nio moment](docs/AMBR-Preview-43-Testlista.html) · [Guide](docs/AMBR_AUTOFILL.md) · [Bygge](BUILD.md#suggest-43)

- **1 864 av 1 864 testfall godkända** på Linux med 144 107 096 kontroller. Hela `make -C tracker -f Makefile.test -j4 all` kördes med objekt i RAM, C++17, O1, g0 och testflaggorna TEST och TEST_PORTMASTER_INPUT. Stretch och Beads klarade separata livslängdsprov.
- Sju fall med filtret `--test-case="Suggest rhythm*"` klarade 24 743 kontroller. Placering, deduplicering, växling, Original, Cancel, inaktuellt utkast, manuell ifyllnad, Apply, Undo och Redo ingår. Alla längder 1–128, Cycle, sen sidväxling, Chop 128, nivåarv, effektsteg, Evolve, pauser, nominell utklingning och pekgeometri täcks.
- Ljudprovet körde två spår utan omstart och jämförde anslag med olika blockstorlekar. I Push sammanfaller två slag på 03. Första versionen av provet räknade samtidiga anslag som skilda tidpunkter. Korrigerat prov verifierar både tidpunkter och dubblerad toppnivå mot ett isolerat slag på 06. Uppspelningen av det bekräftade Answer-resultatet gav samma PCM som förhandslyssningen.
- Åtta lokala kontroller i `bash scripts/test-touch-input.sh` och fyra Java-prov för ProjectReplace, WavTap, AudioImport och AudioExtract godkända. Efter korrigering av JDK-sökvägen godkändes ARM64-paketering, versions- och aktivitetskontroll, signatur v2 och v3, `zipalign -c -P 16 4`, ZIP-test och bytejämförelse av uppackad APK. Biblioteket innehåller Preview 43 och Suggest rhythm.
- Testlistan provades offline i Chromium vid 320, 360, 390 och 430 CSS-pixlar. Alla nio rutor, lagring av kryss och anteckning vid omladdning samt sidbredd godkända.
- Androidemulator och fysisk telefon har inte använts. Återstår att installera, lyssna på egna samplingar i hela arrangemanget, bedöma reglage och svarstid samt spara och öppna en projektkopia på telefon.

<a id="groove-study"></a>

## Förstudie av Groove efter Preview 42

- [Studie och manuellt lyssningsprotokoll](docs/AMBR_GROOVE_STUDY.md) · [Referensresultat](tools/ambr_groove/results.txt). Linux, Preview 42 med commit `9d36d214`. Kör `bash tools/ambr_groove/run.sh` från roten med g++ för C++17 och Node. Jämför utfallet med referensfilen.
- Godkänt i det isolerade kodprovet. Swing, prioritetsordning, Cycle 5 Continue, befintlig Full hit, 12 fall av upptagna steg och avbruten källsökning. Modellen jämför 1 820 grunder och 1 001 placeringar, testar 16 384 spärrmasker och 2 048 slumptalsstarter. Dessa tester mäter placering och skydd, ingen musikalisk preferens.
- Generera fristående HTML och PDF med `python3 -B tools/ambr_groove/report.py /tmp/ambr-groove-report` med Pandoc, Playwright, Chromium och PyMuPDF. Kör från en tillfällig katalog med absolut sökväg till skriptet och `--inspect` för bildkontroller. `--quick` hoppar över ljudschemat. `--lab-only` bygger enbart provsidan utan artikel.
- Godkänt i Chromium med tysta WAV-buffertar. Fem bredder från 320 till 900 CSS-pixlar, två grunder, båda relationerna, fem anonyma alternativ och original med 56 kontrollerade startanrop vid 110 BPM. Röst, avslöjande och ny omgång provade. Kontroll av webbläsarens schemalagda tider, ingen mätning av faktisk ljudutgång.
- Återstår. Personlig lyssning med egna ljud, fysisk Androidtelefon, emulator och verkligt projekt. Vid eventuell appimplementation krävs tester av hela uppspelningskedjan, flertaktsförlopp, spår som tappar fas, tysta eller avstängda spår, rot- och chopval, långa svansar, ärvda parametrar, Undo, Cancel, sparning, stabilitet och belastning. Ingen appändring eller ny APK ingår.

<a id="connect-live-42"></a>

# Preview 42 · Connect

[Testlista](docs/AMBR-Preview-42-Testlista.html) · [Guide](docs/AMBR_EVOLVE.md#connect-live-42) · [Bygge](BUILD.md#connect-live-42)

- Hela `make -C tracker -f Makefile.test -j4` med objekt i RAM, C++17, O1, utan felsökningssymboler och med 64 MiB stack. **1 857 testfall och 144 082 353 kontroller godkända**. Stretch och Beads klarade separata livslängdsprov.
- Fem nya testfall för riktning, finstämning, lokala skalor, byte av tonval på två transponerade spår under uppspelning, Cancel, Apply, Steps, projektformat, ogiltiga värden samt utskrift av två takter. PCM från Print med Euclid, Ghost och Accent matchade liveuppspelningen med olika blockstorlekar. CCT 45 återlästes med två olika Scale-lägen. När den sista Connect-inställningen togs bort sparades exemplet med Accent i CCT 44.
- `bash tools/ambr_connect/run.sh` jämför nu även den nya appberäkningen med förstudien vid aktiverbar Connect. Samma 128 jämförelser och 576 kontexter som nedan. Åtta lokala kontroller via `scripts/test-touch-input.sh` och fyra Java-prov för projektbyte, WAV-val, import och WAV-huvud godkändes.
- ARM64-bygge, paketnamn, version, API, startaktivitet och Connect-texter i biblioteket kontrollerade. Efter ZIP-test och uppackning var APK:n identisk med originalet. Signatur v2 och v3 samt `zipalign -c -P 16 4` godkändes. Den fristående testlistan provades i Chromium med åtta kryssrutor, anteckningar, omladdning och ingen horisontell överrinning vid 320, 390, 591 och 1 024 bildpunkter.
- Kvar på fysisk telefon är installation, kontroll av pekytorna, lyssning med egna ljud, fördröjning vid växling, filhantering och längre uppspelning. Ingen Androidtelefon eller emulator har använts för denna kontroll.

<a id="connect-42"></a>

## Inför Preview 42 · Fristående Connect-prov

Kör `bash tools/ambr_connect/run.sh` med en C++17-kompilator. Ange en utdatakatalog som argument för att även generera och kontrollera HTML och PDF med Pandoc, Python, PyMuPDF, Playwright och Chromium. Rapporten använder stilen från Accent-studien.

- [Resultat](tools/ambr_connect/results.txt) för åtta toner i naturlig a-moll, alla 64 ordnade par och två startvärden. Första och sista tonen ligger på steg 01 och 05. Tonen på 03 ändrades i 12 av 24 fall med en enda mellanliggande skalton och 30 av 60 med större hopp. Vid samma eller intilliggande toner blev alla 44 oförändrade.
- 576 kombinationer med och utan spårkvantisering, fyra transponeringar, tre finstämningar, fyra intervall, tre rytmval och två startvärden. 16 steg × 193 tidpunkter per kombination. Oförändrade aktiva steg, instrument och nivåer med Ghost och Accent. Tonvalet för det simulerade frysta ögonblicket stämde. Separata kontroller av 18 avgränsningar, sista raden, Custom och snävt intervall.
- HTML jämfördes med C++ för alla 128 tonval. Kontroller vid 320, 390, 591 och 1 024 pixlars bredd. Felaktig fil, tyst WAV, båda lägenas uppspelningshastighet och avbrott vid tonbyte provades utan nätanrop. Tre PDF-sidor kontrollerades.
- Ingen APK eller Android-körning i förstudien. Kontroll av tonplan och schemaläggning ersätter inte lyssning. Samtidiga effekter, reell ljudlast, tidsordning vid kraftig Microtiming, sparning och Print behöver provas när en appversion finns.

<a id="accent-live-41"></a>

# Preview 41 · Accent i Evolve

[Telefonprov med kryssrutor](docs/AMBR-Preview-41-Testlista.html) · [Guide](docs/AMBR_EVOLVE.md#accent-live-41) · [Bygge](BUILD.md#accent-live-41)

- Den fullständiga Linux-körningen av `Makefile.test` med C++17, O1 och 64 MiB stack klarade **1 850 testfall och 144 080 385 kontroller**. Separata livslängdsprov för Stretch och Beads gick igenom.
- Två ytterligare tester lades till under körningen. Den ombyggda binären klarade alla **13 fall och 22 902 kontroller** med `--test-case='*Accent*'`. Urvalet överlappar den fullständiga körningen. De två nya proven kontrollerade byte av läge och Bypass under pågående uppspelning med återgång till sparat läge samt nivåer i WAV-export för enskilt spår. Ingen appkod ändrades mellan körningarna.
- Totalt elva nya fall i `tracker/tests/test_evolve.cpp` och `tracker/tests/test_touch_rhythm.cpp`. Mönster över 128 steg, urval, Cycle, Slice 128, nivå och återhämtning, Follow Velocity, Protect, Memory, Interaction, frysta kopior, Euclid med sent betonat slag, Ghost, Scale med och utan möjlig ton, Print med Mutation, CCT 43/44, ogiltiga lägen, pekytor, Steps, Apply och Cancel. Jämförelse av renderade sampel på värddatorn med olika blockstorlekar.
- `bash tools/ambr_accent/run.sh` klarade förstudiesiffrorna. `bash tools/ambr_theory/run.sh` bekräftade Euclid för 65 535 icke-tomma 16-stegsmönster. Åtta lokala kontroller i `scripts/test-touch-input.sh` och fyra Java-prov från Android-arbetsflödet passerade.
- Lokalt byggd APK för ARM64. Paket, version, API, startaktivitet, inbyggda texter och NDK-bibliotek kontrollerades. `apksigner` godkände v2 och v3. `zipalign -c -P 16 4` godkänd. Efter uppackning av ZIP kontrollerades APK-signatur, justering och båda filernas SHA-256. Testlistan klarade nio rutor, anteckning, simulerad lokal lagring och sidbredd i Chromium vid 320, 390, 591 och 1 024 bildpunkter.
- Kvar på telefon är installation, verklig pekskärm, upplevd dynamik, svaga Ghost-slag, snabba ändringar och längre lyssning. Ingen Androidtelefon eller emulator har använts.

<a id="accent-41"></a>

# Förstudie inför Preview 41 · Accent

[Rapport](docs/AMBR_ACCENT_41.md) · [Beräknade värden](tools/ambr_accent/results.txt)

- `bash tools/ambr_accent/run.sh` bygger en fristående C++17-kontroll mot Preview 40, commit `26aafaec`. Den jämför resultatet med sparade värden. `bash tools/ambr_accent/run.sh /sökväg/för/rapport` skapar också HTML, PDF och ZIP. Rapportsteget behöver Pandoc, Python 3, Playwright, Chromium i /usr/bin, PyMuPDF och ungefär 1 MB för leveransen. Körningen använde arbetsminne för temporära filer.
- Verifierat. 65 535 stegkombinationer per mönster, 8 256 inträden, 81 övergångar med Recovery och nio utan. 102 616 fall med simulerad gain-lagring inom 1/65 535 i absolut faktor. 11 805 jämförelser på aktiva positioner i åtta fall med AMBR:s verkliga funktioner för bland annat Humanize, Fill, Auto, Ghost, fryst tidsavläsning och urval. Separata kontroller av Slice 128, trasigt Slice-värde, ärvd nivå, FX, Cycle och bortvalt steg. Två inträdesregler simulerades vid en, fyra och åtta takter per riktning på raka steg. Se resultatfilen för antal påverkade anslag och största dämpning.
- HTML-innehållet provades i Chromium med 320, 390, 591 och 1 024 bildpunkters bredd. Direkt filnavigering blockerades i testmiljön, så verifieringen laddade innehållet i minnet. Alla 48 lägen för åtta fall, tre mönster och två förloppslägen stämde mot C++ för steg och faktor. Kontrollerna omfattade även Bypass, neutral kontrast, felaktig fil, ljudavkodning och start, automatisk rörelse och stopp med ett tyst WAV-prov. Inga nätanrop under provet. PDF kontrollerad med sex sidor. ZIP kontrollerad efter paketering.
- Ingen färdig testlåt, APK eller implementerad Accent i AMBR. Inget eget lyssningsomdöme, Androidprov, installerad emulator, mätning av faktisk ljudlatens eller prov av en integrerad Accent genom Freeze, Print, export eller filhantering. Ordinarie app och motor är oförändrade. De fullständiga testerna för Preview 40 står separat nedan.

<a id="euclid-40"></a>

# Preview 40 · Euclidean Rhythm

[Telefonprov med kryssrutor](docs/AMBR-Preview-40-Testlista.html) · [Guide](docs/AMBR_EVOLVE.md#euclid-40) · [Bygge](BUILD.md#euclid-40)

- Åtta nya testfall i `tracker/tests/test_evolve.cpp` och `tracker/tests/test_touch_rhythm.cpp` med filtret `--test-case='*Euclid*'`. Samtliga 39 720 kontroller godkända. Omfattar exakta och anpassade placeringar, manuell rotation, återgång till Current, urval, data på tysta rader, Cycle, 1–128 steg, Duration, Recovery, tillfälliga utkast, Cancel, Apply, Ghost, Existing, Scale, Mutation, Steps, kortare cykel, skärmbredder och CCT 42/43 med ogiltiga värden. Ljudprov på värddatorn jämför renderade sampel för Freeze, Save as Phrase och Print vid olika blockstorlekar.
- `bash tools/ambr_theory/run.sh` godkänd. Jämförelse med förstudien i JavaScript för alla 65 535 icke-tomma 16-stegsmönster med användbara slag och fria luckor. C++-motorns Auto matchar rotation, anpassning och ordningen för varje möjlig mängd extraslag. Av 425 986 mål med färre än 16 slag blev 139 763 exakta och 40 269 behöll Current. Siffrorna beskriver provmängden. Slumpmässiga musikprojekt och lyssningskvalitet har inte mätts.
- Hela Linux-sviten med Makefile.test, C++17, O1 och 64 MiB stack godkänd med 1 841 testfall och 144 063 678 kontroller. Stretch och Beads klarade separata livslängdsprov. Samtliga åtta kontroller i scripts/test-touch-input.sh samt fyra Java-kontroller från Android-arbetsflödet godkända lokalt.
- Lokal ARM64-APK, version 0.3.0-preview40, kod 125, minsta API 26 och mål 36. Biblioteket matchar NDK-resultatet byte för byte. apksigner godkände v2/v3 och zipalign 16 KiB. ZIP och APK kontrollerade efter uppackning. Kontrollsummor stämmer för både APK och HTML. Testlistan klarade nio rutor, anteckning och simulerad lokal lagring i Chromium med 320, 400, 591 och 1 024 bildpunkters bredd.
- Ingen telefon eller emulator har använts. Installation, fysisk pekskärm, upplevd rytm och ljud under långa sessioner samt snabba ändringar på Android återstår.

<a id="fill-steps-39"></a>

# Preview 39 · Steps i Fill

[Checklista på telefon](docs/AMBR-Preview-39-Testlista.html) · [Guide](docs/AMBR_EVOLVE.md#fill-steps-39) · [Bygge](BUILD.md#fill-steps-39)

- Fyra nya testfall i `tracker/tests/test_touch_rhythm.cpp` körs med filtret `--test-case='Fill Steps*'`. Alla 642 kontroller godkända. De provar utkast, orörda frasdata och räknare för publicering och historik, Repeat, Existing, Mutation, fryst kopia, nivå, Scale med och utan grundton, Relative, transponering, Bypass, Cycle, timing, markering, chop 128 och rullning till rad 128 vid fyra skärmhöjder.
- Linux med Makefile.test, C++17, O1 och 64 MiB stack. Hela sviten godkänd med 1 833 testfall och 144 023 958 kontroller. Stretch och Beads klarade separata livslängdsprov. En första isolerad körning saknade testfilen i tools/chip_banks och fick två DX7-fel. När projektets befintliga testdata lagts i rätt relativ sökväg klarade alla 13 DX7-prov och hela omkörningen testerna.
- Alla åtta program i scripts/test-touch-input.sh samt fyra Java-kontroller för projektbyte, WAV-val, ljudimport och WAV-huvud godkända lokalt. Testerna använder bland annat simulerade enheter och filhantering.
- Lokal ARM64-APK, version 0.3.0-preview39, kod 124, minsta API 26 och mål 36. Biblioteket i APK jämfördes byte för byte med NDK-resultatet. apksigner verifierade v2/v3 och zipalign godkände 16 KiB. ZIP testades, packades upp och kontrollerades på nytt inklusive SHA-256 för APK och HTML. Testlistan kördes i Chromium med 320, 390, 591 och 1 024 bildpunkters bredd, nio kryssrutor och anteckning i simulerad lokal lagring.
- Ingen telefon eller emulator har använts. Faktisk installation, läsbarhet, rullning med fingret och ostörd uppspelning under längre tid på Android återstår. Bygget i ZIP är lokalt.

<a id="evolve-design"></a>

# Förstudie efter 38a · Design och arkitektur för Evolve

[Rapport](docs/AMBR_EVOLVE_DESIGN.md) · [Fristående C++-prov](tools/ambr_evolve_design/study.cpp) · [Mätvärden](tools/ambr_evolve_design/results.txt) · [Underlag till skissen](tools/ambr_evolve_design/cases.txt)

- Kör `sh tools/ambr_evolve_design/run.sh` från projektroten på Linux med g++ för C++17. Testet jämför redigerarens utkast med planeringen i 7b58d684 genom anrop direkt till befintlig kod. Det kombinerar fem fall, åtta mål, 21 tidpunkter och 16 steg. Ingen ljudström öppnas.
- 13 440 jämförda radbeslut överensstämde för en separat läsplan med utkastets faktiska begränsningar. Bypass undertryckte extraslagen. 2 680 aktiva extraslag bevarade not, volym och intervall vid fryst tid. Av 670 aktiva Existing-fall med Mutation skulle en naiv läsning från Repeat ha valt fel givare i 665 fall och direkt användning av editorns breda alternativlista i 90 fall. Detta gäller den föreslagna vyn.
- `cases.txt` har en rad per fall, tid och position i demonstrationsurvalet. Kolumnerna anger fall 0–4, tick, steg, prioritet, faktisk givarrad i planen, ljudidentitet (chop eller MIDI 45), cent, nivå på extraslag, sparad timing och Repeat-ankare. Steg, givare och ankare är ettbaserade med 0 för saknat värde.
- Kör `python3 tools/ambr_evolve_design/report.py studie.html` med Pandoc, sedan `python3 tools/ambr_evolve_design/verify.py studie.html` med Playwright, Chromium i /usr/bin och PyMuPDF. Testat i minnet vid 320×568, 390×844, 720×960 och 1 024×900 CSS-pixlar. Kontrollerna omfattar bland annat källbyte på 03, timingdata, okänd grundton, scrollning till sista raden, återkomst, aktiva extraslag, tryckytor och en PDF på 12 sidor.
- Ingen ny Androidversion, emulering, ljudrendering, mätning på fysisk telefon eller fullständig regression i detta uppdrag. Återstående prov för 38a kvarstår.

<a id="music-theory"></a>

# Förstudie efter 38a · Musikteori

[Beslut och avgränsning](docs/AMBR_MUSIC_THEORY.md) · [Körning](tools/ambr_theory/run.sh) · [Resultat](tools/ambr_theory/results.txt)

- Referens 7b58d684. Kör `sh tools/ambr_theory/run.sh` från projektroten med g++ för C++17 och modern Node.js på Linux. Programmet bygger ett separat prov av Fill och Scale mot projektkoden. Det skriver enbart till en ny tillfällig katalog och standardströmmarna.
- Godkänt i provet. Alla 65 535 icke-tomma grundmönster med giltiga källor över 16 helt markerade steg gav samma rang och källrad i C++ och modellen. Kontroller även med 1 och 128 steg, Cycle, timing på tom rad, bruten markering, Near, Wide och saknad grundton.
- I modellen prövades 425 986 mål med extraslag och kvarvarande pauser. 139 763 kunde göras exakta med rotation. 40 269 anpassningar gav ojämnare slutavstånd än nuvarande Fill. Reservregeln behöll då Fill. Mellanlägen kan fortfarande bli ojämnare. Separata kontroller av pulser, stegavstånd och övergångar beskrivs i rapporten.
- Skapa ett lokalt läsexemplar med `python3 tools/ambr_theory/report.py studie.html` och Pandoc. `python3 tools/ambr_theory/verify_report.py studie.html` använder Playwright, Chromium i /usr/bin, PyMuPDF och skriver studie.pdf. Kontroll av webbinnehåll i minnet vid 320, 390, 720 och 1 024 bildpunkter samt PDF med 15 sidor.
- Ingen ny Androidversion. Inga ljudprov, genomspelningar av testlåtar, mätningar på telefon, emulatortester eller fullständiga regressionstester i denna förstudie.

<a id="step-38a"></a>

# AMBR 0.3.0 Preview 38a · Step Editor

[Telefonprov med nio kryssrutor](docs/AMBR-Preview-38a-Testlista.html) · [Tre belastningsprov](tools/ambr_stability/preview38a.txt) · [Tidigare mätning](tools/ambr_stability/preview38_analysis.txt)

- I en tillfällig Linuxkopia med CLAP-huvudfiler och byggkommandona i avsnittet nedan godkändes samtliga 1 829 aktiva testfall, totalt 144 023 344 kontroller. Ett riktat urval före helkörningen omfattade 19 fall och 1 765 kontroller. Stretch och Beads klarade separata livslängdsprov. Samtliga sju grupper i test-touch-input.sh och de fyra Java-kontrollerna ProjectReplace, WavTap, AudioImport och AudioExtract godkändes med simulerade indata.
- Separat prov med audit review38. Vid 80 BPM gick ±187,5 och ±375 ms till ±212,5 och ±400 ms vid 25 ms drag utåt. ±750 ms låg kvar vid gränsen. Återgång och sifferinmatning bevarade alla sex startvärden. Sex projekt med 128 utskrivna tider vardera sparades och lästes tillbaka utan avvikelse. Steg 128 provades även med ändrat tempo, Undo och Redo i separata fall.
- Böjda scrollgester över noter på 320, 360, 720 och 1 080 bildpunkters bredd flyttade vyn sex rader utan skrivning. Avsiktliga drag flyttade slaget cirka 50 ms. Avbrutna drag skrev inget. Kontroll av enhetsbyte visade +4 ticks för +125 ms och Mixed för +125 och −62,5 ms. Tio oförändrade avslut via Tools begärde noll hela projektuppdateringar jämfört med tio tidigare.
- Vid 8 kHz, 80 BPM och 117 eller 250 ramar per block gav +2 ticks 500 ramar senare anslag med fem, sex och sju ticks per steg. Sparade ms fick genomslag endast vid sex. Två spår som spelade samma fras efter olika hastighetskommandon fick olika stöd för ms. Separata kontroller av växlande groove och avbruten sifferinmatning. I jämförelsen med 40 påtvingade projektuppdateringar var alla 1 920 000 kanalvärden identiska och de följda Drift-, Age- och Evolve-värdena lika.
- Cancel före ordinarie tid gav anslag på ram 9 000 och 33 000. Efter ordinarie tid hördes redan köat anslag på 10 000 och nästa på 33 000. Done behöll förskjutningen till 10 000 och 34 000 i båda fallen. Vid 12,5 ms mellan två anslag inom samma tick var det andra fortfarande 10 ms sent. Se [kända gränsfall](KNOWN_ISSUES.md).
- Tre isolerade Linuxkörningar med åtta spår, 48 kHz och tolv minuters sammanlagd ljudtid. Ingen avvisad köuppdatering och inga anrop till de övervakade allokeringsfunktionerna under rendering. CPU-tid för ljud på en kärna var 5,45–5,79 % vid 128 ramar, 5,04–5,28 % vid 256 och 5,10–5,48 % vid 512. Över tidsbudgeten hamnade 59 av 67 500, 25 av 67 500 respektive 5 av 16 875 block räknat i väggtid. Vid 256 ramar var medianen på ljudsidan 0,27–0,28 ms vid frasuppdatering och 1,04–1,16 ms vid hel projektuppdatering. Vinsten är färre uppdateringar vid läsning. Ingen generell prestandavinst kan utläsas.
- Efter de utökade förproven låg testprocessens fysiska minnesanvändning på omkring 190 MiB. Med samma 38a-kod och tidigare förprov utan sharedClock och Done låg den åter på 148–149 MiB. Mängden ökade med högst 12 KiB mellan start och slut inom respektive delprov. Hela testprocessens minne är känsligt för vilka prov som redan körts och anger inte appens minnesbehov. StepEditor upptog fortfarande 11 184 byte på värddatorn.
- ARM64 byggdes lokalt, versionskod 123. apksigner godkände v2/v3 och zipalign kontrollerade justering för 16 KiB. Det inpackade biblioteket var identiskt med det byggda. ZIP, APK och HTML verifierades med SHA-256. Testlistan provades i Chromium med 320, 390, 591 och 1 024 bildpunkters bredd, inklusive nio kryssrutor, fritext och återläsning med simulerad lagring. Direkt öppning av file-URL spärrades i miljön. Webbläsaren fick därför HTML-innehållet i minnet. På telefon beror sparandet på webbläsarens stöd för lokala filer.
- Inget GitHub Actions-bygge, ingen Androidemulator och ingen fysisk telefon användes för dessa prov. Installation, känslighet vid verkliga fingerrörelser, läsbarhet och ljud under längre uppspelning återstår att kontrollera.

<a id="study38"></a>

# Stabiliseringsanalys inför 38a

[Analys och testmatris](docs/AMBR_STABILITY_PREVIEW38.md) · [Mätvärden för tre körningar](tools/ambr_stability/preview38_analysis.txt) · [Källkod för provet](tools/ambr_stability/preview38_check.inc)

- Appkod från 972750b2. Hela Linuxsviten med 1 823 fall och 144 022 997 kontroller godkänd, inklusive de tre fall som tillkom efter tidigare helkörning. Separata livslängdsprov för Stretch och Beads godkända.
- I en tillfällig kopia med CLAP-huvudfiler, kör `ulimit -s 65536`, sedan `make -C tracker -j3 -f ../tools/ambr_stability/audit.mk 'CFLAGS=-std=c++17 -O2 -g0 -DTEST -DTEST_PORTMASTER_INPUT' 'LDFLAGS=-lm -pthread -s' audit` och `make -C tracker -j3 -f Makefile.test`. Den andra byggningen återanvänder motorns optimerade objekt. En första byggstart i källarkivet saknade CLAP. Den lokala kopian av submodulens include-katalog lades till.
- De nya mätningarna kördes separat tre gånger med motsvarande optimerade objekt efter helkörningen. `bash tools/ambr_stability/run.sh review38` skapar en isolerad byggkatalog. Körningen skriver ut observationer även för kända problem. De ingår inte i antalet godkända testfall. Android och hörbara störningar på fysisk enhet återstår att kontrollera.

<a id="step-38"></a>

# Preview 38 · Step Editor

[Interaktiv testlista](docs/AMBR-Preview-38-Testlista.html) · [Spelguide](docs/AMBR_EVOLVE.md#step-38) · [Bygge](BUILD.md)

- Linux x86-64 med `ulimit -s 65536` och `make -C tracker -j4 -f Makefile.test`. Den fullständiga körningen godkände 1 820 av 1 820 fall med 144 021 790 kontroller samt separata Stretch- och Beads-prov. Efter justeringar av panelen, Mixed och tre ytterligare testfall kördes alla fyra berörda testfiler på nytt. 249 av 249 godkända med 646 226 kontroller. Den sista binären innehåller 1 823 fall. Ingen andra helkörning.
- I tracker efter kompilering, kör `build/tests/run_tests '--test-case=Step Editor*'` eller `build/tests/run_tests '--source-file=*test_touch_rhythm.cpp,*test_touch_grid.cpp,*test_touch_phrase_cursor.cpp,*test_evolve.cpp'`. De sex Step Editor-proven innehåller 1 268 kontroller. De omfattar bland annat skilda rörelseriktningar, avbrott, rad 128, värdeinmatning, byte av rad, markering, gemensam Undo och Redo samt Print → ändra två rader → spara → ladda. Övriga steg i de fyra takterna behöll sina värden.
- Ljudprov på värddatorn med fyra korta testsignaler och 8 000 Hz. Medan transporten gick flyttades två anslag −45,875 ms respektive +71,375 ms (−367 och +571 ljudprover). De andra två behöll sina tider och alla fyra återgick efter att originalet publicerats igen.
- Det första gränsprovet använde ett antal ramar i ett normaliserat slutfält. Efter rättning av provet fick ett ljud på 90 ms högst 22,5 ms startförskjutning. Layoutkontrollen uppdaterades för Edit och Cancel på samma rad. `bash scripts/test-touch-input.sh` godkänt inklusive träffytor vid flera skärmstorlekar. Java-kontroller av ProjectReplace, WavTap, AudioImport och AudioExtract godkända.
- Lokalt Androidbygge för ARM64, versionskod 122. Verifierad signatur v2/v3 och 16 KiB-justering. Biblioteket i APK:n är identiskt med det byggda. ZIP och båda filernas SHA-256 verifierade. Testlistan kontrollerad i Chromium vid 320, 390, 591 och 1 024 bildpunkters bredd. GitHub Actions har inte körts för denna version.
- Återstår på Android. Installera separat, prova de nio punkterna med en egen sampling och kontrollera läsbarhet, vanliga tryck, dubbla tryck, scrollning, timing, fördröjning och ljudavbrott. Ingen körning på fysisk telefon eller Androidemulator.

<a id="print-37"></a>

# Preview 37 · Print to Phrase

[Interaktiv testlista](docs/AMBR-Preview-37-Testlista.html) · [Spelguide](docs/AMBR_EVOLVE.md#print-37) · [Bygge](BUILD.md)

**Linux och kompilering för Android.** Använd `make -C tracker -f Makefile.test -j4` från roten. För omkörning av endast Print efter kompilering, gå till tracker och kör `ulimit -s 65536` och `build/tests/run_tests '--test-case=Print*'`. Tillfälliga kopior av testträdet måste också innehålla tools/chip_banks för DX7-proven.

- Slutkörning med Makefile.test på Linux x86-64. 1 817 av 1 817 testfall godkända, 144 021 731 kontroller och inga överhoppade fall i testprogrammet. Separata livslängdsprov för Stretch och Beads gick igenom. Den första omgången saknade DX7-fixturen i den tillfälliga kopian. Båda berörda proven gick igenom separat och i slutomgången efter att tools-katalogen tagits med.
- Nio riktade Print-prov godkända, 9 493 kontroller. Alla fyra längder, ny takt, stopp, avbrott, frasbyte, förhandslyssning, separat kopia av delad Chain, Undo och Redo. Simulerat pekflöde från parameter till en ny fras med 64 steg.
- Kontroller av Cycle, vilande slag, mikroförskjutningar på båda sidor om taktgränsen, Memory, Sample Start, Pitch, velocity och sparat projekt. Ett prov med Scale, Fill och Mutation gav exakt samma ljudprovsdata under inspelning som i kontrollen och vid uppspelning av den sparade kopian. Det resultatet gäller det testfallet.
- Pektester via scripts/test-touch-input.sh och de fyra Java-proven för projektbyte, WAV-val, avbrytbar ljudimport och extraheringens WAV-huvud godkända. Byggd ARM64-APK, verifierade signaturer, versionsnummer och justering. Filinnehåll och kontrollsummor i ZIP kontrollerade.
- Testlistans kryssrutor och anteckningsfält fungerade i Chromium vid 320, 390, 591 och 1 024 bildpunkters bredd. Automatisk lagring mellan besök i telefonens egen filvisare är inte verifierad.

**Telefon och emulator återstår.** Börja med prov 01–04 på ett kort ljud från den egna samlingen. Fortsätt med avbrott, delad fras, spelande transport, Fill och återöppning. Notera eventuella ljudavbrott vid växlingen till kopian.

<a id="preview-36a"></a>

# Preview 36a · Evolve

[Guide](docs/AMBR_EVOLVE.md#evolve-36a) · [Reproduktion och tidigare mätningar](#evolve-review36)

[Installationsanvisning](BUILD.md) · [Jämförelser och mätvärden](tools/ambr_stability/preview36a.txt)

## Bygge och automatiserade prov

- Lokal körning av Makefile.test på Linux och [GitHubs CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/52090624181) för [2e523a88](https://github.com/svensalih/Choochoo-Touch/commit/2e523a88a71b5eb26a7c573aa8ea4f8a35cb3ba7) godkände vardera 1 808 testfall med 144 010 726 kontroller. Inga fall hoppades över. Både Stretch och Beads klarade minnesproven. Webbkontrollerna i CI godkändes.
- [GitHub Actions för Android](https://github.com/svensalih/Choochoo-Touch/actions/runs/52090624192) byggde och laddade upp AMBR-0.3.0-preview36a-arm64. Pekproven och kontrollerna för projektbyte, WAV-val, ljudimport och WAV-huvud godkändes. Värdtesterna efter Androidbygget godkände samtliga 1 808 testfall med 144 010 728 kontroller, inga överhoppade fall samt godkända minnesprov för Stretch och Beads. ZIP-länken i BUILD.md gäller det separat testsignerade lokala bygget.

## Vad som provats

- Tolv riktade prov av redigering och ljudmotor godkändes på Linux. Sju nya fall omfattar bland annat upprepade växlingar mellan Freeze och Unfreeze, Apply och Cancel, spår som tillfälligt byter fras, Stop och Play, Memory, spelarens undantag för ärvda noter, Protect, Cycle samt Pitch vid spårbyte. Det nya testet för Protect behövde först öppna detaljvyn via Activity, precis som i appen. Det korrigerade provet gick igenom.
- Samtliga åtta jämförelser av **Freeze → Unfreeze → Cancel** gav samma tickvärden och identiskt ljud nästa hela takt som kontrollen. I fallet med delad fras var tiderna 264 respektive 168 tick efter Cancel. Före rättningen var båda 192.
- Sex jämförelser av **Rest** med och utan Save as Phrase. Med helt angiven not på 09 var 05 tyst. När 09 ärvde instrument eller volym lät 05 precis som i Preview 36, nu utan det missvisande x eller Rest. Även kopian stämde. **Pitch** vid byte från T1 till T2 gav samma markering som när T2 öppnades direkt. De kopierade värdena var −100 och 0 cent.
- **128 ljudjämförelser** för Repeat, Existing, Scale och Thin. Inga avvikelser mellan ljudblock om 117 och 512 ramar vid 8 kHz. Den största absoluta skillnaden mellan Freeze och kopia var 0,00000108, under toleransen 0,00002. Nio sparningar och återöppningar från CCT 38 via 42 tillbaka till 38 gav samma kontrollerade inställningar och radvärden. Chop 128 behöll sin tid.
- **Memory, Healing och Interaction** gav samma mätvärden som i analysen av 36. Åttaspårsprovet vid 48 kHz hittade inga avvikelser mellan blockstorlekar i 3 840 000 ljudvärden och 320 statusavläsningar. Sample Start behöll fyra utsnitt efter sparning. Beat-markören försvann och återkom som väntat vid 150 → 80 → 180 BPM.
- **Testpaketet** verifierades med apksigner (v2 och v3), zipalign (16 KB), aapt och kontroll av inbäddat ARM64-bibliotek. Direktlänken gav HTTP 200 och 25 083 876 byte. Hela filen var identisk med den lokala ZIP-filen. Offlineprovet av testlistan i Chromium omfattade 320, 390 och 591 pixlars bredd. Alla tio kryss, räknaren, återläsning, anteckningar och nollställning fungerade med lokal lagring tillgänglig.

Kör om med kommandona för review36 nedan. Mätvärdena gäller datorns ljudmotor och har jämförts separat från provprogrammens returkoder.

## Tidsmarginal vid åtta spår

Linux, åtta spår, 128 steg, 180 BPM, 48 kHz. En buffert på 256 ramar har 5,33 ms på sig. Varje omgång omfattade 67 500 buffertar, 7 500 redigeringar och sex körningar. I det första provet av 36a pågick även värdtesterna. Därefter kördes samma belastning växelvis med 36a och en ombyggd 36 från 10b8c437, utan andra egna ljudprov. Samma kompilator och optimering användes. Det ombyggda jämförelseprogrammet återskapade även samtliga tidigare mätvärden i review36, inklusive de tre felen.

| Version och körning | Över 5,33 ms i väggtid | Över 5,33 ms i ljudtrådens CPU-tid | Därav vid redigering |
|---|---:|---:|---:|
| 36a med parallella värdprov | 19 | 12 | 2 |
| 36a separat 1 | 20 | 20 | 4 |
| 36 separat 1 | 23 | 21 | 6 |
| 36a separat 2 | 32 | 32 | 7 |
| 36 separat 2 | 11 | 11 | 2 |

Båda versionerna hade enstaka tidsöverskridanden även utan redigering. 36a hade fler totalt i de separata omgångarna, 52 av 135 000 buffertar mot 34 av 135 000 i väggtid. Skillnaden växlade riktning. Två omgångar räcker inte för att avgöra om ändringen har påverkat latenstopparna. Den 99:e percentilen för ljudtrådens CPU-tid var högst 0,91 ms i samtliga körningar. Mätningen registrerade inga allokeringar eller frigöringar under rendering. Kontrollera längre uppspelning med egna ljud på telefon, särskilt vid redigering. Ingen mätning av faktisk ljudutgång eller latens på Android har gjorts.

## På telefon

Telefonprov återstår. Använd en kopia av ett eget projekt och följ [kontrollpunkterna i analysen](docs/AMBR_STABILITY_PREVIEW36.md#när-du-har-tid-att-testa). Jämför särskilt Cancel med Apply och lyssna på en kopia gjord med Save as Phrase.

<a id="evolve-review36"></a>

# Evolve · stabiliseringsanalys efter Preview 36

[Analys och telefonprov](docs/AMBR_STABILITY_PREVIEW36.md) · [Rådata](tools/ambr_stability/preview36_analysis.txt)

Värdprov på Linux, GCC 14.2.0. Samma appkod som aed2d418. För att köra om urvalet, använd en ren testkatalog, initierad CLAP-källkod och en värd med C++17. Följande körs från projektroten.

```sh
(
  cd tracker
  ulimit -s 65536
  make -f Makefile.test -j3 build
  build/tests/run_tests --test-case='*Evolve*,*Memory*,*Interaction*,*Fill*,*Existing*,*Mutation*,*Scale*,*Drift*'
)
bash tools/ambr_stability/run.sh review36
bash tools/ambr_stability/run.sh review25
bash tools/ambr_stability/run.sh review31
```

- 287 av 287 utvalda fall godkända med 4 405 088 kontroller. Övriga 1 514 fall låg utanför filtret. Den lokala körningen använde separat BUILD_DIR, -g0 och -w. [Hela sviten](#preview-36) kördes när appen byggdes.
- review36 använder 8 kHz, 80 BPM och syntetiska numeriska data. Körningen skriver observationer även vid avvikelser. Avslutskoden avser provets förutsättningar och uttryckliga kontroller. Läs särskilt unfreeze, rest och pitch mark. Jämför tider och pcm_delta efter Cancel. För Rest ska peak05 vara noll vid verklig vila. För Pitch ska switched_t2 överensstämma med fresh_t2.
- I kopieprovet anger bitarna 1, 2, 4, 8 och 16 i kombinationsnumret Velocity med Memory, Timing, Pitch med Sample Start, Cycle med Swing respektive Drift. Varje läge provas i 32 kombinationer med två takter per rendering. Blockstorlekarna är 117 och 512 ljudramar. mask markerar kombinationer med ljudavvikelse större än 0,00002 vid omvandling. Ingen kombination översteg gränsen.
- CCT 38 → 42 → 38 avser nio nygenererade filer med 128 steg, öppnade i samma motorversion. Avser de jämförda fälten i provet. review25 och review31 kördes två gånger vardera vid 48 kHz. Kör isolerat vid nya tidsmätningar. Under första omgången kördes periodvis ett annat prov på samma dator. Andra omgången kördes utan andra egna ljudprov.
- Inget nytt Androidbygge, emulatorprov eller telefonprov. Återstående verifiering och förslag till acceptanskriterier finns i analysen.

<a id="preview-36"></a>

# Preview 36 · Scale

[Guide](docs/AMBR_EVOLVE.md#scale-36) · [Förstudie](#preview-36-study)

- GitHubs [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/52037185139) för [aed2d418](https://github.com/svensalih/Choochoo-Touch/commit/aed2d4188f713aece0e0f32a7c1775ef831ac2d7) godkände samtliga 1 801 fall med 144 009 689 kontroller. Även webbkontrollerna godkändes.
- [GitHub Actions för Android](https://github.com/svensalih/Choochoo-Touch/actions/runs/52037185121) byggde och laddade upp AMBR-0.3.0-preview36-arm64. Värdtesterna efter Androidbygget godkände samtliga 1 801 fall med 144 009 683 kontroller. Den direkta ZIP-länken gäller ett lokalt bygge av samma källkod med egen testsignatur.
- På Linux med C++17, -O0, -g0, TEST och TEST_PORTMASTER_INPUT godkändes samtliga 1 801 fall med 144 009 706 kontroller. Ingen av de tre körningarna hoppade över några fall. Stretch och Beads klarade minnesproven i samtliga körningar.
- Separat belastningsprov på Linux med åtta spår, Scale och Mutation. Vid både 44,1 och 48 kHz gav 16 takter identiskt ljud med block om 117 respektive 512 ljudramar. Mutation gav mätbart andra ljudvärden även när Chain började om. Under 128 ändringar i förhandslyssning och 128 projektuppdateringar registrerades inga C++-anrop till `new` eller `delete` under rendering. Mätningen avser dessa anrop i värdprovet.
- [ZIP med APK och testlista](BUILD.md) hämtades från GitHub och packades upp för jämförelse. Båda filerna var identiska med originalen. APK för ARM64 klarade signaturkontroll (v2 och v3) och zipalign med 16 KiB. Den kryssbara HTML-listan provades vid 320, 390 och 591 pixlars bredd i Chromium, inklusive omladdning med simulerad lagring och nollställning av kryss med bevarade anteckningar.
- Riktade värdprov på Linux. 56 av 56 fall godkända med 111 385 kontroller. Filter `Scale Fill*,Mutation*,Existing*,Fill*,Evolve Activity*`. Omfattar WAV, separata spår, live mot fryst kopia, två samtidiga spår, transponering, kvantisering, finstämning, nyckelbyte, Cycle, 128 steg, chop 128, Swing, Drift, Pitch, Relative, Cancel, Undo och Redo.
- CCT 42 med lokalt val utan aktiv Pitch, alla intervall, blandade fraser, felaktiga fält och återgång till 41. Den första versionen av läsaren använde ensiffrig inläsning. Den korrigerade versionen provar också 12. Pekproven uppdaterades för fyra källceller inklusive Remove och tillgänglig Scale även vid en enda källa. Fristående fras utan Chain fick fel transponeringsvärde i redigeraren och använder nu noll.
- Den integrerade koden jämfördes med studien i 24 192 konfigurationer med Near och Wide. Samma tonalternativ och utfall med fyra luckor vid sju tidpunkter. Kör `make -C tracker -f Makefile.test -f ../tools/ambr_scale_study/study.mk -j2 scale-study`. Avser enhetliga källor. Blandade giltiga och ogiltiga källor behåller inbördes prioritet från Repeat i appen.
- Simulerade pekprov vid 320, 390, 591 och 1 080 pixlar, skriptet test-touch-input, fyra Java-körningar och fyra lagringstester godkända. Inget prov på Androidemulator eller fysisk telefon har gjorts. Lyssning, installation, verklig latens och längre projekt på telefon återstår.

<a id="preview-36-study"></a>

# Förstudie inför Preview 36 · Scale

[Förslag och analys](docs/AMBR_EVOLVE_SCALE.md) · [Mätvärden](tools/ambr_scale_study/results.txt) · [PDF och mobilmodell](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview36-study-zip/AMBR-Preview-36-Forstudie.zip)

**Underlag.** Linux, C++17, -O0, -g0, TEST och TEST_PORTMASTER_INPUT med värdobjekt från Preview 35, a63884bd. Inga ändringar i produktionskod. Som referens matchade Preview 35 och Mutation-studien fortfarande varandra i 18 624 konfigurationer och 2 869 785 kontroller av luckor. Ingen ny fullständig körning av appens testsvit.

| Prov | Resultat i det fristående försöket |
|---|---|
| Tonart | 12 grundtoner × 7 skalor inklusive en Custom × 4 instrumenttoner × 3 transponeringar × 3 finstämningar × 4 omfång × 2 kvantiseringslägen gav 24 192 fall. En separat sökning genom tonerna bekräftade 23 496 med minst en ny ton och 696 utan. Inget av 630 912 kontrollerade intervall låg utanför skalan eller omfånget. Flera fall delar samma intervall. |
| Jämförelse | Att välja nästa tillåtna not enbart efter trackerns notnamn gav fel tonklass i 1 392 av 3 984 aktiva fall utan finstämning eller kvantisering. Samma inställning av grundton prövas vid flera omfång. Avser dessa valda fall, ingen uppskattning av andelen i riktiga låtar. |
| Near och Wide | Förstavalets medelavstånd från källan blev 164,18 respektive 565,92 cent i fallen med alternativ. Wide var aldrig närmare på samma sida i motsvarande prov. |
| Urval | Kontroller av frasens undantag med avstängd Pitch, Free, Custom, okänd Root Note, ogiltig transponering, ärvda värden, FX, Cycle, luckor, 128 steg och enskild markering. Relativt läge behöll SLI och not med 4, 8, 16, 32, 64 och 128 chops. |
| Tid och styrka | Den befintliga klockan för Mutation provades med 1–4 byten, tillhörande intervall 1/2/4/8 takter och fem Return-värden. Exakt begärt antal byten vid gränserna i provfrasen. Fryst tid gav samma ton efter tidshopp. Bypass, Recovery, Ghost Notes 25 % och tomma originalceller kontrollerades. |
| Separat ljudprov | Ett beslut skrevs som en testcell med +200 cent och renderades i den befintliga värdmotorn vid 8 kHz, både för en vanlig sampling och för chop 128. Ljudet skilde sig från 0 cent och blev identiskt vid blockstorlek 117 och 512. Testet avser en redan utskriven rad och ett syntetiskt testvärde. Det kontrollerar varken den nya livevägen eller uppmätt frekvens på en telefon. |
| Mobilmodell | 6 240 takter med fyra tonbeslut jämfördes i båda modellerna. 24 960 överensstämmande värden inklusive tomma utfall. Chromium offline, simulerad pekskärm vid 320, 360, 390 och 591 pixlar, rutnät, byte av takt, bredd, elementhöjd, giltig och felaktig WAV, stopp och schemalagda uppspelningshastigheter godkända. Inget lyssningsomdöme. |

**Upprepa provet från projektroten** med samma källversion, Make, C++17, Python med Playwright och Chromium. Använd en ren byggkatalog vid byte av kompilatorflaggor. Katalogfilen för jämförelsen ska bara innehålla programmets utskrift.

```sh
make -C tracker -f Makefile.test -f ../tools/ambr_scale_study/study.mk -j2 scale-study
tracker/build/tests/scale-study --catalog > tracker/build/tests/scale-catalog.txt
python3 tools/ambr_scale_study/check_web.py tracker/build/tests/scale-catalog.txt
```

**Före en Androidversion**

- [ ] Jämför samma ton i liveuppspelning, efter Freeze, Save as Phrase, Undo/Redo, sparning, återöppning, WAV och separata spår. Kontrollera tonhöjd med känd testton.
- [ ] Prova två spår och olika Chain-transponeringar av samma fras, tidiga anslag, aktiv kvantisering, Pitch, Timing, Drift, Memory, Interaction, Cycle och ärvda effekter.
- [ ] Kontrollera att Root Note och tonartsinformation hålls isär. Prova felaktig eller saknad grundton, tonartsbyte med och utan undantag, Cancel, Project Free, snäv Custom och blandat urval.
- [ ] Kontrollera att önskad region inklusive SLI 128 behålls i Relative och att tonhöjd flyttas en gång. Prova Equal, Threshold, Lazy och Manual.
- [ ] Validera gammalt och nytt projektformat, befintliga Repeat, Existing, Mutation, långa samplingar, CPU, minne och ändringar under uppspelning. Utvärdera på telefon före nästa större steg.

<a id="preview-35"></a>

# Preview 35 · Mutation

[Spelguide och lyssningsprov](docs/AMBR_EVOLVE.md#mutation-35) · [Förstudie](#preview-35-study)

- GitHubs [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/52030493062) för [626bb1a3](https://github.com/svensalih/Choochoo-Touch/commit/626bb1a30adc9d6c7041254bae437126e999f977) godkände samtliga 1 792 fall med 144 004 489 kontroller. Även webbkontrollerna godkändes.
- [GitHub Actions för Android](https://github.com/svensalih/Choochoo-Touch/actions/runs/52030493060) byggde och laddade upp AMBR-0.3.0-preview35-arm64. Värdtesterna efter Androidbygget godkände samtliga 1 792 fall med 144 004 491 kontroller. Den direkta ZIP-länken gäller ett lokalt bygge av samma källkod med egen testsignatur.
- På Linux med C++17, -O0, -g0, TEST och TEST_PORTMASTER_INPUT godkändes samtliga 1 792 fall med 144 004 506 kontroller. Ingen av de tre körningarna hoppade över några fall. Stretch och Beads klarade minnesproven i samtliga körningar.
- GitHubs [direktlänk](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview35-zip/AMBR-0.3.0-Preview-35.zip) kontrollerades genom nedladdning och arkivtest. ZIP, APK och testlista var identiska byte för byte med de lokala filerna. [Installation och kontrollsummor](BUILD.md).
- Riktad körning på Linux med filtret `Mutation*,Existing*,Fill*,Evolve Activity*`. 47 godkända testfall med 106 189 kontroller. Ett test fick först fel utfall eftersom en åtta stegs markering låg kvar på +4. Testet kontrollerar nu både +4 och +2.
- Fall för sekvensen i takt 5–9, återgång, Ghost Notes, val av chop 128, mask, Cycle, delade spår, omstart av Chain, liveändringar, Bypass, Cancel, Freeze, fryst kopia, Undo, Redo, Swing, Drift, Interaction, WAV och separata spår. CCT 41 prövades med blandade fraser, felaktiga fält samt återgång till CCT 40 och 39. Pektesterna täcker 320, 390, 591 och 1 080 pixlar.
- Den integrerade algoritmen matchade förstudien i 18 624 konfigurationer med 2 869 785 kontroller av luckor. Kör från roten med `make -C tracker -f Makefile.test -f ../tools/ambr_mutation_study/study.mk mutation ARGS=--integrated` efter värdbygget.
- Tillfälligt ljudprov med åtta spår, 16 takter, upprepade Chain-rader och olika Amount, Every, Return, Recovery samt Ghost Notes. Vid såväl 44 100 som 48 000 Hz blev största absoluta skillnaden mellan 117 och 512 bildrutor per block noll för samma samplingsfrekvens. Jämförelse med vanlig Existing visade skillnad även efter omstart av Chain. Detta avser signaldata i värdprovet.
- Ett separat tillfälligt Linuxprov använde allokeringsräknarna från beads_lifetime.cpp och förstudiekodens fresh och pattern. Med åtta spår, 128 förhandsuppdateringar och 128 projektuppdateringar registrerades noll C++ new/delete under renderingen. Avser dessa anrop, inte total minnesåtgång eller latens på telefon.
- Lokalt ARM64-bygge med apksigner, paketinfo, arkivtest och verifiering av att det byggda ljudbiblioteket ingår oförändrat. Pektester med simulerade indata, fyra Java-körningar och fyra lagringstester godkända. Den svenska testlistan provades offline i Chromium vid 320, 390 och 591 pixlars bredd. Kryss, återläsning med simulerad lagring och nollställning med bibehållna anteckningar godkända.

**Telefonprov återstår.** Prova först tre tydligt olika chops och fyra extraslag. Lyssna även med Recovery, två källor, längre ljud och flera spår. Jämför fryst läge, sparad kopia och export. Ingen Androidemulator eller fysisk telefon har använts för dessa resultat.

<a id="preview-35-study"></a>

# Förstudie inför Preview 35 · Mutation

[Beslut och avgränsningar](docs/AMBR_EVOLVE_MUTATION.md) · [Råresultat](tools/ambr_mutation_study/results.txt) · [PDF och mobilmodell](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview35-study-zip/AMBR-Preview-35-Forstudie.zip)

**Automatiserat på Linux med Preview 34 som grund**

- Referenskontroll med Existing gav samma ljudval i 78 016 konfigurationer. För Mutation testades 128 frön, 5 Return-värden och 64 bytestillfällen med 2, 3 och 4 olika ljud. Se råresultaten för avvikelser mellan metoderna och jämförelsen med nya frön.
- Den befintliga spelaren körde två spår över två varv med åtta fraser i Chain. Vid ingången till takt 9 hade samma fras 768 respektive 384 aktiva tick, vid takt 17 dubbelt så många. Stop och Play började på noll. Separat Memory-prov gav 0,55 efter vila mot 0,40 vid fortsatt spel.
- Den fristående algoritmen klarade 8 384 kombinationer av längd och Cycle med 1 175 910 uppslag inklusive sista möjliga 32-bitars tick. Kontrollerna täckte gränser, mask, källans giltighet, ärvt instrument, volym och Slice. Källrad 128 nåddes.
- 32 frysta tidpunkter jämfördes. Preview 34 skriver som väntat sina vanliga Existing-val. Efter byte till provets källor i statiska kopior gick ton och förstärkning att spara och läsa tillbaka. Testet avser kopior, inte en ny projekttyp.
- Enbart chop 128 innehöll en testsignal i ljudprovet. Den statiska kopian gick från tyst till hörbar på det utvalda steget. Identiska ljuddata med 64, 117, 250 och 512 bildrutor per ljudblock. Maximal avvikelse mot manuell Volume 25 var 0,00153 % av toppnivån, i linje med avrundningen av 25 % till 16 bitar i Ghost Notes.
- En omkörning med AddressSanitizer och UndefinedBehaviorSanitizer på provkoden gav samma mätvärden. Värdobjekten var vanliga testobjekt. Läckkontroll ingick inte.
- Chromium utan nätverk vid 320, 360, 390 och 591 pixlars bredd. 12 800 jämförelser med C++ för provets tre reglage och en till fyra ljud gav samma val. Tryckytor, stegvis jämförelse, visuell uppspelning, val av WAV, avvisning av ogiltiga och för stora filer, schemalagda källor och Freeze godkända. Webbläsaren var ljudlös. Ingen musikalisk lyssningsbedömning.
- Den publicerade ZIP-filen hämtades och båda filerna jämfördes byte för byte. SHA-256 för ZIP är `bcbb8b292ab66459fc6636b966e4d4be70939828ed068938a386a1bd9fa7253e`.

**Kör om från roten med Linux, Makefile.test:s beroenden, Python, Playwright och Chromium**

```bash
work=$(mktemp -d)
make -s -C tracker -f Makefile.test -f ../tools/ambr_mutation_study/study.mk -j3 \
  BUILD_DIR="$work" CFLAGS="-std=c++17 -O0 -g0 -DTEST -DTEST_PORTMASTER_INPUT" mutation
(cd "$work" && ulimit -s 65536 && ./mutation-study > results.txt && ./mutation-study --catalog > catalog.txt)
diff -u tools/ambr_mutation_study/results.txt "$work/results.txt"
python3 tools/ambr_mutation_study/check_web.py "$work/catalog.txt"
```

**Att bedöma med egna ljud**

- [ ] Jämför Existing med Mutation på takt 7 och 9. Hörs bytet och ligger egna slag kvar?
- [ ] Jämför två och tre ljud. Blir turordningen för förutsägbar?
- [ ] Jämför Return 0, 50 och 100 %. Förklarar texten när just det slaget går tillbaka?
- [ ] Jämför med Ghost Notes och längre ljud. Upplevs någon accent som för vanlig?

Androidintegration, sparad Mutation, realtidsbyten i appen, export, APK, emulator och fysisk telefon ingår inte i förstudien.

<a id="preview-34"></a>

# Preview 34 · Existing

[Spelguide och lyssningsprov](docs/AMBR_EVOLVE.md#existing-34) · [Förstudie](docs/AMBR_EVOLVE_EXISTING.md)

- GitHub [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/52025615105) för [282d6bad](https://github.com/svensalih/Choochoo-Touch/commit/282d6bade5bec598a240664e38ddb10ed5747fbf) godkände samtliga 1 781 fall med 143 991 815 kontroller. Även webbkontrollerna godkändes.
- [GitHub Actions för Android](https://github.com/svensalih/Choochoo-Touch/actions/runs/52025615101) byggde och laddade upp AMBR-0.3.0-preview34-arm64. Värdtester efter Androidbygget godkände samtliga 1 781 fall med 143 991 805 kontroller. Den direkta ZIP-länken gäller ett lokalt bygge av samma källkod med egen testsignatur.
- På Linux med GCC, C++17, -O0, -g0, TEST och TEST_PORTMASTER_INPUT godkändes samtliga 1 781 fall med 143 991 831 kontroller. Ingen av de tre körningarna hoppade över några fall. Stretch och Beads klarade minnesproven i samtliga körningar.
- Det lokala tilläggsprovet med 24 000 blandade fall granskade 291 531 luckor med olika urval, Cycle, noter, chopnummer, instrument och nivåer. Kontroll av tillåten källa, första möjliga byte samt skydd före ofullständiga rader och slutgräns godkänd. Den tillfälliga provkoden byggdes med AddressSanitizer och UndefinedBehaviorSanitizer mot vanliga värdobjekt. Läckkontroll ingick inte i detta prov.
- Riktad körning av `Existing*,Fill*,Evolve Activity*` på Linux gav 36 godkända fall och 93 507 kontroller. Inkluderar redigering, rangordning, gränser, ärvda inställningar, Cycle, chop 128, förhandskö, fryst kopia, delad Chain, Undo och Redo, export och CCT 39/40.
- Jämförelse med studiens fristående algoritm gav samma val i 78 016 konfigurationer med 288 545 lånade slag. Kör från roten med `make -C tracker -f Makefile.test -f ../tools/ambr_existing_study/study.mk existing ARGS=--integrated` efter värdbygget.
- Lokal APK för ARM64 kontrollerad med apksigner, paketinfo, arkivtest och jämförelse av ljudbiblioteket. Pektester med simulerade indata, fyra Java-körningar och fyra lagringstester godkända.
- Den [publicerade ZIP-filen](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview34-zip/AMBR-0.3.0-Preview-34.zip) hämtades från GitHub. Både arkivet och de två ingående filerna jämfördes byte för byte med bygget. [Installation och kontrollsummor](BUILD.md).
- Testlistan har provats offline i Chromium vid 320, 390 och 591 pixlars bredd. Alla 12 rutor, räknaren, återläsning med simulerad lagring och nollställning med bibehållna anteckningar godkända.

**Telefonprov återstår.** Börja med korta chops enligt spelguiden och Ghost Notes av. Lyssna även med längre ljud, delade fraser och flera spår. Kontrollera återöppning av en ny projektkopia. Ingen emulator eller fysisk telefon har använts för dessa resultat.

<a id="preview-34-study"></a>

# Förstudie inför Preview 34 · Existing

[PDF och webbläsarprov](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview34-study-zip/AMBR-Preview-34-Forstudie.zip) · [Analys och avgränsning](docs/AMBR_EVOLVE_EXISTING.md) · [Mätvärden](tools/ambr_existing_study/results.txt)

- Linux och C++17 med värdobjekt från Preview 33. Två rytmer med fyra metoder och 4 096 startvärden per metod. Godkänt för 65 536 kombinationer av åttastegsmönster och markeringar, 101 945 kombinationer med valbart antal, tio slags hinder och 16 768 kombinationer av längd, Cycle och Continue. Upprepad körning gav samma resultat.
- Signalprov med statiska kopior i Preview 33 vid 8 kHz. Ärvt instrument och nivå med och utan spärr, nästa fras med ärvd not, avbruten lång utklingning, SLI 128 och 0 med olika blockstorlekar samt separata minnestillstånd. 24 statiska kopior sparades och öppnades igen med rätt värden.
- Chromium utan nätverk och med avstängd ljudutgång. Rang och källrader stämde i 4 096 mönster mot C++. Provade tryck, val av WAV, felhantering, byte av källa, schemalagda ljudbuffertar och stopp vid 320, 360, 390 och 591 pixlars bredd. Fullt förlopp vid 390 pixlar. ZIP hämtades från GitHub och jämfördes byte för byte med originalet, inklusive PDF och mobilmodell.
- Ingen implementation i APK, inga emulator- eller telefonprov. Återstår att lyssna på egna samplingar och senare prova ärvda parametrar, Freeze, Undo, export, CCT samt faktisk uppspelning med delade fraser och flera spår.

**Upprepa provet i Linux från repots rot**

```bash
work=$(mktemp -d)
make -s -C tracker -f Makefile.test -f ../tools/ambr_existing_study/study.mk -j4 \
  BUILD_DIR="$work" CFLAGS="-std=c++17 -O0 -g0 -DTEST -DTEST_PORTMASTER_INPUT" existing
(cd "$work" && ulimit -s 65536 && ./existing-study > results.txt && ./existing-study --catalog > catalog.txt)
diff -u tools/ambr_existing_study/results.txt "$work/results.txt"
python3 tools/ambr_existing_study/check_web.py "$work/catalog.txt"
```

Bygg med samma beroenden som Makefile.test, på en volym där program får köras. Webbläsarprovet kräver Playwright för Python och Chromium i /usr/bin/chromium eller sökvägen angiven i CHROMIUM.

**Att bedöma på telefon med egna ljud**

- [ ] Växla mellan Repeat och Existing med fyra extraslag. Bedöm om det är lätt att förstå vilket ljud som valts.
- [ ] Tryck på ett extraslag och jämför mot källan. Prova Ghost Notes av och på.
- [ ] Prova en tydlig accent på endast ett steg. Bedöm om den hörs för ofta.
- [ ] Jämför ett kort och ett långt ljud. Bedöm avbrutna utklingningar och om ljudvalen bör ligga kvar från varv till varv.

<a id="preview-33"></a>

# Preview 33 · Fill, Repeat och Ghost Notes

[Spelguide och första lyssningsprov](docs/AMBR_EVOLVE.md#fill-33) · [Förstudie](#preview-33-study)

- GitHub [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/52019046532) för [242d0182](https://github.com/svensalih/Choochoo-Touch/commit/242d01821d297ef1badf30b094118b784bdc4401) godkände 1 771 testfall med 143 984 272 kontroller, inga överhoppade fall. Stretch och Beads klarade också sina separata minnesprov.
- [GitHub Actions för Android](https://github.com/svensalih/Choochoo-Touch/actions/runs/52019046512) byggde och laddade upp AMBR-0.3.0-preview33-arm64. Jobbets efterföljande värdtester godkände alla 1 771 fall med 143 984 282 kontroller. Den direkta ZIP-länken använder det lokala testbygget från samma kod med separat testsignatur.
- Slutlig lokal omkörning med GCC på Linux, C++17, -O0, -g0, TEST och TEST_PORTMASTER_INPUT. Alla 1 771 testfall godkända med 143 984 290 kontroller, inga överhoppade fall. Stretch och Beads godkända.
- Bygg värdproven i tracker med `make -f Makefile.test build`. Kör `ulimit -s 65536` och `build/tests/run_tests -tc="Fill*,Evolve Activity*"`. 26 prov med 85 969 kontroller godkända på Linux.
- Omfattar bland annat förhandslyssning, Cancel, Apply, Ghost, skydd, urval, chop 128, Cycle, Swing, delad fras med Drift och Interaction, Freeze, Save as Phrase, WAV och separata spår, CCT 39 och felaktiga fält.
- Jämförelse med studiens modell för alla 16-stegsrytmer, samtliga åttastegsmönster med alla markeringar och ett 128-stegsfall med alla Cycle-längder under 128. Samtliga 3 172 450 kombinationer av tid och antal samt 503 290 genererade slag stämde.
- Åtta spår med 128 steg och 127 extraslag per spår. I Linux vid 8 kHz gav Fill med fryst tid och ljudblock om 64, 117 och 512 ramar samma signal inom 0,00002 som utskrivna kopior med block om 250 ramar. Detta är ett prov av renderingen. Telefonens kapacitet vid normal samplingsfrekvens behöver mätas separat.
- Lokala pekprov, fyra Java-kontroller för projektbyte, WAV-val, ljudimport och WAV-huvud samt fyra prov av webblagring godkända. Testlistan provades vid 320, 390 och 591 pixlars bredd i Chromium med simulerad lokal lagring. En del webbläsare begränsar lagring av kryss för lokala HTML-filer.
- ARM64 lokalt med NDK 27.2 och Android SDK 36. Godkända kontroller av signatur v2/v3, zipalign 16 KiB, manifest, APK-arkiv och jämförelse av det inbäddade biblioteket med det kompilerade. ZIP-filen hämtades från GitHub och jämfördes byte för byte med originalet. Både APK och HTML i arkivet kontrollerades separat.

**Upprepa jämförelsen i Linux från repots rot**

```bash
work=$(mktemp -d)
make -s -C tracker -f Makefile.test -f ../tools/ambr_fill_study/study.mk -j4 \
  BUILD_DIR="$work" CFLAGS="-std=c++17 -O0 -g0 -DTEST -DTEST_PORTMASTER_INPUT" study ARGS=--integrated
```

**Kvar att prova på telefon**

[Hämta APK och kryssbar testlista](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview33-zip/AMBR-0.3.0-Preview-33.zip) · [Installation](BUILD.md)

- [ ] 01–04. Vid 80 BPM ska fyra egna slag på 01, 05, 09 och 13 med +4 ge svagare extraslag på 03, 07, 11 och 15. Jämför Ghost Notes On och Off samt Bypass.
- [ ] 05–08. Recovery, Protect i Thin och Build, Cancel, avgränsad markering och två olika chops. Lyssna särskilt efter avbrutna utklingningar och klick.
- [ ] 09–12. En ensam källnot, Freeze, Save as Phrase, Undo, Save As, öppna igen och ett eget äldre projekt med flera samtidiga spår. Använd en kopia och kontrollera att Preview 32 fortfarande kan öppna originalfilen.

Ingen Android-emulator eller fysisk telefon har använts för de automatiserade proven.

<a id="preview-33-study"></a>

# Förstudie inför Preview 33 · Fill, Repeat och Ghost Notes

[PDF och fristående mobilmodell](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview33-study-zip/AMBR-Preview-33-Forstudie.zip) · [Teknik och begränsningar](docs/AMBR_EVOLVE_FILL.md) · [Mätvärden](tools/ambr_fill_study/results.txt)

- Linux, C++17 och Preview 32. Godkänt för 6 619 136 kombinationer av mönster, markering och procent samt 16 768 kombinationer av längd, Cycle och Continue. Alla antal 0–127 gick att välja explicit. Prov med fryst tid, Recovery Off, Bypass, två spår i Memory och 12 573 kombinationer av volym och dämpning.
- Befintlig motor med statiska kopior och syntetisk insignal vid 8 kHz. Vid 15, 25 och 45 % behöll nästa ärvda not 100 % av sin ursprungliga toppnivå med dämpning per anslag. Kontroll av två växlande instrument, chop 128, sexton anslag i följd samt 24 sparade och återöppnade projekt. En omstart under ett längre ljud kan bryta föregående anslag.
- Jämförelse av alla 65 536 mönster i 16 steg mellan webbläsare och C++ godkänd. Chromium utan nätverk eller högtalarutgång vid 320, 360, 390 och 591 pixlars bredd. GitHub-arkiv, PDF och HTML hämtades och jämfördes med originalen via SHA-256.
- Studiekoden ingår inte i appen. Inga telefon- eller emulatorprov. Kontroll av integrerad realtidsuppspelning, Freeze, Undo, export, filformat för aktiva Fill-inställningar och prestanda på telefon återstår.

**Upprepa provet i Linux från repots rot**

```bash
work=$(mktemp -d)
make -s -C tracker -f Makefile.test -f ../tools/ambr_fill_study/study.mk -j4 \
  BUILD_DIR="$work" CFLAGS="-std=c++17 -O0 -g0 -DTEST -DTEST_PORTMASTER_INPUT" study
(cd "$work" && ./fill-study > results.txt && ./fill-study --catalog > patterns.json)
diff -u tools/ambr_fill_study/results.txt "$work/results.txt"
python3 tools/ambr_fill_study/check_web.py "$work/patterns.json"
```

Bygg med samma beroenden som Makefile.test. Webbdelen behöver Playwright för Python och Chromium i /usr/bin/chromium eller sökvägen angiven i CHROMIUM. Katalogen i work innehåller byggfiler och en tillfällig projektkopia. Ingen låt följer med ZIP-filen.

**Att bedöma med eget ljud**

- [ ] Jämför Original, Fill och Ghost Notes med +4. Är accenterna tydliga vid 15–45 %?
- [ ] Prova +12 och Förlopp. Bedöm när extraslagen kommer in och om du vill kunna behålla en viss tom lucka.
- [ ] Byt från en kort hi-hat till en längre chop. Bedöm om omstarten är användbar.
- [ ] Gör telefonproven för Preview 32 med Build, Wander, ett äldre projekt och en lång fras.

<a id="preview-32"></a>

# AMBR 0.3.0 Preview 32 · Evolve Activity

[ZIP med APK och tolv telefonprov](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview32-zip/AMBR-0.3.0-Preview-32.zip) · [Guide och exempel](docs/AMBR_EVOLVE.md#activity-32) · [Förstudie](docs/AMBR_EVOLVE_ACTIVITY.md) · [Bygginstruktioner](BUILD.md)

- GitHub Actions godkände både [Android med APK och tester](https://github.com/svensalih/Choochoo-Touch/actions/runs/52013470111) och [CI med motortester och webbkontroller](https://github.com/svensalih/Choochoo-Touch/actions/runs/52013470100) för 7af1c6e9. ZIP-länken ovan går till det separat signerade lokala bygget från samma kod.
- Första körningen visade ett transportfel med en väntande tidsstyrd start. Ett nytt test tvingar fram ordningen start, Stop och första ljudblocket. Det kontrollerar även att en ny start efter Stop fungerar. Efter rättningen i [7af1c6e9](https://github.com/svensalih/Choochoo-Touch/commit/7af1c6e99e086bcf873e15ab3032814245f6dc67) klarade Linux alla 1 763 testfall med 143 964 272 kontroller, inga överhoppade. Lokalt användes Makefile.test med C++17, -O0, -g0, TEST och TEST_PORTMASTER_INPUT. Separata minnesprov för Stretch och Beads gick också igenom.
- Avgränsade tester på Linux för prioritering, Freeze, fryst kopia, Cycle, hörbara anslag i renderad signal, levande byte av urval, CCT 38 och äldre format. Simulerade tryck och drag i Protect med upp till 128 steg vid fyra skärmbredder.
- `tools/ambr_activity_study/run.sh --integrated` jämförde 29 786 112 beslut i den nya motorn med förstudien. Sex urval, tre förlopp, båda riktningarna, samtliga 256 skyddskombinationer i en grupp med åtta anslag och alla heltal från 0 till 100 %. Alla beslut stämde. Det tidigare provet utan flagga gav samma värden som studiens results.txt.
- Tillfälliga ljudprov på Linux med syntetiska anslag vid 8 kHz. Alla 1 728 positioner i 36 renderingar följde det väntade urvalet. Åtta spår med Cycle, Memory och Timing gav samma signal vid 64, 117, 250 och 512 samplingsramar per ljudblock.
- Freeze och Save as Phrase provades med alla tolv kombinationer av urval och riktning, två skyddade slag, Velocity, Timing och Memory. Skillnaden mellan den frysta frasen och kopian var högst 0,000000213 i samplingsvärde över sex takter per kombination. Alla tolv CCT 38-projekt kunde öppnas igen med skydden i originalet och rätt vilor i kopian.
- Godkända lokala kontroller för pekhändelser, projektbyte, WAV-val, import och WAV-huvud samt fyra prov av webblagring. Testlistan provades separat i Chromium vid 320, 390 och 591 pixlars bredd. Kontrollera på telefon om webbläsaren tillåter lagring av kryss för lokala filer.
- ARM64 lokalt med NDK 27.2, separat paket och versionskod 115. Kontroll av signatur v2/v3, zipalign 16 KiB, manifest, APK-arkiv och jämförelse av inbäddat ljudbibliotek mot det byggda. Hämtade ZIP-filen från GitHub och jämförde både arkivet och de två uppackade filerna byte för byte med originalen. Inga avvikelser.

**Kvar att prova på telefon**

Inget Androidprov på fysisk enhet eller i emulator är genomfört för Preview 32. Börja med 01–04 i testlistan. Lyssna särskilt efter tappade slag och klick i samband med byte av urval. Spara en kopia med Save As innan du använder de nya funktionerna i ett äldre projekt.

<a id="preview-32-study"></a>

# Förstudie inför Preview 32 · Evolve Activity

[PDF och fristående mobilmodell](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview32-study-zip/AMBR-Preview-32-Forstudie.zip) · [Teknik, instruktioner och provkod](docs/AMBR_EVOLVE_ACTIVITY.md) · [Resultat](tools/ambr_activity_study/results.txt)

**Automatiskt på Linux.** 160 riktade testfall med 562 860 kontroller i 31g passerade. 1 596 övriga fall ingick inte i urvalet. Filter för den befintliga testbinären i tracker var `--test-case="*Activity*,*Follow Velocity*,*Evolve*,*Memory*,*Healing*,*Freeze*,*Save as Phrase*"`.

- Fristående C++-prov mot 31g gav samma beslut i 3 145 728 jämförelser av befintlig Activity och 256 jämförelser med renderFrozenPhrase för befintliga lägen.
- Förslaget klarade 310 272 kombinationer av urval, riktning, skydd och mängd samt 100 608 kombinationer med varierande fraslängd, Cycle och Continue. 108 provkontroller omfattade fryst tid, omberäkning och Recovery Off. Separat kontroll av Healing på två spår.
- Chromium utan nätverk eller hörbar utgång klarade modellen vid 320, 360, 390 och 591 pixlars bredd. Skydd, riktning, byte av förlopp, ordningar från C++, avkodning, start, avbrott och felmeddelanden kontrollerades. Inget Androidprov och ingen ny APK.

**Telefonprov i Preview 32**

- [ ] Jämför Thin och Build vid 50 % i alla sex lägen. Upprepa med skydd på 01 och 09. Prova därefter 75 % och verifiera att samma två skyddade slag återstår i det glesaste läget.
- [ ] Lyssna över gränsen mellan två Build-förlopp med Rotate. Kontrollera Wander i flera förlopp, Recovery Off, Bypass, Cancel, Apply och Undo.
- [ ] Prova kort och lång Phrase, Cycle med Continue, delad fras på två spår, ärvda värden, höga chops med SLI, Timing, Memory, Interaction och långa utklingande ljud.
- [ ] Frys mitt i båda riktningarna. Jämför uppspelning, visning och Save as Phrase. Spara, öppna igen och jämför med äldre projekt.
- [ ] Mät ljudavbrott vid samtidig redigering och åtta spår på fysisk Androidtelefon. Kontrollera rullning och markering ända till rad 128.

<a id="preview-31g"></a>

# AMBR 0.3.0 Preview 31g · Beat 1 på vågformen

[ZIP med APK och åtta telefonprov](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31g-zip/AMBR-0.3.0-Preview-31g.zip) · [Installation](BUILD.md) · [Guide](docs/AMBR_EVOLVE.md#beat-marker)

## Automatiska prov

- [GitHub CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/52007657962) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/52007657953) godkändes på c1d097ce. Båda körde 1 756 testfall utan fel eller överhoppade fall. Android-jobbet byggde och laddade upp [en separat APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/52007657953/artifacts/17935540764).
- Lokalt på Linux passerade 1 756 testfall och 143 939 597 kontroller utan överhoppade fall. Stretch och Beads klarade sina livslängdsprov. scripts/test-touch-input.sh godkändes inklusive tryckytorna för Sample info, vågformen och sifferinmatningen.
- 22 riktade testfall med 740 kontroller passerade för Beat 1, Sample info, Beat Chop och Harmony. Fem nya fall i test_touch_rhythm.cpp simulerar tryck, drag, begränsning av snabbprov, släpp, nypzoom, panorering, avbrutna gester, bytt källa, uppspelningsmarkör, trimslut, okänt tempo, sifferinmatning och båda nivåerna av Cancel. Provlyssningens anrop simuleras i dessa fall.
- Ett separat C++-prov körde BeatMarker med RegionPreview och SampleVoice på syntetiska testsignaler. 36 kombinationer av mono och stereo med källfrekvenser från 8 till 192 kHz och utgång på 44,1 eller 48 kHz. Vid 120 BPM följde uppspelningspositionen den beräknade positionen inom två källramar under de 72 renderingarna. Vi kontrollerade att rösten hade stannat senast två ljudblock efter det väntade slutblocket för snabbprovet och hela slaget. Varje block omfattade 64 utgångsramar. Ljudet gav mätbar signal och ändliga värden. Provkoden kördes med ASan och UBSan. Det var en lokal beräkning utan Androids ljudenhet.
- I samma prov stämde första slaget med både Beat och Smart Beat för ljud med upptakt. Position, källtempo, tonart och trimgränser bevarades i 36 återöppnade par av CCT och CNI. 2 880 simulerade nypgester vid fyra skärmbredder flyttade aldrig ettan och startade inga nya prov.
- Den lokala APK:n kontrollerades med aapt, apksigner v2/v3, zipalign 16 KiB, unzip och bytejämförelse av ljudbiblioteket. Den publicerade ZIP-filen hämtades via GitHub-länken, jämfördes byte för byte och klarade unzip. Checklistans åtta kryss, anteckningar, omladdning och nollställning passerade i Node med simulerad lagring.

## Telefonprov återstår

Inga manuella prov på telefon eller emulator är utförda för denna version. ZIP-filen innehåller en kryssbar svensk checklista.

- [ ] 01–04. Installera bredvid 31f, öppna Sample info och välj Beat 1. Tryck, dra och släpp över ett tydligt anslag. Lyssna särskilt efter klick och fördröjning. Kontrollera zoom och panorering.
- [ ] 05–06. Prova To start och 125 ms på ett trimmat ljud. Lyssna vid trimslutet. Kontrollera Cancel i vågformen och i Sample info.
- [ ] 07–08. Bekräfta med Set och Apply, kontrollera läget via Instr, spara och öppna igen. Prova Beat Chop med upptakt och avbryt innan nya snitt sparas.

<a id="preview-31f"></a>

# AMBR 0.3.0 Preview 31f · Harmonic Chop

[ZIP med APK och tolv telefonprov](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31f-zip/AMBR-0.3.0-Preview-31f.zip) · [Installation](BUILD.md) · [Guide](docs/AMBR_EVOLVE.md#harmony)

## Automatiska prov

- [GitHub CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/52003492453) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/52003492377) godkändes på e4664950. Båda körde 1 751 testfall utan fel eller överhoppade fall. Android-jobbet byggde och laddade upp [en separat APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/52003492377/artifacts/17933328292).
- Lokalt på Linux passerade 1 751 testfall och 143 939 478 kontroller utan överhoppade fall. Stretch och Beads klarade sina livslängdsprov. Även scripts/test-touch-input.sh och de nya tryckytorna passerade.
- Sju nya fall i test_touch_direct.cpp kontrollerar bland annat stereokanaler i motfas, trim med upptakt, okänt tempo, tystnad, kort och långt ljud, sista datablocket, ändrad källa, avbrytning och över 128 delar. Simulerad redigering täcker uppspelning av förslag, dragna markörer i olika lägen, Apply, Cancel, Undo och Redo.
- Ett separat lokalt prov körde C++-analysen på samma 120 syntetiska stereosignaler som [förstudiens jämförelse](tools/ambr_harmonic_study/contrast.cjs), avrundade till 16-bitars PCM vid 12 kHz. Vid 50 ms tolerans hittade Strict 51 av 60 byten med två extra förslag. More cuts hittade 58 av 60 utan extra förslag. Vid 20 ms var antalet träffar 25 respektive 30. Båda lägena lämnade de 60 kontrollfallen utan snitt. Detta mäter position på konstruerade signaler. Resultaten säger inget säkert om verkliga inspelningar.
- Ett separat C++-prov med ASan och UBSan i provkoden kontrollerade 14 kombinationer av mono och stereo vid 8–192 kHz samt 128 respektive 129 delar vid 12 kHz. 96 avbrytningar, 184 uppspelningsområden och 15 återöppnade par av CCT och CNI godkändes. Trim, snitt, källtempo, tonart och notval inklusive chop 128 bevarades. Förslaget med 129 delar avvisades. Provet kontrollerade sparade värden utan externa ljudfiler.
- Lokalt signerad APK kontrollerades med aapt, apksigner v2/v3, zipalign 16 KiB, unzip och bytejämförelse av det inbäddade ljudbiblioteket. Den publicerade ZIP-filen hämtades via GitHub-länken, jämfördes byte för byte och klarade unzip. Checklistans 12 kryss, anteckningar, omladdning och nollställning passerade i Node med simulerad lagring.

## Telefonprov återstår

Inga manuella prov på telefon eller emulator är utförda för denna version. Använd en projektkopia. ZIP-filen innehåller en kryssbar svensk checklista.

- [ ] 01–06. Installera bredvid 31e. Öppna Sample → Chop → Harmony. Jämför Strict och More cuts, provlyssna, loopa, flytta en linje och spela de nya delarna i Phrase.
- [ ] 07–10. Avbryt, prova Follow beat efter kontroll av källtempo och första slag, ångra och gör om. Kontrollera en sparad kopia i flera fraser.
- [ ] 11–12. Testa ett jämnt ljud, en kort träff och en lång inspelning. Notera antalet felaktiga snitt, behovet av rättningar och om pågående uppspelning störs.

## Fristående förstudie inför Preview 31f

[Metod och reproduktion](docs/AMBR_HARMONIC_CHOP.md) · [Råresultat](tools/ambr_harmonic_study/results.txt)

- Nativeprovet på Linux mätte spektrumberäkning och kontrollerade Beat och Smart Beat från 31e. Node-proven använde syntetiska signaler, däribland 120 nya blandningar med 60 kända byten. Vid 50 ms tolerans hittade Försiktig 51 byten med två extra förslag. Fler snitt hittade 58 utan extra förslag på just denna serie, men gav 48 falska snitt i ett separat prov med stark melodi eller bas.
- Sidans innehåll klarade simulerade pekprov i Chromium med ljudet avstängt, 320–591 px, 16/24-bitars WAV, regioner, loop, stopp, rutnät, filbyte och felaktig fil. Direkt öppning av lokal HTML blockerades av testmiljön. Inga ändrade appfiler eller nytt Androidbygge i denna förstudie.
- [ ] Öppna provet på telefonen. Jämför egna avsnitt med Sample → Chop i 31e. Anteckna vilka snitt som går att använda direkt och vilka som skulle behöva korrigeras.

<a id="preview-31e"></a>

# AMBR 0.3.0 Preview 31e · Beat Chop och Smart Beat

[ZIP med APK och tolv telefonprov](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31e-zip/AMBR-0.3.0-Preview-31e.zip) · [Installation](BUILD.md) · [Guide](docs/AMBR_EVOLVE.md#beat-chop)

## Automatiska prov

- [GitHub CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51998123804) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51998123787) godkändes på 1afbed63. Båda körde 1 744 testfall utan fel eller överhoppade fall. Android-jobbet byggde och laddade upp [en separat APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51998123787/artifacts/17932110083).
- Lokalt på Linux passerade samtliga 1 744 testfall och 143 939 337 kontroller. Stretch och Beads klarade sina livslängdsprov. Även scripts/test-touch-input.sh och de nya tryckytorna för Beat och Smart Beat passerade.
- Sex nya fall i test_touch_direct.cpp och test_touch_rhythm.cpp täcker åtta takter vid 85 BPM, sex indelningar, 128 delar, felfall, trim, upptakt, motfas i stereo, lokala anslag, jämn nivå, delvis sista takt och återgång från Sample info. De kontrollerar även direkta tryck, drag, enskild loop, Apply, Cancel, Undo och Redo med simulerad uppspelning. Testet av ändrat ljud sätter båda trimgränserna enligt sampleExactWindow.
- I ett separat lokalt prov med ASan och UBSan för beräkningarna användes 14 kombinationer av mono och stereo vid 8–192 kHz. Med 128 delar och förskjutna testpulser flyttade Smart Beat 127 inre snitt till respektive anslag. CCT och CNI bevarade alla positioner vid återöppning. Notvalet för chop 128 fanns kvar i CCT efter initiering av effektnamnen som vid appstart. Detta prov gäller filernas värden och kräver ingen extern WAV.
- 1 680 variationer av trim, BPM, första slag och indelning gav giltiga gränser eller avvisades. För alla storlekar från 2 till 128 delar kontrollerades 8 255 notval mot samplePlaybackWindow. Ljudkvalitet och prestanda på telefon återstår.
- APK kontrollerades med aapt, apksigner v2/v3, zipalign 16 KiB, unzip och bytejämförelse av det inbäddade ljudbiblioteket. ZIP hämtades via den offentliga GitHub-länken, jämfördes byte för byte och klarade unzip. Checklistans 12 kryss, anteckningar, omladdning och nollställning kontrollerades i Node med simulerad lagring.

## Telefonprov återstår

- [ ] 01–06. Installera bredvid 31d, jämför källtempo och låttempo, prova 1 Bar och 1 Beat, lyssna på en del i taget och jämför med Smart Beat. Spela två olika delar i Phrase.
- [ ] 07–09. Nyp, flytta en linje, avbryt och jämför. Prova Apply, Undo, Redo och återöppna en sparad kopia av projektet.
- [ ] 10–12. Kontrollera en upptakt på 125 ms, 128 delar, för många delar och okänt tempo på ett kort ljud.

Ingen emulator eller fysisk Androidtelefon användes i dessa kontroller.

<a id="preview-31d"></a>

# AMBR 0.3.0 Preview 31d · Gemensam information om samplingen

[ZIP med APK och tolv telefonprov](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31d-zip/AMBR-0.3.0-Preview-31d.zip) · [Installation](BUILD.md) · [Guide](docs/AMBR_EVOLVE.md#sample-info)

## Automatiska prov

- [GitHub CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51994436746) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51994436713) godkändes på `f589ba77`. Båda körde 1 738 testfall utan fel eller överhoppade fall. Antalet enskilda kontroller kan skilja sig eftersom provet för avbruten analys kontrollerar tillståndet medan arbetaren körs.
- Slutkörningen på Linux klarade alla 1 738 testfall med 143 939 001 kontroller, inga överhoppade fall. Stretch och Beads klarade livslängdsproven.
- 44 riktade fall med 63 886 kontroller av Sample music, Sample BPM, Root Note, Beat och Pitch godkändes på Linux. Kör `run_tests --test-case="Sample music*,Sample BPM*,Evolve Beat*,Evolve Pitch*,Root Note*"`. [Pekproven](tracker/tests/test_touch_rhythm.cpp) använder appens redigerare med simulerad skärm och förhandslyssning. De mäter bland annat vilka ramar provlyssningen får.
- Första helkörningen hade ett underkänt fall. Ett test för minneslayout räknade de fyra nya heltalen till området för slicing. [Testet](tracker/tests/test_slice_sentinel.cpp) mäter nu att informationen börjar direkt efter trim, att den upptar exakt 16 byte och att den tidigare gränsen för slicing och trim hålls. Efter rättningen godkändes samtliga åtta riktade fall med 520 kontroller. APK-koden är identisk före och efter ändringen av testet.
- Projekt- och instrumentprov täckte sparande, okända värden, skadade fält, decimaler och separata värden för låt, ljud och fras. Även avbruten redigering, ändrad trim, bevarade chops, dur- och mollförslag och källbyte provades. De simulerade Android-proven i `scripts/test-touch-input.sh` passerade, inklusive nya träffytor och sifferinmatning.
- I ett separat Linuxprov med ASan och UBSan testades 14 formatkombinationer med mono och stereo vid 8–192 kHz. 80 avbrott eller ljudbyten följdes av analys av en ny källa. Inga fel rapporterades. Proven använder syntetiska signaler.
- I en separat filkontroll med 31c och 31d sparades samma CCT 37-projekt i tur och ordning med 31c → 31d → 31d → 31c → 31d. Kontrollerna omfattade bland annat 80 BPM i projektet, 127,350 BPM i frasen, 86,425 BPM för ljudet, D-moll och första slaget vid ram 770. De nya källvärdena fanns kvar efter sparande i 31d och försvann vid omsparning i 31c. Äldre fält, inklusive frasens eget tempo, låg kvar. Provet kontrollerade filformatet utan externt ljud.
- På Linux växte InstrumentSample från 840 till 856 byte. Instrumentets största datatyp innehåller två samplerinstanser. Project ökade med 4 096 byte för 128 platser. Detta är strukturstorlekar. Analysens temporära PCM-utdrag tillkommer.
- ARM64-paketet kontrollerades med aapt, apksigner v2/v3, zipalign 16 KiB och unzip. Appens inbäddade ljudbibliotek jämfördes byte för byte med bygget. ZIP-filen hämtades från GitHub, jämfördes byte för byte med originalet och klarade unzip. Checklistans 12 kryss, omladdning, anteckningar och återställning kontrollerades i Node med simulerad lagring.

## Telefonprov återstår

- [ ] 01–06. Prova egen musik, ange 86,4 BPM, D-moll och första slaget vid 125 ms. Jämför Sample, Instr och en ny Beat-inställning. Lyssna på första slaget.
- [ ] 07–09. Låt en fras behålla sitt källtempo och använd en lokal tonart. Prova Use, Cancel, Apply, Save As och återöppning.
- [ ] 10–12. Jämför Chop och Trim. Prova korta ljud, snabb växling, inspelning och flera spår under uppspelning. Anteckna om analys, touch eller ljud avviker.

Ingen emulator, fysisk Androidtelefon eller subjektiv lyssning ingick. Korrekt tempo och tonart på egen musik behöver bedömas på telefon.

<a id="preview-31c"></a>

# AMBR 0.3.0 Preview 31c · Stabilisering och BPM

[ZIP med APK och tolv telefonprov](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31c-zip/AMBR-0.3.0-Preview-31c.zip) · [Installation](BUILD.md) · [Guide](docs/AMBR_EVOLVE.md#beat-selection) · [Förstudie på 31b](docs/AMBR_STABILITY_PREVIEW31C.md)

## Automatiska prov på Linux

- Både [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51988359639) och [AMBR APK på Ubuntu 24.04](https://github.com/svensalih/Choochoo-Touch/actions/runs/51988359810) godkändes på `b8805c18`. Båda loggarna visar samma antal testfall och kontroller som den lokala körningen. Även det avslutande steget efter uppladdningen av APK-filen gick igenom.
- Alla 1 732 testfall och 143 938 834 kontroller godkända, inga överhoppade fall. Stretch och Beads klarade livslängdsproven. Ett riktat urval klarade 26 fall med 9 303 kontroller. Den ändrade testfilen byggdes även med Ubuntus GCC 13.3.0 som gav fel i 31b.
- Simulerade pekningar, projektprov och Java-proven ProjectReplace, WavTap, AudioImport och AudioExtract godkända med JDK 17. ASan och UBSan rapporterade inga fel i tempoanalysen med 180 kombinationer av format och trimgränser samt 80 snabba avbrott.
- Lokalt ARM64-testbygge kontrollerat med aapt, apksigner v2/v3, zipalign för 16 KiB och unzip. Ljudbiblioteket i APK-filen jämfördes byte för byte. Checklistans kryss, anteckningar, omladdning och återställning kontrollerades i Node med simulerad lagring. GitHub-länken hämtades på nytt. ZIP-filen var byteidentisk och båda filerna klarade uppackningskontrollen.

## Tempoanalys

[Det nya testfallet](tracker/tests/test_tempo_detect.cpp) går att köra med `run_tests --test-case="Sample BPM*"`. Med svaga impulser under starkare toner och brus hittade 31b inget tempo i 16 försök. I 31c låg samtliga 16 förslag inom 0,3 BPM och märktes som Estimate. Även alla 16 starkare signaler låg inom 0,3 BPM. Separata kontroller på sju samplingsfrekvenser gav rätt tempo inom 0,1 BPM i 119 av 119 regelbundna fall. Inga förslag för 168 fall med tystnad, en jämn ton eller brus.

En utökad jämförelse använde [Signal::bed och Signal::pulses](tracker/tests/tempo_fixture.h) vid 8, 44,1, 48, 96 och 192 kHz med samma åtta tempon som i det nya testfallet. Mono vid 8 kHz, i övrigt stereo i motfas. Varje rad i tabellen har 40 försök. Vanlig längd var 9 s, start 80 ms, amplitud 2 000 och tidsvariation ±5 ms. I 31b gav samtliga 200 försök tomt svar.

| Testsignal i 31c | Inom 0,5 BPM | Halvt eller dubbelt tempo | Inget förslag |
| --- | ---: | ---: | ---: |
| Enbart bakgrund utan slag | – | – | 40 |
| Svaga slag med amplitud 1 300 | 40 | 0 | 0 |
| Extra slag i halva tempot med ett halvt slags förskjutning | 4 | 36 | 0 |
| Tidsvariation ±16 ms | 40 | 0 | 0 |
| 29 sekunder med slag | 40 | 0 | 0 |

Samtliga förslag i tabellen visades som Estimate. Vid två möjliga pulser behöver du ofta välja **Half** eller **Double**. Den extra pulsen hade amplitud 1 100 och tidsvariation ±9 ms. Alla signaler var syntetiska. Inspelningen från felrapporten fanns inte kvar.

## Uppspelning och lagring

- [Motorprovet](tools/ambr_stability/preview31_check.inc) följde en 500 ms lång sampling vid 150 → 80 → 180 BPM. Första utsnittet slutade vid 410 ms. Vid 80 BPM rymdes inget helt slag. Den gamla markeringen försvann och ljudet gick till 500 ms. Vid 180 BPM syntes det nya slutet vid 343,33 ms. Fyra frysta utsnitt, Memory och en fast fraskopia kontrollerades efter återöppning av CCT 37.
- [Sex mätningar](tools/ambr_stability/preview31c.txt) om vardera en minut, åtta spår, 128 steg, 180 BPM, 48 kHz och 256 ramar per buffert. Med och utan Beat, två körningar utan redigering och fyra med ändring var sjätte buffert. Inga uppmätta allokeringar eller frigöranden efter uppvärmning. Processortid motsvarande 6,24–7,40 % av ljudets längd. 99:e percentilen låg mellan 0,73 och 1,99 ms.
- 39 av 67 500 buffertar tog längre än 5,33 ms på den delade Linuxvärden. Sex av dessa sammanföll med de 7 500 redigeringarna. Toppar förekom även utan redigering. Resultaten räcker inte för att avgöra om uppspelningen är fri från avbrott på telefonen.

## Telefonprov återstår

- [ ] 01–05. Prova egen musik med både tydlig och svag puls. Kontrollera BPM, första slaget och markeringarna i slutet.
- [ ] 06–08. Kontrollera korta eller otydliga ljud, omanalys, manuell inmatning och jämförelsen med Instrument.
- [ ] 09–12. Kontrollera ändringar i låttempo, delade fraser, sparande och belastning. Lyssna särskilt efter sena anslag, klick och avbrott.

Ingen emulator, fysisk Androidtelefon eller lyssningskontroll användes i denna körning.

<a id="preview-31b"></a>

# AMBR 0.3.0 Preview 31b · Beat Selection

[ZIP med APK och svensk testlista](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31b-zip/AMBR-0.3.0-Preview-31b.zip) · [Guide](docs/AMBR_EVOLVE.md#beat-selection) · [Bygginstruktion](BUILD.md)

## Automatiska prov

- Slutkörning av Linux-sviten med C++17, -O1 och 64 MiB stackgräns. Samtliga 1 727 testfall och 143 938 524 kontroller godkända, inga överhoppade fall. Livslängdsproven för Stretch och Beads passerade.
- Sex nya fall och elva tidigare prov passerade tillsammans med 11 380 kontroller. Urval med `run_tests --test-case="Evolve Beat*,Evolve Transient*,Evolve Free Chop*,Evolve CCT 35*,Evolve cuts*,Sample Start opens*"`. Prova bara nyheterna med `--test-case="Evolve Beat*"`.
- [Motorn](tracker/tests/test_evolve.cpp) provades med alla indelningar och rörelser, separat källtempo och låttempo, snäva gränser, filslut, fel källa, omval, nytt ankare under uppspelning, frysta positioner och fast kopia. CCT 37 testades med flera fraser, Transient, instrumentplats 127, skadade poster och återgång till CCT 36.
- [Redigeraren](tracker/tests/test_touch_rhythm.cpp) provades med simulerade pekningar, 8–192 kHz, stereo i motfas, kort ljud, varierande tempo, avbrutet jobb, PCM-byte, manuellt tempo, halvering och dubblering, visning av tre minuter och flera instrument. Hear beat 1 kontrollerades genom att mäta vilka källramar redigeraren skickade till provlyssning. Inget lyssningsprov utfördes.
- Androids simulerade inmatnings- och projektprov i scripts/test-touch-input.sh samt Java-proven ProjectReplace, WavTap, AudioImport och AudioExtract passerade med JDK 17. Första lokala hostbygget saknade CLAP-sökvägen vid byte av kompilatorflaggor. Korrigerad körning behöll Makefiles målspecifika flaggor. JDK 17 valdes explicit för Java-proven.
- ARM64 byggdes lokalt med NDK 27.2 och tillfällig testsignering. Paketnamn och version kontrollerade med aapt, v2/v3 med apksigner, 16 KiB justering med zipalign, APK och ZIP med unzip. Inbäddat ljudbibliotek jämfört byte för byte. HTML-listans tolv prov, sparade anteckningar och kryss samt återställning kontrollerades i Node med simulerad lagring.

## Telefonprov återstår

- [ ] Börja med prov 01–05 i ZIP-filen. Använd en jämn loop och kontrollera att tempoförslag, markering, Hear beat 1 och rutnätet följer varandra.
- [ ] Prova därefter olika källtempon och projekttempon, gränsdragning och rörelser. Kontrollera att tysta partier eller en upptakt inte leder till oväntade val. Prova ojämnt tempo och manuell korrigering.
- [ ] Kontrollera två källor, två fraser, Freeze, Save As, Save as Phrase, Undo och befintliga projekt. Lyssna efter klick, avbrott och sena anslag med alla spår aktiva. Kontrollera minne, svarstider och uppspelning av långa ljud.

Ingen emulator eller fysisk Androidtelefon användes i denna körning.

<a id="beat-study"></a>

# Förstudie inför Preview 31b · Beat Selection

[Analys och tolkning](docs/AMBR_BEAT_SELECTION.md) · [Mätvärden](tools/ambr_beat_study/results.txt) · [Skiss och guide](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31b-study-zip/AMBR-Preview-31b-Beatstudie.zip).

Från projektroten på Linux med C++17, Python 3, Playwright och Chromium. Sätt CHROMIUM om programmet ligger på annan plats än /usr/bin/chromium.

```sh
bash tools/ambr_beat_study/run.sh
python3 tools/ambr_beat_study/check_web.py
```

- **C++** analyserade 108 jämna syntetiska insignaler. Alla hamnade inom 0,1 BPM och 5 ms till första puls. Jämnstarka mellanslag och upptakt demonstrerade två musikaliska feltolkningar. Vid 60 fyrtaktsprov bevarade en filslutstolerans på 5 ms sista takten i 60 fall mot 52 vid strikt gräns. I ett första trimprov saknades ett exklusivt slut. Efter att båda trimgränserna satts testades rätt region.
- **Källpositioner** kontrollerades i 1 440 gränsfall och med 69 120 rörelseval. Den befintliga samplingsrösten kontrollerades med impulser utanför fönstret, normal tonhöjd och en oktav upp och ner. Ingen annan ljudmotorkod ändrades. Hela appsviten ingick inte i studien.
- **HTML** kontrollerades offline i Chromium vid 320, 390, 450 och 591 pixlars bredd. Prov av sex indelningar, fem rörelser, markeringsdrag, frysning, tempo, ljudschemaläggning, stopp och felaktig fil. Tysta PCM-WAV i 16 bitar mono och 24 bitar stereo. Visuell granskning av skiss och PDF. Ingen subjektiv bedömning av ljudet.
- **Återstår efter implementation.** Ingen Androidintegration, APK, emulator eller telefon testades här. Följande prov blir aktuella först vid appbygge.

- [ ] Flytta Beat 1 över en upptakt medan andra spår spelar. Kontrollera att From och To inte flyttar rutnätet. Prova främst täta och överlappande grepp, zoom och precisionsinmatning.
- [ ] Använd 120 BPM i källan och 80, 120 och 160 BPM i projektet. Kontrollera normal tonhöjd, Pitch, snabba omtriggningar, uppspelning över en frasgräns, Drift och hörbara klick.
- [ ] Prova byte och trim av ljud medan analys pågår, flera instrument, åtta samtidiga spår och en lång fil med över 128 möjliga starter. Mät svarstid, minne och avbrott på telefonen.
- [ ] Prova upplåsning efter Freeze, Apply, Cancel, Undo, Save as Phrase, Copy och Duplicate. Bekräfta att frysta områden verkligen har hörts. Spara, öppna och jämför äldre projekt med och utan Transient.

<a id="preview-31a"></a>

# AMBR 0.3.0 Preview 31a · Transient

## Automatiserat

Hela Linux-sviten passerade med 1 721 av 1 721 testfall och 143 930 230 kontroller. Livslängdsproven för Stretch och Beads passerade också. Ett tidigt prov förväntade sig avslutad röst innan motorns korta klickskydd hade klingat ut. Det korrigerade provet kontrollerar både ljudets exakta slutposition och att rösten därefter släpps.

- Sex nya fall i [test_evolve.cpp](tracker/tests/test_evolve.cpp) och [test_touch_rhythm.cpp](tracker/tests/test_touch_rhythm.cpp) passerade 402 kontroller. Tillsammans med fem riktade regressionsprov från 31 passerade 11 fall och 3 086 kontroller. Kör `run_tests --test-case="Evolve Transient*"` från testmiljön.
- Provar bland annat tystnad, motfasstereo, blockgränser, upp till 192 kHz, ändrat PCM under analys, starka och svaga träffar, båda längdtyperna, alla rörelser, upprepningsskydd, släpp av röst efter klickskydd, Freeze, fraskopia, 128 kandidater, skadade projekt och återgång till CCT 35.
- I ett separat syntetiskt prov med fyra avtagande anslag hittade första försöket åtta markeringar för låga 100 Hz-pulser vid 192 kHz. Efter anpassning av analysfrekvensen hittades fyra i alla 18 kombinationerna av impulser, 100 Hz och 3 500 Hz vid 8, 22,05, 44,1, 48, 96 och 192 kHz. Impulserna landade på rätt ram. De låga testpulserna markerades upp till cirka 1,3 ms efter start. Provet säger inget om träffsäkerheten i en mix.
- Mobilproven med simulerade ingångar samt Java-proven för projekt, WAV och import passerade. APK för ARM64 kontrollerad med apksigner v2/v3, zipalign 16 KiB, aapt och unzip. HTML-listans tolv prov, sparade kryss, anteckningar och återställning kontrollerades i Node med simulerad lagring.

## Telefonprov återstår

[Hämta ZIP med avkryssningsbar lista](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31a-zip/AMBR-0.3.0-Preview-31a.zip) · [Instruktioner](docs/AMBR_EVOLVE.md#transient-och-natural-length).

- [ ] Jämför samma odelade ljud i Free och Transient. Kontrollera träffar i både höger och vänster kanal.
- [ ] Dra Sensitivity från 0 till 100 % under spelning. Kontrollera streck, antal, hörda starter och att klick eller avbrott inte uppstår.
- [ ] Jämför Natural, 150 ms och 0,5 Beats. Prova snäva gränser och områden utan träffar.
- [ ] Frys, spara en kopia, öppna den och jämför. Prova Save as Phrase, Reset start och Undo.
- [ ] Kontrollera ett projekt från Preview 31 samt långa inspelningar och flera spår med Drift och Age.

Ingen emulator eller fysisk hårdvara användes i denna körning.

<a id="preview-31-app"></a>

# AMBR 0.3.0 Preview 31 · Sample Start

## Automatiskt

Fem nya prov i [test_evolve.cpp](tracker/tests/test_evolve.cpp) och [test_touch_rhythm.cpp](tracker/tests/test_touch_rhythm.cpp) klarade 2 684 kontroller på Linux. De täcker rörelser, 80 och 120 BPM, tidsenheter, SLI 128, ändrad ljudkälla, spelade ramar, Freeze, fristående kopia, gränser över omkonfigurering, normalt återanslag, CCT 35, skadade projektposter och återgång till äldre format. Pekprovet använder simulerad kontakt, inmatning, byte av område och Cancel.

Samtliga **1 715 av 1 715** testfall passerade i slutkörningen med 143 929 828 kontroller, noll fel och noll överhoppade fall. Även livslängdsproven för Stretch och Beads gick igenom. Lokal byggyta i minnet med samma källfiler, testdata under tools, C++17, -O1 och 64 MiB stackgräns. De två DX7-proven behövde projektets befintliga testbank tillgänglig relativt testmappen.

- Kör standardmålen i tracker/Makefile.test och bash scripts/test-touch-input.sh. För riktade prov kan run_tests köras med `--test-case="Evolve cuts*,Evolve Free Chop*,Evolve CCT 35*,Sample Start opens*"`.
- Mobilkontrollerna med simulerade enheter och Java-proven för projektersättning, WAV-val, import och filhuvud gick igenom. Checklistans räknare, återläsning och nollställning provades i Node med simulerad lagring.
- ARM64, Android 8+, versionskod 107. Kontrollerat med apksigner v2/v3, zipalign 16 KiB, aapt och unzip. Biblioteket i APK jämfördes byte för byte med det lokala ARM64-bygget.

## På telefon

[ZIP med svensk checklista och APK](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31-zip/AMBR-0.3.0-Preview-31.zip). Öppna HTML-filen lokalt och använd en egen inspelning. [Guide](docs/AMBR_EVOLVE.md#prova-free-chop-och-chop-selection).

- [ ] Prova ett odelat ljud vid 80 BPM. Jämför 0,5 slag och 150 ms. Kontrollera även att ett för kort sökområde begränsar längden.
- [ ] Prova zoom, panorering, båda handtagen och inmatning nära skärmkanterna. Kontrollera Last för flera rader.
- [ ] Jämför Random per anslag och per cykel. Frys före och efter att alla rader spelats. Kontrollera Apply, Save, öppning, Save as Phrase, Reset start och Undo.
- [ ] Prova Current i procent och ms på olika långa chops. Begränsa All Chops till några manuella gränser och prova chop 128.
- [ ] Lyssna på flera spår med Drift och Age. Kontrollera glapp, klick, rader tätt intill varandra, markeringar och minnesanvändning på längre inspelningar.
- [ ] Öppna en kopia av ett äldre projekt, jämför ms-läget med 30b och prova Cancel under uppspelning.

Varken emulator eller fysisk telefon har använts i denna körning.

<a id="preview-31-chop"></a>

# Preview 31 · Kompletterande förstudie av Chop Selection och Free Chop

[Studie](docs/AMBR_CHOP_SELECTION_FREE_CHOP.md) · [Mätvärden](tools/ambr_chop_study/results.txt) · [Fristående modell](tools/ambr_chop_study/model.html). Appen är kvar på 30b. Provkod i tools ingår inte i Android-bygget.

## Reproducera

Linux med C++17, GNU make, Python 3, Node och för webbprovet Playwright med lokal Chromium. Sätt CHROMIUM om sökvägen avviker från /usr/bin/chromium. NDK behövs bara för storleksprovet.

```sh
bash tools/ambr_chop_study/run.sh
python3 tools/ambr_chop_study/check_web.py

# NDK 27.2.12479018
clang="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin"
for cxx in "$clang/clang++" "$clang/aarch64-linux-android26-clang++"
do
  "$cxx" -std=c++17 -Ichipnomad_lib -S -emit-llvm -o - tools/ambr_chop_study/layout.cpp | grep ambr_chop_layout
done

(
  cd tracker
  out=$(mktemp -d)
  files="tests/test_main.cpp tests/test_evolve.cpp tests/test_touch_rhythm.cpp tests/test_edit_history.cpp"
  files="$files tests/test_random_fx.cpp tests/test_sample_age.cpp tests/test_slice_sentinel.cpp tests/test_sample_fx.cpp"
  make -f Makefile.test -j3 BUILD_DIR="$out" TEST_SOURCES="$files" \
    CFLAGS="-std=c++17 -O1 -g0 -DTEST -DTEST_PORTMASTER_INPUT" "$out/run_tests" &&
  ulimit -s 65536 && "$out/run_tests" && "$out/run_tests" '--test-case=*RNS*'
)
```

- **Referensprov i 30b** · 236 av 236 godkända, 566 234 kontroller. Tio fall med RNS i namnet ingår i dessa. Det är ett riktat urval.
- **Isolerat värdprov** · Provberäkningen använder riktiga fönstergränser och oförändrad samplerröst. Kontrollerar fullständig uteslutning av impulser utanför regionen, placering av en impuls inuti, identisk omspelning vid samma tonhöjd efter återläsning, och risken för förlorad slutgräns vid omkonfigurering. 44,1, 48 och 96 kHz, en eller två kanaler och −12, 0 och +12 halvtoner. En separat 16-bytepost används för frysprovet. Ingen CCT skrivs eller läses av provformatet.
- **Webbprov** · Chromium i 320, 390, 450 och 591 CSS-pixlar. HTML i minnet med avstängd nätverksåtkomst, syntetiska pekgester och tysta testfiler. Val av källa, båda lägena för Random, nummer 128, alla fem rörelser, byte av tidsenhet, gränsdragning, frysning av fyra värden, WAV-buffertar för ett och fyra anslag, stopp och felaktig fil. Ingen lyssningsbedömning.
- **ARM64** · Korskompilerade storlekskonstanter för API 26. Ingen Android-körning.

## Acceptansprov i kommande integrerad version

- [ ] **Grundläge.** Öppna en kopia av ett äldre projekt. Kontrollera oförändrat ljud med Classic, RNS, SLI 0 och 128. Markera bara tre av fyra slag. Första slaget ska förbli orört. Kontrollera Bypass, Amount 0, Cancel och Undo/Redo.
- [ ] **Chop Selection.** Prova Equal, Threshold, Lazy och Manual med ojämna bitar. Välj 3–6. Jämför visat och hört nummer, prova första och sista, ett enda nummer och höga nummer över 108. Kontrollera att andra instrument, FX och ursprungsgränser finns kvar.
- [ ] **Free Chop.** Börja med odelat ljud. Vid 80 BPM ska 0,5 slag motsvara 375 ms av originalet. Prova ms, 86,4 BPM, kort trim, ett tyst slut och två täta anslag. Ingen läsning utanför området efter omkonfigurering. Ändra tempo och tonhöjd under spelning. Kontrollera att det nya tempot gäller först vid nästa anslag.
- [ ] **Rörelser.** Prova alla fem med samma källrad flera gånger via Cycle, två spår, olika fraslängder och en transponerad Chain. Jämför Each hit och Each cycle vid samma fas. Slumpen ska kunna upprepa ett värde. Kontrollera Recovery Off och återgången till ankaret.
- [ ] **Minnet.** Testa en fördröjd och en avbruten not med Drift, vila med Activity, Age på rätt region, samt Memory och Interaction. Kontrollera att bara spelade anslag ändrar visningen. Tryck Freeze före första slaget och mitt i en Cycle. Kontrollera vilka rader som verkligen hörts.
- [ ] **Sparande.** Jämför Freeze → Apply med Save as Phrase. Prova delad fras på två spår. Kontrollera båda gränserna efter Save As, omstart, ny BPM och flyttad förekomst. Prova Reset start, ändrade chopgränser, filbyte, trasiga poster, slut på lediga fraser och Undo. Källfrasen ska vara oskadad efter sparad separat kopia.
- [ ] **På telefon.** Lyssna på 8 spår under redigering. Dra gränser nära skärmkanterna, zooma och mät CPU, minne och tappade ljudbuffertar. Kontrollera att markören och faktiskt ljud sammanfaller. Bedöm klick, arbetsflöde och hur enkelt det är att höra önskad variation.

<a id="preview-31"></a>
# Förstudie av Preview 31 · Evolve Sample Start

**Appen är kvar på Preview 30b.** Den [tekniska rapporten](docs/AMBR_EVOLVE_SAMPLE_START_31.md) skiljer mellan dagens funktion, fristående försök och föreslagen integration. Se [protokoll med värden](tools/ambr_start_study/results.txt).

## Reproducera i en separat arbetskopia på Linux

Från projektroten med C++17, GNU make, Python 3 och Node. För gränssnittsprovet behövs dessutom Python Playwright och Chromium. Sätt CHROMIUM om sökvägen avviker från /usr/bin/chromium.

```sh
bash tools/ambr_start_study/run.sh
python3 tools/ambr_start_study/check_web.py

# NDK 27.2.12479018 med ANDROID_NDK_HOME satt till NDK-katalogen
clang="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin"
for cxx in "$clang/clang++" "$clang/aarch64-linux-android26-clang++"
do
  "$cxx" -std=c++17 -Ichipnomad_lib -S -emit-llvm -o - tools/ambr_start_study/layout.cpp | grep ambr_layout
done

# Separat referensprov av befintlig kod i Preview 30b
(
  cd tracker
  out=$(mktemp -d)
  make -f Makefile.test -j3 BUILD_DIR="$out" \
    TEST_SOURCES="tests/test_main.cpp tests/test_evolve.cpp tests/test_touch_rhythm.cpp tests/test_edit_history.cpp" \
    CFLAGS="-std=c++17 -O1 -g0 -DTEST -DTEST_PORTMASTER_INPUT" "$out/run_tests" &&
  ulimit -s 65536 && "$out/run_tests" && "$out/run_tests" '--test-case=*Sample Start*'
)
```

- **Referensprov** · 177 godkända testfall med 552 392 kontroller, därav 12 med Sample Start i namnet och 29 722 kontroller. Ingen ändring av appen. Övriga tester ingick inte.
- **C++ och Node** · run.sh kompilerar en tillfällig kopia av samplerrösten med en separat väg till den föreslagna beräkningen. Inga ändringar i produktionsfiler. Provet omfattar befintligt radurval, 128 chops, Cycle 5, SPT, fryst tid, Recovery Off, positiva gränsvärden från 1 till 4 294 967 295 ramar, exakt trim, sparade jämna och ojämna indelningar samt äldre jämn delning. Beräkningen för stora värden sker utan motsvarande PCM-allokering. Renderingsprovet använder en ensam testimpuls. Inga låtfiler behövs.
- **Webbmodell** · Chromium läste dokumentet i minnet med nätverket avstängt. 320, 390, 450 och 591 CSS-pixlar. Testade visning, 48 px höga kontroller, enheter, radval, alla mönster, byte av varv, sifferfält, syntetisk pekdragning och nypning, tyst mono 16 bitar och stereo 24 bitar, 12-sekundersgräns, uppspelningsbuffertar, stopp och en trasig fil. Filöppning via Androids filhanterare återstår.
- **ARM64** · Korskompilering av storlekskonstanter. Varken APK, emulatorprov eller telefonprov. Kort svensk [prova själv-guide](docs/AMBR_EVOLVE_SAMPLE_START_31.md#prova-utan-att-installera).

## Acceptansprov först när en integrerad version finns

- [ ] **Äldre projekt.** Jämför samma projekt i 30b och testversionen. Kontrollera Classic, noter med fast start, Freeze, Cycle, delade fraser och även återöppning utan ändring. Kontrollera version i filen och jämför anslag mot referensen.
- [ ] **Två regioner.** Markera två olika långa chops. Prova Together, 10–30 %, fyra takter ut och fyra hem. Jämför med tabellen i rapporten vid samma förflutna tid. Växla till ms med olika rader i fokus. Byt tillbaka direkt och kontrollera att precisionen bevaras.
- [ ] **Rörelser.** Prova alla fem i båda enheterna med en not, samma chop på flera rader och olika chops. Testa Recovery Off över flera varv. Kontrollera att ett korrekt fryst förlopp återskapas efter stopp och ny öppning.
- [ ] **Gränser.** Prova 4 ms, 20 ms, en lång stereoinspelning, mycket täta manuella gränser och chop 128. Testa Equal, Threshold, Lazy och Manual. Kontrollera att startpunkten alltid ligger i rätt region, även när båda gränserna sammanfaller.
- [ ] **Markör.** Lås raden. Låt andra rader spela och prova Drift, Cycle, Activity, Pitch, Memory och Chain-transponering. Kontrollera att markören motsvarar faktiskt spelad start, även vid uteblivet anslag, snabba omstarter och avbrutet utkast.
- [ ] **Kopia och återställning.** Frys över 50 ms och över 6,6 sekunder. Prova Apply, Save as Phrase, Reset start på en not, Undo/Redo, Save As, återöppning och ändrad trim. Verifiera att kopian inte ändrar originalet. Testa slut på lediga fraser och avsiktligt felaktiga fält.
- [ ] **Telefon och hörlurar.** Prova tunna transienter, röst och tysta slut med 8 spår under uppspelning. Dra båda handtagen nära kanterna, nyp och byt rad. Lyssna efter klick, hopp, fel chop eller avbrott. Mät CPU, tappade ljudbuffertar och minne vid upprepade redigeringar.

# AMBR 0.3.0 Preview 30b

## Automatiska prov

- 158 riktade Linuxprov med 551 653 godkända kontroller. Urvalet inkluderar BPM, Root Note, Musical Key, Evolve, Memory och Interaction. `tracker/tests/test_tempo_detect.cpp` kontrollerar bland annat 63 kombinationer av puls och samplingsfrekvens, motfas, brus, tystnad, otillräckligt underlag, tempobyte, trimgränser, avbrott, långa utdrag, halvtempo, dubbeltempo, kända takter och återläsning av 86,4 BPM från CCT. `test_touch_direct.cpp` kontrollerar också decimalvisning vid Tap tempo.
- Separat syntetiskt kontrollprov med samma impulsgenerator. Avvikelsen låg inom 0,1 BPM i 119 jämna fall och 24 fall med sinusformad tidsvariation på 5–20 ms. Inget tempoförslag i 168 prov med tystnad, brus eller stationär sinus. Dessa resultat beskriver syntetiska signaler och kan inte användas som träffsäkerhet på musik.
- `bash scripts/test-touch-input.sh` godkänt. Simulerade tryck på fyra skärmbredder inklusive växling mellan tonart och tempo, val av antal takter vid tystnad, extern klocka, Cancel, Apply, ändring av PCM i samma minne och bibehållen grundton. Node kontrollerade tio kryssrutor, anteckningar, omladdning och nollställning med och utan tillgång till lagring.
- Ingen emulator, fysisk telefon eller egen musikinspelning har använts i dessa prov.

## Telefonprov

- [ ] **01 · Välj en sampling** Packa upp ZIP och installera APK. Preview 30a kan ligga kvar. Gör Save As på en kopia av ett eget projekt. Ladda en egen loop eller en skärminspelning via Sample → Load sample. Välj gärna 8–16 sekunder med tydliga slag och ett tempo du känner till. Skriv upp projektets nuvarande BPM.
- [ ] **02 · Hitta tempot** Välj samplingen i Instr. Tryck Root Note eller den sparade tonen, exempelvis Root F4. Tryck Auto Detect. Om Sample Key visas, tryck på BPM-raden över Auto Detect. En tydlig puls kan öppna Sample BPM direkt. Om du ser tonväljaren, tryck på BPM-raden under Preview. Anteckna tempot eller meddelandet.
- [ ] **03 · Jämför halvtempo och dubbeltempo** Tryck Half, Auto och Double. Vid 86,4 BPM ska du få ungefär 43,2, 86,4 och 172,8 BPM. Flera tryck på Half ska ge samma värde. Jämför med pulsen du själv räknar i musiken. Preview spelar originalet. Projektets tempo ska ligga kvar.
- [ ] **04 · Avbryt och bekräfta** Välj ett värde som skiljer sig från projektets. Tryck Set Project BPM och sedan Cancel. Kontrollera att det gamla tempot är kvar. Kör analysen igen och välj Set Project BPM → Apply. Se att rätt värde visas i Phrase och Song. Lyssna på låten. Uppspelningshastigheten för vanliga samplingar ska vara oförändrad.
- [ ] **05 · Räkna takter på en exakt loop** Trimma från första slaget fram till nästa etta efter fyra hela takter i 4/4 och bekräfta trimningen. Kör Auto Detect igen. Öppna Sample BPM, välj 4 under Exact loop (4/4 bars). Om fyra takter är 12 sekunder ska du få 80 BPM. Tryck 2 för 40 BPM och 8 för 160 BPM. Välj Auto för att återgå till analysen om den hittade en puls.
- [ ] **06 · Kontrollera att rätt del används** Analysera två olika trimmade delar av samma längre ljud. Välj gärna en del med tydliga trummor och en med få slag. Kontrollera längden i sekunder i Sample BPM. Om två delar har olika tempo, testa även hela ljudet och anteckna om du ser BPM varies.
- [ ] **07 · Prova ett svårt ljud** Prova tystnad, en ensam stadig ton eller ett kort engångsljud. Kontrollera om AMBR avstår från att gissa. Prova sedan en ojämn inspelning. Om du ser BPM / Count bars eller BPM varies, tryck på raden. Takträkning fungerar även när pulsen är otydlig. Använd den bara för en exakt avgränsad takt eller loop.
- [ ] **08 · Kontrollera tonart och grundton** Använd en längre sampling med både skiftande ackord och slag. Öppna Sample Key och gå till BPM-raden. Prova Half. Gå tillbaka via Sample Key och välj en tonart. Kontrollera att Copy eller Set Project Key → Apply lämnar projektets BPM orört. Ett separat tempoändringsprov ska lämna Project Key och Root Note orörda.
- [ ] **09 · Byt ljud under analys** Spela upp projektet och starta Auto Detect på ett långt stereoljud. Gå genast tillbaka, byt instrument och analysera igen. Kontrollera att resultatet hör till rätt ljud. Anteckna väntetid, telefonmodell och eventuella ljudglapp. Testa också i flygplansläge.
- [ ] **10 · Spara och öppna igen** Bekräfta ett tempo med en decimal om möjligt. Öppna och stäng BPM-inmatningen utan att skriva något. Värdet ska ligga kvar. Spara via Song → Save, stäng och öppna projektet igen. Kontrollera tempot. Prova sedan ett vanligt heltal och långtryck på BPM för Tap tempo på en kopia.

# AMBR 0.3.0 Preview 30a

## Automatiska prov

- 147 godkända riktade Linuxprov med 551 356 kontroller för bland annat Musical Key, Root Note, Evolve, Memory och Interaction. `tracker/tests/test_musical_key.cpp` använder samma typer av syntetiska spektra som förstudien. I åtta grupper med 24 fall fanns referenstonarten bland de två första förslagen i 192 av 192 fall. Avstod i samtliga 24 fall med 56 cents förskjutning. Detta mäter täckning inom paret. Det mäter varken träffsäkerheten för första raden eller förmågan att avgöra dur mot moll i inspelad musik.
- Tystnad, brus, en ton, två olika tonartsavsnitt, exakt trim, avbrott, återöppning, motfas och 8–192 kHz. Simulerad inklistring i en annan fras med annat instrument, Custom, Cancel, Apply, oförändrad Project Key och bevarad Root Note.
- `bash scripts/test-touch-input.sh` godkänt. Verkliga tryckhanterare med simulerad uppspelning, redigeringshistorik och träffytor vid 320, 412, 591 och 1080 pixlars bredd. Kontroll i Node av testlistans tio kryssrutor, anteckningar, omladdning och nollställning med och utan tillgång till lagring.
- Ingen emulator, fysisk telefon eller användarinspelning ingår i dessa prov.

## Telefonprov

- [ ] **01 · Välj ett musikstycke** Packa upp ZIP och installera APK. Preview 30 kan ligga kvar. Gör Save As på en kopia av ditt projekt. Ladda ett eget musikstycke via Sample → Load sample. Välj gärna 8–16 sekunder med tydliga ackord som växlar. Anteckna instrumentnumret.
- [ ] **02 · Analysera** Öppna Instr, välj instrumentet och tryck på Root Note eller den redan sparade tonen. Tryck Preview och lyssna på avsnittet. Tryck Auto Detect. Vid tydligt underlag visas Sample Key med två eller tre förslag. Anteckna alla förslag eller meddelandet du får. Om svar saknas, prova ett längre avsnitt med mer melodi.
- [ ] **03 · Jämför och avbryt** Tryck på de två första förslagen i tur och ordning. Tonerna på raden under ska vara samma, med olika startton. Major är dur och Minor är moll. Känn efter vilken ton som låter som hemma. Preview spelar samma källa hela tiden. Tryck Cancel. Kontrollera att Root Note och Project Key är kvar som tidigare.
- [ ] **04 · Kopiera till en annan fras** Analysera på nytt. Tryck på ett förslag och låt Copy for Phrase vara markerat. Tryck Copy. Öppna en annan fras med till exempel ett stämt basljud. Välj Phrase → Menu → Evolve → + Parameter → Pitch. Om Pitch redan är aktiv, öppna detaljerna via namnet. Tryck på raden med Project Key, Phrase eller Classic. Tryck Paste … to Ph. Kontrollera instrumentnumret i raden och att This Phrase blir valt.
- [ ] **05 · Lyssna före Apply** Använd en vanlig sampling med rätt Root Note, Speed 100 %, Loop av och utan rad-FX. Välj Rotate, Both och 7 st i Pitch. Spela tillsammans med musiksamplingen. Växla Bypass för att jämföra. Cancel ska lämna frasen som den var. Klistra in igen, tryck Apply och kontrollera att övriga frasers tonart är oförändrad.
- [ ] **06 · Byt Project Key** Låt en fras följa Project Key med Rotate. Behåll This Phrase i en annan. Analysera musiken igen, välj en tonart och tryck Set Project Key. Kontrollera antalet Linked phrases. Testa Cancel först. Upprepa och tryck Apply. Kontrollera att frasen som följer projektet får den nya tonarten medan undantaget ligger kvar.
- [ ] **07 · Prova en ensam ton** Ladda ett ljud som håller en tydlig ton. Tryck Instr → Root Note → Auto Detect. Du bör se ton, oktav och frekvens. Kontrollera Preview, välj en annan ton manuellt och tryck Cancel. Prova sedan Apply. Samplets hastighet och originaltonhöjd ska vara oförändrade.
- [ ] **08 · Byt avsnitt** Kopiera ett förslag på nytt. Ändra Trim på samma instrument och bekräfta. Det gamla Paste-valet ska nu försvinna i Pitch. Analysera den nya delen. Jämför en harmonisk del, ett trumintro och en mycket kort del. Tonartsanalysen kräver minst cirka 1,6 sekunder. En enstaka ton kan fortfarande kännas igen.
- [ ] **09 · Avbryt under uppspelning** Starta låten. Kör Auto Detect på ett längre stereoljud. Gå genast tillbaka och välj ett annat instrument. Starta en ny analys. Lyssna efter avbrott och kontrollera att bara resultatet från det aktuella instrumentet visas. Anteckna telefonmodell och eventuella ljudglapp.
- [ ] **10 · Spara och öppna igen** Bekräfta en egen tonart med Apply i en fras och en annan tonart för projektet. Välj Song → Save, stäng och öppna projektet igen. Kontrollera båda valen och instrumentens Root Note. Ett tillfälligt kopierat förslag ska vara borta. Prova också i flygplansläge.

# Förstudie för Preview 30a • Musical Key Detection

- [Studie](docs/AMBR_MUSICAL_KEY.md) och [mätvärden](tools/ambr_key_study/results.txt). Linuxprov med Preview 30:s detektor och 468 jämförelser av tillåtna intervall i PitchPlan. 216 syntetiska testfall för dur och moll, ytterligare kontroller för bland annat tystnad, enskilda toner, ackord, motfas och olika tonala avsnitt. Tidsprov av befintligt FFT-bibliotek.
- Fristående prototyp i Chromium utan nätverk. Filval, analys, rensning, intervall, avbrott, 16/24-bitars PCM och fyra skärmbredder. Den publicerade appen har inte ändrats. Ingen ny APK.
- [ ] Öppna den nedladdade HTML-filen på en telefon. Prova egna musikavsnitt och anteckna vilka förslag som går att använda i en annan fras. Jämför minst två avsnitt ur samma ljud.
- [ ] Utvärdera felaktiga tonarter, antal svar och hur ofta analysen avstår på en oberoende uppsättning med kända tonarter. Prova avbrott, minne och samtidig uppspelning i en eventuell Androidprototyp.

# AMBR 0.3.0 Preview 30

## Automatiska prov

- 15 testfall för Evolve Pitch med 54 722 godkända kontroller i Linuxbygget. De nya proven täcker fem rörelser, tre riktningar, åtta skalval, två transponeringar och frysta kopior. Jämförelse av faktisk uppspelningsposition från F till G med vanlig not och chop 128. Prov av samma fras på tre Chain-rader, upp till 128 steg, Cycle och ändrad projekttonart mitt i uppspelning.
- CCT 34 med ärvande fras, undantag, enbart projekttonart, Custom, felaktiga fält och återgång till äldre format. Simulerad redigering med Apply, Cancel, Bypass, Inherit och sista tillåtna ton. Träffytor vid 320, 412, 591 och 1080 pixlars bredd. scripts/test-touch-input.sh gick igenom.
- Krysslistans tio rutor, räknare, anteckningar, omladdning och nollställning provades i Node med simulerad lagring och utan lagring. Ingen emulator eller fysisk telefon har använts.

## Telefonprov

- [ ] **01 · Förbered en kopia** Packa upp ZIP-filen och installera APK:n på en ARM64-telefon med Android 8 eller senare. Låt Preview 29 ligga kvar. Välj din samplingsmapp. Öppna ett projekt, välj Save As och ge kopian ett nytt namn.
- [ ] **02 · Grundton och startläge** Välj en sampling med en tydlig ton, gärna F4. Kontrollera Instr → Root Note med Preview och ange rätt ton manuellt eller via Auto Detect → Apply. Använd Speed 100 %, Pitch 0, Fine Tune 0, Loop av och Transp +0 i Chain. Sätt fyra C-4 med samma instrument och Volume 100 på rad 1, 5, 9 och 13 i en ny fras. Spela och lyssna på utgångsläget.
- [ ] **03 · Hör en tydlig höjning** Öppna Phrase → Menu → Evolve → + Parameter → Pitch. Välj Together, Up, 7 st, Duration 1 Bar och Recovery Off. Tryck på Project Key, välj D och Minor Pent. Tryck på < Pitch. Lyssna minst två varv. Med ett F4-sample ska anslagen gå via skaltoner till C5. Växla Bypass för att höra F4 igen. Apply sparar inställningarna.
- [ ] **04 · Rörelser och riktning** Öppna Evolve igen, tryck på namnet Pitch och sätt Recovery till 1 Bar. Lyssna flera varv per val. Rotate växlar vilka anslag som ändras mest. Random ger egna mål per cykel. Wander tar närliggande toner. Wave går som en våg genom raden av anslag. Together ger samma intervall. Jämför Up, Down och Both.
- [ ] **05 · Projektet och en egen fras** Aktivera Pitch i tre olika fraser. Låt två följa Project Key. I den tredje väljer du This Phrase och en egen skala, sedan Apply. Byt Project Key från en av de två första. Båda ska följa ändringen. Den tredje behåller sitt val. Öppna dess tonart och tryck Inherit. Nu ska den följa projektet igen.
- [ ] **06 · Custom och gränser** Välj This Phrase → Free, grundton F och sedan Custom. F är vald. Prova att ta bort F. Den sista tonen ska finnas kvar. Lägg till G och välj Up. Med F4 som start och 1 st som gräns ska AMBR visa att det saknas ett mål. Öka till 2 st. G ska nu gå att nå. Med två olika toner och Together kan No common shift visas. Då står båda still.
- [ ] **07 · Chops och okänd grundton** Använd en choppad sampling och välj två tydligt olika chops, gärna även chop 128. Aktivera Pitch med Up och 7 st. Varje anslag ska behålla sitt ljud och chopnummer. Välj ett instrument med Root Note Unset och en skala med flera möjliga mål. Relative (no root) innebär att rörelsen använder skalans intervall.
- [ ] **08 · Samma fras i Chain** Lägg samma fras på två rader i Chain med Transp +0 och +2. Använd ett vanligt samplat instrument med transponering på. Välj Together, Up, 7 st och Custom med bara G. Med ett C4-sample och C-4 som not ska båda förekomsterna nå G efter Duration med Recovery Off.
- [ ] **09 · Cancel, Freeze och kopia** Ändra tonart under uppspelning. Lyssna från nästa anslag och tryck Cancel. Kontrollera att tidigare tonart och frasinställningar är tillbaka. Välj Freeze → Apply på en rörelse. Öppna igen och välj Save as Phrase (copy). Kontrollera att kopian behåller de frysta förskjutningarna och att originalet finns kvar.
- [ ] **10 · Spara och öppna igen** Spara projektkopian via Song → Save, stäng och öppna på nytt. Kontrollera Project Key, Custom, egna undantag, Freeze och kopian. Prova även ett äldre projekt med Pitch. Det ska öppnas med Classic och låta som tidigare. Anteckna om du hör klick eller felaktiga toner.

# AMBR 0.3.0 Preview 29

## Automatiska prov

- Hela Linuxkörningen godkände 1 690 av 1 690 testfall samt livslängdstesterna för Stretch och Beads.
- Sju Root Note-fall med 209 godkända kontroller i Linuxbygget. Syntetiska mättoner, avklingande övertoner, ostämda toner, tysta och motfasiga kanaler, brus, korta ljud och ackord. Kontroll vid 8, 16, 22,05, 44,1, 48, 96 och 192 kHz.
- Verifierade manuell korrigering, avbruten analys, samplebyte, normaliserade och exakta trimgränser, ogiltig och saknad grundton, CCT och CNI. En 44,1 kHz testsignal renderad vid 48 kHz gav samma ljudvärden och samma uppspelningsposition med och utan angiven grundton.
- scripts/test-touch-input.sh kontrollerade navigering, träffytor och redigering med simulerad ljudutgång. Ingen emulator eller fysisk telefon har använts.

## Telefonprov

- [ ] **01 · Öppna instrumentet** Använd en kopia av ett eget projekt. Välj Instr och tryck på en plats med ett samplat instrument. Tryck på Root Note mellan instrumenttypen och Delete. Saved ska visa Unset för ett äldre sample. På en synt ska det saknas Root Note.
- [ ] **02 · Hitta en känd ton** Välj en ren bas- eller pianoton som du vet namnet på. Tryck Auto Detect. Kontrollera ton och oktav, exempelvis A4 för 440 Hz. Anteckna om den väljer rätt ton men fel oktav. Saved ska vara oförändrat tills du godkänner förslaget.
- [ ] **03 · Lyssna och korrigera** Tryck Preview för att höra det trimmade ljudet i originalhastighet. Tryck på F och sedan 4 i oktavraden. Root Note ska visa F4. Tryck Apply. Instrumentlistan ska visa Root F4. Öppna den igen och kontrollera Saved.
- [ ] **04 · Jämför med Phrase** Spela upp en C-4 med samma instrument före och efter en ändrad grundton. Lyssna även på en annan not och en chop om du har en. Tonhöjd, längd och vald chop ska vara desamma som tidigare.
- [ ] **05 · Avbryt och rensa** Byt ton och tryck Cancel. Öppna igen och kontrollera att den tidigare tonen är kvar. Tryck Clear och Cancel, kontrollera igen. Tryck sedan Clear och Apply. Fältet ska återgå till Root Note och Saved till Unset.
- [ ] **06 · Kontrollera trimningen** Använd en egen inspelning med två olika toner efter varandra. Trimma till den första i Sample och kör Auto Detect. Flytta trimningen till den andra och kör igen. Förslaget ska följa den hörbara delen. För chops analyseras instrumentets hela trimmade område.
- [ ] **07 · Prova ett otydligt ljud** Välj ett brusljud, en kort hi-hat eller ett ackord. Ange en grundton manuellt och välj Apply. Öppna igen och tryck Auto Detect. Titta efter No clear single note eller en osäker bedömning. En tydlig delton kan också ge ett förslag. Cancel ska alltid behålla det sparade värdet.
- [ ] **08 · Byt ljud under analysen** Starta Auto Detect. Gå direkt tillbaka och välj ett annat instrument. Ett sent svar får aldrig ändra det nya instrumentet. Om du vill testa att byta ut en WAV, gör det i en projektkopia. Den nya filen ska börja utan grundton.
- [ ] **09 · Spara och öppna igen** Ge två instrument olika grundtoner och tryck Apply för varje instrument. Använd Save As, stäng projektet och öppna kopian igen. Kontrollera att båda visar rätt ton och oktav. Originalprojektet ska vara oförändrat.
- [ ] **10 · Testa under uppspelning** Starta en loop med flera spår. Kör Auto Detect flera gånger på ett långt ljud. Byt flik, prova Cancel och testa Preview. Lyssna efter avbrott, sprak eller att låten byter tempo. Anteckna telefonmodell och ljudtyp om något går fel.

# AMBR 0.3.0 Preview 28

## Automatiska prov

- Makefile.test på Linux, GCC med -O2. Första hela körningen gav 1 683 av 1 683 godkända fall samt godkända livslängdstester för Stretch och Beads. Det utökade urvalet för Evolve, Memory och Interaction gav 127 av 127 godkända fall och 499 324 kontroller efter tillägget för export.
- Alla 30 kombinationer av rörelsemönster, riktning och enhet kontrollerades med återgång, frysning och gränser för tidsförskjutningen. Två korta numeriska testpulser per takt renderades vid 8 kHz både med aktiv frysning och som fast fraskopia. Anslagen låg inom en ljudram från de beräknade tiderna. Separata kontroller av 250 ms och ett beat vid 80 och 120 BPM använder absoluta förväntade tider.
- Verifierade tidigare och senare anslag över intilliggande fraser, återstart av Chain, två anslag som byter ordning och en exakt kollision på samma spår. I provet med Cycle, Swing, Microtiming och Drift låg ett sjunde slag precis vid den första mätningens slut. Fönstret förlängdes från 190 till 208 tick. Alla fyra Drift-fallen hade då sju slag både med och utan Timing. Två olika storlekar på ljudblock gav samma anslagstider.
- Verifierade förhandslyssning, Bypass, Cancel, Apply, äldre projekt, varianter av felaktiga CCT 33-fält, återgång till CCT 21 och sparad chop 128 med ±375 000 mikrosekunder. Vid 44,1 och 48 kHz jämfördes WAV och separat spår med uppspelning. Förskjutningen var ett halvt beat åt båda håll vid 120 BPM. Första Androidkompileringen hittade ett felstavat variabelnamn för tempot i panelen, vilket rättades.
- Reglagens geometri, synliga val och träffytor testades med simulerade bredder från 320 till 1080 pixlar. scripts/test-touch-input.sh samt ProjectReplace, WavTap, AudioImport och AudioExtract godkändes. Krysslistans räknare, lagring och nollställning provades i Node med simulerade webbläsarobjekt.
- Extra belastningsprov på delad Linuxvärd med åtta spår, Cycle, länkad Drift, Age, Memory och Timing på 250 ms eller ett beat. Två mätningar på 60 s per variant vid 48 kHz, 123 BPM och 256 ljudramar. Ljudets kontrollsumma matchade före och efter återanvändning av beräknade Drift-positioner. Ljudtrådens CPU-tid gick från 13,4–13,8 till 7,2–7,3 % av en kärna. Inga anrop till de övervakade allokeringsfunktionerna under rendering. Enstaka ljudblock tog fortfarande längre tid än 5,33 ms på värden. Mät även på telefon under pågående redigering.
- Installation, beröring, ljudkvalitet och långtidsstabilitet återstår på fysisk telefon. Ingen Androidemulator har använts.

## Telefonprov

Använd ett eget kort ljud utan andra effekter, Loop av och Speed 100 %. Välj 80 BPM och 16 steg. Lägg en jämn puls på T1, exempelvis på 01, 05, 09 och 13. Lägg samma korta ljud på 05 och 13 på T2. Ange instrument och Volume 100 på båda. Lyssna på båda spåren.

- [ ] **01 · Börja på T2** Spela frasen. Öppna Phrase → Menu → Evolve → + Parameter → Timing. Du ska se Rotate, Both och ms. Tryck på namnet Timing för att fälla ihop och öppna valen. Inga noter ska flyttas i rutnätet.
- [ ] **02 · Hör förskjutningen** Välj Together, Behind och 125 ms. Ställ Duration på 1 Bar och Recovery på Off. Vid 80 BPM tar uppgången tre sekunder. Därefter ska T2 höras tydligt efter T1. Jämför med Bypass. Prova Ahead. T2 ska då höras före T1.
- [ ] **03 · Jämför ms och Beats** Välj Behind och Beats. Tryck 1/2. Vid 80 BPM motsvarar det 375 ms eller två steg. Slagen på 05 och 13 ska höras på 07 och 15. Välj Apply och ändra till 120 BPM. Förskjutningen ska fortfarande vara två steg, nu 250 ms. Återgå till 80 BPM.
- [ ] **04 · Justera med fingret** Välj ms. Dra på värdet. Du ska nå 30 ms ungefär mitt på skalan och 250 ms längst till höger. Prova 5–15 ms och lyssna efter små förändringar. Släpp vid noll för att ta bort Timing. Cancel ska återställa det sparade läget.
- [ ] **05 · Jämför rörelsemönstren** Använd en ny T2-fras med korta slag på 01, 03, 05, 07, 09, 11, 13 och 15. Välj Both, 75 ms, Duration 2 Bars och Recovery 2 Bars. Lyssna minst 24 sekunder per läge. Rotate flyttar mönstret. Random byter mål var fjärde takt. Wander låter varje not röra sig självständigt. Wave skickar rörelsen genom frasen. Together ger gemensam riktning.
- [ ] **06 · Prova en markering** Avbryt. Dra över radnumren 05–09 och välj Evolve. Ställ Together, Behind, 100 ms och Recovery Off. Bara slagen på de valda raderna ska flytta sig. Lägg till Velocity och jämför utan att stoppa.
- [ ] **07 · Passera en frasgräns** Använd en egen ny fras på T2 med bara ett slag på rad 15. Låt samma fras återkomma. Välj Together, Behind, 1 beat, Duration 1 Bar och Recovery Off. Efter uppgången ska slaget höras på 03 i nästa takt. Prova även Ahead med ett slag på 03. Lyssna efter dubbelanslag när loopen vänder.
- [ ] **08 · Frys och spara** Välj Wander och tryck Freeze när du hör ett bra läge. Lyssna flera varv. Tryck Apply, spara projektet med Save As och öppna det igen. Jämför sedan med Freeze → Save as Phrase (copy) vid samma tempo. Kopian ska ha fasta tider.
- [ ] **09 · Prova ett högt chopnummer** Om du har 128 chops, välj chop 128 på 05. Prova Together, Ahead och 100 ms. Jämför med Bypass. Chopnumret och vågformens markörer ska ligga kvar.
- [ ] **10 · Jämför med Preview 27** Öppna en kopia av ett äldre projekt med Timing. Classic ska vara valt. Prova att byta till Wave och välj Cancel. Kontrollera återigen Classic och det gamla värdet. Rapportera missade slag, dubbelanslag eller störningar med spår, steg, tempo och inställningar.

# AMBR 0.3.0 Preview 27

## Resultat på Linux

- Makefile.test med GCC och -O2 gav 1 673 av 1 673 godkända fall och 143 801 837 kontroller. Stretch och Beads klarade separata livslängdstester.
- Urvalet Evolve, Memory och Interaction gav 117 av 117 godkända fall och 426 190 kontroller. Nya tester täcker rörelsemönster, återgång, hörbar förhandslyssning i motorns utdata, Apply, Cancel, Freeze, Memory, Follow Velocity, Save as Phrase samt läsning och felkontroll av CCT 32. Urvalet täcker samtliga 128 chops. Chop 128 testades också med renderad ljudsignal.
- scripts/test-touch-input.sh samt Java-kontrollerna ProjectReplace, WavTap, AudioImport och AudioExtract godkändes. [APK och ZIP](BUILD.md) kontrollerades. Ingen körning på Androidemulator eller fysisk telefon.

## Mätning av dynamik

Kör `bash tools/ambr_stability/run.sh velocity` med GCC på Linux. Provet använder enbart numeriska signaler i minnet. Två eller åtta jämna slag per takt vid 80 BPM, 48 kHz stereo. Fyra takter upp och fyra tillbaka. För varje slag jämförs effektivvärdet under 125 ms efter mixning med samma fönster utan Evolve. Provet kördes med kort brus, låg puls och avklingande ton, både ensamma och med en samtidig låg puls på ett andra spår.

Tabellen visar medianen av avståndet mellan den största och minsta dämpningen per takt i dB. Åtta brusanslag, 16 startvärden, totalt 128 takter per ruta. Den första kontrollen använde medianen för alla slag och föll på Rotate 50 % (1,55 dB). Det måttet beskriver den allmänna dämpningen, medan en jämn volymsänkning kan ge noll skillnad mellan slagen. Mätprogrammet redovisar därför båda värdena. Det kräver över 3 dB mellan slagen i de nya lägena från 50 % i detta prov.

| Velocity | Classic | Rotate | Wander | Random |
| --- | --- | --- | --- | --- |
| 25 % | 1,62 | 2,53 | 1,98 | 1,89 |
| 50 % | 3,98 | 9,94 | 7,76 | 7,41 |
| 75 % | 6,18 | 18,47 | 14,42 | 13,77 |
| 100 % | 7,14 | 30,23 | 23,60 | 22,53 |

Förhandslyssning och tillämpad fras gav identiska mätvärden för åtta brusanslag vid första startvärdet i solo och mix. Högsta absoluta signalvärdet i hela provet var 0,113323 av 1. Ingen klippning i provet. Med en oförändrad baspuls på exakt varje slag minskade avståndet i **hela mixen** till 0,70 dB för Rotate vid 50 % i första körningen. Lyssna därför både i Solo och med alla spår. Upplevd hörbarhet återstår att bedöma.

## Telefonprov

Använd ett eget kort ljud, till exempel en hi-hat. Välj Speed 100 %, Loop av och inga andra effekter. Börja med en 16-stegsfras vid 80 BPM. Lägg samma instrument på 01 och 09 med Volume 100 på båda. En takt tar tre sekunder.

- [ ] **01 · Börja neutralt** Spela frasen. Öppna Phrase → Menu → Evolve. Kontrollera att inget är aktivt. Välj + Parameter → Velocity. Rotate 50 % ska vara valt. Tryck på namnet Velocity om du behöver visa valen igen.
- [ ] **02 · Jämför två slag** Välj Duration 1 Bar och Recovery Off. Tryck Stop och Play. Efter första takten ska 01 vara tydligt svagare och 09 kvar på ursprungsnivån. Jämför med Bypass. Prova 25, 50, 75 och 100 %.
- [ ] **03 · Flytta accenterna** Välj Rotate 50 %, Duration 1 Bar och Recovery 1 Bar. Starta från början. Vid första toppen är 01 svag. Två takter senare har rollerna bytts. Prova även med övriga spår på.
- [ ] **04 · Lyssna på Wander** Välj Cancel. Lägg samma ljud även på 03, 05, 07, 11, 13 och 15. Öppna Evolve igen, lägg till Velocity och välj Wander 65 %. Välj Duration och Recovery 4 Bars. Lyssna minst 24 sekunder. Olika slag ska röra sig i egen takt.
- [ ] **05 · Jämför med Random** Välj Random 75 %, Duration 2 Bars och Recovery Off. Efter två takter ska styrkorna stanna. Välj Recovery 2 Bars. Nu ska nya mål höras efter hela förlopp på fyra takter. Växla till Wander och tillbaka under uppspelning.
- [ ] **06 · Behåll ett bra läge** Tryck Freeze när du hör en variation du gillar. Lyssna över flera varv. Välj Apply, spara med Save As och öppna igen. Kontrollera nivåerna. Välj sedan Evolve → Save as Phrase (copy). Jämför kopian med den frysta frasen.
- [ ] **07 · Prova höga chops** Om du har 128 chops, använd chop 128 på 01 och 108 på 09 i en ny fras. Välj Rotate 75 %, Duration 1 Bar och Recovery Off. Båda ska räknas. Jämför 01 med Bypass efter en takt. Chopnumren ska vara kvar.
- [ ] **08 · Öppna ett äldre projekt** Välj ett projekt med sparad Velocity från Preview 26 eller tidigare. Kontrollera Classic och jämför med tidigare version. Växla till Wander och tryck Cancel. Öppna igen. Classic ska vara kvar. Använd Save As före nya ändringar.

# AMBR 0.3.0 Preview 26

## Resultat på Linux

- Makefile.test med GCC och -O2 gav 1 667 av 1 667 godkända fall och 143 787 789 kontroller. Ett första delbygge under pågående ändring av Batch avbröts i fraslängdsprovet. Efter ombyggnad godkändes både det isolerade provet och hela sviten. Separata livslängdstester för Stretch och Beads godkändes.
- Urvalet Evolve, Memory och Interaction gav 111 av 111 godkända fall och 412 142 kontroller. Testerna omfattar bland annat neutral öppning, väljaren, återöppning, Apply off, Cycle, blandade chopnummer, kombinationer med Freeze och pekgeometri vid 320, 360, 412 och 1080 pixlars bredd. Gestmarginalerna var simulerade.
- scripts/test-touch-input.sh samt Java-kontrollerna ProjectReplace, WavTap, AudioImport och AudioExtract godkändes. Ingen ny verifiering på emulator eller fysisk telefon.

## Telefonprov

Använd ett eget kort ljud med Speed 100 %, Loop av och utan FX. Lägg två noter i en ny fras på rad 01 och 09 med instrumentnummer och Volume 100 på båda. Aktivera gärna Androids gestnavigering. Använd Save As för äldre projekt.

- [ ] **01 · Öppna en ny fras** Välj Phrase → Menu → Evolve medan frasen spelar. Du ska se 2 hits selected och + Parameter. Kontrollera att ljudet är oförändrat och att Velocity, Duration och Recovery är dolda.
- [ ] **02 · Välj Memory ensam** Tryck + Parameter → Memory. Kontrollera att Healing visas och att Velocity, Duration och Recovery fortfarande är dolda. Tryck Cancel och öppna igen. Inga val ska ha sparats.
- [ ] **03 · Prova ändlägena** Välj + Parameter → Velocity. Dra från siffran till 100 % och tillbaka till 99 %. Dra vidare till 1 % och 0 %. Linjen ska sluta innanför skärmkanten. Telefonens bakåtgest ska inte starta.
- [ ] **04 · Vänd utan att släppa** Håll kvar vid 0 % och dra tillbaka till 50 %. Velocity ska ligga kvar på samma rad. Dra ned och släpp vid 0 %. Velocity, Duration och Recovery ska försvinna.
- [ ] **05 · Kontrollera markeringen** Stäng med Cancel. Dra över radnumren 01–09 och välj Evolve. De två noterna räknas. Tomma rader hoppas över. Välj Timing som enda parameter och tryck Apply. Öppna igen. Bara Timing ska vara aktiv.
- [ ] **06 · Prova Cycle** I en ny fras med samma två slag, välj Cycle 4. Öppna Evolve och välj + Parameter. Velocity ska visa 1/2. Välj Velocity. Med detaljer öppna ska hjälpen ange Cycle. Stäng med Cancel.
- [ ] **07 · Kontrollera en sparad fras** Öppna frasen med Timing via Menu → Evolve. Prova att ta bort Timing och tryck Cancel. Öppna igen och kontrollera att Timing finns kvar. Upprepa och välj Apply off. Nu ska den vara borta.
- [ ] **08 · Jämför med 25a** Öppna en kopia av ett äldre projekt med sparad Evolve. Jämför inställningar, eventuella frysningar och ljud. Prova att ändra medan flera spår spelar och lyssna efter avbrott.

# AMBR 0.3.0 Preview 25a

## History • fristående förstudie

- **Godkänt på Linux i två körningar.** [Motorprovet](tools/ambr_history/probe.cpp) jämförde Freeze med en rad per spelat anslag och kontrollerade sparning och öppning med Cycle 4, 5 och 7. Vid 80 och 120 BPM gav omrendering med samma redigering noll avvikelser i totalt 5 760 000 kanalvärden. Tio läsningar per tempo ur en cirkulär ljudbuffert motsvarade referensen. För gamla och framtida läsningar avvisades. [Mätvärden](tools/ambr_history/results.txt) och [avgränsningar](docs/AMBR_HISTORY.md).
- **Godkänt i Chromium på Linux.** Den ljudlösa modellen provades vid 320, 360, 412 och 768 pixlars bredd. Kontrollerna omfattade taktval, jämförelse med Freeze, redigering av en simulerad kopia, ångring och läsning av rapporten utan horisontell överrinning.
- **Kör igen** med `bash tools/ambr_history/run.sh` från projektroten på Linux med GNU Make, GCC med C++17, GNU ld och plats för ett separat bygge i TMPDIR. Skapa fristående HTML med Python 3 och Pandoc via `python3 tools/ambr_history/report.py /tmp/AMBR-History.html`.
- **Återstår.** Ingen History i Androidappen ännu. Varken emulator, telefon, ljudfördröjning på ARM64 eller samtidig läsning och skrivning i appen har testats. Telefonprovet nedan gäller befintlig Preview 25a.

## Telefonprov med eget projekt

Använd ett kort eget ljud på T1. Lägg två slag i en fras på 16 steg, på rad 01 och 09. Sätt Volume 100 på båda, Speed 100 % och Loop av. Välj ett tomt projekt eller gör en kopia med Save As.

- [ ] **01 · Frys två lika starka slag** Dra över radnumren 01–09 i Phrase. Välj Evolve → + Parameter → Memory. Välj 60 % och Healing 4 turns. Med bara Memory aktivt, tryck Apply och spela fem varv. När båda slagen nått 40 % kvar, välj Freeze → Apply. Spara med ett nytt namn.
- [ ] **02 · Släpp efter första slaget** Öppna det sparade projektet. Välj Evolve före Play. Tryck Unfreeze direkt efter 01, innan 09 hörs. Slaget på 09 ska ligga kvar på 40 %. Prova också Cancel. Den sparade frysningen ska finnas kvar.
- [ ] **03 · Följ nivån medan du drar** Släpp frysningen och välj Apply medan det spelar. När slagen är på 40 %, dra Memory från 60 till 10 % mellan två slag. Reglaget ändras direkt. På raden med % left ska 40 stå kvar till nästa slag, som ska visa 90. Välj Cancel.
- [ ] **04 · Kontrollera vilan på T2** Öppna den frysta versionen igen. Lägg ett annat ljud på T2 på 01 och 09 med Volume 100. Välj Mixer → Track FX → T2 → Interaction. Välj T1 som källa, Activity, Thinning 80 %, Recovery 0.25 beat och Apply. Lyssna på 09 på T2. Gör Save as Phrase i Evolve på T1. T2 ska fortfarande vila på 09.
- [ ] **05 · Spara kopian och lyssna igen** Byt T2 till Interaction Velocity med samma källa och 80 %. Jämför T1:s frysta original med kopian vid samma startpunkt. T2 ska dämpas lika mycket. Spara kopian med Save As och öppna igen i 25a. Kontrollera rytm och nivå.
- [ ] **06 · Lyssna efter avbrott** Spela ett eget projekt med flera spår i två minuter. Lyssna först utan att röra något och därefter medan du drar i Memory. Om ljudet hackar, anteckna spår, rad, ljudutgång och vad du gjorde.

## Resultat på Linux

- Makefile.test med GCC och -O2 gav 1 666 godkända fall av 1 666, 143 787 876 kontroller. Stretch och Beads klarade också sina separata livslängdstester. Det riktade urvalet Memory, Evolve och Interaction gav 110 av 110 fall, 412 229 kontroller.
- `bash tools/ambr_stability/run.sh review25` kräver nu att de tre avvikelserna från [analysen](docs/AMBR_STABILITY_PREVIEW25.md) uteblir. Två körningar gav identiska mätvärden. Rad 09 fortsatte vid 40 % i alla sex varianterna av Unfreeze. T2 låg kvar på 68,504 % med Velocity och vilade med Activity, före och efter sparning. Statusen bytte från 40 till 90 % vid nästa anslag.
- De nya testerna täcker delad fras med Cycle, lång vila, radbyte, transportstart, separata styrnivåer på steg 128, trasiga fält, återgång till identiska CCT 27-byte, flera mottagare, omvänd spårordning och en andra kopia med Velocity. De äldre CCT 29- och 30-proven passerade också.
- Samma 3 840 000 kanalvärden och 320 avläsningar av spårstatus i åttaspårsprovet vid olika blockindelning.
- `bash tools/ambr_stability/run.sh timing25` kördes tre gånger och gav 158 av 540 000 buffertar över 5,33 ms med 256 ramar. Längsta tid var 75,51 ms. Den 99:e percentilen låg mellan 0,52 och 1,53 ms per pass. Med 128 respektive 512 ramar var 59 av 144 000 respektive 5 av 36 000 buffertar över sina tidsgränser.
- Utan Memory och Interaction låg 49 av 135 000 över gränsen. Med enbart Memory var det 39 av 135 000, med enbart Interaction 51 av 135 000 och med båda 19 av 135 000. Den tidigare analysen av Preview 25 gav sammanlagt 144 av 540 000. Enstaka toppar förekom även när båda funktionerna var avstängda. Standardbufferten är oförändrad.
- `bash tools/ambr_stability/run.sh drag25` gav 9 av 22 500 över 5,33 ms vid snabba reglageändringar. Inga uppmätta allokeringar eller frigöringar under renderingen i något tidspass. [Mätvärden](tools/ambr_stability/preview25a.txt). Provet kördes utan samtidig kompilering. Tre mätserier i delad Linuxmiljö räcker inte för slutsatser om ljudavbrott på telefonen.
- Androidkontrollerna i arbetsflödet passerade lokalt med simulerade ingångar och filhantering, WAV, medieutvinning och projektbyte. Chromium kontrollerade kryss, anteckningar, omladdning och återställning samt sidbredd på 320, 360, 412 och 768 pixlar.
- Installation, lyssning och gester på fysisk telefon återstår. Ingen Android-emulator har använts.

# AMBR 0.3.0 Preview 25

## Uppföljande stabiliseringsanalys

[Analys och telefonprov](docs/AMBR_STABILITY_PREVIEW25.md) · [Mätvärden](tools/ambr_stability/preview25_analysis.txt). Kör från projektroten på Linux med testmiljön enligt BUILD.md.

```sh
bash tools/ambr_stability/run.sh review25
bash tools/ambr_stability/run.sh timing25
bash tools/ambr_stability/run.sh drag25
```

- **review25** jämför röster och motorstatus, sparar i en tillfällig katalog och öppnar projekten igen. Jämför särskilt row09, T2_gain, decision och shown med rapporten. De tre kända avvikelserna skrivs ut som observationer. En lyckad körning betyder att provet slutförts. Vid rättning ska de berörda värdena bli automatiska regressionskrav.
- **timing25** mäter hela ljudbuffertar i tolv pass. **drag25** skickar Memory-utkast omkring 60 gånger per sekund på åtta täta spår. Kör separat från kompilering. Försenade buffertar rapporteras även när programmet avslutas normalt.
- Inga nya telefon- eller emulatorprov. Kör telefonprovet nedan med en projektkopia.

## Telefonprov med eget projekt

Börja med **Save As**. Använd ett kort eget ljud på T2. I en fras på 16 steg lägger du samma ljud på rad 01 och 09, med instrumentnummer och Volume 100 på båda. Välj Speed 100 %, stäng av Loop på instrumentet och börja utan rad-FX, Tables eller andra effekter.

- [ ] **01 · Hör minnet byggas upp** Upprepa samma fras på T2. Dra över radnumren 01–09 i Phrase och välj Evolve → + Parameter → Memory. Välj 60 % och Healing 4 turns. Med bara Memory aktivt, tryck Apply och sedan Stop → Play. Slagen ska bli svagare i fyra steg. Öppna Evolve igen. Vid femte varvet ska båda visa 40 % kvar.
- [ ] **02 · Låt bara ett slag vila** Programmera ett slag på T1 rad 09, Volume 100. Muta T1. Välj Mixer → Track FX → T2 → Interaction. Välj T1 som källa, Activity, Thinning 80 %, Recovery 0.25 beat och Apply. Starta om låten. När båda slagen på T2 nått 40 %, slå på T1 i två varv. Rad 09 på T2 ska tystna medan 01 hörs.
- [ ] **03 · Lyssna efter accenten** Muta T1 igen. Första gången rad 09 kommer tillbaka ska den vara starkare än 01. Efter exakt två uteblivna slag väntas 70 %, sedan 55 % och 40 %. Tryck på namnet Memory och jämför Healing 1 turn med 16 turns. Kortare tid ger mer kraft efter samma vila.
- [ ] **04 · Jämför medan det spelar** Tryck Bypass. Jämför med grundnivån. Stäng av Bypass och ändra Memory. Tryck Cancel och öppna igen. Den sparade inställningen ska vara kvar. Kontrollera att båda Volume-cellerna fortfarande visar 100.
- [ ] **05 · Behåll ett läge** Öppna Evolve på T2. Tryck Freeze när du hör en skillnad mellan slagen. Välj Apply. Med T1 tyst ska nivåerna ligga kvar även efter Stop → Play. Testa Save as Phrase på en kopia. Kontrollera att du kan gå tillbaka till originalfrasen.
- [ ] **06 · Öppna på nytt** Spara under nytt namn och öppna kopian i Preview 25. Kontrollera Memory, Healing och eventuell Freeze. Välj Unfreeze → Apply och starta om uppspelningen. Nu ska båda slagen börja på full nivå igen.

## Automatiska kontroller

Kör `make -C tracker -f Makefile.test -j4` och `bash scripts/test-touch-input.sh`. Riktat omprov från tracker med `build/tests/run_tests -tc='*Memory*,*Evolve*,*Interaction*'`. Linuxprovet `bash tools/ambr_stability/run.sh memory` jämför ljud och radstatus vid två samplingsfrekvenser. Det kör också åtta samtidiga spår med ändringar i utkast, kontrollerar dynamisk minneshantering under rendering och mäter tider.

- Verifiera varv 7 med 40 % respektive 70 %, samma fras på skilda spår, tidiga och sena starter, Cycle 5 med och utan Continue samt två uteblivna varv efter frasbyte.
- Jämför blockgränser vid länkad Drift. Kontrollera isolerad WAV och intern spårinspelning, Bypass, Cancel, Apply, utbytt rad, minnesgränsen, frysning av chop 128 och kopians trim.
- Kontrollera 64 kombinationer av parametrar, Freeze, valmenyn och pekytorna på fyra bredder. Kontrollera Undo och Redo på steg 128, trasiga fält i CCT 30 samt byte för byte samma CCT 29 efter borttagning.
- Installation, lyssning och gester på telefon återstår. Ingen Android-emulator har använts.

## Resultat på Linux

- Hela sviten i Makefile.test godkändes med 1 662 av 1 662 fall och 143 786 254 kontroller. De separata testerna av livslängden för Stretch och Beads gick också igenom.
- Riktad körning inklusive Undo och Redo på steg 128 gav 106 godkända fall av 106, 410 607 kontroller. Androidkontrollerna med simulerade ingångar, filkopiering, WAV, medieutvinning och projektbyte godkändes. Krysslistans sex val, anteckningar, omladdning och återställning kontrollerades i Chromium med bredder 320, 360, 412 och 768.
- Provet med samma sampling på två rader gav 40 % respektive 70 % på varv 7. Fyra ordinarie slag från samma rad gav 100, 85, 70 och 55 % inom testets tolerans vid både spårinspelning och separat WAV. Förstudiens Cycle-kontroll använder nu motorns memoryTurns. Alla 23 040 scenarier i jämförelsen mot webbmodellen stämde.
- Linux med åtta spår, Cycle, Drift, Age, Evolve och utkast under pågående uppspelning. 32 sekunder vardera vid 44,1 och 48 kHz. Samma 5 894 400 kanalvärden och samma avlästa radstatus vid fasta och varierande blockstorlekar. PhraseMemory upptog 1 852 144 byte per motor på värden.
- Tre minuter simulerad uppspelning i 48 kHz med Memory och 256 ramar per buffert. Inga uppmätta allokeringar eller frigöringar under rendering. Under samtidig kompilering överskred 14 av 33 660 hela buffertar tiden 5,33 ms. Utan parallell kompilering överskred 17 buffertar tiden. Då var den 99:e percentilen 0,586 ms och maximum 18,91 ms. Dessa mätningar gäller Linux. De visar inget säkert om latens på Android.
- [Mätvärden](tools/ambr_stability/preview25.txt). Kör `bash tools/ambr_stability/run.sh memory-pair` för fyra prov i följden av, på, på, av. Varje läge omfattade totalt 67 320 hela buffertar. Med Memory överskreds tiden för 23 buffertar, utan Memory för 15. Genomsnittlig CPU-tid för ljudtråden var 5,03 respektive 4,94 % av en kärna. Inga uppmätta allokeringar eller frigöringar i renderingen. Båda lägena hade enstaka tidsöverskridanden och variation mellan mätningarna. Det går inte att säkert avgöra orsaken med detta prov.

# Förstudie av Memory och Healing

Kör från projektroten med C++17 och Node. Experimentet hör till [förstudien](docs/AMBR_MEMORY_HEALING.md) och kräver ingen Androidinstallation.

```bash
bash tools/ambr_memory_healing/run.sh
bash tools/ambr_memory_healing/run.sh --matrix | node tools/ambr_memory_healing/check.mjs
```

- Första provet ska ge 40 % på rad 01 och 70 % på rad 09 vid sjunde passagen. Vid ett missat tillfälle ska den korrigerade beräkningen ge noll fel. Andra körningen ska bekräfta 23 040 scenarier.
- Öppna [modellen](tools/ambr_memory_healing/model.html) lokalt. Välj Spela alla och växla B på varv 5 och 6. Vid fem stegs intervall och återhämtning i fyra takter efter uteblivet slag ska B återkomma med 49 %. Växla till fyra varv och kontrollera 70 %. Återställ prov.
- Linux godkände 126 av 126 utvalda befintliga tester, 410 883 kontroller. Urvalet kördes från tracker efter värdbygget med `run_tests -tc='*Interaction*,*Evolve*,*Drift*,*sample age*,*Sidechain*,*Chop 128*,*track bounce*'`. Övriga 1 524 fall ingick inte. Studien har ingen inbyggd ljudfunktion att testa på telefon.

# AMBR 0.3.0 Preview 24

## Telefonprov med eget projekt

Börja med **Save As**. Använd två egna spår med korta samplingar. Välj Speed 100 %, Loop av på instrumentet och eget instrumentnummer och Volume på varje not. Börja utan rad-FX, Tables, Drift och Evolve. Mottagarens fras behöver minst två användbara slag inom Cycle.

- [ ] **01 · Koppla T1 till T2** Öppna Mixer → Track FX. Välj T2 och tryck på Interaction. Under Source for T2 väljer du T1. Växla från Velocity till Activity. Kontrollera att T1 > T2 visas och att båda effektplatserna finns kvar.
- [ ] **02 · Hör vilka slag som vilar** Välj Thinning 80 % och Recovery 2 beats. Starta med Play. T2 ska lämna mer plats när T1 spelar tätt. Last hit visar Played eller Rest. Med Bypass ska alla vanliga slag komma tillbaka.
- [ ] **03 · Jämför med Velocity** Stäng av Bypass. Växla mellan lägena medan låten spelar. Velocity sänker styrkan. Activity låter vissa slag vila. Lyssna efter att en lång sampling på T2 får klinga vidare över en vila.
- [ ] **04 · Prova återhämtningen** Välj Activity och jämför Recovery 0.25 beat med 4 beats. Muta T1. Vid kort Recovery ska T2 få tillbaka sina slag snabbare. Slå på T1 igen. Prova Thinning 0 % och lyssna efter alla ordinarie slag.
- [ ] **05 · Avbryt och bekräfta** Tryck Cancel och öppna igen. Den tidigare inställningen ska vara kvar. Välj T1, Activity, Thinning 80 % och Apply. Prova Undo och Redo i Track FX. Kontrollera att noterna i Phrase är kvar.
- [ ] **06 · Spara och öppna** Spara kopian och öppna den i Preview 24. Kontrollera källa, läge, Thinning och Recovery. Testa Source Off → Apply för att koppla loss. Prova även med Drift om du brukar använda det.

## Automatiska kontroller

Kör `bash scripts/test-touch-input.sh` och `make -C tracker -f Makefile.test -j4`. Riktat omprov från tracker efter bygget med `build/tests/run_tests -tc='*Interaction*'`. [Förstudien](docs/AMBR_INTERACTION_ACTIVITY.md) har separata kontroller av jämförelsemodellen.

- Motorproven i test_evolve.cpp jämför vila mot en tom rad med lång svans, insert, Age och not-EQ. De kontrollerar även omvänd spårordning, en ljudram före och efter, ärvda värden, flera mottagare, Evolve, Cycle, 128 steg, chop 128, tidig Chain-övergång, Drift, isolerad WAV och spårinspelning.
- I kontrollfallet med fyra samtidiga källslag på de första fyra av åtta positioner, Volume 100, Thinning 80 % och Recovery 2 beats från tomt minne spelar mottagaren på plats 1, 3, 5 och 7. Ett enda nåbart slag ger Need 2 hits.
- Projektprovet kontrollerar blandade länkar i CCT 29, felaktiga fält och återgång till samma CCT 28-fil. test_edit_history.cpp och touch_layout_check.cpp täcker lägesval, båda reglagen, Apply, Cancel, Undo och Redo.
- Installation, gester, lyssningsprov med egna samplingar och CPU-belastning på telefon återstår. Ingen Android-emulator har använts.

### Resultat för 826d9093

- Linux godkände samtliga 1 650 testfall med 143 683 545 kontroller. Den riktade körningen godkände 19 Interaction-fall med 7 058 kontroller. Stretch och Beads klarade också sina separata minnestester.
- Det första automatprovet av byte från Cycle 1 till 128 nåbara slag förväntade vila på andra slaget. Med aktuell styrka kunde bara 47 av de 128 platserna vila och andra slaget låg nära mitten av rangordningen. Det korrigerade provet kontrollerar att andra slaget spelas, fjärde vilar och sista accenten spelas vid full längd. Motorn behövde ingen justering för det fallet.
- Pektesterna och Androids Java-kontroller för WAV, import, videoljudets WAV-huvud och projektbyte godkändes. Ljudingångarna var simulerade. [Paketkontrollerna](BUILD.md) godkändes. Krysslistans sex kryss, anteckningar, omladdning och nollställning provades i Chromium. Layouten kontrollerades vid 320, 360, 412 och 768 pixlar.
- Den fristående förstudien kördes om. HTML och C++ stämde överens i samtliga 2 700 fall med tre metoder. Inga av dessa fall räknas in i motorns testsiffra.
- [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51715203086) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51715202995) godkändes på GitHub. Båda körde 1 650 tester utan fel eller överhoppade fall. Android-jobbet verifierade paket, version och signaturer v2 och v3 före uppladdning. Även web-contract godkändes.

# AMBR 0.3.0 Preview 23

## Telefonprov med eget projekt

Börja med **Save As**. Använd två egna spår med korta samplingar, exempelvis kick på T1 och hi-hat på T2. Välj Speed 100 %, Loop av och tydliga värden för instrument och volym. Börja utan rad-FX, Tables, Drift och Evolve.

- [ ] **01 · Välj vem som påverkar** Öppna Mixer → Track FX. Välj T2 och tryck på Interaction. Under Source for T2 väljer du T1. Kontrollera att T1 > T2 visas, med Max reduction 60 % och Recovery 2 beats. Båda platserna för effekter ska vara kvar.
- [ ] **02 · Hör skillnaden** Tryck Play. Dra Max reduction till 80 %. Lyssna på T2 när T1 spelar tätt och när T1 vilar. Jämför med Bypass. T1 ska låta som tidigare. Last hit visar hur mycket av senaste anslagets nivå som blev kvar på T2.
- [ ] **03 · Kontrollera återhämtningen** Stäng av Bypass. Jämför Recovery 0.25 beat och 4 beats. T2 ska komma tillbaka snabbare vid det korta värdet. Stop och Play ska börja med utvilat minne. En ton som redan klingar ska få fortsätta.
- [ ] **04 · Avbryt och bekräfta** Tryck Cancel och öppna igen. Den nya länken ska vara borta. Välj T1 igen och tryck Apply. Kontrollera att Interaction visar T1 > T2. Prova Undo och Redo i Track FX.
- [ ] **05 · Spara och öppna** Spara arbetskopian i Song och öppna den igen. Inställningarna ska finnas kvar. Prova Mute på T1 och lyssna efter hur T2 återhämtar sig. Slå på T1 igen.
- [ ] **06 · Prova Drift och koppla loss** Prova med Drift om du använder det. Ett tidigt slag på T2 får bara påverkas av tidigare slag på T1. Välj Interaction → Source Off → Apply. Kontrollera att Drift, volymceller och effekter finns kvar.

## Automatiska kontroller

Kör `bash scripts/test-touch-input.sh` och `make -C tracker -f Makefile.test -j4`. För ett riktat omprov, kör `build/tests/run_tests -tc='*Interaction*'` från tracker efter bygget. Testerna finns i test_evolve.cpp, test_edit_history.cpp och touch_layout_check.cpp. Installation, lyssning och gester på fysisk telefon återstår.

### Resultat för aa5b7885

- Linux godkände samtliga 1 640 testfall med 143 678 722 kontroller. Stretch och Beads klarade också sina separata minnestester. Den riktade körningen godkände nio Interaction-fall med 2 235 kontroller.
- Motortesterna täcker alla 56 ordnade spårpar, tidigare och senare starter, samtidigt anslag, återhämtning, Mute, Activity, återstart, källval, förlyssning, statisk trim, chop 128, export av separat WAV och inspelning av spår. Byte av buffertstorlek gav samma utdata i provet med Age, Cycle, Drift Link och Evolve. Bypass gav samma utdata som avstängd länk.
- Projektprovet klarade CCT 28 med och utan Pitch, avvisade felaktiga länkar och återgick till äldre format efter bortkoppling. Pektester verifierade träffytor, båda reglagen, avbrott, bekräftelse, ångra och gör om. Den separata beräkningsmodellen i `tools/ambr_interaction/run.sh` klarade sina prov.
- Androids Java-kontroller för WAV, import, videoljudets WAV-huvud och projektbyte godkändes. Ljudingångarna var simulerade. Den lokala APK-filen klarade [paketkontrollerna](BUILD.md). Krysslistan provades med sex kryss, anteckningar, omladdning och nollställning i Chromium på fyra bredder.
- [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51691591553) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51691591624) godkändes på GitHub. Båda körde 1 640 tester utan fel eller överhoppade fall. Android-jobbet verifierade paket, version och signaturer v2 och v3 före uppladdning. Även web-contract godkändes.
- Ingen Android-emulator eller fysisk telefon har använts för den här versionen. Lyssningsprovet, installationen och praktisk användning är fortfarande öppna.

# AMBR 0.3.0 Preview 22

## Telefonprov med eget projekt

Börja med **Save As**. Öppna en kopia av ett eget projekt med minst två anslag i samma fras. Välj ett vanligt sample med Speed 100 %, Loop av, instrument och volym på båda raderna. Börja utan rad-FX, Tables eller stretch.

- [ ] **01 · Öppna Evolve** Välj en fras utan Evolve. Gå till Phrase → Menu → Evolve. Kontrollera att Velocity visas med 50 % och att de fyra andra parametrarna är dolda. Tryck + Parameter och sedan Close list. Inga värden ska ändras.
- [ ] **02 · Lägg till och lyssna** Tryck Play. Välj + Parameter → Pitch. Prova Up och Down. Växla mellan Cents och Semi. Dra på värdet och lyssna på nästa anslag. Tryck på namnet Pitch för att dölja och visa extravalen.
- [ ] **03 · Ta bort ett reglage** Lägg till Timing. Dra till vänsterkanten och tillbaka utan att släppa. Raden ska ligga kvar. Släpp vid noll och kontrollera att bara Timing försvinner. Tryck på namnet Pitch och sedan Remove. Välj Cancel och öppna igen. Ändringarna ska vara borta.
- [ ] **04 · Prova alla fem** Lägg till Activity, Timing, Pitch och Sample Start. Tryck på Activity för att visa Original och Follow Velocity. Kontrollera att Play, Stop, Cancel och Apply går att nå. Jämför ljudet med Bypass och slå på effekten igen.
- [ ] **05 · Frys och spara** Välj Duration och Recovery på 4 Bars. Tryck Freeze medan frasen spelas. Save as Phrase (copy) ska visas. Välj Apply och sedan Song → Save. Öppna projektkopian igen. Kontrollera Frozen, värdena och riktningen under Pitch.
- [ ] **06 · Skapa en kopia** Öppna Evolve i det frysta läget. Välj Save as Phrase (copy). Kontrollera att Chain-raden får en ny fras, att den låter som det frysta läget och att originalfrasen finns kvar. Prova Undo.

## Automatiska kontroller

På Linux godkändes samtliga 1 631 testfall med 143 676 487 kontroller samt de separata minnestesterna för Stretch och Beads. De 73 riktade Evolve-fallen ingår i totalsiffran. De nya testerna täcker de 32 kombinationerna av aktiva parametrar både med och utan Freeze, fyra skärmbredder, träffytor, tillägg, Remove, nollgenomgång, Follow Velocity, tonhöjdsval, Bypass, fraskopia, Apply och Cancel.

På GitHub godkändes [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51685861739) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51685861775) för `b1e8d4e8`. Båda körde 1 631 testfall utan fel eller överhoppade fall. Android-jobbet verifierade paketnamn, version 95, signaturer v2/v3 och uppladdning av artefakten. Testsviten i båda jobben kördes på Linux.

Separata kontroller av Touch och Androids Java-hjälpklasser godkändes med simulerade enheter och filer. Krysslistans sex rutor, räknare, återläsning, anteckningar och återställning kontrollerades i Chromium med simulerad webbserver. Layouten provades vid 320, 360, 412 och 768 pixlars bredd. Lokal lagring vid öppning av HTML-filen på en telefon beror på filhanterare och webbläsare.

[Byggkontroller](BUILD.md) avser APK och arkiv. Ingen emulator eller fysisk telefon har använts för Preview 22. Installation, ljud, gester och faktisk läsbarhet på enheten återstår.

# AMBR 0.3.0 Preview 21

## Telefonprov med eget projekt

Börja med **Save As** och behåll originalet i Preview 20. Använd två anslag med samma tydliga ljud i en upprepad fras. Sätt instrument och volym på båda, Speed 100 % och Loop av. Börja utan rad-FX, Tables eller stretch. Dra över radnumren för att markera båda och tryck **Evolve**.

- [ ] **01** Stäng av Velocity, Timing, Activity, Sample Start och Recovery. Välj Duration 1 Bar. Dra upp Pitch, tryck på Cents för Semi, välj Both och dra till 12 st. Tryck Stop och Play. Efter en takt bör första anslaget låta en oktav högre och andra en oktav lägre. Jämför med Bypass.
- [ ] **02** Välj Up och sedan Down medan musiken går. Båda slagen ska röra sig åt samma håll men olika mycket. Växla till Cents och prova cirka 35 ct. Lyssna på nästa anslag.
- [ ] **03** Prova ett choppat instrument, gärna chop 128. Aktivera Sample Start. Lyssna efter eventuell felaktig ljudregion vid olika inställningar.
- [ ] **04** Välj Duration och Recovery på 4 Bars. Hör hur förskjutningen växer och återgår. Välj Freeze → Apply och Song → Save. Öppna igen och kontrollera att Frozen och tonhöjderna är kvar.
- [ ] **05** Ändra Pitch och välj Cancel. Kontrollera att det frysta läget är kvar. Välj Save as Phrase (copy). Lyssna med Play. Tryck på ett radnummer i kopian och sedan Reset pitch. Prova Undo och kontrollera att Sample Start är orört.
- [ ] **06** Prova flera spår med Drift och Age. Lyssna efter klick, avbrott, fel chop eller att tonhöjd följer med till ett omarkerat anslag. Spara och öppna igen.

## Automatiska kontroller

Kör `make -C tracker -f Makefile.test -j4` på Linux. Kör `bash tools/ambr_stability/run.sh edges` för särskilda prov med höga chopnummer eller `bash tools/ambr_stability/run.sh full` för hela belastningsprovet.

På Linux godkändes samtliga **1 628 tester** med **143 617 003 kontroller** såväl lokalt som i [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51680317585) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51680317583) för appkoden i `9f8607c5`. GitHub verifierade v2- och v3-signaturerna för versionskod 94. De 70 riktade Evolve-testerna med 240 954 kontroller ingår i totalsiffran. Vid den första kompileringen använde kopieringen av en fryst fras en odefinierad variabel. Koden använder nu fryspositionen. Efter ombyggnad kördes hela sviten.

- Uppspelning med Both, Up och Down kontrollerades genom att mäta ljudpositionen, inklusive ett oförändrat följande anslag. Tester av riktning och kvantisering täcker uppgång, återgång, frysning och växling av mål.
- Testerna omfattar bland annat Slice 128, transponering i Chain, Pitch FX, finstämning, Sample Start, Drift, Cycle, Age, uppspelning i olika buffertstorlekar samt export av både WAV och enskilda spår.
- Evolve-utkast, Bypass, Cancel, Freeze, fraskopia, Undo, Redo, CCT 27, felaktiga fält och automatiskt val av äldre filformat provades. Androids beröringslogik testades i en C++-fixtur. JVM-prov för ljudimport, WAV och projektbyte samt tester av simulerade Android-ingångar godkändes.
- Krysslistan provades i Chromium vid 320, 360, 412 och 768 pixlar. Kryss och anteckningar överlevde omladdning. Nollställning bevarade anteckningarna.

### Mätningar på delad Linux-värd

- [Fullständiga mätvärden](tools/ambr_stability/preview21.txt) för Preview 21. Sex prov med olika buffertindelning gav samma resultat för 17 683 200 kanalvärden. Ett separat tätt prov omfattade 8 × 128 steg vid 180 BPM.
- **Återläsning av fraskopior.** För varje källfrekvens (8, 22,05, 44,1, 48, 96 och 192 kHz) fick 128 olika chops individuella startpunkter och tonhöjdsförskjutningar. Efter sparning och öppning i en ny spelare kontrollerades chopval, förskjutning och faktisk läsposition efter åtta utgående ramar vid 48 kHz. Alla 768 läspositioner avvek mindre än 0,0001 källram från förväntat läge.
- **30 minuters simulerad uppspelning.** Åtta spår, 48 kHz, 123 BPM, 256 ramar, 1 575 ändringar av Pitch och Sample Start samt 225 projektuppdateringar. Genomsnittlig CPU-tid för ljudtråden var 5,236 % av en kärna. Inga minnesallokeringar eller frigöringar registrerades i renderingen. Den 99:e percentilen låg på 0,785 ms, maxvärdet på 58,30 ms. 67 av 336 600 buffertar överskred 5,33 ms. Motsvarande antal i [Preview 20](tools/ambr_stability/preview20.txt) var 31. Körningarna har olika last och gjordes vid olika tidpunkter.
- **Parvis kontroll.** Kör `bash tools/ambr_stability/run.sh pitch`. Fyra par om tre simulerade minuter per läge växlade ordning. Båda lägena innehöll Sample Start, Drift, Cycle, Age och övriga Evolve-reglage. Andelen av en kärna låg i snitt på 5,003 % med Pitch och 5,114 % utan. I grupper om 134 640 buffertar registrerades 17 respektive 20 tidsöverskridanden. Spridningen inom varje läge var stor. Det går inte att tillskriva skillnaden i halvtimmesprovet specifikt till Pitch.

**Telefon och emulator.** Inga prov på fysisk Androidtelefon, extern USB-ingång eller Android-emulator har genomförts för denna version. Lyssningsproven ovan återstår.

# AMBR 0.3.0 Preview 20

## Telefonprov med eget projekt

Börja med **Save As** och behåll originalet i Preview 19a. Använd två noter på samma rena sampling med minst 80 ms ljud och eget instrument och volym per not. Välj Speed 100 % på ett engångsljud utan ytterligare rad-FX.

- [ ] **01** Öppna Phrase → Menu → Evolve. Välj Sample Start 20 ms, Duration 1 Bar, Recovery Off och övriga mängder Off. Stop och Play. Efter en takt bör Last start växla mellan 20 och 5 ms. Jämför med Bypass.
- [ ] **02** Apply och sedan Song → Save. Öppna igen. Kontrollera 20 ms och att ofryst rörelse börjar om.
- [ ] **03** Ändra till 5 ms och avbryt med Cancel. Öppna Evolve igen. 20 ms ska finnas kvar.
- [ ] **04** Spela till 100 %, tryck Freeze och Apply. Spara, öppna igen och kontrollera att Frozen finns kvar och hörs från början.
- [ ] **05** Välj Save as Phrase (copy). Kontrollera nytt frasnummer och samma attack. Tryck på ett radnummer, välj Reset start och prova Undo. Övriga noter ska behålla sitt startläge.
- [ ] **06** Prova korta chops, chop 128, transponering i Chain och ett projekt med flera aktiva spår. Lyssna särskilt efter avbrott, klick och tappade slag. Spara och öppna igen.

## Automatiska kontroller

64 riktade tester med 234 145 kontroller godkändes på Linux. De omfattar bland annat en fras med endast chop 128, fördröjda slag, Cycle, transponering, Undo, Freeze, Cancel, felaktiga fält i CCT 26 och export till WAV och separata spår. Kör `make -C tracker -f Makefile.test -j4` för hela sviten.

Hela Linux-sviten godkändes lokalt samt i [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51670211046) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51670211124) för `33eca896` med 1 621 tester och 143 610 112 kontroller. Android-bygget verifierade APK-signaturerna v2 och v3 för versionskod 93. De 64 riktade testerna ingår i totalsiffran. Även JVM-kontroller av ljudimport, projektbyte och WAV samt tester med simulerade Android-ingångar godkändes. Krysslistan provades vid fyra skärmbredder inklusive sparade kryss, anteckningar och återställning.

### Spara och öppna igen

Kör `bash tools/ambr_stability/run.sh edges` för att upprepa gränsfallen. Se [mätvärden](tools/ambr_stability/preview20.txt).

- Alla 128 chopval och fasta startpunkter överensstämde med de frysta lägena efter återläsning vid 8, 22,05, 44,1, 48, 96 och 192 kHz. Vid en förkortning till 5 ms gav skyddsgränsen noll förflyttning.
- I en ny spelare med inbäddat stereoljud vid 48 kHz startade chop 128 på sin ordinarie position när rörelsen började om. Freeze och Save as Phrase gav båda exakt 188 ljudramars förflyttning i samma prov.
- Sex jämförelser med olika buffertindelning gav samma resultat för 17 683 200 kanalvärden. Projektfilens innehåll förblev oförändrat vid provlyssning.

### Belastning och kvarstående prov

30 minuter simulerad uppspelning på delad Linux-värd med åtta spår, 48 kHz, 123 BPM, 256 ramar, 1 575 justeringar av Sample Start och 225 uppdateringar av hela projektet. Ljudtråden använde i snitt 4,916 % av en kärna. Inga anrop för allokering eller frigöring upptäcktes under mätningen. Den 99:e percentilen låg på 0,53 ms. 31 av 336 600 buffertar överskred tidsgränsen på 5,33 ms och den längsta tog 46,30 ms. Toppvärdena motiverar fortsatt kontroll på telefon. Varken fysisk telefon eller Android-emulator har testats här.

# AMBR 0.3.0 Preview 19a

**Riktade kontroller på Linux.** 136 tester och 432 922 kontroller godkändes för Drift, Age, Evolve och samplerröster. Testet av Drift Link mäter anslagen och Age-regionen för 128 chops i ordning. Prova också `bash tools/ambr_stability/run.sh full` och `bash tools/ambr_stability/age.sh`. Återhämtning efter lång vila kontrolleras automatiskt med en snabbspolad räknare.

### Automatiska resultat

[CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51664401283) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51664401301) godkändes för appkoden i `7d679a55`. Samtliga 1 616 tester och 143 608 766 kontroller klarades lokalt och på GitHub. De 136 riktade testerna ingår i totalsiffran. GitHub verifierade även APK-signaturerna v2 och v3. Ingen installation på telefon eller emulator har verifierats.

- **Drift Link.** Under uppspelning växlade provet mellan chop 108, 128 och 108 på samma rad. Vid varje byte stämde regionen och båda spårens förskjutning vid samma musikaliska tick. Maximal förskjutning låg kvar på 17 ms.
- **Age Hits.** Efter 16 777 215 tick i vila mättes 0 % tidigare slitage jämfört med 27,56 % i Preview 19. Det större minnet för återhämtning kostar cirka 512 KiB extra per motor. Storleken på projektets datatyper är oförändrad.
- **Evolve.** Sex prov med olika buffertindelning gav samma resultat för 17 683 200 kanalvärden. Projektfilens 3 480 823 byte var identiska före, under och efter provlyssning av Sample Start. Återöppning godkändes.

### Belastning på delad Linux-värd

30 minuter simulerad uppspelning, åtta spår, 48 kHz, 123 BPM, 256 ramar, 1 575 justeringar av Sample Start och 225 uppdateringar av hela projektet. Se [metod](docs/AMBR_EVOLUTION_STABILITY.md), [Preview 19](tools/ambr_stability/preview19.txt) och [Preview 19a](tools/ambr_stability/preview19a.txt).

| Mått | Preview 19 | Preview 19a |
| --- | ---: | ---: |
| Ljudtrådens CPU-tid som andel av en kärna | 5,548 % | 5,007 % |
| Tid per buffert, 99:e percentilen | 0,857 ms | 0,571 ms |
| Över 5,33 ms av 336 600 buffertar | 99 | 46 |
| Längsta tid i halvtimmesprovet | 37,30 ms | 92,14 ms |

40 av de 46 sena buffertarna överskred gränsen även i egen CPU-tid. Inga bevakade minnesallokeringar eller frigöranden i ljudtråden. Enstaka långa beräkningar kvarstår. Mätningen säger inget säkert om hörbara avbrott på Android.

Det isolerade Age-provet gav samma kontrollsummor för varje effekt och alla fyra tillsammans före och efter ändringen. Medianen av tre mätningar med alla fyra effekter gick från 38,26 till 34,73 ns per stereoram med GCC 14.2 och från 38,05 till 38,87 ns med Clang 18.0.3 på x86-64. Hastighetsvinsten beror på byggmiljö och arbetslast. Telefonens ARM64-prestanda återstår att mäta.

### Telefonprov

1. Välj en egen sampling med 128 chops och en kopia av ett projekt. Sätt ett instrument på varje not i T1 och håll övriga rad-FX samt Tables avstängda.
2. Välj **Phrase → Menu → Drift → Behind** med 100 ms och Hold. Bekräfta med Apply. T2 kan vara en fast referens. Kontrollera efter Stop och Play att Now rör sig från noll.
3. Byt från chop 108 till 128 och tillbaka på samma rad. Rätt chop ska höras, Drift ska vara kvar. Prova även Ahead och Free.
4. Koppla T2 till T1 med Follow 100 %. Lyssna på de gemensamma anslagen. Jämför med 0 % och kontrollera att spåren kan spela egna fraser.
5. Prova Age Hits med Recovery 1 Bar, Volume 100 och ett ensamt slag i en takt. Wear ska falla mot hälften före nästa slag. Testa Freeze och Recovery Off var för sig.
6. Jämför med Preview 19 vid åtta spår och aktiv Age. Lyssna efter klick vid snabb ändring av Sample Start. Avbryt utkastet, spara en kopia, öppna igen och jämför.

# AMBR 0.3.0 Preview 19

## Separat stabilitetsgranskning på Linux

Se [metod och resultat](docs/AMBR_EVOLUTION_STABILITY.md) och [mätvärden](tools/ambr_stability/preview19.txt). Kör `bash tools/ambr_stability/run.sh full` för hela mätningen. `short` ger ett kort prov och `edges` isolerar chopval, snabb redigering och CCT.

- 169 av 169 riktade tester godkända, 431 100 kontroller. Sex jämförelser av olika buffertindelningar gav identiska kanalvärden. Kombinationstestet gav identiska CCT-filer före, under och efter provlyssning.
- Under 30 minuters beräknad uppspelning tog 99 av 336 600 hela buffertar mer än 5,33 ms. Uppföljning behövs på Android. Två funktionella gränsfall finns i [kända problem](KNOWN_ISSUES.md).
- Ingen ny appversion. Resultaten för hela den tidigare sviten och APK:n står separat nedan.

Bygg och kör `make -C tracker -f Makefile.test -j4` och `bash tools/ambr_sample_start/run.sh`. Riktade prov finns i `test_evolve.cpp` och `test_touch_rhythm.cpp` under `Evolve Sample Start*`. Testa även pekvägen och Androids Java-kontroller enligt arbetsflödet AMBR APK.

### Automatiska resultat

De sju nya proven av Sample Start klarade 28 324 kontroller. Hela det riktade urvalet klarade 86 tester och 315 991 kontroller. Lokalt, i [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51651925646) och i [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51651925635) godkändes samtliga 1 613 tester och 143 594 270 kontroller per körning för `f7f100d0`. Inga tester i sviten hoppades över. Livstidstesterna för Beads och Stretch, pekproven och Androids Java-kontroller med simulerade enheter och filkällor godkändes.

- Spelmotorn kontrollerades med växlande och frysta utkast, Bypass, Cancel, separat spår, transponering i Chain, exakt trimning, Slice 128 och Slice 0, Cycle, Age och riktad Drift. För en bestämd testsekvens låg samtliga 24 anslag kvar i tid. Buffertar på 117 och 250 ramar gav identiska resultat.
- Det fristående provet klarade även AddressSanitizer och UndefinedBehaviorSanitizer. Det verifierade 1 008 chopfönster samt ett trimmat engångsljud i stereoläge. Av förstudiens 1 386 000 modellfall jämfördes de 346 500 utan tidigare sparad förflyttning med den nya beräkningen i motorn.
- I en separat lokal jämförelse av SampleVoice med Sample Start avstängt blev den samlade kontrollsumman för 2 304 körningar densamma som i Preview 18. Med Start aktivt blev 1 152 jämförelser bitidentiska med motsvarande flytt av den exakta trim- eller chopgränsen. Provet använde numeriska testdata i minnet, sex samplingsfrekvenser, mono och stereo samt olika tonhöjder och filterlägen.
- ARM64-kompilatorn verifierade storlekarna för StepDynamics, PhraseRow, EvolveSettings och Phrase. 2 565 etiketter och mittpunkter provades med simulerad SDL på 45 stående skärmstorlekar. I Chromium provades telefonlistan vid fyra bredder, inklusive kryss, anteckningar, omladdning och återställning.

Ingen emulator, fysisk telefon eller musikalisk lyssning ingick. Mobilprestanda, känslan när man drar, klick och upplevd attack behöver utvärderas på telefon.

### Telefonprov

1. Använd en egen kort sampling med tydlig attack och minst 80 ms ljud. Välj två slag med eget instrument och volym, utan FX, loop, stretch, Drift eller Age. Öppna **Phrase → Menu → Evolve**.
2. Stäng av Velocity, Timing och Activity. Välj **Sample Start 20 ms**, **Duration 1 Bar** och **Recovery Off**. Stop och Play. Efter en takt ska Last start visa cirka 20 respektive 5 ms vid de två slagen. Jämför med Bypass och lyssna efter klick och uteblivna slag.
3. Prova **Duration 4 Bars** och **Recovery 4 Bars**. Starta från noll med Stop och Play. Kontrollera återgången, Freeze och Bypass. Prova ett annat spår med samma instrument.
4. Prova en lång och en kort chop, gärna även chop 128. Bekräfta att fel region aldrig hörs. Jämför med och utan Drift på vanliga noter.
5. Kontrollera att Cancel återställer det tidigare läget. Stäng av Start med **Turn Sample Start off**. Kontrollera den tidigare Apply- och kopieringsfunktionen med Velocity och Freeze. Spara en separat testkopia med Save As och öppna igen.

# AMBR 0.3.0 Preview 18

Bygg rent enligt Preview 15 och kör samma urval som i Preview 17. Prova även hela sviten. De nya testerna i `test_touch_rhythm.cpp` kontrollerar namntryck och drag, skillnaden mellan utkast och kopia, exakt tick vid oförändrad procent, fel spår och fras, Bypass, Freeze, Recovery, statisk Rest, Cycle och steg 128. De jämför radmarkeringarna med frysta kopior vid nio tidpunkter.

### Automatiska kontroller

De 56 riktade proven godkändes med 376 649 kontroller. Även pektesterna och Androids Java-prov med simulerade enheter och filkällor godkändes.

Lokalt, i [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51616403695) och i [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51616403573) godkändes 1 606 tester med 143 565 946 kontroller per körning, utan överhoppade tester i sviten. Minnesproven för Stretch och Beads godkändes. Bygget avser `b0dc615b`. Ingen Androidemulator eller fysisk telefon har använts för Preview 18.

I en separat jämförelse med Preview 17 under ASan och UBSan kontrollerades 221 184 lägen för 1–128 steg, sammanlagt 14 266 368 rader med tomma Tables. Resultaten för levande och frysta radmarkeringar stämde med de tidigare beräkningarna av vila, styrka och förskjutning. Antalet vilande steg stämde även med räknaren. Detta är ett beräkningsprov med givna tickvärden.

Med simulerade SDL-anrop rymdes 1 980 etiketter på 45 stående skärmstorlekar och träffytornas mittpunkter gav avsett val. Alla fem storlekar av standardteckensnittet innehåller olika tecken för `x`, `~`, `>`, `+` och `-`. Telefonlistan provades i Chromium med 320 pixlars bredd. Kryss, återställning, anteckningar och lokal lagring fungerade. Antalet aktiva slag och de visade raderna stämde med motorns urval vid alla 101 visade procentvärden för det angivna exemplet.

### Telefonprov

1. Välj åtta korta slag i en fras med normal hastighet. Ange instrument och volym på varje not. Välj **Phrase → Menu → Evolve** och tryck på namnen. Se att kort hjälp visas utan att värden ändras. Dra ett reglage genom namnet hela vägen till Off.
2. Sätt Velocity och Timing på Off, Activity på 75 %, Duration och Recovery på 4 Bars. Tryck Stop och Play. Kontrollera att **Now** går från 8/8 till 2/8 och tillbaka. **Peak** ska stå kvar på 2/8.
3. Frys vid 5/8. Jämför med Bypass och gå tillbaka. Tryck Apply. Kontrollera tre `x` vid radnumren i Phrase. Stop ska behålla det frysta läget.
4. Välj Save as Phrase i Evolve. Kontrollera ett nytt frasnummer med tre Rest, originalet i Chain och att Undo återställer bytet.
5. Prova Velocity och Timing med Activity av. Tryck Apply. Kontrollera `~`, särskilt vid egna timingtecken. Bekräfta att tonnamn och chopnummer går att redigera.
6. Spara med Save As, öppna igen och jämför. Prova en annan fras och ett annat spår samt Cancel. Anteckna problem med tryckytor, läsbarhet eller ljud.

# AMBR 0.3.0 Preview 17

Bygg rent enligt instruktionerna för Preview 15. Kör de riktade proven med `build/tests/run_tests -tc='Phrase length editing*,Evolve*,Track FX chain*,Make unique*'` från tracker. De omfattar ett fryst utkast före Apply, uppspelning vid bytet, redigering, upprepad användning av Evolve, Cycle i en fras på 128 steg, ärvda nivåer, delade föräldrar, fulla listor, Undo, Redo och inläsning av CCT 25 med och utan kvarvarande Evolve. Exportprovet jämför anslagsplacering i uppspelning, WAV och separata spår vid 44,1 och 48 kHz.

Samtliga 53 riktade tester godkändes med 375 726 kontroller. Vid sparning under uppspelning behöll kopian anslagspositionerna i det testade förloppet. Även en andra generation kunde sparas. Pektester och Java-prov med simulerade enheter och filkällor godkändes. I ett lokalt prov med simulerade SDL-anrop rymdes 1 305 texter på 45 stående skärmstorlekar och träffytornas mittpunkter gav avsett val.

Ett lokalt jämförelseprov med ASan och UBSan kontrollerade 221 184 frysta variationer mot beräkningarna i Preview 16 med tomma Tables. Urvalet av vilande slag stämde på alla 14 266 368 jämförda rader. Största uppmätta avvikelse var 0,000007644 i linjär förstärkningsfaktor och 0,000502 ms i önskad tidsförskjutning före motorns avrundning till ljudramar. Provet omfattade fraser från 1 till 128 steg, Cycle, delurval, återgång, Original och Follow Velocity. Det avser beräkningar i koden. Det mäter ingen ljudlatens på Android.

Den svenska testlistan provades i Chromium med 320 pixlars bredd. Kryss, räknare, återställning, anteckningar och lagring fungerade. Räknaren stämde med motorns urval för samtliga 101 visade procentvärden vid Activity 75 % och fyra takters uppgång och återhämtning.

Den lokala sviten, [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51612004800) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51612004808) för `25fcd253` gav samma slutresultat. Alla 1 603 tester och 143 565 023 kontroller godkändes utan överhoppade fall. Minnestesterna för Stretch och Beads godkändes också.

På telefon, följ [Save as Phrase](docs/AMBR_EVOLVE.md). Prova särskilt fem slag och tre Rest i exemplet med åtta slag. Kontrollera återaktivering, delade Chains, Save As, omstart och att originalet går att välja i Chain. Lyssna efter klick, dubbla eller uteblivna anslag och prova även ett kort choppat ljud. Ingen fysisk enhet eller emulator har använts.

# AMBR 0.3.0 Preview 16

Bygg rent enligt instruktionerna för Preview 15. Kör även `build/tests/run_tests -tc='Phrase length editing*,Evolve*,Track FX chain*'` från tracker. Prova fryst tid över 128 rader och flera omgångar, återgång, Bypass, Apply, omstart, Unfreeze och Cancel med två spår vid olika tidpunkter. Jämför anslag i WAV, separata spår och uppspelning vid 44,1 och 48 kHz. Kontrollera CCT 24 med blandade fraser, tidpunkt noll, högsta tillåtna tick, ogiltiga värden och återgång till CCT 23.

Alla 42 riktade tester godkändes med 370 936 kontroller. Pektesterna och Androids Java-prov med simulerade enheter och filkällor godkändes. I ett lokalt prov med Surface och panelText med simulerade SDL-anrop rymdes 1 215 texter på 45 stående skärmstorlekar och träffytornas mittpunkter gav avsett val.

I ett lokalt jämförelseprov under ASan och UBSan med tomma Tables jämfördes Preview 16 med beräkningarna i Preview 15. För var och en av 49 932 288 kombinationer av rad och inställningar kontrollerades vilka slag som vilar, anslagsstyrka och timing. Både rörligt och fryst läge gav identiska resultat med Preview 15 vid den valda tidpunkten. Provet omfattade fraser från 1 till 128 steg, urval, Cycle, Original, Follow Velocity och flera tider för Duration och Recovery.

Testlistans sex kryss, räknare, återställning, anteckningar och lagring provades i Chromium med 320 pixlars bredd. För provet med åtta slag och Activity 75 % kontrollerades alla 768 tidpunkter i en uppgång och återhämtning på fyra takter vardera. Vid varje tidpunkt gav 16 upprepningar samma urval och Bypass återställde alla åtta slag. Efter justering för hela tick gav räknaren rätt intervall för samtliga 101 visade procentvärden.

Den lokala sviten, [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51606397561) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51606397590) för `3de7805d` gav samma slutresultat. Alla 1 596 tester och 143 560 417 kontroller godkändes utan överhoppade fall. Minnestesterna för Stretch och Beads godkändes också.

På telefon, följ [Freeze i Evolve](docs/AMBR_EVOLVE.md). Lyssna även efter klick och uteblivna eller dubbla slag vid växling. Testa en delad fras på två spår och kontrollera att Cancel släpper en tillfällig frysning och att Apply håller kvar samma läge på båda spåren. Kontrollera Save As efter omstart. Emulator och fysisk telefon återstår.

# AMBR 0.3.0 Preview 15

Bygg rent med `make -C tracker -f Makefile.test -j4` och kör `bash scripts/test-touch-input.sh`. Kör vid behov det riktade provet från tracker med `ulimit -s 65536 && build/tests/run_tests -tc='Evolve*'`.

Evolve-proven omfattar bland annat prioritering enligt sparad och tillfällig styrka, återgång, valbara steg, Cycle, livebyte, Bypass, Cancel, Apply och återöppning. Kontrollera CCT 23 med olika lägen i samma projekt, avvisning av ogiltiga värden och återgång till CCT 22. Vid 44,1 och 48 kHz jämförs anslagens placering vid uppspelning, WAV-export och export av separata spår.

I ett lokalt jämförelseprov under ASan och UBSan med tomma Tables gav Original 24 966 144 identiska kombinationer av vilobeslut, anslagsstyrka och timing mot Preview 14. Provet omfattade fraser från 1 till 128 steg, urval, Cycle och flera värden för Velocity, Activity, Duration och Recovery. För Follow Velocity kontrollerades 15 618 120 beräknade styrkor mot förra versionens kurva vid full effekt. Inget vilande slag hade högre målstyrka än ett kvarvarande valbart slag i samma grupp.

Pektester och Java-prov med simulerade enheter och filkällor godkändes. I ett lokalt prov med Surface och panelText med simulerade SDL-anrop rymdes 990 texter på 45 stående skärmstorlekar och träffytornas mittpunkter gav avsett val.

Alla 37 riktade tester för Evolve, förlängning av Phrase och effektkedjan godkändes med 354 076 kontroller. Vid livebyte mellan Original och Follow Velocity användes samma relativa detektionsnivå för jämförelsen av starttider. En fast tröskel registrerade tidigare det tio gånger svagare anslaget tre ljudramar senare under attacken. Med nivåerna anpassade låg avvikelsen inom en ljudram. Den svenska testlistan provades i Chromium med 320 pixlars bredd. Kryss, räknare, återställning, anteckningar, lagring och jämförelsen mellan de två förloppen godkändes.

Den lokala sviten, [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51601365249) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51601365062) för `0f83b685` gav samma slutresultat. Alla 1 591 tester och 143 543 557 kontroller godkändes utan överhoppade fall. Minnestesterna för Stretch och Beads godkändes också.

**Återstår på telefon** Följ [telefonprovet för Follow Velocity](docs/AMBR_EVOLVE.md). Jämför framför allt 01 och 09, återgång med Recovery, spelning under redigering och Save As i en kopia. Kontrollera läsbarhet och lyssna efter klick. Ingen fysisk enhet eller emulator har använts i dessa prov.

# AMBR 0.3.0 Preview 14

Kör `make -C tracker -f Makefile.test -j4` och `bash scripts/test-touch-input.sh`. Riktat prov från tracker med `ulimit -s 65536 && build/tests/run_tests -tc='Evolve*'`.

Alla 30 Evolve-tester godkändes med 123 949 kontroller. De omfattar urval, svaga respektive lika starka slag, motsatt tillfällig Velocity, återgång, 128 steg, Cycle, chops, Drift, Swing, Timing, förtida läsning över Chain-gräns, vilande rader i Age, långa ljud, Note Off, förhandslyssning, Bypass, naturligt låtslut och CCT 20–22. Anslagens positioner i WAV och separata spår jämfördes med uppspelning vid 44,1 och 48 kHz med högst en ljudrams avvikelse. Pektester och Java-prov med simulerade enheter och filkällor godkändes.

I ett separat lokalt prov med ASan och UBSan kontrollerades 361 984 kombinationer av fraslängd, urval, Activity och tidpunkt. Alla 23 347 968 radkontroller godkändes. Provet använde tomma Tables och kontrollerade antalet spelande rader, prioritetsordning, symmetri vid återgång och upprepning. Med två slag på 01 och 09, Volume 100 respektive 60, Velocity 75 % och Activity 50 % blev de beräknade styrkorna före vila 10 och 60 vid första toppen, 100 och 6 vid andra. Bara 01 spelades vid båda topparna i Preview 14. Värdena anger styrkan i sequencern, före ljudbehandling.

I ett lokalt layoutprov av Surface och panelText med simulerade SDL-anrop rymdes 765 texter på 45 stående skärmstorlekar. Radmitterna träffade rätt. Den svenska testlistan provades i Chromium med 320 pixlars bredd. Kryss, räknare, återställning, anteckningar, lagring och beräkning av antal anslag godkändes.

Det första lokala helhetsprovet avbröts i testet för Autofill i en förlängd Phrase. Testprogrammets objektfiler använde två olika versioner av Batch. Ett anrop skrev intervallet på byte 160 medan mottagaren läste på byte 168. Efter ett rent ombygge använde båda byte 168. Testfallet och samtliga 30 Evolve-fall godkändes då tillsammans. APK-filen och GitHub-jobben byggdes i separata rena kataloger.

Den fullständiga lokala omkörningen, [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51578048389) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51578048498) för `665fd69c` gav samma slutresultat. Alla 1 586 tester och 143 485 511 kontroller godkändes utan överhoppade fall. Minnestesterna för Stretch och Beads godkändes också. I sviten ingår prov av Saturation och Bitcrusher i båda ordningarna med olika Mix samt Bypass.

**Återstår på telefon** Följ [telefonprovet för Activity](docs/AMBR_EVOLVE.md). Kontrollera särskilt 8 till 2 slag, Bypass under spelning, återgång, förvalda volymer, Apply och återöppning av en kopia. Kontrollera även att panelen går att dra på en liten skärm. Lyssna efter klick, dubbla eller saknade slag, även vid omstart efter låtens slut. Ingen fysisk enhet eller emulator har verifierats här.

# AMBR 0.3.0 Preview 13a

Kör `make -C tracker -f Makefile.test -j4` och `bash scripts/test-touch-input.sh`. Riktade prov kan köras från tracker med `ulimit -s 65536 && build/tests/run_tests -tc='Age*'`.

De 31 riktade Age-testerna godkändes med 11 427 kontroller. De omfattar återhämtning under vila, två spår, sena anslag, Off och återaktivering, Print, Freeze för åtta spår med 128 regioner, full vila och formatet för tiondels procent. Pektester och Java-tester för bland annat inspelning, import och filhantering med simulerade enheter godkändes.

Utöver sviten jämfördes SampleAgeMemory med Preview 13 vid konstanta inställningar under ASan och UBSan. Över åtta spår, 128 regioner och samtliga tio Recovery-val i Hits gav 1 966 080 anrop samma ingående slitage och fasnyckel som tidigare. Samma antal nya mätvärden höll sig inom intervallet. Time gav 4 423 770 identiska avläsningar för alla 90 kombinationer av Duration och Recovery. Provet jämför värden i motorn, inte inspelat ljud.

I ett lokalt layoutprov av Surface och panelText med simulerade SDL-anrop rymdes 315 texter på 45 stående skärmstorlekar. Radmitterna träffade rätt. Den svenska testlistan provades i Chromium med 320 pixlars bredd. Kryss, räknare, återställning, anteckningar, lagring och tidsberäkning godkändes.

Hela den lokala sviten godkändes med 1 575 tester, 143 441 045 kontroller och inga överhoppade fall. Minnestesterna för Stretch och Beads godkändes. [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51567269282) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51567269222) godkändes för `f568978e`. Varken Androidemulator eller fysisk telefon har använts i dessa prov.

Följ [telefonprovet för Hits](docs/AMBR_AGE.md). Jämför en gles fras med åtta jämna anslag per takt. Prova Recovery Off och återaktivering under vila. Kontrollera två spår, växla mellan chops, välj Freeze och Print under vila och återuppta med Unfreeze. Kontrollera att Time med Duration 4 Bars och Recovery 4 Bars fortfarande går till fullt slitage och tillbaka på 24 sekunder vid 80 BPM.

# AMBR 0.3.0 Preview 13

Alla 19 riktade Evolve-tester godkändes med 79 483 kontroller. Korta konstanta PCM-buffertar i minnet användes för att mäta ljudets start. Vid 80 BPM och 8 kHz kontrollerades 1, 8, 18 och 30 ms med Swing och Microtiming. Med 20 ms gav den första raden efter en takt 160 ljudramars fördröjning, efter återgång noll och vid nästa mål 160 ramar tidigare. Täta par med en till sex tick mellan anslagen provades med Cycle Continue och flera Drift-lägen i block om 117 och 250 ramar.

Vid 120 BPM med Swing och Cycle jämfördes WAV och separata spår mot uppspelning vid 44,1 och 48 kHz. Alla 32 anslag stämde inom en ljudram. Övriga prov omfattar Drift Link, Bypass, liveändringar, Cancel, enbart Timing, Velocity i kombination, simulerad panel och äldre samt felaktiga projektfiler. Pektester och Java-prov för inspelning, ljudimport, projektbyte och återställning godkändes med simulerade enheter och filhanterare.

I ett separat lokalt prov prövades alla 106 kombinationer av två grannraders Microtiming från −5 till +5 tick där första anslaget kommer före det andra. Vid 80 BPM användes Timing 30 ms och en kontroll med Timing avstängt. Samtliga 424 par gav två detekterbara anslag med Timing på, liksom de 424 kontrollerna. Lägena var Drift av, Free, Ahead och Behind. Detta räknar anslag i den renderade signalen och bedömer inte den upplevda rytmen.

Ett separat prov med ASan, UBSan och läckagekontroll körde förloppsberäkningen för åtta spår och 16 gemensamma fraser under 8 192 takter. 6 291 456 avläsningar av spårens klockor, riktningar och styrvärden för Timing och Velocity klarade kontrollerna. Ingen ljudbelastning på telefon mättes. Den interaktiva svenska testlistan provades i Chromium med 320 pixlars bredd. Kryss, räknare, återställning, anteckningar, lagring och tidsberäkning fungerar där.

Alla 26 riktade Age-tester godkändes med 10 150 kontroller. Ett separat prov i SampleAgeMemory med åtta jämna anslag per takt, Volume 100 och Recovery 4 Bars gav i Hits ett stabilt Wear på 92,639 % (visas som 93 %). Efter fyra takter utan anslag visade nästa anslag 47 %. I Time med Duration 4 Bars och Recovery 4 Bars gick Wear från 0 till 100 % på fyra takter och tillbaka till 0 % efter ytterligare fyra trots samma anslagstäthet.

Samtliga 1 570 lokala tester godkändes med 143 439 768 kontroller och inga överhoppade fall. Minnestesterna för Stretch och Beads godkändes. [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51564050554) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51564050528) godkändes för `84f77049`. Varken Androidemulator eller fysisk telefon har använts i dessa prov.

Kör `make -C tracker -f Makefile.test -j4` och `bash scripts/test-touch-input.sh`. Följ [telefonprovet för Timing](docs/AMBR_EVOLVE.md) och jämför med Bypass. Prova egna chops, spara en kopia, öppna på nytt och kontrollera att inställningarna är kvar.

# AMBR 0.3.0 Preview 12a

Tolv riktade Evolve-tester godkändes med 40 319 kontroller. Ett prov mätte toppvärdet i stereobufferten från chipnomadRender med Bypass som referens. Testsignalen var konstanta PCM-värden i minnet. Vid både Volume 100 och 127 gav Velocity 0, 25, 50, 75 och 100 % ett svagaste anslag på 100, 70, 35, 10 respektive 1 % av referensen. Det starkaste var oförändrat vid alla fem lägena. Testet avser amplitud i en ren signalväg.

Testerna täcker även alla 101 lägen på Velocity, gränsfall för markeringar, Cycle, full återgång, nya mål över 128 förlopp, ny hastighet för en ensam rad, byte av spelbara rader under förhandslyssning, sparande, export och panelens startvärden. Lokala pek- och Java-tester godkändes. Den svenska testlistan provades i Chromium med 320 pixlars bredd. Kryss, räknare, anteckningar, nollställning, lagring och tidsberäkning fungerar där.

Ett separat beräkningsprov med EvolveMemory, ASan och UBSan körde åtta spår med 16 gemensamma fraser under 8 192 takter. Vid 6 291 456 avläsningar kontrollerades fras, tid, riktning samt två anslagsnivåer per avläsning, inklusive byten av starkaste rad och omräkning av urval. Inga avvikelser eller minnesfel rapporterades. Det här provet mäter styrvärden. Uppspelning med åtta samtidiga ljud på telefon behöver provas separat.

Alla 1 563 lokala tester godkändes med 143 400 604 kontroller. Inga fall hoppades över. Även minnestesterna för Stretch och Beads gick igenom. Både [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51558171810) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51558171768) godkändes för `8c457a49`. Ingen Androidemulator eller fysisk telefon har använts i dessa prov.

Kör `make -C tracker -f Makefile.test -j4` och `bash scripts/test-touch-input.sh`. Jämför också [Evolve på telefon](docs/AMBR_EVOLVE.md) med och utan Bypass. Prova sparad fras från Preview 12 med Save As, omstart, en ensam vald rad och flera valda rader. Kontrollera hur kontrasten uppfattas vid låg och hög Volume samt med övriga spår påslagna.

# AMBR 0.3.0 Preview 12

Kör `make -C tracker -f Makefile.test -j4` och `bash scripts/test-touch-input.sh`. Åtta riktade Evolve-tester godkändes lokalt med 3 017 kontroller. De omfattar 90 tidskombinationer, urval, steg 128, nivågränser, upprepade fraser på olika spår, befintlig Age, återgång, skyddade och ärvda nivåer, Cycle, varierande buffertstorlek, liveändringar och två WAV-stems. Även CCT 20 med och utan Drift, äldre format, ogiltiga värden samt simulerad panel med Apply, Bypass och Cancel ingår. Pekgeometri och Java-kontroller är godkända.

Alla 1 559 lokala tester godkändes med 143 363 302 kontroller och inga överhoppade fall. Även minnestesterna för Stretch och Beads gick igenom. Både [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51547659381) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51547659370) godkändes för `9fe03ef2`. Ingen Androidemulator eller fysisk telefon har använts i dessa prov.

Ett separat lokalt prov med motorns EvolveMemory lät åtta spår dela 16 frasnummer över 8 192 takter med olika intervall mellan frasbyten. Alla 6 291 456 avläsningar av tid, fras och riktning stämde mot en oberoende heltalsberäkning. ASan och UBSan rapporterade inga fel. Provet avser klockorna. Uppspelning med åtta samtidiga ljud på telefon behöver provas separat. I Chromium vid 320 pixlars bredd verifierades den svenska testlistans kryss, räknare, nollställning, anteckningar, lokala lagring samt tidsberäkning med och utan återgång.

På telefon återstår [lyssningsprovet](docs/AMBR_EVOLVE.md), Undo efter Apply, Save As, återöppning, aktiva FX, kombination med Drift och långvarig uppspelning av åtta spår.

# AMBR 0.3.0 Preview 11

Kör `make -C tracker -f Makefile.test -j4` och `bash scripts/test-touch-input.sh`. Samtliga 26 riktade Age-tester med 10 150 kontroller godkändes lokalt. De omfattar ett 64-taktersförlopp med två olika anslagstätheter, en uthållen röst, chop 128, förlängd halveringstid i Hits, återgång, Freeze, Reset, Print, ljudkurvor och CCT/CNI. Pektester med simulerat gränssnitt gick igenom. Ett separat lokalt stresstest av åtta DSP-röster vid 44,1, 48, 96 och 192 kHz slutfördes utan rapporterade minnesfel eller odefinierat beteende med ASan och UBSan.

Både [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51497643141) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51497643076) godkändes för `9c2d62eb`. Alla 1 551 lokala tester gick igenom, med 143 360 285 kontroller och inga överhoppade fall. Både Stretch och Beads klarade minnestesterna. Separata lokala prov kontrollerade alla 90 val av Duration och Recovery under tre förlopp per kombination. Alla 2 796 282 jämförelser av slitagenivå och 14 661 byten av inställningar medan klockan gick godkändes. Ändringar provades vid en tredjedel av uppgången och, när båda lägena hade återgång, en tredjedel av vägen tillbaka.

Testlistans åtta kryssrutor, tidsberäkning, anteckningar, nollställning och lokal lagring provades i Chromium med 320 pixlars bredd. APK-filen har ännu inte provats i emulator eller på fysisk Androidtelefon.

**Återstår på Android**

Använd ett befintligt sample, stäng av Cycle och låt samma fyrataktersfras upprepas. Följ [Age-guiden](docs/AMBR_AGE.md). Jämför varje typ med Bypass, prova därefter flera typer samtidigt. Kontrollera även Freeze under återgång, Save As, öppning, Unfreeze och Print. Lyssna särskilt efter klick och oönskade nivåfall.

# AMBR 0.3.0 Preview 10a

Kör `make -C tracker -f Makefile.test -j4`. Det nya testet `Android Phrase keeps the entire step range editable after redraw` kör Androids Phrase-kod med simulerad omritning. Det kontrollerar radgränsen, alla steg för längderna 1, 7, 16, 17, 32, 64 och 128, chopnummer, volym, radering, notinmatning, Undo, Redo och tom fras. Även en kortare Cycle ingår.

Ett separat lokalt prov med Androids redigeringskod och den gemensamma omritningen reproducerade felet på steg 17 i en Phrase med 32 steg i Preview 10. Efter rättningen gick samtliga 1 953 kontroller igenom för längderna 32, 128, 64, 17, 16, 15, 1, 7 och 127.

En utökad lokal körning med samma omritning kontrollerade varje rad i alla längder från 1 till 128 steg, inklusive övergång från lång till kort Phrase. För längder över 16 provades också instrumentbyte, FX, kopiering och inklistring med oförändrat innehåll på steg 16. Båda proven tillsammans klarade 35 650 kontroller. Pektesterna och Java-proven för ingångar, WAV och ljudimport godkändes. Den svenska testlistans sex kryssrutor, anteckningar, nollställning och lokal lagring provades i Chromium med 320 pixlars bredd.

För `966437f7` godkändes samtliga 1 544 lokala tester med 143 357 398 kontroller och livscykelproven för Stretch och Beads. Även [ordinarie CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51491735788) och [Androidbygget med efterföljande tester](https://github.com/svensalih/Choochoo-Touch/actions/runs/51491735833) godkändes.

**Telefonprov återstår**. Öppna en kopia av ett eget projekt med ett choppat instrument. Välj Phrase → Menu → Length → 2 Bars → Apply. Lägg olika chops på steg 16 och 17, ändra volym på steg 17 och kontrollera att steg 16 är orört. Testa även steg 32 och förläng sedan till 8 Bars. Välj en chop på steg 128 och prova Undo, Redo, uppspelning, Save As och återöppning. Stäng av Cycle vid lyssningsprovet.

# AMBR 0.3.0 Preview 10

Kör samma testkommandon som för Preview 9. Alla 19 Age-tester med 7 263 kontroller gick igenom lokalt. De omfattar separata frysta värden för åtta spår och 128 chops, återupptagning, CCT och CNI, startfas, val av mål, manuell och jämn indelning, trim, stereo, WAV och skydd av upptagen plats. Ett test med appens Undo-historik fångade att Reset tappade tidigare slitage. Efter rättningen klarar det både Undo och Redo. Pektestet och Java-tester för ingångar, WAV och ljudimport godkändes.

För `2cea6068` godkändes samtliga 1 543 lokala tester med 143 355 827 kontroller och livscykelproven för Stretch och Beads. Även [ordinarie CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51488439779) och [Androidbygget med efterföljande tester](https://github.com/svensalih/Choochoo-Touch/actions/runs/51488439796) godkändes.

**Kompletterande lokala prov**. Med simulerad telefonmiljö och riktig arbetstråd skapade Print ett nytt instrument. Undo behöll WAV-filen, Redo återställde instrumentet och ett simulerat byte av projektsession avbröt installation och rensade den oanvända filen. Separata gränsprov med AddressSanitizer, LeakSanitizer och UndefinedBehaviorSanitizer accepterade 8 MiB och nekade ytterligare en ljudram för både mono och stereo. Vid 48 kHz bearbetades alla 252 regioner per kanalformat för jämn indelning i 4, 8, 16, 32, 64 och 128 delar utan rapporterade fel. Den svenska testlistans kryss, räknare, anteckningar, återladdning och nollställning kontrollerades i Chromium med 320 pixlars bredd.

**Telefonprov återstår**. Följ [Age-guiden](docs/AMBR_AGE.md). Kontrollera Freeze över Stop och Play, flera chops och spår, Unfreeze, Reset följt av Undo, Print till ledig plats under spelning och återöppning efter Save As. Jämför originalet med det nya instrumentet på C4 utan ytterligare effekter. Prova även nekad skrivåtkomst på en testkopia och kontrollera att original och noter förblir oförändrade.

# AMBR 0.3.0 Preview 9

Kör `make -C tracker -f Makefile.test -j4` från roten. För enbart Age, kör `ulimit -s 65536` och `build/tests/run_tests -tc='Age*'` från tracker. Alla 13 Age-tester med 6 061 kontroller och totalt 88 riktade tester godkändes lokalt. Separata pektester täcker de fyra träffytorna, draggränser, av och på med bibehållen nivå samt styrning av uppspelningen. Java-proven för simulerade ingångar, WAV och ljudimport godkändes.

- Vid 44,1, 48 och 96 kHz gav alla 16 kombinationerna olika utsignaler för testvektorn. Varje aktiv typ provades också på 42 %. Bypass gav samma signal som alla typer av. Testet kontrollerar ändlighet, stereosymmetri och toppnivå för den angivna testsignalen.
- En jämförelse med Soft-formeln från Preview 8 vid 44,1 och 48 kHz gav exakt samma värden för tre slitagegrader och två styrkor på testvektorn. Liveändringar, övergång till bypass och återstart utan kvarvarande ljud i fördröjningsbufferten ingår.
- Nivåer och inaktiva typer kontrollerades i CCT och CNI, inklusive äldre instrument, ogiltiga värden och saknade fält. Ändringar av blandningen behåller slitaget under pågående uppspelning.

På `535cbc16` godkändes samtliga 1 537 lokala värdtester med 143 354 625 kontroller samt livscykelproven för Stretch och Beads. [Ordinarie CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51481337999) och [Androidbygget med efterföljande tester](https://github.com/svensalih/Choochoo-Touch/actions/runs/51481338018) godkändes på GitHub för samma kod.

**Extra belastningsprov på värddatorn.** Åtta samtidiga instanser av SampleAgeDSP kördes med varierande styrkor, omstarter, bypass, växlande blockstorlek och 3 145 728 stereoramar per samplingsfrekvens vid 44,1, 48, 96 och 192 kHz. Samtliga numeriska testvärden höll sig inom ±1 per röst. AddressSanitizer, LeakSanitizer och UndefinedBehaviorSanitizer rapporterade inga fel i det avslutade provet. Varje instans upptog 2 212 byte på värddatorn. Provet omfattade enbart Age och säger inget om maximal sammanlagd mixnivå eller ljudlatens på Android.

Det lokala paketet för ARM64 klarade ZIP-kontroll, APK-signatur v2/v3 och zipalign med 16 KiB sidstorlek. Biblioteket i APK-filen och de båda filerna i den lokala ZIP-filen verifierades byte för byte. I Chromium vid 320 pixlars bredd kontrollerades testlistans kryss, räknare, återläsning, anteckningar och beräknade styrkor med ett lokalt simulerat webbsvar. Lagring av lokalt öppnade filer kan bero på telefonens webbläsare.

**Telefonprov återstår.** Följ [Age-guiden](docs/AMBR_AGE.md) med egna samplingar. Lyssna efter ändringarnas styrka, klick under dragning och nivåskillnader när alla typer används samtidigt. Kontrollera återöppning, flera spår och ett äldre projekt. Ingen fysisk enhet eller emulator har använts för dessa prov.

# AMBR 0.3.0 Preview 8

Kör `make -C tracker -f Makefile.test -j4` från roten. För enbart Age, kör `ulimit -s 65536` och `build/tests/run_tests -tc='Age*'` från tracker. Åtta Age-tester med 2 695 kontroller har godkänts lokalt. De omfattar separata instrument, spår och regioner, alla 128 regioner, SLI, volym, återhämtning, Mute, loop, omstart, ändrad indelning, CCT/CNI, statusvärden, Drift, WAV-spår, bypass samt rendering vid 44,1 och 48 kHz med olika blockstorlekar. Peklogik och Java-kontroller av simulerade ingångar, WAV och import godkändes.

På `c4716a02` godkändes samtliga 1 532 lokala värdtester med 143 351 259 kontroller, däribland 83 riktade tester, samt livscykelproven för Stretch och Beads. Det lokala ARM64-paketet klarade ZIP-kontroll, APK-signatur v2/v3 och zipalign med 16 KiB sidstorlek. Det inbyggda biblioteket jämfördes byte för byte med det kompilerade biblioteket. ZIP-paketets båda filer verifierades mot originalen. Den svenska testlistan provades med ett simulerat lokalt webbsvar i Chromium vid 320 pixlars bredd. Kryss, räknare, återläsning, anteckningar och beräknat slitage kontrollerades. Lagring av lokalt öppnade filer kan bero på telefonens webbläsare.

[Ordinarie CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51475724906) och [Androidbygget med efterföljande tester](https://github.com/svensalih/Choochoo-Touch/actions/runs/51475724893) godkändes på GitHub för `c4716a02`.

**Telefonprov återstår.** Följ [Age-guiden](docs/AMBR_AGE.md) med eget ljud. Kontrollera även att ett annat chop är rent, att ljudet återhämtar sig efter paus, att reglagen finns kvar efter sparning och att snabb justering under uppspelning fungerar utan knäppar. Prova att öppna ett projekt från Preview 7 och lyssna med Age av. Ingen fysisk enhet eller emulator har använts för dessa prov.

# AMBR 0.3.0 Preview 7 • Rate och Full Cycle

Kör `make -C tracker -f Makefile.test -j4` från roten. För enbart Drift, kör `ulimit -s 65536` och `build/tests/run_tests -tc='Drift*'` från tracker. De 25 riktade testerna med 83 159 kontroller godkändes lokalt. Automatiska pekprov och Java-kontroller av simulerade ingångar, WAV och import godkändes.

- Rate kontrolleras mot transporttid i båda riktningarna genom 120 takter med alla fyra beteenden. Ändrad hastighet och separat gräns provas med olika enheter.
- Full Cycle mäts i den renderade stereosignalen vid 48 kHz. En förskjutning om 16 steg under fyra takter gav högst en ljudrams avvikelse för samtliga testanslag över två varv i båda riktningarna. Klocktestet provar även en sjutakters referens över 32 takter och följare på båda sidor om en vändning.
- Simulerad panel 320 × 640, Apply, Cancel, länkning, olika fraslängder, CCT 19 med och utan länkar, ogiltiga värden och nedgradering till CCT 18 ingår.

På `f148b3cf` godkändes samtliga 1 524 lokala värdtester med 143 348 564 kontroller samt livscykelproven för Stretch och Beads. Det lokala ARM64-paketet klarade ZIP-kontroll, signatur v2/v3 och zipalign med 16 KB. Det packade ljudbiblioteket var identiskt med det byggda. Den lokala ZIP-filen klarade arkivkontroll och jämförelse av APK:n. Kryss, räknare, nollställning, anteckningar, Repeat, Bounce och beräkningen av vändtid i testlistan kontrollerades i Chromium med 320 pixlars bredd.

**Kompletterande klockprov på värddatorn.** En separat beräkning av alla fraslängder 1–128 med en eller sexton upprepningar, båda riktningarna, alla fyra slutbeteenden samt 1, 4, 32 och 4 096 önskade takter gav 8 192 kombinationer. Vid kontrollpunkterna 0, 0,5, 1, 2 och 3 gånger den effektiva restiden var avvikelsen noll ticks. Ett separat prov i sequencern körde en källa och sju följare med olika fraslängder och procenttal under 96 takter per riktning och slutbeteende. Alla klockor följde referensberäkningen inom 0,000001 tick. Dessa prov gäller timing i mjukvaran.

[Ordinarie CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51470688655) och [Androidbygget med efterföljande tester](https://github.com/svensalih/Choochoo-Touch/actions/runs/51470688625) godkändes på GitHub.

**Telefonprov återstår.** Följ [Drift-guiden](docs/AMBR_DRIFT.md) med ett eget projekt. Bekräfta installation bredvid Preview 6, läsbarhet, jämna övergångar, stabilitet vid flera följare, upprepade varv utan hack samt Save As och öppning. Ingen färdig testlåt behövs.

# AMBR 0.3.0 Preview 6 • Drift Link

Kör `make -C tracker -f Makefile.test -j4` från roten. För enbart länktester, kör sedan från tracker med `ulimit -s 65536` och `build/tests/run_tests -tc='Drift Link*'`.

På version `ce537fac` godkändes samtliga 1 518 värdtester med 143 338 713 kontroller. Livscykelproven för Stretch och Beads, Androidproven av pekytor, simulerade ingångar, spår, projektkopior, kedjor, instrument, WAV och import godkändes. Lokalt ARM64-paket klarade ZIP-kontroll, signatur v2/v3 och zipalign med 16 KB. Det packade ljudbiblioteket överensstämde med det byggda. Testlistans åtta kryss, anteckningar, nollställning och båda reglagen kontrollerades i Chromium med 320 pixlars bredd. [Ordinarie CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51465058792) och [Androidbygget med efterföljande tester](https://github.com/svensalih/Choochoo-Touch/actions/runs/51465058794) godkändes. Telefonprov återstår.

Ett separat värdprov körde en källa och sju följare med olika fraslängder och styrkor vid 80 BPM i 30 sekunder per riktning. Maximal Continue prövades med källan på T1 och T8. Alla 49 924 kontroller av klockornas förskjutning, tidsordning, renderingslängd och ändliga ljudvärden godkändes. Detta mäter inte Androidlatens eller belastning på telefonen.

De sex riktade testerna med 14 115 kontroller godkändes på värddatorn.

- Renderade anslag på T1 och T8 jämfördes i båda spårordningarna med 7 respektive 16 steg. Vid 100 % sammanföll alla registrerade anslag för varje prov. Övriga snabbval höll sig inom en ljudram från de beräknade förskjutningarna på de första 20 anslagen. Källa och följare isolerades med mute.
- Liveinkoppling under liten och stor Free samt maximal Continue åt båda håll kontrollerades. Separata WAV-filer med 16 anslag på vardera följare och 4 på källan följde 100 % och −50 % inom en ljudram.
- Simulerad panel i 320 × 640, källval, reglage, Own, Bypass, Cancel, Apply, sparning, återläsning, felaktiga länkar och återgång till CCT 13 ingår.

## På telefon med en projektkopia

- [ ] Välj kort kick på T1 och bas på T2. Låt några anslag sammanfalla. Välj Behind, 125 ms, 2 Bars och Hold på T1 och tryck Apply.
- [ ] Öppna T2 → Phrase → Menu → Drift → Follow. Tryck T1. Kontrollera att 100 % är valt direkt och att båda spåren kommer senare tillsammans.
- [ ] Testa 50 %, 0 %, −50 % och −100 % samt valfritt värde med reglaget. Kontrollera Source och Now efter att rörelsen stabiliserats.
- [ ] Ändra T1 till Free. Prova andra fraslängder och extra basnoter mellan kickarna. Tysta kicken och kontrollera att basen fortsätter följa.
- [ ] Lägg även T3 som följare av T1. Ändra T3 utan att påverka T2. Kontrollera att T1 inte kan följa T2.
- [ ] Testa Own, Cancel, Apply, Undo och Redo. Jämför Bypass innan du sparar med nytt namn. Öppna projektkopian och granska länkar, styrkor och egna inställningar.
- [ ] Testa Continue, Stop och Play över kedjegränser. Lyssna efter avbrott, dubbelslag och förlorade noter vid liveinkoppling. Jämför exporterade spår.

# AMBR 0.3.0 Preview 5 • Riktad Drift

Samtliga 1 512 värdtester med 143 324 598 kontroller godkändes på `916563e7`. Separata livscykelprov för Stretch och Beads godkändes. Androidproven av pekytor, simulerade ingångar, spår, projektkopior, kedjor, instrument, WAV och import godkändes. Lokalt ARM64-paket klarade ZIP-kontroll, signatur v2/v3 och zipalign med 16 KB. Det packade ljudbiblioteket överensstämde med det byggda. Testlistans åtta kryss, anteckningar, nollställning och figur kontrollerades i Chromium med 320 pixlars bredd. [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51460049345) och [Androidbygget med efterföljande tester](https://github.com/svensalih/Choochoo-Touch/actions/runs/51460049426) godkändes på GitHub. Telefonprov återstår.

13 Drift-prov med 59 193 kontroller godkändes på värddatorn. Kör efter värdbygget från tracker med `ulimit -s 65536` och `build/tests/run_tests -tc='Drift*'`.

- Anslag mättes från stereoljud i 48 kHz med block om 257 ramar vid 80 och 120 BPM. I båda riktningarna höll 500 ms och en halv beat sig inom en ljudram från de beräknade tiderna över Cycle och Song-gränser. Vid 80 BPM gav block om 128 ramar samma anslag.
- Vid en hel takts rörelse och snabbaste tillåtna Continue registrerades 86 respektive 29 anslag på åtta sekunder med en not på varje steg vid 80 BPM. Pendulum testades i ljud. Hold, Return, Bounce och Continue provades även i klockmodellen.
- Tre spår delade en fras. Vid livebyte från 80 till 120 BPM låg T1 kvar på pulsen, T2 gick från +375 till +250 ms med en halv beat och T3 stannade vid −375 ms efter övergången. Stop och Play nollställde klockorna. I 44,1 kHz jämfördes WAV, spårfil och direkt uppspelning med Swing 60 %.
- Bypass, skydd för FX-fraser, simulerad panel, Apply, Cancel, CCT 16 och 17 inklusive ogiltiga värden ingår.

## På telefon med egen låt

- [ ] Installera bredvid Preview 4. Öppna en kopia av en äldre låt med en stadig kick på T1 och en kort virvel på T2 på beat 2 och 4.
- [ ] Öppna T2 → Phrase → Menu → Drift. Välj Behind, Beats, 1/2 Beat, 2 Bars, Hold. Tryck Play. Vid 80 BPM ska Now gå till +375 ms. Kicken ska ligga kvar.
- [ ] Prova Ahead från ny start. Virveln ska hamna upp till 375 ms tidigare. Byt till ms och kontrollera att värdet står kvar när du ändrar BPM.
- [ ] Jämför Return, Bounce, Pendulum och Continue över flera takter. Lyssna även över Chain-gränser och med täta hi-hats. Stop följt av Play ska alltid börja på noll.
- [ ] Prova Bypass, Cancel, Apply, Undo och Redo. Spara under nytt namn och öppna igen. Kontrollera riktning, läge, enhet och spår.
- [ ] Kontrollera läsbarheten och lyssna efter knäppar, bortfall och dubbelslag vid liveändringar och med åtta spår.

# AMBR 0.3.0 Preview 4 • Drift

Samtliga 1 506 värdtester godkändes med 143 288 738 kontroller på kodversion `345b9e20`. Separata livscykelprov för Stretch och Beads godkändes. Den fristående tidsmodellen klarade 393 216 slagvärden och 576 fall med täta par. [Ordinarie CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51448289603) godkändes på GitHub.

Sju av värdtesterna gäller Drift och omfattade 23 333 kontroller. Kör från tracker efter värdbygget med `build/tests/run_tests -tc='Drift*'` och 64 MB stack. Inga telefonresultat ingår.

- Vid 48 kHz mättes 40 anslag per variant över Cycle 5 och frasgränser vid 80 BPM. Timing 0, +1, −2 och +2 ticks höll sig inom en ljudram från vald förskjutning. Två olika blockstorlekar gav samma anslag vid Timing 0.
- Vid 44,1 kHz, 120 BPM och Swing 60 % jämfördes 32 anslag i realtid, WAV och en separat spårfil. Avvikelsen höll sig inom en ljudram.
- Kurva, gränser, skilda frön, liveändring och återgång, stopp, ljudlikhet vid avstängning och undantagen FX-rad, CCT 16 samt simulerad panel med Bypass, Apply och Cancel godkändes.

## Ytterligare jämförelser på dator

- Med Drift av blev 1 233 600 stereoramar bitidentiska med Preview 3 från 1f167814. Jämförelsen använde 44,1 och 48 kHz, Cycle 5 med Continue, Microtiming samt Swing av respektive 57 %.
- Fem separata scenarier godkändes i ett tillfälligt värdprov. T2 på vartannat steg följde de 16 förväntade tiderna under de två första takterna. Vid 200 BPM och Amount 24 ms registrerades samtliga 64 anslag för både korta ljud och chops med respektive utan +5 ticks på vartannat steg. Åtta spår med olika Cycle höll samma radklocka vid tempobyten. Kurvan fortsatte genom mute och Chain-byte och började om efter Stop. CCT 16 utan Swing gick att spara om som CCT 13 efter avstängning.
- I en 320 pixlar bred webbläsarvy kontrollerades testlistans 32 punkter, första taktens värden, avstängning av Drift i figuren, sju kryss, räknare och anteckningar. Detta är ett fristående pedagogiskt prov.
- Lokalt ARM64-paket klarade ZIP-kontroll, signatur v2/v3, zipalign med 16 KB och jämförelse av den packade ljudmotorn med den byggda filen. Androidproven av pekytor, instrument, kedjor, projektkopior, simulerade ingångar, WAV och import godkändes.

## På telefon med en egen låt

- [ ] Öppna en kopia av ett äldre projekt och lyssna med Drift av. Behåll originalet i dess tidigare format.
- [ ] Lägg en kort hi-hat på vartannat steg på T2 och en stadig kick på T1. Använd vanliga noter, instrumentnummer på raden och inga rad-FX.
- [ ] Välj T2 → Phrase → Menu → Drift. Prova 12 ms, 2 Beats och 35 %. Starta Play. Växla Bypass under flera takter.
- [ ] Prova 24 ms och 1 Beat. Dra i Return. Lyssna efter dubbelslag, bortfall och knäppar på närliggande noter.
- [ ] Prova Cycle 5 med Continue över två fraser. Kicken ska hålla stadig puls. Kontrollera även Stop följt av Play.
- [ ] Kontrollera Cancel, Apply, Undo och Redo. Spara med nytt namn och öppna igen. Kontrollera T1 och T2 var för sig.
- [ ] Exportera WAV. Jämför rytmen med Play från samma start och lyssna med flera samtidiga spår.

# Drift • separat förstudie

Se [mätningar, begränsningar och kommandon](docs/AMBR_DRIFT.md#5-vad-är-verifierat). Två riktade C++-prov samt tidsmodell och webbläsarprov godkända. Lyssningsbedömning och Androidintegration återstår.

# AMBR 0.3.0 Preview 3

## Verifiering

- Pekprovet hittade en felkoppling mellan andra radens text och dess värden. Rättat genom gemensam beräkning för tryck och etikett. Separat omprov av panel, uppspelning och rendering gav tre godkända prov med 111 977 kontroller, inklusive fem höjder och tre pixeltätheter för panelen.
- 1 499 godkända lokala värdtester. Efter rättningen byggdes de berörda testerna om. 50 riktade tester godkändes med 601 652 kontroller inklusive alla sex snabbval och samtliga 128 längder. Stretch, Beads, Androids simulerade ingång och Java-proven för ljud och import godkändes.
- Lokal APK 0.3.0-preview3, ARM64, kod 72. Signatur v2/v3, zipalign 16 KiB, arkiv och paketerat ljudbibliotek verifierade. SHA-256 `3c6d2d43f4abeba0bd6c0ca4bb92c1592e0622debf9cae86a89c7c5166c59287`.
- [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51438577887) godkänd. [Androidbygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/51438577420) publicerade en separat APK. Nedladdningen via CLI nekades så den lokala signaturkontrollen gäller bara lokal APK. Ingen emulator eller fysisk telefon har använts.

## På telefon med eget projekt • väntar

- [ ] Öppna en kopia från Preview 2. Kontrollera tempo och befintliga noter.
- [ ] Välj Phrase → Menu → Length. Prova alla sex snabbval. Kontrollera 4, 8, 16, 32, 64 och 128 steg. Välj Cancel.
- [ ] Skriv 5 och kontrollera att 1.25 Beats visas. Prova sedan 4 Bars → Repeat pattern → Apply. Kontrollera 64 steg.
- [ ] Välj Cycle 5 på två efterföljande 16-stegsfraser med Continue på båda. Efter Apply ska andra frasen börja på steg 2. Byt den andra till Restart och kontrollera steg 1. Kontrollera hjälpraden i båda lägen.
- [ ] Spara en kopia, öppna igen och lyssna efter ändringar i rytmen.

# AMBR 0.3.0 Preview 2 • Cycle

## Datorprov

- Första helkörningen fångade en regression för tidiga noter vid förhandslyssning. Prognosen läste ur redigerarens projekt i stället för ljudtrådens publicerade version. Rättat och omprovat med ändrad timing enbart i ljudets kopia. Tillagt prov för ett giltigt HOP och ett cirkulärt HOP med ett andra spår som fortsätter.
- 49 riktade tester godkända. De omfattar perioderna 1–128, två spår, fem mot sexton, ny start, Chain-byte, Song-loop, Swing, tidig not vid frasbyte, förkortning, CCT 15 och avvisade felaktiga fält.
- WAV vid 48 kHz med Continue och 44,1 kHz med Restart samt MIDI för båda. Under 32 steg låg anslagen på steg 1, 6, 11, 16, 21, 26 och 31 med Continue. Med Restart kom 1, 6, 11, 16, 17, 22, 27 och 32. Noten på rad 14 låg kvar och hördes inte.
- På Linux godkändes samtliga 1 498 värdtester för 2fdc81fd med 143 265 008 kontroller. Testerna kördes i tracker med 64 MiB stack. Separata livslängdsprov för Stretch och Beads godkändes.
- Androids ljudingång med simulerade enheter och Java-proven för projekt, ljud och import godkändes. Ingen emulator, telefon eller extern ljudenhet användes.

### Separata lokala prov

- En tillfällig testmiljö körde tre kompletterande prov med totalt 111 257 kontroller. Panelen med simulerad skärm provades vid fem skärmhöjder och tre pixeltätheter, inklusive Apply, Cancel, Off, Make unique, Edit shared, Undo och Redo.
- Åtta spår följdes i 2 048 steg. Fraslängderna var 16, 8, 15, 32, 12, 16, 64 och 128. Cyklerna var 5, 3, 7, 9, 11, 13, 17 och 127. Kontrollerna jämförde transportens position, spelad rad, tonhöjd, Song och Chain vid varje steg.
- Två spår, 80 steg och 48 kHz. Den renderade stereosignalen med Cycle 5 var identisk med fem manuellt utskrivna 16-stegsfraser i både Continue och Restart. Provet använde ett 44,1 kHz-sample, Swing, Microtiming och panorering. Samma signal vid block om 128 och 256 ljudramar. Detta mäter ljuddata på dator. Latens och ljudavbrott på telefon behöver egna prov.
- Den fristående testlistan provades vid 320 pixlars bredd. Sju kryss, räknare, återställning, anteckningar och jämförelsen av Continue och Restart fungerade.

### Androidbyggen

- Källversion 2fdc81fd. Lokalt bygge för ARM64 med lägsta SDK 26 och mål-SDK 36. APK-arkivet, signatur v2/v3 och zipalign med 16 KiB godkändes. Båda ljudbiblioteken jämfördes byte för byte med byggfilerna. ELF-segmenten har 16 KiB justering. Lokal SHA-256 är `251a6dd6e15535c0215b4af4136cb1f56014e605bdca62ef412e9a1fb7bbfe8d`.
- [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51424683853) och [Androidbygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/51424683889) godkändes. Använd [ZIP med APK för 2fdc81fd](https://github.com/svensalih/Choochoo-Touch/actions/runs/51424683889/artifacts/17702640786) eller det lokala bygget. De har olika tillfälliga testcertifikat. Den tidigare byggkörningen på samma gren saknar rättningen för tidiga noter.

## Telefonprov med eget ljud • väntar

- [ ] Öppna en kopia av en äldre låt i en egen mapp. Kontrollera takt, noter och ljud.
- [ ] Skapa en 16-stegsfras på T1 med kick på steg 1 och ett annat ljud på T2 på steg 1 och 14. Använd olika fraser. Slå på Loop i Menu.
- [ ] På T2 välj Phrase → Menu → Cycle → 5 → Apply. Continue är förvalt. Lyssna minst fem takter från start. Slagen möts igen på första steget i sjätte takten. Markören på T2 visar bara 1–5.
- [ ] Växla till Restart genom att trycka på Continue. Efter Apply börjar båda på ettan varje takt. Prova Stop följt av Play.
- [ ] Prova två Chain-rader med samma cykel och Continue på båda. Kontrollera även Make unique och Undo. Spara med Save As, öppna igen och exportera WAV.
- [ ] Välj Cycle → Off → Apply. Noten på 14 ska höras igen. Ändra och välj Cancel. Kontrollera att det förra valet ligger kvar.

# AMBR 0.3.0 Preview 1

Datorproven omfattar alla längder 1–128, 6 720 gemensamma steg med fyra spår, åtta samtidiga spår, en blandad Chain över två Song-rader, ändring under uppspelning, global Swing över sju steg och tidigt första anslag på 15 steg. WAV mäts vid 44,1 och 48 kHz. CCT-provet omfattar tomma och fyllda fraser, felaktiga längder och rad 128 med EQ, FX och timing. Övriga riktade prov omfattar Undo, delade referenser, Rest, gest vid skärmkanten och redigering över taktgränser.

## Verifierat på dator

- Källversion a195e481. Alla 1 491 värdtester godkändes på Linux med 143 194 282 kontroller. Körda från tracker med rätt sökvägar till fixturer och 64 MiB stack för testprocessen. Separata livslängdsprov för Stretch och Beads godkändes.
- 34 riktade tester godkändes, inklusive förkortning under uppspelning med fortsatt puls på ett annat spår. I en tidigare körning gav snapshot från en ny buffert fel tomvärde på borttagna steg. Rättat och omprovat. Historiken klarar fortfarande 64 vanliga notändringar.
- Separat prov av längdpanelens kontrollkod och träffytor med simulerad skärm och transport godkändes. 1 095 kontroller, inklusive fem skärmhöjder och tre pixeltätheter. Androids inmatningsprov med simulerade enheter och Java-proven för projekt, ljud och filimport godkändes. Ingen emulator, telefon eller extern ljudingång användes.
- Lokalt byggd AMBR-0.3.0-Preview-1.apk för arm64-v8a, lägsta SDK 26 och mål-SDK 36. APK-arkivet, signatur v2/v3 och zipalign med 16 KiB godkändes. Ljudbiblioteket motsvarade det slutliga lokala bygget byte för byte. Lokal SHA-256 är `7a72c8e1e2e0e4a146af6ba15fa41aff648875fa4a964d7ae985694db6f90f05`.
- [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51420297747) och [Androidbygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/51420297737) godkändes för a195e481 inklusive slutlig testsvit. Androidbygget lade upp [APK i ZIP](https://github.com/svensalih/Choochoo-Touch/actions/runs/51420297737/artifacts/17700795970). Det använder ett annat tillfälligt testcertifikat än det lokala bygget. Välj ett av byggena.

## Telefonprov med eget ljud • väntar

- [ ] 01. Installera bredvid 7h. Öppna en kopia av en äldre låt, lyssna på tempo och tidigare noter. Börja sedan ett nytt projekt.
- [ ] 02. Lägg ett ljud på steg 1 i T1. Välj Phrase → Menu → Length → 64. Tryck på Add empty så att Repeat pattern visas. Tryck Apply. Kontrollera steg 1, 17, 33 och 49.
- [ ] 03. Ändra bara steg 33. Lägg till en annan not på steg 64. Kontrollera uppspelning och att början av varje takt syns. Spela även en hel fras i 128 steg.
- [ ] 04. Låt T1 ha 16 steg. Skriv 15 på T2 och 7 på T4. Välj 64 på T3. Slå på Loop och tryck Play. Lyssna på den gemensamma pulsen och hur kortare mönster flyttar sig.
- [ ] 05. Markera från 14 till 19 via radnumren, sedan 62 till 67. Prova Swing, Humanize, Microtiming, EQ och Cancel. Dra till sista steget och kontrollera att steg 1 lämnas ifred.
- [ ] 06. Korta en fylld fras till 8. Prova Cancel vid varningen. Bekräfta sedan med Delete och prova Undo och Redo. Kontrollera att även sista noten kommer tillbaka.
- [ ] 07. Använd samma Phrase på två ställen. Prova Make unique och kontrollera att den andra är oförändrad. Prova att ändra längd under Play medan ett annat spår fortsätter.
- [ ] 08. Lägg en 64-stegsfras på en Song-rad. Välj Rest 4 bars på annat spår. Prova även med 15 steg. Spara, öppna igen och jämför insatser i Song, WAV och Stems.
- [ ] 09. Kontrollera ljudglapp och minne med egna långa samplingar. Notera telefonmodell, tempo, spår och steg vid fel.

# AMBR 0.2.8 Preview 7h

Telefonproven är uppskjutna. Ingen färdig testlåt medföljer.

- 30 riktade datorfall med 16 233 kontroller godkändes. Bland dem finns de riktiga Android-hanterarna med simulerad skärm, tom och blandad Song-rad, åsidosatt förslag, Cancel, alla 16 träffytor i en simulerad 360 × 800-yta, återgång till nummer efter notredigering, klassiska Chains, Patterns, brist på lediga Phrases, inaktuell destination och gemensamt Undo/Redo.
- Vid 80 BPM, 44,1 kHz och 128 ramar per block skapades en fyrtakters Rest från förslaget på en tom T2-cell. Efter CCT-sparning och återöppning jämfördes första signalen på T2 med direktstart från andra raden. WAV och Stems hade exakt 529 200 extra ramar (12 sekunder). Song med Loop låg inom en ram från samma insats.
- scripts/test-touch-input.sh, WavTapCheck, AudioExtractCheck och AudioImportCheck godkändes på dator. Testerna omfattar inga riktiga ljudingångar.
- Lokal helkörning av Makefile.test med 1 478 godkända fall och 143 183 931 kontroller, noll misslyckade och noll överhoppade fall. Stretch och Beads klarade minnesproven.
- Android ARM64, version 0.2.8-preview7h, kod 69. ZIP-integritet, APK-signatur v2/v3 och 16 KiB-justering godkända. Biblioteket i APK-filen matchade den slutliga libchipnomad.so byte för byte. Lokal AMBR-Preview-7h.apk har SHA-256 `9cc10695e900efd7baca2f2da0a48af8848188b0b9428e7872803188d1360255`.
- [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51387258022) och [Androidbygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/51387257927) för a9fd43a0 slutfördes med godkänt resultat, inklusive den slutliga testsviten. [APK i ZIP](https://github.com/svensalih/Choochoo-Touch/actions/runs/51387257927/artifacts/17685736664) har ett eget testcertifikat. Välj ett av byggena. Installation på emulator och telefon återstår.

Vid senare telefonprov, använd en egen låt. Låt T1 ha fyra takter på rad 01 och T2 börja på rad 02. Tryck på T2 rad 01 och sedan Rest 4 bars. Kontrollera insats, Undo, Redo och återöppning. Prova även långtryck på förslaget, egen längd, olika långa Chains och Cancel. Jämför Song, WAV och Stems från samma startrad.

# AMBR 0.2.8 Preview 7g

Telefonprov uppskjutna. Ingen färdig testlåt ingår.

- Före rättningen misslyckades två nya testfall. Vid 44,1 kHz från andra Song-raden fick T1 529 728 byte ljuddata men angav 1 058 928. T2–T8 startade från första raden. Export till en obefintlig mapp rapporterade framgång.
- Efter rättning godkändes 21 riktade datorfall med 12 075 kontroller. Bland dem finns T1–T8 från andra raden med kontroll av längd, ton och tyst mellanrum. Även upptaget namn på T2, städning av T1, nekad öppning, avbrott och utdataformat för 24-bitars PCM och 32-bitars flyttal ingår.
- Vid 48 kHz och 80 BPM användes en fyrtakters Chain, Repeat och Make unique i sista takten. Efter CCT-sparning och återöppning kontrollerades 128 steg i exporterad stereomix på cirka 24 sekunder. Tonmätningen använder nollgenomgångar i 20 ms per steg för chops 1, 64, 65 och 128. Den omfattar också variationen på steg 113. Befintligt prov av åtta spår och återinspelning av T1 kördes vid 44,1 och 48 kHz.
- scripts/test-touch-input.sh med simulerade ingångar samt WavTapCheck, AudioExtractCheck och AudioImportCheck godkändes. Dessa körningar använder inga riktiga Android-enheter.
- Lokal helkörning av Makefile.test med 1 473 godkända fall, noll fel och 143 179 358 kontroller. Stretch och Beads klarade minnesproven. Fallet för 24/32 bitar tillkom efter start av helkörningen och ingick i de 21 riktade fallen ovan.
- Ett separat, lokalt Linuxprov med simulerade fel i fwrite för PCM och huvud, fflush, fseek och fclose klarade 20 kontroller. Varje fel gav misslyckad export och ingen kvarlämnad WAV i provmappen.
- Android ARM64, version 0.2.8-preview7g, kod 68. ZIP-integritet, APK-signatur v2/v3 och 16 KiB-justering godkända. Biblioteket i APK-filen matchade byggd libchipnomad.so byte för byte. Lokal AMBR-Preview-7g.apk har SHA-256 `f46eca6b99d26270c05128cea7681d6223e912925f33d33937937e2e995456ba`.
- Både [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51383026488) och [Androidbygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/51383026658) för 8d410d8a slutfördes med godkänt resultat, inklusive den slutliga testsviten. [APK i ZIP](https://github.com/svensalih/Choochoo-Touch/actions/runs/51383026658/artifacts/17684681764) har ett eget testcertifikat. Välj ett av byggena. Installation på emulator och telefon återstår.

Vid senare telefonprov, använd en kopia av en egen låt. Välj Song → Menu → Project → Export. Jämför Start row 01 och 02 i WAV → Export och WAV → Stems. Kontrollera att insatserna hamnar rätt på alla aktiva spår. Lyssna även efter tappade sluttoner och jämför mot Resample T på ett valt spår utan gemensamma effekter. Prova privat lagring och vald arbetsmapp.

# AMBR 0.2.8 Preview 7f

Telefonproven är uppskjutna. Ingen färdig testlåt ingår.

- scripts/test-touch-input.sh godkändes med simulerade ingångar. Kontrollerna omfattar bland annat rätt steg vid rullning, nytt ljud via Instr, fel vid inspelningsstart, avbrott före signal, manuellt stopp, fingerlyft, full synlig lista, inga fria platser samt ändrat spår, steg och projektversion under import.
- WavTapCheck, AudioExtractCheck och AudioImportCheck godkändes. De kontrollerar trycksekvenser, WAV-huvuden, oförändrade byte över flera buffertar, två avbrottslägen, tom källa och skrivfel. De kör inte Androids avkodare.
- Tre lokala mätningar med syntetiskt ljud på åtta spår, 48 kHz och 128 ramar per block. På en arbetstråd sorterades 10 000 simulerade filnamn på 25–56 ms. Kopiering av 48 MiB PCM16 stereo i minnesbaserad lagring tog 40–65 ms med AudioImport.copy. Native WAV-läsning tog 27–30 ms. Kopiorna var byteidentiska. Motorn renderade 108, 102 respektive 98 block. Efter de tre inledande blocken per körning hittades inga helt tysta block eller ogiltiga energivärden. Provet omfattar varken faktisk kataloghämtning via SAF, enhetens ljuddrivrutin, bytet av aktivt instrument eller korta hörbara klick.
- Lokalt Androidbygge av 692ddb95 för ARM64, version 0.2.8-preview7f, kod 67. ZIP-integritet, APK-signatur v2/v3 och 16 KiB-justering godkända. libchipnomad.so matchade det byggda biblioteket. SHA-256 för lokala AMBR-Preview-7f.apk är `25818fd82bbeb69ae125aae5d21e1d6da43f217b74118e63acd832ca63473c14`.
- [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51365361591) och [Androidbygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/51365361833) slutfördes med godkänt resultat. [APK i ZIP](https://github.com/svensalih/Choochoo-Touch/actions/runs/51365361833/artifacts/17677575669) har separat testcertifikat. Välj ett av byggena. Installationsprov på emulator och telefon återstår.

Vid senare telefonprov mäts vägen från långtryck på instrumentcellen till Record eller Load sound. Målet är två gester när behörigheterna är klara. Från tom Note till spelbar not tillkommer dubbeltryck på fil eller signal och Stop rec. Redovisa Androids tillstånds- och filväljardialoger separat. Prova kabelbrott med och utan inspelad signal, manuellt vald Line In, Mic, WAV och video under uppspelning. Kontrollera att steg, spår och övriga ljud är kvar.

# AMBR 0.2.8 Preview 7e

Telefonproven för 7c.1, 7d och 7e är uppskjutna på användarens begäran. Ingen ny testlåt behövs.

- 13 riktade testfall med 9 281 kontroller godkända på dator. Omfattar bland annat autosparning, avbrott, Save As, lediga instrument, återställning av tidigare sparning, flytt med inbäddat stereoljud och en avsiktligt ändrad byte i inbäddat ljud.
- En separat lokal körning med ANDROID_BUILD för project_io.cpp verifierade att samma sparfunktion nekar överskrivning av både låt och autosparning vid oladdad WAV. Fyra fall godkända, varav tre överlappar urvalet ovan.
- ProjectReplaceCheck med simulerad dokumentmapp godkänd. Den provar 16 kombinationer av fel vid namnbyten, återställning och städning, upptaget namn, avbrutet filbyte och efterföljande sparning.
- scripts/test-touch-input.sh, WavTapCheck och AudioExtractCheck godkändes på dator. Ingångar simulerades.
- Lokalt Androidbygge av 070bb765 för ARM64, version 0.2.8-preview7e, kod 66. Godkänd ZIP-integritet, APK-signatur v2/v3 och 16 KiB-justering. Biblioteket i APK matchar byggd libchipnomad.so byte för byte. SHA-256 för lokala AMBR-Preview-7e.apk är `b9bc07d364e3abf585ccd26e1210ff4da969f73d52143dc002150f2c0ee4f0d9`.
- Två lokala kontrollpaket från samma källkod byggdes i tillfällig lagring med testcertifikat och distributions-ID se.svensalih.choochootouch. apksigner och aapt bekräftade samma certifikat, samma paketnamn och versionskoder 65 respektive 66. Kontrollpaketen distribueras inte. Ingen produktionsnyckel skapades. Installation och bevarade data på emulator eller telefon återstår.
- [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51357916263) och [Androidbygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/51357916490) slutfördes med godkänt resultat, inklusive testsviten efter uppladdningen. [APK i ZIP](https://github.com/svensalih/Choochoo-Touch/actions/runs/51357916490/artifacts/17672734332) har egen testnyckel. Välj antingen den eller den lokala APK-filen.

Vid senare telefonprov används kopior av egna låtar. Kontrollera New, Save, Save As, Recent, Restore previous save och Resume efter avbrott i privat och vald mapp. Flytta en komplett CCT till den nya versionen och jämför ljuden. Prova även ett äldre projekt med extern WAV som saknas. Kontrollera både avbryt och bekräftad separat kopia. Kontrollera sedan att vanlig sparning fungerar efter att ljudet laddats igen.

# AMBR 0.2.8 Preview 7d

14 riktade tester godkända, inklusive alla 256 LST-värden, tomma och spelbara grooveplatser, äldre referenser, avbryt, uttrycklig bekräftelse, Autofill och spårspecifik Makeup.

## Automatiska kontroller av e7cda903

- Lokalt godkändes 1 466 av 1 466 testfall med 143 178 768 kontroller. Inga överhoppade fall. Stretch och Beads klarade minnesproven.
- scripts/test-touch-input.sh, WavTapCheck och AudioExtractCheck godkändes. Ljudingångarna simulerades.
- APK för Android 8 eller senare, ARM64, version 0.2.8-preview7d, kod 65. Lokal ZIP-integritet, APK-signatur v2/v3 och 16 KiB-justering godkända. Biblioteket libchipnomad.so i paketet var byte för byte identiskt med det lokala bygget.
- Lokal AMBR-Preview-7d.apk har SHA-256 `d1cee42caf6a95d57a748607d8120dd1b067b936bf257ac7edb302d3d8ca0333`. GitHub signerar med en separat testnyckel. Välj ett av byggena.
- [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51352940505) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/51352940508) slutfördes med godkänt resultat.
- [GitHub APK i ZIP](https://github.com/svensalih/Choochoo-Touch/actions/runs/51352940508/artifacts/17670654844) gäller samma källkod. Ingen installation, uppspelning eller gestkontroll på emulator eller fysisk telefon har utförts för 7d.

## Telefonprov med eget material · väntar

1. Spela två spår i en ny testlåt. Välj Phrase → FX + → tom FX-cell → Sequencer FX. Tryck på namnet bredvid GRV. Groove 0 ska visa Ready.
2. Välj ett tomt groove, exempelvis 1 i ett nytt projekt. Kontrollera varningen för ett spår. Tryck Cancel och spela vidare. Kontrollera att 0 är kvar. Prova GGR och kontrollera varningen för alla spår. Next used ska leda till ett spelbart groove om ett annat finns.
3. I en kopia, bekräfta ett stopp för GRV. Det andra spåret ska fortsätta. Spara och öppna igen. Kontrollera att stoppet finns kvar. Testa även Autofill med tomt groove och avbryt efter första varningen.
4. Använd ett loopat sample med start en bit in i ljudet. Välj Sample FX → LST. Skriv 32 och byt tecken med +/−. Kontrollera −32 och +32 vid uppspelning och efter återöppning.
5. Om en låt redan har Compressor på plats 1 eller 2, prova F14 respektive F24 med låg lyssningsvolym. Kontrollera dB och Clip risk vid förstärkning. Byt till ett spår utan Compressor och kontrollera att varningen försvinner.

# Samlad ljudkontroll efter Preview 7c.1

Den här kontrollen gäller appkoden i d594a294. Telefonprovet för 7c.1 sköts upp på användarens begäran. Inga ändringar i ljudmotor, gränssnitt, projektformat, paket eller signering.

Hela den lokala testsviten godkändes med 1 462 testfall och 143 177 918 kontroller. Inga fall hoppades över i sviten. Minnesproven för Stretch och Beads gick igenom. Sökning och filtrering i den fristående rapporten kontrollerades i Node med simulerade webbläsarobjekt. Ingen fysisk enhet eller emulator användes.

### Två nya automatiska prov

Kör från tracker med `make -f Makefile.test -j4 build` och `build/tests/run_tests -tc="Touch eight tracks*,Touch sample pitch*"`. Filen test_touch_audio_path.cpp skapar sitt material internt.

- T1 spelar fyra 40 ms långa chops i ordningen 1, 64, 65 och 128 fyra gånger. Testet använder samma writeChop som Phrase. När notområdet tar slut sparas ett Slice-kommando i en ledig effektkolumn. Varje chop har sin egen frekvens. T2–T8 spelar fyra sekunder långa ljud. Varje radbyte kontrolleras mot alla åtta spår och de sju långa ljudens läspositioner.
- Under första takten ändras Delay send, master-EQ i förhandslyssning, Drive, Bitcrusher Rate, en instrumentvolym och tempo från 80 till 100 BPM. T1 tas ur inspelningsbufferten. WAV skrivs, läses tillbaka och jämförs värde för värde. Projektet med inbäddade samplingar sparas och öppnas i en ny motor. Nästa uppspelning körs vid 100 BPM. Livekommandot för Delay och EQ-förhandslyssningen är tillfälliga.
- Båda körningarna upprepades vid 44,1 och 48 kHz. Alla 64 kontrollerade chopanslag hade rätt ton i inspelningen. Inga tappade bildrutor rapporterades från inspelningsbufferten. Ingen hel blocktystnad efter inledningen, ogiltiga värden eller fullskaletoppar i detta blandade test. Blocklängden var 128 stereobildrutor. Testet mäter inte Androids schemaläggning eller kortare hörbara klick.
- Det andra provet kontrollerar att RNS behåller vald slice under anslaget, SPT ger en oktav upp och ned, SSP ger normal och dubbel hastighet över två hela kornfönster, SST och STA ger samma start och SEN styr slutet. Totalt 9 168 kontroller i de två riktade testerna.

### Separat genomgång av effekter

Se [katalogen](FX_CATALOG.md) och [mätvärdena](docs/ambr-7c1-fx.csv). Engångsmätningen på dator använde samma motor och instrumentens grundinställningar. Varje prov renderade en not med nummer 48 och volym 100 i 0,4 sekunder vid 48 kHz. Sample använde ett frekvenssvep med en andra ton. Slice-proven använde 16 lika delar. SRS provades vid 850 Hz. LST provades med loop och slutvärde 70. TF1 och TF2 använde Rotary och Compressor. 302 poster spelades tre gånger vardera, totalt 906 renderingar. Alla värden var ändliga.

CSV visar det interna kommando-ID:t och om samma ID var synligt i något av de provade sammanhangen. A och B är provvärden. För poster utan mätvärden är de enbart föreslagna provgränser. peak_linear är den högsta absolutnivån över de tre renderingarna, rms_A_B är RMS för skillnaden mellan A och B och rms_A_A är RMS för skillnaden mellan två körningar med A, avrundade till åtta decimaler. Skillnaden är känslig även för fas. Ett enstaka anslag aktiverar exempelvis inte alla modulationer, villkor, tabeller eller släppförlopp. Slutsatser om hörbarhet kräver lyssning.

Separat åttaspårsprov med GRV och GGR på T1 använde värdena 0, 1, 32 och 255, med och utan innehåll i groove 1. I det nya projektet fungerade groove 0. Värde 1 stoppade T1 respektive hela låten när groove 1 var tom. Med steg om 7 och 5 tick fortsatte samtliga spår. 32 motsvarar 0 och 255 motsvarar 31. Detta följer motorns befintliga beteende.

Ett separat prov av F24 med Compressor på plats två gav −16,05 dBFS vid 0, −4,00 vid 128, +2,02 vid 192 och +7,95 vid 255. Det är en nivåvarning för denna effektkedja före ljudutgången. För LST gav 32 och 64 RMS-skillnader mot 0 på 0,113 respektive 0,113 avrundat till tre decimaler.

### Kvar att bedöma

- Lyssna på nya Saturation på telefon när det passar. Prova snabba drag och åtta spår under faktisk Android-belastning.
- Kommandon utan utslag kräver riktade prov med relevant instrument, rytm, tabell eller modulationsmål. AY Sample, 2xSCWF, BYOWTBL, MIDI, SoundFont, Audio in, Layer och CLAP ingick inte i ljudjämförelsen. GRV, GGR, HOP, SNG, BEG och END utelämnades från jämförelsen av enstaka anslag.

# AMBR 0.2.8 Preview 7c.1

### Bygge och kontroller

- [Källkod d594a294](https://github.com/svensalih/Choochoo-Touch/commit/d594a2946dcd9a19a2e95a5ccf48fc0f4825b291) · [Android](https://github.com/svensalih/Choochoo-Touch/actions/runs/51303979946) · [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51303980262) · [Test-APK i ZIP](https://github.com/svensalih/Choochoo-Touch/actions/runs/51303979946/artifacts/17649802701)
- Android och CI godkändes på GitHub. Samtliga 1 460 lokala testfall godkändes utan överhoppade fall. Minnesproven för Stretch och Beads godkändes. De fem kryssen, räknaren, återställningen och lokal lagring med och utan åtkomst provades i Node med simulerade webbläsarobjekt.
- Verifierade lokal APK för Android 8 eller senare, ARM64, se.svensalih.choochootouch.touch028p7c1, versionskod 64. Kontrollerade ZIP-innehåll, startaktivitet, signatur v2 och v3, 16 KiB-justering och identiskt ljudbibliotek mot slutbygget. Lokal SHA-256 är `c979e09fa5460f15be326a1017915a4d060cf673e7691b8ae741cd854397b982`. GitHub-bygget har separat testnyckel. Välj ett av byggena. Installation, pekrespons och lyssning på telefon återstår. Ingen emulator eller fysisk enhet har testats här.

### Mätningar på dator

Tretton riktade tester godkändes. De omfattar bland annat sista intervallet i tanh-tabellen, signalnivå, övertoner, stereo, reglagesvep, blockgränser, automation, bypass, Undo och projekt med båda kurvorna. Pektesterna, WavTapCheck och AudioExtractCheck godkändes.

500 Hz sinus med topp −40 dBFS, Tone 18 kHz, Level 0 dB och Mix 100 % vid 48 kHz. Mätningen avser RMS för signalen utanför grundtonen i förhållande till grundtonens RMS efter insvängning. Värdena omfattar även eventuellt brus och aliasing.

| Drive | 7c | 7c.1 | Nivåändring 7c.1 mot ingången |
|---|---:|---:|---:|
| 0 dB | 0,003 % | <0,001 % | −0,002 dB |
| ca 6 dB | 0,004 % | 6,69 % | −0,002 dB |
| ca 12 dB | 0,014 % | 25,00 % | −0,003 dB |
| ca 18 dB | 0,053 % | 37,23 % | −0,006 dB |
| 24 dB | 0,207 % | 42,66 % | −0,019 dB |

Vid 24 dB var nivåändringen i 7c +5,94 dB. I 7c.1 var avvikelsen under 0,02 dB vid båda testnivåerna (topp 0,01 och 0,25) och båda samplingsfrekvenserna (44,1 och 48 kHz). Resultaten förutsäger inte upplevd ljudstyrka på allt material.

Samma 72 interna uppspelningar som i 7c jämfördes före och efter vid 44,1 kHz. Med Drive på 24 dB och övriga standardvärden blev RMS mot obehandlat ljud −0,52 dB för bas, −1,02 dB för virvel och −0,13 dB för ackord. Med Level på +12 dB och övriga standardvärden sjönk topparna på virvel och ackord från +1,76 och +3,28 till −1,13 och −0,64 dBFS. Inga mätvärden nådde full skala i det nya provet. Alla 36 Bitcrusher-rader hade oförändrade mätvärden. Mix 0 % gav identiska ljuddata i alla sex jämförelser.

### Telefonprov med egna samplingar

- [ ] **Välj en ny effekt** – Spela ett eget svagt basljud i loop på T1. Börja med låg lyssningsvolym. Välj Mixer → Track FX → T1 → 1 Empty → Saturation. Har du redan Saturation från 7c, tryck Bypass på den och välj 2 Empty om den platsen är ledig.
- [ ] **Dra i Drive** – Sätt Mix till 100 %, Level till 0 dB och Tone till 18 000 Hz. Dra Drive från 0 via 6 och 12 till 24 dB. Börja rent och lyssna efter gradvis mer distorsion utan ett stort volymhopp.
- [ ] **Jämför med originalet** – Växla Bypass och Enable vid 24 dB. Jämför sedan Mix på 0 %, 50 % och 100 %. Hörs effekten även på en svag sampling?
- [ ] **Prova andra ljud** – Spela en virvel och ett ackord. Dra snabbt fram och tillbaka i Drive under uppspelning. Lyssna efter klick, avbrott, försvagade anslag och brus när ljuden klingar ut.
- [ ] **Spara och öppna** – Prova Undo och Redo efter ett drag. Välj Done och spara en kopia med Save As. Öppna kopian och kontrollera att klangen och inställningarna finns kvar.

# AMBR 0.2.8 Preview 7c

### Bygge och kontroller

- [Källkod f00becab](https://github.com/svensalih/Choochoo-Touch/commit/f00becab1a5273653cf11f7e51bad4485cb86e1c) · [Android](https://github.com/svensalih/Choochoo-Touch/actions/runs/51295672243) · [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/51295672241) · [Test-APK i ZIP](https://github.com/svensalih/Choochoo-Touch/actions/runs/51295672243/artifacts/17646851722)
- Android och CI godkändes på GitHub. Lokalt godkändes samtliga 1 457 testfall utan överhoppade fall. Sju riktade Track FX-tester godkändes. scripts/test-touch-input.sh, WavTapCheck, AudioExtractCheck och minnesproven för Stretch och Beads godkändes. Checklistans sex kryss, räknare, återställning och hantering av lokal lagring provades i Node med simulerade webbläsarobjekt.
- Verifierade lokalt ZIP-innehåll, version, aktivitetsnamn, 16 KiB-justering och APK-signatur v2 och v3. Android 8 eller senare, ARM64, se.svensalih.choochootouch.touch028p7c, versionskod 63. Lokal SHA-256 är `9b0b94ebf31ca850f3f626efc52647415cd32792e21f34f9ebed5ae5380bffec`. GitHub-bygget har separat testnyckel. Välj ett av byggena. Installationen, pekresponsen och ljudet på telefon återstår att prova. Ingen emulator eller fysisk enhet har testats här.

### Ljudprov på dator

En intern mätning jämförde 72 uppspelningar i motorn vid 44,1 kHz. Bas, virvel och ackord spelades separat. En parameter i taget ställdes på minsta, mellersta och högsta värdet med övriga på modulens standardvärden. Samtliga redovisade värden var lika före och efter ändringen. Mix 0 gav identisk signal med originalet i alla sex fallen.

| Förändring mot torr RMS-nivå | Bas | Virvel | Ackord |
|---|---:|---:|---:|
| Drive 0 dB | −0,12 dB | −0,87 dB | −0,09 dB |
| Drive 24 dB | −2,93 dB | −1,24 dB | +0,12 dB |
| Level +12 dB | +11,55 dB | +10,37 dB | +11,70 dB |

Drive ger avsiktlig mättnad. Vid Level +12 dB nådde virveln +1,76 dBFS och ackordet +3,28 dBFS i motorns flyttalssignal. Det kan överstyra vid utmatning. Inga andra mätpunkter i denna serie nådde full skala. För Bitcrusher på ackordet steg skillnadssignalens RMS relativt originalet från −41,49 dB vid 1x till −6,60 dB vid 32x. Vid lägsta bitdjup var den −14,98 dB mot −23,73 dB vid högsta. Det är mätningar på dessa ljud, ingen bedömning av hur klangen upplevs.

Riktade tester täcker Mix 0, 128 och 255, bypass, båda ordningarna i kedjan, manuell övertoning vid 44,1 och 48 kHz, delade ljudblock, oförändrad automation, ångring, borttagning och skydd för andra moduler. En klingande sampling fick nytt Mix-värde via projektuppdatering utan omstart. Redigering på två andra spår gav identisk utsignal i kontrollen.

### Telefonprov

- [ ] **01 · Öppna Track FX** Börja på låg lyssningsvolym. Låt ett eget ljud på T1 spela i loop, gärna med ett annat ljud på T2. Välj Mixer → Track FX → T1. Välj en tom plats, till exempel 1 Empty.
- [ ] **02 · Saturation** Tryck på Saturation. Behåll Level på 0 dB. Öka Drive medan ljudet spelar. Dra Tone från mörkt till ljust. Lyssna efter mer färg utan nya anslag. Höga positiva Level-värden kan överstyra.
- [ ] **03 · Rent och bearbetat** Jämför Mix vid 0 %, ungefär 50 % och 100 %. Växla Bypass och Enable. Bypass ska ge samma rena ljud som Mix 0 % efter den korta övertoningen. Låt Saturation vara förbikopplad.
- [ ] **04 · Bitcrusher** Välj 2 Empty → Bitcrusher. Sätt Mix till 100 %, Tone högt och Rate reduction till 1x. Dra Bit depth från 16 till 4 bit. Gå tillbaka till 16 bit och öka sedan Rate reduction till 16x eller 32x. Jämför kornigheten och den metalliska klangen.
- [ ] **05 · Båda samtidigt** Välj plats 1 och tryck Enable. Växla mellan platserna och dra Mix snabbt. Lyssna efter klick, nya anslag eller avbrott. Prova på en virvel och ett ackord. Kontrollera att T2 fortfarande låter som före ändringarna.
- [ ] **06 · Ångra och spara** Dra ett reglage och tryck Undo en gång. Redo ska återställa hela draget. Prova Remove → Confirm remove och sedan Undo. Tryck Done. Spara en kopia med Save As, öppna den och kontrollera spår, ordning, värden och Bypass.

# AMBR 0.2.8 Preview 7b.2

### Verifiering av 7b.2

- [Källkod 4a98b27d](https://github.com/svensalih/Choochoo-Touch/commit/4a98b27d0db6534606d18daead0746568d4d7c7d) · [Android](https://github.com/svensalih/Choochoo-Touch/actions/runs/50951893266) · [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50951893255) · [APK i ZIP](https://github.com/svensalih/Choochoo-Touch/actions/runs/50951893266/artifacts/17502842795)
- Både Android och CI godkändes på GitHub. Lokalt godkändes samtliga 1 453 testfall och 142 835 789 kontroller. Inga testfall hoppades över. Stretch och Beads klarade minnesproven. Projektprovet kontrollerar att både AMBR och Legacy sparas och att äldre filer utan den valfria raden öppnas i Legacy.
- I 240 uppspelningar i motorn med bas, virvel och ackord var den högsta toppen −4,46 dBFS. Alla värden var ändliga. På ackordet med SCF 68 vid 48 kHz var medelnivån (RMS) −22,81 dBFS vid SRS 128 och −22,86 dBFS vid SRS 255. Det gäller detta testljud. Enskilda toner nära brytfrekvensen kan bli starkare.
- Vid 24 växlingstester på ett ackord jämfördes två intilliggande SRS-värden mot orört ljud. Clean och Classic provades vid SCF 68 och 128 med startvärdena 0, 96, 128, 180, 240 och 254. Största ändringen mellan två intilliggande sampel i differenssignalen var 0,000069 av full skala. Detta ersätter inte lyssning på telefon.
- Lokalt testpaket för Android 8 eller senare, ARM64, se.svensalih.choochootouch.touch028p7b2, version 0.2.8-preview7b.2, versionskod 62. Verifierade APK-signatur v2 och v3, 16 KiB-justering, versionssträng, startaktivitet och ZIP. Lokal SHA-256 är `110afab6f27ee7b8b367b821ab37c7bb61a3c315cc1d7defe27e7ea9c12e9560`. GitHub bygger med en annan testnyckel. Använd ett av byggena.
- Checklistans fem kryss, räknare, återställning och hantering av lokal lagring provades i Node med simulerade webbläsarobjekt. Ingen emulator eller fysisk enhet har testats av Codex.

### Ljudmätningar

- Användarens telefonprov med 7b.1 bekräftade att spraket hade försvunnit. Resonansen gav fortfarande för stor nivåförlust. För 7b.2 återstår lyssning på telefon. Ingen testlåt behövs.
- Mätt med separata sinustoner på amplitud 0,1 vid 48 kHz, Classic lågpass, 126 Hz och SRS 241. Nivåerna avser förstärkning mot den ofiltrerade tonen. Samma inställningar som i provet kan fås med SCF 68, som ger cirka 126,2 Hz.

| Lutning | Ton | Legacy | AMBR |
|---|---|---:|---:|
| 12 dB/oktav | 50 Hz | −19,65 dB | +0,19 dB |
| 12 dB/oktav | 126 Hz | 0,00 dB | +12,19 dB |
| 24 dB/oktav | 50 Hz | −39,30 dB | +0,22 dB |
| 24 dB/oktav | 126 Hz | 0,00 dB | +9,64 dB |

- Samtliga 192 interna jämförelser av nivåer och kontrollsummor för äldre samplingar gav identiska resultat med 7b.1 vid 44,1 och 48 kHz. Provet omfattar SCF, SRS och SVL på bas, virvel och ackord.
- Automatiska filterprov omfattar ökande resonans, stark insignal, utklingning, tyst sidokanal, modellbyte, bypass och oförändrad respons vid noll. Vid 44,1 och 48 kHz låg högsta topp i 24 svep på ett ackord vid −7,24 dBFS. 60 enskilda styrändringar gav första mätbara skillnad efter 0,02–31,23 ms i motorn vid 80 BPM. Ingen mätning av telefonens totala fördröjning.
- Pektester, WavTapCheck och AudioExtractCheck godkändes med simulerade ingångar. Se även test_multimode_filter.cpp, test_lazy_mode.cpp, test_fx_popup.cpp, test_project.cpp och touch_sound_check.cpp.

### Telefonprov

- [ ] **01 · Välj samma ljud som i videon** Börja på låg lyssningsvolym. Ladda en egen sampling eller öppna en kopia av låten. I Instr → Filter väljer du Classic, Low pass och 12 dB. Tryck på Cutoff. Raden Response ska visa AMBR för nya instrument och Legacy för äldre. Tryck på raden för att byta till AMBR.
- [ ] **02 · Upprepa provet vid 126 Hz** I Phrase lägger du SCF 68 i FX 1 och SRS i FX 2 på samma not. Starta Play. Dra SRS från 0 via 128 till 241 och tillbaka. Är basen kvar och hör du en tydligare ton nära 126 Hz? Prova med hörlurar på låg nivå.
- [ ] **03 · Jämför med förra klangen** Låt SRS stå på 180. Gå till Instr → Filter → Cutoff och växla Response mellan Legacy och AMBR på samma instrument. Jämför både klangen och hur mycket av basen som finns kvar. Avsluta med AMBR.
- [ ] **04 · Lyssna efter klick och för starka toppar** På samma not väljer du SCF 128 (641 Hz). Behåll SRS 180. Svep SCF långsamt och snabbt. Prova SRS även med små rörelser. Kontrollera att ljudet följer utan knaster eller nya anslag. Testa också en virvel eller ett ackord.
- [ ] **05 · Kontrollera Preview och sparande** Stoppa låten. Prova Resonance i Instr med Preview. Växla Response, ångra och kontrollera att rätt läge återkommer. Spara med Save As, öppna kopian och kontrollera Response, SCF och SRS.

# AMBR 0.2.8 Preview 7b.1

### Underlag för 7b.1

Användaren bekräftade att reglagen fungerade i 7b men rapporterade sprak vid drag och oklar skillnad mellan resonans och brytfrekvens. Uppföljande telefonprov av 7b.1 redovisas under 7b.2.

I ett separat värdprov på ett ackord vid 48 kHz växlade ett kommando ett enda steg upp och tillbaka vid varje tick under 1,5 s. Jämförelsen gäller RMS för skillnaden mot en oförändrad ton relativt tonens RMS. Skillnaden inkluderar avsiktlig ljudförändring och är inget mått på enbart brus.

| Reglage | 7b | 7b.1 |
| --- | ---: | ---: |
| SVL 180–181 | −19,33 dB | −48,35 dB |
| SCF 192–193 | −19,29 dB | −50,36 dB |
| SRS 96–97, SCF 128, Clean | −18,75 dB | −44,64 dB |
| SRS 96–97, SCF 128, Classic | −19,00 dB | −46,27 dB |

Alla 168 fasta renderingar av ackord, bas och virvel vid 44,1 och 48 kHz gav samma ljudkontrollsummor som 7b. Inget av 192 prov nådde full skala. Vid en direkt växling av SRS från 0 till 255 vid 48 kHz ökade största skillnaden mellan intilliggande sampel under 70 ms från 0,00067 till 0,00366 vid öppen brytfrekvens och från 0,00082 till 0,00246 vid SCF 144. En fortlöpande vågform kan ha större lutning än ett kvarhållet värde. Hörbarheten måste bedömas separat.

### Verifierat för 7b.1

- [Källkod 44e2f645](https://github.com/svensalih/Choochoo-Touch/commit/44e2f64566fe05abd568f05fb9a98a571d398849), [Android-bygge](https://github.com/svensalih/Choochoo-Touch/actions/runs/50947074563) och [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50947074572). Båda körningarna godkändes. [Test-APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50947074563/artifacts/17500037877).
- Hela den lokala testsviten godkändes med 1 450 testfall och 140 587 266 kontroller. Inga fall hoppades över. Stretch och Beads klarade minnesproven. scripts/test-touch-input.sh, WavTapCheck och AudioExtractCheck godkändes med simulerade Androidingångar.
- De nya testerna kontrollerar att övergången följer den rörliga vågformen, att oförändrad nivå ger identisk signal och att rätt mål nås även när ett ljudblock delas i två. Filtermodell Off och modellerna 1–6 ingår. Ett separat regressionstest skickar små manuella ändringar av SCF, SRS och SVL under uppspelning.
- I 24 fristående svep på ett ackord vid 44,1 och 48 kHz med Clean eller Classic, 60 eller 120 kommandon per sekund, var högsta topp −7,92 dBFS. Alla värden var ändliga. I 60 enskilda mätningar började den mätbara ändringen vid nästa tick, 0,02–31,23 ms efter köläggning. Androids ljudbuffertar och touchlatens ingår inte.
- Med Classic lågpass, 12 dB per oktav, oförändrad brytfrekvens 641 Hz och 48 kHz samplingsfrekvens gav separata sinustoner på 100 och 641 Hz följande nivåförändringar mot ingångssignalen. Vid SRS 0 uppmättes −0,21 och −6,02 dB. Vid SRS 180 uppmättes −11,59 och 0,00 dB. Det förklarar hur högre resonans kan göra basen svagare fastän filtergränsen är kvar.
- Den lokala APK-filen har paketnamn se.svensalih.choochootouch.touch028p7b1, version 0.2.8-preview7b.1 och versionskod 61. Android 8 eller senare, ARM64. Signatur v2 och v3, justering för 16 KiB, versionssträngar och ZIP-innehåll kontrollerades. Lokal SHA-256 är `06cd2855019dd097cae0fa2dc398a3debf514658b6ebcbdf261d0ca8f790b538`. GitHub-bygget har separat testnyckel. Välj ett av byggena.
- Checklistans sju kryss, räknare, återställning och funktion med och utan lokal lagring kontrollerades i Node med simulerade webbläsarobjekt. Ingen testlåt ingår. Installation, lyssning och faktisk pekrespons har inte verifierats på telefon eller emulator.

### Telefonprov 7b.1

- [ ] **01 · Förbered ett eget ljud** Öppna en kopia av ett eget projekt eller ladda ett långt ackord med tydlig diskant. Börja med låg lyssningsvolym. Välj Classic och Low pass under Instr → Filter. Lägg en lång ton i Phrase och låt den spela i loop.
- [ ] **02 · Flytta gränsen med SCF** Visa FX 1 via FX + och välj SCF på tonens steg. Skriv 128 och kontrollera att Cutoff visar 641 Hz. Dra långsamt och snabbt. Ljudet ska bli mörkare eller ljusare utan hack. Avsluta på 128.
- [ ] **03 · Betona frekvensen med SRS** Välj SRS i FX 2 på samma steg. Jämför 0, 100 och 180. Emphasis ska ändras och Near 641 Hz stå kvar. Lyssna efter en mer framträdande ton. Hög resonans kan samtidigt sänka ljudnivån.
- [ ] **04 · Lyssna efter sprak** Behåll SRS på 150. Dubbeltryck på SCF och svep fram och tillbaka medan tonen klingar. Gör sedan små rörelser med SRS. Lyssna efter knaster, klick eller nya anslag. Jämför gärna med 7b.
- [ ] **05 · Ändra nivån med SVL** Välj SVL i FX 3. Dra ett par steg åt gången och gör sedan större svep. Ljudnivån ska ändras jämnt. Övriga spår ska vara oförändrade.
- [ ] **06 · Prova Instr och Preview** Stoppa låten. Öppna samma instrument i Instr, slå på filtret och tryck Preview. Välj Resonance och dra medan ljudet klingar. Kontrollera att frekvensen är kvar. Jämför sedan med Cutoff.
- [ ] **07 · Ångra och öppna igen** Prova Clear FX på SVL och ångra via Menu i Phrase. Kontrollera att SCF och SRS finns kvar. Spara med Save As, öppna kopian igen och kontrollera värden och ljud.

# AMBR 0.2.8 Preview 7b

Preview 7a godkändes på telefon av användaren. Resultatet gäller det samlade telefonprovet. Enskilda mätvärden och telefonmodell rapporterades inte.

### Mätning av 7b

Ett fristående värdprov jämförde 7a och 7b vid 44,1 och 48 kHz med samma ackord, syntetisk bas och virvel. SCF, SVL och SRS med två brytfrekvenser provades vid 0, 64, 128, 160, 192, 224 och 255. Samtliga 168 fasta renderingar gav samma kontrollsummor för ljudet. Inga ogiltiga värden eller toppar vid full skala uppmättes i de 192 proven för 7b.

Vid växling från 0 till 255 efter 0,5 s på det klingande ackordet vid 48 kHz sjönk största skillnad mellan två intilliggande sampel i samma kanal under 70 ms från 0,03799 till 0,00458 för SCF, från 0,05255 till 0,00082 för SRS med SCF 144 och från 0,07480 till 0,00603 för SVL. Korta ljud var redan slut vid växlingen. Mätningen säger inget säkert om hörbara klick på telefon.

Testlåten AMBR-7b-test.cct innehåller ackord och virvel i projektfilen. Skapande, återöppning, två varv, isolering av båda spåren och liveändring av de tre kommandona kontrollerades vid 48 kHz. Högsta topp i grundmixen var −8,65 dBFS.

### Verifierat för 7b

- [Källkod bf434183](https://github.com/svensalih/Choochoo-Touch/commit/bf4341832148a98391d895650cfce9cb0f7267fc), [Android-bygge](https://github.com/svensalih/Choochoo-Touch/actions/runs/50908746892) och [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50908746867). Båda körningarna godkändes. [Test-APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50908746892/artifacts/17484319472).
- Hela den lokala sviten klarade 1 448 testfall med 140 558 502 kontroller. Inga fall hoppades över. Stretch och Beads klarade minnestesterna. Även scripts/test-touch-input.sh, WavTapCheck och AudioExtractCheck godkändes. Ingångarna simulerades.
- Den lokala APK-filen för Android 8 eller senare, ARM64, har paketnamnet se.svensalih.choochootouch.touch028p7b och versionskod 60. Signatur v2 och v3, justering för 16 KiB, version och ZIP-innehåll kontrollerades. Lokal SHA-256 är `aecbb9f917c9eafe704841a8c555cf21d9616880212c2fd3874ee926ca5a5c4f`. GitHub-bygget har en annan testnyckel. Välj ett av byggena.
- Testlåten klarade 91 kontroller. AMBR-7b-test.zip innehåller projektet och en checklista med sju prov. ZIP-innehåll, räknare, återställning och lokal lagring samt drift utan lagring kontrollerades. Checklistans JavaScript kördes med simulerade webbläsarobjekt.
- Varken installation, pekrespons eller lyssning har verifierats på Androidtelefon eller emulator.

### Reglagens svarstid

Ett fristående prov skickade 60 eller 120 ändringar per sekund till ljudmotorn. Inget av 24 svep på ackordet med SCF, SRS eller SVL gav ogiltiga värden eller nådde full skala. Högsta topp var −7,92 dBFS. Det första antagandet att ljudet skulle ändras inom nästa block om 128 ramar stämde inte i något av svepen.

Motorn läser kön i advancePlaybackFrame vid nästa tick. Detta kontrollerades separat vid fem tidpunkter per reglage med Clean och Classic vid 44,1 och 48 kHz. Alla 60 ändringar gav första mätbara skillnaden på nästa tick, 0,02–31,23 ms efter att kommandot köats. Testprojektet AMBR-4-bars.cct kördes i 80 BPM med 32 tick per sekund. Den korta övergången börjar då. Resultatet omfattar varken pekskärm eller Androids ljudbuffertar. Bedöm därför även snabba drag på telefon.

### Lyssningsprov med jämn nivå

AMBR-7b-SRS.wav innehåller ackord från 0 s, bas från 10 s och virvel från 17 s. Varje ljud hörs i ordningen SRS 0, 136 och 224 med Classic lågpass och SCF 128. Varje variant har i efterhand justerats till −22 LUFS enligt FFmpeg ebur128 för att jämföra klang. Högsta sanna topp är −5,1 dBTP. I appen är den ursprungliga nivåskillnaden kvar. Med aktiv SCF och SRS blev ljudet identiskt med instrumentets filterknapp på och av. Med filtermodell Off blev signalen identisk med den ofiltrerade referensen.

### Telefonprov 7b

- [ ] **7b.01 · Öppna låten** Spara det du arbetar med. Lägg AMBR-7b-test.cct i projects i 7b:s arbetsmapp. Öppna med Open och spela från Song rad 01 på låg volym. Lyssna efter T1 Keys och T2 Snare.
- [ ] **7b.02 · SCF · Filter cutoff** Gå till Phrase, T1, Ph 10, steg 01. Visa FX 1 via FX +. Dubbeltryck på SCF och dra från mörkt till ljust medan ackordet klingar. Skriv 128. Kontrollera 641 Hz och att virveln förblir oförändrad.
- [ ] **7b.03 · SRS · Resonance** Visa FX 2 via FX + och dubbeltryck på SRS på samma steg. Jämför 0, 96, 136 och 176. Dra långsamt och snabbt. Hörs klangändringen direkt utan klick eller omstart? Höga värden kan sänka ljudnivån.
- [ ] **7b.04 · SVL · Sample level** Visa FX 3 och dubbeltryck på SVL. Skriv 128. Kontrollera Level 64 / 127. Dra från tyst till hörbart och tillbaka medan tonen klingar. Ingen extra not ska starta.
- [ ] **7b.05 · Clear FX och Undo** Med hörbart ackord, prova SVL 32 och Clear FX. Instrumentnivån ska återkomma. Gå tillbaka till Phrase och ångra via Menu. Kontrollera att SVL 32 återkommer och att SCF och SRS finns kvar.
- [ ] **7b.06 · Kort ljud i Preview** Stoppa. Öppna T2, Ph 20, steg 05. Dubbeltryck på SCF i FX 1. Dra tills virveln har klingat ut och släpp. Ett nytt slag ska då höras. Jämför med Preview.
- [ ] **7b.07 · Spara och jämför** Spara via Save As och öppna igen. Kontrollera alla tre effekterna. Spela också en kopia av en äldre låt utan att ändra den och jämför med 7a.

# AMBR 0.2.8 Preview 7a

Riktade motortester och pekvyns tester omfattar DSN och RSN, rätt ljudande steg, provlyssning, båda nivåkurvorna, grannkolumner, byte, rensning och återställning. En separat mätning på 6p-projektet AMBR-4-bars.cct visar förändrad signal redan under första varvet vid 44,1 och 48 kHz efter ändring 0 → 255 vid 0,5 s. 156 mätningar med fasta inställningar och 13 mätningar av provlyssning och algoritmer gav samma mätvärden som i 6p.

### Verifierat för 7a

- [Källkod b72d84c5](https://github.com/svensalih/Choochoo-Touch/commit/b72d84c53d64faef63049f1c2fbb0e5eceeb424d), [Android-bygge](https://github.com/svensalih/Choochoo-Touch/actions/runs/50845265627) och [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50845265699). Båda körningarna godkändes. [Test-APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50845265627/artifacts/17457836560).
- Hela den lokala testsviten godkändes med 1 445 testfall och 140 553 476 kontroller. Inga fall hoppades över. Stretch och Beads klarade minnestesterna. Även scripts/test-touch-input.sh, WavTapCheck och AudioExtractCheck godkändes.
- Lokal APK för ARM64, Android 8 eller senare. Paket se.svensalih.choochootouch.touch028p7a, versionskod 59. Kontrollerad med apksigner, zipalign och aapt. SHA-256 för den lokala APK-filen är 70047d06f904b7ab0e9cb167ea3ebbd4f16595fa6e29b30498dc72829c1cbc86. GitHub-bygget har en annan testnyckel. Välj ett av byggena.
- Två extra prov utanför testsviten klarade 90 kontroller. Testlåten AMBR-7a-test.cct sparades, öppnades och spelades i motorn. Båda spåren samt sändningar under pågående uppspelning kontrollerades. Vid 48 kHz följde ekots båda kanaler en 240 bildrutor lång nivåändring över flera ljudblock i båda riktningarna. Största uppmätta avvikelse var under 0,0000001 i flyttalssignalen.
- AMBR-7a-test.zip innehåller checklistan och projektet med två inbyggda ljud. ZIP-innehåll, räknare, återställning och lokal lagring kontrollerades separat. Checklistans JavaScript testades med simulerade webbläsarobjekt.
- Varken Androidtelefon eller emulator har testats. Faktisk pekrespons och hörbara störningar behöver utvärderas på telefon.

## Telefonprov

- [ ] **7a.01** Öppna AMBR-7a-test.cct. Spela från Song, rad 01. Lyssna efter ackordet på T1 och virveln på T2. Börja med låg volym.
- [ ] **7a.02** Gå till T1, Phrase 10. Visa FX 1 med FX +. Dubbeltryck på DSN på steg 01. Dra mellan 0 % och 100 % medan ackordet klingar. Lyssna efter ekot före nästa varv.
- [ ] **7a.03** Sätt DSN till 0. Visa FX 2 med FX +. Dubbeltryck på RSN på steg 01 och dra. Lyssna efter efterklang, inga extratoner och inga klick. Virveln ska vara oförändrad.
- [ ] **7a.04** Stoppa, gå till T2, Phrase 20. Dubbeltryck på DSN på steg 05. Dra tills slaget klingat ut och släpp. Ett nytt slag ska höras. Prova Preview igen.
- [ ] **7a.05** Skriv 224. Kontrollera Value 224 och Send 58 % i testlåten. Jämför med 0. Prova Clear FX och ångra ändringen.
- [ ] **7a.06** Välj en tom FX-cell på notraden. Öppna Track FX och tryck på förkortningen för hjälp. Välj effekt. Kontrollera att ny sändning startar ungefär mitt på reglaget. DEL i Sequencer FX senarelägger noten.
- [ ] **7a.07** Spara med Save As, öppna igen och jämför. Öppna också en kopia av en äldre låt utan att ändra dess effekter och jämför med 6p.

# AMBR 0.2.8 Preview 6p

[Källkod 74a8566e](https://github.com/svensalih/Choochoo-Touch/commit/74a8566e97fbac68e00770f427ad66a0ebb507f0)
 · [APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50757448150/artifacts/17419690954)

- [Android-bygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/50757448150) och [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50757448190) godkändes inklusive sluttesterna.
- Hela lokala testsviten godkändes med 1 442 testfall och 140 551 284 kontroller. Inga fall hoppades över. Stretch och Beads klarade minnestesterna.
- Den lokala APK-filen har versionskod 58, paket se.svensalih.choochootouch.touch028p6p och kräver Android 8 eller senare med ARM64. Verifierade v2/v3-signering, 16 KiB zipalign, ZIP-innehåll, startnamn och att biblioteket stämde byte för byte med bygget. Det lokala bygget och GitHub använder olika tillfälliga nycklar. Välj ett av dem och behåll 6o.
- Ett separat C++-prov med UBSan kontrollerade hörnen på synliga tryckytor för 63 360 kombinationer av höjd, bredd, pixeltäthet, vy, verktyg och FX-kolumner. Alla 14 577 280 träfftester godkändes. Det här är geometritester, inte mätningar på telefon.
- scripts/test-touch-input.sh gick igenom efter att Chain-testet bytt från egen Dock-definition till den riktiga layouten. Testerna omfattar fem skärmhöjder vid tre pixeltätheter, synliga cellers båda hörn, inmatning, instrument och ljudkällor med simulerade enheter.
- Fem riktade testfall med 134 godkända kontroller täcker tipsens livslängd, delning, rullning och markering genom samtliga 16 steg på en 320 × 640-yta.
- Ett separat värddatorprov med Androids nummerfördelning och riktig ljudmotor klarade 109 kontroller. Provade delning före och efter Make unique, historik, sparning och återöppning. Repeat och Duplicate under uppspelning matchade referensens ljud exakt i tre renderingar på 396 900 stereoramar vid 44,1 kHz.
- AMBR-6p-test.zip innehåller en låt med tre inbyggda WAV-filer och en checklista med sju steg. Kontroll av ZIP-innehåll, räknare, återställning och lokal lagring i simulerad webbläsarmiljö godkänd.
- Telefon och emulator är inte provade för denna version.

## Telefonprov

- [ ] **6p.01** Öppna AMBR-6p-test.cct. Håll på radnummer 01 i Song och välj Duplicate. Kontrollera Chain 11 på T1 rad 02.
- [ ] **6p.02** Tryck på 11 följt av Edit 11. Kontrollera T1 Ch11 och 10* i Chain. Öppna Phrase med stoppad uppspelning. Kontrollera Ph 10* och att tipset försvinner efter fem sekunder.
- [ ] **6p.03** Håll på 10* i Chain och välj Make unique. Kontrollera Ph 11. Lägg ett slag på ett tomt steg och jämför de två första takterna från Song.
- [ ] **6p.04** Prova långtryck på en not med FX. Kontrollera att FX behålls. Jämför Delete step, Remove och Delete row i respektive meny. Ångra eventuella ändringar.
- [ ] **6p.05** Håll på en instrumentcell. Kontrollera Load sound, provlyssning, Input, Done och dubbeltryck för tilldelning.
- [ ] **6p.06** Rulla till steg 16 och prova volymen. Rulla upp. Dra över radnumren till nederkanten och markera alla steg. Kontrollera Cancel och alla åtta spår.
- [ ] **6p.07** Spara under nytt namn med Save As, öppna via Recent och lyssna på variationen. Kontrollera även äldre projekt på en kopia.

# AMBR 0.2.8 Preview 6o

[Källkod 65868d4b](https://github.com/svensalih/Choochoo-Touch/commit/65868d4bedd0edbcd7214952476c2f92a80a7903) · [APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50727815591/artifacts/17406254221)

- [Android-bygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/50727815591) och [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50727815654) godkändes inklusive sluttesterna.
- Lokalt godkändes samtliga 1 440 testfall med 140 551 257 kontroller. Minnestesterna för Beads och Stretch gick igenom.
- Lokal APK för ARM64, Android 8 eller senare, versionskod 57. Kontrollerade signering v2/v3, zipalign 16 KiB, ZIP, APK och att den paketerade bibliotekskoden matchade bygget och innehöll de nya menyvalen. Installera antingen GitHub-bygget eller det lokala bygget bredvid 6n.2. Byggena använder olika testnycklar.
- Separat prov på värddatorn med simulerad skärm, Androids nummerfördelning och riktig ljudmotor. Alla 107 kontroller godkändes, inklusive radmeny, infogning, radering, Make unique, historik och återöppning. Tre renderingar om vardera 396 900 stereoramar vid 44,1 kHz gav identiskt ljud. Referensen hade en färdig kopia. I de andra två lades Repeat respektive Duplicate till under uppspelning av första takten.
- AMBR-6o-test.zip innehåller en interaktiv lista och en låt med inbyggda ljud. Listans räknare, återställning och lokala lagring provades i simulerad webbläsarmiljö. Öppna AMBR-6o-test.cct för telefonprovet. På rad 01 har T1, T2, T3 och T8 nummer 10, 20, 30 och 80. Rad 02 har 12, 22, 32 och 82.
- scripts/test-touch-input.sh gick igenom med Androids numrering i båda lägena. Testade åtta spår, långtrycksgräns, avbrutet långtryck vid rörelse och menyns tryckytor vid tre bredder.
- 14 riktade testfall med 826 godkända kontroller omfattade radoperationer, historik, markeringar, delade referenser, spårnamn och Make unique. Sju lediga platser för åtta spår avbröt hela kopieringen. Även enbart en markering på sista raden blockerade förskjutning.
- Ingen emulator eller fysisk telefon har använts för denna version.

## Telefonprov

- [ ] **6o.01** Håll på radnummer 01 i Song. Kontrollera att hela raden markeras. Välj Done. Prova att rulla från radnumret och håll därefter på en Chain-cell för att kontrollera den gamla menyn.
- [ ] **6o.02** Välj Repeat på rad 01. Samma nummer ska ligga på 02. Gamla 02 ska flyttas till 03. Svep till T5–T8 och kontrollera även T8. Ångra.
- [ ] **6o.03** Välj Duplicate på rad 01. Nya kedjor ska få nya nummer. Kontrollera att Phrase-numren är samma. Prova Undo och Redo.
- [ ] **6o.04** Prova Make unique på en delad Phrase i kopian. Kontrollera originalet och ångra.
- [ ] **6o.05** Kopiera rad 01. Klistra in på en upptagen rad. Kontrollera att den gamla raden flyttas ned. Ångra och prova på tom rad.
- [ ] **6o.06** Välj Insert på rad 02 och sedan Delete på den tomma raden. Testa två Undo och två Redo.
- [ ] **6o.07** Spara med Save As, öppna igen och kontrollera nummer och ljud på båda spårgrupperna. Prova Repeat under uppspelning.

# AMBR 0.2.8 Preview 6n.2

[Källkod 10f84509](https://github.com/svensalih/Choochoo-Touch/commit/10f845098a81cd798ecaeac8e53993fe9dfbde3b) · [APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50723447888/artifacts/17405517954)

- [Android-bygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/50723447888) och [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50723447824) godkända inklusive de avslutande testerna.
- Alla 1 437 lokala testfall godkända. Totalt 140 550 858 kontroller utan överhoppade fall. Minnestesterna för Beads och Stretch gick igenom.
- Lokal APK för ARM64 från Android 8, version 0.2.8-preview6n.2, kod 56. Kontrollerade signering v2/v3, zipalign 16 KiB, ZIP, APK, namn i DEX och att ljudbiblioteket var identiskt med det nya bygget. GitHub och lokalt bygge har olika testnycklar. Välj ett av dem och behåll 6n.1.
- Separat prov på värddatorn med Androids numrering, verklig historik och ljudmotor. 61 godkända kontroller. Öppnade 6n.1-testlåten, skapade ny Chain 10 intill 16 och 17, ångrade och byggde testlåten med 10, 20 och 30. Sparade och öppnade igen. Verifierade frasnumren 21, 22 och 23 på T2 samt ljud från varje spår vid rendering i 44,1 kHz.
- Kompatibilitetsprov med läsare och skrivare från 6n.1 i den nya testmiljön. 157 godkända kontroller. Spårnamn tappades vid omsparning med gammal kod. Noter och referenser var kvar och alla tre inbyggda WAV-filer förblev byte för byte identiska.
- Separat AMBR-6n2-test.zip innehåller båda testlåtarna och en interaktiv lista. Kontrollerade innehåll och provade räknare, återställning och lokal lagring i en simulerad webbläsarmiljö.
- scripts/test-touch-input.sh gick igenom. Androids allokering testades med riktiga projektfunktioner och simulerad historik i klassiskt och förenklat läge. Alla åtta spår, ny cell, Duplicate av Phrase, Make unique, upptagna och dolda nummer, full serie och slut på platser ingick.
- Simulerade tryck på spårrubriker, avbrutet långtryck vid dragning och gränsen 450 ms testades. Tretton riktade testfall med 485 kontroller godkändes inklusive spårnamn, delning, Undo, Redo och återöppning.
- Ingen emulator eller fysisk telefon har använts för denna version.

## Telefonprov

- [ ] **6n.2.01** Öppna AMBR-6n2-test.cct, kontrollera 10, 20 och 30 i Song. Svep åt vänster och välj New chain i T8 på rad 01. Kontrollera att både Chain och Phrase får 80. Svep tillbaka.
- [ ] **6n.2.02** Håll på T2 Snare i rubrikraden i Song. Skriv Rim. Kontrollera namnet i Phrase tillsammans med Ch 20 och Ph 20. Svep mellan spårgrupperna i Song utan att öppna namndialogen.
- [ ] **6n.2.03** I Chain 20, håll på Phrase 20 och välj Duplicate. Kopian på nästa rad ska få 21. Lägg till New phrase på rad 03 och kontrollera 22.
- [ ] **6n.2.04** Håll på 20 i Song på T2 och välj Duplicate. Chain 21 ska använda samma Phrases som Chain 20. Gör den första frasen i kopian unik. Den ska få 23 och originalet ska behålla 20.
- [ ] **6n.2.05** Välj en befintlig Chain från T2 genom dubbeltryck i listan på ett annat spår. Kontrollera att numret behålls och att Undo och Redo fungerar.
- [ ] **6n.2.06** Spara under nytt namn och öppna igen. Kontrollera Rim. Töm spårnamnet, bekräfta och testa Undo.
- [ ] **6n.2.07** Öppna AMBR-6n1-test.cct. Kontrollera 16 och 17 på T1 och 32 på T2. Välj New chain på T1 rad 03. Kontrollera att den får 10 och att de gamla numren är kvar.

# AMBR 0.2.8 Preview 6n.1

[Källkod f444befe](https://github.com/svensalih/Choochoo-Touch/commit/f444befe87348728200dd7b2e9c07bff936ca7d8) · [APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50719193364/artifacts/17403956935)

- [Android-bygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/50719193364) och [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50719193347) godkända inklusive de avslutande testerna.
- Lokalt godkända 1 436 testfall med 140 550 832 kontroller och inga överhoppade fall. Minnestesterna för Stretch och Beads samt Java-tester för WAV-val och ljudimport gick igenom.
- Android 8 eller senare, ARM64, versionskod 55. Den lokala APK-filen klarade v2/v3-signaturkontroll och zipalign med 16 KiB. APK och ZIP integritetskontrollerades. Ljudbiblioteket stämde byte för byte med bygget och hade de nya menytexterna. Lokal och automatisk APK har varsin tillfällig testnyckel. Installera en av dem bredvid 6n.
- Separat AMBR-6n1-test.zip med interaktiv krysslista och testprojekt. Krysslistans räknare, återställning och sparning med och utan lokal lagring provades i simulerad webbläsarmiljö.
- Testade de åtta stegens projektändringar i ordning med väljarens kod på värddatorn, simulerad skärm, Song-tilldelning och dialog. Alla 79 kontroller gick igenom, inklusive ångra och öppna en sparad kopia. Ett separat prov med projektläsaren och skrivaren från 6n i den nya testmiljön gav 326 godkända kontroller. Alla tre WAV-filer var identiska efter omsparning. De nya namnen försvann vid omsparning med den äldre koden.
- Tio riktade testfall med 401 godkända kontroller. Testerna täcker bland annat pekflödet från rutnät till lista, dubbeltryck, långtryck, historik, namn, ogiltiga mål, klassiskt och förenklat läge samt redigering utan oavsiktlig placering. scripts/test-touch-input.sh gick igenom.
- Separat prov av ljudmotorn på värddatorn med 43 943 godkända kontroller. Öppnade 6n-projektet, sparade en ny testlåt med tre inbyggda WAV-filer och öppnade den igen. Provspelade Chains 16, 17 och 32 samt Phrases 99 och 16 vid 80 BPM och 44,1 kHz. Kontrollerade ljud på förväntade steg, avslut efter 2, 1, 2, 1 respektive 1 takt och oförändrade referenser efter ljudanropen.
- Ingen emulator eller fysisk telefon har använts för 6n.1. Testa på en kopia. Kontrollera även att låtens uppspelning går att starta om med Play efter provlyssning.

## Telefonprov med AMBR-6n1-test.cct

- [ ] **6n.1.01** Tryck i tomma T1 på rad 03 i Song. Main och Fill från T1 ska föregå Offbeats från T2. Tryck kort på varje namn, lyssna efter baskagge, virvel respektive hi-hat. Cancel ska lämna cellen tom.
- [ ] **6n.1.02** Öppna samma lista och dubbeltryck på Main. Kontrollera att 16 hamnar på rad 03. Testa Menu → Undo och Redo.
- [ ] **6n.1.03** Tryck på 16 på rad 03 och håll på Fill i listan. Chain 17 ska öppnas vid sin befintliga plats. Rad 03 i Song ska behålla 16.
- [ ] **6n.1.04** I Chain 17, tryck i den tomma Phrase-cellen på rad 02. Lyssna på Break, som har ett slag först på steg 13. Dubbeltryck på Four kicks och testa Undo och Redo.
- [ ] **6n.1.05** Tryck på 17 i Song och välj Name 17. Skriv Bridge. Stäng listan, spara under nytt namn med Save As, öppna igen och kontrollera namn och placeringar.
- [ ] **6n.1.06** I tomma T1 på rad 04 i Song, testa Number med 32. Ta bort länken med Clear 32 och kontrollera att T2 är kvar. Testa New chain i samma cell och ångra.
- [ ] **6n.1.07** Öppna Chain 17 via Edit 17. I listan på tomma rad 03, håll på Break. Tryck Cancel och kontrollera att raden är tom. Upprepa och välj Place 99 here & edit. Ångra placeringen.
- [ ] **6n.1.08** Öppna Chain 16 från Song-rad 03. Kontrollera shared i Phrase-listan och stäng med Cancel. Håll på 16* i själva rutnätet och välj Make unique. Kontrollera att bara rad 03 i Song fått en egen kedja. Ångra.

# AMBR 0.2.8 Preview 6n

[Källkod fa01f146](https://github.com/svensalih/Choochoo-Touch/commit/fa01f146f3098cbb0f29c620f460da9d0cd291a6) · [APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50704166038/artifacts/17397148581)

- [GitHub Actions för Android](https://github.com/svensalih/Choochoo-Touch/actions/runs/50704166038) och [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50704166194) godkända inklusive de avslutande testerna.
- Lokalt godkända 1 430 testfall med 140 550 615 kontroller och inga överhoppade fall. Minnestesterna för Stretch och Beads gick igenom. Java-tester för WAV-val och ljudimport godkända.
- Android 8 eller senare, ARM64, versionskod 54. Den lokala APK-filen klarade v2/v3-signaturkontroll och zipalign med 16 KiB. APK och ZIP integritetskontrollerades. Det medföljande biblioteket stämde byte för byte med bygget och innehöll det nya menyvalet. Lokal och automatisk APK har varsin tillfällig testnyckel. Installera en av dem bredvid 6m.
- Extra lokala prov i värdprocess med simulerad skärm. 333 kontroller av utdrag ur Androids Chain-kod och åtgärdsmenyn på samtliga 16 rader, inklusive rullning, ändrat mål, markering, Undo och Redo. 72 kontroller av notinmatning med Androids Phrase-kod i både klassisk och förenklad redigerare. Ångrade och återställde not och kopia i tur och ordning, sparade och öppnade filen på nytt. Detta provar inte Androids fysiska pekhändelser.
- Separat AMBR-6n-test.zip med interaktiv krysslista och AMBR-6n-test.cct med tre inbyggda syntetiska samplingar. Krysslistans räknare, återställning och lokala lagring provades i en simulerad webbläsarmiljö.
- Testlåten öppnades i ljudmotorn. Tre renderingar om vardera 529 200 stereoramar vid 44,1 kHz, 80 BPM, fyra takter, Loop av. Referensen och varianten med Make unique under uppspelning var identiska i alla fyra takter. En tillagd not på steg 03 under uppspelning gav skillnad endast i första takten. 144 kontroller godkända.

Fyra riktade tester godkända med 184 kontroller, inklusive Classic, förenklade Patterns, dolda rader, transponering, FX, EQ, timing, delade och egna kedjor, platsbrist, Undo, Redo och återöppning av .cct med identiska kopior. Det första sparprovet använde ett ogiltigt råvärde för Q. Efter korrigering av testdata till 48 inom tillåtna 24–96 gick provet igenom. NDK-syntaxkontroll och scripts/test-touch-input.sh godkända, inklusive träffytor för Make unique och Redo. Inga prov på telefon eller emulator utförda.

### På telefon

- [ ] 6n.01 Öppna AMBR-6n-test.cct. T1 i Song har samma Chain på rad 01 och 02. Gå till Chain från 01. Kontrollera stjärnan efter båda Phrase-numren.
- [ ] 6n.02 Håll på första Phrase-numret och välj Make unique. Kontrollera att rad 01 får ett eget nummer utan stjärna. Rad 02 ska vara kvar med stjärna.
- [ ] 6n.03 Välj Menu → Undo och därefter Menu → Redo. Jämför både Chain och Song. Ett tryck i taget ska återställa hela ändringen.
- [ ] 6n.04 Stäng av Loop via Menu. Välj den nya frasen och lägg till en not på steg 03 under Play. Lyssna genom alla fyra takter. Bara första takten ska ha ett extra slag.
- [ ] 6n.05 Kontrollera att den andra Song-raden har ursprunglig Chain och två oförändrade Phrases. Jämför efter Save As och återöppning.
- [ ] 6n.06 Prova Make unique på den andra takten i första Chain. Denna gång ska Chain-numret ligga kvar. Kontrollera Copy, Paste och Duplicate i en testkopia.

# AMBR 0.2.8 Preview 6m

[Källkod c034a5a5](https://github.com/svensalih/Choochoo-Touch/commit/c034a5a5368ad0e19e2ac159bd75fac3d9dae8ad) · [APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50684090373/artifacts/17389317423)

- [GitHub Actions för Android](https://github.com/svensalih/Choochoo-Touch/actions/runs/50684090373) och [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50684090448) godkända inklusive de avslutande testerna.
- Lokalt godkända 1 426 testfall, 140 550 431 kontroller och inga överhoppade fall. Minnestesterna för Stretch och Beads gick igenom.
- Android 8 eller senare, ARM64, versionskod 53. Den lokala APK-filen klarade v2/v3-signaturkontroll och zipalign med 16 KiB. APK och ZIP integritetskontrollerades. Lokal och automatisk testversion har olika certifikat.
- Extra lokalt prov med Android-koden för Phrase i en värdprocess med simulerad skärm. Första redigeringen provades med not, instrument, FX, Autofill och volym. Varje fall ångrades och återställdes. Vid 80 BPM och 44,1 kHz anslöt nya T2 på samma steg som T1 i den femte bufferten om 128 ramar efter uppdatering. Första försöket krävde anslutning redan i första bufferten. Ljudmotorn applicerar ändringen vid en tickgräns. I det justerade provet användes högst en tick avrundad till hela buffertar. Därefter 100 spårbyten under uppspelning med kontroller av steg, rullposition, kolumn och instrument. Totalt 612 kontroller godkända. Detta mäter inte fysisk latens.
- Testlåten AMBR-6m-test.cct skapades med tre syntetiska samplingar. Filen öppnades med projektläsaren och renderades i ljudmotorn. Fyra ljudande slag på T1 och sju fria spår kontrollerades. Testmaterialet ligger i den separata leveransen AMBR-6m-test.zip.

29 riktade testfall godkända med 11 936 kontroller. Testerna täcker bland annat tomma spår, återgång till sparad markör, allokering i Classic och förenklade projekt, Undo och Redo av första noten samt tillägg av spår under uppspelning. scripts/test-touch-input.sh godkänd med simulerade ingångar inklusive Note kontra Instr, misslyckad import, inspelning och byte av destination. Inga telefon- eller emulatorprov utförda i denna version.

### På telefon

- [ ] Välj en låt med oanvänt T2. Ställ T1 på steg 13, välj T2 och kontrollera att steg 13 syns i Phrase. Byt tillbaka. Kontrollera i Song att T2 fortfarande är tomt.
- [ ] Håll på en tom Note i T2. Avbryt ljudvalet. Ingen kedja ska ha skapats.
- [ ] Upprepa och tryck på en ledig instrumentplats. Dubbeltryck på en WAV. Kontrollera samma steg, C4 och 100 för en vanlig sampling.
- [ ] Håll på Instr i T3 och tilldela ett ljud. Kontrollera att noten är tom. Lägg noten separat.
- [ ] Håll på en helt tom Note i T4, håll på en ledig plats, spela in och stoppa. Kontrollera not och ljud på ursprungssteget. Upprepa med Line In när tillgängligt.
- [ ] Välj olika steg på T1 och T2. Växla flera gånger. Prova instrumentminne, dubbeltryck för Mute och långtryck för Solo.
- [ ] Under Play, välj ett tomt spår och lägg en not med ett redan tillgängligt ljud. Kontrollera att övriga spår fortsätter och att det nya ljudet hörs när steget passeras.
- [ ] Prova Menu → Undo direkt efter första noten på ett nytt spår. Kontrollera i Song och prova Redo. Prova även Autofill och FX som första ändring.
- [ ] Spara en kopia, öppna på nytt och kontrollera alla ljud, steg och referenser.

# AMBR 0.2.8 Preview 6k1

[Källkod 5d9b0bc2](https://github.com/svensalih/Choochoo-Touch/commit/5d9b0bc2a897dc0a71992a26500e866cc11593f1) · [APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50640218532/artifacts/17372111848)

- [GitHub CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50640218540) godkänd. [Android-bygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/50640218532) godkänt inklusive avslutande testsvit och uppladdning av APK-filen.
- Lokalt godkändes samtliga 1 424 testfall med 140 550 374 kontroller, inga överhoppade fall. Stretch och Beads klarade minnestesterna. Första körningen räknade de två tillkommande trimpositionerna i chopsens minnesbudget. Kontrollen mäter nu dessa fält separat och verifierar att de startar på noll.
- Godkänt lokalt för scripts/test-touch-input.sh med simulerade enheter och för tools/test_web_storage.cjs. Den lokala APK-filen har versionskod 52, Android 8 eller senare, ARM64. Signaturerna v2 och v3, 16 KiB zipalign, originalbiblioteket i APK och integriteten i APK och ZIP verifierades. Lokal APK och GitHub-bygge har olika tillfälliga signeringsnycklar. Installera en av dem.
- Extra lokalt ljudprov med sparad och återöppnad .cct, 32 lika långa chops, 44,1 kHz källfil. I Song och Phrase mättes tonerna under tre varv vid 44,1 och 48 kHz ut med buffertar på 128, 192, 251, 512 och 1 024 ljudramar. Samtliga 300 mätfönster hade förväntat antal positiva nollgenomgångar inom ett. Den låga tonen på 220 Hz följdes av 880 Hz på steg 04–05 och 08–09. Felet på telefonen gick inte att återskapa.
- Extra lokalt Threshold-prov med åtta avklingande anslag av varierande styrka och en kort inledande tystnad. 0, 50 och 90 procent gav 9, 5 respektive 2 delar. Antalet ökade aldrig när tröskeln höjdes i steg om tio procentenheter.

Riktade lokala prov godkända för precisionsgränser i .cct, regionlyssning, Threshold, Lazy, enskild choploop, flera ångrade ändringar och simulerade volymgester. Ljudprovet med 32 delar använder en syntetisk inspelning och kontrollerar både uppspelningsposition och frekvens för Equal, Threshold och Lazy med samma gränser. Ingen telefon eller emulator har använts.

### Telefonprov med kopia av projektet

- [ ] Song → New med osparad ändring. Prova först Cancel och därefter Discard i en testkopia.
- [ ] Byt mellan ett använt och tomt spår från Phrase. Kontrollera i Song att inget skapats. Tryck på tom cell, växla till Chain, kontrollera spår och första Phrase direkt.
- [ ] Markera flera steg. Prova Deselect, All och Cancel.
- [ ] Mixer → spårnamn och Menu → Resample Tn. Tryck Record och sedan Play om Ready visas. Spela in ett enskilt spår medan två spår låter olika.
- [ ] Sätt 100 i Instr och Phrase med siffror och dra vertikalt. Spara, öppna och jämför. Kontrollera även en gammal låt.
- [ ] Testa trim med Zero av, zooma, dra yttergränserna mycket kort och kontrollera efter sparning. Växla Threshold från lågt till högt på ojämna anslag och prova både Cancel och Apply.
- [ ] Lazy → Cut startar lyssning. Sätt flera snitt, prova Loop på en del, sedan Play på hela området. Blanda ljud- och markörändringar och prova Undo och Redo flera gånger.
- [ ] Vid 80 BPM, T1, Chain 16, Phrase 16, instrument 00 och volym 100 ska rad 01, 04, 05, 08 och 09 spela chop 21, 12, 6, 11 och 21. Jämför med projektet som uppvisade felet.

# AMBR 0.2.8 Preview 6k

[Källkod 9aad81be](https://github.com/svensalih/Choochoo-Touch/commit/9aad81be0bc432dcfc8e5247d20c78f5d97e99b7) · [APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50358794597/artifacts/17255545955)

- GitHub Actions godkände [AMBR APK inklusive avslutande testsvit](https://github.com/svensalih/Choochoo-Touch/actions/runs/50358794597) och [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50358794602).
- Lokalt godkändes alla 1 417 testfall med 140 550 237 kontroller och inga överhoppade fall. Minnestesterna för Stretch och Beads gick igenom.
- Android 8 eller senare, ARM64, version 51. Lokalt APK-bygge godkänt med apksigner v2/v3, zipalign med 16 KiB och integritetskontroll av APK och ZIP. Använd en av testutgåvorna. Den lokala och GitHubs APK har olika signeringsnycklar.
- Separat lokalt belastningsprov med 8, 22,05, 44,1, 48 och 96 kHz in samt 44,1 och 48 kHz ut. För varje kombination kontrollerades 2 000 buffertar om 251 stereoramar mot förväntad loopposition inom 1,1 källramar. Därefter 1 000 buffertar med samtidiga ändringar av gränserna. Inga ogiltiga värden eller positioner observerades.
- 71 riktade testfall godkända lokalt. Sju nya fall testar renderat mono- och stereoljud, källhastighet, looplängd, gränsbyten, avslut, fingerdrag, avbrutna gester, historik och Lazy. Pektesterna använder simulerade kontakter. Rösten testas separat med syntetiskt ljud.
- scripts/test-touch-input.sh godkänd med simulerade enheter. Telefonprov uppskjutna. Ingen körning på Androidemulator.

### På telefon när provningen återupptas

- [ ] Öppna ett långt ljud med tydligt olika delar. Tryck Play i Sample. Lyssna på hela ljudet en gång och kontrollera att låten inte startar.
- [ ] Slå på Loop och tryck Play. Dra in båda gränserna, lyssna före släpp och kontrollera spelmarkören. Nyp för att zooma. Samma område ska upprepas.
- [ ] Prova Cancel, upprepa och bekräfta trimningen. Kontrollera Undo, Redo och återställning under loop. Stäng av Loop. Ljudet ska stanna vid slutet.
- [ ] Prova Equal, Threshold, Lazy och Manual. Kontrollera att ett tryck på en chop spelar den och att Play spelar hela trimområdet.
- [ ] Prova med låten redan igång. Kontrollera Stop, flikbyte, instrumentets loop och låtens Loop. Lyssna efter klick, fördröjning och ljudavbrott.

# AMBR 0.2.8 Preview 6j

[Källkod 6e03453d](https://github.com/svensalih/Choochoo-Touch/commit/6e03453dafe2ee9dc7302344b8cecef8b9da82be) · [Hämta APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50341855731/artifacts/17247826265) · [Androidbygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/50341855731) · [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50341855721)

- Alla 1 410 testfall med 140 550 019 kontroller godkända lokalt i Makefile.test. Inga överhoppade fall. De separata minnestesterna för Stretch och Beads gick igenom.
- GitHub Actions godkände både AMBR APK inklusive avslutande testsvit och den separata CI-körningen. Varken fysisk telefon eller Androidemulator har använts.
- 76 riktade testfall med 1 428 923 kontroller godkända lokalt. Urvalet var `*EQ*,Rhythm *,Batch *,Humanize *,*spectrum*`. Androids NDK-kontroll och scripts/test-touch-input.sh gick igenom.
- test_touch_spectrum.cpp jämförde kombinerad filterrespons och signalnivå efter filtrering för nio frekvenser vid både 44,1 och 48 kHz. Samtliga 18 avvikelser var mindre än 0,06 dB. Stereotoner i motfas gav rätt spektrumband. Snabba växlingar mellan ytterlägena gav ändliga värden och övergång till ofiltrerat ljud.
- test_lazy_mode.cpp provade en hållande sampling med en 1 kHz-ton och 6 dB höjning för varje EQ-nivå. Uppspelningen fortsatte. En omarkerad not påverkades inte. Testet kontrollerade även Bypass, Cancel, bekräftelse och återställning samt projekt med och utan de nya Q-värdena.
- test_touch_rhythm.cpp körde redigeraren med simulerade pekningar på 320, 360, 600 och 1 080 pixlars bredd. Dragning av alla tre punkter, Q, markeringar med mellanrum, tomma steg, återställning och bevarande av skilda EQ-värden vid bypass ingår. En separat lokal rendering i SDL med syntetiskt ljud granskades vid 540 × 1 170 pixlar.

### Lokalt belastningsprov och APK

En separat tvåtrådskörning med åtta samtidiga samplingsspår skickade 20 000 EQ-utkast under 1 000 ljudblock om 882 ramar vid 44,1 kHz. 215 spektrumfönster analyserades. Samtliga kontrollerade värden var ändliga och utkastet ändrade varken notens eller masterns värden i projektet. Provet på byggdatorn mäter inte telefonens ljudlatens eller processorbelastning.

Lokal test-APK för Android 8 eller senare, ARM64, version 0.2.8-preview6j, kod 50 och paket `se.svensalih.choochootouch.touch028p6j`. Signatur v2/v3, zipalign 16 KiB, ZIP-integritet och jämförelse av APK i arkivet godkända. SHA-256 för den lokala APK-filen är `f5aab4431f153ecc7d86d57d1633935a9f2914ac8b43e649e116bdf34b74f0d3`. GitHub-bygget har en annan testnyckel.

### Uppskjutet telefonprov

- [ ] Spela en loop med ett långt sample. Dra över radnumren i Phrase och välj EQ. Dra i alla tre punkter och justera Q. Kontrollera att ljud och kurva följer rörelsen.
- [ ] Prova Note EQ på flera noter. Växla Bypass, välj Cancel och lyssna på originalet. Upprepa och välj Apply. Spara, öppna igen och kontrollera bandbredden.
- [ ] Prova Instr EQ på ett instrument som används på två spår, sedan Master för hela låten. Bekräfta innan du byter nivå. Lyssna efter klick, distorsion eller avbrott och kontrollera att spektrumet följer ljudet.

# AMBR 0.2.8 Preview 6i

[Källkod 6c92cd68](https://github.com/svensalih/Choochoo-Touch/commit/6c92cd681c40b21f87d97270485cec8872fd297b) · [Hämta APK i ZIP för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50274109521/artifacts/17216757011) · [Androidbygget](https://github.com/svensalih/Choochoo-Touch/actions/runs/50274109521) · [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50274109541)

- Hela lokala Makefile.test godkänd med 1 403 av 1 403 testfall och 140 498 346 kontroller. Inga överhoppade fall. De separata minnestesterna för Stretch och Beads gick igenom.
- GitHub Actions godkände Android-bygget inklusive WAV- och importkontroller, uppladdning av APK och den avslutande testsviten. Den separata CI-körningen godkände både testsviten och webbkontrollerna.
- 19 riktade testfall godkända med 15 285 kontroller i Makefile.test. Urvalet var `Batch *,Humanize *,Groove *,Rhythm *,*swing*`. Androids syntaxkontroll med NDK och scripts/test-touch-input.sh gick igenom.
- test_touch_rhythm.cpp kör redigeraren med simulerade pekval, spårbyte och historik. Kontrollerna omfattar bland annat byte av Swing-nivå, tre förslag, Original, Cancel, bekräftelse och OFF.
- test_touch_batch.cpp kontrollerar bland annat 256 frön för varje Eager-läge −100, 0 och +100, procentgränser, nollvärden, oberoende parametrar och 1 000 publiceringar före ljudtrådens nästa läsning.
- test_lazy_mode.cpp jämför 20 000 stereoramar vid 44,1 kHz för en syntetisk sampling. Ändring under pågående uppspelning gav samma resultat som förinställda värden i samtliga tre fall. Cancel före nästa berörda not gav samma utdata som originalet.

### Kompletterande lokala kontroller

- En separat provkörning av utdrag ur pekhanteringen gick igenom med 325 kontroller på bredderna 320, 360, 600, 1 080 och 1 440 pixlar. Provet täckte ändlägen, en liten fingerrörelse och Cancel respektive Done vid enskild Timing.
- Ett separat tvåtrådsprov skickade 100 000 ändringar av Phrase och Swing samt 25 kompletta projektuppdateringar. Första körningen ersatte utkasten innan ljudtråden hann observera dem. Vid omprov fick ljudtråden läsa minst en gång per 1 000 ändringar. 248 ljudblock med utkast observerades. Alla hade sammanhängande värden. Den avslutande projektuppdateringen återställde originalet.
- Lokal APK för ARM64 med Android 8 eller senare, version 0.2.8-preview6i, kod 49, paket `se.svensalih.choochootouch.touch028p6i`. Signatur v2/v3, zipalign 16 KiB, ZIP-integritet och kontroll av att samma APK ligger i arkivet godkända. SHA-256 för den lokala APK-filen är `8458fd2050bfd05ebface9ec46d78e9d7c66741d196da29165c870a388979e12`. GitHub-bygget har egen testsignatur och egen kontrollsumma.

### Uppskjutet telefonprov

- [ ] Spela en kort loop. Tryck på ett radnummer med en not, dra Timing åt båda håll, välj Cancel och upprepa med Done. Kontrollera radtecken och Undo.
- [ ] Markera flera noter. Prova Swing på Selection, Track och Global. Lyssna även på andra spår och kontrollera att Cancel återställer rytmen.
- [ ] Jämför Original med tre Humanize-förslag under flera varv. Ändra Timing och Velocity. Prova Length på en not med OFF. Bekräfta, spara och öppna igen.
- [ ] Lyssna efter klick, dubbla eller uteblivna noter och tappad synk vid snabba drag. Telefon och emulator är ännu inte provade.

# AMBR 0.2.8 Preview 6h

[GitHub Actions för 85f2da48](https://github.com/svensalih/Choochoo-Touch/actions/runs/50270235851) slutfördes med godkänt resultat. Alla 1 396 testfall och 140 487 249 kontroller godkända, inga överhoppade fall. [Hämta APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50270235851/artifacts/17213989054). Den lokala APK-filen och GitHubs APK har olika signeringsnycklar. Välj en av dem.

Telefonprovet av 6g och 6h är uppskjutet på användarens begäran. Ingen fysisk enhet eller emulator har använts. Det automatiska byggflödet har kvar sina befintliga kontroller.

- [Första bygget av 6h](https://github.com/svensalih/Choochoo-Touch/actions/runs/50241853900) skapade en ARM64-APK. Efter uppladdningen klarade 1 394 av 1 396 testfall kontrollen. Två tester anropade fortfarande kolumn 4 för Done efter att raden i Sample hade minskats till tre kolumner. De utgår nu från pekpositionen, kräver rätt text och kontrollerar att redigeraren stängs och historiken bevaras. Inga ändringar i appkoden behövdes för rättningen.
- Alla 22 lokala kontrollfall för test_touch_direct.cpp och test_touch_grid.cpp godkända efter rättningen, med 433 kontroller. Hela sviten har inte körts om lokalt.
- Lokal APK för ARM64 och Android 8 eller senare. Versionskod 48, paket `se.svensalih.choochootouch.touch028p6h`. Signatur v2/v3, zipalign 16 KiB, ZIP-integritet och identisk APK i det lokala arkivet kontrollerade. SHA-256 för den lokala APK-filen är `4fbb163d1b716471cad98e27351582b6c6e7d8972e7fe1d5160f0e3147e402d1`. GitHub bygger med en egen tillfällig nyckel.

Ändrade kontrollfall omfattar centrerad startmeny med och utan Resume, första och sista raden i Chain, piano och chopval, träffytor för Timing och BPM samt vågformens utökade höjd. Vid senare utvärdering bör radnumret i redigeringen jämföras med det hörda steget även efter scrollning till steg 16.

# AMBR 0.2.8 Preview 6g

Källkod [92d2faf0](https://github.com/svensalih/Choochoo-Touch/commit/92d2faf063e75da45c6f99f511386da990644dbb) och [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/50239522728). GitHub har byggt och laddat upp [testpaketet för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50239522728/artifacts/17200862756). Det sista steget med Makefile.test körs efter uppladdningen.

- Hela lokala Makefile.test godkänd. 1 395 av 1 395 testfall och 140 487 229 kontroller godkända. Inga testfall hoppades över. Separata minnestester för Stretch och Beads godkända.
- Paket `se.svensalih.choochootouch.touch028p6g`, version 0.2.8-preview6g, versionskod 47. Android 8 eller senare, ARM64. Lokal APK kontrollerad med apksigner v2/v3, zipalign 16 KiB och integritetsprov av APK och ZIP. Exakt samma APK i det lokala arkivet. SHA-256 för den lokala APK-filen är `2a2eba3e898552f66e8c1bea22940e6644aff6ca0239007a536c323fd361d5ae`. Den separata GitHub-filen har eget testcertifikat.
- Separat motorprov med en vanlig sampling, pitch 0 och hastighet 100. writeTapNote följt av chipnomadQueuePlaybackStartPhraseRow och 882 utgående ljudramar vid 44,1 kHz gav förväntad förflyttning på 20 ms. För källor vid 22 050, 32 000, 44 100, 48 000 och 96 000 Hz blev det 441, 640, 882, 960 och 1 920 källramar avrundat till närmaste ram. 30 kontroller godkända på värddatorn.
- Ett lokalt Java-prov med simulerade Androidklasser körde sendTouch och onTouch ur SDLSurface. Stillastående tryck, sista förflyttning vid snabbt släpp, redan levererad rörelse, separat andrafinger och avbrott med två fingrar godkända. Layout och instrumentval godkända med AddressSanitizer och UndefinedBehaviorSanitizer.
- Testmaterial i den lokala ZIP-filen omfattar provljudet AMBR-test-1234.wav och en lista med 20 rutor. Räknare, återställning, sparade värden och blockerad lagring provades i en simulerad webbläsarmiljö.

17 riktade automatiska testfall godkända med 2 845 kontroller. Sex av fallen kör den faktiska gridkoden med syntetiska koordinater och klockslag. Övriga omfattar bland annat notinmatning, instrumentval, volym 0 och 100, stämning, chop 128 och spår. Kontroll av Androidsyntax, scripts/test-touch-input.sh, WavTapCheck och AudioExtractCheck godkänd.

### Telefonprov för 6g

- [ ] Öppna ett separat testprojekt, ladda en vanlig WAV och gå till Phrase. Tryck kort på tom Note. Lyssna direkt. Kontrollera C-4, rätt instrument och 100. Prova en annan ton via dubbeltryck. Nästa tomma rad ska ge C-4 igen.
- [ ] Tryck på befintlig not för att lyssna. Dubbeltryck på en tom not, stäng väljaren utan val och kontrollera att raden är tom. Prova långtryck för att radera en befintlig not.
- [ ] Ange eget instrument och volym i förväg. Lägg till noten. Kontrollera värdena. Prova fler toner i snabb följd och under uppspelning. Kontrollera chopval separat.
- [ ] Dra långsamt och snabbt över Note, Instr, Volume och FX i båda riktningarna. Fortsätt dra förbi sista raden och vänd utan att släppa. Avbryt en dragning genom att lämna appen. Kontrollera att inga celler ändrats.
- [ ] Dra från första radnumret till nederkanten och håll still. Nå steg 16 och prova åt andra hållet. Flytta fingret inåt för att sakta ned. Kontrollera att scrollning stannar vid släpp. Dra en andra markering och tryck på enstaka steg för att växla dem.
- [ ] Prova sidbyte och vertikal scrollning i Song och Chain. Spara och öppna igen. Kontrollera gamla projekt med en kopia.

Ingen emulator eller fysisk telefon har använts för 6g.

# AMBR 0.2.8 Preview 6f

Källkod [42df8c34](https://github.com/svensalih/Choochoo-Touch/commit/42df8c34bfb1213164ca37629218f9ba51bfb577) och [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/50235213900). GitHub har byggt och publicerat [testpaketet för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/50235213900/artifacts/17200360256). Den lokala ZIP-filen innehåller även testlistan och provljudet.

- Samtliga 1 388 lokala testfall i Makefile.test godkända. Totalt 140 487 038 kontroller. Inga fall hoppades över. Stretch och Beads klarade minnestesterna. Layout och instrumentval godkända med AddressSanitizer, LeakSanitizer och UndefinedBehaviorSanitizer.
- Androids syntaxkontroll samt WavTapCheck och AudioExtractCheck godkända. Ett separat lokalt Java-prov med simulerade Androidklasser körde SDLAudioManager. Det skilde en USB-ingång från en USB-utgång och avvisade lästa block från en oväntad mikrofon. Den avbrutna strömmen fortsatte neka block även om ursprungligt id återkom.
- Lokal APK för ARM64 och Android 8 eller senare. Versionskod 46, paket `se.svensalih.choochootouch.touch028p6f`. Signatur v2/v3, zipalign 16 KiB, ZIP-integritet och identisk APK i det lokala arkivet kontrollerade. SHA-256 för den lokala APK-filen är `0af943ce24d33b06bd9e1dcbeb21767ec13d4581c6a38abf137ddfd731cc36f2`. GitHub bygger med en egen tillfällig nyckel.
- Lokalt testmaterial omfattar en stereofil med fyra grupper om en, två, tre respektive fyra pulser vid 48 kHz. Checklistans 22 rutor, räknare, återställning och hantering av blockerad lagring kontrollerades med simulerad webbläsarlagring.

Automatiska kontroller av ingångsval med simulerade enheter och pekflöden i scripts/test-touch-input.sh är godkända. De 21 riktade testerna omfattar bland annat inåtvända grepp, relativ förflyttning, nypzoom, loopstart, snitt, ångra, isolerad historik och BPM. De kördes med syntetiska kontakter på värddatorn.

### Återstår på Android

- [ ] Starta offline i ett separat projekt. Öppna Sample. Utan extern ljudingång ska Mic visas. Testa även med en ren laddkabel. Neka inspelningsbehörighet, prova sedan med behörighet.
- [ ] Spela in via Record, välj Stop rec, lyssna på vågformen. Gör en andra tagning och ladda en WAV. Lyssna på alla tre via Instr. Avbryt filväljaren och kontrollera att tidigare ljud finns kvar.
- [ ] Anslut Line In före och efter start. Kontrollera källans namn och spela en tydligt identifierbar signal. Prova även snabbinspelning i Phrase och Instr. Koppla ur under pågående tagning och kontrollera att slutet sparas utan mikrofonljud. Enbart väntan på signal ska inte ge en tom WAV.
- [ ] Välj Line In manuellt och koppla ur. Ny inspelning ska blockeras tills du väljer annan källa eller Auto. Välj Resample from track i Sample och återgå sedan till Auto.
- [ ] Dra nedre handtagen med Androids gestnavigering på. Kontrollera tidsvisning, provlyssning, Cancel, Apply trim, Reset trim och Undo. Prova loopgreppet med aktiverad instrumentloop.
- [ ] Nyp och panorera. Sätt ett snitt med långtryck. Flytta, lyssna och dubbeltryck på snittet för att ta bort det. Kontrollera Undo och Redo. Prova alla fyra metoderna och 128 delar med zoom.
- [ ] Tryck på namnet, prova Reverse och Undo edit. Exportera trimmad WAV via Save / WAV. Gå tillbaka till rätt steg i Phrase och kontrollera projektet efter sparning och öppning.

Ingen emulator eller fysisk hårdvara har använts för dessa Androidprov.

# AMBR 0.2.8 Preview 6e

Källkod [cb45aa3f](https://github.com/svensalih/Choochoo-Touch/commit/cb45aa3f67ac72684f005e4df581df143e70cafc) och [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/50175414113).

- Alla 1 385 lokala tester godkända utan överhoppade fall. Stretch och Beads klarade minnestesterna. Layout och instrumentval testades även med AddressSanitizer, LeakSanitizer och UndefinedBehaviorSanitizer.
- Testsignerad APK byggd för ARM64 och Android 8 eller senare. Verifierad versionskod 45, paket se.svensalih.choochootouch.touch028p6e, signatur v2/v3 och zipalign med 16 KiB. Den lokala APK-filens SHA-256 är `abdfc8ad6cb9e7cf9fa2328421123183b7fa84ea984f00499272180a1134878c`. GitHub använder en annan testnyckel.
- Båda lokala arkiven klarade integritetsprovet och APK-kopian i ZIP var identisk med den fristående filen. Testlistans räknare, sparande och återställning kontrollerades med simulerad webbläsarlagring.

Androids syntaxkontroll och scripts/test-touch-input.sh godkända. Layoutkontrollen täcker fem skärmstorlekar, 0–3 FX-kolumner, taktfärger, radnummer, spårrader, markering och scrollgränser. Instrumentprovet använder den nionde synliga raden för steg 16. En separat lokal simulering av spårvalet med ersatta plattformsanrop klarade 72 fall för Song och 4 096 för Chain.

### Telefonprov

- [ ] Öppna en låt med åtta spår. Kontrollera elva rader i Song. Svep T1 till T5 och tillbaka. Radnumren ska stå stilla. Kontrollera att rubriken följer valt spår.
- [ ] Tryck på T3 i Song. Svep till T7 och tillbaka. Prova korta och diagonala drag och lodrät scrollning. Kontrollera att tomma celler förblir tomma.
- [ ] Prova redigering och långtryck på nedersta raden i Song. Kontrollera att rätt cell och spår är markerade.
- [ ] I Chain ska svep hoppa över tomma spår på aktuell Song-rad. Tryck Track för direktval. Kontrollera elva rader och redigering av rad 16.
- [ ] I Phrase ska nio steg synas. Scrolla över Note, Instr, Volume och FX till steg 16. Kontrollera fyrgrupperna och att inga värden ändrats.
- [ ] Prova notval, instrumentval, volym och FX på steg 16. Kontrollera också återgång från instrumentlistan.
- [ ] Dra över radnumren, scrolla över Note och lägg till ett steg. Kontrollera antalet, All, Done, spårbyte, mute och solo.
- [ ] Spela låten under navigering. Spara och öppna igen. Kontrollera att svep inte har skapat några nya kedjor.

Emulator och fysisk telefon har inte använts för denna version.

# AMBR 0.2.8 Preview 6d

116 riktade tester godkända. scripts/test-touch-input.sh och Androids syntaxkontroll godkända. Fem skärmstorlekar, elva rader, tillfälligt spårval, korta drag och riktningslås testade med simulerad inmatning. Telefonprov återstår.

- [ ] Lägg kedjor på T1 och T3 på samma Song-rad. Svep åt vänster i Chain och sedan tillbaka. T2 ska fortfarande vara tomt.
- [ ] Svep lodrätt till rad 16. Redigera nedersta raden. Kontrollera att dragning inte öppnar celler.
- [ ] Tryck Track. Välj ett spår. Kontrollera dubbeltryck för mute och långtryck för solo i väljaren.
- [ ] Kontrollera att Phrase fortfarande visar T1–T8.

# AMBR 0.2.8 Preview 6c

Källkod [f3c1229c](https://github.com/svensalih/Choochoo-Touch/commit/f3c1229c6bd413ce93194a1ba887c375b608477c) och [Androidbygget på GitHub](https://github.com/svensalih/Choochoo-Touch/actions/runs/50168813498).

- Alla 1 385 lokala tester godkända utan överhoppade fall. Även minnestesterna för Stretch och Beads, scripts/test-touch-input.sh, WavTapCheck och AudioExtractCheck godkändes.
- Separat lokalt prov med projectSave och projectLoad bevarade 80, 95, 120 och 125 BPM. En isolerad kontroll av radmenyn i Phrase verifierade uppdatering av Undo och Redo när historiken ändras.
- Lokalt ARM64-bygge för Android 8 eller senare godkänt. Paket se.svensalih.choochootouch.touch028p6c, versionskod 43. APK-signatur v2/v3, zipalign med 16 KiB, båda arkivens integritet och identisk APK i ZIP-filen kontrollerade. SHA-256 för den lokala APK-filen är `5a2b28c7cd7098eae97fadd06f2a3d38a90b294db7d1d1900d4a551a90fce629`. GitHub använder en separat testnyckel.
- Telefonlistans 18 kryssrutor, räknare, lagring och återställning kontrollerades med simulerad webbläsarlagring. Testfilen innehåller fyra sekunder vid 48 kHz med en till fyra pulser per sekund.

15 riktade tester godkända med 251 kontroller. Ett test avslöjade att Undo av en inre skärpunkt återställde zoomfönstret. Rättat och omtestat med kontroll av båda fönstergränserna. Pektesterna använder simulerade kontakter och ersätter ljudutgång och skärmritning. Ingen emulator eller fysisk enhet har använts för denna version.

### Telefonprov

- [ ] Skapa nytt projekt. Kontrollera 80 BPM. Skriv 95, vänta en sekund och provspela. Dra BPM och testa även långtryck för Tap tempo. Spara, öppna igen och jämför. Öppna en kopia av en äldre låt med annat tempo.
- [ ] Svep Song och Chain från första till sista raden. Prova korta drag och byte av riktning. Kontrollera att inga värden ändras. Redigera nedersta raden. Kontrollera också spårval, mute och solo.
- [ ] Ändra en not i Phrase. Öppna Menu och prova Undo och Redo. Kontrollera att knappar utan historik döljs.
- [ ] Öppna Sample från Phrase och prova Load sample med WAV och skärminspelning. Provlyssna före val. Kontrollera returen till rätt steg. Prova Record med en upptagen plats och lyssna även på det första ljudet.
- [ ] Dra båda ändarna i Trim, provlyssna och välj Cancel. Upprepa med Apply trim. Prova nypzoom, spara och öppna igen. Välj Reset trim. Jämför med hela originalet.
- [ ] Dela i fyra, zooma, flytta en linje och ångra. Kontrollera zoom och ljud. Exportera hela respektive trimmade WAV via namnet i Sample och jämför längderna. Kontrollera mikrofon och Line In separat.

# AMBR 0.2.8 Preview 6b

Källkod [0cf6532e](https://github.com/svensalih/Choochoo-Touch/commit/0cf6532e905bb3d153013710f5ff9d14206a2d76). Alla 1 381 lokala tester godkända utan överhoppade fall. Lokalt ARM64-bygge för Android 8 eller senare godkänt, inklusive APK-signering v2/v3, zipalign, integritetskontroll och jämförelse mot kopian i ZIP-filen. SHA-256 för lokalt testsignerad APK är `f6894ea3d683e8a3fe7515649e7125106f0f14a3450f4bd17c96de1c65d797c9`. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/50153526148) har publicerat ett separat testsignerat [APK-arkiv](https://github.com/svensalih/Choochoo-Touch/actions/runs/50153526148/artifacts/17163101242).

Ytterligare isolerat motorprov godkänt med 70 kontroller. Fyra ljudblock om 256 ramar vid 44,1 kHz för hel förlyssning samt SLI 1, 3, 4 och 128. Positionen i källjudet stämde inom två ramar och markörens skärmposition ökade i varje block. Provet omfattade inte fördröjningen till högtalaren.

Lokalt godkända prov omfattar 11 riktade testfall med 187 kontroller, scripts/test-touch-input.sh och syntaxkontroll med Android NDK. I test_touch_direct.cpp körs gestkoden med simulerade fingerhändelser, förhandslyssning och skärm. Där ingår dragning, avbrutet drag, nypzoom, panorering, infogning, sammanslagning, Undo och Redo, 128 delar, trim, nollgenomgång, Crop, tempo och extern klocka.

Separat lokal kontroll med SDL:s mjukvarurenderare godkänd vid 320, 360, 720, 1080 och 1440 pixlars bredd. Två höjder, fem uppspelningspositioner, stopp och båda riktningspilarna. Androidemulator och telefon återstår.

### Checklista för telefon

- [ ] Installera bredvid Preview 6a. Öppna en kopia av ett ljud i Sample. Välj Hear region. Följ strecket, prova Stop och låt ljudet ta slut.
- [ ] Välj Trim / Chop → Equal → 4. Tryck mitt i varje del och lyssna. Dra en inre linje och prova samma delar igen.
- [ ] Håll mellan två linjer för en ny punkt. Dubbeltryck på linjen för sammanslagning. Prova Undo och Redo. Kontrollera även Threshold, Lazy → Play → Cut och Manual.
- [ ] Börja dra en linje. Sätt ned ett andra finger och nyp. Punkten ska återgå och båda släppen vara tysta. Dra mellan linjer för att panorera. Dubbeltryck mellan linjer för hela vyn.
- [ ] Testa 128 delar. Zooma in före finjustering. Prova Zero on och Zero off. Kontrollera tidsvisningen medan du drar.
- [ ] Dra yttre handtagen. Kontrollera att de stannar före skärpunkterna. Prova Crop på en kopia, spara projektet, öppna igen och jämför med Phrase.
- [ ] Starta låten. Dra BPM upp och ned och lyssna. Tryck på BPM, skriv 120. Håll på BPM och tryck i takt. Upprepa med Trim öppet och kontrollera att ljudet fortsätter.

# AMBR 0.2.8 Preview 6a

Källkod [d6b95a77](https://github.com/svensalih/Choochoo-Touch/commit/d6b95a7788d50765b659a8e8f75f141c5e3fa679). Alla 1 371 lokala tester godkända. [GitHub CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50119884419) och [Android inklusive sluttester](https://github.com/svensalih/Choochoo-Touch/actions/runs/50119884367) godkända. ARM64, versionCode 41 och minSdk 26. Signatur v2/v3, zipalign och integriteten i APK och ZIP verifierade. SHA-256 för lokalt testsignerad APK är `aaa673ac24e1d9defa7307aba9859e0522ea67a13989447dfa413a75cf6fbf92`. [GitHub ZIP](https://github.com/svensalih/Choochoo-Touch/actions/runs/50119884367/artifacts/17147822502) innehåller samma källversion med separat testsignatur.

38 riktade fall med 45 222 kontroller godkända samt scripts/test-touch-input.sh. Regressionstester för ljud enbart i höger eller vänster kanal, motfas, zoom, byte mellan livebild, mono och tom plats samt tonade regioner.

Ett separat lokalt prov med SDL:s mjukvarurenderare jämförde samma stereosignal med ljud enbart i höger kanal. Största höjd i en 512 × 112-bild var en pixel i Preview 6 och 103 pixlar i Preview 6a. Kontroll av utmålade pixlar godkänd i 320 × 640, 360 × 720, 720 × 1440, 1080 × 2160 och 1440 × 2880. Detta var ett isolerat renderingsprov utan Android.

Kontrollsignal i stereo vid 48 kHz under fyra sekunder. En puls i vänster, två i höger, därefter tre respektive fyra i båda kanalerna. Vid avläsning av SDL-bildens pixlar med samma testdata gav Preview 6:s PCM-beräkning 1, 0, 3, 4 pulser och den korrigerade beräkningen 1, 2, 3, 4.

## Telefonprov

- [ ] Importera samma ljud som tidigare saknade vågform. Kontrollera Sample före och efter Hear region.
- [ ] Spela in via Mic och Line In. Stoppa och kontrollera att den sparade vågformen ersätter insignalen direkt.
- [ ] Växla mellan två tydligt olika ljud och en tom plats. Kontrollera att rätt vågform visas eller försvinner.
- [ ] Öppna Trim / Chop, zooma, dra i markörerna och lyssna på två olika delar efter Equal. Kontrollera även efter att projektet öppnats igen.

# AMBR 0.2.8 Preview 6

Källkod [100f62a2](https://github.com/svensalih/Choochoo-Touch/commit/100f62a2645f938c200038fb78199b1459aba029). 1 369 lokala testfall godkända i helkörningen. Efter sista justeringen kördes pektesterna och 44 riktade fall med 510 584 kontroller. Simulerade ingångar samt Java-proven WavTapCheck och AudioExtractCheck godkända. Ingen fysisk enhet eller emulator har använts.

Separat beräkningsprov med Surface, chopIndex, writeChop och chosenChop. Fem skärmytor från 320 × 640 till 412 × 915, tre bildpunkter per dp, noll till tre FX-kolumner, båda chopvyerna och 4–128 delar i tvåpotenser. Alla 17 760 cellmittpunkter träffade rätt. 5 040 val följda av återgång till första delen gav rätt nummer med två upptagna FX-kolumner och en nottabell på 96 toner. Detta mäter träffberäkning och notdata. Faktisk läsbarhet och hörbar återkoppling måste provas på telefon.

Android ARM64 versionCode 40, minSdk 26. Första länkningen blandade objekt från olika redigeringssteg. Nytt fullständigt bygge utan källändringar under kompileringen godkänt. Lokal APK har verifierade signaturer v2/v3, zipalign -P 16 och unzip -t. SHA-256 för lokalt testsignerad APK är `e85b37a16615fe69ce9d6ef77e3ca0a00f654c217cf49a4f5870e2990679ec6e`. GitHub Actions signerar med en annan engångsnyckel.

[GitHub CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/50029481042) och [AMBR APK inklusive sluttesterna](https://github.com/svensalih/Choochoo-Touch/actions/runs/50029481055) godkända för 100f62a2. [Hämta testbygget från GitHub](https://github.com/svensalih/Choochoo-Touch/actions/runs/50029481055/artifacts/17103597403).

## Kort telefonprov

- [ ] Börja i en projektkopia. I Song, spara med Save. Ändra en not. Kontrollera stjärnan och spara från Phrase via Menu. Testa Save As och Recent.
- [ ] På T2 steg 13, öppna Sample. Import audio/video → Screen recordings. Testa Use T2 step 13. Kontrollera instrument, scrollposition och att grannstegen är orörda. Upprepa och återvänd via Phrase utan tilldelning.
- [ ] Tryck på ingångsraden. Välj Mic, sedan Line In. Testa signalstart på tom instrumentplats, Stop rec, Cancel och kabelurkoppling. Ingen övergång till Mic får ske. För resampling välj ett namngivet spår, tryck Record och sedan Play.
- [ ] Testa Hear region, Trim, Equal 4 och 128. Tryck på en region. Kontrollera även Manual, Lazy, Threshold, Clear cuts och Undo.
- [ ] Dubbeltryck på en not. Tryck på intervallet och skriv 128, välj Set. Kontrollera 1, 12, 13 och 128 med och utan Play. Testa en full FX-rad. Jämför med vågformen. Verifiera vanlig klaviatur på ett annat instrument.
- [ ] Tryck kort, dubbelt och långt på en not. Lyssna, redigera, rensa och ångra. Kontrollera att en upprepad not inte spelas två gånger av samma korttryck.
- [ ] Markera fyra steg. Jämför Humanize med Original. Testa Cancel, Done och Undo. Kontrollera övriga steg. Prova även tom markering. Jämför Swing 54 och 55 % vid sex tick med MPC 1/16. Kontrollera Autofill-antal.
- [ ] Exportera full WAV och ett kortare trimmat utsnitt med olika namn. Jämför längden utanför appen. Öppna sparat projekt på nytt och kontrollera chopval och kopplade ljud.

# AMBR 0.2.8 Preview 5

Slutprov 772269ee. Alla 1 364 lokala tester godkända. ARM64-bygget klarade apksigner v2 och v3 samt unzip -t. GitHub CI och AMBR APK godkända. [Hämta Preview 5](https://github.com/svensalih/Choochoo-Touch/actions/runs/49978250830/artifacts/17081304322).

56 riktade testfall godkända lokalt med 7 097 kontroller. Test av alla antal 1–128 för tre interna lägen, sparning av 128 långa positioner, val via kort nottabell, skydd för upptagna FX-kolumner och uppspelning av sista delen. Testskriptet för touch klarade även delningen av Edit audio och Split stems.

## Telefonprov

1. Använd en projektkopia. Importera en WAV och en skärminspelning. Kontrollera tonhöjd och längd i Sample och Phrase.
2. Välj Trim / Chop → Trim. Zooma, flytta fönstret och dra i båda ändarna. Gå tillbaka med Done. Prova Edit audio och jämför varje bearbetning via A / B och Preview. Kontrollera att originalfilen finns kvar.
3. Prova Equal 4, 8, 16, 32, 64 och 128. Lyssna på första, två angränsande och sista delen. Flytta en punkt över 64 i Manual. Prova Undo, Threshold och Lazy.
4. Dubbeltryck på en not för samma instrument i Phrase. Jämför numren med vågformen. Prova SLI, byte tillbaka till en låg not, ett fullt FX-steg, SPT och vanlig kromatisk uppspelning utan chops.
5. Spara projektet, stäng appen och öppna igen. Kontrollera uppspelning, redigerad WAV, markörer och chop 128. Prova även separat instrumentfil och delad arbetsmapp. Inga telefonprov är ännu genomförda här.

# AMBR 0.2.8 Preview 4

54 riktade fall godkända med 5 300 kontroller inklusive återställning av uppspelningskopian, timing per not, reglage mellan två Shuffle, procentuell nivå, OFF och nollvärden. scripts/test-touch-input.sh godkänt. Telefonprov återstår. Prova hel fras och gles markering, lyssna på tre varianter, välj Previous och Done. Kontrollera Undo, Cancel, sparning och jämförelse med Original.

# AMBR 0.2.8 Preview 3

Prova i Phrase med flera markerade hi-hats. Starta Play och jämför Original, Light, Natural och Loose över flera varv. Gå tillbaka till samma variant. Prova New ideas och Cancel, sedan Apply och Undo. Testa timing och velocity var för sig med den andra på noll. Telefonprov återstår.

# AMBR 0.2.8 Preview 2

Lokalt slutprov för 7638c2c7 godkänt. Alla 1 359 testfall passerade utan överhopp. Android NDK byggde ARM64 för API 26 och senare. Paketet se.svensalih.choochootouch.touch028p2 klarade apksigner v2 och v3 samt unzip -t. GitHub signerar sin testfil separat.

Godkänt lokalt i riktat urval om 51 testfall och 2 379 kontroller. scripts/test-touch-input.sh gick igenom med simulerade ingångar, layout, Chain och instrument. Inget test på telefon eller emulator.

- test_touch_batch kontrollerar gles markering, rytmiskt mönster, bevarade FX, timing, EQ och rekonstruktion av syntetiska mono- och stereoklipp. Rekonstruktion mäter inte separationens musikaliska kvalitet.
- test_lazy_mode kontrollerar swingprioriteringar, projektläsning, renderad EQ per nivå med bypass och SCF när instrumentets filter är av.
- test_sample_voice ger en halva sekund av 440 Hz från 22 050, 32 000, 44 100, 48 000 och 96 000 Hz vid tre utmatningsfrekvenser. Kontroll av källposition och perioder.
- test_insert_fx går igenom 26 modulplatser inklusive CLAP utan extern plugin. Två syntetiska signaler och fem lägen för Mix eller första parametern. Kontroll av ändliga värden och exakt torr signal vid Mix 0. Befintliga tester täcker parametergränser, bypass och blockstorlek. Detta är inte ett lyssningsprov av varje kommando.

## Telefonprov

1. Börja med en projektkopia. Markera 1–8 i Phrase, välj All och Autofill med en träff vart fjärde steg. Prova gles markering och Undo. Ändra FX 1 där första raden har SPT.
2. Jämför Swing 50 och 67 % på sextondelar med två spår. Testa spår, globalt och markering samt Inherit. Kombinera med Timing och kör Humanize först med en intensitet i taget. Spara och öppna igen.
3. Prova EQ med Mid 1 000 Hz och −12 dB på en not, instrument och master. Jämför bypass och Reset. Prova SCF från lågt till högt med filter av. Börja på låg lyssningsvolym.
4. Spela in tio sekunder och importera kända WAV i 44,1 och 48 kHz. Jämför tid och tonhöjd i filväljaren, Sample och Phrase vid grundnot C-4, Speed 100 %, Pitch 0 och Sync av.
5. Exportera fyra delar ur ett kort musikklipp. Provlyssna via Recordings / Stems och ladda i fyra lediga instrument. Prova privat lagring och vald arbetsmapp. Kontrollera original och uppspelning efter omstart.
6. Kopiera en Chain till en tom Song-cell. Ändra en Phrase-referens i kopian. Kontrollera originalet, Undo, ljud under uppspelning och sparat projekt.

# AMBR 0.2.8 Preview 1

1 352 automatiska tester godkända lokalt. Riktade prov omfattar steg 1 över frasgränser, sista delen i Equal 128, projektläsning, manuella punkter, Undo och tröskeldetektering på syntetiskt ljud. Androids WAV-huvud kontrollerat för mono/stereo vid 44,1 och 48 kHz. Pektester med simulerade enheter godkända.

På telefon, välj Sample → Import Audio → Screen recordings. Välj kort MP4 med hörbart ljud. Tryck för att lyssna och dubbeltryck för att ladda. Kontrollera tonhöjd, längd och avbrott. Testa också en video utan ljud. Öppna Trim / Chop och dra start och slut. Prova alla delningar från 4 till 128, Threshold → Detect, Lazy → Cut under uppspelning och Manual → tryck på vågformen. Prova att flytta, radera och ångra punkter. Spara och öppna igen. Testa Earlier −3 på steg 1 i en loop. Telefon och emulator återstår.

# AMBR 0.2.7.12e – Utökad Timing

Nio riktade tester godkända, inklusive alla elva tidslägen, två överlappande noter och sparning av ±5. Kontrollera på telefon att ett drag åt vänster eller höger ändrar värdet och att Undo återställer hela dragningen.

Testa med två korta trumljud på samma rad på två spår, exempelvis steg 5. Dubbeltryck på den ena noten. Tryck Later tre gånger och jämför med noll genom ett tryck på mittvärdet. Upprepa med Earlier. Testa ±5 och kontrollera att pianot fortfarande ändrar tonhöjd. Spara och öppna igen. Telefonprov återstår.

# AMBR 0.2.7.12d

Åtta riktade tester och scripts/test-touch-input.sh godkända. På telefon, öppna en fylld FX-cell, bläddra och tryck på en annan förkortning. Kontrollera att Back to effects bevarar position och tidigare effekt. Jämför Use this effect med ett direkttryck på namnet.

# AMBR 0.2.7.12c – Timing och FX-hjälp

Åtta riktade tester godkända för Timing, Touch FX och Live preview. De kontrollerar bland annat en enda notstart vid tick 5, 6 eller 7 på steg 2 vid sex tick per steg, oförändrad spelmarkör, sparad timing med FX, engelska hjälprader samt byte av tecken vid noll. scripts/test-touch-input.sh godkänt.

Telefonprov återstår. Lägg två korta ljud på samma steg på olika spår. Dubbeltryck på den ena noten och växla mellan Early -1, Timing 0 och Late +1. Kontrollera hörbar förskjutning, Undo, kopiering, sparande och öppning. Prova SPT med -12 och +12. Tryck på effektnamnet och återgå med Back to value. Kontrollera att värdet är kvar och att Clear FX fortfarande lämnar värdevyn öppen.

# AMBR 0.2.7.12b

Fem riktade tester godkända. Kontrollera på telefon att Clear FX behåller vyn, Preview lämnar cellen tom, en ny siffra aktiverar effekten igen och långtryck i Phrase fortfarande rensar direkt.

# AMBR 0.2.7.12a – Live FX

Fem riktade tester för FX och förhandslyssning godkända med 6 097 kontroller. Testerna omfattar direktinmatning, grannceller, notposition, panoreringsvärden och ackumulerad volym. scripts/test-touch-input.sh godkänt.

Telefonprov återstår. Använd ett långt WAV-ljud på steg 1 och ett annat på steg 9.

1. Stoppa låten. Välj FX + och PAN på steg 1. Lyssna i hörlurar medan du drar. Tryck på värdet för att spela om.
2. Starta låten. Dubbeltryck på PAN. Dra medan steg 1 klingar. Kontrollera att steg 9 och övriga spår förblir opåverkade. Prova även SVL och SCF med aktivt filter.
3. Tryck i tom yta. Kontrollera värdet i Phrase och ångra hela dragningen med ett Undo. Testa också sifferinmatning, långtryck för radering och återöppning av sparat projekt.
4. Kontrollera SPL 1 vid nästa passage. Lyssna efter avbrott och kontrollera att Stop fungerar.

# AMBR 0.2.7.12

Lokalt godkända riktade tester omfattar träffytor med noll till tre FX-kolumner på fem skärmstorlekar samt effektval med ursprungliga kommandon och instrumenttyper. Testerna av effektväljaren använder simulerad skrivning till en fras och kontrollerar decimalinmatning, avbrott och radering med bevarade grannceller. Kör bash scripts/test-touch-input.sh och make -C tracker -f Makefile.test -j4.

Telefonprov återstår.

1. Öppna en Phrase med ett tydligt asymmetriskt WAV-ljud. Tryck FX + och sedan en tom FX-cell på notraden. Välj Sample FX → SPL Sample Playback FX, ange 1 och tryck OK. Kontrollera baklängesljud vid nästa passage.
2. Dubbeltryck på cellen, ange 0 och välj först Cancel. Kontrollera att 1 står kvar. Upprepa med OK under uppspelning.
3. Visa tre kolumner. Lägg till exempelvis PAN och DEL. Långtryck på mitteneffekten. Kontrollera not, instrument och andra effekter. Prova Undo och Redo.
4. Välj Sequencer FX och bläddra till TBL eller TBX. Använd en befintlig tabell med känt ljud. Dölj kolumnerna och kontrollera att effekten hörs. Spara, öppna och visa kolumnerna igen.
5. Kontrollera att nottryck, instrumentval, solo och mute fortfarande fungerar på båda sidorna av frasen.

# AMBR 0.2.7.11b

Automatiska prov omfattar tryck på Stretch, fri hastighet, återställning till 100 procent, alla synklängder, skydd för slices, projektsparning, uppdatering av aktiv Preview samt rendering vid 120 BPM. Kör bash scripts/test-touch-input.sh och make -C tracker -f Makefile.test -j4.

Alla 22 riktade StretchProcessor-tester godkända lokalt. Innan korrigeringen missade sex och åtta takter målet med 16 896 respektive 22 784 ramar vid 48 kHz. Efter korrigeringen understiger båda avvikelserna 1 024 ramar vid 120 BPM.

Telefonprov återstår.

1. Ladda en melodisk loop. Välj Instr → Sound → Stretch. Starta Preview och jämför Speed 50, 100 och 150 procent utan att ändra Pitch. Prova Granular och Clean. Kontrollera Reset.
2. Slå på Sync. Jämför en och två takter i Phrase. Ändra projektets BPM och kontrollera att tiden följer tempot. Vid 120 BPM motsvarar sex takter tolv sekunder och åtta takter sexton sekunder.
3. Slå av Sync och kontrollera att Speed och Quality återkommer. Prova Undo. Spara med sex takter och öppna igen. Kontrollera att skivade instrument behåller sina markörer.

# AMBR 0.2.7.11a

Riktat motortest Live preview godkänt. Ett pågående ljud dämpades av ett lågpassfilter vid 100 Hz. Efter filteravstängning och +12 halvtoner ökade signalen och uppspelningspositionen fortsatte med dubbel hastighet. Byte av PCM-pekare avvisades. scripts/test-touch-input.sh godkänt. På telefon, använd ett långt eller loopat ljud, starta Preview en gång och svep Cutoff, Pitch, Pan och Volume. Kontrollera även att öppning av Sound och filter av/på inte avbryter ljudet.

# AMBR 0.2.7.11

Lokalt godkända riktade tester omfattar touch_sound_check med simulerad navigering, layout på fem skärmstorlekar, projekt med −37 cent och saknat finstämningsfält samt rendering av +50 cent och +1 halvton med −50 cent. Kör bash scripts/test-touch-input.sh och make -C tracker -f Makefile.test -j4.

Telefonprov återstår.

1. Öppna en testlåt med två noter på samma sampleinstrument. Välj Instr → ljudet → Sound. Prova Preview, Volume, Pan och Undo.
2. Jämför Pitch +1 och Fine tune −50 med Pitch 0 och Fine tune +50. Spara och öppna igen. Kontrollera att inställningarna finns kvar.
3. Flytta Start och End och tryck igenom alla looplägen. Öppna Envelope, ändra Attack, fäll ihop. Slå på Filter och sänk Cutoff. Prova under uppspelning.
4. Tryck på WAV, avbryt först och välj sedan ett annat ljud. Kontrollera båda noterna och Undo. Prova att gå tillbaka via Instr.
5. Kontrollera Table på två instrument och More för en synt. Verifiera att provlyssning och dubbeltryck från Phrase fortfarande fungerar.

# AMBR 0.2.7.10

Automatiskt lokalt godkänt med scripts/test-touch-input.sh inklusive kopiering av binär projektfil, blockerat skrivmål, bevarad kopia och nästa sparning. WavTapCheck godkänt. Testet av kopior använder lokala filer. Androids filväljare och SAF kräver egna prov.

På telefon eller emulator, använd ett nytt testprojekt.

1. Song → Untitled → Save. Ange Test1. Ändra en not och välj Save igen. Öppna Restore previous save och kontrollera den första noten. Spara som Test2. Försök spara som Test1 och kontrollera att originalet finns kvar.
2. Starta om, välj Recent och öppna båda versionerna. Testa Cancel när en ändrad låt är öppen. Prova även Resume och spara under nytt namn.
3. Sample → namnet → Rename instrument. Prova Undo. Spara en WAV med nytt namn. Exportera med ett annat namn via Android, kontrollera ljudet i en annan spelare. Prova avbruten export.
4. På telefon, spela in med Mic och Line In var för sig. Kontrollera att strecket flyttas mellan −42, −30 och −18 dBFS under väntan. Avbryt en väntan. Avsluta två riktiga tagningar, byt instrument och starta om. Kontrollera Recordings, enkeltryck för provlyssning och dubbeltryck för att ladda. Kontrollera att ingen ny WAV-kopia skapas vid laddning.

# AMBR 0.2.7.9

Före ändringen utlöste ett enstaka PCM-värde på 5000 start vid samtliga tre startnivåer. Efter ändringen gav samma test noll skrivna ramar. Automatiska tester omfattar isolerade toppar, anslag över blockgräns, förinspelning, manuell och automatisk stoppning vid 44,1 och 48 kHz. Telefonprov återstår. Välj Manual och −18 dBFS. Håll tom plats, släpp i tystnad och kontrollera Wait i tre sekunder. Ge ljud och kontrollera REC och Stop. Prova även Cancel, övriga trösklar och båda källorna.

# AMBR 0.2.7.8

Signaltest vid 44,1 och 48 kHz med förinspelning, signal i höger kanal och manuell respektive automatisk stoppning. Inställningstest för manuellt standardläge och sparade val. Mocktest av att fingersläpp inte stoppar Manual.

Telefonprov återstår. Välj Input, håll en tom plats tills Wait visas och släpp. Spela en kort ton och vänta två sekunder. Tryck Stop och kontrollera att rätt not får ljudet. Prova Stop före ljud, återanvänd samma plats och byt källa. Prova Silence 1 s och Release samt kontrollera valen efter omstart.

# AMBR 0.2.7.7

I simulerad inspelning från Phrase används nu träffytor före och efter vybyte vid samma koordinat. Även släpp utanför ytan, oförändrad träffyta och vanliga tryck testas. På telefon, håll en tom plats, vänta tills Sample visas, släpp utan att flytta fingret. Kontrollera stopp, återgång till samma rad och provlyssning. Upprepa med lätt förflyttning och efter radering.

# AMBR 0.2.7.6

scripts/test-touch-input.sh testar med simulerade enheter hur tre tagningar på samma instrumentplats efter radering återvänder till steg 16 med steg 15 oförändrat. Även byte av ljudkälla, Cancel, fristående Instr och layout ingår.

Telefonprov återstår. Långtryck på instrumentcellen i Phrase. Välj Input längst ner, sedan Mic. Håll en tom plats, släpp och provspela noten. Radera instrumentet i Instr. Upprepa på samma not och samma plats. Kontrollera att ny tagning hörs. Prova Line In, urkoppling, återstart och att inspelning i fristående Instr återgår till listan.

# AMBR 0.2.7.5

Automatiska kontroller av enhetsval med simulerade ingångar, gemensam stereofaktor, fullskalig PCM, tystnadsskydd och sparat normaliseringsval. Separat lokalt prov av notgester med simulerad ljudmotor.

Fysisk telefon återstår. Prova korttryck på befintlig not med och utan Play, dubbeltryck för notval och långtryck följt av Undo. Välj Sample → Inputs och mikrofon. Långtryck på instrumentcellen bredvid en not i Phrase, håll en tom plats, släpp och kontrollera rad, instrument och volym. Jämför vanlig inspelning och snabbtagning, nivåmätning, CLIP, sparning och återöppning, Norm Off efter omstart och orörd WAV-import. Upprepa med Line In. Koppla ur vald kabel och kontrollera att mikrofonen inte tar över.

# AMBR 0.2.7.4

Automatiska tester i test_edit_history.cpp för båda visningslägena omfattar ledig rad, upptaget mål, sista raden, ögonblicksbild, delade instrumentnummer, volym, FX, transponering, Undo och Redo. På telefon återstår långtryck kontra scroll, kopiering mellan Chains, Duplicate över rad 8, notändring i kopian, Delete följt av Undo och Redo samt sparning och återöppning under normala förhållanden.

# AMBR 0.2.7.3

scripts/test-touch-input.sh godkänd lokalt för grundtonsberäkning, simulerade Chain- och Pattern-åtgärder, tomma och upptagna mål, slut på platser, delade Phrase-nummer, transponering och peklayout. Ljud, riktig historik och fysisk pekskärm återstår.

På telefon, jämför en två sekunder lång WAV vid 44,1 och 48 kHz samt en mikrofoninspelning med Preview och en lång C-4 i Phrase. Använd grundinställningar utan loop eller effekter. Kontrollera tonhöjd och längd. Prova Duplicate, Copy och Paste under spelning, Mark, Undo, Redo och återöppning av projektet. Kontrollera att byte av Phrase-nummer är lokalt men redigering i delad Phrase hörs överallt.

# AMBR 0.2.7.2

Automatiskt godkänt lokalt för WavTapCheck och scripts/test-touch-input.sh. Ingen emulator eller telefon testad för denna version. På telefon, välj Add folder och en undermapp. Prova snabba byten, korta ljud, stopp via filnamnet, avbrott via Back, dubbeltryck under uppspelning och Undo. Kontrollera att endast vald WAV importeras. Testa även File, Recent, omstart, borttagen fil och långtryck på favorit.

# AMBR 0.2.7.1f

Uppspelningsfixen i 0.2.7.1d bekräftad av användaren på telefon. Simulerad tilldelning via Instr testad på steg 16 med korttryck, dubbeltryck, oförändrat grannsteg och avbruten tilldelning efter spårbyte. På telefon återstår provlyssning, val under uppspelning, återgång till steg 16, Undo och kontroll av oförändrad tonhöjd, volym och FX.

# AMBR 0.2.7.1d

Felet reproducerades med T1 igång och T2 tillagt under uppspelning. Före rättningen var T2 stoppat. Efter rättningen klarade de fyra AMBR-testerna 561 kontroller inklusive fas över varvgränsen, inaktiv annan Song-rad och renderad PCM på nytt respektive befintligt spår.

Telefonprov återstår. Spela en loop med kick på T1. Välj ett tomt T2 under uppspelning, importera WAV och lägg snare på steg 05 och 13. Kontrollera att slaget hörs vid nästa passage, även på nästa varv, utan att kicken börjar om. Prova även byte på befintligt spår samt mute och solo.

# AMBR 0.2.7.1c

Automatiska layouttester för sex flikar på fem skärmstorlekar med kontroll av hörn och mittpunkter. På telefon återstår att välja steg 15, växla till Mixer och tillbaka till Phrase, kontrollera markör och rullposition samt lyssna efter avbrott. Prova samma sak med Sample och Instr.

# AMBR 0.2.7.1b

Användaren bekräftar på telefon i den föregående testserien att volym, notradering, Undo och instrumentradering fungerar. Exakt bygge ej angivet.

Simulerad WAV-import godkänd för rätt steg, ledig plats, upptagen plats, ogiltig fil och ändrad ursprungsvy. På telefon återstår att välja två WAV-filer från Instr, en från Phrase på steg 16 och därefter öppna rätt sample med rubriken. Prova även avbruten filväljare och import från Sample.

# AMBR 0.2.7.1a

Layouttestet kontrollerar alla nio rullpositioner, fyra separata grupper och taktmarkeringarna. Lägsta beräknade textkontrast för grupperna är 7,56 mot 1. På telefon återstår att rulla ett steg i taget, växla sida och kontrollera att färgerna följer stegen även under uppspelning.

# AMBR 0.2.7.1

Samtliga 1 331 lokala tester godkändes för c3209f46. APK-kontrollerna för signatur v2/v3, zipalign 16 KB och filintegritet godkändes. GitHub [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/49280223667) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/49280223745) godkändes. Ingen emulator eller fysisk enhet har testats här.

Lokala tester med simulerade ingångar och instrument har godkänts, inklusive bekräftelse och avbruten radering. Android-syntax kontrollerad.

## Telefonprov som återstår

1. Välj ett instrument. Tryck på tre tomma notceller i snabb följd. Kontrollera provljud vid stopp och volym 100. Sätt ett värde till 65, ändra tonhöjd och kontrollera att 65 kvarstår.
2. Dubbeltryck på en not. Kontrollera att not, instrument och volym försvinner medan effekter finns kvar. Ångra. Håll på noten för klaviaturen.
3. Med två spår, starta Play från Phrase, Chain, Instr, Sample och Mixer. Kontrollera båda spåren, mute, solo samt att navigering inte stoppar ljudet.
4. Använd ett testprojekt. Välj Menu → Instr, välj ett använt ljud, tryck Delete och avbryt. Upprepa och bekräfta. Kontrollera varning, tom plats, kvarvarande notnummer och originalfil. Kontrollera Undo, spara och öppna igen.

# AMBR 0.2.7

Kodversion 7f931c6c klarade GitHub Actions [CI](https://github.com/svensalih/Choochoo-Touch/actions/runs/49271969287) och [AMBR APK](https://github.com/svensalih/Choochoo-Touch/actions/runs/49271969566). Lokalt godkändes 1 329 befintliga testfall och det nya spårtestet separat. Första lokala länkningsförsöket blandade källversioner. Ombyggnad i separat katalog lyckades. Signatur v2/v3, zipalign med 16 KB och ZIP-integritet godkändes.

Automatiskt godkänt lokalt med simulerade ingångar, instrumentval, geometri och åtta oberoende tomma spår (53 kontroller). Emulator och fysisk enhet återstår.

1. Öppna AMBR och välj New. Kontrollera Phrase och två spårrader.
2. Håll på Instr i steg 1. Tryck på en tom plats och välj en kick i WAV-format. Tryck på Note på steg 1 och 5.
3. Byt till T2. Lägg en snare på steg 5. Prova gemensam uppspelning från Song och bekräfta att båda hörs. Lägg till hi-hat, synt via dubbeltryck och ett prov från Line In på separata spår.
4. Kontrollera att snabba spårbyten bevarar rad och ljud. Dubbeltryck för mute och håll för solo. Upprepa för att återställa. Kontrollera instrumentförhandslyssning och avbruten import.
5. Spara, stäng och öppna igen. Kontrollera noter, spår och ljud. Prova bortkoppling av Line In utan övergång till mikrofon.

# 0.2.6 – godkännandeprov för kassett

scripts/test-touch-input.sh har godkänts lokalt med simulerade ingångar, inklusive en mikrofon med USB i produktnamnet, ingen kabel, flera kablar, dubbelnamn, sparad källa, linjeingång och trådbundet headset. Dubbeltryckets tid, cell och vy samt befintliga långtrycks- och instrumentprov ingår.

## Fysisk telefon och kassettspelare – återstår

1. Anslut kabeln före start. Stäng andra appar som spelar in. Notera telefonmodell och Androidversion. Välj ett testprojekt. Håll på Instr i Phrase och sedan på en tom None. Tillåt inspelning om Android frågar och upprepa gesten efter behörighetsdialogen.
2. Starta bandet, håll tills inspelningen pågår, släpp efter några sekunder. Kontrollera Androids källbesked och att samma steg fått ett instrument. Lägg en not om det saknas. Lyssna, spara och öppna igen.
3. Prova tyst band medan du talar nära telefonen. Telefonens mikrofon får inte höras. Dra ur kabeln under ny inspelning och kontrollera stopp, tidigare tagning och att mikrofonen förblir av. Prova utan kabel, nekad behörighet, återanslutning och flera ingångar.
4. Jämför kanaler med en känd vänster/höger-inspelning. Kontrollera klippning, brus, latens och längre tagningar. Prova separat kort Record och Stop med vald källa.
5. Korttryck None, avbryt. Dubbeltryck None, avbryt filväljaren och prova sedan en WAV. Kontrollera samma steg, att tidigare ljud finns kvar och att rullning inte startar en tagning. Kontrollera långtryck i Song och Undo.

Inga fysiska prov eller emulatorprov är utgivna som godkända för denna version.

# 0.2.5 – kort och långt tryck

Lokalt godkända prov med scripts/test-touch-input.sh täcker tidsgränsen 449/450 ms, engångsutlösning, rörelse, andra kolumner och Song. Med simulerad katalog kontrolleras att steg 16 med instrument 10 öppnar rätt del av listan, att avbrott bevarar numret, att ett namn kan väljas och att en ny typ kan skapas utan att ändra steg 15.

## Telefonprov återstår

1. Installera .touch025 och prova även instrumentvalet från 0.2.4 nedan. Ingen mellaninstallation behövs.
2. Öppna Phrase och tryck kort på instrumentnumret. Kontrollera pilar, OK och Cancel.
3. Håll samma cell stilla i ungefär en halv sekund. Lyft fingret när listan visas. Kontrollera att inget valts än. Tryck på ett namn, kontrollera numret på rätt rad, provspela och använd Undo.
4. Prova None och en synt, avbryt ett annat val och kontrollera att tidigare data finns kvar. Upprepa på steg 9–16. Rulla vertikalt från instrumentkolumnen och kontrollera att listan inte öppnas av misstag.

# 0.2.4 – text och celler

scripts/test-touch-input.sh kontrollerar hela radbredden för instrumentlistan och typväljaren på fem storlekar. touch_instrument_check.cpp använder simulerad instrumentkatalog och ljudenhet. Det provar sista platsen, avbrutet val, nytt ljud, provlyssningsanrop, avbrutet byte, bekräftat byte till Sample och att platsen intill förblir tom. Båda kontrollerna godkändes lokalt.

## Telefonprov återstår

1. Installera .touch024 bredvid 0.2.3. Öppna ett testprojekt och välj Menu → Instr. Tryck på None. Tryck på SYNTH och välj ett namn. Kontrollera att inget Edit-kommando behövs.
2. Tryck på det nya namnet och lyssna. Dra över Volume. Provlyssna igen. Öppna Type, välj en annan typ och välj Keep current sound. Kontrollera att ljudet är kvar.
3. Tryck på en annan tom rad och välj SAMPLE och sedan Sample. Prova Import Audio med en kort WAV. Återgå till instrumentlistan och kontrollera att båda ljuden finns kvar.
4. Kontrollera rullning, flikarna och Parameters. Tryck på typtexten även i den äldre vyn. Prova namn, Load och Save med en kopia. Spara, öppna och spela upp.

Ingen telefon eller emulator har verifierats här.

# 0.2.3 – trackerhierarki

Lokalt prov av pekgeometri med scripts/test-touch-input.sh omfattar fem skärmstorlekar, tre huvudflikar och sex lägen för verktygsfältet. test_touch_song.cpp testar två projekttyper, frasnummer över 255, transponering, ogiltiga värden och borttagning av en referens. Ett separat lokalt prov av touch_tracker.inc med simulerade skärmar testade Cancel, New, nummerbyte, val av tredje kedjeraden, öppning av rätt fras, piano och återgång.

## Prova på telefon

1. Installera .touch023 bredvid 0.2.2 och skapa ett nytt klassiskt testprojekt. Kontrollera att Song, Chain och Phrase syns, att notknappar är dolda och att Menu går att stänga.
2. Tryck på -- i Song, ändra med > och välj Cancel. Kontrollera att platsen är tom. Tryck igen och välj New. Notera kedjenumret.
3. Tryck Chain, sedan -- under Phrase på första raden och New. Tryck Phrase, välj en notcell och en tangent. Kontrollera Done, Play och Stop.
4. Skapa en annan fras på andra kedjeraden. Växla mellan raderna och kontrollera att Phrase öppnar rätt noter. Prova att länka samma fras på flera rader med pilar och OK. Clear ska ta bort en hänvisning och Undo återställa den.
5. Kontrollera transponering, Instr och Volume. Tryck på stegnummer för Copy och Paste. Öppna Menu → Project för att spara och öppna igen. Prova Menu → Sample och återgå till Song. Kontrollera radhöjd och oavsiktliga tryck på liten skärm.

Fysisk telefon och emulator återstår.

# 0.2.2 – direktimport och pekredigering

Lokalt godkända kontroller omfattar scripts/test-touch-input.sh med simulerade ingångar, fem skärmstorlekar, tolv unika pianotoner och gränsvärden för reglage. Ett separat lokalt prov av touchEditStep med simulerad historik och skärm kontrollerade tomt urklipp, volymgräns, instrument, effekt, kopiering till steg 16, nekad ändring och radering med bevarat original.

## Telefonprov återstår

1. Installera testpaketet .touch022 bredvid 0.2.1. Öppna New och välj Sample → Import Audio. Avbryt en gång. Välj sedan en kort WAV i Hämtade filer. Kontrollera vågform och Preview. Upprepa med samma namn och kontrollera att första instrumentet finns kvar.
2. Dra start och slut, provlyssna och välj Use as Instrument. Tryck på Note på första raden och på en tangent. Testa Play och Stop. Kontrollera spara och öppna igen.
3. Prova Copy, Paste, Delete, Undo på olika steg. Tryck på Instr och Volume i Phrase. Kontrollera att dragning inte bläddrar. Gå tillbaka med < Song.
4. Välj Instr, tryck på namnet, jämför volym, samplepitch och filter med ny Preview. Prova Mixer under uppspelning, båda spårbankerna, mätare, panorering, Mute och Solo.
5. Kontrollera inspelning i tom plats, nekad behörighet, vald mikrofon och separat USB-kort. Prova privata filer och vald arbetsmapp, ogiltig WAV, full instrumentbank, avbruten import och längre filer.

Ingen emulator eller fysisk telefon har verifierats här.

# 0.2.1 – navigation

Kör testerna i BUILD.md. Kontrollera APK-version 0.2.1 och testpaketets suffix .touch021. Testerna i test_touch_song.cpp täcker klassiskt och förenklat läge, delade kedjor, tomma platser, bevarade noter och full frasbank. touch_layout_check.cpp provar även gränserna för alla sex nya pekvyer på fem skärmstorlekar. Simulerat ingångsval testar inte ljudhårdvara.

## Telefonprov återstår

1. Behåll 0.2.0. Öppna 0.2.1 och skapa ett testprojekt med New. Välj ett ljudande instrument via Instr.
2. Tryck Song och + på första raden under Tr 1. Kontrollera att Phrase öppnas direkt. Tryck på + under Note och en notknapp. Prova Play och Stop.
3. Byt till steg 9–16 med rubriken. Lägg en not på steg 9. Gå tillbaka till Song och öppna samma siffra. Kontrollera båda noterna. Prova en annan tom cell och Undo.
4. Spara, öppna igen och kontrollera noterna. Testa Mixer under spelning och kontrollera nivå, panorering, M och S. Prova Loop före Play och justera BPM.
5. Kontrollera Sample, Inputs, källa, Rec, Stop och Listen med mikrofon. Upprepa separat med USB och kontrollera frånkoppling. Kontrollera More och Done samt att texten ryms.

Ingen emulator eller fysisk enhet har verifierats för denna version.

# 0.2.0 – första pekversionen

## Automatiska kontroller

Kör kommandona i BUILD.md. scripts/test-touch-input.sh kontrollerar både simulerade ingångar och pekrutornas gränser på 320×568, 360×800, 720×1560, 800×800 och 960×540. Kontrollera APK med apksigner, zipalign och aapt. Kontrollera att package slutar på .touch02, att versionName är 0.2.0 och att startaktiviteten använder portrait. Test av koordinater ersätter inte prov av den renderade Androidappen.

## Telefon och emulator – kvar att genomföra i 0.2

1. Behåll 0.1. Installera 0.2 och välj New. Kontrollera stående läge, kontrast, läsbarhet och aktiv flik. Kontrollera att ett finger som lämnar knappen före släpp inte utför kommandot.
2. Välj ett tomt fält i Song och tryck Edit. Öppna Chain i klassiskt läge, tryck Edit på en tom rad och öppna Phrase. Välj ett instrument via Instr. Testa ett C4 på en tom rad i Phrase. Verifiera instrument och volym. Prova oktavbyte, vertikal dragning och Play/Stop.
3. Prova Song → BPM → +/−, Undo/Redo, Mixer, sparande och återöppning av en projektkopia. Kontrollera att uppspelningen fortsätter under normal redigering.
4. Från Song, öppna Inputs. Tryck Arm för den rad där telefonens mikrofon står. Godkänn behörighet och tryck Arm igen vid behov. Verifiera att rutan blir [x]. Tryck Sample och vid behov +Sample. Välj Mic/USB → Rec → Stop → Listen. Kontrollera att rätt ingång anges och att ljud hörs. Notera eventuella meddelanden om frånkoppling.
5. Prova Load WAV med en kopia. Kontrollera att det går att bläddra, avbryta och öppna ett sample. Testa USB enligt 0.1-protokollet när utrustning finns.

## Telefonrapport från 0.1

Användaren har bekräftat uppstart, syntljud, sparande, öppning och till slut mikrofoninspelning. Först syntes Input disconnected och en tagning hördes inte. Orsaken är okänd. Ingen slutsats om skärminspelningens påverkan. Externt USB-ljudkort provas senare.

# Testprotokoll för 0.1.0

Första Actions-försöket begärde det utgångna SDK-paketet tools. Arbetsflödet anger nu platform-tools explicit.

## Automatiskt på Linux, 2026-12-13

| Kontroll | Utfall |
|---|---|
| make -C tracker -f Makefile.test -j4 | 1 326 av 1 326 fall godkända, 140 469 756 kontroller. Makefile.test undantar test_project_io.cpp och test_screen_instrument.cpp. |
| Stretch och Beads | Godkända livslängdstester, 32 Stretch-cykler och 300 samtidiga Beads-redigeringar enligt testloggen. |
| bash scripts/test-touch-input.sh | Godkänt med simulerade ingångar. Borttagen, omdöpt, nekad och dubbel ingång, återval och byte efter avaktivering. |
| node --test tools/test_web_storage.cjs | Godkänt för originalets webbversion. |
| ARM64 och APK | NDK r27c, JDK 17, API 36, min 26. Bygge, zipalign, unzip -t, startaktivitet och APK-signatur v2/v3 godkända. Båda .so har ELF LOAD-justering 0x4000. |
| Signeringsprov | Samma tillfälliga certifikat och paket-ID för versionCode 10 och 11. Inga permanenta nycklar användes. |

Den lokala testkandidatens SHA-256 är `8245a80924a1488a8ebf08a1703893ad9ab70c83edae3ee7373bf8daae203187`. Ombyggda testfiler får annan signatur.

## Emulator – ej kört

Använd ARM64-avbildning på kompatibel värd. Kontrollera installation, parallell start med originalet, rotering, bakgrund/återgång, nekad och beviljad mikrofon, privat lagring och SAF. Prova API 26 och 36. Den lokala miljön saknar emulator och KVM. Emulatorn verifierar inte USB eller verklig latens.

## Fysisk telefon – ej kört

Logga APK-hash, telefon, Androidversion, ljudkort, adapter, matning, samplingsfrekvens, buffert, steg, förväntat och observerat resultat. Markera godkänd, fel eller ej körd för varje punkt.

1. Följ BUILD.md. Starta offline i flygplansläge. Skapa ett projekt i separat mapp, lägg in en not, spela, redigera under uppspelning, spara under nytt namn, stäng helt och öppna igen. Kontrollera att originalappen och dess projekt är oförändrade.
2. Prova en WAV-fil, preview, kopiera, ångra, gör om och exportera. Testa även längre sample, flera spår och minst tio minuters uppspelning. Notera klick, fördröjning och eventuella krascher.
3. Använd hörlurar, låg volym och avstängd monitoring. Öppna Settings → Audio → Audio Input och Input devices. Aktivera en mikrofon via ARM. Neka först behörighet och kontrollera att uppspelningen fungerar. Tillåt sedan, välj ARM igen och kontrollera källmeddelandet. Spela in tal via Sample → REC → Input → vald enhet → REC, stoppa och lyssna.
4. Avmarkera mikrofonen. Anslut ett Android-kompatibelt USB-ljudkort med USB-host/OTG och separat ström vid behov. Uppdatera listan. Börja med 48 kHz, välj bara USB och kontrollera att meddelandet visar USB. Om möjligt jämför med `adb logcat -s SDLAudio` och raden Verified input. Vid upptagen port kan trådlös felsökning användas.
5. Skicka en igenkännbar signal endast genom kabeln, gärna separat vänster/höger. Prata nära telefonen. Spela in tio sekunder och lyssna. Endast kortets signal ska höras. Dra ur kortet under en andra tagning och fortsätt tala. Inspelningen ska avbrytas utan mikrofonljud. Kontrollera även återanslutning och 44,1 kHz. Rapportera eventuell tystnad, fel källa eller automatisk omstart.
6. Testa T1–T8 som intern källa. Bedöm text, cellträffar, oavsiktliga gester och stående visning. Logga nuläget inför 0.2. Kontrollera videoimport och de fyra choppingmetoderna först när respektive funktion införts.
7. Med två beständigt signerade byggen, spara projekt i det första och uppdatera enligt BUILD.md. Öppna samma projekt och kontrollera noter och samples. Använd aldrig enda kopian av ett viktigt projekt.
