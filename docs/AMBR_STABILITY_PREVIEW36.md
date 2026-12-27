# Evolve i Preview 36

**Uppföljning.** De tre beskrivna fallen har rättats i [Preview 36a](../BUILD.md). [Kontrollresultat](../TESTING.md#preview-36a) och [spelguide](AMBR_EVOLVE.md#evolve-36a). Analysen nedan beskriver läget före rättningarna.

**Rekommendation för Preview 36a** · Rätta först Cancel. Samordna därefter markeringarna för Rest och Pitch med uppspelningen. Behåll nuvarande reglage och projektformat. Gör en ny bedömning efter telefonprov innan Evolve får fler funktioner.

Det här är en stabiliseringsanalys på High av [Preview 36, aed2d418](https://github.com/svensalih/Choochoo-Touch/tree/aed2d4188f713aece0e0f32a7c1775ef831ac2d7). [Installationsguiden](../BUILD.md) i e31cd187 hör till samma kod. Jag har lagt till ett separat Linuxprov och dokumentation på en egen gren. Androidappen, ljudmotorn, projekten och den publicerade APK-filen är oförändrade.

## 1. Cancel kan lämna två spår i fel läge

**Högst prioritet.** Om du fryser, släpper frysningen och sedan avbryter kan nästa variation komma vid fel tidpunkt. Två spår som använder samma fras kan plötsligt börja variera i takt med varandra. Den skrivna noten ligger kvar. Det är tiden i Evolve som ändras.

**Tillfällig lösning i Preview 36.** Om du bara provlyssnar på en frysning och vill tillbaka, tryck **Cancel direkt medan Freeze är aktivt**. Vill du behålla det frysta läget, välj Apply som vanligt.

### Vad jag mätte

En 16-stegsfras har samplade anslag på 01, 05, 09 och 13. Fill lägger till fyra slag med Scale och Mutation. Duration och Every är en takt vardera, Recovery är av. Spår 1 spelar frasen från början. Spår 2 spelar en tom fras först och går sedan in i samma fras en takt senare. Varje takt innehåller 96 tick. Ett slag innehåller 24 tick.

| Tillfällig ändring före Cancel | Spår 1 | Spår 2 | Ljud jämfört med kontrollen |
|---|---:|---:|---|
| Ingen ändring | 264 | 168 | Referens |
| Wide | 264 | 168 | Identiskt |
| Bypass | 264 | 168 | Identiskt |
| Freeze | 264 | 168 | Identiskt |
| Freeze följt av Unfreeze | 192 | 192 | Avvikelse |

I provet frös jag vid 132 tick på spår 1, väntade 72 tick, släppte frysningen och avbröt efter ytterligare 12 tick. Mätningen gjordes 48 tick efter Cancel. Spår 1 låg då tre slag efter kontrollen. Spår 2 låg ett slag före. Skillnaden mellan spåren försvann. Det största absoluta felet i nästa takts ljudvärden var 0,15610832. Det är en differens mellan två signaler, utan direkt motsvarighet i upplevd ljudstyrka.

Felet återkom i åtta varianter med ett eller två spår som använder frasen, 117 eller 512 ljudramar per block och båda vägarna för förhandslyssning. Jämförelsen använder samma projektuppdatering i kontrollfallet. Inga ändrade noter eller sparade projektfiler behövdes för att utlösa felet.

### Orsak och mål

[Redigeraren](../tracker/src/app.cpp#L1503) skickar ett utkast vid Unfreeze. [EvolveMemory::change](../chipnomad_lib/chipnomad_lib.cpp#L253) skriver den frysta tidpunkten till samtliga spårs räknare för frasen. När Cancel sedan återläser projektet är både utkast och original rörliga. De separata tiderna har redan skrivits över.

**Förslag.** Låt de tidigare tiderna fortsätta per spår under hela redigeringen. Håll en separat tid för provlyssning efter Unfreeze. Använd redan befintliga händelser för aktiv fras, även när musiken går vidare till en annan Chain-rad. Låt Apply överföra ett bekräftat läge och Cancel släppa utkastet. Håll isär tillfällig Freeze och en frysning som redan är sparad. Ingen ny knapp behövs.

**För godkänt resultat ska** de åtta jämförelserna få samma tider och samma ljud i nästa hela takt som kontrollen. Lägg också till prov av Unfreeze från en sparad frysning, flera växlingar, ändrad markering, Apply, Stop → Play, Undo och en återkomst till frasen efter vila. Kontrollera Memory separat eftersom den reagerar på faktiskt spelade anslag.

## 2. En rad med Rest kan fortfarande höras

**Hög prioritet för begripligheten.** Provet använde ett ljud på 12,5 ms för att utesluta att föregående ton klingade kvar på rad 05. Thin var 100 % och raderna 01, 09 och 13 hade Protect före ändringen. Rad 05 fick x i Phrase och Rest i kopian i alla tre fallen.

| Rad 09 | Ljudtopp på 05, fryst | Ljudtopp på 05, kopia |
|---|---:|---:|
| Eget instrument och egen volym | 0 | 0 |
| Ärver volym | 0,14212313 | 0,14212313 |
| Ärver instrument | 0,14212313 | 0,14212313 |

**Tillfällig lösning.** Om ett slag märkt Rest ändå hörs, kontrollera nästa skrivna not. Ge den eget instrumentnummer och egen volym. Det kan även vara en not i nästa fras.

[Spelaren](../chipnomad_lib/playback.cpp#L1315) låter en rad spela när nästa not behöver ärva instrument eller volym. Det skyddar följande not. [Markeringen](../tracker/src/touch_evolve_view.h#L35) och [omvandlingen till en kopia](../chipnomad_lib/phrase_evolve.h#L519) använder det planerade valet av vilande rader. De tar inte med spelarens undantag.

**Förslag.** Bevara ljudet i gamla arrangemang. Låt uppspelningen rapportera vilken rad som faktiskt vilade. Visa bara x för verklig vila. Förklara ett undantag kort på befintlig statusrad, exempelvis **05 plays · 09 inherits**. När en kopia skapas behöver den ta hänsyn till sin plats i låten. Ett och samma frasnummer kan ha olika efterföljande noter. Undvik att ta bort en delad frasinställning globalt.

**För godkänt resultat ska** markering, antal, kopia och uppspelning överensstämma. Följande not ska behålla sitt instrument och sin nivå. Prova även Cycle, samma fras på två spår, nästa Chain-rad och sparning.

## 3. Pitch kan visa föregående spårs markering

**Lägre prioritet.** En fryst fras med samma transponering användes på två spår. Endast spår 2 kvantiserade till C-dur. Med ett eget tonurval som bara tillåter C och en halvtons räckvidd gav omvandlingen −100 cent på spår 1 och 0 på spår 2.

Vid direkt byte från spår 1 till 2 låg markeringen **~ Changed** kvar i den återanvända visningen. En ny beräkning på spår 2 visade korrekt ingen ändring. Detta är reproducerat i markeringens beräkningskod. Det återstår att kontrollera hela skärmbytet på Android. Provet visar ingen felaktigt sparad ton.

[EvolveMarks::update](../tracker/src/touch_evolve_view.h#L21) återanvänder beräkningen när fras, redigeringsversion och transponering är lika. [EvolveGroup::prepare](../chipnomad_lib/phrase_evolve.h#L230) tar även hänsyn till vilket spår som kvantiserar.

**Förslag.** Räkna om när spåret eller dess effektiva kvantisering ändras. Testa byte åt båda håll med gemensam fras, olika tonarter, samma transponering och aktiv respektive fryst Pitch. Behåll befintlig symbol.

## Vad fungerade i proven?

- **287 av 287 utvalda testfall** gick igenom med 4 405 088 kontroller. Det nya diagnosprovet är separat. De tre avvikelserna ovan framgick först av de nya jämförelserna.
- **128 ljudjämförelser** mellan Freeze och den omvandling som Save as Phrase använder. Repeat, Existing, Scale och Thin provades med 32 kombinationer vardera. Vid 8 kHz gav block om 117 och 512 ljudramar identiska värden. Den största skillnaden mellan fryst läge och kopia var cirka 0,0000011, inom den befintliga toleransen 0,00002. I provet med ärvda värden lät de också lika, men radtexten var missvisande i båda.
- **Nio sparningar och återöppningar** med 128 steg. Formatet gick från CCT 38 via 39, 40 och 41 till 42 och tillbaka när inställningarna ändrades. De kontrollerade inställningarna, urvalen, Protect, Memory och radvärdena i kopiorna stämde. Alla filer skrevs och lästes med Preview 36. Äldre versioner kan fortfarande inte öppna CCT 42.
- **Chop 128** behöll samma tidsläge efter Cancel vid Bypass och när Velocity tillfälligt drogs till noll.
- **Memory, Healing, Interaction, Age och Drift** ingick i tidigare prov som kördes på nytt. En jämförelse med åtta spår vid 48 kHz gav samma 3 840 000 ljudvärden och 320 avläsningar vid olika blockstorlekar. Fryst minnesnivå och påverkan på mottagande spår stämde efter omvandling och återöppning.
- **Sample Start och Beat** behöll fyra uppmätta utsnitt efter sparning. Vid 150 → 80 → 180 BPM försvann den gamla markören när utsnittet inte längre fick plats och återkom på rätt plats när det fick plats igen.

### Belastning och vad som återstår

Två omgångar med sex körningar om vardera 60 sekunders ljud. Åtta spår, 128 steg, 180 BPM och 48 kHz. Varje buffert om 256 ramar har 5,33 ms på sig. I fyra av sex körningar per omgång ändrades Velocity under uppspelning. I två av dessa flyttades även Beat 1. Belastningsprovet avser Evolve med bland annat Sample Start, Timing, Pitch, Memory och Activity. Den nya Scale-jämförelsen mättes separat.

| Linuxvärd | Omgång 1 | Omgång 2 |
|---|---:|---:|
| Buffertar | 67 500 | 67 500 |
| Tillämpade redigeringar | 7 500 | 7 500 |
| Över tidsbudgeten i väggtid | 13 | 8 |
| Över tidsbudgeten i ljudtrådens CPU-tid | 12 | 6 |
| Registrerade allokeringar och frigöringar under rendering | 0 | 0 |

**Tolkning.** Enstaka tidsöverskridanden är värda att följa upp. De inträffade även utan redigering. Dessa värden kan inte avgöra om en Androidtelefon tappar ljud eller om en viss effekt orsakar det. Mätningen fångar de allokeringsanrop som Linuxprovet bevakar. Ingen mätning av faktisk ljudlatens, batteri eller audioutgång gjordes på telefon.

## När du har tid att testa

Börja med en projektkopia. Testa med egna korta samplingar. I Preview 36 kan felen ovan fortfarande inträffa. Prova samma moment igen efter stabilisering.

- [ ] **Avbryt en frysning.** Välj en återkommande fras med fyra jämna anslag. Sätt Evolve → Velocity på 100 %, Duration på 4 Bars och Recovery på Off. Vid 80 BPM ska det ta 12 sekunder att nå full effekt. Frys efter cirka tre sekunder, vänta tre sekunder, tryck Unfreeze och sedan Cancel. Öppna Evolve igen under uppspelningen. Jämför med ett varv utan frysning.
- [ ] **Två spår.** Använd samma fras från första Chain-raden på T1 och från andra på T2. Låt T2 börja med en annan 16-stegsfras. Kontrollera att skillnaden på en takt finns kvar efter samma sekvens. Spela också med endast Freeze → Cancel som jämförelse.
- [ ] **Vila.** Lägg korta ljud på 01, 05, 09 och 13. Lås 01, 09 och 13 med Protect. Höj Thin till 100 %. Kontrollera 05 med eget respektive ärvt instrument eller volym på 09, om projektet innehåller sådana rader. Jämför även kopian.
- [ ] **Spårbyte.** Om du använder olika kvantisering per spår, växla mellan två spår med samma fras och jämför ~ med vad du hör. Hoppa över detta prov om projektet saknar sådan kvantisering.
- [ ] **Längre spelning.** Kör din vanliga låt, prova Scale och Mutation och ändra en parameter i taget. Anteckna om ett knäpp, ett tappat slag eller en felaktig markering återkommer på samma rad. Spara med nytt namn och öppna igen.

## Underlag och avgränsning

[Diagnosprov](../tools/ambr_stability/review36.cpp) · [Mätvärden](../tools/ambr_stability/preview36_analysis.txt) · [Körinstruktioner](../TESTING.md#evolve-review36) · [Utvecklingsplan](../ROADMAP.md)

Proven använder motorns vanliga anrop med numeriska testdata på Linux. Ingen ny testlåt, Androidversion eller projektkonvertering ingår. Jag har inte testat på emulator eller fysisk hårdvara. Nästa rekommenderade nivå är **Extra High** för att skilja provlyssning från bekräftade tillstånd i ljudtråden och skydda äldre arrangemang.
