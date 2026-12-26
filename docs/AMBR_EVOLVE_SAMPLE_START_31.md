# Preview 31 · Förstudie av Evolve Sample Start

**Rekommendation · Gå vidare efter godkännande.** Låt en markerad not börja på olika ställen i sitt ljud för varje anslag. Sätt två gränser direkt på vågformen, välj ms eller procent och återanvänd de fem rörelserna från Timing och Pitch. Placera allt under befintliga **Phrase → Menu → Evolve → Sample Start**. Behåll neutral start, äldre projekt och den lilla huvudvyn.

**Status · Fristående förstudie av [Preview 30b](https://github.com/svensalih/Choochoo-Touch/tree/180b104a08d2ebe041e27284d599896330e15798).** Appen, projektformatet och APK-versionen är oförändrade. Nedan skiljer vi på befintligt beteende, provad modell och föreslagen integration. Se [användarmodellen](../tools/ambr_start_study/model.html), [mätresultaten](../tools/ambr_start_study/results.txt), [testprotokollet](../TESTING.md#preview-31) och den [första studien inför Preview 19](AMBR_EVOLVE_SAMPLE_START.md).

## Vad du kan höra

Timing flyttar **när** en not slår. Sample Start väljer **var i inspelningen** noten börjar. Noten ligger kvar på sin rad och triggas vid samma tidpunkt. Ett sent startläge kan ändå kännas rytmiskt annorlunda när det första tydliga ljudet i inspelningen försvinner. Det som är kvar fram till slutgränsen blir kortare. Originalfil, tonhöjd, tempo, trim och chopgränser ändras inte av Sample Start.

- **Hi-hat.** Sätt 0–12 ms och Wander på de svaga slagen. Då varierar mängden av det första metalliska anslaget. Lämna huvudslagen utanför markeringen. Börja med 0–3 ms om ljudet nästan bara består av anslaget.
- **Röst eller fältinspelning.** Sätt 5–35 % och Wave. Låt några noter börja på konsonanten och andra en bit in i vokalen. Vid för stora hopp kan hela stavelser försvinna.
- **Flera chops.** Välj Together och 10–30 %. Vid samma tidpunkt följer alla samma andel av sitt eget intervall. Två noter kan peka på samma chop och ändå få skilda starter med Wander. De skriver aldrig över varandras startpunkt.

### Ett hörbart beslut om Min

Min är början av rörelsen. Med 10–30 % börjar ljudet redan vid 10 % och kommer tillbaka dit under Recovery. **Välj Min 0 för att återfå hela anslaget.** Bypass låter dig höra frasen utan den levande Evolve-bearbetningen. En redan sparad fast start i en not finns kvar. Vid Min = Max > 0 står starten still. 0–0 betyder av.

### Ett exempel med två olika långa chops

**Together · 10–30 % · Duration 4 Bars · Recovery 4 Bars**. Tabellen visar två möjliga anslag vid exakt samma tidpunkt. I en verklig fras hämtar varje not värdet när den triggas.

| Förflutna takter | Andel av chop | A · 200 ms | B · 500 ms |
| ---: | ---: | ---: | ---: |
| 0 | 10 % | 20 ms | 50 ms |
| 2 | 20 % | 40 ms | 100 ms |
| 4 | 30 % | 60 ms | 150 ms |
| 6 | 20 % | 40 ms | 100 ms |
| 8 | 10 % | 20 ms | 50 ms |

Om A är vald och du byter till ms blir intervallet 20–60 ms för **båda**. Vid två takter blir då starten 40 ms även i B. Visa vilken rad som ligger till grund för omräkningen. Bevara precisionen vid direkt byte tillbaka i samma region. Ändras en gräns eller byts referens till en annan längd utgår nästa omräkning från den nya inställningen.

## Prova utan att installera

1. Packa upp [studiepaketet](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31-study-zip/AMBR-Preview-31-Forstudie.zip). Öppna **AMBR-Sample-Start.html** i en webbläsare med JavaScript. En del filhanterare visar bara en statisk förhandsvisning.
2. Skissen är tyst. Dra **Förlopp** till två takter. Växla mellan rad 01 och 05. Jämför tiderna ovan, byt enhet på rad 01 och växla tillbaka. Det ljusa strecket är den räknade starten. Handtagen visar gränserna.
3. Prova **Rotate** vid fyra takter. Tryck **Nästa varv**. Lägg märke till vilken rad som når längst. Med **Random** är målen fasta när du drar fram och tillbaka inom varvet. Med **Wander** ändrar varje rad gradvis riktning. **Wave** låter rörelsen passera från rad till rad.
4. Välj gärna ett eget ljud med tydlig början, sänk telefonens volym och jämför **Original** med **Med Start**. Välj **Helt ljud** eller **Två chops** och tryck igen efter en ändring. Varje tryck ger ett anslag. Prova Min 0 och Max 15 ms på slagverk eller 30 % på en längre inspelning. Dra i handtagen eller skriv värden. Nyp för att förstora och dra i bakgrunden för att flytta utsnittet.
5. **Skiss** återställer testljud och intervall. Webbsidan använder upp till 12 sekunder av en egen PCM-WAV, 16/24 bitar, en/två kanaler, 8–192 kHz. Webbläsarens ljudstöd kan vara snävare. Delningen är fast i proportionen 2 till 5. Det sker ingen uppladdning eller lagring. En kort ljudramp dämpar ändarna vid provlyssning. Modellen saknar AMBR:s effekter, schemaläggning, projekt, sparande och koppling till appen.

## Verifierat i Preview 30b

| Del | Iakttagelse i källkoden | Betydelse för Preview 31 |
| --- | --- | --- |
| [Urval och klocka](../chipnomad_lib/phrase_evolve.h#L41) | Valda, nåbara källrader får en rang. En giltig SLI kan välja höga chops. Cycle begränsar källraderna. [Spelarens klocka](../chipnomad_lib/chipnomad_lib.cpp#L247) följer spår och fras. | Återanvänd samma ordning och tidsbas. Ett återkommande steg behåller sitt källindex. Varje fras har sin egen tid på respektive spår. |
| [Dagens fördelning](../chipnomad_lib/phrase_evolve.h#L377) | Första godkända raden får faktor 1, andra 0,25. Övriga får stabila vikter 0,25–1 från rad och frö. Samma rang upprepas. | Behåll detta som Classic för gamla projekt, även efter öppning och nytt sparande. |
| [Nuvarande start](../chipnomad_lib/synth/sample_start.h) | Max 50 ms, högst en fjärdedel av regionen och minst 5 ms kvar om det finns. Sparad start är bas för ett tillägg. | En chop på 500 ms når bara 50 ms vid max. 30 % kräver 150 ms. Det räcker inte att ändra reglagets skala. |
| [Region](../chipnomad_lib/synth/sample_voice.cpp#L355) och [anslag](../chipnomad_lib/synth/sample_voice.cpp#L673) | Samplerrösten räknar fram aktivt fönster efter trim och slice. noteOn flyttar läsaren en gång. | Beräkna lokalt i källans ljudramar. Spelande röster behöver inte söka om när handen rör ett reglage. |
| [Visning](../chipnomad_lib/chipnomad_lib.h#L82) och [avläsning](../chipnomad_lib/chipnomad_lib.cpp#L306) | Last start lagras som ett heltal i tiondels ms plus ett. Vid 6 553,5 ms blir resultatet noll i 16 bitar. Saknar identifiering av rad och chop. | Ett avrundat värde kan hamna på fel vågform. Rapportera faktisk ljudram och anslagets identitet. |
| [Freeze och fast kopia](../chipnomad_lib/phrase_evolve.h#L423) | Kopian använder fryst tid, aktuell Chain-transponering, Slice och samma uppspelningsfönster. Fast start lagras som mikrosekunder. | Återanvänd beräkningen för både redigering och kopia. Längre starter kräver bredare representation. |

### Behåll gränserna för vilka ljud som stöds

Använd samma kontroll både vid val och vid anslag. Först vanliga framåtriktade engångsljud och chops med explicit not, instrument och volym, data, normal hastighet och giltiga gränser. Behåll stödet för en explicit giltig Slice inklusive nummer 128. Testa även SLI 0 efter byte tillbaka till en lägre chop. Loop, granular, stretch, reverse, tabeller, instrumentmodulation, andra rad-FX och syntar ligger utanför denna första utökning. Visa kort orsak bara när det behövs, exempelvis **Speed must be 100%**.

[Kontrollen vid anslag](../chipnomad_lib/chipnomad_lib.cpp#L333) skyddar även mot ärvda aktiva effekter, extra röster och annan samtida styrning. Pitch Evolve kan ändra läshastigheten efter valet av start. Ett aktivt Pitch FX (SPT) hindrar dagens startförflyttning. Behåll skillnaden tills kombinationen är prövad. Fördröjda eller avbrutna anslag får en markör först vid verkligt anslag. En vilande rad i Activity ger ingen ny avläsning.

## Provad modell för varje anslag

Ett gemensamt intervall gäller de markerade noterna i frasen. Varje anslag räknas i sin egen region, med egen radidentitet. Det ger individuella starter utan kopierade ljud eller separata inställningssidor per chop. Om samma fras används i två spår kan deras Evolve-klockor stå på olika tid. Samma frö, källrad och klockläge ger samma resultat.

### Rörelser

Använd den befintliga [tidsfunktionen](../chipnomad_lib/phrase_evolve.h#L55). Ett varv består av Duration och Recovery, vardera räknade i takter om 96 transporttick i 4/4. **Recovery Off** håller målet efter Duration. Rotate och Random får då inget nytt varv bara för att frasen loopas. En rad som bara spelas en gång per varv kan träffa samma fas varje gång. Prova längre Duration över flera frasupprepningar om rörelsen verkar stå still.

Sätt `p` till framsteg 0–1 på vägen ut och 1–0 på vägen hem, `t` till `p` ut eller `2−p` hem. Låt `j` vara nollbaserad rang i de `N` valda och spelbara källraderna. `c` är antalet fulla Evolve-varv. `q` är platsen i intervallet 0–1.

| Val | Provad beräkning av q | Musikalisk verkan |
| --- | --- | --- |
| Rotate | `p × (1 − ((j + N − c mod N) mod N)/(N−1))`. En rad får p. | Fördela lägena jämnt. Den största flytten går vidare till nästa rad för varje helt varv. |
| Random | `p × U(rad, frö, c)`, stabilt värde 0–1 | Ett mål per rad och varv. Ut och tillbaka längs samma väg. |
| Wander | `p × wanderDepth(nyckel, t)` | Rör sig sammanhängande mellan reproducerbara delmål. Kan byta riktning även på vägen tillbaka. |
| Wave | `p × (1 − cos(2π × (t/2 − j/N)))/2` | Förskjut en mjuk våg mellan raderna. Alla rader måste inte nå Max. |
| Together | `p` | Gemensamt förlopp. Bra för första lyssningsprovet och för att förstå enheterna. |

[Provet](../tools/ambr_start_study/probe.cpp) använder befintliga hash- och Wander-funktioner. Wander härleder läget ur tiden så att Freeze går att återskapa utan att spela om alla föregående slag. Wander kan gå både upp och ner **inom** sin minskande ram under Recovery. Detta är ett avsiktligt förslag att lyssna på. Om strikt återgång är viktigare bör återfärden spela samma bana baklänges. I studien följer Random en sådan symmetrisk bana.

### Region, stopp och precision

Låt `[first, last)` vara det slutliga källfönstret, `L = last − first`, `R` källans frekvens i Hz. Hoppa över tomma eller ogiltiga regioner. Arbeta i stereoramar eller monoramar med samma tidsmått. Räkna om **båda** gränserna och begränsa dem före interpoleringen.

1. Spara minst `ceil(R/200)` ramar vid slutet, alltså 5 ms, om så mycket finns. Sista möjliga förflyttning är `max(0, L − ceil(R/200))`. För kortare ljud blir förflyttningen noll.
2. Använd redan sparad fast start som golv, begränsad till detta tak. Ett nytt intervall är absolut inom regionen. Två generationer med samma mål ska inte lägga ihop förskjutningarna. **Reset start** frigör golvet för en enskild not.
3. [Modellen](../tools/ambr_start_study/window.h) räknar `round(L × procent/100)` eller `round(R × ms/1000)` med 64-bitars mellanresultat. Lagra gränser i hundradels procent eller mikrosekunder. Begränsa Min och Max var för sig. Visa **Limited** samt den spelbara gränsen om önskemålet blir för stort eller hamnar före golvet.
4. Läs från `first + minRam + round((maxRam − minRam) × q)`. Samma funktion ska ge uppspelning, prognos och fryst kopia. Parametrarna läses vid nästa giltiga anslag. Ingen sökning mitt i en klingande ton.

| Region vid 48 kHz | Dagens tak | 10–30 % i provet |
| ---: | ---: | ---: |
| 4 ms | 0 ms | 0 ms |
| 20 ms | 5 ms | 2–6 ms |
| 80 ms | 20 ms | 8–24 ms |
| 200 ms | 50 ms | 20–60 ms |
| 500 ms | 50 ms | 50–150 ms |
| 12 sekunder | 50 ms | 1,2–3,6 sekunder |

5 ms skyddar regiongränsen. Ett sample som mest innehåller tystnad på slutet kan fortfarande bli tyst. Undvik automatisk flytt till närmaste transient eller nollgenomgång. Det skulle ändra valt värde. Behåll röstens nuvarande korta övergång och bedöm klick i lyssningsprov.

## Föreslagen pekredigering

Bygg vidare på [befintliga Evolve-panelen](../tracker/src/touch_batch.inc#L334). Behåll neutral start och visa Sample Start via **+ Parameter** när den saknas. Öppning för granskning ska vara ofarlig. Första aktiva förslag är **Together, 0–10 ms** för att lätt höra och jämföra. Återanvänd frasens Duration och Recovery, med 4 + 4 takter som exempel. Inga nya permanenta knappar i Phrase.

| Plats i befintliga 15 rader | Innehåll när Sample Start är öppet |
| --- | --- |
| 0–1 | Tillbaka till Evolve. Rad, instrument och chop i fokus. Tryck på raden för att byta bland de valda. |
| 2–5 | Aktiv region. Min ovanför och Max nedanför. Ljusa startstrecket har en egen trekant. Handtagen är åtskilda även vid lika värden. |
| 6–7 | Min och Max med direktinmatning. ms eller %. Visa effektivt värde vid begränsning. |
| 8–9 | De fem rörelserna med text och understruket aktivt val. Äldre fraser visar Classic tills musikern väljer ett nytt läge. |
| 10–11 | Last start eller en tydligt märkt prognos. Gemensam Duration och Recovery nås via Evolve. |
| 12–14 | Befintlig Bypass, Freeze, Apply, Save as Phrase när tillgänglig, Play, Stop och Cancel. |

- Lås fokus på den senast valda godkända raden under redigering så att olika vågformer inte blinkar förbi. Låt handtagen ligga still när andra rader spelar. Vid ändring av källan visas en ny prognos tills ett motsvarande anslag har kommit.
- Reservera minst 24 dp mot gestkanterna och sikta på 48 dp träffytor. Lås dragets riktning och valt handtag från första kontakten. Två fingrar prioriterar zoom. Ett finger utanför handtagen flyttar en inzoomad vågform. Ett tryck på siffran ger ett alternativ till precisionsdragning. Prova höga värden och överlappande handtag på en liten telefon.
- Visa fyra skilda tillstånd med text eller form. **Next** är prognosen, **Last** är senaste spelade start, **Limited** visar ett klippt intervall och **N/A** visar en kort orsak. Last ligger still vid ljudets start. Samplerns befintliga rörliga uppspelningslinje har en annan uppgift.
- Under dragning hörs ändringen vid nästa anslag. **Apply** bekräftar som ett ångersteg. **Cancel** tar bort hela utkastet, även efter Bypass, Freeze, byte av enhet eller fokus. Tillbaka till Evolve behåller utkastet. Håll [utkastet](../tracker/src/touch_batch.h#L97), [jämförelsen](../tracker/src/touch_batch.inc#L52), [markeringarna](../tracker/src/touch_evolve_view.h#L24) och [omritningen](../tracker/src/touch_surface.inc#L703) samstämmiga, även med Activity aktivt.

## Teknisk väg till en uppdatering

### 1. Knyt markören till rätt anslag

Utöka den befintliga väntande begäran i [spelaren](../chipnomad_lib/chipnomad_lib.cpp#L306). Ta med spår, fras, källrad, instrument, korrekt upplöst chop och versionsnummer för uppspelningsfönstret. Låt rösten rapportera regionens första och sista ram samt faktiskt hopp när noteOn verkligen körs. Först då finns ett verifierat Last. Behåll ett löpnummer för att skilja två identiska anslag åt. Rensa väntande metadata vid avbrott, stopp, samplebyte och projektbyte.

Använd befintlig statusöverföring eller en liten, avgränsad kö med en skrivare och en läsare. En ensam senaste avläsning per spår kan annars dölja den låsta raden om flera anslag sker mellan två omritningar. Föredra filtrering för vald rad eller flera små poster per spår. Visa hellre en saknad avläsning än ett värde från föregående region. Skicka enbart värden, aldrig PCM-pekare mellan trådarna. Ingen allokering, låsning, filåtkomst eller vågformsberäkning i ljudtråden. Beräkna vågformens min/max-översikt på visningssidan när region, zoom, bredd eller ljudgeneration ändras.

### 2. Bevara fraser och musikerns val

- **Classic.** Alla befintliga projekt fortsätter med sin gamla fördelning, `startMs`, golv och tak. Låt även en ändring av gammalt Amount vara Classic tills ett nytt mönster uttryckligen väljs. Börja då med Min 0 och tidigare Max i ms. En kort chop kan få större förflyttning i det nya läget. Cancel måste återställa gamla ljudet.
- **Freeze.** Frys exakt Evolve-tid inklusive varv och riktning enligt [befintliga inställningar](../chipnomad_lib/project.h#L528). Alla raders rörelse räknas vid samma frysta tid. Den senast spelade raden kan ha utlösts tidigare än Freeze. Visa därför separat **Frozen** i stället för att kalla en prognos för Last. Apply sparar rörelse, urval, frö och tid med frasen.
- **Save as Phrase.** Använd [befintlig avskiljning av vald förekomst](../tracker/src/touch_evolve_save.h). Beräkna varje nåbar rads fasta avstånd från dess verkliga chopstart vid fryst tid med aktiv Chain-transponering och SLI. Behåll samma instrument, ljudfil och övriga noter. Källfrasen förblir tillgänglig. Kopian saknar levande Evolve. Ett sparat avstånd följer den nya regionens början vid senare trim, begränsat till dess slut. Om ljudfilen byts till en annan samplingsfrekvens ändras tiden som ett visst antal ramar representerar. Föreslå tydlig återställning vid byte av källa och testa beteendet separat.
- **Ångra.** Låt Reset start rensa endast den fasta starten på vald rad. Testa också [radering och kopiering](../tracker/src/touch_tracker.inc#L639), byte av instrument, Undo/Redo, förlängning, förkortning, Duplicate, Save As, autosparande och återöppning.

### 3. Undvik att äldre filer byter ljud

[StepDynamics](../chipnomad_lib/project.h#L471) lagrar en fast start som 16 bitars mikrosekunder. Det räcker till 65,535 ms. [Läsaren](../chipnomad_lib/project_io.cpp#L790) godtar högst 50 000 µs. Att direkt lägga 150 000 µs i 16 bitar skulle ge **18 928 µs**. Följden vore ett annat anslag vid sparande.

Föreslå ett villkorligt **CCT 35** efter genomgång av filformatet. Finns inget nytt aktivt intervall och inga nya fasta ramvärden ska befintligt formatval och befintliga skrivregler gälla. Nya projekt med sådan information behöver en ny läsare. Spara alltid en orörd kopia av äldre testprojekt.

| Område | Rekommendation inför kodändring |
| --- | --- |
| Fras | Nytt läge 1–5, enhet, två heltalsgränser. Läge 0 använder nuvarande representation. Dela befintligt maskfält, frö och tidsförlopp. Uppdatera enabled, jämförelse och alla aktiveringsvillkor, även när startMs är noll. |
| Fast not | Ange värdets enhet uttryckligen. Behåll äldre mikrosekunder. Använd osignerat 32-bitars lokalt ramavstånd för nya kopior. Gör skillnad på korrekt ram 0 och avsaknad av avläsning. |
| Inläsning | Kontrollera [version](../chipnomad_lib/project_io.cpp#L1138), [hit](../chipnomad_lib/project_io.cpp#L790), [Evolve](../chipnomad_lib/project_io.cpp#L1739), slutvalidering och projektimport. Avvisa okända lägen, dubbla representationer, för stora tal, omvända gränser och saknade fält. Skriv aldrig över gamla data vid läsfel. |
| Skrivning | Uppdatera [hit](../chipnomad_lib/project_io.cpp#L2427), [formatval](../chipnomad_lib/project_io.cpp#L2521) och [Evolve](../chipnomad_lib/project_io.cpp#L2703). Välj högsta nödvändiga version efter alla äldre kontroller. Ett tidigt avslut vid exempelvis format 33 får inte dölja ett nytt värde i en senare fras. |

### 4. Minnesprov före val av datalayout

[Fristående storleksprov](../tools/ambr_start_study/layout.cpp). Värden från Clang på Linux och Android NDK 27.2 med målet ARM64, API 26. De båda målen gav samma storlekar. Befintligt Project är 7 421 536 byte. Tabellen gäller föreslagna strukturer för 1 024 fraser med vardera 128 rader. Det är beräknad ökning per projektkopia, inte APK-storlek eller uppmätt minne i en telefon.

| Variant | Dynamik per rad | Hela raden | Fras | Extra per projektkopia |
| --- | ---: | ---: | ---: | ---: |
| Preview 30b | 16 B | 48 B | 6 340 B | – |
| Bredare fält i nuvarande ordning | 20 B | 52 B | 6 864 B | 524 KiB |
| Samlade flaggor och ändrad fältordning | 16 B | 48 B | 6 352 B | 12 KiB |

**Rekommendation.** Prova kompakt representation med namngivna åtkomstfunktioner och storlekskontroller. Gå igenom positionsberoende initiering, särskilt [inläsningen av dynamik](../chipnomad_lib/project_io.cpp#L834), hela kopior, nollställning och ångrahistorik. Fältförflyttningen är bara storleksprövad. Granska den i ett eget steg före integration. Reservera ingen ytterligare PCM-kopia per not.

## Resultat och beslutspunkter

- **Befintlig kod.** Samtliga 177 riktade tester godkända. Där ingår 12 träffar på Sample Start. Detta är ett urval av testsviten.
- **Isolerad provkod.** 32 724 gränsfall och 20 500 förloppsvärden för fem mönster. En temporärt utökad kopia av samplerrösten gav 302 700 överensstämmelser mellan läsposition och beräknad markör i 5 045 regioner. Samma start återkom i samtliga 302 700 simulerade fasta omspelningar. Det är en simulering utan serialisering.
- **Ljudsignal.** 36 enskilda impulser återkom på väntad ram vid normal tonhöjd i både mono och stereo. Detta verifierar position, inte upplevd ljudkvalitet.
- **Webbmodell.** Testad i Chromium i fyra bredder med avstängd nätverksåtkomst, syntetiska pekgester och tysta WAV-buffertar. Skillnaden mellan JavaScript och C++ var högst en källram för modellens två exempellängder. Android ska använda en gemensam beräkning där markör och röst stämmer exakt.
- **Kvar.** Ingen integrerad Android-version, ny projektläsare, emulator, fysisk telefon, lyssningsbedömning eller mätning av batteri, CPU och ljudavbrott. De syntetiska slicegränserna testar uppspelningen av sparade regioner. Själva transientdetekteringen och manuell chopping måste provas i appen.

### Föreslagen arbetsordning efter klartecken

1. Lås referensprov för Classic, kopia, transponering och höga chops. Inför delad fönsterberäkning, exakt mätvärde vid anslag och tester av de fem mönstren.
2. Verifiera kompakt datalayout, versionsval, Freeze, Save as Phrase och öppning av riktiga äldre projekt före nya sparfunktioner. Stoppa integrationen om ljudet ändras eller ett lagrat värde går förlorat.
3. Anslut vågform, gränser och liveutkast i Evolve. Prova användbarhet, synk och belastning enligt [provlistan](../TESTING.md#preview-31). Bygg en separat testversion först efter godkännande.
