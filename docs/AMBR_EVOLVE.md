# Evolve i AMBR 0.3.0 Preview 51

<a id="step-51"></a>

## Byt slag och fortsätt arbeta

Tryck på radnumret bredvid en not i **Phrase**. Dra i ett reglage, tryck på nästa not och fortsätt där. Vid stopp hör du noten när du trycker på den. Under uppspelning fortsätter låten. För att byta tyst kan du trycka på nästa radnummer. En tom notcell lägger till ett nytt slag med valt instrument när en ljudkälla finns. Ett tryck på ett tomt radnummer lägger aldrig till en not.

Om siffervyn är öppen hamnar ett giltigt värde på den gamla noten när du byter. Back hoppar över inmatningen. Vid Check range behöver du rätta värdet eller välja Back. **Done** bekräftar alla redigerade rader tillsammans. **Cancel** lämnar originalet kvar. **Menu → Undo** ångrar hela den bekräftade redigeringen.

### Timing i Beats

Vid normal spårhastighet motsvarar ett beat fyra steg. Prova att flytta en hi-hat på 03 medan en kick håller pulsen på 01 och 05. Tryck på tidsvärdet och välj **1/8** följt av **Set**. Du hör nu hi-haten halvvägs från 03 mot 04. Välj 1/8 igen och tryck **+/-** före Set för att flytta den lika långt mot 02. Noten syns hela tiden på 03.

| Timing | Vid 80 BPM | Vid 160 BPM |
|---|---|---|
| −1/16 Beat | 46,88 ms tidigare | 23,44 ms tidigare |
| +1/8 Beat | 93,75 ms senare | 46,88 ms senare |
| +1/4 Beat | 187,50 ms senare | 93,75 ms senare |

Dra åt vänster för tidigare och åt höger för senare. Mitten är noll. För finjustering kan du skriva exempelvis `0.035` Beat. Ett nytt Beat-värde följer tempot. Ett sparat ms-värde ligger kvar i tid även när du visar det i Beats. Att bara byta visningsenhet ändrar inget. Använd Save As när du provar Beats i äldre projekt.

### Reverb och Delay

Ställ in rumsklang och eko i Mixer. I Step Editor styr du hur mycket av just det slaget som skickas till respektive effekt. **Track** använder spårets värde. **0 %** gör sändningen tyst på den valda noten även om andra slag har eko. Dubbeltryck på namnet Reverb eller Delay för att återgå till Track. När FX full visas måste du frigöra en effektplats i Phrase innan du kan lägga till sändningen.

### Apply to Phrase stannar i Evolve

Öppna **Phrase → Menu → Evolve** och justera en parameter. Tryck **Apply to Phrase**. När du ser **Applied** kan du fortsätta direkt med samma reglage. Vid delad fras, ny markering eller ändrad projekttonart visar knappen vad som berörs. Du kan trycka Apply flera gånger under uppspelning.

- **Done** tar dig till Phrase när alla ändringar har bekräftats.
- Om du gör en ny ändring visas **Cancel**. Då försvinner bara det som ändrats sedan senaste Apply. Före första Apply återgår du till hur frasen var när du öppnade Evolve.
- För att behålla en viss tidpunkt använder du **Freeze → Apply**. För en egen kopia använder du **Save as Phrase** eller **Print to Phrase**. Ett vanligt Apply behåller Evolve-inställningarna i samma fras. Spara projektet med **Song → Save**.

[Telefonprov för Preview 51](AMBR-Preview-51-Testlista.html)

<a id="connect-live-42"></a>

## Connect · låt en extraton leda mot nästa skrivna ton

Använd **Connect** för ett stämt ljud med en tydlig ton. Near väljer utifrån den förra tonen. Connect tar även hänsyn till nästa ton i markeringen. Fill och Euclid väljer fortfarande stegen.

### Prova med en baston

1. Ladda en kort sampling av A2. Ange **Root Note A2** i Instr om ljudet faktiskt är A2. Använd neutral stämning, Speed 100 %, ingen loop, stretch, Table eller rad-FX. Välj ett spår utan transponering.
2. Skriv **C4 på 01**, **D#4 på 05**, **C4 på 09** och **G4 på 13** med samma instrument och Volume 100 i en 16-stegsfras. C4 spelar filen i originaltonhöjd. Med ljudet ovan hörs A2, C3, A2 och E3. Låt hela frasen gå runt.
3. Öppna **Phrase → Menu → Evolve → + Parameter → + Activity → Fill**. Välj **+4 hits**, **Ghost Off**, **Current**, **Duration 1 Bar** och **Recovery Off**. Har du redan Fill, tryck på namnet för att visa inställningarna.
4. Välj **Scale**. På tonartsraden väljer du **This Phrase → A → Minor**. Gå tillbaka med **< Scale**. Välj **±5** och **Connect**. Lyssna från andra varvet. Växla mellan Near och Connect under uppspelning. Ibland väljer de samma ton.
5. Tryck **Steps >** vid förloppsraden. Tryck på ett extraslag för att se varför just den tonen valdes. **01>05** betyder att steg 01 ger ljudet och steg 05 är målet. Dina egna noter ligger kvar. **Apply** sparar valet. **Cancel** tar tillbaka det du hade när du öppnade Evolve.

| Steg | Vad du ser i exemplet | Vad som händer |
|---|---|---|
| 03 | B2 · Pass to C3 | B2 är den enda skaltonen mellan A2 och C3. |
| 07 | B2 · Pass to A2 | Från C3 går du ned genom B2 till A2. |
| 11 | B2 · Toward E3 | Första skalsteget går mot E3. Det finns fler toner på vägen. |
| 15 | Near: no target | Inget skrivet mål före frasens slut. Connect gissar inte vilken fras som följer. |

Mellan två lika toner anger **Neighbour** att Near redan ger en grannton. Vid intilliggande toner, flera planerade extraslag i samma mellanrum, instrumentbyte, avbruten markering, Cycle-gräns eller aktiv Evolve Pitch används Near. Vid **Near: many hits** kan du sänka Fill eller markera en kortare del. Hela planens längd vid full täthet avgör valet även under uppbyggnad och återgång.

**Mutation** måste vara av för att välja Connect. Välj Near eller Wide för att använda Mutation igen. **Relative** och Connect ersätter varandra. Välj Relative för chops. Saknas en giltig skala, känd grundton eller tillåten extraton kan Scale lämna steget tyst. **Freeze** låser läget. **Print to Phrase** skriver det spelade intervallet på steget tillsammans med källnoten.

Spara en kopia med **Save As**. Projekt som använder Connect kräver CCT 45. [Testlista för telefon](AMBR-Preview-42-Testlista.html)

<a id="accent-live-41"></a>

## Accent · ge samma rytm olika betoning

Prova en kort hi-hat på **01, 03, 05, 07, 09, 11, 13, 15** i en 16-stegsfras. Använd samma volym på alla åtta slagen. Låt en kick ligga kvar på ett annat spår.

1. Öppna **Phrase → Menu → Evolve → + Parameter → + Velocity → Accent >**. Om Velocity redan är aktivt, tryck på namnet. När du har sparat ett accentmönster heter raden **Accent**.
2. Sätt **Duration 1 Bar** och **Recovery Off**. Spela två varv med **50 %**. Växla mellan mönstren och jämför med **Bypass**.
3. Välj **Apply** för att behålla variationen i frasen. **Cancel** tar dig tillbaka till det sparade läget. Vill du byta rörelse, välj Rotate, Wander, Random eller Classic där det är tillgängligt.

| Mönster | Behåller sin egen nivå | Så kan du använda det |
|---|---|---|
| Beat | 01, 05, 09, 13 | Markera de fyra pulsslagen. |
| Offbeat | 03, 07, 11, 15 | Ge mer plats åt kicken på pulsen. |
| 3+3+2 | 01, 07, 13 | Räkna åtta hi-hat-slag som tre, tre och två. |

Vid 25, 50 och 100 % dämpas övriga anslag som mest 3, 6 respektive 12 dB. Det är en andel av varje enskilt ljuds nivå. Dina godkända Humanize-skillnader finns kvar. Inga anslag förstärks. **No contrast** betyder att alla tillgängliga slag hamnar i samma grupp. Prova ett annat mönster eller lägg till slag på andra steg. **Recovery** för tillbaka de svagare slagen till ursprunglig styrka.

Mönstret räknas från frasens första steg och upprepas var sextonde steg. En markering som börjar på 06 flyttar alltså inte Beat från 09. Cycle återanvänder källstegens betoningar. Välj korta samples utan loop, stretch, Table eller rad-FX. Ett giltigt Slice-kommando fungerar också. Rader med ärvd volym lämnas utanför.

### När Fill spelar fler slag

Med ett slag på **01**, Fill **Repeat +4**, Euclid **Auto** och **Offbeat** är **11** det första betonade extraslaget. Ljudet kommer från 01. Dämpningen börjar först när 11 ingår i rytmen. Med Ghost 40 % och Accent 50 % behåller 11 sina 40 % och 08 får cirka 20 %. Öppna Fill → **Steps >** och tryck på ett steg. På extraslag avser dB ändringen från Accent och procenttalet den sammanlagda nivån efter Ghost och Accent. Target visar den första toppnivån, Frozen den frysta tidpunkten.

Gör en kopia med **Save As** innan du sparar en äldre låt med Accent. Preview 40 kan inte läsa CCT 44. [Testlista för telefon](AMBR-Preview-41-Testlista.html)

<a id="euclid-40"></a>

## Euclid · sprid extraslag i Fill

**När passar det?** Du har en stadig kick och vill att en hi-hat gradvis går från ett slag till fem jämnt spridda slag under samma takt. Behåll kicken på sitt spår. Lägg ett kort ljud på rad 01 i en egen 16-stegsfras på ett annat spår. Inaktivera Cycle under första försöket.

1. Öppna **Phrase → Menu → Evolve → + Parameter → + Activity → Fill**. Med ett användbart slag kan Fill öppnas direkt. Välj **Repeat**. Dra värdet vid Fill till **+4 hits**. Stäng av Ghost för att höra alla slag lika starkt. Sätt **Duration 1 Bar** och **Recovery Off**.
2. Tryck **Play**, vänta ett varv och öppna **Rhythm >** bredvid Ghost. Växla mellan **Current** och **Euclid**. Current väljer mitt i de största luckorna. Euclid försöker dela hela varvet jämnt mellan dina egna slag och extraslagen tillsammans.
3. Välj **Euclid** med **Rotation Auto** och öppna **Steps >**. Tryck på ett plus för att se var ljudet kommer ifrån. **Order 1/4** betyder första extraslaget på väg mot fyra. Tryck **< Fill** för att gå tillbaka.

| Val | Egna slag | Extraslag vid full verkan |
|---|---|---|
| Current | 01 | 03, 05, 09, 13 |
| Euclid · Auto | 01 | 05, 08, 11, 14 |
| Euclid · Rotation 1 | 01 | 06, 09, 12, 15 |

**Rotation** flyttar mönstret som AMBR försöker fylla. Dina egna slag ligger kvar. Dra längst åt vänster på reglaget för Auto. Första siffervärdet är manuell 0. Auto väljer den rotation som träffar flest möjliga steg. Vid lika resultat väljs lägsta siffran. En egen rotation går före den automatiska bedömningen. Några lägen kan därför låta likadant om många steg redan är upptagna.

| Text | Vad du hör vid full verkan |
|---|---|
| Exact R0 | Det jämna mönstret passar utan att flyttas. R anger vald rotation i steg. |
| Adapted | AMBR behåller egna slag och fyller tillåtna luckor. Fyra slag på 01, 05, 09 och 13 med +1 och Auto får ett extraslag på 11. |
| Kept Current | Auto behöll Current eftersom avstånden blev jämnare. Med två slag på 01 och 02 och +1 tillkommer 09. Välj manuell 0 för att prova 07. |

För en längre rörelse, välj **Duration 4 Bars** och **Recovery 4 Bars**. Med första exemplets Auto kommer extraslagen på 08, 05, 11 och 14 i den ordningen. De försvinner i omvänd ordning. Ett nytt värde på Fill eller Rotation väljer ett nytt mål. **Freeze** håller kvar det aktuella läget. **Steps** visar Target eller Frozen. **Cancel** ångrar utkastet, **Apply** sparar inställningen i frasen. För redigerbara noter kan du använda **Print to Phrase**.

**Avgränsning.** Rytmen räknas över hela frasen eller aktiv Cycle. Markeringen begränsar vilka källor och luckor som får användas. Tysta rader med egna data behålls. En lucka behöver en användbar tidigare not i samma sammanhängande del. Repeat, Existing, Scale och Mutation väljer ljud. Scale kan behöva hoppa över en plats om en ton saknas. Öppna Steps för att se orsaken. Swing, Drift och Microtiming kan ändra hur jämna avstånden låter.

**Spara med Save As** när du provar ett äldre projekt. Euclid behöver CCT 43 och Preview 40 eller senare. För att använda det tidigare formatet igen, välj Current i varje fras som använder Euclid och spara en ny kopia.

[Kryssbar testlista](AMBR-Preview-40-Testlista.html)

<a id="fill-steps-39"></a>

## Steps · förstå ett extraslag i Fill

1. Utgå från en fras med egna samplingar och några tomma steg. Öppna **Phrase → Menu → Evolve → + Parameter → + Activity → Fill**. Om ett enda slag kan användas kan Fill öppnas direkt. Om Fill redan är aktivt, tryck på namnet **Fill** för att visa detaljerna.
2. Tryck på **Steps >** vid förloppsraden. Du kan även öppna listan från Scale och Mutation i Fill. Ett plus vid radnumret visar ett extraslag. **Own** är din egen rad. **From** anger vilken skriven rad som ger extraslaget dess ljud.
3. Tryck på raden för att se förklaringen under listan. **Gap 1/4** betyder första platsen som fylls när fyra extraslag byggs upp. **Ghost 40%** betyder 40 procent av källans inmatade nivå. Vid Scale visas intervall i cent och, när det går att avgöra, tonnamn. Relative visar en förflyttning i förhållande till ljudet.
4. Dra upp och ned för att läsa längre fraser. Du kan använda **Play** och **Stop** utan att lämna listan. **< Fill** tar dig tillbaka till samma detalj och lämnar utkastet orört. Använd Apply eller Cancel som vanligt när du är färdig i Evolve.

**Target** visar beräkningen vid första fulla läget. Exempelvis betyder +3/4 att tre av fyra begärda extraslag är möjliga. Den förhandsvisade placeringen följer hela tiden samma mål, även om Mutation sedan byter ljud. För att se ett läge du vill behålla, gå tillbaka och tryck **Freeze** under spelning. Öppna Steps igen. **Frozen** använder fryst tid. **Waiting** betyder att ett möjligt extraslag ännu inte är aktivt vid den tidpunkten.

**Ett praktiskt exempel.** Skriv fyra olika chops på 01, 05, 09 och 13. Välj +4 hits och Repeat. Rad 03 får ljudet från 01. Välj Existing så kan 03 i stället låna från till exempel 05. Den valda källan visas även när den ligger senare i frasen. Vid Cycle visas källraderna. Gå till en paus med egen timing för att se varför Fill låter den vara.

[Testlista för telefon](AMBR-Preview-39-Testlista.html)

<a id="step-38"></a>

## Step Editor i Phrase

### Se och flytta ett slag

Punkten under noten visar dess tidsförskjutning. Mittstrecket är den ordinarie tidpunkten. Till vänster betyder tidigare (−), till höger senare (+). Ett rakt slag saknar punkt. Vid stora avstånd komprimeras skalan. Läs det exakta värdet genom att trycka på radnumret.

Dra i sidled från en not eller chop i den vanliga Phrase-vyn och släpp när värdet i rubriken känns rätt. En femtedel av skärmens bredd motsvarar ungefär 50 ms på vanliga samplenoter. En lodrät rörelse scrollar. Börja ett avsiktligt sidodrag med drygt en tjugondel av skärmens bredd. Du kan sedan dra tillbaka för att finjustera. Ett kort sidosteg innan du scrollar ska inte flytta slaget. Använd Menu → Undo för att ångra ett avslutat drag.

Vid aktiv Evolve visar punkten den beräknade variationen. Tecknet ~ visar en påverkad rad och x ett vilande slag. En stjärna vid radnumret kan ange sparad finjustering av styrka, tonhöjd, startpunkt eller ljudområde. I editorn ser du grundvärdena som Evolve utgår från. Gör Print to Phrase för att ändra en viss upprepning separat. Swing och Drift tillkommer vid uppspelning.

### Redigera med precision

1. Tryck på radnumret bredvid en not. Starta Play. Dra på reglaget i mitten och lyssna på nästa slag. Tryck på värdet till höger för att ange siffror, följt av Set. Back tar dig ur siffervyn.
2. **Timing** anger när slaget börjar. Tryck på ordet Timing för att växla mellan Beats, ms och ticks på kompatibla samplingar. Alla visar hela förskjutningen. Vid 80 BPM är 125 ms exakt 4 ticks. För 12,5 ms står det `~+0.40 t`. Tecknet ~ betyder ungefär. Att bara växla enhet bevarar precisionen. Vänta ett ögonblick före nästa tryck på Timing eftersom dubbeltryck nollställer värdet.
3. **Velocity** ändrar samma värde som Volume i Phrase (0–127). **Pitch** finjusterar ljudet efter chopvalet. 100 ct är en halvton. **Start** hoppar fram i ljudet från det valda ljudområdets början. Det bevarar originalfilen och chopgränserna.
4. Dubbeltryck på ett parameternamn för noll eller 100 för Velocity. Byt rad genom att trycka på ett annat radnummer. Done sparar alla ändringar tillsammans. Cancel kastar hela utkastet. Tools visas när det saknas obekräftade ändringar och leder till Copy, Paste, Delete step, Humanize och de äldre verktygen. Tomma rader öppnar dem direkt.
5. För flera slag, dra över radnumren i Phrase och välj Edit. Mixed betyder att slagen har olika värden. Ett nytt värde ersätter just den parametern på alla kompatibla slag. En siffra vid ett parameternamn anger hur många slag som stöder den om urvalet är blandat. Pauser och Rest lämnas ifred. Ett enda Undo återställer hela redigeringen.

### Långa tider och andra spårhastigheter

- Vid 80 BPM når ms-reglaget ett helt beat åt vardera hållet, alltså ±750 ms. Mitten ger extra plats för ±100 ms. Vid höga tempon är gränsen minst 250 ms inom appens normala tempoområde. Tryck på siffran för att se intervallet vid aktuellt tempo.
- **Beyond playback limit** betyder att en sparad tid ligger utanför vad som ryms vid aktuellt tempo. Tiden ligger kvar när du tittar på den. Dra noten tillbaka i små steg eller ange en ny tid. Om du ångrar dig innan du släpper noten kan du dra tillbaka till startpunkten.
- **Mixed** visas så länge de valda slagen skiljer sig i tid, även om båda skulle avrundas till samma hela tick. Ange ett nytt värde för att ge alla samma tid. Tryck Cancel för att återställa varje slag.
- **Track timing: ticks only** betyder att spårets aktuella inställningar begränsar timing. I exempelvis ett groove med fem eller sju ticks per steg kan du skriva in hela ticks. **stored** visar en sparad tid som kan vara ohörbar här. Anger du ett nytt tickvärde ersätter du hela förskjutningen. **Speed: timing inactive** visas när ett hastighetskommando på spåret hindrar timing. Lyssna vid normal spårhastighet.
- Hela ticks från −5 till +5 kan sparas i det vanliga tickfältet. På kompatibla samplingar sparas större värden som en tid i mikrosekunder vid aktuellt BPM. De följer då inte automatiskt framtida tempobyten. När samma tid anges på nytt bevaras den ursprungliga uppdelningen på kompatibla slag.

**Exempel.** Efter Print med 4 Bars kan en hihat på steg 03 återkomma på 19, 35 och 51. Tryck på 35, växla till ms och ange −12,375 ms som `12.375` och `+/-`, välj Set, ändra Velocity till 72 och tryck Done. Bara det slaget flyttas och blir svagare. Övriga inställningar på 35 och de tre andra slagen behålls.

<a id="print-37"></a>

## Print to Phrase

Använd Print när du vill göra om ett förlopp till vanliga redigerbara steg. Exempelvis kan en takt med hihats utvecklas under fyra takter. Då får du 64 steg att arbeta med. Slaget på 03 återkommer på 19, 35 och 51. Varje förekomst kan få sin egen styrka och förskjutning.

1. Öppna en fras från en plats i Chain. Prova först med korta samplingar eller chops med egna instrumentnummer och angiven volym. Tryck **Stop**.
2. Välj **Phrase → Menu → Evolve → + Parameter**. Prova **Velocity** på 85 % med **Wander**. Lägg till **Timing**, välj **Wave**, **Both** och cirka 45 ms. Välj **Duration 2 Bars** och **Recovery 2 Bars**. Stäng parameterns detaljvy genom att trycka på namnet om du behöver se hela listan.
3. Låt **Bypass** och **Freeze** vara av. Tryck **Print to Phrase**. Välj **1 Bar**, **2 Bars**, **4 Bars** eller **8 Bars**. Längden blir 16, 32, 64 eller 128 steg. Fyra takter tar ungefär 12 sekunder vid 80 BPM i normal hastighet.
4. Från stopp spelar Print den valda frasen i en egen loop. Om låten redan spelar visas **Waiting for bar** till nästa hela takt på spåret. Loopa samma fras med samma transponering under tagningen. Ett tidigt slag kan göra att ytterligare en takt behöver passera. Sena slag kan göra att räknaren väntar kort på sista steget.
5. Kontrollera vilken rad i Chain som ska få den nya frasen och hur längden ändras. **Use new Phrase** kopplar in kopian på den platsen och öppnar den i Phrase. En längre fras gör att nästa rad på spåret börjar senare. Andra platser som använder originalet behåller sina referenser. Om samma Chain används på flera platser skapas en egen Chain för den valda platsen.
6. **Cancel** i Print lämnar kopplingen orörd och återgår till Evolve. Ett avbrutet försök kan göras om från stopp. Efter bekräftelsen kan **Undo** återställa kopplingen i ett steg. Använd **Save As** för ett nytt projektnamn.

**Vad händer med Evolve?** Print kan fånga en förhandslyssning utan Apply. Originalfrasen behåller sina senast bekräftade inställningar. Vill du också behålla det nya receptet i originalet, välj Apply och öppna Evolve igen innan du gör Print. Kopian har Evolve av. Alla steg ingår, även om enbart några av dem är markerade för Evolve.

| Det du vill behålla | Välj |
|---|---|
| Ett läge som du redan har hittat | Freeze → Save as Phrase |
| Kommande variationer under flera takter | Print to Phrase |
| Hela den hörbara ljudbilden inklusive spåreffekter | Resampling |

**Det som följer med.** Print sparar anslag, deras redigerbara nivåer och mikroförskjutningar, pitch, start eller valt ljudområde, vilande slag och genererade Fill-slag med till exempel Ghost Notes, Scale och Mutation. Memory kan lämna olika styrka per slag. Cycle skrivs ut som enskilda steg. Ett sparat ljudområde eller pitchvärde kan ligga på steget medan notnamnet är kvar. Samma instrument används, så byte av sampling eller instrumentinställningar kan även ändra kopians ljud.

**Gränser.** En takt motsvarar 16 steg på valt spår. Print fångar nya händelser och kan inte hämta de nyss spelade takterna i efterhand. Drift, Interaction, Age och mixerbehandling är fortfarande separata. Snabba förflyttningar över kopians start eller slut kan möta andra toner än i originalet. Print är avsett för fristående sampleslag och chops. Vid **Use clean sample hits**, prova en fras utan ärvda värden, loop, stretch, aktiva Tables, modulation och andra radkommandon än giltigt Slice eller Pitch. Vid **Loop the same phrase**, gå tillbaka till Evolve, stoppa låten och gör om Print.

[Checklista för telefon](AMBR-Preview-37-Testlista.html)

<a id="evolve-36a"></a>

## Välja vad som ska fortsätta i Preview 36a

Medan frasen spelar kan du prova **Freeze**, vänta ett par slag och trycka **Unfreeze**. Du hör fortsättningen från det frysta läget.

- Tryck **Cancel** för att gå tillbaka till den tid varje spår skulle ha haft om du låtit frasen fortsätta hela tiden. Två spår som började en takt isär behåller avståndet.
- Tryck **Apply** för att fortsätta där provlyssningen är nu. Trycker du Apply medan Freeze är aktivt förblir frasen fryst. Spara sedan låten för att behålla frysningen när projektet öppnas igen.

Om det står **05 plays for next hit** behöver nästa not få instrument eller volym från rad 05. Slaget räknas då som spelat även om Thin hade valt det för vila. Ge nästa not eget instrumentnummer och egen volym om 05 ska kunna vila. Kontrollera även första noten i nästa fras. Vid Cycle kan samma rad spela i en upprepning och vila i en annan. **x** visas när raden vilar genomgående i det visade varvet.

**~** betyder att någon av markeringens parametrar har ändrats. Med enbart Pitch kan samma skrivna not få ~ på ett spår och sakna det på ett annat när spåren kvantiserar olika.

**Activity** kan låta egna anslag vila eller fylla luckor med extraslag. **Velocity** ändrar anslagsstyrkan. **Timing** låter enskilda noter gradvis gå före eller släpa efter. Använd dem var för sig eller tillsammans. De tidsstyrda parametrarna delar Duration och Recovery. Memory räknar spelade och uteblivna anslag per rad. Frasens noter, Volume och Microtiming behåller sina sparade värden. Drift flyttar spårets puls. Evolve låter dig röra enstaka slag i förhållande till den pulsen.

<a id="scale-36"></a>

## Scale · melodiska extraslag

**Börja med en ren ton.** Välj en kort, vanlig sampling i Instr. Ange dess naturliga ton med oktav under **Root Note** eller bekräfta ett rimligt förslag från Auto Detect. C4 spelar normalt filen i originalhastighet. En sampling av A2 låter därför A2 på C4 när instrumentet har neutral stämning.

1. Skriv C4 på 01, 05, 09 och 13 i en tom 16-stegsfras. Sätt instrument och Volume 100 på varje skriven rad. Använd Speed 100 %, ingen loop, stretch, Table eller FX. Låt samma fras återkomma.
2. Öppna **Phrase → Menu → Evolve → + Parameter → + Activity → Fill**. Om Fill redan är aktivt, tryck på namnet. Välj +4 hits, Ghost Notes Off, Duration 1 Bar och Recovery Off - hold för en tydlig jämförelse. Vid ett enda användbart anslag öppnas Fill direkt när du lägger till Activity.
3. Välj **Scale**. Tryck på tonartsraden. Använd **This Phrase** för att bara ändra denna fras. Välj **A** och **Minor** om ljudets grundton är A. Tryck **< Scale**. Projektets gemensamma tonart finns under Project Key. Inherit följer den igen. Free har inga aktiva skaltoner. Project Key och This Phrase används även av Evolve Pitch när den följer en skala.
4. Välj **+/-5** och **Near**. Spela upp. Vid 80 BPM hörs alla extraslag efter tre sekunder. På 03, 07, 11 och 15 hör du exempelvis B2 och G2. Tryck **Wide** under uppspelning. Med samma exempel hörs nu D3 och E2. Ordningen kan variera mellan fraser. De fyra egna tonerna ligger kvar. Statusen visar första extraslaget i prioritetsordning, ton och avstånd i cent. 100 cent är en halvton.
5. Ändra gränsen till ±2, ±5, ±7 eller ±12 halvtoner. Den räknas från föregående skrivna ton för varje lucka. Near börjar nära och Wide långt bort. Vid en snäv skala kan de ge samma resultat. Tomma luckor utan ny möjlig ton får vila. Öka omfånget eller lägg till toner i Custom.
6. Tryck **Mutation Off** om du vill att extraslagen gradvis ska byta ton. Amount, Every och Return fungerar som i [Mutation](#mutation-35). Ett val behöver minst två toner. **< Mutation** tar dig tillbaka. **< Fill** visar Ghost Notes och inställningar för rytmen. Tryck på Scale igen för att öppna tonvalen.
7. **Apply** bekräftar och **Cancel** återställer. **Freeze → Save as Phrase** skriver en kopia på aktuell plats i Chain. Notrutan visar källnoten eller chopnumret. Intervallet ligger separat på steget och kan tas bort med Reset pitch. Spela upp kopian där den skapades för samma transponering.

**Chops och okända ljud.** Välj en skala och tryck på **Relative**. Understrykningen visar när läget är på. Near eller Wide är fortfarande valt. AMBR behåller samma chop och flyttar tonhöjden med skalans intervall från ljudet i den delen. Grundtonsfältet i tonartsväljaren påverkar inte dessa relativa avstånd. Tryck på Relative igen för att följa en absolut tonart. Utan Relative måste vanliga samplingar ha känd Root Note och chops hoppas över. Ange saknade grundtoner under Instr innan du öppnar utkastet, eller använd Relative. Sample Key för ett musikstycke ersätter inte en enskild grundton.

**Spara med nytt namn.** Projekt med Scale använder CCT 42. Behåll originalet med Save As om du också använder Preview 35.

<a id="mutation-35"></a>

## Mutation · låt extraslagen byta ljud

Med **Fill → Existing** kan du låta ett eller flera extraslag i taget hämta ett annat ljud ur frasen. Dina skrivna slag och placeringen av extraslagen ligger kvar. Börja med en stadig kick på ett spår och tre olika korta chops i samma instrument på ett annat spår.

1. Skriv **01 A · 05 B · 09 C · 13 A** i en 16-stegsfras. A, B och C är dina tre chops. Välj Volume 100 på alla fyra och 80 BPM. Stäng av Cycle. Låt samma fras återkomma.
2. Välj **Phrase → Menu → Evolve → + Parameter → + Activity → Fill → Existing**. Om Fill redan är aktivt, tryck på namnet. Ställ in +4 hits, Ghost Notes Off, Duration 4 Bars och Recovery Off - hold.
3. Tryck på **Mutation Off**. Det aktiverar rörelsen och visar inställningarna. Börja med **Amount 1 of 4**, **Every 2 Bars**, **Return 50 %**. Du kan ändra under uppspelning och lyssna före Apply.
4. För att höra hela förloppet från början, tryck Stop och Play. Efter fyra takter, vid 12 sekunder, är alla fyra extraslag med. Takt 5 och 6 har samma ljudval som Existing. Vid 18 sekunder börjar takt 7. Nu byter steg 03 ljud. Vid 24 sekunder börjar takt 9 och 07 byter ljud. Steg 03 har kvar sitt nya ljud även när Chain börjar om.
5. Tryck på **< Mutation** för att gå tillbaka till Fill. Prova Ghost Notes för svagare extraslag. **Turn off** stänger av Mutation och lämnar Existing kvar. Byter du till Repeat kan du växla tillbaka i samma utkast. Bypass jämför med grundfrasen. Cancel lämnar utkastet. Apply bekräftar inställningarna.

**Amount** visar antalet ljudbyten av antalet möjliga. Varje valbar lucka får sin tur i radordning. **Every** anger antalet takter mellan byten, mätt i aktiv tid för frasen på spåret. Första bytet kommer ett helt intervall efter uppbyggnaden. En annan fras pausar den förstas klocka. Samma fras på två spår kan ha kommit olika långt. Vid ändring av reglagen räknas variationen från den aktiva speltiden.

**Return** anger hur ofta ett ljud som redan har ändrats återgår till det första ljudet från Existing. När det kommit tillbaka ska det byta igen nästa egen tur. Texten under reglaget visar andelen återgångar av alla egna turer.

| Return | Återgångar per extraslag |
|---|---|
| 0 % | Fortsätter bland de andra ljuden |
| 25 % | 1 av 5 turer |
| 50 % | 1 av 3 turer |
| 75 % | 3 av 7 turer |
| 100 % | 1 av 2 turer |

Om två ljud kan väljas växlar de alltid. Return visas bara om minst en lucka har tre eller fler möjliga ljud. Har en lucka ett enda tillåtet ljud ligger det kvar. Om Mutation saknas, prova flera olika korta chops med explicit instrument och volym, markera både ljud och luckor och höj Fill. **Recovery** tar bort och återför extraslag. Ett ljud kan därför bytas medan slaget är tyst.

**Spara.** Freeze håller samma tid för den delade frasen. Save as Phrase skriver en fryst variation i en ny, redigerbar fras på din aktuella plats i Chain. För att spara ett förlopp över flera takter som ljud, använd resampling. Projekt med Mutation använder CCT 41. Behåll originalet med **Save As** för att kunna öppna det i Preview 34.

<a id="existing-34"></a>

## Fill med Existing

**Vill du ha samma rytm med andra ljud?** Repeat lägger in en repris av närmast föregående skrivna slag. Existing lånar ljud bland de skrivna slagen i markeringen, även från steg som kommer senare. Placeringen och antalet extraslag följer samma regler i båda lägena.

1. Använd tre korta, tydligt olika chops ur ett instrument. Kalla dem A, B och C. Skriv **A på 01, B på 05, C på 09 och A på 13**. Ange instrument och Volume 100 på alla fyra. Börja med 16 steg, 80 BPM, Speed 100 % och Cycle av.
2. Öppna **Phrase → Menu → Evolve → + Parameter → + Activity → Fill**. Om Activity redan finns, tryck på namnet. Välj **+4 hits**, **Ghost Notes Off**, **Duration 1 Bar** och **Recovery Off - hold**. Starta uppspelningen och vänta en takt.
3. Med **Repeat** hör du A A B B C C A A. Tryck på **Existing** under uppspelning. På **03, 07, 11 och 15** lånar extraslagen ljud ur frasen. Ett möjligt resultat är A B B C C A A B. Vilket ljud som hamnar var beror på frasens frö och innehåll. Lyssna några varv. Valen ska ligga kvar.
4. Slå på **Ghost Notes** för svagare extraslag. Minska antalet och höj det igen. Samma lucka får tillbaka samma ljud. Välj **Apply** för att behålla förloppet. **Freeze → Save as Phrase** ger i stället en ny fras där du kan redigera varje slag.

**Vilka ljud får vara med?** Existing försöker ge varje kombination av instrument och ton eller chop lika många extraslag. En volymändring skapar ingen ny ljudkälla. Vid lika antal prioriteras ett annat ljud än Repeat. Markeringens gränser och oanvändbara rader delar upp urvalet. Om nästa rad kan ärva instrument, volym eller Slice begränsas bytet. Det gäller även i slutet av frasen. Därför kan vissa slag bli samma i båda lägena.

**Repeat only** betyder att inget ljudbyte är möjligt. Prova två olika chops och en helt tom rad mellan dem. **Try +N to vary** visar hur många extraslag som behövs för första skillnaden. Källkrav, nivåer och sparande beskrivs nedan.

<a id="fill-33"></a>

## Från fyra hi-hats till åtta

Börja med en 16-stegsfras vid 80 BPM. Stäng av Cycle. Skriv en kort hi-hat på **01, 05, 09 och 13** med samma instrument och Volume 100 på varje rad. Låt övriga rader vara tomma.

1. Öppna **Phrase → Menu → Evolve → + Parameter → + Activity → Fill**. Om Activity redan finns, tryck på namnet och välj Fill. Finns bara en användbar källnot med ledigt utrymme går Activity direkt till Fill.
2. Dra **Fill** till **+4 hits**. **Repeat 4 > 8 hits** betyder fyra egna anslag och åtta vid målet. Repeat hämtar not, instrument och eventuell chop från föregående skrivna slag. Det sker automatiskt.
3. Välj **Duration 1 Bar** och **Recovery Off - hold**. Tryck Stop och Play. Efter tre sekunder har du nått målet. Lyssna på nästa hela takt.

| Steg | 01 | 03 | 05 | 07 | 09 | 11 | 13 | 15 |
|---|---|---|---|---|---|---|---|---|
| Ursprung | Eget | Extra | Eget | Extra | Eget | Extra | Eget | Extra |
| Ghost Notes On | 100 | 15–45 | 100 | 15–45 | 100 | 15–45 | 100 | 15–45 |
| Ghost Notes Off | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 |

**Hur starka blir slagen?** Tryck på Ghost Notes för att jämföra. Med On kan du dra Low och High mellan 1 och 99 %. Värdena gäller källans skrivna styrka. Med 25 % på båda och källa 80 får du 20. Olika gränser ger stabil variation mellan de nya stegen. Samma extra får samma andel i nästa varv. Den skrivna notens egen EQ, Timing, Pitch och Evolve-rörelse kopieras inte.

**Hur får jag variation?** Välj Recovery 1 Bar. På en takt tillkommer slag och på nästa försvinner de igen. Höj till +12 för att vid målet fylla alla luckor i exemplet. De största luckorna fylls först. Now och Target gäller den valda delen inom Cycle i detta ögonblick. Continue kan spela samma källrad flera gånger. Dra till noll och släpp för att ta bort Activity. Thin och Build använder egna slag och har kvar sina skydd när du växlar tillbaka.

**Hur begränsar jag Fill?** Dra över radnumren 09–16 och öppna Evolve i markeringen för att bara fylla andra halvan. Ta med både källnoter och tomma steg. Ett tomt steg före första källan, en rad utanför urvalet, Note Off eller en rad med bara volym, timing eller FX kan inte fyllas. Repeat letar aldrig bakåt över en sådan gräns eller runt frasens slut.

**No gaps?** Kontrollera att en helt tom rad följer direkt efter en laddad samplenot med eget instrument, positiv volym och Speed 100 %. Använd ett engångsljud utan loop, stretch, aktiv Table, modulation eller sparad dynamik. Ett enda giltigt Slice-kommando fungerar, även för chop 128. Andra rad-FX utesluter källan. Ett extra startar om ljudet på samma spår, så en lång ton kan kapas.

**Behålla eller ångra.** Bypass jämför med originalet. Cancel lämnar utkastet. Apply bekräftar inställningarna och de tomma rutorna i grundfrasen förblir tomma. Freeze håller förloppet vid samma tid. Välj Save as Phrase när du vill få egna redigerbara noter i en ny fras på samma plats i Chain. Den ursprungliga frasen finns kvar. Båda använder samma instrument. Använd **Save As** för en separat projektfil. Projekt med enbart Repeat i Fill använder CCT 39. Med Existing utan Mutation sparas projektet som CCT 40. Behåll originalet om du vill kunna öppna det i Preview 33.

<a id="harmony"></a>

## Dela en inspelning när klangen ändras

1. Välj ett ljud i **Sample**. Prova gärna piano eller stråkar med flera ackord. Tryck **Chop → Harmony**. Medan **Analysing...** visas går det att avbryta med **Cancel**.
2. **Strict** letar efter en tydlig övergång mellan två enkla dur- eller mollklanger. **More cuts** reagerar på fler förändringar och kan även dela upp en melodi eller bas. Namnet beskriver hur känsligt läget är. Antalet snitt kan vara detsamma. Båda förslagen beräknas vid öppning.
3. Tryck i en del av vågformen för att höra den. **Loop** upprepar den. **Play** spelar hela det trimmade området. Nyp för att förstora. Dra inre linjer till önskad start. Vid täta snitt, zooma först.
4. Om **Follow beat** visas kan du flytta förslagen högst 50 ms till närmaste hela slag från ljudets första slag. Det är avstängt från början. Vid fel tempo, välj Cancel och Done. Tryck sedan på BPM till höger om namnet i Sample och kontrollera källtempo och första slag. Välj Apply i Sample info och öppna Harmony igen.
5. Varje kombination av analysläge och Follow beat kommer ihåg dina egna dragningar så länge Harmony är öppen. Växla för att jämföra. **Apply** sparar den synliga varianten som vanliga chops för alla fraser med instrumentet. Det stänger av Stretch precis som Beat och Equal. **Undo** i Sample återställer föregående snitt och Stretch i samma session. **Cancel** lämnar dem orörda.

Om inga byten hittas kan du prova det andra läget eller Manual. Apply visas bara vid 2–128 delar. Harmony behöver minst en sekund och högst 60 sekunder inom 16 MiB kopierad PCM. I stereo är gränsen 60 s vid 48 kHz, 43 s vid 96 kHz och 21 s vid 192 kHz. Vid för långt ljud visas längsta tillåtna antal sekunder. Använd Trim för att välja avsnittet. Ändrad trim kan kräva ny kontroll av källans BPM.

Chopnumren följer ljudets ordning. Välj dem som vanligt i Phrase. Harmony ändrar inga tonarter eller toner i frasen. Gamla noter som använder samma instrument kan spela andra delar när du ersätter snitten. Använd Save As för att behålla det gamla arrangemanget.

<a id="beat-chop"></a>

## Från en loop till spelbara delar

1. Öppna **Sample** och välj ett ljud. Tryck på BPM och tonart bredvid namnet om du vill kontrollera tempot och lyssna på första slaget. Rätta vid behov och välj **Apply** i Sample info. Projektets tempo påverkas inte.
2. Välj **Chop → Beat** för en jämnt spelad loop eller **Smart Beat** för en inspelning där anslagen ligger lite före eller efter. Om källtempo saknas öppnas Sample info här. Ange BPM och välj Apply för att återgå direkt till det valda verktyget.
3. Prova **1 Bar**. En takt motsvarar fyra slag. Förslaget väljer den indelning som ger närmast åtta delar efter eventuell upptakt. För åtta hela takter utan upptakt blir det följande.

| Indelning | Antal delar |
| --- | ---: |
| 2 Bars | 4 |
| 1 Bar | 8 |
| 2 Beats | 16 |
| 1 Beat | 32 |
| 1/2 Beat | 64 |
| 1/4 Beat | 128 |

4. Tryck i en del av vågformen för att höra den. Aktivera **Loop** för att höra samma del flera gånger. **Play** spelar hela det trimmade området. Växla mellan Beat och Smart Beat för att jämföra. Nyp för att zooma och dra en inre linje för att finjustera. Byte av indelning eller läge räknar om förslaget och ersätter manuella justeringar i förslaget.
5. **Cancel** behåller de tidigare snitten. **Apply** gör delarna spelbara via instrumentets vanliga chopnummer i Phrase. Det ersätter befintliga snitt på samma instrument och stänger av Stretch precis som Equal. Befintliga noter kan därför spela andra delar. **Undo** återställer tidigare snitt och Stretch i samma redigeringssession. Spara gärna en projektkopia före provet.

En upptakt före det valda första slaget blir **Chop 1**. Sista delen kan bli kortare än en hel takt. Rester på högst 5 ms går in i närmaste del. Hela det trimmade området finns kvar. Vid fler än 128 delar väljer du längre intervall eller trimmar ett kortare område. Vid färre än två delar väljer du kortare intervall.

Smart Beat söker åt båda håll inom högst 40 ms eller en femtedel av närmaste intervall. Den behåller rutnätet vid svaga eller uteblivna anslag. Ett tydligt ljud i närheten kan tillhöra ett annat instrument. Lyssna på resultatet. Stora tempoväxlingar kan kräva manuell justering. När snitten har sparats är de fasta även om du senare ändrar BPM. Evolve Beat har kvar sin egen rytmiska indelning.

## Kom igång

Öppna **Phrase → Menu → Evolve** eller dra över radnumren i Phrase och välj **Evolve**. Tryck **Play**. En ny fras börjar utan aktiv parameter. På en sparad fras ser du dina egna val. Duration och Recovery visas när en tidsstyrd parameter är aktiv. Memory har sin egen Healing.

**Markeringar.** Tomma steg räknas bort. Om exempelvis Velocity visar 6/8 kan den påverka sex av åtta markerade noter. Tryck på namnet för vägledning. Kontrollera Cycle, radens FX och samplets inställningar. En parameter som saknar användbara anslag erbjuds normalt inte i listan.

**Reglage.** Börja på siffran och dra mot en av linjens ändar. Du kan vända vid noll med fingret kvar. Släpp vid noll för att ta bort en parameter. Recovery har läget Off vid noll.

1. Välj **+ Parameter**. Tryck på en ledig parameter för att lägga till den. **Close list** stänger listan utan att lägga till något.
2. Dra åt vänster eller höger på värdet. Lyssna på nästa anslag. Tryck på **namnet** för hjälp och extraval. Tryck igen för att dölja dem.
3. Välj **Remove** vid namnet för att ta bort en parameter ur utkastet. Du kan också dra ned värdet till noll och släppa. **Cancel** tar tillbaka hela den sparade inställningen. **Apply off** stänger av Evolve om du tagit bort alla parametrar.

| Parameter | Startvärde vid tillägg | Funktion eller extraval |
| --- | --- | --- |
| Velocity | 50 % | Rotate, Wander, Random eller Classic |
| Timing | Rotate ±10 ms | Riktning, rörelse, ms eller Beats |
| Pitch | Rotate ±5 st | Riktning, rörelse, tonart och Cents eller Semi |
| Sample Start | 10 ms | Äldre grundläge, Current, All Chops eller Whole Sample |
| Activity | 50 % för Thin eller Build | [Fill och Ghost Notes](#fill-33) · [Thin, Build, sex urval och Protect](#activity-32) |
| Memory | 60 % | Healing 4 turns. Styrkan återkommer efter vila. |

Listan visar bara val som kan läggas till. **Thin och Build** behöver minst två nåbara anslag. **Fill** behöver en godkänd samplenot med en ledig rad efter sig. För **Pitch** och **Sample Start**, börja med ett engångsljud, Speed 100 %, eget instrument och positiv volym på varje vald rad. När alla möjliga parametrar är aktiva försvinner **+ Parameter**. I resten av guiden betyder Off för en sådan parameter att den inte visas. **Duration** och **Recovery** gäller alla tidsstyrda parametrar. De låses vid Freeze.

## Välj hur Velocity rör sig

Öppna **Phrase → Menu → Evolve → + Parameter → Velocity**. Valen visas när du lägger till parametern. Tryck sedan på namnet **Velocity** för att visa eller dölja dem. Växla medan frasen går. Nästa anslag använder ditt val. **Cancel** tar tillbaka det sparade läget.

- **Rotate** flyttar accenter i ordning. Med två lika slag blir det första svagt och det andra starkt. Efter en hel uppgång och återhämtning byter de roller. Prova 50 %, Duration 1 Bar och Recovery 1 Bar.
- **Wander** låter varje not röra sig mjukt i egen takt. En hi-hat kan komma tillbaka medan en annan tonar ned. Prova åtta jämna slag, 65 %, Duration 4 Bars och Recovery 4 Bars.
- **Random** väljer ett nytt mål per not för varje helt förlopp. Med Duration 2 Bars och Recovery 2 Bars får du en ny uppsättning mål var fjärde takt. Stop följt av Play återger samma följd.
- **Classic** bevarar tidigare Velocity i sparade fraser. Valet visas när minst en vanlig rad i urvalet kan använda det eller om ett äldre projekt redan har valt det.

**Recovery Off** håller slutläget även i Wander och Random. Välj en återhämtningstid för fortsatt rörelse. **Freeze** håller den variation du hör. **Activity → Follow Velocity** använder styrkan vid full effekt och behåller samma ordning under återgången.

Använd **Save As** för äldre projekt. När du sparar ett projekt med något av de tre nya lägena krävs Preview 27 eller senare för att öppna det.

## Memory och Healing

Vill du ha en accent när ett ljud kommer tillbaka efter en paus? Lägg samma ljud på två rader i en återkommande fras. Dra över radnumren och välj **Evolve → + Parameter → Memory**. Memory fungerar ensam. En Velocity som du lagt till själv ligger kvar.

- **Memory** är största dämpning, 0–75 %. Dra i värdet. Vid 60 % hör du i tur och ordning 100, 85, 70, 55 och 40 % av nivån om raden spelar varje gång. Därefter ligger den kvar på 40 %. Andra effekter kan också påverka nivån. Volume och samplefilen förblir oförändrade.
- Tryck på namnet **Memory** för att visa **Healing**. Dra till 1, 2, 4, 8 eller 16 turns. Det är hur många missade återkomster som behövs efter maximal dämpning. En rad som spelats färre gånger behöver kortare vila. En regelbunden rad i en fyrataktersfras kan behöva 16 takters vila vid Healing 4. Prova 1 för snabb återkomst.
- **Row 09   70 % left** betyder att rad 09 senast spelade med 70 % av nivån efter enbart Memory. När du drar i Memory ändras reglaget direkt. Procenttalet vid raden ändras först när ett nytt slag spelas. Ett tyst mellanrum mellan två ordinarie slag räknas inte som en missad återkomst. Med Cycle räknas varje gång samma ursprungsrad skulle ha spelats.
- Välj fristående one-shots eller chops med Speed 100 %, eget instrument och positiv Volume. Låt till exempel **Interaction Activity** ibland hoppa över den ena raden. Efter två missade varv vid full dämpning med inställningarna ovan ska den komma tillbaka på 70 %, medan den andra ligger kvar på 40 %. [Prova steg för steg](../TESTING.md).
- **Bypass** låter dig höra nivån utan dämpning medan slagen fortsätter räknas. **Apply** behåller inställningarna, **Cancel** tar tillbaka det sparade läget. Stop → Play börjar om med full styrka om frasen är ofryst.
- **Freeze** tar senast hörda Memory-värde för varje rad på det aktiva spåret. En rad som ännu inte spelat får full styrka. **Apply** sparar den frysta bilden för hela frasen, även dess andra användningar. **Save as Phrase** gör i stället en separat kopia med fasta nivåer. Välj **Unfreeze** för att komma åt Healing och släppa fram rörelsen igen. Under uppspelning fortsätter varje rad från sin frysta nivå första gången den hörs på respektive spår, även om du precis har öppnat projektet.
- **Save As** rekommenderas när du vill behålla en äldre fil. Memory kräver minst Preview 25. Om ett annat spår reagerar på frasen via Interaction ska det reagera likadant efter **Save as Phrase**. Från Preview 25a sparas vid behov en separat styrnivå i kopian. Då krävs Preview 25a eller senare för att öppna projektet (CCT 31). Kopior gjorda i Preview 25 behåller sitt tidigare beteende. Gör en ny kopia från originalet om det andra spåret reagerar fel.

## Sample info

1. Välj en sampling. Tryck på **BPM och tonart** till höger om namnet i **Sample** eller mellan **Root Note** och **Delete** i **Instr**. Gå ur Chop om den vyn är öppen. Tryck på **BPM / Key** om analysen saknar svar. Dm betyder D Minor, D betyder D Major. Symbolen ~ markerar en uppskattning.
2. Prova **Preview** för hela det trimmade ljudet och **Hear beat 1** för det första slaget. Tryck på **Beat 1** för att [flytta ettan direkt på vågformen](#beat-marker). Analysen hittar en puls. Du avgör vilket slag som inleder takten.
3. Tryck på **Source** för att skriva BPM med decimaler. Prova **Half**, **Double** eller **Detect** för en ny analys. Om markeringen är exakt en eller flera hela 4/4-takter kan du ange antalet under **Exact loop**. Då flyttas första slaget till markeringens början.
4. Välj ton och **Major** eller **Minor**. **Clear key** tar bort tonarten i utkastet. Välj **Apply** för att knyta värdena till ljudet i det här instrumentet. **Song → Save** sparar dem i projektet. **Cancel** avbryter. Varken låttempo, projektonart, Root Note eller ljudfil ändras.
5. [Evolve → Sample Start → Whole Sample → Beat](#beat-selection) börjar med källans BPM och första slag. Har du redan sparat ett eget värde i frasen kan du trycka på BPM-raden och välja **Use … BPM** för att hämta båda igen. Tryck på en indelning för att gå tillbaka och välj Apply.
6. Under **Evolve → Pitch**, öppna tonartsraden och välj **Use I… in Ph**. Då får denna fras samplingens tonart. Om flera instrument ingår, markera rader för ett instrument innan du öppnar Evolve. Du kan också ställa tonarten för hand. **Root Note** behövs fortfarande för att stämma en enskild ton absolut.

Exempelvis kan du ha en sampling i D-moll på 86,4 BPM i en låt på 80 BPM. Beat delar då upp källan enligt 86,4 BPM och låtens klocka fortsätter gå i 80 BPM. Detta tidssträcker inte ljudet.

<a id="beat-marker"></a>

## Hitta första slaget på gehör

1. Öppna **Sample** eller **Instr**. Tryck på samplingens BPM och tonart och välj **Beat 1** i Sample info. Vänta ut eventuell analys. Som exempel kan du använda en egen loop med lite luft före första trumslaget.
2. Tryck i vågformen där takten börjar. Den gula **1** flyttar dit. Det ljusare området visar ett slag. En vit linje följer uppspelningen. Vid 120 BPM varar provet en halv sekund. Om tempot är okänt spelas upp till en halv sekund. Provet slutar alltid vid trimslutet.
3. Dra ettan åt vänster om början på slaget saknas eller åt höger om du hör för mycket före slaget. Du får korta ljudprov när du flyttar den och hör slaget när du släpper. **Hear beat 1** spelar samma avsnitt igen. **To start** flyttar ettan till trimstart.
4. Nyp med två fingrar för att zooma. När du har zoomat kan du panorera genom att dra vid sidan av ettan. En pil visar om ettan ligger utanför bilden. Med **Hear beat 1** kommer den tillbaka i bild. Tryck på tidsvärdet under vågformen om du vill ange millisekunder från trimstart. **Set** på siffersidan återgår till vågformen.
5. **Set** under vågformen tar med ettan till Sample info. **Cancel** tar dig tillbaka utan flytten. Kontrollera källans tempo och välj **Apply** i Sample info. Om varken tempo eller tonart finns behöver du ange BPM för att lagra en förflyttning. **Song → Save** sparar projektet.

Ändringen påverkar framtida förslag i Beat, Smart Beat och Harmony med Follow beat. Befintliga chops, trimgränser, låtens BPM och tidigare sparade lokala Evolve-värden ligger kvar. **Exact loop** i Sample info flyttar ettan till trimstart. Välj därför antal takter före eventuell finjustering.

## Sample BPM

Om du vill ändra hela låtens tempo finns även den tidigare funktionen kvar.

1. Välj ett samplat instrument i **Instr**. Tryck på **Root Note** eller dess sparade ton och sedan på **Auto Detect**. AMBR söker efter tempo, tonart och en möjlig enskild ton i det trimmade ljudet.
2. Om **Sample Key** visas, tryck på BPM-raden ovanför Auto Detect. Vid tydlig puls utan tonartsförslag öppnas **Sample BPM** direkt. I tonväljaren finns BPM-raden under Preview efter analys. **Preview** spelar det valda avsnittet vid originalhastighet.
3. Prova **Half**, **Auto** och **Double** om pulsen kan räknas på olika sätt. Vid 86,4 BPM ger det ungefär 43,2, 86,4 eller 172,8 BPM. Flera tryck på samma val ger samma tempo.
4. Vet du exakt hur lång loopen är? Markera hela takter i **Trim**, bekräfta och kör Auto Detect igen. Välj **1, 2, 4, 8 eller 16** under **Exact loop (4/4 bars)**. Fyra hela takter på tolv sekunder motsvarar 80 BPM. Beräkningen fungerar även när AMBR inte hittar en regelbunden puls. Streck betyder att värdet ligger utanför projektets intervall.
5. Jämför med **Project**. Tryck **Set Project BPM → Apply** för att byta tempo. Om tempot redan är rätt visas **Already at this BPM**. Använd **Cancel** för att bara läsa av resultatet. Välj **Song → Save** om du vill spara ändringen.

Analysen körs lokalt. Förslaget gäller originalinspelningen före instrumentets Pitch, Speed, Stretch och effekter. Om du vill att samplingen ska följa ett annat projekttempo behöver du själv välja lämplig Stretch. Du kan gå mellan Sample Key, Root Note och Sample BPM utan ny analys. Varje val bekräftas separat.

## Sample Key

Vill du spela en bas till ett samplat musikstycke? Börja med musikstycket i **Instr → Root Note → Auto Detect**. AMBR analyserar det trimmade ljudet vid originalhastighet. En jämn ensam ton kan ge en Root Note med oktav. Flera toner som varierar över tid kan ge **Sample Key**. Välj gärna ett avsnitt med tydliga ackord som växlar. Minsta längd för tonart är cirka 1,6 sekunder.

**Läs förslagen.** Om det står F Major och D Minor delar de tonerna F, G, A, A#, C, D och E. Första raden är alltid dur. Tryck på en rad för att se tonerna från vald grundton. Preview spelar originalavsnittet. Om F känns som hemma, prova F Major. Om D känns som hemma, prova D Minor. Ett tredje förslag visar en annan möjlig skala. Välj Cancel för att bara läsa av resultatet.

**Använd på basen.** Välj ett förslag och tryck **Copy** med **Copy for Phrase** markerat. Öppna basfrasen. Välj **Phrase → Menu → Evolve → + Parameter → Pitch**. Om Pitch redan är aktiv, tryck på namnet. Öppna raden med **Project Key**, **Phrase** eller **Classic**. Tryck exempelvis **Paste 02 D Minor to Ph**. 02 är numret på instrumentet du analyserade. Kontrollera **This Phrase**, provlyssna och välj **Apply** eller **Cancel**. Ange basens egen Root Note för absoluta toner. En kopierad tonart ändrar varken basens grundton eller musikstyckets uppspelningshastighet.

**Använd i hela projektet.** Välj i stället **Set Project Key** i analysresultatet. Kontrollera **Linked phrases** och välj **Apply**. Alla fraser som följer Project Key i de nya Pitch-rörelserna kan påverkas. This Phrase och Classic behåller sina egna val. Spara via **Song → Save**. Copy finns tillfälligt under samma arbetspass. Kör Auto Detect igen om du ändrat trim eller bytt ljud.

## Pitch

Låt anslagen i en fras byta ton medan loopen går. Varje anslag får sin ton när det startar. Tonen på en redan klingande sampling ligger kvar. Radens sparade not och chopnummer är oförändrade.

1. Välj ett samplat instrument med Speed 100 % och en tydlig ton. Ange dess verkliga grundton vid originalhastighet under **Instr → Root Note**, manuellt eller via **Auto Detect → Apply**. Om du hör F4 när du trycker C-4 ska Root Note vara F4.
2. Välj rader i Phrase eller öppna **Phrase → Menu → Evolve**. Tryck **+ Parameter → Pitch**. Ett nytt val börjar med **Rotate**, **Both** och **5 st**. Tryck på parameterns namn för att visa eller dölja detaljerna.
3. Dra värdet för att ställa in största tillåtna förändring. 1 st är en halvton, 100 ct. Växla **Semi** och **Cents** genom att trycka på enheten. Välj **Up**, **Down** eller **Both**. Gränsen är 12 st i vardera riktningen, inklusive eventuella tidigare sparade förskjutningar.
4. Tryck på raden med **Project Key**. Välj en ton och skala. **This Phrase** kopierar den gemensamma inställningen till ett lokalt undantag. Det gäller alla förekomster med samma frasnummer. **Inherit** tar bort undantaget och följer projektet igen. Tryck **< Pitch** för att gå tillbaka.
5. Prova **Together**, **Up**, **7 st**, **D Minor Pent**, **Duration 1 Bar** och **Recovery Off**. Spela flera C-4 med ovanstående F4, utan pitchjustering eller transponering. Du kan höra F, G, A och C beroende på när anslagen ligger. Efter en takt är målet C5. Jämför med **Bypass**. Med Recovery på får rörelsen en väg tillbaka och en ny cykel.

### Hur väljs tonerna?

| Val | Vad du hör |
|---|---|
| Rotate | Det starkaste utslaget flyttar vidare genom de valda anslagen vid nästa cykel. |
| Random | Varje rad får ett eget slumpat mål per cykel. Samma inställningar och uppspelning ger samma följd. Flera rader kan råka välja samma ton. |
| Wander | Varje rad rör sig mellan angränsande tillåtna toner. I Free varierar rörelsen mjukt. |
| Wave | En våg rör sig genom anslagen i radordning. |
| Together | Alla rader använder samma intervall vid samma tidpunkt. Det måste fungera för alla valda, nåbara toner. |
| Classic | Äldre fraser använder sin tidigare rörelse. Vid Both går de två första anslagen åt varsitt håll. Byt rörelse eller välj skala för att koppla in det nya tonartsvalet. |

**Free** ger fri rörelse i cent eller halvtoner. **Chromatic** tillåter alla tolv tonerna. **Major**, **Minor**, **Major Pent**, **Minor Pent** och **Blues** begränsar valen. **Custom** börjar med den valda skalans toner eller bara grundtonen från Free. Tryck direkt på tonnamnen. Minst en ton ska vara vald. Om du ändrar grundton följer tonerna med. Skalan kan flytta en ton som ligger utanför den redan vid första anslaget.

**Relative (no root)** innebär att AMBR utgår från skalans intervall räknat från det befintliga ljudet. Ange Root Note för att styra mot bestämda toner. Alla chops delar instrumentets grundton. **No target in range** betyder att ingen annan ton kan nås. Öka Pitch, ändra riktning eller välj en annan skala. Vid **No common shift** kan du också byta från Together till ett läge med individuell rörelse. När giltigt mål saknas behålls befintlig tonhöjd.

**Apply** bekräftar frasen och eventuella ändringar av projekttonarten. De senare påverkar alla fraser som följer den. **Cancel** tar tillbaka båda. **Freeze → Apply** sparar en tidpunkt i rörelsen. Om du senare byter tonart kan den tidpunkten ge andra toner. **Freeze → Save as Phrase (copy)** skapar en fras med fasta förskjutningar utifrån denna förekomst. Den skriver inte om projektets tonart. Tryck på ett radnummer i kopian och välj **Reset pitch** för att ta bort en enskild förskjutning. Reset start är oberoende.

Välj **Save As** för att behålla det äldre projektet och spara sedan via Song → Save. De nya rörelserna och projekttonarten kräver Preview 30. Classic och fasta Pitch-värden kräver minst Preview 21. Läs [begränsningarna](../KNOWN_ISSUES.md) om du använder Loop, Stretch, Tables eller FX.

## Beat Selection

**Beat** passar en loop eller en längre inspelning med jämn puls. Du kan plocka ut färdiga slag och takter ur ljudet medan noterna i Phrase ligger kvar. **Transient** är ofta lättare när musikern skiftar tempo eller när du vill följa oregelbundna anslag.

1. Börja med en egen sampling, Speed 100 %, framåt, normal tonhöjd, utan Loop, Stretch, Tables eller rad-FX. Lägg samma instrument på raderna 01, 05, 09 och 13 i en vanlig 16-stegsfras. Vill du alltid behålla det första slaget, markera bara 05, 09 och 13.
2. Välj **Phrase → Menu → Evolve → + Parameter → Sample Start → Whole Sample → Beat**. Om Sample Start redan är aktivt, tryck på dess namn och välj Whole Sample. Tryck Play. För ett tydligt första försök, använd **Random, Each hit, Amount 100 %, Grid, 1 Beat**. Duration 1 Bar och Recovery Off finns via **< Evolve**.
3. Tryck på källans BPM eller indelningen under vågformen. **Hear beat 1** spelar ett slag från den markerade ettan vid ljudets naturliga hastighet. Börjar takten fel, dra fliken **1** längst upp på vågformen och lyssna igen. **Beat 1** öppnar exakt inmatning i ms från det trimmade ljudets början. Tryck **Set**. Du kan även nypa för att zooma.
4. Om de första strecken stämmer men de sista hamnar fel, tryck på **Source** och ange källtempot, exempelvis 86.4. Välj **Half** om 80 BPM visas som 160. **Double** gör motsatsen. **Detect** gör en ny uppskattning. En etta som du själv flyttat i utkastet ligger kvar. Om analysen misslyckas behåller du det tidigare tempot. Välj **Set source BPM** för att skriva in ett värde. Vid varierande tempo kan ett enda rutnät bara passa en del av ljudet.
5. Välj indelning för att återgå. Siffran inom parentes är antalet tillgängliga utsnitt före begränsning med Amount. Byt referensrad med **Row**. Varje instrument har egen etta och eget tempo i frasen. På en delad fras följer ändringarna med till samtliga ställen som använder den.
6. Avgränsa med **From** och **To**. Flytta gränserna längre ned i vågformen om de ligger under ettan. Strecken ligger kvar i samma fas. Om **No full beat** visas, bredda området eller korta indelningen eller längden. Vid flera instrument visar Apply vilken rad som saknar ett giltigt val. Åtgärda den före Apply eller Freeze.
7. Vänta tills de önskade raderna spelats med de nya värdena. **Freeze → Apply** håller kvar det du hörde. **Freeze → < Evolve → Save as Phrase** skapar en fristående fras med fasta utsnitt. **Cancel** tar tillbaka utkastet.

### Läs av Detect

Tryck på BPM-raden under vågformen i **Whole Sample → Beat**. Här gäller BPM originalinspelningen. Projektets tempo ändras separat.

| Text i appen | Vad du kan göra |
| --- | --- |
| Analysing... | Analysen arbetar i bakgrunden. Du kan ange eget BPM under tiden. |
| Source | Lyssna på **Hear beat 1** och kontrollera var markörerna hamnar. |
| Estimate eller ~ | En svagare puls gav ett förslag. Jämför början och slutet av loopen. Korrigera med Half, Double eller tryck på siffran. |
| No pulse - tap BPM | En återkommande puls kunde inte bekräftas. Tryck på **Set source BPM** eller prova Transient. |
| BPM kept | Inget användbart nytt förslag. Ditt tidigare värde står kvar. |
| Need 1.5 s or more | Välj en längre del med minst fyra tydliga slag. |
| Tempo varies | Prova en jämnare del av inspelningen eller välj Transient. |
| No fit - original / fixed | I sparat läge ryms inget helt utsnitt. Originalet eller radens fasta utsnitt används. Välj kortare längd. |

**Song beats** räknar om längden när du ändrar projektets tempo. Markeringen hämtas från nästa spelade anslag. Ett redan fryst utsnitt behåller sina exakta gränser.

### Källa, längd och tempo

En takt i detta rutnät är fyra fjärdedelar. För åtta exakta takter, med ettan vid start och längden **Grid**, blir antalen följande.

| Grid | 1/4 Beat | 1/2 Beat | 1 Beat | 2 Beats | 1 Bar | 2 Bars |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Antal möjliga starter | 128 | 64 | 32 | 16 | 8 | 4 |

**Grid** låter ljudet spela till nästa källgräns. Välj **ms** eller **Song beats** och tryck **Length** för en fast längd. **Song beats** räknas vid projektets tempo. Rutnätet räknas alltid vid källans tempo. Att ändra källtempot påverkar varken låtens BPM eller tonhöjden.

Exempel med ett källslag vid 120 BPM. Vid originaltonhöjd är det 500 ms. Lägger du en not på varje fjärdedel vid 80 BPM i projektet är det 750 ms mellan noterna. Då återstår 250 ms till nästa not. Vid 160 BPM kan nästa not avbryta efter 375 ms. För att höra en hel källtakt, prova **1 Bar** och bara en not på rad 01 i varje takt med samma källtempo och projekttempo. Längre utsnitt kräver plats före nästa not. Pitch, Drift och Timing kan också påverka den hörda längden.

**Spara med Save As.** Projekt med aktiv Beat använder CCT 37 och kräver minst Preview 31b. Behåll din äldre projektkopia och originalfilerna.

## Transient och Natural Length

Vill du att slumpen ska hamna på början av ett slag? Använd ett eget ljud med flera tydliga anslag. Ingen manuell uppdelning behövs.

1. Börja med Speed 100 %, framåt, Loop och Stretch av, utan Tables eller rad-FX. Lägg samma instrument på raderna 01, 05, 09 och 13.
2. Välj **Phrase → Menu → Evolve → + Parameter → Sample Start → Whole Sample**. Om parametern redan finns trycker du på namnet i Evolve och sedan Whole Sample.
3. Tryck **Play**. Lyssna på Free och tryck sedan **Transient**. Låt analysen bli klar. Raderna och instrumentets vanliga chops finns kvar.
4. Dra **Sensitivity** medan det spelar. Siffran bredvid reglaget visar hur många starter som passar i visat område. Lågt värde väljer starkare träffar. Högre värde tar också med svagare. Tryck **Row** för att kontrollera en annan rad. Den ljusare ytan visar dess senast spelade utsnitt.
5. Behåll **Natural** för att låta nästa godkända anslag bestämma slutet. Vill du ha lika långa bitar, välj **ms** eller **Beats**, tryck på längden och ange ett värde. Välj Natural igen för att gå tillbaka.
6. Välj **Random → Each hit**, Amount 100 %, Duration 1 Bar och Recovery Off för en tydlig jämförelse. Duration och Recovery finns under **< Evolve**. De andra rörelserna fungerar också.
7. Vänta tills **Freeze** visar att önskade rader har spelat. Tryck **Freeze → Apply** och sedan **Song → Save As**. Vill du i stället skriva en egen fast fras använder du **Freeze → < Evolve → Save as Phrase**.

**Exempel.** Tre anslag finns vid 100, 300 och 900 ms. To står på 1 200 ms. När alla tre räknas väljer Natural mellan bitar på 200, 600 och 300 ms. Sänker du känsligheten så att det svaga slaget vid 300 ms försvinner blir första biten 800 ms. Slaget ligger kvar i ljudet men fungerar inte längre som gräns.

Om **0 hits – Free** visas fortsätter Evolve med fria utsnitt inom området och den underliggande fasta längden. Höj Sensitivity, bredda From–To eller välj Natural om fasta bitar inte ryms. En enda möjlig start betyder att samma bit återkommer. En senare not på spåret kan avbryta ett långt utsnitt.

**Spara en kopia.** Projekt med aktiv Transient använder CCT 36 och kräver Preview 31a. Behåll även dina ljudfiler. I Transient är **Beats** ett mått på längden. För ett jämnt rutnät, välj Beat bredvid Transient.


## Prova Free Chop och Chop Selection

**Första försöket.** Välj en inspelning där flera olika ljud hörs. Använd Speed 100 %, framåtriktad uppspelning och stäng av Loop, Stretch, Tables och rad-FX. Lägg samma instrument på raderna 01, 05, 09 och 13. Öppna **Phrase → Menu → Evolve → + Parameter → Sample Start → Whole Sample**. Har du redan lagt till parametern trycker du på dess namn. Starta uppspelningen och låt några takter gå.

| Område | Vad hör jag? | Hur ställer jag in det? |
| --- | --- | --- |
| Current | Samma chop eller engångsljud med varierande attack. Slutet ligger kvar. | Ställ From och To i ms eller procent av varje enskild chop. Together och To 50 % flyttar starterna upp till mitten. |
| All Chops | Anslaget spelar en av instrumentets befintliga chops från början till slut. | Välj t.ex. 3 till 6 för att bara höra 3, 4, 5 eller 6. Båda gränserna ingår. Kräver chops. |
| Whole Sample | Free Chop hämtar nya utsnitt ur hela det trimmade ljudet. Inga förberedda chops behövs. | From och To anger sökområdet. Length väljer hur mycket källjud som ryms i varje anslag. 0,5 Beats vid 80 BPM ger 375 ms. Prova ms → Length → 150 → Set. |

Den gula ytan visar dina gränser. Dra övre och nedre handtaget eller tryck på siffrorna. Nyp för att zooma och dra mellan handtagen för att panorera. Den ljusare markeringen och **Last** visar vad vald rad senast fick. Tryck **Row** för att visa nästa spelbara rad i markeringen. Samma inställningar tillämpas lokalt på varje ljud. Vill du alltid ha en stabil etta, markera bara övriga rader innan du öppnar Evolve.

**Amount** styr hur långt starten kan flyttas. **Length** avser mängden källjud vid normal tonhöjd. Högre ton och nästa not på samma spår kan förkorta det du hör. Om bara ett utsnitt ryms ser du **One position**. Bredda intervallet eller förkorta Length.

| Rörelse | Resultat |
| --- | --- |
| Rotate | Raderna turas om att nå olika delar av området. |
| Random | Slumpar inom tillåtet område. I All Chops och Whole Sample växlar ett tryck mellan Each hit och Each cycle. |
| Wander | Varje rad följer en gradvis skiftande bana. |
| Wave | En våg rör sig genom raderna i urvalets ordning. |
| Together | Raderna går samtidigt mot senaste tillåtna start. |

Tryck **< Evolve** för att ställa Duration och Recovery utan att lämna utkastet. Prova 1 Bar och Recovery Off. När Amount har nått sin nivå kan **Each hit** fortsätta välja nya utsnitt. **Each cycle** behåller samma relativa slumpmål genom uppgång och återhämtning. Två dragningar kan bli lika. **Bypass** ger en tillfällig jämförelse. **Cancel** ångrar hela utkastet.

**Freeze 3/4** betyder att tre av fyra möjliga rader har spelat ett utsnitt med nuvarande inställningar. I Whole Sample och All Chops sparar Freeze det senaste spelade valet per rad. Ohörda rader behåller originalet. Current fryser rörelsens klocka. Välj **Apply** och sedan **Song → Save**. Vill du ha en fristående kopia, välj **Freeze → < Evolve → Save as Phrase**. Kopian refererar till samma ljudfil. Återställ en fast rad med **Reset start**.

## Spara Sample Start

**Använd först Save As** för att behålla en äldre projektfil. De nya områdena, frysta utsnitten och fasta kopiorna kräver minst Preview 31. Aktiva Transient-inställningar kräver minst Preview 31a och Beat minst Preview 31b. Den äldre enkla ms-parametern kan fortfarande sparas i sitt tidigare format.

- **Apply** behåller rörelsen i frasen. Den följer med överallt där samma fras används. Tryck **Song → Save** för att spara projektet på telefonen. Med en ofryst fras börjar rörelsen om när du startar om låten.
- **Freeze → Apply** håller kvar läget. Det följer med när du sparar och öppnar projektet. **Unfreeze** fortsätter rörelsen.
- **Freeze → Save as Phrase (copy)** skapar en ny fras med fasta startlägen på aktuell rad i Chain. Evolve är av i kopian. Originalfrasen finns kvar. Tryck på ett radnummer i kopian och välj **Reset start** för att återfå attacken på den noten. Undo kan ångra ändringen.
- **Cancel** tar bort hela utkastet. För att stänga av en sparad rörelse, dra Sample Start till Off och välj Apply. Fasta lägen i en sparad kopia finns kvar tills du återställer dem.

## Prova Sample Start i det äldre ms-läget

**Sample Start** låter ett slag börja en liten bit in i ljudet. Det kan ge en mjukare attack eller plocka fram en annan detalj. Tidpunkten i Phrase och tonhöjden är kvar. Om det finns tystnad i början kan slaget upplevas tidigare.

1. Använd två slag med samma sampling och minst 80 ms ljud per slag. Ange instrument och volym på båda. Välj ett framåtriktat engångsljud med Speed 100 %. Dra över radnumren för att markera slagen och tryck **Evolve**. För en hel ny fras går det också att välja **Phrase → Menu → Evolve**.
2. Välj **+ Parameter → Sample Start** som enda parameter och dra till 20 ms. Välj **Duration 1 Bar** och **Recovery Off**. Ett kort tryck på namnet visar hjälp.
3. Tryck Stop och Play. Efter en takt börjar första valda slaget 20 ms in i ljudet och andra 5 ms in. **Last start** visar vad det senaste berörda slaget faktiskt fick. Vid Activity visas Now och Peak i stället. Lyssna även vid 5 och 10 ms. Växla **Bypass** för att höra originalet.
4. Välj fyra takter för både Duration och Recovery. Förändringen ökar, vänder och återgår till utgångsläget. Tryck **Freeze** när du hittar ett läge du vill jämföra. Justera mängden även i fryst läge. Ett ljud som redan spelar fortsätter tills nästa anslag.

**Korta chops** får högst en fjärdedels förflyttning och behåller minst 5 ms om så mycket finns. För ett ljud på 20 ms blir högsta värdet därför 5 ms. Även höga chopnummer som använder Slice fungerar. Övriga rad-FX, Tables, modulation, loopar och stretch är undantagna i provet.

**Bypass** låter dig jämföra med frasens grundläge. Om du använder Evolve på en redan sparad kopia hörs dess fasta startlägen även med Bypass. En ny förflyttning använder det utrymme som återstår. Originalsamplet och chopgränserna är alltid kvar.

## Se vad som händer

Öppna **Phrase → Menu → Evolve**. Lägg till **Activity** via **+ Parameter**. Tryck kort på **Activity** för att läsa vad reglaget gör. Ett nytt tryck stänger hjälpen. Du kan göra samma sak med Velocity, Timing, Duration och Recovery. Dra vågrätt för att ändra ett värde.

**Now 5/8  Peak 2/8** betyder att fem av åtta valda slag är aktiva just nu. Vid full effekt kommer två att vara aktiva. Högre Activity ger fler vilande slag. **Progress** visar vägen mot full effekt och **Returning** visar vägen tillbaka. Före uppspelning visas målet vid full effekt. En fryst variation visar antalet även efter Stop.

Efter **Apply** syns följande tecken vid radnumren i vanliga Phrase.

| Tecken | Betydelse |
| --- | --- |
| `x` | Slaget vilar i Evolve. Noten finns kvar. |
| `~` | Evolve ändrar tonhöjd, anslagsstyrka, timing eller startläge på det här slaget. |
| **Rest** i notcellen | Slaget vilar i en sparad kopia. Tryck på Rest för att väcka det. |

Räknaren gäller de valda slag som Evolve kan nå. Cycle kan upprepa samma slag flera gånger i takten. Nästa not kan behöva ärva ett instruments nummer eller volym. Då kan motorn låta ett markerat slag spela ändå.

## Välj vad du vill behålla

| Jag vill | Gör så här |
| --- | --- |
| Lyssna på samma variation flera varv | **Freeze** håller läget. **Unfreeze** fortsätter rörelsen. |
| Behålla inställningarna i den här frasen | **Apply to Phrase** ändrar frasen överallt där den används. **Shared** betyder att den används flera gånger. |
| Redigera variationen som nya noter | **Freeze → Save as Phrase (copy)** skapar en ny fras på aktuell Chain-rad. |
| Gå tillbaka till de gamla inställningarna | **Cancel** stänger utkastet. |

## Spara variationen som en egen fras

1. Öppna **Phrase → Menu → Evolve** och spela frasen. Välj vilka slag som ska påverkas genom att markera rader i Phrase först, eller använd hela frasen.
2. Tryck **Freeze** när du hör något du gillar. Välj **Save as Phrase** ovanför Bypass. Alternativet visas när minst ett valt slag kan nås och Bypass är av. Om du redan har sparat ett fryst läge kan du öppna Evolve och välja Save as Phrase direkt, även med uppspelningen stoppad.
3. AMBR öppnar en ny fras på den aktuella raden i Chain. Evolve är av i kopian. Du kan fortsätta spela, ändra noter och nivåer eller köra Evolve igen på kopian. Tryck på **Rest** för att väcka ett vilande slag med dess tidigare not och instrument.
4. För att hitta originalet, gå till **Chain** och tryck i kolumnen **Phrase**. Där finns även fraser som saknar plats i arrangemanget. Dubbeltryck på originalets nummer för att placera det på raden. Ett **Undo** direkt efter Save as Phrase ångrar både kopian och bytet.
5. Spara hela projektet under nytt namn med **Save As**. Fasta notvärden utan Sample Start använder CCT 25 från Preview 17. Sparade startlägen använder CCT 26 från Preview 20.

**Save as Phrase** sparar den aktuella variationen i en ny fras. Originalfrasen behåller sina tidigare inställningar. Om en Chain är delad får den valda Song-cellen en egen Chain med samma övriga rader och transponeringar. **Apply** sparar i stället Evolve i originalfrasen, för alla dess förekomster. Du kan välja Save as Phrase utan att trycka Apply först.

**Volume** visar närmaste hela nivå. Vid uppspelning behålls även finjusteringen. Välj radnumret för att se både tick och sparad finjustering i millisekunder. Ny inmatning i Volume eller Timing för en enskild not ersätter motsvarande finjustering. De övriga värdena ligger kvar. Drift, Age och effekter fortsätter som vanligt. Kopian och originalet använder samma instrument.

<a id="activity-32"></a>

## Välj vilka slag som får vila i Preview 32

1. Öppna **Phrase → Menu → Evolve → + Parameter → + Activity**. Om Activity redan finns trycker du på namnet. För att begränsa urvalet kan du först dra över radnumren i Phrase och välja Evolve i markeringen.
2. Börja med **50 %**, **Duration 1 Bar** och **Recovery 1 Bar**. Tryck Play. Dra Activity för att ändra hur många anslag som får vila. Prova ordningarna i tabellen. Du hör nya val från kommande anslag. Ett ljud som redan klingar kan fortsätta.
3. **Thin 8>4** betyder att åtta slag glesas ut till fyra. **Build 4>8** börjar med fyra och låter resten komma in. Under Recovery går förändringen tillbaka. **Recovery Off** håller kvar slutläget. För Build är då alla med när Duration gått ut.
4. Tryck **Protect hits**. Tryck på ett radnummer för att skydda slaget. En stjärna och ljus bakgrund markerar skyddet. Tryck igen för att släppa det. Ett x visar vilka slag som vilar under uppspelning eller vid Freeze. Streck visar steg utanför det spelbara urvalet. Svep uppåt för längre fraser eller tryck Next. **Clear locks** tar bort skydd inom det aktiva urvalet. **Done** går tillbaka till Activity.
5. Tryck på namnet **Activity** igen för att se övriga reglage. **Apply** bekräftar hela ändringen i frasen. **Cancel** avbryter hela Evolve-utkastet även från Protect. Vill du behålla variationen i en egen kopia, välj **Freeze → Save as Phrase (copy)**. Spara sedan projektet med **Save As**.

| Urval | Vad hör jag? |
|---|---|
| Weakest | Svagaste skrivna slagen vilar först. När alla är lika starka behålls första slaget och resten sprids ut. Detta motsvarar tidigare Original. |
| Follow Velocity | De beräknade accenterna vid full Evolve Velocity får företräde. Lägg till Velocity först. |
| Random | En ny reproducerbar lottning varje förlopp. |
| Rotate | Det utspridda mönstret flyttas ett anslag i taget. Med åtta jämna slag och 50 % kan alla fyra bytas ut. |
| Wander | Varje anslag ändrar sin prioritet långsamt. Samma slag kan stanna kvar flera förlopp. |
| Wave | En lucka växer kring ett anslag, krymper och flyttar sig vidare. |

**Hur länge dröjer det?** Ett förlopp är Duration plus Recovery. Med en takt vardera vid 80 BPM går det sex sekunder om frasen är aktiv hela tiden. Med fyra plus fyra takter blir det 24 sekunder. Samma ordning gäller hela återgången. När Build börjar om kan andra slag ta över direkt. Välj Protect på de slag som alltid ska ligga kvar. Med Recovery Off startar inga nya förlopp.

**Vad skyddar Protect?** Bara vila i Evolve Activity. Övriga effekter, Velocity, Interaction och Mute fortsätter gälla. Skyddet hör till källraden i frasen. En kort Cycle döljer senare skydd tills raderna blir nåbara igen. Vid upprepad förlängning får kopierade steg samma skydd. Vid permanent förkortning försvinner skydden på borttagna rader.

**Vilka noter kan delta?** Välj minst två nåbara samplenoter med egna instrumentnummer och positiva nivåer. Använd korta engångsljud eller vanliga chops. Rader med FX, däribland uttryckligt Slice (SLI), samt loop, stretch, modulation eller Tables kan uteslutas. Siffrorna vid Activity visar i så fall hur många av de valda anslagen som kan delta.

**Spara en kopia.** Nya urval, Build och skydd kräver CCT 38 och Preview 32 eller senare. Enbart Thin med Weakest eller Follow Velocity utan skydd behåller det filformat som övriga inställningar kräver.

### Vad gör Activity?

Activity anger andelen valda slag som får vila i det glesaste läget. Tabellen gäller åtta vanliga anslag utan skydd. Vid 75 % med skydd på 01 och 09 återstår exakt dessa två i samtliga lägen. Jämför vid 50 % för att även höra vilka andra slag som väljs. Alla skyddade slag behålls även vid 100 %.

| Activity | Slag i glesaste läget | Vilande slag |
| --- | --- | --- |
| Off | 8 | 0 |
| 25 % | 6 | 2 |
| 50 % | 4 | 4 |
| 75 % | 2 | 6 |
| 100 % | 1 | 7 |

Med **Thin**, **Activity 75 %** och **Duration 4 Bars** tunnas rytmen ut under fyra takter. Halvvägs genom förloppet spelar fem av åtta slag. Tryck Freeze då och välj Save as Phrase för en ny fras med fem aktiva slag och tre Rest. Om du låter förloppet fortsätta tar Recovery tillbaka slagen. Med **Recovery Off** stannar frasen vid slutläget.

## Behåll ett läge med Freeze

1. Spela frasen och öppna **Phrase → Menu → Evolve**. Välj minst en av Velocity, Timing, Pitch, Sample Start och Activity. Låt Bypass vara av. Vid **Waiting for phrase** väntar du tills just den här frasen spelar.
2. Tryck **Freeze** bredvid Bypass när du hör en variation du gillar. **Frozen** visar hur långt Evolve hade kommit. **Return** betyder att du frös på väg tillbaka. Lyssna på ett helt varv. Tryck **Bypass** två gånger för att jämföra med originalet och sedan höra det frysta läget igen.
3. Välj **Apply** för att behålla läget i frasen. **Cancel** tar tillbaka tidigare inställningar. Spara sedan projektet med **Save As**. Den sparade kopian behåller läget även efter att appen stängts.
4. För att fortsätta, öppna Evolve och tryck **Unfreeze** medan frasen spelar. Förloppet fortsätter från samma tidpunkt och i samma riktning. Tryck **Apply** om du vill att frasen ska förbli rörlig.

Alla förekomster av frasen delar den frysta tidpunkten. För att bara frysa en förekomst, använd **Make unique** i Chain först. Duration och Recovery låses vid Freeze. Du kan fortfarande justera Velocity, Timing, Pitch, Sample Start och Activity. Drift, Age och effekter fortsätter som vanligt. Freeze i Evolve ändrar varken ljudfilen eller de sparade noterna.

Projekt som innehåller minst en fryst fras kräver minst CCT 24 och Preview 16. Efter **Unfreeze → Apply** på alla frysta fraser används åter det format övriga inställningar kräver. Fasta notvärden kräver minst CCT 25. Sample Start kräver minst CCT 26 och Pitch minst CCT 27. Det gäller både rörliga och fasta värden.

### Lyssningsprov

Använd ett kort engångsljud på 01, 03, 05, 07, 09, 11, 13 och 15 i en 16-stegsloop vid 80 BPM. Ange samma instrumentnummer och Volume 100 på varje rad. Använd normal hastighet utan FX, Age, Swing, Cycle eller Drift. Välj alla åtta anslag, ställ Velocity och Timing på Off och välj **Activity 75 %, Duration 4 Bars och Recovery 4 Bars**.

Tryck Stop och Play. Efter cirka sex sekunder, när Progress visar 45–55 %, tryck **Freeze**. Samma fem av åtta slag ska höras varje helt varv. **At peak** visar målet vid full effekt, två slag. Bypass ger åtta. Tryck igen för fem. Prova Apply, Stop, Play och Save As. Öppna kopian och lyssna igen. Släpp med Unfreeze under uppspelning. Frys igen vid Returning och kontrollera att Unfreeze fortsätter nedåt. Prova sedan med Velocity 75 %, Timing 20 ms och Follow Velocity.

## Hör Follow Velocity på telefonen

1. Använd en 16-stegsloop med bara två korta engångsljud på ett spår. Lägg samma instrument på **01 med Volume 100** och **09 med Volume 60**. Sätt ett instrumentnummer på båda raderna. Börja med normal hastighet utan FX, Age, Swing, Cycle och Drift.
2. Öppna **Phrase → Menu → Evolve** med båda anslagen valda. Välj **Rotate** och sätt **Velocity 75 %**, **Activity 50 %**, **Timing Off**, **Duration 1 Bar** och **Recovery Off**. När både Velocity och Activity är på kan du trycka på något av de två namnen för att visa **Weakest** och **Follow Velocity**.
3. Välj **Weakest**, tryck Stop och Play. Efter en takt hörs bara rad 01 i varje varv. Den kan låta mycket svagt. Vid 80 BPM tar en takt tre sekunder.
4. Tryck **Follow Velocity** medan loopen går. Nu ska rad 09 höras i stället, mitt i takten. Växla tillbaka och jämför utan att starta om. **Weakest** behåller Velocity-effekten. **Bypass** låter dig höra båda slagen utan Evolve.
5. Välj **Follow Velocity** igen och prova **Duration 4 Bars** och **Recovery 4 Bars**. Tryck Stop och Play. Efter fyra takter prioriteras 09. Efter åtta är båda tillbaka. Vid nästa topp, efter tolv takter, prioriteras 01. Varje slag påverkas först när det blir dess tur att spela.
6. **Cancel** tar tillbaka sparade inställningar. **Apply** bekräftar valet för frasen. Spara med **Save As** och öppna kopian igen. Follow Velocity kräver minst Preview 15. För enklaste Activity-format, välj Thin, Weakest och Clear locks, släpp frysta lägen och bekräfta med Apply. Övriga funktioner kan kräva ett senare format.

## Hör Activity på telefonen

1. Använd en loop på 16 steg med ett kort engångsljud på 01, 03, 05, 07, 09, 11, 13 och 15. Ange samma instrument på alla åtta rader och Volume 100. Börja med Cycle, Drift, Swing och Age av.
2. Öppna **Phrase → Menu → Evolve** med alla åtta slag valda. Ta bort eventuell Velocity och Timing. Välj **+ Parameter → Activity**. Ställ in **Activity 75 %**, **Duration 1 Bar** och **Recovery Off**. Panelen ska visa **At peak 2 of 8 play**.
3. Tryck Stop och Play. Efter en takt, tre sekunder vid 80 BPM, hörs bara 01 och 09 på det spåret. Växla Bypass för att höra alla åtta igen. Vid 100 % blir ett slag kvar.
4. Prova **Duration 8 Bars** och **Recovery 8 Bars**. Börja om. Efter 0, 4, 8, 12 och 16 takter är målet 8 → 5 → 2 → 5 → 8 spelande slag. Det ändras under taktens gång. Slagen kommer tillbaka i omvänd ordning.
5. Välj **Cancel** för att ångra eller **Apply** för att behålla. Använd **Save As** och öppna kopian igen. Grundläget i Activity kräver minst CCT 22 och Preview 14 eller senare. Med Activity av används det äldre format som övriga inställningar kräver.

### Vilka slag vilar först?

Activity räknar bara valda slag som Cycle kan nå. Ange minst två. **Weakest** är standard. Slaget med lägst sparad Volume vilar först. Volymer du bekräftat med Humanize räknas med i båda lägena.

**Follow Velocity** räknar ut vilken styrka varje slag får vid full effekt. De svagaste får vila först. Under återhämtningen kommer de tillbaka i omvänd ordning. Nya mål väljs efter en hel återgång. Recovery Off håller samma mål. Om du själv ändrar Velocity eller urvalet under uppspelning kan ordningen ändras direkt.

I exemplet ovan blir de två styrkorna vid första toppen ungefär 6 och 60 före vila. Weakest låter 01 spela, medan Follow Velocity behåller 09. Vid nästa topp blir de 100 och 3,6. Då behåller båda lägena 01. Det är anslagsstyrkor. Instrumentvolym, effekter, Age och mixern kan ändra hur starkt det låter utan att påverka valet. Vid lika styrka prioriteras första slaget och resten sprids över urvalet.

Omarkerade slag spelar vidare. En vilande rad låter föregående ljud klinga ut. Age i Hits får vila om inga andra anslag använder samma ljud på samma spår. Behövs raden för att ge nästa not ärvd volym eller instrument kan den få spela ändå.

### Hur hänger Evolve, Age och Track FX ihop?

Activity avgör om ett nytt anslag ska spelas. Velocity styr anslagsstyrkan och Timing flyttar anslaget i tid. Om Activity låter en chop vila får **Age → Hits** längre tid för återhämtning fram till nästa anslag med samma chop på spåret. Aktivera Recovery i Hits för att höra det. I **Age → Time** fortsätter klockan under vilan.

För att bearbeta ljudet i två led, gå till **Mixer → Track FX** och välj spår. Välj **1 Empty → Saturation** följt av **2 Empty → Bitcrusher** om platserna är lediga. Ljudet från plats 1 går vidare till plats 2. Tryck på respektive plats och växla **Bypass** för att höra skillnaden. Effekterna ändrar inte vilka slag Activity väljer.

## Timing på telefonen

Vill du höra hur en hi-hat flyttar sig kring en stadig puls? Lägg ett kort ljud på 01, 05, 09 och 13 på T1. Lägg hi-haten på 05 och 13 på T2. Välj 80 BPM. Börja med Drift av.

1. Öppna T2 och välj **Phrase → Menu → Evolve → + Parameter → Timing**. Tryck på **Timing** för att fälla ut eller in valen. Övriga parametrar fortsätter spela medan deras rader tillfälligt döljs.
2. Välj **Together → Behind → ms** och dra till 125 ms. Ställ **Duration 1 Bar** och **Recovery Off**. Efter en takt hörs båda hi-hats tydligt efter pulsen. Använd **Bypass** för jämförelse.
3. Tryck **Ahead** för tidigare slag eller **Both** för rörelse på båda sidor. Välj **Beats → 1/2** och **Behind**. Slagen på 05 och 13 hörs nu två steg senare, på 07 och 15. De står kvar på 05 och 13 i Phrase.
4. Vill du bara påverka en del av frasen, dra över radnumren före Evolve. **Apply** bekräftar och **Cancel** tar tillbaka tidigare inställningar.

| Val | Vad du hör |
| --- | --- |
| Rotate | Tiderna flyttas en plats efter uppgång och återhämtning. Två valda slag i Both går först åt var sitt håll och byter sedan roller. |
| Random | Varje not får ett eget slumpat mål per helt förlopp. Målet ligger kvar över flera frasvarv. |
| Wander | Enskilda noter ändrar riktning och avstånd gradvis i egen takt. |
| Wave | En våg rör sig genom de valda noterna i radordning. |
| Together | Alla följer samma rörelse. Med Both växlar riktningen efter ett helt förlopp. Med Recovery Off håller alla samma avstånd till pulsen när målet nåtts. |
| Classic | Äldre Timing med högst 30 ms och den gamla begränsningen inom ett tick. |

**Mängden är ett tak.** Ahead går från ordinarie tid mot tidigare slag, Behind mot senare. Vid Both kan slag hamna på båda sidor. Microtiming, Swing och Drift finns kvar i utgångsläget. Prova åtta jämna slag och 50–75 ms med Duration och Recovery på två takter var för att höra skillnaden mellan lägena. Recovery Off håller slutläget. För fortsatt rörelse, välj en återhämtningstid.

**ms** behåller samma tid vid olika tempo. Reglagets första halva går till 30 ms och den andra till 250 ms. **Beats** följer tempot. Vid 80 BPM är 1 beat 750 ms och 1/2 beat 375 ms. Vid 120 BPM är samma halva beat 250 ms. Växling mellan enheterna väljer närmaste tillgängliga värde. Växla tillbaka direkt för att få tillbaka det tidigare värdet.

**Freeze → Apply** sparar läget med den valda enheten. **Save as Phrase (copy)** gör en redigerbar kopia med fasta tider i mikrosekunder vid det aktuella tempot. Välj **Save As** först om originalprojektet ska gå att öppna i Preview 27. Se [kända begränsningar](../KNOWN_ISSUES.md) om två slag hamnar samtidigt, ett slag korsar uppspelningens start eller en effekt på raden hindrar rörelse.

## Hör Velocity efter en takt

1. Välj en återkommande Phrase med minst två korta anslag på olika rader. Använd gärna samma sampling, instrument och Volume 100 på båda. Lyssna på spåret i Solo om övriga ljud täcker skillnaden.
2. Öppna **Phrase → Menu → Evolve** uppe till höger vid frasnumret. Första gången väljs alla lämpliga noter. Vid nästa besök visas det sparade urvalet.
3. Välj **+ Parameter → Velocity** om den saknas. Välj **Rotate**. Dra **Velocity** till **75 %**, **Duration** till **1 Bar** och **Recovery** till **Off**. Tryck Stop och Play för att börja vid noll. Lyssna under uppspelning i Evolve. Du kan vänta med Apply.
4. Vid 80 BPM når förloppet 100 % efter tre sekunder. När de valda raderna spelas igen har den första 6 % av sin ursprungliga amplitud och den andra 100 %. De stannar där med Recovery Off. I en längre fras kan du behöva vänta ett helt varv för att höra båda igen.
5. Tryck **Bypass** för att höra de kommande anslagen med ursprunglig styrka och timing. Tiden fortsätter att gå. Tryck igen för att jämföra. **Apply** sparar inställningarna i frasen. Bypass är tillfälligt. **Cancel** tar tillbaka tidigare inställningar.

## Välj vilka noter som får förändras

Dra över radnumren i Phrase. Tryck på rader för att lägga till eller ta bort enskilda steg i markeringen. Tryck **Evolve** bredvid **All**. En ny markering ersätter tidigare urval för frasen när du trycker Apply. Alla andra rader behåller sin styrka. **Shared** betyder att samma fras används flera gånger. Använd **Make unique** i Chain först om du vill ändra inställningarna för en enda förekomst.

## Velocity och Softest

Velocity styr hur stor skillnaden kan bli. Tryck på namnet **Velocity** för att se **Softest**. Det är det lägsta målet avrundat till hela procent. Om det är trångt i fryst läge kan informationsraden döljas. Nivåerna avser varje anslags egen amplitud före spår- och mastereffekter. Hur starkt de upplevs beror även på ljudet och mixen.

| Velocity | Lägsta nivå i Rotate, Wander och Random | Lägsta nivå i Classic |
| --- | --- | --- |
| 0 % | 100 % | 100 % |
| 25 % | 68 % | 70 % |
| 50 % | 22 % | 35 % |
| 75 % | 6 % | 10 % |
| 100 % | 1 % | 1 % |

Wander och Random kan stanna var som helst mellan gränsen och originalnivån. Rotate når gränsen på ett slag om det spelas vid full effekt. Velocity kan aldrig höja ett slag över dess ursprungliga nivå.

Ta bort alla aktiva parametrar med **Remove** eller dra dem till 0. Tryck **Apply off** för att ta bort Evolve och en eventuell frysning. När du själv lägger till Velocity börjar den på 50 %. Nya tidsstyrda inställningar börjar med Duration 4 Bars och Recovery 4 Bars. Projekt från Preview 12 behåller sina sparade inställningar och använder den nya dynamikkurvan i Preview 12a.

## Hur förändringen rör sig

- **Duration** väljer 1, 2, 4, 8, 16, 32, 64, 128 eller 256 aktiva takter. En takt motsvarar fyra beats. Med en fyrataktersloop och Duration 16 Bars tar det fyra varv att nå målet. Välj 64 Bars för sexton varv.
- **Recovery** väljer samma tider för återgången. **Off** håller kvar slutläget. Nya tider tillämpas på den tid som redan gått, så procenttalet kan ändras direkt. **Progress** visar hur långt förloppet har kommit.

I Classic rör sig anslagen i olika takt mot sina mål. Efter en hel återgång får de nya mål. Den svagaste platsen flyttas till nästa spelbara rad i urvalet. Har du valt exakt två anslag växlar de roller. En ensam vald rad når alltid den lägsta nivån och får ny hastighetskurva. Med **Recovery Off** behåller anslagen sina mål tills du startar om eller ändrar inställningarna.

## När en fras återkommer

Inställningarna hör till frasen. I rörligt läge är tiden separat på varje spår för varje fras. Vid följden 20, 20, 21, 20 fortsätter 20 där den stannade före 21. Tomma rader och Mute räknas medan frasen är aktiv. Cycle upprepar samma urval av källrader. Med Stop följt av Play börjar rörliga förlopp om. Frysta lägen ligger kvar. Spara med **Save As** för att behålla det äldre projektet.

## Om du inte hör någon skillnad

Kontrollera att rätt fras spelas och att de valda anslagen ligger inom eventuell Cycle. Prova korta engångsljud eller chops med egna instrumentnummer och angiven volym över noll. Låt en vald not återkomma flera gånger innan du bedömer effekten. En ensam not på frasens första steg med en återgång lika lång som halva frasen kan alltid träffa precis när förloppet är tillbaka på noll. Öka i så fall Duration eller välj Recovery Off.

Nya Timing- och Velocity-lägen, Memory och Sample Start accepterar ett giltigt Slice-kommando, även för chop 109–128. Övriga rad-FX, aktiva Tables, modulation, loopade eller stretchade samplingar samt ärvda instrument eller volymer lämnas utanför. Även en Table som är aktiv på spåret kan undanta enskilda anslag. Evolve styr nya anslag under sequenceruppspelning. För att höra sparade startlägen, använd Play. Provlyssning av en enskild cell använder ljudets vanliga start, styrka och timing. En redan klingande ton behåller sin styrka tills nästa anslag.
