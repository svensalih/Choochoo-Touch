# AMBR · Stabiliseringsanalys inför Preview 38a

**Uppföljning.** Rättningarna i Preview 38a och de nya mätningarna finns i [testprotokollet](../TESTING.md#step-38a). Nedan följer den ursprungliga analysen av Preview 38.

**Rekommendation på High.** Rätta de stora tidshoppen efter Print och skydda scrollningen först. Se sedan till att siffrorna i Step Editor beskriver det du faktiskt kan höra. Vänta med nya Evolve-funktioner tills dessa ändringar är provade på telefon.

Analysen gäller **Preview 38**, källkod `972750b2`. Den publicerade APK-filen, projekten och ljudmotorn är oförändrade. Det här är underlag för nästa uppdatering.

## Det viktigaste när du testar Preview 38

- **Efter Print** kan du öppna ett radnummer för att läsa av tiden. Var försiktig med att dra i noter som ligger mer än 250 ms från sin plats vid 80 BPM. Tryck på Cancel om du provar i panelen. Har du redan släppt en not i Phrase kan du använda Menu → Undo.
- **Scrolla helst i Instr eller Volume** när du flyttar dig långt i en fras. Då startar du utanför området där en sidledsrörelse kan ändra tiden.
- **Behåll ms för finjusterade samplenoter.** Om det står 0 ticks kan det ändå finnas ett tidsvärde sparat i millisekunder. Att växla visning bevarar värdet. Att skriva in 0 igen kan radera förskjutningen.

## 1. Ett litet drag kan flytta en not åt fel håll

Vid 80 BPM är ett beat 750 ms. Jag lät Evolve Timing gå i samma riktning med Together och gjorde Print to Phrase över åtta takter. Sedan drog jag noten på steg 119 en tiondel av skärmens bredd i samma riktning som dess förskjutning. Det motsvarar ytterligare 25 ms.

| Sparat i Print | Efter drag åt höger | Tillbaka vid startpunkten |
|---|---|---|
| +187,5 ms | +212,5 ms | +187,5 ms |
| +375 ms | +250 ms | +250 ms |
| +750 ms | +250 ms | +250 ms |

Samma sak hände åt vänster med negativa värden. Vid +375 ms flyttades slaget 125 ms **tidigare** trots att draget gick åt höger. Vid +750 ms blev skillnaden en halv sekund. Siffervyn nekade även återinmatning av 375 och 750 ms. I försöken sparade jag originalet efter att ha kastat utkastet. Alla sex fraser behöll alla 128 tidsvärden vid återöppning.

**Orsak.** `StepEditor::upper` i `tracker/src/touch_step_editor.h` väljer det större av fem ticks och 250 ms. `set` begränsar värdet innan det jämförs med originalet. Evolve tillåter ett helt beat. Vid 80 BPM är det tre gånger så långt. Ett byte av tempo kan dessutom göra ett redan sparat värde större än vad motorn kan spela vid det nya tempot.

**Föreslagen rättning.** Bevara startvärdet exakt när fingret går tillbaka. Ett drag utåt vid den yttersta spelbara gränsen ska stanna där. Ge siffervyn och reglaget samma stöd för långa tider som motorn, med bibehållen finjustering nära mitten. Om ett äldre värde överskrider den aktuella spelgränsen ska det ligga kvar tills användaren väljer att ändra det. Kontrollera båda riktningarna och tempobyten.

## 2. Ett svep kan bli en oavsiktlig ändring

I ett simulerat svep på en yta om 360 × 720 bildpunkter började fingret 12 bildpunkter åt höger på noten. Det slutade 30 bildpunkter åt höger och 240 nedåt från startpunkten. Frasen scrollade noll rader och slaget fick +20,8 ms. Samma beteende uppstod vid 320, 720 och 1 080 bildpunkters bredd.

Åtta vanliga lodräta och diagonala kontrollsvep scrollade utan att skriva. Fyra avbrutna drag lämnade noten orörd och fyra avsiktliga drag flyttade den cirka 50 ms.

**Orsak.** `GridContact::update` i `tracker/src/touch_grid.inc` bestämmer riktningen en gång vid första rörelsen över en liten tröskel. Resten av rörelsen kan därefter bara påverka vald funktion.

**Föreslagen rättning.** Låt scrollning vinna om det första korta sidosteget följs av en tydlig lodrät rörelse innan draget är etablerat. Återställ i så fall tidsutkastet. Behåll riktningen under ett avsiktligt längre sidodrag även om fingret därefter rör sig i höjdled. Låt drag över radnummer fortsätta markera. Avstämning på telefon behövs för att hitta rätt känslighet.

## 3. Millisekunder kan visas utan att höras

Jag mätte anslaget vid 8 000 Hz och 80 BPM med en ensam, kort testsignal. Ett tick var 31,25 ms. Jag jämförde både tidigare och senare anslag med oförändrad uppspelning. Resultaten var desamma med ljudblock på 117 och 250 ramar.

| Ticks per steg | Valt −62,5 ms | Valt +62,5 ms | Valt +2 ticks |
|---|---|---|---|
| 6, normalt | −62,5 ms | +62,5 ms | +62,5 ms |
| 5 | 0 ms | 0 ms | +62,5 ms |
| 7 | 0 ms | 0 ms | +62,5 ms |

Det gäller hur många ticks varje steg använder. En fras med fem steg, Cycle 5 eller en ändring av BPM är separata saker. De här proven ändrar motorns groove direkt. Hur ofta ett sådant projekt förekommer i praktiken är okänt.

**Orsak.** `StepEditor::select` bedömer noten och instrumentet. Spelmotorn kontrollerar även spårets aktuella tillstånd. Bland annat kräver `driftSource` i `chipnomad_lib/playback.cpp` sex ticks för steget. Den utökade schemaläggningen använder samma kontroll.

**Föreslagen rättning.** Samordna bedömningarna. Erbjud fungerande timing i ticks om finjustering saknar stöd. Bevara sparade millisekunder vid läsning och förklara begränsningen i befintlig värderad. Testa även växlande groove, spårhastighet och samma fras på två spår. Dessa fall är ännu inte verifierade.

## 4. Olika tider kan båda se ut som noll

En not på +125 ms visades som +0 ticks efter växling. Vid 80 BPM motsvarar den sammanlagda tiden exakt fyra ticks. En markering med +125 och −62,5 ms visade först Mixed ms och sedan +0 ticks. Rörelsen var kvar vid själva växlingen. När jag skrev in 0 och valde Set gick båda tiderna till noll i utkastet. Cancel återställde båda.

**Orsak.** I ticksläget läser `StepEditor::read` och `mixed` enbart den separat lagrade tickdelen. Det är dokumenterat i spelguiden men gör resultatet svårt att förutse.

**Föreslagen rättning.** Visa total förskjutning även i ticksläget. Behåll Mixed för ett urval med olika tider. Visa en markering för en bråkdel av ett tick och bevara precisionen tills användaren uttryckligen anger ett annat värde. Inga extra permanenta knappar behövs.

## 5. Två nära slag och Cancel

- Med 27,5 ms mellan två korta impulser spelades båda exakt vid önskad tid. Med 12,5 ms mellan dessa impulser i samma tick spelades båda, men det andra slaget kom 10 ms för sent. Det hände vid båda testade blockstorlekarna. Vid samma tick har `dispatchTiming` i `chipnomad_lib/phrase_timing_dispatch.inc` plats för ett anslag per spår. Det här är ett konkret gränsfall, ingen generell minsta tillåten lucka.
- Med +125 ms i ett utkast återställde Cancel före ordinarie slagtid både aktuellt slag och nästa varv. Efter ordinarie slagtid låg det redan schemalagda slaget kvar på sin sena tid. Nästa varv spelade normalt. Ett slag vars tid har passerat kan inte spelas i efterhand på exakt rätt tid.
- Behåll den nuvarande hanteringen av redan schemalagda slag tills en separat lyssningsjämförelse visar att ett annat beteende är bättre. Ändringar av motorns ordning för täta slag behöver egna tester av dubbla och tappade anslag, Swing, Cycle och Drift.

## 6. Prestanda vid redigering

**Åtgärda onödiga projektuppdateringar före större minnesändringar.** När jag öppnade Step Editor och valde Tools utan att redigera något fick jag tio förfrågningar om att uppdatera hela projektet på tio försök. I ett annat prov jämförde jag 20 sekunders uppspelning med och utan 40 sådana uppdateringar. Samtliga 1 920 000 kanalvärden var identiska. Drift, Age och Evolve följdes också åt vid kontrollpunkterna.

### Belastning med åtta spår

Tre körningar på Linux med 48 kHz, stereo och 123 BPM. Varje körning motsvarade fyra minuters ljud efter uppvärmning. Cycle, Drift med länkade spår, Age, Evolve med bland annat Timing, Pitch och Memory samt Interaction var aktiva. Provet växlade mellan en sekund med 60 ändringar av timing för 128 markerade noter och en sekund utan ändringar. Vid varje övergång till vila återställdes projektet.

| Ljudblock | Tid per block | CPU för rendering¹ | Block över tiden² |
|---|---|---|---|
| 128 ramar | 2,67 ms | 5,30–5,77 % | 49 av 67 500 |
| 256 ramar | 5,33 ms | 4,88–5,04 % | 9 av 67 500 |
| 512 ramar | 10,67 ms | 5,06–5,37 % | 5 av 16 875 |

¹ Andel av en lokal processorkärna räknat mot ljudets längd. Värdena anger spannet mellan tre körningar. Det omfattar ljudberäkningen. Skärmritning, Androids ljuddrivrutin och sändarsidan ingår inte.

² Förfluten tid i den virtuella Linuxmiljön. 128 och 512 använde åtta fraser på 128 steg. 256 använde blandade längder på 15–128 steg. Inga slutsatser om optimal telefonbuffert kan dras från jämförelsen. En överskriden tidsram visar en risk för avbrott. Att det faktiskt sprakar på en telefon behöver mätas där.

Vid 256 ramar var medianen på ljudsidan **0,27 ms** för block som tog emot en fras och **0,90–0,95 ms** för en hel projektuppdatering. På sändarsidan var motsvarande tider 0,0011–0,0012 ms och 0,97–1,14 ms. Det finns enstaka stora avvikelser även utan ändring. Vid 128 ramar låg 6 av 90 block med projektuppdatering över tidsbudgeten räknat i CPU-tid, jämfört med 9 av 4 428 block med frasuppdatering. Det är små urval för projektuppdateringar.

**Föreslagen rättning.** Låt en oförändrad panel stängas utan att skicka om hela projektet. Om en förhandsändring nått ljudmotorn måste den återställas även om fingret dragits tillbaka till startvärdet. Behåll full uppdatering när andra projektdelar har ändrats. Mät särskilt första slaget efter Cancel och Done. Kontrollera att två spår med samma fras behåller sina separata tillstånd.

### Minne och stabilitet

- Frasutkastet upptog 11 184 byte på testdatorn. Projektets fasta struktur upptog 12 304 992 byte. Motorn kopierar aktiva rader, så det senare måttet anger inte exakt kopierad mängd per ändring.
- Testprocessens uppmätta fysiska minnesanvändning efter uppvärmning låg runt 148–149 MiB. Skillnaden mellan start och slut inom varje delprov var 0–12 KiB. Det här utesluter varken en långsam läcka eller högre användning med stora egna samplingar.
- Inga avvisade uppdateringar, ofullständiga ljudblock eller ogiltiga ljudvärden. Inga anrop till de övervakade allokerings- och frigöringsfunktionerna under rendering. Mätningen fångar inte alla möjliga specialallokeringar. Spåren hade aktivitet i Age, Evolve och Memory.
- Ingen anledning att ändra ljudbuffert eller sänka kvaliteten enbart utifrån dessa prov.

## 7. Föreslagen ordning för 38a

1. **Bevara noternas timing.** Prova ±187,5, ±375 och ±750 ms, både vid originaltempo och efter ändrat BPM. Vid återgång till startpunkten ska varje värde vara identiskt med originalet. Spara, öppna, ångra och gör om. Kontrollera också steg 128.
2. **Skydda scrollningen.** Lägg till prov för svängda fingerrörelser, avbrutet drag samt avsiktlig finjustering under spelning. Kontrollera att ett svep aldrig skapar en ny not.
3. **Gör värdena begripliga.** Låt Mixed och enhetsbyten spegla hela förskjutningen. Visa tillgänglig precision vid andra hastigheter. Befintliga förskjutningar ska läsas utan att skrivas om.
4. **Minska överföringarna.** Jämför samma belastningsprov igen efter ändringen. Testa först öppna och stäng utan redigering, sedan verklig förhandslyssning, avbrott och bekräftelse.
5. **Lyssna på telefon före nästa funktion.** Använd en egen låt. Börja med en 16-stegsfras, gör Print över åtta takter och ändra enstaka sena och tidiga slag. Prova sedan flera spår med Age och Drift. Lyssna särskilt vid Tools, Done, Cancel och täta anslag. Anteckna telefonmodell, tempo, steg och vad som hördes. Gör detta när det passar.

Rekommenderad nivå för en separat rättningsomgång är **Extra High** eftersom gränssnitt, tidsschemaläggning, Print och ljudtrådens uppdateringar måste fortsätta fungera tillsammans. Förslagen kräver inga nya permanenta knappar.

## Så verifierades analysen

- Linux x86-64 med GCC 14.2.0. Hela sviten i `Makefile.test` gav 1 823 av 1 823 godkända testfall med 144 022 997 kontroller. Stretch och Beads klarade också sina separata livslängdsprov. Sviten innehåller bland annat Print på en delad Chain, Undo och Redo av flera steg och återöppning av en redigerad kopia.
- De nya diagnoserna är separata från sviten. De mäter avvikelser och skriver ut observationer. En lyckad körning betyder att provet kunde slutföras. En känd avvikelse räknas inte som en godkänd funktion.
- Reproducera med `bash tools/ambr_stability/run.sh review38` från projektroten på Linux med CLAP-huvudfilerna på plats. Kör tre gånger utan annan testlast. Provet använder en tillfällig katalog. Pekproven kör appens riktiga beräkningar för dragning och Step Editor med simulerad skärm och skrivgräns. Ljudproven använder motorn direkt med numeriska testsignaler.
- Koden för mätningarna finns i `tools/ambr_stability/preview38_check.inc` och resultaten i `tools/ambr_stability/preview38_analysis.txt`. Ingen ny APK har byggts. Fysisk telefon och Androidemulator har inte använts i analysen.
