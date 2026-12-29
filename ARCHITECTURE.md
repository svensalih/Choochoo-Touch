<a id="step-51"></a>

## Preview 51 · Redigera flera slag i följd

- Step Editor håller en privat kopia av aktuell Phrase. Byte av rad ändrar urvalet. Vid ett tryck på en annan not kontrolleras eventuell numerisk inmatning mot det gamla urvalet först. En ny not skapas i utkastet via samma rutin som i vanliga Phrase. Direktlyssning körs när transporten är stoppad. Vid Done fångar touchCommitSteps hela ändringen i samma historikpost. Transport, pekgester och rendering delar samma radgränser. På korta skärmar tar redigeringen tillfälligt över flikarnas plats så att minst tre steg finns kvar.
- CCT 46 ger det befintliga tidsfältet en tredje tolkning. wideTiming 0 och 1 behåller mikrosekunder. Med värde 2 motsvarar 2 000 000 enheter ett beat på 24 ticks. Det ger exakta tvåpotensbråk till 1/128 och decimal inmatning utan att öka storleken på en rad. timingUs räknar om till mikrosekunder vid aktiv klocka. Beat-värden ligger inom ±1 Beat. CCT 46 kräver minst ett sådant värde och tillåter tomma tilläggslistor när Evolve saknas. Andra projekt använder fortsatt minsta nödvändiga format.
- RSN och DSN nyttjar befintliga effektplatser. Den sista förekomsten styr vid dubbla kommandon. Samma nivå behåller tidigare byte. Nya heltalsprocent kodas med avrundning uppåt före motorns heltalsdivision. Om en enda målrad saknar plats blockeras hela den nya sändningen. Dubbelt tryck tar bort motsvarande kommando och återställer arvet från spåret. Ett nollvärde är en uttrycklig tyst sändning.
- Uppspelning av en ändrad sändning använder motorns befintliga mjuka övergång för pågående anslag på samma rad. Övriga noter använder ordinarie start. Tidskö och urval tillåter de två sändningarna, inklusive kombinationen med en giltig Slice. Inga nya ljudbuffertar eller effektinstanser behövs.
- Evolve behåller utkast och aktiv detalj efter Apply. Jämförelsen använder frasens senast bekräftade tillstånd. app.cpp prioriterar den bekräftade versionen framför nästa förhandslyssning så att Freeze och Memory har rätt utgångspunkt för Cancel. Print to Phrase och Save as Phrase skapar fortfarande separata fraser.

[Tester](TESTING.md#step-51) · [Begränsningar](KNOWN_ISSUES.md#step-51)

<a id="pattern-50"></a>

## Preview 50 · Human i Groove

- `touch_pattern_human.h` håller val och förslagsnummer i redigeraren. Gemensamma `stepDraw` använder samma beräkning som tidigare Humanize. Två separata par av slumptal per fysiskt steg ger en fördelning med fler små avvikelser. Förslagets frö är 50 plus antalet steg framåt med Shuffle, minus stegen bakåt med Previous. Nya grupper av toner numrerar aldrig om de andra stegen.
- `RhythmSuggestions::changes` använder `added()` eller `softHits()` oberoende av Grooves urval. `PatternAccent::protectedLevels` används för både starka och svaga tillägg samt Flat. Nivån utgår från värdet efter Accent. Maximal ändring avrundas nedåt från nivån × 16 × Amount / 10 000. Gränsen mitt mellan stark och svag behåller kontrasten. Apply kontrollerar arvet på nytt.
- Tidstillägget är högst 120 mikrosekunder per procentenhet. `newOffset` kombinerar de individuella tiderna med Groove för att kontrollera bägge ändarna av varje lucka, inklusive känd efterföljande fras. Vid krock lämnas nya tidsvärden och Human utanför förhandslyssningen och Apply spärras. För tidsrelativ swing skrivs endast kvoten i `row.swing`. Fin timing lagras separat i `dynamics.micros` med `wideTiming`.
- `touch_suggest.inc` delar jämförelseraden i tre fält och återanvänder rutnät, sifferinmatning, reglage och transport. `PatternHuman` är separat från markeringens `HumanChoices`. `app.cpp` bevakar klockan även när bara Human är aktiv. Utkast och bekräftelse går genom samma beräkning i `RhythmSuggestions::apply`. Inga tillägg på ljudtråden eller ändringar av projektformatet.
- [Verifiering](TESTING.md#pattern-50) · [Guide](docs/AMBR_AUTOFILL.md#pattern-50)

<a id="pattern-49"></a>

## Preview 49 · Swing med befintlig uppspelningsklocka

- `PatternGroove` har två nya lägen för 1/8 och 1/16. De delar urval och jämförelselägen med Laid Back och Ahead. Styrkan lagras separat för varje delning under redigering. Reglage och direktinmatning avrundar till närmaste läge och visar resultatet. 1/8 har fem lägen i steg om 25 procentenheter. 1/16 har tre i steg om 50.
- Styrkan översätts till andelen 50 + avrundat(17 × Amount / 100), med tillägg 100 för 1/8. `swingTicks` bestämmer vilka källsteg som försenas och med hur många ticks. Sex ticks per steg ger högst fyra respektive två ticks. Visat tillägg beräknas som antalet ticks delat med projektets tickfrekvens. De beräknade mikrosekunderna används enbart för visning och avståndsbedömning.
- `RhythmSuggestions::candidates` utgår från tillåtna nya slag efter markering, X, skydd och eventuell filtrering via Accent. Rådet i Straight väljer delningen som når flest kandidater och föreslår 1/16 vid lika positivt antal. En vald delning ligger kvar även när antalet går till noll. Inga förskjutningar skrivs om Soft only saknar mål, delningen missar eller klockan är olämplig.
- `refreshPatternClock` kontrollerar även projektets tempo och vilken swing spåret ärver. En ändring ger en ny kontroll av taktskarven och av tillgängliga tidslägen. Aktiv swing över 50 % på spår eller projekt blockerar ny swing. En uttrycklig spårinställning på 50 % har företräde framför projektet. Förhandslyssning och Apply går genom samma funktion. Endast berörda nya rader får `PhraseRow::swing`. Redan placerade rader behåller sina fält.
- Inga ändringar i ljudtråd, filformat, ångermodell eller projektstruktur. [Mätningar](TESTING.md#pattern-49) · [Begränsningar](KNOWN_ISSUES.md#pattern-49)

<a id="pattern-48"></a>

## Preview 48 · Fin timing i Pattern

- `touch_pattern_groove.h` håller redigerarens val och en uppskattning av tiderna i den aktuella takten. Den valda riktningen multiplicerar Amount 0–100 med ±200 mikrosekunder. Straight och 0 ger inget tillskott. Ingen förändring av projektstruktur eller ljudtråd.
- `touch_suggest.h` begränsar tid till `added()` efter eget material, X och markering. Soft only läser den skyddade fördelningen före Flat A/B. Vid saknad kontrast, klockfel eller kollision fortsätter lyssningen med figuren utan extra tid. Apply spärras. Ordinarie preview och bekräftelse använder samma `RhythmSuggestions::apply`. Den sätter enbart `dynamics.micros` och `wideTiming` på berörda nya slag utöver befintliga not-, volym- och slicevärden.
- `touch_suggest.inc` använder samma `evolveVelocityEligible` och `StepEditor::fineClock` som för andra fina tidsändringar. `app.cpp` kontrollerar publicerad transportstatus under aktiv redigering. Bara en ändrad tillgänglighet begär en ny förhandslyssning. Instrumentbyte och Apply gör en ny kontroll. Befintligt revisionsskydd, kontroll av ärvda nivåer och ett enda historiksteg i `writeBatch` gäller.
- Avståndet mellan två slag uppskattas som raka steg plus skillnaden mellan deras tidsförskjutningar. Beräkningen omfattar radens timing i ticks, prioriterad swing för rad, spår eller projekt och sparade mikrosekunder. Endast det nya tillägget lagras. En känd taktskarv använder nya värden vid upprepning eller den första skrivna attacken i nästa fras. En negativ eller noll lång lucka med berört slag blockerar den ändrade timingen. En möjlig avkortning ger en varning.
- [Förstudie](docs/AMBR_AUTOFILL_TIMING.md) · [Testprotokoll](TESTING.md#pattern-48) · [Begränsningar](KNOWN_ISSUES.md#pattern-48)

<a id="pattern-47"></a>

## Preview 47 · Accent på nya slag i Pattern

- `tracker/src/touch_pattern_accent.h` håller läge, mängd, lokalt slumpfrö och information om volymarv i redigerarens utkast. `RhythmSuggestions::levels` kombinerar figur, Shift, faktiska tillägg och ljudets grundnivå. Original ger inga tillägg. Flat A/B åsidosätter bara dämpningen. Båda jämförelserna blockerar Apply.
- Beat, Offbeat och 3+3+2 använder `EvolveAccent::marked`. Spread och Random räknar målen i ordning före Shift och väljer en tredjedel avrundad uppåt. Spread använder `evolveFill::Euclid::pulse`. Random blandar ordningsnumren med ett lokalt frö, 47 vid öppning. Shuffle prövar högst 64 nya frön för en annan hörbar fördelning. Egna slag, markering och X begränsar skrivningen efter fördelningen.
- Dämpat värde är `max(1, round(base × 10^(-0.006 × amount)))` vid positiv nivå. Med enbart starka eller svaga nya slag, eller om avrundningen jämnar ut skillnaden, behålls grundnivån. Varje ändring utgår från samma källa.
- `scan` granskar frasens befintliga rader och följande steg vid normala övergångar i Song och Chain, inklusive loop och delade förekomster. Efter 65 536 lästa efterföljande steg väljs försiktigt skydd. `render` går bakåt genom de 16 positionerna, så att X och Shift kan ändra vilken not som måste behålla grundnivån. Skyddet gäller skillnaden mot Flat. Vid Apply kontrolleras att fördelningen fortfarande är säker.
- Samma `RhythmSuggestions::apply` används för förhandslyssning på en kopia och för `writeBatch`. Befintlig revisionskontroll och historikgräns gäller. Inga nya datafält på disk, beroenden eller beräkningar i ljudtråden. Manuell Autofill, Suggest rhythm och Evolve behåller sina tidigare reglage.

<a id="pattern-46"></a>

## Preview 46 · Placering före urval

- I `tracker/src/touch_suggest.h` bygger `RhythmSuggestions::target` en hel takt från de fem namngivna figurerna eller från `evolveFill::Euclid::pulse(grid, hits, 0, i)`. Ett träffat läge i blir nollbaserat steg `(i × (16 / grid) + shift + 16) % 16`. De namngivna figurernas positioner har redan sextondelsupplösning. Ändlägena −8 och +8 sammanfaller.
- `rebuild` begränsar målen till markerade, skrivbara steg och undantar X efter rotation. De låga 16 bitarna räcker eftersom Pattern avvisar alla andra längder. Original döljer tilläggen via `added()`. Räkning, förhandslyssning och Apply läser samma förslag. Befintliga kontroller för delade fraser, ändringshistorik och giltiga destinationer gäller även här.
- `touch_suggest.inc` återställer vald namngiven figur och dess Shift när man lämnar Euclidean via Patterns. Direktval och dragning använder samma `RhythmControl`. Siffervalet låser steg och Apply. Manuellt Autofill, Suggest rhythm och Evolve behåller sina egna inställningar.
- Vid öppning beräknar `nominalSteps` tiden för skrivna slag och valbara ljud från chop, spelfönster, källans frekvens och projektets tickfrekvens. `checkTails` söker nästa anslag och varnar för första möjliga överlapp där minst ett slag är nytt. Pattern följer en känd direkt upprepning via `RhythmReference::Cursor`. Vid hopp eller ändrad puls i frasen utelämnas taktskarven.
- Allt beräknas på redigeringstråden. Inga nya projektfält, bakgrundsjobb, beroenden eller ändringar i ljudmotorn. En bekräftad fras behöver inga sparade generatorvärden.

<a id="pattern-45"></a>

## Preview 45 · Fasta rytmmönster i en takt

- `RhythmSuggestions::figures` i `tracker/src/touch_suggest.h` anger fem fasta listor med steg, numrerade från 01. Pattern kräver 16 steg och Cycle av eller 16. Markeringen begränsar skrivytan. Den förskjuter aldrig mönstrets etta.
- `begin` använder samma ljudval och kontroll av lediga rader som Suggest rhythm. `rebuild` går igenom högst 30 platser och tar med mål som är lediga, markerade och saknar X. Ett spärrat slag lämnar en lucka. Even använder fortsatt en egen beräkning med valfritt antal slag.
- `touch_batch.inc` öppnar Pattern under Autofill. `touch_suggest.inc` börjar på Original, visar antalet träffar i markeringen och redovisar extra skrivna slag separat. Mönster, ljudval och X gäller under jämförelsen. Ändringar av förhandslyssningen går genom befintlig RhythmPreview.
- Apply kontrollerar redigeringens giltighet och alla mål före skrivning. Nya rader får not, instrument, nivå och eventuell Slice i en gemensam ångra-åtgärd. Varken ljudtråd, Evolve eller CCT får något nytt tillstånd för mönster.

<a id="reference-44"></a>

## Preview 44 · En referens för Autofill

- `RhythmReference::scan` i `tracker/src/touch_reference.h` läser arrangemanget vid spårval på redigeringstråden. Den går från vald Song-rad till slutet av vald fras, högst 16 × 128 steg per spår. `playbackNextChainPosition` delar befintlig positionsberäkning med spelarens framförhållning för timing. `sourceStep` och `nextPhase` beräknar respektive spårs källrad. Spelaren behåller sitt tillstånd.
- För varje källrad i målfrasen registreras referensslag, luckor och osäkerhet i tre masker. Samma rad kan förekomma flera gånger. Blandade utfall och avslutad referens hoppas över. Ett begränsat uppslag framåt skyddar slutet på målfrasen när en följande not ärver instrument eller nivå. Spår som också använder målfrasen utesluts. Hoppen HOP och SNG samt GRV, GGR och SPD i det avlästa området stoppar jämförelsen.
- `RhythmSuggestions` begränsar kandidaterna innan de rangordnas. Största avstånd till egna eller tillagda slag prioriteras, därefter ett återkommande motiv vid jämn längd och sedan puls eller motrytm. Mellan lika poäng vinner det tidigaste steget. De namngivna relationerna är valbara även när ett enskilt resultat råkar sammanfalla med Even, Push eller Answer.
- `touch_suggest.inc` håller referensen lokalt. Reglaget ändrar mängden utan ny sökning i projektet. Förhandslyssning använder ordinarie RhythmPreview. Apply jämför position, ändringshistorik och referensens masker igen före den gemensamma ångra-åtgärden. Inga nya fält i CCT, inga nya beräkningar av förslag på ljudtråden.

<a id="suggest-43"></a>

## Preview 43 · Rytmförslag i markeringen

- `touch_suggest.h` bygger `RhythmSuggestions` på redigeringstråden. Fasta masker täcker 1–128 steg. Endast markerade, lediga källrader inom Cycle är kandidater. `evolveFill::blank`, Evolve-skydd och kontroll av efterföljande ärvd nivå eller instrument begränsar luckorna. Ljud hämtas från uttryckligt angivna noter och valt instrument. Bara not, instrument, nivå och eventuell uttrycklig Slice följer med.
- Even söker en rotation av `Euclid::pulse` som passar befintliga slag och fördelar återstoden i luckor. Push viktar sextondelen före en ledig fjärdedel och åttondelar mellan pulsslagen. Answer prioriterar motsvarande plats en halv markering bort och varierar slutet. Alla tre beräknas från originalet vid ändrad täthet eller spärr. Identiska utfall visas en gång. Ingen ny slump eller rytmanalys körs på ljudtråden.
- `touch_suggest.inc` öppnas bara inifrån Autofill. `RhythmPreview` använder samma radtillägg som `writeBatch`. Original, tillbaka och avbryt återställer vanlig publicering. Vid Apply kontrolleras spår, Song-rad, Chain-rad, fras och historikrevision samt alla målrader före första tillägget. En helt ny fras skapas först vid Apply. `EditHistoryScope` håller ihop åtgärden. CCT 45 är oförändrat.
- Förstudien nedan beskriver även möjliga spårrelationer. Preview 43 beräknar bara den aktuella markeringen.

<a id="groove-study"></a>

## Groove i Phrase · Förslag efter Preview 42

- [Experimentets metod och gränser](docs/AMBR_GROOVE_STUDY.md). Lyssningsprovet använder en 16-stegsmodell, helt fristående från editorn. Provets vikter är hypoteser. De får inte styra ljudtråden. Inget CCT-fält har tillkommit.
- En framtida Suggest kan bygga en lista med radändringar utifrån ett stabilt original, urval, valda instrument och en enda vald referens. Kontrollera `evolveFill::blank`, pauser, källgränser, uttrycklig SLI och om en efterföljande ton ärver instrument eller volym. Skydda även toner vars svans skulle kapas. Om sammanhang saknas används endast oberoende alternativ. Visa aldrig samma resultat två gånger.
- Referensen bör avse samma tid i arrangemanget, med hänsyn till Song, Chain, varierande fraslängder och `Phrase::sourceStep`. Begränsa analysfönstret. En återanvänd källrad kan möta olika anslag. Undvik att skapa dolda länkar när spår eller urval ändras. Skilj en statisk redigering från löpande Interaction, Evolve, Drift och de befintliga GRV/GGR-kommandona.
- `Batch::rhythm()` inkluderar inte dagens Autofill. En framtida förhandslyssning behöver ett eget utkast på redigeringssidan. Hantera referensbyten, sena ljudhändelser och avbrott. Bekräfta samma ändringslista först efter kontroll av radidentitet och original, inom en enda historikåtgärd enligt `writeBatch` i `screen_phrase.cpp`. Behåll befintlig hantering för delade referenser och Make unique. Skriv inte ärvd Swing till radens timing. Vanlig Autofill ska behålla sitt nuvarande beteende.

<a id="connect-live-42"></a>

## Preview 42 · Tonval i Connect

- `Plan::prepare` sparar de användbara källraderna i samma fasta stegmask som används för Euclid. `ScalePlan::connect` går igenom sammanhängande luckor vid uppbyggnad av den spårspecifika tonplanen. Den hämtar målet direkt efter luckan och kontrollerar att det finns i masken och har samma instrument. Ett avbrott, ett kommando eller slutet på Cycle bryter sambandet.
- Vid en enda planerad extraton byter Connect ordning på två redan tillåtna intervall om det första skalsteget mot målet går att nå. Källans finstämning, transponering och spårkvantisering ingår. Lika toner använder en grannton. Vid oklart mål eller aktiv Evolve Pitch behålls Near. Orsaken sparas i `Slot::link`. Inga nya dynamiska behållare eller sökningar per ljudram tillkommer. Planen byggs vid ny spårkontext eller ändring.
- `touch_activity.inc` visar valet i befintlig Scale-rad. Relative och Connect ersätter varandra. Aktiv Mutation behöver stängas av före Connect. Steps använder samma plan och visar målet i From. Anslagsstyrka och rang påverkas inte.
- Projektformat 45 använder värdet 2 i fältet som tidigare endast tog 0 för Near och 1 för Wide. Tidigare versioner läser fortfarande bara 0 eller 1. Läsaren kräver minst en aktiv Connect i format 45 och avvisar samtidig Relative eller Mutation i samma inställning. Utan aktiv Connect gäller tidigare formatval.

<a id="connect-42"></a>

## Inför Preview 42 · Connect i Fill → Scale

[Fristående försök](tools/ambr_connect/probe.cpp) med Preview 41. Inga ändringar i spelaren.

- `Plan::prepareFor` behåller källor och rytm. `ScalePlan::build` filtrerar luckor och väljer tillåtna intervall per spår. Försöket går sedan igenom den spelbara delen av frasen en gång på en kopia av Near. Det behöver endast föregående källa, en möjlig extrarad och ett antal. Ingen sökning vid anslag behövs.
- Två fullständiga, spelbara rader inom ett sammanhängande urval måste använda samma stämda instrument. Titta aldrig förbi kommandon, avbrott i markeringen eller slutet på Cycle. Koppla aldrig sista raden till nästa fras eller första raden. Vid exakt ett planerat extraslag mellan raderna utvärderas tonerna med `sampleBaseCents`, spårets transponering, kvantisering, Root Note och aktuell `fillKey`. Räkna vid högsta planerade täthet så att uppbyggnad och återgång har samma val. Nytt antal extraslag kan ge annan bedömning.
- Om de båda avrundade tonerna finns i skalan och en skalton ryms emellan, välj första skalsteget mot målet. Byt plats på två befintliga val endast om rätt intervall inklusive finstämning finns i listan. Near löser redan återgång till samma ton. Vid intilliggande toner eller otydligt mål används Near oförändrat. Om Scale saknar kandidater skapas inget nytt slag. Relative, Wide, Existing, Mutation, aktiv Evolve Pitch och andra oktavstorlekar än 12 lämnas som de är.
- Förslaget för appen är ett tredje val bredvid Near och Wide i den befintliga Scale-vyn. Relative är i dag en oberoende omkopplare. Förklara när Connect inte kan användas, utan att förlora användarens andra val. Visa källa, mål och skäl i `touch_fill_steps.inc` även med Accent. Använd samma tonplan för Steps, uppspelning, Freeze, Print och Save as Phrase.
- `scaleWide` och `scaleRelative` läses som flaggor i `project_io.cpp`. Ett nytt läge behöver versionsstyrd läsning och skrivning, med CCT 45 som möjlighet om numret är ledigt. Behåll den gamla serialiseringen utan Connect. Prova även Undo, Cancel, delade fraser med olika transponering och återladdning innan formatet fastställs.

<a id="accent-live-41"></a>

## Preview 41 · Accent i Velocity

- `chipnomad_lib/phrase_accent.inc` innehåller en gemensam beräkning för Beat, Offbeat och 3+3+2. De har lägeskoderna 4, 5 och 6. Koderna 0–3 är oförändrade. CCT 44 behåller fältordningen från 43. Läsaren kräver minst en aktiv Accent, giltigt läge och en nivå större än noll för detta läge. Utan Accent väljs tidigare minsta format för kvarvarande data. Valet görs efter kontrollen av Euclid även om en tidigare fras använder Euclid.
- `EvolveGroup` samlar spelbara skrivna positioner i befintlig genomgång. `evolveFill::Plan` beräknar kontrast vid förberedelse på producentsidan. `ScalePlan` utgår från de skrivna slagen och lägger till spelbara rangnummer efter Scale-filtrering per spår och transponering. Kontrasten vid full täthet sparas som första betonade rang, antal nåbara extraslag och förekomst av ett obetonat slag. Ingen extra slump, allokering eller sökning i frasen per anslag för det vanliga läget.
- Steget efter Cycle-mappning styr betoningen. I Fill är det extraslagets plats som räknas. En betoning behöver både en stark och en svag position. Givet m nåbara extraslag och första starka rang r används q = 0 för ett skrivet starkt slag, annars (r − 0,5) / m. Före q förblir alla nivåer oförändrade. Efter q dämpas övriga med 0,12 × mängd × (p − q) / (1 − q) dB. p följer befintlig Duration, Recovery och fryst tid. Follow Velocity räknar vid toppen före vila.
- Genererade slag beräknas i `resolve` efter Ghost med en enda extra faktor på den sammanlagda dämpningen. Ingångsnivån behålls för volymarv. Skrivna slag får faktorn via `evolveMultiplier`. Uppspelning, Interaction och frysta kopior använder samma ranglista. Print registrerar den verkliga anslagsnivån och styrkan före Memory. Steps läser målet eller den frysta tidpunkten.
- Pekpanelen visar valet vid expanderad Velocity. Vid fyra eller fler samtidiga parametrar får den öppnade inställningen låna övriga rader för att behålla transport och bekräftelse. Ingen permanent kontroll tillkommer. [Guide](docs/AMBR_EVOLVE.md#accent-live-41) · [Testresultat](TESTING.md#accent-live-41)

<a id="accent-41"></a>

## Inför Preview 41 · Accent, föreslagen beräkning

[Studie](docs/AMBR_ACCENT_41.md) och [försökskod](tools/ambr_accent/probe.cpp). Beslutet och implementationen beskrivs i avsnittet ovan.

- Ett val i Velocity. Använd källans stegnummer i frasen efter Cycle-mappning. För Fill avses alltid extraslagets plats och aldrig donatorns. Nollbaserade maskvillkor blir `i % 4 == 0`, `i % 4 == 2` respektive `i % 16 ∈ {0, 6, 12}`. Varken urval, borttagna steg eller Mutation ska flytta mönstret. Följ vald räckvidd för skrivna steg och aktiv Fill för genererade slag. Låt den senare följa Scale-filtrering per transponering.
- Kontrast kräver minst en möjlig betonad och en möjlig övrig position vid full täthet. Beräkna detta före vila för att undvika återkoppling från Follow Velocity. Håll slag som krävs för ärvda inställningar och Protect utanför ändringar i viloreglerna. Första betonade rang r är 0 för skriven position. Använd `q=0` för r=0, annars `q=(r-0.5)/m` för m nåbara extraslag. Inga möjliga betoningar ger neutral faktor. Ingen division med noll. Vid fas p från `evolveProgress` är faktorn 1 på betonade slag och fram till q. Övriga får `10^(-12 × amount/100 × (p−q)/(1−q) / 20)`. Detta prövar 0–12 dB utan förstärkning. Vid Duration och Recovery används samma kurva i båda riktningarna. Ingen egen klocka eller slump.
- En framtida ändring behöver dela beslut mellan `EvolveGroup::rank`, `evolveMultiplier`, genererade rader, `EvolveMemory::attack`, källavläsning i Interaction, `renderFrozenPhrase`, PhrasePrint, Steps och export. Särskilt viktigt är att hantera genvägen för liveFill och att Scale behåller sitt intervall. Applicera faktorn en gång på trim och källtrim. Behåll volymingången för senare ärvda steg, utan att förväxla visad volym med exakt förstärkningsfaktor. Förberäkna grupp och rang utanför renderingsslingan. Inga nya sökningar eller allokeringar per sampel.
- `EvolveSettings::VelocityMode`, CCT-kontrollen i `project_io.cpp` och menyernas ordning och kolumnantal är bundna till nuvarande lägen. Utöka dem uttryckligen vid framtida beslut. Se särskilt `touch_panel.h`, `touch_batch.inc` och `touch_surface.inc`. Behåll hela intervallet av gamla lägen och skriv fortsatt det lägsta nödvändiga formatet för äldre innehåll.

## Preview 40 · Euclid i Evolve Fill

- `evolveFill::Plan::prepare` bygger först Current med samma villkor och rang som tidigare. I Euclid räknas användbara skrivna anslag i markeringen som fasta. Alla lediga kandidater har redan en säker tidigare källa. Rader med annan information, mellanrum utanför markeringen och inaktiva rader i Cycle får aldrig rang. Ett avbrott i markeringen bryter källkedjan.
- `phrase_euclid.h` använder ett varv på n steg, hela Cycle eller frasen. k är antalet fasta slag plus så många begärda extraslag som ryms. Vid rotation r har steg i en puls om `(((n+i-r)%n)*k)%n < k`. Auto maximerar antalet nåbara pulser med lägsta rotation vid lika resultat. Fyll målpulser först, sedan andra tillåtna luckor. Största cirkulära avstånd till närmaste redan placerade slag vinner, därefter lägsta stegnummer.
- Om summan av de kvadrerade cirkulära avstånden vid full täthet blir större än i Current behåller Auto hela Current-ordningen. Manuell rotation åsidosätter jämförelsen. Alla lägen bevarar skrivna steg. Justering av måltäthet eller rotation ger en ny beräkning. Vid oförändrat mål lägger Duration till slag i fast ordning och Recovery tar bort dem baklänges.
- Planering sker på producenten och i redigeraren före ljudvalet. O(n²), fasta arbetsfält för högst 128 steg, inga nya allokeringar på ljudtråden. `chooseExisting` ser den färdiga rangordningen. Scale behåller sin linjära filtrering per uppspelningstillfälle. Steg som saknar giltig ton kan ersättas av senare rang. Snapshot i Steps, Freeze, Save as Phrase och Print delar samma beslut via befintliga vägar.
- `FillSettings::rhythm` lagras i CCT 43 som ett decimalt fält per aktiv Fill efter eventuell Mutation. 0 betyder Current, 1 Auto och 2–129 manuell rotation 0–127. En förkortad cykel använder rotation modulo längden. Sparat ursprungsvärde behålls vid ren visning. Den högsta nödvändiga versionen väljs över alla fraser. Version 43 kräver minst en aktiv Euclid. Äldre filer läser in Current.
- Rhythm delar raden med Ghost. Detaljen lånar platsen för Ghost och Mutation. Steps visar vald rotation och anpassning i den befintliga raden för synligt intervall. Inga förändringar i radkommandot EUC, mixer, sampling eller DSP.

## Preview 39 · Läsning av Fill i Evolve

- `EvolvePanel` delar Progress-raden i detaljläget för Fill. Steps lånar panelen utan fler permanenta rader. Listan och Protect delar kontaktlogik. En rörelse som passerat tröskeln kan inte välja ett steg när fingret lyfts. `listedStep` ger SDL rätt fyrgrupp efter rullning. Timingindikatorn är fortfarande specifik för Phrase.
- `touch_fill_steps.inc` beräknar ett ögonblick vid öppning på gränssnittstråden. `Batch::evolveValues(true)` och `Plan::prepareFor` begränsar Mutation till rätt antal extraslag. `ScalePlan` tar hänsyn till projekttonart, lokal tonart, spår och transponering i vald Chain-position. `resolve` avgör om ett extra är aktivt. `sourceAt` ger den valda källraden.
- Target använder `evolveRise`. Frozen använder `frozenTick`. Bypass avstår från extraslag. Den färdiga listan lagrar bara presentationstext och markeringar för högst 128 steg. Den behåller inga ljudpekare. Återöppning bygger om underlaget. Val och rulläge tillhör den öppna redigeringen.
- Öppning, markering, rullning och återgång sätter inte `rhythmDirty`, anropar inte projektets skrivväg och ändrar inga inställningar i frasen. Framtida stöd för rapportering av verkliga anslag kräver separat tids- och versionskoppling.

<a id="evolve-design"></a>

## Evolve · Förslag till läsvy för Fill

[Design- och arkitekturförstudie](docs/AMBR_EVOLVE_DESIGN.md) · [Kontroll av källval](TESTING.md#evolve-design)

Detta är en rekommendation efter 38a. Ingen produktionskod är ändrad.

- Låt en tillfällig lista i Evolve låna panelens yta via Progress. Behåll indikatorerna i Phrase. Låt vald rad och rulläge vara lokal information som aldrig köar ljuddata eller ändrar Undo.
- Läs planen för exakt utkast och sammanhang. Använd Plan::prepareFor med Batch::evolveValues(true) på gränssnittssidan vid relevanta ändringar. För Scale krävs även rätt tonart, skala, spår och transponering. Behåll samma beräkningsväg för rang, givare och upplöst rad som i motorn.
- Repeat-ankaret gör en lucka möjlig. Existing kan välja en annan givare. Redigerarens breda lista över möjliga alternativ har en annan uppgift än den begränsade planen vid Mutation. Den bör inte användas direkt för att förklara en spelad källa.
- Prioritera Target vid första fulla läget och Frozen vid sparad tid. Innan en löpande plan visas måste status kunna knytas till rätt version och förekomst av frasen. Beräknade val och genomförda anslag har olika tidsreferens. Behåll Apply, Cancel, Freeze, Print och filformatet oförändrade.

## Preview 38a · Step Editor och projektuppdateringar

- `StepEditor::limitUs` följer `timingTicks` i phrase_timing.inc. Horisonten är ett beat eller 250 ms beroende på vilket som är längst, högst 50 ticks och 20 sekunder. Den relativa gesten utgår från originalet. Det absoluta reglagets mittdel ägnas åt ±100 ms. Värde och reglage använder motsvarande omvända beräkningar.
- Den sammanlagda tiden beräknas i mikrosekunder före avrundning i ticksvyn. Ursprungliga tickfält och wideTiming bevaras vid återgång till start. Nya hela tickvärden utanför ±5 lagras med befintliga wideTiming i absolut tid. Enhetsbyte i sig skriver inget.
- Inmatningen använder senast publicerade PlaybackStatus för valt spår. Vid stopp används projektets groove 0. Ett växlande groove med andra hastigheter än sex ticks per steg behandlas försiktigt över hela mönstret. I öppen panel omprövas förutsättningarna på gränssnittstråden. En pågående ms-inmatning avbryts om enheten blir otillgänglig. Övriga fält och utkast ligger kvar.
- `GridContact` skiljer tröskeln som avbryter ett tryck från tröskeln för en avsiktlig sidoförflyttning. Det krävs minst 1/18 av bredden, minst 12 bildpunkter, och mer än dubbelt så stor rörelse i sidled. När scrollning har valts kan rörelsen inte övergå i en ändring.
- `pending` avser ett oskickat utkast. `previewSent` blir sann när ljudkön har accepterat en ändrad fras. Flaggan ligger kvar fram till stängning även om senaste utkastet återgått till originalet. `closeSteps` begär uppdatering vid bekräftad ändring eller tidigare skickat utkast. Övriga uppdateringar påverkas inte.

## Preview 38 · Step Editor

[StepEditor](tracker/src/touch_step_editor.h) behåller ett enda frasutkast på gränssnittstråden. En StepMask per parameter innehåller de valda, spelbara rader som ljudmotorn stöder. Redigeringen använder befintliga PhraseRow och StepDynamics. Oförändrade parametrar behåller bland annat Print-kopians gain, sourceGain, start, pitch och låsta ljudområde. En ny absolut tid i ms sparas i mikrosekunder via befintlig wideTiming. Heltalsticks följer den befintliga musikaliska klockan. Inget nytt projektformat och ingen ändring av DSP.

GridContact låser riktningen vid första tydliga rörelsen. En avbruten vågrät gest kastar utkastet. Ett släpp bekräftar direkt. Vid redigering i panelen bekräftar Done flera rader tillsammans. touchCommitSteps använder samma kontroll av skrivbarhet, kopiering vid behov och historik som övriga ändringar i Phrase. Skärm, spår, fras och historikrevision kontrolleras före ändring.

Under uppspelning skickar publishPlaybackSnapshot fras och groove via chipnomadQueueRhythmPreview. Om en full uppdatering redan behövs används chipnomadAuditionPhrase. En full kö gör att utkastet skickas på nytt vid nästa uppdatering. Vid avslut publiceras projektets bekräftade värden. EvolveMarks beräknar finförskjutningen med motorns egna funktioner i befintlig genomgång av raderna. Det tillkommer ingen väntan eller grafik på ljudtråden.

## Preview 37 · Print to Phrase

[PhrasePrint](chipnomad_lib/phrase_print.h) har plats för en tagning på 128 steg och ligger i ljudmotorns kommandokö. Gränssnittet skickar spår, frasnummer, transponering och antal takter. En atomisk flagga med release/acquire överlämnar ägarskapet till ljudtråden och sedan tillbaka. Ljudtråden väntar aldrig på skärmritning. Cancel signalerar avbrott och en ny begäran kan tas emot först när föregående överlämning är klar. Ingen ljudfil, filåtkomst eller ny dynamisk minnesallokering behövs för själva tagningen.

- Före transportsteget väljs första nominella takten. Under uppspelning avvaktar Print en ny 16-stegsgräns. Redan reserverade tidiga anslag får passera. Från stopp startar gränssnittet den valda frasen som en tillfällig loop.
- Varje förekomst identifieras med spårets gridStep eller liveGrid. Timing läses vid motorns tidsbeslut, före kombination med Drift och Swing. Väntande anslag kan tillhöra föregående eller nästa takt. Återkommande Cycle-rader får separata platser. Vilande slag markeras efter kontrollen av nästa nots behov av ärvda värden.
- Vid en spelad samplenot hämtas den aktuella raden, inklusive eventuell Fill. Anslagsstyrka före och efter Memory hålls isär. Samplingsröstens startförflyttning omvandlas till mikrosekunder eller ett avgränsat ljudområde. Pitch, trim och timing återanvänder befintliga fält. Fördröjda händelser för sista takten får slutföras innan resultatet lämnas till redigeraren.
- [Print-vyn](tracker/src/touch_print.inc) visar längdändringen före bekräftelse. [makeUnique](tracker/src/touch_song.h) kopplar en ny fras till aktuell plats i Chain eller Pattern och vid behov en ny Chain till Song. Hela åtgärden har en ångrapost. Källan ändras aldrig av Print. Format och gamla projekt behåller befintliga läs- och skrivvägar.

## Preview 36a · Tillfällig Freeze och radmarkeringar

Ljudtråden behåller en extra räknare per spår för den enda fras som provlyssnas. Första tillfälliga Freeze tar en kopia av tiderna. Varje spår räknar vidare i bakgrunden bara när just den frasen är aktiv. Unfreeze låter provlyssningen gå vidare från fryspunkten. En full projektpublicering med bekräftat frasnummer behåller provlyssningens klockor och Memory. Vid Cancel gäller den ursprungliga tidslinjen och ordinarie Memory-historik. Transportstart nollställer räknarna. Fryst tid i projektet följer fortfarande frasen.

Uppspelningen har kvar skyddet för nästa ärvda not. playbackRequiredHits går på gränssnittstråden igenom källraderna i spelordning och använder spelarens sökning över frasgränser för det sista slaget. Undantagen tillämpas efter rangordning så att inget annat slag flyttas till vila. Om en Cycle-rad fyller olika roller inom ett varv visar Phrase att den kan höras. Kopian behåller villkoret så att spelaren kan avgöra vid varje förekomst. Pitch-vyn jämför även spår, transponering samt aktiv grundton och skalmask vid återanvändning av tonhöjdsberäkningen.

## Preview 36 · Scale i Fill

[ScalePlan](chipnomad_lib/phrase_fill_scale.inc) använder Repeat-planens källor. I en separat, fast tabell per spår lagras högst fyra intervall i cent för varje lucka. Förstahandsriktningen beror på frö och luckans ordningsnummer. Near börjar med minsta avstånd på respektive sida, Wide med största. Samma halvton utesluts även om finstämningen behöver korrigeras. Alla slag inom samma lucka delar beräknat tongitter. Ogiltiga källor hoppas över. Till skillnad från förstudien behålls inbördes prioritet bland övriga luckor när någon källa saknar mål. Detta begränsar arbetet till linjära genomgångar av högst 128 steg vid kontextbyte.

[PitchTargets::selectScale](chipnomad_lib/phrase_pitch.h) delas med Evolve Pitch. Tonen utgår från Root Note plus samplerinställningar, nottabell, tillämplig Chain-transponering och aktiv kvantisering. Relative använder intervall från noll. Det kräver en skala men ingen känd ton. Den valda tonarten läses oberoende av äldre pitchMode. Den delade frasens inställningar kombineras med spårets transponering, även när nästa Chain-rad läses tidigt. Förhandsvisning, projektbyte och omstart ogiltigförklarar spårens tabeller. Inga nya dynamiska behållare behövs i ljudtråden.

[mutationIndex](chipnomad_lib/phrase_fill.inc) används för både källor och intervall. Samma klocka, ordning, Amount, Every och Return gäller. Live växlar ett i förväg beräknat intervall efter regionval genom samma kod som en utskriven pitchCents i [attack](chipnomad_lib/chipnomad_lib.cpp). Slaget behåller Ghost Notes, ursprunglig volym och Slice. Skrivna noters Pitch, Start och Memory appliceras inte på nytt på extraslagen. [renderFrozenPhrase](chipnomad_lib/phrase_evolve.h) använder samma upplösning för aktuell plats. Den sparade raden behåller källnoten och har ett separat tonintervall även när en annan siffra i notkolumnen kunde ha gett samma ton. Det bevarar chopval och finstämning.

**CCT 42.** Endast projekt med aktiv Scale kräver formatet. Efter Fill-masken väljer 0 Repeat, 1 Existing eller 2 Scale. För 2 följer omfång 2/5/7/12, Wide 0/1 och Relative 0/1. För 1 och 2 följer befintliga mutationsfält. Frasens ownKey tillåts utan pitchMode endast med Scale. Den nya läsaren kontrollerar källtyp, fältgränser och att format 42 innehåller Scale. Formatvalet söker igenom alla fraser även efter en befintlig Mutation.

## Preview 35 · Mutation i Fill

[Plan](chipnomad_lib/phrase_fill.inc) bygger vidare på Existing. Vid framtagning av källraden för varje lucka finns redan den närmaste användbara raden för varje ljud i samma område. Mutation sparar alternativa rader i cirkulär ordning från valets efterföljare. Källornas styrka, Slice och gränsskydd följer Existing. Lagringen använder ett byte per alternativ, högst 4 096 källindex för 128 steg, samt en liten post per steg. Vanlig uppspelning utan Mutation behöver inga listor. Editorn förbereder alla rangordnade luckor för att kunna ändra Fill direkt.

**Realtid.** Producenten bygger planen för projekt och förhandslyssning. Vid köbyte växlar [ljudmotorn](chipnomad_lib/chipnomad_lib.cpp) plan med den övertagna platsen. Den gamla lagringen kan återanvändas eller frigöras på producentsidan. Ingen PCM-kopia behövs. Ett uppslag använder frasens aktiva tid per spår inklusive tidiga frågor om anslag. Ingen slumptalsström förbrukas. Freeze låser tiden med timeAt. Live, export och renderFrozenPhrase använder samma resolve.

**Tid och turordning.** Första bytet sker ett helt intervall efter uppbyggnaden. Beräkna antal hela intervall efter evolveRise, multiplicera med antalet valda byten och fördela turerna i stegordning. Använd 64-bitars mellanresultat. Källor som tillfälligt inte hörs vid Recovery behåller turordningen. Med ett enda alternativ växlar källan mellan de två ljuden. Vid flera alternativ fördelas R återgångar på 100 avgångar, med fröbestämd startfas. När kvoten heltalsdividerad med 100 + R växer väljs ursprunget. Övriga turer roterar bland de andra källorna. [Förstudien](docs/AMBR_EVOLVE_MUTATION.md) beskriver jämförelsen.

**CCT 41.** Efter Existing-flaggan på en aktiv Existing-fras följer antalet byten. Vid positivt antal följer även 1, 2, 4 eller 8 takter och 0–100 % i steg om 25. Antalet kan inte överstiga sparat Fill. Projekten kräver minst en aktiv Mutation för version 41. Äldre inställningar läses med noll byten. FillSettings förblir ett värde utan pekare för Undo och kopiering. Ingen separat historik lagras.

## Preview 34 · Källor till Fill

[Plan::prepareFor](chipnomad_lib/phrase_fill.inc) förbereder Repeat först. Existing behåller samma rangordning och byter endast källindex. Varje sammanhängande område inom urval och Cycle får egna grupper per instrument och not eller effektiv chop. Giltig Slice har företräde. För varje extraslag i aktiveringsordning väljs den minst använda tillåtna gruppen. Vid lika antal prioriteras ett annat ljud än Repeat och därefter ett stabilt val från frö och steg. Närmaste källrad i vald grupp ger styrkan. För samma grupp som Repeat behålls dess källrad. Ghost Notes skalas på målsteget.

En baklängespassage markerar luckor före en ofullständig rad eller slutgräns. Här måste instrument, ursprunglig volym och Slice-kommando matcha Repeat så att nästa rad kan ärva rätt inställningar. Urvalet tar kvadratisk tid och linjärt temporärt utrymme för högst 128 steg på producentsidan. Ljudtråden använder samma två fasta tabeller som i 33. Editorn beräknar första rang med ett alternativ för att kunna visa källvalet. Förhandskön, projektkön och Save as Phrase utgår från samma algoritm. Freeze låser tiden. Projektet sparar regler och frö. Efter ändringar av underlaget beräknas källorna på nytt.

**CCT 40.** För varje sparad Fill med positivt antal följer en flagga för ljudval efter de fyra intervallorden. 0 betyder Repeat och 1 Existing. Utan Fill skrivs ingen sådan flagga. En fil märkt 40 måste ha minst en fras med Existing. Äldre format ger Repeat. När bara Repeat används av Fill kan skrivaren välja 39 igen.

## Preview 33 · Fill, Repeat och Ghost Notes

**Urval.** EvolveSettings har en separat FillSettings med områdesmask som även innehåller luckor. Den vanliga notmasken används för övriga Evolve-parametrar. Fill utesluter Thin och Build under uppspelning. Deras tidigare val och skydd kan återanvändas. Cycle begränsar källraderna. En omarkerad eller upptagen rad bryter kedjan tills nästa godkända samplenot.

**Plan och uppspelning.** [Plan](chipnomad_lib/phrase_fill.inc) förbereder två tabeller med högst 128 positioner, källa och rang. Ursprungliga noter delar upp luckorna. Steget med störst avstånd till närmaste gräns väljs först. EvolveBeatPriority avgör lika avstånd. Beräkningen är kvadratisk vid ändring och sker hos producenten i projekt- eller förhandskön. Ljudtråden får planen ihop med rätt fras. Vid uppspelning räcker ett uppslag, ett gränsvärde från spårets Evolve-tid och en lokal rad. Inga nya PCM-kopior eller heapallokeringar per slag.

**Ljud.** En temporär rad går genom sequencern efter Cycle och före groove. Repeat hämtar skriven not, instrument, grundnivå och eventuellt SLI. En stabil funktion av frö och målrad anger Ghost-nivån. StepDynamics skiljer ursprunglig ingång från hörbar förstärkning, så nästa ärvda not behåller grundnivån. Spåret behåller en egen kopia för uppskjutna anslag och Interaction. Extraslagen påverkar den spelade rösten och kan vara källa till Interaction. De räknas inte som nya valda rader för Memory, Pitch, Start, Timing eller Velocity. Freeze använder fryst tid. Save as Phrase räknar från oförändrad källa och skriver resultatet i en kopia.

**Format.** CCT 39 utökar Evolve efter fälten för CCT 38. Noll innebär ingen Fill på frasen. Annars följer efter antalet 1–127 en Ghost-flagga, två ordnade gränser 1–99 och fyra decimala 32-bitarsord för området, lägsta stegen först. Ogiltiga intervall, tom mask och bitar bortom längden avvisas. Utan Fill väljs tidigare minsta format.

## Preview 32 · Evolve Activity

EvolveSettings använder ett enda fält för ordningen. 0 och 1 återger tidigare val utan konvertering av notdata. CCT 38 utökar fältet med 2–5 för Random, Rotate, Wander och Wave, följt av Build och fyra 32-bitars skyddsmasker i decimalform. Läsaren kräver att skydden ingår i frasens markering och avvisar otillåtna kombinationer innan projektet ersätts. Tomma sampleavsnitt är giltiga även när enbart Activity kräver 38. Utan nya uppgifter väljs lägsta format enligt befintliga regler.

EvolveGroup räknar spelbara källrader inom Cycle. Ordning och avstånd beräknas på hela urvalet. Skyddade rader hoppas över när vilorna delas ut. Antalet vilor begränsas till minsta värdet av ordinarie mål och antal oskyddade rader. Thin använder Evolve-förloppets andel, Build använder dess komplement. Ny ordning beräknas deterministiskt vid ett nytt förlopp eller byte av indata. Sorteringen använder en fast array med högst 128 poster. Interaction använder fortsatt sin egen grupp med neutral ordning.

Ljudmotorn, Phrase-markeringar, Protect och den frysta kopian delar beslutet i EvolveGroup. Protect använder samma redigeringsutkast som övriga parametrar. Scrollning äger pekhändelsen till släpp. Enbart ett stilla tryck på en tillgänglig rad växlar skydd. Gå tillbaka med Done före Apply. Avslut med Cancel återställer den sparade frasen. [Förstudie](docs/AMBR_EVOLVE_ACTIVITY.md) och [användning](docs/AMBR_EVOLVE.md#activity-32).

# AMBR 0.3.0 Preview 31g · Beat 1

**Läge och lagring.** [BeatMarker](tracker/src/touch_beat_marker.inc) håller en egen vy över den trimmade samplingen och en enda position i absoluta ljudramar. Den används från Sample och Instr i [Sample info](tracker/src/touch_sample_music.inc). Positionen visas i millisekunder relativt trimstart. Inmatade värden avrundas en gång till närmaste ram. Set under vågformen flyttar förslaget till utkastet för Sample info. Apply använder befintliga SampleMusic i instrumentet. Lagring, CCT, CNI, ljudmotor, uppspelningshastighet och lokala Evolve-inställningar är oförändrade.

**Gester.** Samma WaveArea, WaveWindow och vågformsritning som i andra ljudvyer begränsar arbetet per bildruta. Ett drag nära ettan utgår från ursprunglig position och fingrets förflyttning. När bilden är förstorad panorerar drag längre bort. Två fingrar avbryter eventuell påbörjad förflyttning, stoppar provet och zoomar kring mittpunkten. När bara ett finger återstår ignoreras det tills även det lyfts. Avbrott återställer position och zoom från gestens början.

**Ljud.** Under rörelse startar ett nytt prov om positionen flyttats och minst 130 ms gått sedan trycket eller föregående prov. Ett snabbprov omfattar upp till 100 ms. Vid släpp eller tryck spelas ett slag beräknat från källans tempo, alternativt 500 ms om tempo saknas. Varje prov slutar senast vid trimslutet. Den befintliga förhandslyssningen i RegionPreview använder samplingens egen frekvens och en kopia av parametrarna. PCM läses från samma ljud. Ingen ny analys eller filåtkomst sker vid dragning.

# AMBR 0.3.0 Preview 31f · Harmonic Chop

**Analys.** [Harmony](tracker/src/touch_harmony.h) läser endast trimmat ljud. Redigeringstråden kopierar upp till 256 KiB åt gången. En separat uppgift med egen PCM-kopia gör spektrumanalysen. Avbrytning sätter en atomisk flagga. En ny körning väntar in föregående uppgift genom att kontrollera dess status mellan bildrutorna. Ljudtråden deltar aldrig. Instrument, pekare, trimgränser, format, källidentitet och redigeringshistorik kontrolleras. Före visning jämförs även kopian blockvis med ljudet. Det fångar bland annat ändrade värden mellan de punkter som används av källidentiteten.

**Klangbyte.** Samma spektrumberäkning som för tonartsanalys använder 200 ms per fönster med 40 ms mellan startpunkterna. Kanalernas effekt räknas var för sig. Efter korrigering för stämning jämförs tonklassprofiler 80–200 ms på var sida om varje möjlig gräns. Glesa eller för svaga fönster filtreras bort. Avståndet mellan profilerna minus respektive sidas spridning ska vara minst 0,28. Strict kräver dessutom två olika treklanger. De tre tonklasserna ska tillsammans stå för minst 76 % av profilen, den svagaste för minst 10,5 % och marginalen mot nästa kandidat ska vara minst 9 procentenheter. Varje läge grupperar toppar inom 240 ms och behåller minst 320 ms mellan inre snitt före eventuell justering mot slag.

**Redigering.** [Vågformen](tracker/src/touch_harmony.inc) håller fyra tillfälliga listor över flyttade markörer för Strict och More cuts med eller utan Follow beat. Slag räknas i absoluta ljudramar från källans första slag med BeatGrid. Förflyttningen är högst 50 ms och gränserna måste ligga i ordning. Endast Apply för över de synliga markörerna till instrumentets vanliga sliceBounds via befintlig ångring. Analysvärden, arbetslägen och alternativa markörer sparas aldrig i projektet. Varken ljudmotorn eller projektformatet kräver ny kod för uppspelning.

# AMBR 0.3.0 Preview 31e

**Samma tidsaxel.** [BeatChop](tracker/src/touch_beat_chop.h) läser källinformationen för aktuellt instrument och trimområde. Varje punkt beräknas från första slagets absoluta PCM-ram med samma BeatGrid::frame som Evolve. Taktmåttet är 4/4. En takt motsvarar sexton sextondelar. En tabell med sex intervall ger ett förslag nära åtta delar, exklusive upptakt. Vid lika avstånd väljs det längre intervallet. Rester på högst 5 ms vid kanterna slås samman med närmaste del. Fler än 128 delar eller färre än två blockerar Apply.

**Smart Beat.** Gränser beräknas en gång per val. Varje inre punkt efter första slaget får ett lokalt sökfönster om högst 40 ms per sida, begränsat till 20 % av kortaste intilliggande intervall. Toppar mäts över båda kanalerna i block nära 1 ms. Kandidater måste överskrida dubbla toppnivån från de sex föregående blocken plus 128 PCM-enheter. Bland ökningar på minst en fjärdedel av den starkaste ökningen används den närmaste. Sökningen utgår alltid från ursprungliga intervall. Den körs på redigeringstråden med fast arbetsminne. Ljudtråden gör ingen anslagsanalys.

**Utkast.** ChopEditor återanvänder sin InstrumentSample-kopia och pekar på samma ljuddata under dragning, zoom och provlyssning. Apply kontrollerar ljudkällan, sparar en historikpost, kopierar den befintliga typen av snitt och deras positioner och stänger av Stretch som vid Equal. Inget läge behöver sparas för att få exakt samma snitt vid återöppning. Cancel återgår till Chop. Om BPM saknas öppnas Sample info först. Apply där sparar källinformationen separat, även om man senare avbryter snitten.

# AMBR 0.3.0 Preview 31d

**Gemensam källa.** InstrumentSample har en valfri SampleMusic med källidentifierare, första slagets absoluta PCM-ram, BPM i tusendelar och en kod för dur eller moll. Koden 0 betyder okänd tonart, 1–12 dur och 13–24 moll från C. Textfältet `- AMBR music` sparas i CCT och CNI med samma läsare. Det saknas i äldre filer och ignoreras av äldre läsare som kan öppna respektive projektversion. Inga nya krav på CCT-version och ingen ändring av ljudmotorns beräkningar.

**Analys.** [Library](tracker/src/touch_sample_music.h) hanterar en bakgrundsanalys i taget för aktuellt ljud. Arbetaren får kopior av avgränsade PCM-utdrag. Den återanvänder Beat för tempo och fas samt Musical Key för tonart. Rankningen behåller båda parallelltonarterna i den befintliga listan och pekar separat ut den starkaste kandidaten. Resultatet kontrolleras mot utdragen före publicering. Förslag ligger i en tillfällig tabell per instrumentplats och rensas vid projektbyte. Varken ljudtråden eller projektfilen får automatiska ändringar.

**Korrigering.** [Sample info](tracker/src/touch_sample_music.inc) arbetar på ett utkast med kontroll av ägare, ljud och historik. Apply lagrar källvärden. Sökväg, chops, pitch och effekter ingår inte i identifieraren. En ändrad trimgräns bryter kopplingen. Ny fil och ny inspelning nollställer fälten. Instrumentets ursprungliga grundton förblir separat.

**Evolve.** Beat använder i första hand frasens befintliga BeatSource, därefter sparade källvärden eller tillgängligt analysförslag. Det tidigare lokala analysjobbet finns kvar när förslag saknas. Use … BPM kopierar både tempo och etta till utkastet. Pitch visar en genväg när markerade spelbara toner har en gemensam instrumentplats. Valet kopieras till This Phrase. Vanligt Apply och Cancel i Evolve gäller fortfarande. En senare ändring i Sample skriver inte över ett lokalt val.

# AMBR 0.3.0 Preview 31c

**Tempo.** [Analysatorn](tracker/src/touch_tempo_detect.h) används av Instrument och Beat. Den tidigare trebandspassagen får första försöket. Vid oklar puls mäts positiva spektralförändringar i ett Hann-fönster över 512 nedprovade ramar var tionde millisekund. Beräkningen använder redan inkluderade Signalsmith Linear, summerar kanalernas effekt och jämför mot föregående spektrums närliggande frekvenser. En lokal tröskel filtrerar topparna före den befintliga periodanalysen. Inga intervall räknas över luckor mellan utdragen. Båda metoderna kräver minst fyra anslag. Motstridiga tempon i början och slutet kan fortfarande ge Tempo varies. Extraanalysen sker på befintlig bakgrundstråd och kan avbrytas.

**Utkast.** Ett spektralt förslag visas som Estimate. En begäran om ny analys går via Queued och Working. Ett tidigare giltigt BPM ligger kvar om omanalysen misslyckas. Manuell inmatning har företräde. Tillfällig säkerhetsmarkering och manuell placering av ettan i pågående redigering ändrar inga CCT-fält. Godkända värden lagras i befintliga fält.

**Realtid.** [readingStamp](chipnomad_lib/evolve_cut.h) tar med samma avrundade låttempo som längdberäkningen för rörliga utsnitt i Song beats. Både motor och visning kontrollerar detta inklusive fördröjda anslag. [applyRhythm](chipnomad_lib/chipnomad_lib.cpp) räknar om grupper med den redigerade frasens ID på alla berörda spår. Byte av projekttonart och full publicering invaliderar fortfarande alla grupper. Ingen ny allokering i renderingen.

# AMBR 0.3.0 Preview 31b

## Beat Selection

[Interaktionsmodell och förstudie](docs/AMBR_BEAT_SELECTION.md) · [Guide](docs/AMBR_EVOLVE.md#beat-selection).

[BeatGrid](chipnomad_lib/beat_grid.h) arbetar på absoluta PCM-ramar. Varje gräns räknas från första pulsen med 64-bitars heltal och en enda avrundning. Ett gridsteg är 1, 2, 4, 8, 16 eller 32 fjärdedelar av ett källslag. Första och sista möjliga index räknas direkt. From och To flyttar aldrig ettan. Vid Grid-längd får den sista biten bli upp till 5 ms kortare bara vid verkligt filslut utan kortare To. Manuellt skurna slut och fasta längder får ingen sådan tolerans. Song beats använder projekttempot. Den befintliga rösten läser valda ramar utan ny tidssträckning.

[Sample Start](chipnomad_lib/evolve_cut.h) utgår från närmaste användbara rutnätsstart till notens ursprungliga region och väljer med befintliga fem rörelser. Random per anslag delar omvalet med Transient. Arbetet på ljudtråden kräver ingen analys, ny minnestilldelning eller lista över slag. Ritningen visar högst 128 fördelade markeringar i synligt intervall. Det påverkar inte vilka utsnitt som kan höras.

[Analys](tracker/src/touch_beat.h) återanvänder topparna från 30b i samma avbrytbara beräkning på en privat kopia per instrument, ett jobb åt gången. Fasstödet räknas på hela utdragens verkliga tidslägen. Ett fasförslag kräver minst fyra toppar och 60 % av vikten inom det minsta av 25 ms och 12 % av perioden. Vid otydlig fas men tydligt tempo placeras ettan vid trimstart. En upptakt kan fortfarande föreslås som etta. Resultatet kontrolleras mot ljudets identitet och analysutdragen. Manuella ändringar vinner över sena svar. [Pekvyn](tracker/src/touch_beat.inc) tillåter ny analys, korrigering, provlyssning av ett slag och byte av referensrad. Källans tempo påverkar aldrig projektklockan.

**Lagring.** Varje EvolveSettings har en fast tabell om 128 poster med identitet, absolut etta och tusendels BPM, kopierbar med fras, Undo och ljudtrådens ögonblicksbild. Det kostar 1 536 byte per fras eller 1,5 MiB för 1 024 fraser i varje projektkopia. Ingen PCM dupliceras i frasen. Värden delas av noter för samma instrument i en fras. [CCT 37](chipnomad_lib/project_io.cpp) sparar rutnätsstorleken på Evolve-raden och endast giltiga poster i en räknad lista efter Transient-tabellerna. Utan Beat gäller tidigare formatval. Dubbletter, felaktiga kombinationer, antal och ogiltiga värden avvisas innan projektet ersätts. Uppspelningen kontrollerar källans identitet och gränser. Vid ogiltig karta gäller den fasta eller ursprungliga noten. Ett ogiltigt pågående utkast lämnar bekräftad fras kvar i förhandslyssningen. En kontrollsumma för källinställningarna och aktuellt mönster följer varje väntande anslag så att ett försenat slag från en äldre inställning inte räknas av Freeze.

# AMBR 0.3.0 Preview 31a

## Anslagsanalys i Whole Sample

[Scanner](tracker/src/touch_onsets.h) samlar instrument som behövs av aktiva, ofrysta Transient-fraser och aktuell förhandslyssning. Analysen använder [den befintliga spektralanalysen](chipnomad_lib/synth/sample_transient.cpp) på separata kanalkopior, med 99 i intern detektionskänslighet. Därmed kan ett anslag i en kanal eller motfas överleva. En privat kopia om högst 262 144 ljudramar eller sex sekunder plus överlapp lämnas åt en bakgrundsuppgift i taget. Vid högre frekvenser än 48 kHz medelvärdesbildas grupper av ramar före detektionen. Finjustering söker den lokala energiökningen i originalets upplösning. Överlapp ger analyskontext men bara blockets egna starter förs vidare.

Källan kontrolleras på nytt när ett block är klart. Kvarvarande kandidater sorteras på styrka med tidsordning vid lika värden. Vid närliggande toppar inom 50 ms behålls den starkaste. Högst 128 positioner och relativa styrkor 1–100 per instrument återstår. En färdig tabell följer projektets befintliga publicering till ljudtråden. Den fasta tabellen kostar cirka 82 KiB per projektkopia. Ingen ny PCM lagras i projektet. Under analys kan fri uppspelning fortsätta. De tillfälliga valen rapporteras inte som frysbara anslag.

[Rösten och vågformen](chipnomad_lib/evolve_cut.h) använder samma urval. Känslighet 0–100 lagras som 1–101 så att 0 återger Preview 31. Ett anslag godkänns när dess relativa styrka är minst 100 minus känsligheten. Det ska också ligga inom From–To och rymma vald fast källängd. Natural behåller den fasta inställningen i bakgrunden och använder nästa godkända position eller högergränsen som exklusivt slut. Utan startpunkter används Free. Känslighetsändringar skickas via frasutkastet. På ljudtråden filtreras högst 128 heltal per anslag utan väntan, FFT eller ny minnestilldelning.

Den tidigare rörelsen väljer index bland de godkända starterna. Ursprung är närmaste start till ursprungsregionen. Vid Random per anslag kan ett lika resultat dras om en gång från övriga nåbara index. Minnet sätts när rösten startar. Freeze och Save as Phrase återanvänder de faktiska ramarna från Preview 31. Ändringar påverkar kommande anslag.

**CCT 36** utökar Evolve-raden med känslighet och Natural. Efter listan över utsnitt ligger antalet sparade analyser och en rad per analyserat instrument som refereras av Transient. Även tom analys kan sparas. Läsningen kontrollerar antal, ordning, styrkor, kombinationer och dubbletter innan projektet ersätts. Vid avspelning kontrolleras källidentitet och intervall. Utan Transient skrivs inga analyser och formatet väljs enligt tidigare regler.

# AMBR 0.3.0 Preview 31

## Ett utsnitt per anslag

[StartPattern och SampleCut](chipnomad_lib/sample_cut.h) skiljer frasens rörelse från radens konkreta val. [Beräkningen](chipnomad_lib/evolve_cut.h) utgår från en framåtriktad engångston med 100 % Speed. Den använder samplePlaybackWindow för både lagrade och jämna chopgränser. Den avgränsar intervallet innan rörelsen beräknas. Varje beslut är ett halvöppet intervall i ljudfilens samplingsramar.

- **Current** lagrar mikrosekunder eller hundradels procent av varje aktuell region. Minst 5 ms återstår om materialet räcker. Det ursprungliga ms-läget ligger kvar separat med sin tidigare begränsning till en fjärdedel av ljudet.
- **All Chops** lagrar två inkluderande nummer 1–128. Det övre taket begränsas lokalt per instrument. Saknas en giltig chop används ursprunget.
- **Whole Sample** lagrar miljondelar av den trimmade längden. Gränser på skärmen gäller visad rad i ms. Length lagras som mikrosekunder eller 1/960 slag. Källfrekvens och projektets tickRate vid anslaget avgör var slutet ligger. Tonhöjd och ett senare anslag kan ändra den hörda längden.
- Evolve-gruppens ordning skiljer Sample Start från övriga parametrar. Slump använder frö, källrad och cykel. Each hit tar även med källstegets tid före Drift. Rörelsen utför inga filanrop eller allokeringar per anslag.

[EvolveMemory](chipnomad_lib/chipnomad_lib.cpp) förbereder valet efter upplöst Slice. Age använder regionen där utsnittet börjar. Ett odelat ljud har en region. Vid verklig start tar [SampleVoice](chipnomad_lib/synth/sample_voice.cpp) över intervallet och håller det över omkonfigurering av volym och filter. Nästa anslag får sina egna gränser. Befintliga korta ramper används även här. En väntande start har eget tillstånd.

[Detaljvyn](tracker/src/touch_cut.inc) arbetar på samma Batch-utkast som övriga Evolve. Den läser hörda val från uppspelningsstatus. Endast ett faktiskt startat utsnitt med rätt fras och mönster får räknas vid Freeze. All Chops och Whole Sample använder senast hörda val per källrad. En ohörd rad behåller originalet. Current följer Evolve-klockan. Apply skriver till frasen via befintlig historik. Save as Phrase skriver en fristående kopia med fasta ramar. Vågformen samplar högst 32 positioner per pixel och kanal på rittråden.

## CCT 35 och kostnad

[Projektläsaren](chipnomad_lib/project_io.cpp) hanterar inställningar på Evolve-raden. En räknad lista sparar enbart giltiga fasta och hållna utsnitt. Siffror, antal, dubbletter och kopplingen till en fryst markering kontrolleras innan projektet ersätts. Vid uppspelning kontrolleras också PCM-gränser, ton, instrument, Slice, trim, indelning och ett begränsat stickprov ur ljudet. Ändrat material kan göra att ett sparat val förbigås.

I minnet ligger två 12-bytefält på varje rad så att normal kopiering, Undo och ljudtrådens ögonblicksbilder fungerar utan nya ägare eller pekare. Det kostar 3 MiB extra fält per full projektkopia vid 1 024 × 128 rader, utöver mönster och status. Ljudet dupliceras aldrig av funktionen. Mät toppminne, sparande och belastning vid samtidiga spår på telefon.

# AMBR 0.3.0 Preview 30b

## Automatisk BPM-detektion

**Inläsning.** Tempot behöver sammanhängande ljud. Tonartsanalysens korta fönster går inte att lägga efter varandra utan att förvanska pulsen. `touch_tempo_detect.h` använder sampleFirst och sampleLast vid ursprunglig samplingsfrekvens. Analysen läser mono eller stereo med 8–192 kHz i minst 1,5 sekunder. Gränsen är 24 sekunder eller 2 304 000 ljudramar, det som inträffar först. En längre region representeras av tre lika långa utdrag i början, mitten och slutet. Inga tidsavstånd mäts över luckorna. Antalet takter beräknas alltid mot hela trimningen.

**Arbetsminne.** PCM kopieras av redigeringstråden innan samma avbrytbara bakgrundsuppgift som i Preview 30a startar. Extra utrymme för tempoutdraget är högst 4,608 MB vid 48 kHz stereo och 9,216 MB vid 96–192 kHz stereo. Vid byte kan det tidigare jobbet fortfarande äga sin kopia. Kontrollera projektversion, instrument, PCM, trim och jämförda ljudramar före användning. Resultatet hör till den öppna vyn. Inga lås eller nya analyser i ljudtråden.

**Metod.** Summera energi per kanal och frekvensband var femte millisekund. Filtren delar vid cirka 160 och 1 800 Hz. Positiva förändringar mot en lokal nivå ger en kurva över anslag. Vikta återkommande tidsavstånd och deras multiplar, kontrollera även intilliggande anslag och kräv kontrast mot bakgrunden. Minst fyra kandidater behövs. Sökområdet är ungefär 40–220 BPM. Jämför tidiga och sena delar. Avstå vid tydlig oenighet med tolerans för dubblerad puls. Förfina periodtiden över flera intervall inom varje utdrag. Uppskattningen är heuristisk. Den anger varken taktart, första taktslag eller en karta över tempoväxlingar.

**Redigering.** `touch_root.h` håller separata utkast för tempo, tonart och grundton. `touch_tempo.h` räknar halvtempo och dubbeltempo från det oavrundade förslaget samt BPM för en känd 4/4-loop enligt 240 × antal takter / sekunder. Runda till närmaste tiondel i visning och vid överföring till projektet. Värden utanför projektets 3–500 BPM spärras. Ett ändrat val tar bort väntande bekräftelse. Vid Apply kontrolleras åter att klockan är intern. Projektets befintliga tickRate är BPM × 0,4 vid 24 tick per fjärdedel. Publicering sker via appPublishProjectEdit på samma sätt som för manuell tempoändring. Projektfiler har redan stöd för flyttal. Ingen ny metadata på ljudet eller i projektet.

# AMBR 0.3.0 Preview 30a

## Musical Key Detection

**Signalväg.** Root Note behåller sin periodanalys. Samma begäran i `touch_root.h` analyserar även tonart, oavsett om en baston ser stabil ut. `touch_key_input.h` tar en egen kopia av 8–40 fönster på cirka 200 ms inom sampleFirst och sampleLast. Spridda startpositioner minskar risken att träffa samma del av varje takt. Taket per tonartsutdrag är 1,536 MB vid 48 kHz stereo och 6,144 MB vid 192 kHz stereo, utöver notprov och arbetsminne. Ingen filavkodning eller analys på ljudtråden. Kopiering och validering sker på redigeringstråden.

**Bedömning.** `touch_key_detect.h` använder befintlig Signalsmith Linear FFT. Hannfönster, summerad spektraleffekt per kanal, interpolerade toppar inom 65–3 200 Hz, gemensam stämningsavvikelse och tolv tonklasser per fönster. Svaga, stationära, glesa, starkt felstämda eller tydligt motstridiga underlag kan ge avslag. Jämför 24 dur- och mollprofiler med täckning i skalan och viktad treklang. Samma tonförråd kan ha olika centrum. Visa alltid dur först och parallellmoll därefter utan förval. Ett tredje alternativ kan visas när en annan skala ligger nära. Värdena är heuristiska, utan kalibrerad sannolikhet.

**Livslängd.** En avbrytbar bakgrundsuppgift och högst en väntande analys. Redigeraren kontrollerar instrumentplats, projektrevision, ljudets identitet, trim, grundton och de kopierade värdena före användning. `copiedKey` behåller efter Copy en tonart och dess delade, skrivskyddade utdrag. Vid öppning av tonartsvalet och vid inklistring kontrolleras plats, filnamn, ljudformat, trim och jämförda PCM-fönster. Projektbyte rensar kopian. Ändringar helt utanför fönstren kan inte upptäckas av jämförelsen.

**Sparning.** Copy väljer ingen målfras. Paste i `touch_pitch_key.inc` väljer This Phrase i det befintliga utkastet för Evolve. Apply och Cancel följer samma väg som handvalda skalor. Set Project Key i `touch_root.inc` kräver ett eget Apply, fångar EditObject::groove för ångra och publicerar den delade inställningen. Linked phrases räknar unika sparade fraser med markering och aktiv ny Pitch-rörelse utan egen tonart. Antalet avser även lagrade fraser utanför arrangemanget. Antalet hörbara röster kan vara lägre. Endast redan befintliga fält i CCT 34 används.

# AMBR 0.3.0 Preview 30

## Evolve Pitch

**Tonart.** EvolveKey har en grundton från C till B, ett skalval och tolv intervallbitar i Custom. Bit n anger n halvtoner från grundtonen. Project Key ligger i GrooveSettings så ljudtråden får en sammanhängande ögonblicksbild av tonart och fras via RhythmPreview. Värdet styr enbart de nya Pitch-rörelserna. Ursprungsprojektets spelkvantisering och Note Lock behåller sina inställningar.

**Redigering.** touch_pitch_key.inc använder samma rader för text, träffytor och markeringar. This Phrase börjar med en kopia av projekttonarten. Inherit släpper undantaget. Bypass använder sparad projekttonart vid jämförelse. Cancel återpublicerar projektet. Apply fångar både fras och ändrad GrooveSettings i samma historiksteg. Save as Phrase räknar från utkastet men lämnar projekttonarten och källfrasen orörda.

**Ljud.** phrase_pitch.h förbereder tillåtna intervall för de valda, nåbara anslagen. För ett känt Root Note utgår beräkningen från grundton, samplets stämning, radens fasta Pitch och den vanliga notens höjd efter transponering och eventuell spelkvantisering. SPT ersätter instrumentets och notens stämning. Chopnumret bidrar aldrig till tonhöjden. Utan Root Note avser skalans intervall den aktuella tonen. Den fasta masken med 25 kandidater täcker en oktav åt varje håll med en gemensam finjustering per rad. Together använder snittet av mängderna. Saknas en giltig förflyttning behålls befintlig ton. Gränserna gäller även efter en sparad förskjutning.

**Tid.** EvolveGroup gör om tonvalet vid nytt utkast, frasbyte, ändrad transponering eller ändrad spelkvantisering. Varje anslag använder den aktuella förflyttningen. Beräkningen använder fasta arrayer, frasens seed, rad och cykel. Wander i en skala rekonstruerar högst tolv steg mellan närliggande kandidater. Freeze sparar tidpunkten. renderFrozenPhrase använder samma funktion för att skriva fasta centvärden efter val av slice i kopian.

**Filformat.** CCT 34 lägger en obligatorisk rad `## AMBR key root scale mask` efter spårkopplingarna och fem fält före Memory på varje Evolve-rad. Fälten anger rörelse 0–5, lokal tonart 0–1, grundton 0–11, skala 0–7 och mask 0–4095. Endast Custom har en mask skild från noll. Ärvande rader har nollor i de tre sista fälten. Läsaren validerar intervall och kombinationer innan projektet ersätts. Rörelse 0 är Classic. Äldre format används när inga nya rörelser eller ändrade projekttonarter behöver sparas. CNI är oförändrat.

# AMBR 0.3.0 Preview 29

## Root Note

InstrumentSample.rootMidi lagrar den klingande tonen vid originalhastighet. MIDI 12–119 motsvarar C0–B8 med A4 vid 440 Hz. Noll betyder okänd. Trackerindex 48 för C-4 och MIDI 60 för klingande C4 förblir skilda. Den valfria textraden `- AMBR root: 65` betyder F4. Samma läsare och skrivare används i CCT och CNI. Ett felaktigt eller utelämnat värde ger okänd grundton. Filversionen ändras inte. Äldre läsare hoppar över den okända raden och kan utelämna den när de sparar.

**Analys.** touch_root_detect.h kopierar upp till fem jämnt fördelade fönster på högst 220 ms från sampleFirst till sampleLast, högst 844 800 byte PCM vid 192 kHz stereo. Beräkningen sker lokalt i en bakgrundstråd. Normaliserad autokorrelation uppskattar perioden i varje kanal. En frekvenskontroll med Hann-fönster på originalsignalen kräver mätbar energi i grundtonen. Det minskar risken att en gemensam period för två toner tas för en baston. Tysta fönster ignoreras. Motstridiga eller för svaga resultat ger inget förslag. Nära halvtonsgränser visas osäkerhet. Centvärdet är en mätuppgift.

**Livscykel.** touch_root.h håller utkast, avbrottsflagga och analysresultat. Arbetaren äger kopierad PCM. Bara gränssnittstråden läser och uppdaterar instrumentet. Den kontrollerar plats, ljuddata, fil, samplingsfrekvens, kanalantal, längd, trim och sparad grundton. Manuell inmatning och navigering avbryter en pågående analys. Preview använder befintlig RegionPreview. Apply är den enda skrivvägen. Varken ljudtråd, sequencer eller tonhöjdsberäkning har fått någon ny analyskod.

# AMBR 0.3.0 Preview 28

## Timing i Evolve

Frasens timingMode är 0 för Classic, 1 för Rotate, 2 för Random, 3 för Wander, 4 för Wave och 5 för Together. timingDirection är 0 för Both, 1 för Ahead och 2 för Behind. timing är millisekunder eller ett av sex steg med 24 tick per beat. I Beats motsvarar steg n `2^(n−1) / 32` beat. Växling väljer närmaste användbara värde. Fram och tillbaka utan redigering behåller det ursprungliga värdet i samma utkast.

Nya lägen har en egen turordning i EvolveGroup med samma behörighet för Slice som Velocity i Preview 27. Såväl Freeze som förhandslyssning använder samma deterministiska funktion av källrad, tid, cykel och frasens startvärde. Rotate flyttar en ordnad serie en plats. Random använder ett mål per rad och cykel. Wander interpolerar mellan mål i individuell takt. Wave använder en fas per rad och en cosinus som fortsätter över återgången. Together använder samma kurva och riktning för alla. Riktningen skalar rörelsen till ett ensidigt intervall eller till båda sidor om ordinarie tid.

Vid sex tick per steg läses en kopia av kommande positioner med Loop och Stop som gränser. Tidiga förekomster reserveras när de ska höras. Sena förekomster reserveras när rutnätet når källraden. Swing och Microtiming ingår en gång i beräkningen. Varje spår har 32 förallokerade platser, utan ljuddata eller pekare in i projektets ögonblicksbild. Nyckeln innehåller löpande steg, Song, Chain och rad så att Cycle kan återkomma flera gånger. Uppspelningen verifierar aktuell fras och källrad vid anslaget. Stop och ny start tömmer kön. Den befintliga samplerns fördröjning räknar ljudramar inom ett tick.

En vanlig träff på rutnätet har företräde. Förskjutna träffar på samma spår hanteras i tidsordning, med källordning vid lika tid. Nästa lediga tick tar nästa anslag. Ingen extra stämma skapas. Den gemensamma Drift-klockan ändras aldrig av en enskild förskjutning. Under en prognos fortsätter en lokal klockkopia från föregående beräknade tidpunkt. Även vid maximal upphämtning för en följare tar varje källtick minst 0,4 transporttick. Den gränsen låter motorn hoppa över beräkningar för anslag som ännu inte kan höras. Nästa transporttick läser aktuella inställningar på nytt.

CCT 33 skriver tre fält efter velocityMode på Evolve-raderna. Fasta förskjutningar i StepDynamics använder signerade 32-bitars mikrosekunder och en separat flagga efter sourceGain. Flaggan behåller rätt uppspelning även för små sparade rörelser. Save as Phrase räknar om Beats till fast tid vid aktuellt tempo. Enbart gammal Timing behåller den tidigare lagringen med högst 30 000 mikrosekunder. När sista utökade inställningen och förskjutningen försvinner väljer skrivaren åter lägsta användbara version.

# AMBR 0.3.0 Preview 27

## Velocity per anslag

EvolveSettings.velocityMode är 0 för Classic, 1 för Rotate, 2 för Wander och 3 för Random. En nollinitierad fras är bakåtkompatibel. Ett nytt val i pekgränssnittet tilldelas Rotate. En delad markering finns kvar, men EvolveGroup räknar en separat turordning för Velocity. En giltig ensam Slice-effekt får delta utan att förskjuta ordningen för Timing och Activity.

evolveVelocityAt räknar fram en faktor vid anslag. För nya lägen används en lägsta amplitud L och faktorn `L^(djup × p × (2 − p))` där p går från 0 till 1 under Duration och tillbaka under Recovery. Rotate flyttar accentmönstret en plats per helt förlopp. Random använder samma mål under uppgång och återhämtning. Wander interpolerar mjukt mellan mål vid olika tidpunkter per källrad. I återgången fortsätter dess bana från 1 till 2 medan p minskar. Recovery Off håller slutläget i alla tre fallen.

Frasens sparade startvärde, källrad och cykel ger reproducerbar variation. Inget slumpgeneratorobjekt behöver sparas eller flyttas fram för varje ljudblock. Freeze lagrar som tidigare en tidpunkt. Follow Velocity rankar vid full effekt och låser ordningen för återgången. En ändring av rörelsemönster gör rangordningen ogiltig. Save as Phrase använder samma nivåfunktion vid den frysta tidpunkten och behåller skild styrnivå för Interaction när det behövs.

CCT 32 skriver rörelsemönstret efter tonhöjdsfälten och före Memory på varje Evolve-rad. Läsaren kräver värde 0–3, noll för avstängd Velocity och minst ett nytt läge i filen. Version 31 och äldre läses som Classic. När sista nya läget tas bort väljs format ånyo utifrån kvarvarande funktioner.

# AMBR 0.3.0 Preview 26

## Evolve

Batch läser en sparad fras utan automatisk Velocity. För en ny inställning väljs startvärdet först i parameterlistan. När sista parametern tas bort erbjuds Apply off om en sparad inställning finns. Den befintliga förhandslyssningen och motorn behåller samma dataformat.

EvolvePanel delar radordning mellan visning och tryck. Antalen från prepareEvolve avser markerade noter inom respektive behörighetsgrupp. Nämnaren inkluderar markerade noter utanför Cycle. Täljaren begränsas av Cycle, radens FX och samplets spelinställningar. Räknaren läser inga nya fält på ljudtråden.

SDL och adjustEvolve använder samma waveArea med Androids systemgestmått. Dragning från ett värde fördelar avståndet till respektive ändläge från startvärdet. Absolut dragning på reglaget använder hela dess synliga längd. Layouten ändras först när fingret släpps.

# AMBR 0.3.0 Preview 25a

## Unfreeze och nivåvisning

Vid övergången från Freeze till rörligt minne behåller PhraseMemory en belastning per källrad och en läsbit per spår. Detta är ett komplement till den tidsbegränsade ringbufferten. Första faktiska noteOn per spår och rad hämtar den frysta belastningen även om spåret inte hunnit spela raden. Efter anslaget gäller vanlig ökning och Healing. Förhandslyssning använder en separat kopia. Apply övertar återstående läsbitar. Cancel återgår till det sparade förloppet. Ny transportstart och byte av rad eller sample nollställer berört tillstånd. En ny Freeze före första anslaget får också med väntande värden.

Charge lagrar visad nivå i hela procent när anslaget sker. Reglaget kan därför ändras mellan två slag utan att den senaste nivån räknas om. Den separata belastningen för Freeze behåller upplösningen 1/240. Inga nya lås eller dynamiska allokeringar i ljudtråden. Projektets storlek på Linux ökade med 262 144 byte per projektkopia för StepDynamics.

## Sparad styrnivå och CCT 31

Före kopiering läser Interaction styrkan efter tidigare trim och Evolve Velocity men före Memory. En fast kopia behöver därför både hörbar gain och styrnivå. renderFrozenPhrase behåller den ursprungliga ingångsnivån och beräknar båda faktorerna i samma 16-bitars skala som befintlig trim. Endast ljudnivån inkluderar Memory. Tidigare kopior kan bearbetas igen. Vid uppspelning använder Activitys beslut före notstart och det efterföljande Interaction-minnet samma styrnivå. En mottagares egen ljudnivå använder den hörbara faktorn.

CCT 31 används när minst en sparad rad behöver en separat nivå. Filens hit-fält får ett sjunde decimalt heltal efter pitchCents. Noll innebär samma faktor som hörbar gain. Ett separat värde kräver giltig trim och måste överstiga hörbar gain och vara högst 65535. Läsaren kräver minst en sådan rad i CCT 31 och avvisar felaktiga fält före projektbytet. Övriga fält följer CCT 30. När användaren ersätter Volume rensas båda faktorerna för den raden. Utan separata styrnivåer väljer skrivaren åter det lägsta tidigare format som krävs. Äldre kopior läses med sina tidigare faktorer.

# AMBR 0.3.0 Preview 25

## Anslagsstyrka per källrad

En markering sparas i EvolveSettings. Memory anger högsta dämpning. Healing lagrar en exponent 0–4 för 1–16 missade varv. [PhraseMemory](chipnomad_lib/phrase_memory.h) ägs av ljudmotorn och identifierar ett anslag genom spår, fras och källrad. I uppspelningen räknar gridStep nominella steg. liveGrid och livePosition tar med en eventuell förläsning och positionen före Cycle. Vid Continue gäller den löpande perioden. Vid omstart räknas det verkliga intervallet över frasgränsen. Tid i en annan fras räknas som om den första fortsatt på samma väg.

Varje start läser kvarvarande belastning före anslaget. För varje missad återkomst minskar den med 1 / Healing. Ett spelat slag lägger till 0,25 efter avläsningen, upp till 1. Gain multipliceras med 1 − belastning × Memory / 100. Styrkan kan aldrig överstiga den inkommande nivån. Evolve-gruppens ordning, Interaction-källans bidrag, Age, notdata och klingande röster behåller sitt beteende.

EvolveMemory förbereder bara fristående starter med samma villkor som Interaction. Både vanlig och fördröjd sampling förbrukar förberedelsen vid noteOn efter övriga nivåfaktorer. En utebliven start uppdaterar ingen rad. Ett utkast har egen historik och det sparade läget fortsätter för de anslag som spelas. Bypass passerar signalen. Byte av Healing räknar först av redan intjänad vila med föregående inställning. Ny uppspelning rensar den rörliga historiken. Radbyte, byte av ljuddata, ändrad region, Cycle eller längd kan rensa berörda poster.

Varje spår har 4 096 förallokerade platser, högst en relevant start per nominellt steg. Längsta ordinarie livstiden är (1 + 16) × 128 steg. Ett index per fras leder till en lista med högst 128 källrader. Inga nya lås eller dynamiska ljudbuffertar behövs i uppspelningen. Status innehåller den senaste hörda belastningen per rad i 240 delar. En fjärdedel och samtliga fem hela Healing-intervall kan därmed representeras exakt. Fraktioner vid oregelbundna pauser avrundas vid Freeze.

## Freeze och CCT 30

Freeze tar aktuell spårbild via den publicerade statusen. En fryst bild är en del av den delade frasen. Save as Phrase bakar in nivån med den befintliga trimrepresentationen och lämnar originalet kvar. För vanlig lagring förblir Volume oförändrad.

CCT 30 väljs om minst en markerad fras använder Memory. Varje Evolve-rad får två decimala fält före slutmarkören för fryst tid. De anger dämpning 0–75 och exponent 0–4. Fryst Memory lägger dessutom till 128 byte kodade som 256 hextecken i filen. Omarkerade rader har noll och värden över 240 avvisas. Läsningen kontrollerar urval, längd och frysning innan projektbytet. Interaction använder samma lägesfält som i CCT 29. Länkar är valfria i CCT 30. När sista Memory tas bort återgår skrivaren till det format som övriga data kräver.

# AMBR 0.3.0 Preview 24

## Beslut om vila före notstart

En mottagare väljer antingen Velocity eller Activity. I båda fallen äger `InteractionEngine` ett minne per mottagare och ett separat utkast. `begin` läser pekvyns atomiska begäran en gång före transporttickens sequencervarv. Bit 14 väljer Activity. Source Off, Bypass och noll styrka går förbi gallringen. Velocity är förval. Kopplingar i flera led är spärrade, så en källa behöver aldrig invänta en mottagare.

1. `readRowOrJump` tillämpar den ordinarie tidssättningen, sparade vilor och Evolve. Ett fristående sampleanslag för en aktiv Activity-mottagare kan vänta i en fast plats per spår. Där bevaras raden, dess verkliga frasposition, Cycle-fas och information om ärvda värden. Övriga händelser följer sin vanliga väg.
2. `playbackNextFrame` gör klart källornas starter inklusive fördröjning inom tick. `playbackInteractionRest` använder samma källvillkor som Velocity. `sourceGain` tar med trim och Evolve vid källans start. `follow` läser en kopia av minnet för att avgöra om källan hunnit fram. Samtidigt räknas som källa först. `finish` för sedan det verkliga minnet framåt en gång, även vid vila.
3. `resolveInteractionRow` hoppar vid vila över `readPhraseRowDirect` så att tidigare röst, not-EQ, instrument, nivå och Age inte startas om. En tidig vila märks med Song och Chain så att raden förbrukas en gång. Om slaget ska spelas läses det en gång på sin ursprungliga position. Flyttad Drift-tid och ordinarie spårklockor gäller i båda fallen.

## Prioritering och lagring

En separat `EvolveGroup` per spår rangordnar de nåbara raderna efter sparad Volume. Vid lika styrka sprids vilorna över gruppen. Underlaget räknas om vid nytt fras-ID eller publicerad projekt- eller rytmändring. Högst 128 positioner per grupp. Inga nya dynamiska ljudbuffertar eller lås. [Förstudien](docs/AMBR_INTERACTION_ACTIVITY.md) beskriver formeln, avrundningen och gränsfallen. När egen Evolve Activity är aktiv skyddas det första spelbara mottagaranslaget i varje fraspassage. Ett varv inom Cycle börjar inte om skyddet. Ärvda instrument och nivåer skyddas med `suppliesNextHit`.

CCT 29 lägger till ett fält på varje `## AMBR interaction`-rad, 0 för Velocity eller 1 för Activity. Minst en Activity krävs. Länkarna valideras tillsammans före projektbyte. Utan Activity används tidigare format, CCT 28 vid enbart Velocity. Minne och senaste beslut är uppspelningstillstånd. `PlaybackStatus::interactionDecision` skiljer väntande status, Played, Rest och Need 2 hits från Velocity-nivån i procent.

# AMBR 0.3.0 Preview 23

## Interaction på mottagande spår

`InteractionLink` i `GrooveSettings` anger källa 1–8, maximal dämpning 0–100 och ett index för 0,25 till 4 beats. Källa 0 kopplar från. En källa kan styra flera mottagare. `canInteract` hindrar egenkoppling, kedjor och cirklar. Drift Link är oberoende. `project_io.cpp` validerar alla länkar innan projektet ersätts. En aktiv länk ger CCT 28 med raden `## AMBR interaction <mottagare från 0> <källa från 1> <procent> <index>`. Minnet är tillfälligt.

`updateSampleVoices` samlar spelbara anslag en gång per transporttick efter Activity och Evolve. `InteractionEngine` jämför de två starttiderna i ljudramar inklusive Drift. Vid lika start räknas källan först. Den beräknade faktorn multipliceras med mottagarens egen väntande förstärkning före start. Pågående röster behåller sin nivå. När ljudbufferten når en uppskjuten start görs ingen andra beräkning. Vid separat WAV-export får källans sequencer bidra även när bara mottagaren skrivs till fil.

Minnet avtar linjärt under Recovery räknat med 24 tick per beat. Varje giltigt anslag fyller hälften av återstående utrymme multiplicerat med anslagets styrka efter trim och Evolve. Formeln och exemplen finns i [förstudien](docs/AMBR_INTERACTION.md). Minnet följer spåret över frasgränser. Transportstopp och källbyte nollställer det. Inga nya ljudbuffertar eller lås krävs.

`InteractionEditor` skickar ett packat atomärt värde. Ljudtråden räknar på sparat läge och förlyssning parallellt. Bypass lämnar utkastets minne igång. Cancel och flikbyte släpper utkastet. Apply skapar ett gemensamt historiksteg och kopplar över minnet när rätt projektkopia når ljudtråden. `PlaybackStatus` förmedlar senaste nivå plus ett, med noll för inget anslag. Ingen förlyssning skrivs till frasen eller instrumentet.

# AMBR 0.3.0 Preview 22

## Kompakt Evolve-panel

`EvolvePanel` håller en ordnad lista över synliga kontroller på SDL-tråden. `layoutEvolve` i `touch_batch.inc` använder det befintliga utkastet, urvalet, Cycle och vilka anslag som går att spela. Ett redan sparat värde är fortfarande åtkomligt om ett byte av sample tillfälligt gör det oanvändbart. Bara lediga, tillämpliga kontroller erbjuds som nya. Aktiviteten kräver minst två nåbara anslag för att kunna läggas till.

`Surface` fördelar panelhöjden över synliga rader. Text, markering, reglage och inmatning delar samma koppling mellan fysisk rad och åtgärd. Listan och hjälpen kan aldrig vara öppna samtidigt. Layouten har högst 15 rader och reserverar plats för transport, Apply, Bypass, Freeze och eventuell kopia. Om alla rader behövs döljs den extra informationsraden. Progress finns kvar.

Reglaget ändrar utkastet via `RhythmControl` och ordinarie förlyssning. Vid dragning på siffrorna räknas förflyttningen från det ursprungliga värdet. Noll hörs direkt. Radkartan byggs om först när fingret lyfts. Hjälp, listläge och pekposition hör till redigeraren och sparas aldrig i projektet. Samma uppspelningskod, sparformat och frysläge som i Preview 21.

# AMBR 0.3.0 Preview 21

## Pitch per anslag

`EvolveGroup` räknar upp egna positioner för Pitch inom Cycle. Ordningen för Activity, Velocity, Timing och Sample Start är oförändrad. `evolvePitch` räknar ut en förskjutning för varje träff utifrån rad, frö, förlopp och riktning. Avrundning sker i cent eller i hela halvtoner innan en eventuell fast förskjutning läggs till. Summan begränsas till ±1 200 cent. Freeze, uppspelning och materialisering av en kopia använder samma beräkning.

Det ordinarie flödet väljer not, eventuell transponering, Slice och Age-region. `EvolveMemory` håller förskjutningen med Sample Start fram till rätt anslag, även under fördröjd Drift. `SampleVoice::noteOn` multiplicerar grundsteget med `2^(cent/1200)`. Förhållandet behålls när rösten konfigureras på nytt under pågående ljud och återställs vid varje nytt anslag. Ingen extra ljudbuffert eller separat oscillator behövs.

CCT 27 lägger till målet i cent, riktning (0–2) och halvtonsläge (0–1) före fryspositionen i `## AMBR evolve`. En fast tonhöjdsändring lagras som ett signerat heltal sist i `hit=`. Formatet väljs om någon fras har Pitch eller en giltig not har fast förskjutning. Enbart Sample Start fortsätter ge CCT 26. NDK-kontrollen för ARM64 visar 10 byte för StepDynamics, 42 för PhraseRow, 36 för EvolveSettings, 5 432 för Phrase och 6 491 712 för Project. Ökningen är 260 KiB per full projektkopia.

# AMBR 0.3.0 Preview 20

**Utkast och projekt.** EvolveSettings.startMs upptar samma byte som Preview 19 använde för tillfällig provlyssning. Apply och RhythmPreview bygger samma urval inklusive giltiga höga Slice-val. Bypass tillhör bara utkastet. Befintliga positioner för Velocity, Timing och Activity beräknas separat. EvolveMarks jämför antalet förskjutna källramar med grundläget innan ett slag markeras med `~`.

**Fast start.** Save as Phrase beräknar den aktuella Chain-radens transponering och respekterar ett explicit Slice-val. samplePlaybackWindow används av både rösten och kopieringen. SampleStart begränsar den totala förflyttningen till 50 ms och en fjärdedel av fönstret, med minst 5 ms kvar om det finns. Flytten beräknas i hela källramar och lagras i StepDynamics.startMicros. Efter trimning eller instrumentbyte räknas gränsen om vid nästa kompatibla anslag. Ett nytt Evolve-utkast använder bara kvarvarande utrymme. Bypass behåller den fasta delen. Återställning eller radering av noten rensar den. Inga nya lås eller ljudkopior.

**CCT.** I 26.0 finns ett heltal i millisekunder (0–50) före den frysta tiden eller strecket på varje `## AMBR evolve`-rad. Varje `hit=` får ett femte heltal i mikrosekunder (0–50 000). En fil kan innehålla endera eller båda formerna. Minst ett positivt startvärde krävs. Äldre data får noll och använder samma tidigare format vid sparning utan Sample Start. Samma projektdata används för uppspelning, export och redigeringshistorik.

**Minne.** ARM64-kompilering med storlekskontroller ger 8 byte för StepDynamics, 40 för PhraseRow, 32 för EvolveSettings och 5 172 för Phrase. En Project-bild är 6 225 472 byte, en ökning med 256 KiB. Undo behåller sin budget på 256 KiB och högst 64 åtgärder. Hela fraser som ändrats fram till sista raden kan ta mer utrymme än korta redigeringar.

# AMBR 0.3.0 Preview 19a

**Drift.** Motorn kontrollerar ljudkällan och radens FX separat i playback.cpp. simpleDriftPhrase granskar varje nåbar rad, även när instrumentet har kontrollerats på en tidigare rad. En SLI med värde 0 till antalet chops får följa en uttrycklig not och ett choppat instrument. SLI 0 återgår till notval. Positiva val använder den ordinarie prioriteten framför transponerad not. Radens data muteras aldrig. Samma avgränsning används när Free reserverar ett anslag tidigt eller sent. dynamicsHit behåller den tidigare FX-fria regeln för sparad vila och finjusterad timing. Evolve-grupper, ordning, filer och snapshotformat lämnas orörda.

**Age.** SampleAgeMemory använder 64-bitars transport och tidsstämplar. I Hits är de åtta lägsta bitarna fortfarande bråkdelar av ett tick, även för anslag som Drift lägger senare. En framtida reservation kan ligga högst ett tick före mätaren. Den kompakta informationen för Freeze och modulationsfas i played är oförändrad. Minnet är privat för uppspelningsmotorn. Inga nya allokeringar per anslag eller per buffert. Time använder samma breda klocka och behåller den befintliga återgången vid skifte av längd.

**DSP.** SampleAgeDSP beräknar nivån för korta bortfall och inversen av Digital-kvantiseringen när Wear ändras. Kvantiseringen är en tvåpotens. Begränsningarna för Unstable och Warm använder enkla jämförelser för ändliga värden. Samma ordning, kurvor och utjämning. Kör `bash tools/ambr_stability/age.sh` för jämförelsen mot Preview 19 i en klon med historik.

# AMBR 0.3.0 Preview 19

Lyssningsprovet använder Evolve-klockan per spår och fras. `previewStartMs` i EvolveSettings bor i det tidigare utfyllnadsutrymmet före frozenTick. Det sätts bara på en tillfällig ljudkopia i RhythmPreview. Fältet får noll vid inläsning. Pekvyn, writeBatch och renderFrozenPhrase förhindrar att ett delresultat sparas. CCT är oförändrat. På testvärden är EvolveSettings fortfarande 32 byte, PhraseRow 38 och Phrase 4 916.

`evolveStartEligible` och `EvolveGroup::startPosition` väljer nåbara källrader med normal läshastighet och tillåter en giltig SLI, inklusive noll på ett choppat instrument. Det ursprungliga urvalet för styrka, timing och vila har kvar sina ordningsnummer. Första valda anslaget får hela rörelsen, det andra en fjärdedel. Övriga får stabila vikter mellan 25 och 100 procent via rad och seed. Recovery går tillbaka samma väg. Ingen slumpgenerator i sequencern anropas.

`EvolveMemory` förbereder rörelsen per spår vid anslaget, efter kontroll av den aktuella rösten och kvarvarande FX. Det gäller även en fördröjd Drift-start. Den gamla rösten kan klinga ut. Både direkta och fördröjda händelser förbrukar värdet en gång via trigger. Nya anslag, transportåterställning och bytta utkast rensar gamla värden. SampleVoice använder det slutliga halvöppna fönstret även efter transponering, precis trimning eller explicit Slice. Varken gränser eller Age-region flyttas.

`SampleStart::offset` begränsar målet till minsta värdet av önskat antal källramar, 50 ms avrundat nedåt, en fjärdedel av fönstret och utrymmet utöver 5 ms. Sedan tillämpas vikt och förlopp. noteOn rapporterar antalet överhoppade källramar till transportens vanliga status. Last start visar tiondels millisekunder på aktuellt spår. Beräkningen sker vid anslag, utan nya lås, allokering eller extra arbete per renderad ljudram.

# AMBR 0.3.0 Preview 18

`evolveRestingAt` delar beräkningen av vilande slag mellan ljudmotorn och pekvyn. Evolve använder urvalet i utkastet, Cycle och det aktuella spårets publicerade tick för rätt fras. Ett fryst utkast använder frozenTick. Även när procenten ser oförändrad ut kan antalet ändras. Båda värdena kan utlösa omritning.

`EvolveMarks` i `touch_evolve_view.h` beräknar två radmasker på gränssnittstråden för den öppna frasen. Den återanvänder EvolveGroup och dess rangordning. Ett frasbyte, en ny redigering eller en ny visning efter att menyn stängts bygger om urvalet. Vila har företräde framför styrka och timing. Grundvärden, statiska Rest, spelhuvud och pekytor bevaras. En fryst fras kan visas i stoppat läge. Ingen ny data skickas till ljudtråden.

Kort tryck på reglagets namn visar en förklaring i den befintliga informationsraden. `panelAdvance` ger etiketten och träffytan samma teckenbredd. Hjälpen växlas på släpp, och en påbörjad dragning har företräde även om fingret återvänder till namnet.

# AMBR 0.3.0 Preview 17

`renderFrozenPhrase` läser det frysta utkastet direkt, inklusive ett ändrat urval före Apply. Samma EvolveGroup, prioritering, riktning, omgång och kurvor används som vid uppspelning. Varje nåbar källrad beräknas en gång. Cycle, Continue, längd, effekter, EQ och övriga rader kopieras. Den nya frasens Evolve töms. `saveEvolvedPhrase` använder samma reservering och historik som Make unique, med en ny fras även när originalet bara används en gång. Endast en delad förälder kopieras. Alla platser reserveras före första skrivningen.

`StepDynamics` lagrar sex byte per rad. En fast förskjutning i mikrosekunder adderas till eventuell ny Evolve Timing inom ±30 ms. Den använder samma schemaläggning, Drift och skydd för täta anslag. Ett sparat viloläge prövas före instrumentbyte med samma skydd för ärvda värden som Activity. Vilande noter kan återaktiveras och står utanför ett nytt urval i Evolve.

Volume visar det avrundade resultatet, minst 1 för ett tidigare hörbart slag. En separat 16-bitars förstärkningsfaktor och ursprunglig ingångsnivå bevarar anslagets styrka utan att sänka volymen för efterföljande noter som ärver den. Age och accent använder ingångsnivån. En ny nivå från pekredigering tar bort faktorn. Den sparade och eventuella nya faktorn multipliceras vid anslaget. Ingen ljuddata dupliceras.

CCT 25 lagrar `hit=mikrosekunder,ingångsnivå,faktor,vila` på berörda rader före eventuell timing i tick. Noll i båda nivåfälten betyder oförändrad nivå. Läsaren kräver minst en giltig rad och kontrollerar gränser och överensstämmelse med Volume. Evolve-avsnittet är frivilligt i CCT 25. Saknas alla nya notvärden används åter det lägsta format övriga inställningar kräver.

# AMBR 0.3.0 Preview 16

Transporten publicerar aktuell tid för varje aktiv fras i `EvolveReading.ticks`. Vid Freeze hämtar pekpanelen det valda spårets senaste tick för just den frasen. `EvolveSettings` lagrar en flagga och ett 32-bitars tickvärde. Noll är en giltig tidpunkt. `timeAt` ger samma tid för förloppet och omgången, även vid beräkning av tidiga anslag. Det bevarar återgångens riktning och den individuella variationen i Velocity, Timing, Activity och Follow Velocity. Val av tidpunkt kräver ingen kopia av ljuddata.

Vid tillfällig Freeze fortsätter de ursprungliga klockorna per spår i bakgrunden. `EvolveMemory` skiljer på förhandslyssning och bekräftad fras i båda köerna för redigering. Cancel kan därmed släppa en provfrysning utan att synkronisera spåren. Apply lägger samma frysta tid i den delade frasen. Vid Unfreeze fortsätter spårens klockor var för sig från den tiden. Övrig transport, Cycle, Drift och Age arbetar vidare som tidigare.

CCT 24 avslutar varje Evolve-rad med fryst tick i decimalform eller `-` för en rörlig fras. Läsaren kräver minst en fryst fras och kontrollerar intervallet 0–4294967295. När sista frasen har släppts med Unfreeze och Apply väljer nästa sparning åter lägsta format som övriga funktioner kräver.

# AMBR 0.3.0 Preview 15

Follow Velocity är ett val per fras i EvolveSettings. EvolveGroup använder samma källrader, Activity-mål och klocka per spår som tidigare. Den sparar en byte per källrad för Volume. Funktionen evolveVelocityAt beräknar både anslagets verkliga kurva och dess mål vid fullt förlopp. Rangordningen för Follow Velocity använder Volume multiplicerad med det målet. Alla valbara rader ingår i beräkningen, även de som redan vilar. Anslagets egen tystnad kan därför aldrig styra dess framtida prioritet.

Sorteringen sker först när ett slag kan vila. Den använder högst 128 nycklar i en lokal buffert. Ordningen återanvänds vid oförändrade parametrar under uppgång och återhämtning. Vid en ny omgång, ett frasbyte eller en publicerad ändring beräknas ordningen på nytt. Original bortser från Velocity och omgång. För identiska styrkor används samma spridning som i Preview 14. Ett slag som vilar går inte vidare till röstens Age i Hits. Klockan för Time fortsätter.

I CCT 23 avslutas varje Evolve-rad med en flagga för Follow Velocity. Minst en rad ska ha värdet 1 och på den raden måste både Activity och Velocity vara aktiva. CCT 20–22 ger Original. När ingen fras längre följer Velocity används tidigare lägsta nödvändiga format. Ingen tillfällig ordning eller ljudnivå skrivs till fil.

# AMBR 0.3.0 Preview 14

EvolveGroup förbereder högst 128 källrader för aktuell fras per spår. Endast valda, spelbara rader inom Cycle räknas. När Activity används sorteras nycklar i en fast buffert på 512 byte. Högst sparad Volume skyddas först. Vid lika värden ger omvänd bitordning för anslagets ordningsnummer en spridd rytm med första anslaget kvar. Ordningen för Velocity och Timing är oförändrad. Gruppens rangordning byggs om vid frasbyte, förhandsändring eller projektändring.

För n träffar får högst min(n − 1, avrunda(n × Activity / 100)) vila, med noll för n < 2. Vid varje anslag multipliceras målet med samma förlopp som för Timing och avrundas till närmaste heltal. Positionen läses vid den planerade attacken, inklusive förtida läsning. Antalet slag som hörs under en hel takt kan därför skilja sig från antalet vid en enskild tidpunkt.

readRowOrJump avgör vila före nytt instrument, volym, röstanrop och Age. Tidiga vilor identifieras även vid passage mellan Chain-rader. Ett beroende anslag som ärver instrument eller volym skyddar föregående källa inom högst 128 steg. En vilande rad låter en redan klingande röst fortsätta. Transporten och tidsbaserad Age fortsätter. Hits får inget nytt slitage från utelämnade anslag. Ett naturligt låtslut nollställer klockan innan första raden läses vid nästa start.

CCT 22 lägger till Activity efter Timing på varje Evolve-rad om någon fras använder Activity. Laddaren validerar urval och intervall. Äldre format ger Activity Off. Utan Activity väljer spararen tidigare lägsta nödvändiga format.

# AMBR 0.3.0 Preview 13a

I Hits läser SampleAgeMemory samma exponentiella kurva för anslag, status och Freeze. Rösten får ingångsvärdet före slaget. Efter att rösterna uppdaterats beräknas nivån för nästa anslag utifrån senaste sparade värde och transporttid. En schemalagd fördröjning inom aktuell tick kan inte ge negativ vilotid. Statusläsningarna påverkar varken klockan, rösten eller kommande anslag.

Ordinarie uppdatering läser högst en region per spår och tick. Pekvyn jämför bara de två visade spåren, valda regioner och tiondels procent. Först när halveringstiden ändras behöver alla aktiva regioner på berört instrument förankras på nytt. Recovery Off håller då aktuell nivå. Freeze använder det befintliga låset och sparar aktuell nivå för varje region med samma åttabitars precision och fasnyckel som tidigare. Print hämtar målet från statuskopian. Inga nya projektfält eller ljudbuffertar behövs.

# AMBR 0.3.0 Preview 13

EvolveSettings har en separat timing i hela millisekunder. enabled() håller frasens klocka aktiv även när enbart Timing används. CCT 21 lägger till ett fält sist i varje Evolve-rad, med 0–30 för Timing. Läsaren kräver minst en aktiv Timing, ett giltigt urval i varje rad och minst ett aktivt reglage per rad. Om alla förskjutningar är noll används det tidigare formatvalet. Bypass är tillfälligt.

EvolveMemory läser samma spår- och frasklocka för Velocity och Timing. Läsning för en kommande attack förbrukar ingen tid. Den första spelbara källraden får ett positivt mål och den andra ett negativt. De växlar tecken efter en full återgång. Övriga rader får stabil riktning och 25–100 % av maxvärdet per förlopp. Frö, källrad och antal förlopp bestämmer målen. Kurvan är p + k × p × (1 − p) med k mellan −0,75 och 0,75. Inga nya ljudbuffertar eller allokeringar per anslag.

playback.cpp förutser nästa anslag med Cycle, befintlig Microtiming och Swing. Vanlig klocka och Free adderar den lokala rörelsen till anslagets tidsförskjutning i ljudramar. En tidigare attack kan reserveras på föregående tick. Riktad och utökad Drift justerar tidpunkten för aktuell attack i källans tidslinje. Den egna rörelsen ingår inte i Drift Link. Endast ett anslag per spår kan schemaläggas under ett renderingstick. Normalt begränsas vardera sidans förskjutning för berörda anslag till en fjärdedel av avståndet till grannen. Med utökad Drift lämnas rörelse mot en granne närmare än tre källtick bort. De ursprungliga noterna, effekterna och deras positioner skrivs aldrig om av uppspelningen.

# AMBR 0.3.0 Preview 12a

Evolve ersätter Preview 12:s ökningar och minskningar med en relativ förstärkning på 0,01–1. Den lägsta nivån interpoleras linjärt mellan fem punkter. Ljudmotorn och texten Softest använder samma funktion. Det finns ingen avrundning till ett heltalsvärde i Volume.

Varje spår håller ett index över valda, spelbara källrader inom aktuell Cycle. Indexet byggs vid första berörda anslaget efter frasbyte, förhandsredigering, projektuppdatering eller omstart. Inga allokeringar per anslag. Två positioner ger lägsta respektive oförändrad nivå och flyttas ett steg i urvalet efter varje hel återgång. Övriga får olika djup. En ensam rad når alltid lägsta nivån. Rad, sparat startvärde och antal fullbordade förlopp ger samma fördelning vid omspelning och export.

Förloppet p ligger mellan 0 och 1. Varje rad följer p + k × p × (1 − p) med k mellan −0,85 och 0,85. Kurvan är monoton, återgår utefter samma bana och når ursprunglig styrka före målbytet. Recovery Off låser det första förloppet vid full effekt. Transport, SampleVoice, Age och CCT 20 är oförändrade.

# AMBR 0.3.0 Preview 12

EvolveSettings ligger före radfältet i Phrase så att publiceringen av aktiva rader, Undo, kopior och Make unique tar med urval, startvärde och parametrar. CCT 20 används när en fras har Evolve. Tillägget AMBR evolve följer efter eventuella Drift- och Follow-inställningar och kontrolleras vid läsning. Saknade eller ogiltiga värden för den nya sektionen avvisas. Äldre projekt behåller sitt befintliga val av format.

AudioCommandQueue äger 32 KiB för 8 × 1 024 aktiva tidsräknare. Vid en transporttick uppdateras föregående aktiva fras en gång per spår. Räknaren följer transporten oberoende av förläsning, antal anslag, Cycle och antalet källtick i bred Drift. EvolveReading publicerar aktuell fras, riktning och procent. En ny transport nollställer klockorna. Förhandsvisning använder befintlig RhythmPreview och Bypass är tillfälligt.

Målets storlek är 60–100 % av valt utslag utifrån ett sparat startvärde och källraden. Riktningen växlar i urvalets ordning, med första anslaget nedåt och nivå 127 alltid nedåt. Styrkan begränsas till intervallet 1–127. Ljudmotorn använder den klingande radens ursprung. SampleVoice tar över den förberedda faktorn vid noteOn, även vid fördröjning. Faktorn tillämpas efter Age och före övergången mellan röster. Därmed ändras varken ärvd volym, accent, Age-minne eller sequencerns slumptillstånd. Ingen allokering krävs per anslag.

# AMBR 0.3.0 Preview 11

Age använder transportens klocka på 24 tick per beat och 96 tick per fyrslagstakt. Hits använder föregående beräkning av anslag och halveringstid. Time lagrar en starttick per spår, instrument och region i samma minne. Efter första anslaget räknas tiden även mellan anslag. Utan återhämtning begränsas förloppet till Duration. Annars ger resten vid division med summan av Duration och Recovery positionen längs en linjär upp- och nedgång. Tempoändringar följer transporten. En ändrad längd förankras i befintlig nivå och riktning.

Ljudtråden räknar på begäran för aktuell röst och avläsning. Den går aldrig igenom alla regioner varje tick. Hållna röster behåller regionen från anslaget. Mix och filterkoefficient glider mellan målvärden. Unstable använder en cirkulär buffert på 1 024 stereoramar per samplerröst. Fördröjningen begränsas till 1 022 ramar. Soft har lägre slutlig brytfrekvens och större mix vid delstyrka. Digital kvadrerar våtandelen. Warm behåller befintlig bearbetning.

CCT och CNI får valfria rader `AMBR clock` för läge, längd, återgång och Hits-halveringstid samt `AMBR fall` för frysta regioner på väg tillbaka. Fryst nivå använder samma åtta bitar som tidigare. Utan tillägg används Hits och den sparade halveringstiden. Rörliga klockor hör till transporten. Print bearbetar en region med det aktuella värdet.

# AMBR 0.3.0 Preview 10a

Androids Phrase-vy uppdaterar nu antalet rader i ScreenData från den aktuella frasens steps() före omritning. Den gemensamma funktionen screenFullRedraw kontrollerar markörens position innan själva redigeringen skrivs. Den tidigare fasta gränsen på 16 rader flyttade markören till steg 16 även när pekvyn visade senare rader. En tom plats använder fortfarande 16 steg. Cycle påverkar uppspelningen och begränsar aldrig redigeringsytan. Övriga plattformar och projektformatet är oförändrade.

# AMBR 0.3.0 Preview 10

Varje anslag lagrar sitt ingående slitage och sin tidpunkt i SampleAgeMemory. Freeze läser senaste anslag för det valda instrumentets åtta spår och högst 128 regioner per spår under ljudlåset. Det kräver en fast kopia på cirka 4 KiB. För varje region innehåller ett 32-bitarsord åtta bitar för slitage och 24 bitar för transporttick. Tillsammans med spår, instrumentplats och region ger detta samma startfas för Unstable vid upprepning. Ändringar av mix och bypass fungerar även i fryst läge. Minnet kostar cirka 0,5 MiB extra per projektkopia och lika mycket i ljudmotorns historik.

De valfria raderna `AMBR hold` och `AMBR hit` i CCT och CNI sparar regionindelningens kontrollvärde, anslag och senaste region per spår. Kontrollvärdet bygger på samplingsformat och regiongränser. Vid ändrade gränser ignoreras fryst läge. En lokal räknare skiljer Reset från Unfreeze vid publicering till ljudtråden. Unfreeze utgår från lagrat slitage och aktuell tid. Reset tömmer instrumentets historik. Undo lagrar bara fältet ageFreeze för dessa kommandon. En separat kopia av det hörda läget inför Reset gör att Undo kan återskapa det även efter fortsatt uppspelning.

Print tar en ägd kopia av vald region i gränssnittstråden. En arbetstråd kör SampleAgeDSP vid källans frekvens och skriver en 16-bitars WAV. Den läser aldrig projektet. Gränssnittet kontrollerar session, källa, indelning, inspelning och ledig orefererad plats igen innan resultatet kopplas till instrumentlistan via instrumenthistoriken. Den nya samplingen har Age av och volym 100. Ångra tar bort det nya instrumentet ur projektet och lämnar filen kvar.

# AMBR 0.3.0 Preview 9 • Fyra typer av Age

SampleAgeMemory uppdateras fortfarande en gång per unikt anslag på respektive spår, instrument och chop. Reglageändringar återanvänder minnet. En typ avstängd med ett tryck sparas som ett negativt tal med bibehållen styrka. Noll innebär avstängd utan tidigare nivå. Instrumentets valfria rad `- AMBR age mix: S W D U` sparas i CCT och CNI med heltal mellan −100 och 100. Om raden saknas eller ligger utanför intervallet används Soft 100 % med övriga typer av. Standardblandningen utelämnas vid sparning.

SampleAgeDSP ägs av varje SampleVoice. Första anslaget har ingen effekt. Varje typs mix följer slitaget vid anslaget multiplicerat med Age och typens styrka. Styrkor och bypass har separata ramper på 5 ms. Stegen körs i följd före röstens befintliga övergång vid nytt anslag.

1. Unstable läser en kort stereofördröjning med interpolation, långsam och snabb modulation och mjuka nivåfall över 60 % slitage. Den gemensamma fasen för vänster och höger kanal härleds ur transporttick, spår, instrument och region utan att påverka sequencerns slumptal. Vid normal samplingsfrekvens är fördröjningen högst 3,78 ms. Bufferten är begränsad till 256 stereoramar per röst, cirka 2 KiB. Tidigare toner är oåtkomliga efter nytt anslag.
2. Warm följer den starkaste kanalen med omedelbar attack och 60 ms avklingning. Mättnadens förstärkning anpassas till toppnivån med samma faktor för vänster och höger. Ingen extra ändring av mastern.
3. Digital kvantiserar till 14–4 bitar och håller ett värde i 1–17 ljudramar vid 48 kHz. Upplösning och intervall bestäms av slitage. Uppspelningspekaren och sequencerklockan fortsätter med sin ursprungliga hastighet.
4. Soft använder Preview 8:s två lågpass och dämpning av attacken. Vid enbart Soft 100 % är signalen densamma som i Preview 8 för samma slitage och Age.

Bearbetningen allokerar inget i ljudtråden. Bypass och nollade typer ger torr signal efter rampen. En helt avstängd Age återställer fortsatt historiken.

# AMBR 0.3.0 Preview 8 • Age

**Instrumentet äger inställningarna.** SampleAgeSettings har tre byte för styrka 0–100, återhämtning 0–3 och bypass 0/1. CCT och CNI använder den valfria raden `- AMBR age: A R B` i ett samplat instrument. Utan raden är Age av. Standardvärden utelämnas. Ingen ny modulversion behövs.

**Uppspelningen äger minnet.** SampleAgeMemory ligger i AudioCommandQueue. Åtta spår × 128 instrument × 128 regioner med åtta byte per post kostar cirka 1 MiB per motor utöver bankernas räknare. Inga nya ljudbuffertar eller lås krävs i ljudtråden. En ny körning byter generation. Den första träffen i en bank nollställer dess poster. Byten av PCM, trim eller chopgränser samt avstängning ogiltigförklarar berörda banker. Statuskopian för pekvyn innehåller senaste anslagets instrument, chop och procent per spår.

**Ett anslag, en uppdatering.** sampleRegion väljer samma region för rösten och historiken, även med SLI eller RNS. Samma region i flera ackordröster på en tick räknas en gång. Fördröjda anslag förbereds före Drift-fördröjningen och aktiveras i noteOn. Klockan mäter transportticks med 1/256 ticks upplösning inom en tick. Vila i H = 96 × 2^R ticks halverar slitaget. Vid ett anslag efter tiden Δ får rösten w = föregående värde × 2^(−Δ/H). Nästa lagrade värde är 1 − (1 − w) × exp(−0,52 × (notvolym/127)²). En tyst not lämnar posten orörd.

**Rösten bearbetar ljudet.** Två lågpass i serie med brytfrekvens 14 000 × 0,026^w Hz och dämpad attack med tidskonstant 49 ms blandas in med vikten w × A/100. Första anslaget har w = 0. Ändringar av mix och bypass på en klingande röst rampas över cirka 5 ms. Bypass håller historiken igång. Ursprungliga PCM-data förblir orörda. Lyssningsprov på fysisk telefon återstår.

# AMBR 0.3.0 Preview 7 • Drift i transporttid

**Tid.** Rate anger ett avstånd per intervall i låtens klocka. Full Cycle anger ett avstånd L och en tid T i samma klocka. En beat är 24 ticks, ett steg vid normal hastighet 6 ticks och en takt 96 ticks. Behind har positivt L och Ahead negativt. För en källtick n och förskjutning D vid transporttid t gäller n = t − D(t). Därför når utresan målet vid källtick T − L. Returen kräver T + L källticks och är klar vid transporttid 2T. DriftTravel beräknar positionen utan ackumulerad avrundning till ljudramar. När en hastighet ändras utgår nästa lutning från den aktuella förskjutningen.

**Referens.** Vid start, aktivering eller byte av referens läser playbackDriftSpan den spelande frasens steg eller kedjans sammanhängande fraser från rad 1 till första tomma rad. En köad start läser målet i kön. En fras med Cycle räknas efter sin tidslängd i arrangemanget. Längden ligger kvar under uppspelningen även vid växling till en annan fras. En takt är alltid 16 steg. Full Cycle erbjuder tvåpotenser av hela takter till 4 096. Den effektiva tiden är minst tre gånger förskjutningens längd, avrundad uppåt till ett tillgängligt val. Det håller klockans ändring inom en halv tick per källtick även på återvägen. Panelen visar det effektiva värdet.

**Repeat och länkar.** Repeat fortsätter linjärt. Visningen räknar om till procent av aktuellt varv. Ingen källtick hoppas över vid övergången. Varje följare använder ledarens frysta referens även om den egna kedjans längd skiljer sig. För tidsavstånd över 252 ticks beräknar följaren källans kurva analytiskt. Historiken växer aldrig med speltiden.

**Format.** CCT 19 lägger till mode, end och target sist i varje drift-rad. Classic använder tre nollor. Rate sparar separat gräns i ms, beatindex eller värdet 1 för en hel referens. Full Cycle sparar antal takter som target. Värden för rate och intervall finns kvar när Full Cycle används. Continue representerar No end i Rate och Repeat i Full Cycle. Endast aktiva nya lägen höjer formatversionen. Följarlänkar är valfria i CCT 19. CCT 13–18 behåller sina skrivregler. Endast inställningarna sparas, ny uppspelning börjar i fas.

# AMBR 0.3.0 Preview 6 • Drift Link

GrooveSettings lagrar ett källnummer (1–8, 0 för eget spår) och ett signerat heltal i procent per spår. Länkning låter spårets egna DriftSettings ligga kvar. RhythmPreview och redigeringshistoriken använder samma GrooveSettings. canFollow spärrar självreferenser och kedjor i panel, ljudmotor och filinläsning. Flera följare får dela en källa.

**Tid.** Ljudmotorn läser källans klocka före spårloopen och använder samma ögonblicksbild för alla följare i denna tick. Källans egna processer påverkas inte av antalet följare. En tystad källa driver fortfarande klockan, så att solo och export av separata spår kan använda samma rörelse. När källans uppspelning upphör går följaren tillbaka mot grundpulsen.

**Liten Free.** Följaren läser källans slumptillstånd, fas och interpolationsmål. Den skalar förskjutningarna för aktuell och kommande tick efter avrundning till ljudramar. Varje spår har egna kollisionsskydd för närliggande anslag.

**Större rörelser.** Varje spår läser sina egna fraser vid sina egna tidpunkter. Två spegelvända klockor kan ligga på varsin sida om samma nominella tick. Följaren använder därför källans avstånd vid motsvarande musikaliska tick, även över en Chain-gräns. En förallokerad ring med 256 värden per spår i PlaybackState kräver 16 KiB totalt. Högst 252 ticks används bakåt eller räknas fram från en kopia. Lång Continue använder den linjära lutningen. Vid liveinkoppling får följaren tillfälligt ändra avståndet med upp till 0,6 tick per källtick för att hinna ikapp en källa som redan flyttar sig med 0,5. Källans gräns är oförändrad.

**Filformat.** CCT 18 har en rad `## AMBR follow 1 1 -50` för T2 som följer T1 med −50 %. Första talet är det nollbaserade målindexet, andra talet är källans synliga spårnummer. Minst en länk krävs i version 18. Länkar kan finnas även när källans Drift ännu är av. Tidigare Drift-rader använder CCT 17:s fält. Klockans historik sparas inte.

# AMBR 0.3.0 Preview 5 • Spårets egen klocka

DriftSettings sparar riktning, enhet, gränsbeteende och 16-bitars Amount. För ms lagras heltal och för Beats index 1–8 där 1 ger 0,75 tick och 8 ger 96 ticks. Vid noll försvinner inställningen. Läsaren validerar alla sju fälten i CCT 17 inklusive spårindex. Nya projekt med enbart äldre inställningar använder fortfarande version 13–16.

**Två tidsområden.** Preview 4:s Free i ms upp till 24 och högst 8 beats mellan mål behåller den ursprungliga vägen. För större rörelser schemalägger DriftClock källtick n vid n + offset i låtens tid. Den sparar ett heltalsavstånd till transportklockan och en förskjutning i ticks. Avstånd i ms räknas om med aktuell tickRate. En period utgår från källspårets slag. Maximal ändring är 0,5 tick per källtick. Klockan kan därför behöva flera slag för att hinna tillbaka efter en stor ändring.

**Spelordning.** advanceTrackTick är samma radläsare för båda vägarna. Den följer den faktiska ordningen i Song, Chain, Phrase och Cycle, inklusive Swing och Microtiming. Normalt ryms noll till två källticks i ett block om en transporttick. Efter ett anslag skjuts eventuella återstående ticks till nästa block med ett begränsat extra upphämtningssteg. Bara samplerrösten delas vid en exakt ljudram. Övriga spår får ingen extra buffert. Inga nya lås eller dynamiska allokeringar krävs i ljudtråden.

**Panel och historik.** Den befintliga RhythmPreview-kön skickar ändringar. UI läser aktuell förskjutning från PlaybackStatus. Ljudmotorn kan gå tillbaka till noll även efter att panelen stängts. En ny transportstart börjar på noll. Apply, Cancel och Undo arbetar med inställningarna. Klockans ögonblickstillstånd sparas aldrig i filen.

# AMBR 0.3.0 Preview 4 • Drift

**Tre separata tillstånd** gör ändringen reversibel. GrooveSettings innehåller Amount, Speed och Return per spår. RhythmPreview skickar en tillfällig kopia genom den befintliga ljudkön. Apply använder historiken för Groove och Cancel publicerar projektet igen. Ingen not eller fras skrivs om. Klocka och väntande anslag finns enbart under uppspelning.

**Tid** mäts i 24 ticks per fjärdedel. DriftClock använder ett fast xorshift32-frö per spår, mjuk interpolation och spegling vid yttergränsen enligt [förstudien](docs/AMBR_DRIFT.md). Den löper också vid pauser i notmaterialet. Ny uppspelning och Off nollställer förloppet. Mål nås efter 1, 2, 4 eller 8 slag. Kurvan samplas vid anslagets ordinarie tid med Swing och Microtiming inräknade.

**Schemaläggning** använder befintlig förläsning av en rad. Vid negativ avvikelse reserveras anslaget i föregående tick och den förlästa raden hoppas över på ordinarie tid. Vid positiv avvikelse väntar rösten inom aktuell tick. Taket är en tick minus en ljudram och 45 % av beräknat avstånd i rörelseriktningen till nära anslag. Oklara övergångar kan utebli från förläsningen. Den ordinarie radklockan fortsätter i båda fallen.

**Ljud** delas endast i berörd samplerröst. Återstående antal stereoramar följer med mellan ljudblock. Den gamla rösten fortsätter fram till bytet om samma ljuddata kan användas. Vid utbytt ljuddata används röstens avklingning. Inga nya lås eller dynamiska ljudbuffertar för Drift. Hel WAV och spårexport använder samma renderare.

**Filformat** CCT 16 skriver en rad per aktivt spår efter eventuell AMBR groove och före spårnamnen. `## AMBR drift 0 12 1 35` anger T1, 12 ms, 2 upphöjt till 1 slag och 35 procent. Saknade, dubbla eller ogiltiga värden avvisas. När samtliga spår är av används tidigare formatval 13–15.

# AMBR 0.3.0 Preview 2 • Loop Engine

**Två positioner.** Transportens phraseRow går från noll till Length minus ett, även när Cycle är kortare. Phrase::sourceStep läser (phraseRow + inkommande förskjutning) modulo Cycle. Off läser ordinarie rad. Källraden används för not, FX, villkor, timing, lokal Swing, Note EQ, pekskärmens markör samt inspelning av MIDI och parameterrörelser. Spårets och projektets Swing följer transporten. Tidiga anslag beräknar nästa fas utan att flytta transporten permanent.

**Fas.** Varje spår har två byte CyclePhase för föregående period och förskjutning. När en fras tar slut räknar nextPhase fram nästa start från hela fraslängden. Fas överförs bara om båda fraserna har Continue och samma period. Det gäller även när transporten upprepar samma fras. Till exempel startar fem över sexton på rad 1, 2, 3, 4, 5 och sedan 1. Restart, en fras utan Cycle, annan period och ny uppspelningsstart bryter följden. Explicita hopp väljer en ny position. Ingen uppspelad fas skrivs till fil.

**Data.** Två fält före raderna i Phrase följer redan befintlig kopiering, historik och publicering till ljudtråden. Inga nya buffertar per not. Cycle ändrar aldrig innehållet på efterföljande rader. Även tomma fraser med Cycle reserveras. CCT 15 lagrar exempelvis `### Phrase A length=16 cycle=5 continue=1`. Läsaren kräver cycle mellan noll och length och continue noll eller ett. Avstängd cykel har continue noll. Utan aktiva cykler används CCT 13 eller 14 som i Preview 1.

**Hopp och förhandslyssning.** Prognosen för tidiga noter läser samma publicerade ljuddata som uppspelningen. Redigerarens projekt kan sakna den tillfälliga rytmen. SNG och HOP som går direkt till nästa rad inom samma tick följs i en slinga utan rekursion. Om 256 radläsningar i samma tick enbart leder till nya hopp stoppas det berörda spåret. Detta hindrar exempelvis HOP till steg 6 i en femstegscykel från att anropa sig självt på steg 1 utan slut.

**Export.** WAV använder uppspelningsmotorn. MIDI använder samma radberäkning och fasövergång med sin befintliga kvantisering. Förberedda BEG/END-segment följer källraderna vid en linjär genomspelning. M8-export avbryts med ett meddelande om en refererad fras använder Cycle.

# AMBR 0.3.0 Preview 1 • Variabel Phrase-längd

Phrase::steps() löser längden för en referens. Referenser i Chain, Pattern, tabeller och groove behåller egna gränser. Den tidigare förstudien använde angränsande Phrase-nummer för testdata. Här är varje Phrase fortfarande en enda plats med en egen längd. Alla 1 024 platser finns kvar.

## Lagring och överföring till ljudtråden

Första versionen använder ett fast fält med 128 rader per Phrase. Det behåller de befintliga värdekopiorna, förutsägbart ägarskap och bytebaserad historik. Förslaget om extra block vid behov skjuts upp. Vid 32 byte per rad kostar de 112 extra raderna ungefär 3,5 MiB per Project, cirka 17,5 MiB för fem kopior per motor före förhandslyssning och export. Verifiera toppminne på Android innan fler funktioner läggs till.

Projektbyte i appen använder heapen. publishRows kopierar den aktiva delen till en förberedd plats och vidare vid tickgränsen. En tidigare längre mottagare får explicita tomvärden på borttagna rader. Ljudtråden behöver inte allokera eller frigöra rader. Undo komprimerar oförändrade slutbyte efter en avslutad redigering. Pågående gester och MIDI som kan slås samman behåller hela kopian. Linuxprovens process får större stack eftersom flera lokala Project kan finnas i samma test.

CCT 14 skriver length i decimaler i varje Phrase-rubrik och exakt så många rader. Även tomma fraser med avvikande längd sparas. Äldre moduler tolkas som 16 steg. En låt där alla längder är 16 sparas fortsatt som CCT 13. 7h avvisar det nya versionsnumret. Appen öppnar projekt i ett separat objekt före byte.

## Puls och redigering

Motorn beräknar frasslut, nästa gate och tidiga anslag från samma längd. Den skapar ingen extra frasstart vid steg 17, 33 eller 49. Stopp, Chain-byten och Song-loopar följer befintliga regler. Spårets Swing behåller sin position modulo fyra vid frasbyte. Lokal Swing följer steget. HOP behåller sin fyrabitars måladress. Villkor och HOP-räknare har 128 rader. Blend har sju bitar för steg och 32-bitars avstånd.

StepMask lagrar två 64-bitarsord för markering, Note EQ och MIDI-radering. Ändringar i Length hålls lokalt till Apply. Delning avgörs genom samma referensräkning som Make unique i Chain. Losskoppling och längdändring delar historikpost. Rest summerar längder i följd på varje aktivt spår. Vid olika resultat eller HOP används manuellt val. Förslaget förutsätter samma uppspelningshastighet på spåren och normal groove.

# AMBR 0.2.8 Preview 7h

Rest är ett redigeringskommando i touch_arrangement.h och touch_arrangement.inc. När en tom Song-cell öppnas räknar Arrangement::restSuggestion sammanhängande Phrase-referenser från början av varje ifylld Chain eller Pattern på raden. Ett gemensamt värde på 1–16 visas direkt. Vid olika längder, saknad första Phrase eller helt tom rad används längdväljaren. Långtryck på förslaget öppnar samma val. Dock::rest använder två kolumner och åtta rader. Träffytor och texter delar restChoice. Listans tidigare förhandslyssning stoppas när en längd väljs.

placeRest skyddar destination och historikrevision, reserverar lediga platser och fångar Song, Chain eller Pattern och berörda Phrases före första skrivning. Första Phrasen har NOTE_OFF på steg 01. Övriga takter i samma paus delar en ny tom Phrase. En enskild insättning får en egen Chain eller Pattern med namnet Rest. Inget ljud kopieras. Ett Undo eller Redo gäller hela åtgärden. Song kontrollerar namnet och innehållet vid visning och återgår till numret om användaren exempelvis lägger in en not.

Play, export och äldre versioner läser vanliga referenser. Tomma celler behåller sina stopp- och loopregler. Ingen ny uppspelningskod, sparflagga eller konvertering av gamla projekt behövs.

# AMBR 0.2.8 Preview 7g

ExporterWAV har en privat spelare. Vid export av separata spår återanvänds spelarens startindex firstSongRow för varje passage. Spelaren växlar hörbart spår via trackEnabled. Den tillämpar projektets vanliga Song-regler. ExporterSelectionWAV har fortfarande sin egen stopRange för markerade avsnitt. Android visar internt index plus ett i decimalform.

Antalet skrivna PCM-byte hålls per fil. RIFF-storleken är detta antal plus 36. En fil som skulle överskrida 32-bitarsfältet avbryter omgången. next avslutar renderingen vid fel och finish returnerar felstatus även om problemet upptäcks vid tömning, sökning eller stängning. screen_export öppnar Androids dokumentdialog för mixen enbart vid lyckad lokal rendering. Kopieringen i dokumentdialogen är ett separat steg. Vid avbrott försöker cancel ta bort endast de utdatafiler som öppnats för skrivning i den pågående omgången.

# AMBR 0.2.8 Preview 7f

Instrumentlistan ovanpå Phrase använder rad 2 för Load sound och Record. Vid tryck letar freeStepSlot från första synliga platsen och går runt en gång. Platser som redan nämns i en Phrase eller ett lager hoppas över även om instrumentet har tagits bort. Numrerade platser går att välja uttryckligen. Record följer befintlig signalstart och inställningen för stopp. Vid valt Release visas Hold REC och långtrycket äger fingerlyftet.

importSlot sparar ursprungsvy, instrument, ändringshistorikens revisionsnummer och eventuell destination i Phrase. Pollning på SDL-tråden kontrollerar att destinationen fortfarande gäller. Återgång via Instr använder samma returnToStep som ett dubbeltryck på ett befintligt ljud. En import påbörjad på Note kan skapa en not. Instr ändrar bara instrumentet. Om inspelningsstart misslyckas efter att en tom plats skapats återställs den, med kontroll av ägare och innehåll.

WavBrowser kopierar WAV och extraherat ljud på bibliotekets arbetstråd. En ny begäran eller avbrott ogiltigförklarar tidigare svar. AudioImport.copy kontrollerar avbrott före och efter läsning av 32 KiB. Endast en färdig kopia med aktuell begäran skickas via JNI. Lokala inspelningar använder sin befintliga fil. Androids onSampleLoaded läser WAV och cue-punkter till separat minne innan uppspelningen pausas för byte och publicering. Den tidigare PCM-bufferten frigörs under pausen.

# AMBR 0.2.8 Preview 7e

Projektkontrollen använder sökväg, pekare till PCM och antal ljudramar för Sample och båda oscillatorerna i SCWF och BYOWTBL. En helt tom plats är tillåten. Finns PCM i minnet kan projektet bädda in den utan originalfilen. Android kontrollerar detta före backup, före flytt av en tidigare autosparning och vid vanlig projectSave. Kontrollen gör ingen filåtkomst på ljudtråden.

Save As kontrollerar målnamnet före skrivning och före namnbyte från .new.tmp. Vid saknat ljud ber åtgärd 14 om ett aktivt val. En sådan kopia behåller befintliga referenser och laddade ljud. Den visas i Recent medan aktiv fil och ändringsflagga ligger kvar. Den delade CCT-läsaren verifierar ZIP-posternas CRC före avkodning. Tomma instrument kan sakna WAV-post. Ett läs- eller avkodningsfel i en befintlig post avbryter inläsning av ersättningsprojektet.

I Androids Storage Access Framework (SAF) används ProjectReplace för temporära CCT-filer. Den gamla filen får tillfälligt suffixet .ambr-recovery.cct. Efter namnbyte verifieras dokumentets ID under målnamnet innan den gamla filen tas bort. Vid fel försöker appen återskapa namnet. Om huvudfilen saknas kan stat och läsning fortfarande hitta återställningsfilen. Nästa vanliga sparning försöker först återställa namnet. Privat lagring behåller operativsystemets vanliga filbyte.

# AMBR 0.2.8 Preview 7d

touch_fx_values.h delar värdetolkning mellan Phrase, FX-redigering och Autofill. GRV och GGR använder motorns mask för 32 platser. Nollor hoppar över rader. Ett positivt tickvärde måste förekomma före slutmarkören för att groovet ska spela. En ny stoppande inställning ligger kvar i editorn fram till uttrycklig bekräftelse. Spelbara värden används direkt efter valet. Vid dragning sker groovevalet när fingret släpps. Äldre referenser behåller sina lagrade byte vid visning.

LST tolkar samma byte som motorn, från −128 till +127. Negativ nolla är enbart ett inmatningsläge. F14 och F24 visar Makeup när det aktuella spåret har Compressor på plats ett respektive två. Reglagets dB-värde hämtas från insertMap. Ingen ny bearbetning på ljudtråden.

# AMBR 0.2.8 Preview 7c.1

När en ny Saturation väljs via Track FX sätter selectTouchTrackInsert kurvversion 1 i values[7]. Saturation har fyra reglage. Den åttonde byten används endast som metadata i befintliga projektrader för spåreffekter av version 2. Den hämtas ur InsertConfig oberoende av automation. Äldre versioner, okända kurvor och nollvärden använder tidigare signalbehandling. Ett kurvbyte i samma effektplats följer InsertChains övertoning vid modulbyte. Master och andra moduler får ingen ny kurva.

Den nya kurvan använder det största kvadrerade kanalvärdet för varje stereopar och följer det med en tidskonstant på 15 ms. Referensen är roten ur dubbla den utjämnade effekten, minst halva den aktuella toppamplituden för att bevara anslag. Båda kanalerna använder samma referens. Under cirka −48 dBFS tonas färgningen ned mot tystnad.

Drive styr tanh med faktorn 10^(dB/20) − 1 på den relativa signalen. Vid 0 dB är detta steg linjärt. När inställningen ändras beräknas kompensation mot sinusens RMS med 16 punkter på en kvarts period. Därefter följer Tone och Level. En mjuk begränsning över amplitud 0,8 närmar sig 0,98 före Mix. Mix 0 % lämnar originalsignalen orörd. Den befintliga övertoningen på cirka 5 ms används vid manuella ändringar. Inga nya buffertar eller dynamiska allokeringar behövs i ljudtråden.

# AMBR 0.2.8 Preview 7c

TrackFXEditor i touch_track_fx.inc använder mixerns två befintliga InsertConfig per spår. Editorvalet är lokalt och ändrar inte markören i Song eller Phrase. Raden Track FX använder en tidigare tom yta. editHistoryCapture sparar enbart berörd plats. Pekgester grupperar en sammanhängande dragning. insertSelect och insertEdit uppdaterar de ordinarie räknarna så att befintlig automation hanteras av InsertChain::sync.

Vid en manuell parameterändring kopierar InsertChain det lilla tillståndet för Saturation eller Bitcrusher inklusive filterminne, senast hållna sampel och räknare. Gammal och ny behandling får samma inkommande ljud under en linjär övertoning på cirka 5 ms. Det krävs ingen ny allokering på ljudtråden. Den befintliga övertoningen vid modulbyte och bypass ligger kvar. Automatiserade ändringar från Phrase och Table styr fortfarande effektivt värde direkt. Inga nya projektfält.

# AMBR 0.2.8 Preview 7b.2

SampleVoice väljer AMBR enbart för Clean och Classic med InstrumentSample.ambrResonance. Vid SRS över noll blandas två parallella tillståndsvariabelfilter med samma brytfrekvens och filterläge. Den breda grenen behåller grundklangen. Den smala grenen ger en kort resonans som klingar ut. Vid själva brytfrekvensen har grenarna samma fas och förstärkningen motsvarar Q. Blandningen väljs så att första stegets förstärkning blir 0,5 × 2^(3,2r) för r = SRS/255. Classic når Q 16 och Clean cirka 22,6 i den smala grenen. Vid 24 dB per oktav följer ett extra brett steg. En mjuk begränsning ovanför amplitud 0,7 skyddar utgången vid aktiv resonans.

Vid noll används samma enkla signalväg som tidigare. När resonansen åter höjs kopieras det breda filtrets tillstånd till den smala grenen. Inga nya allokeringar i ljudtråden. Manuell växling omfattas av övertoningen från 7b.1. Sparformatet har en valfri rad `- AMBR resonance: 1` i samplade instrument. Saknas raden används Legacy. Övriga modeller och syntar använder ursprunglig bearbetning.

# AMBR 0.2.8 Preview 7b.1

Vid manuell ändring på en aktiv samplerröst sparar SampleVoice en kopia av VoicePostProcessor i förallokerat utrymme. Kopian innehåller det gamla filtrets tillstånd, enveloppen och förstärkningen. Både gammal och ny bearbetning får samma rörliga stereosignal. Läsposition, PCM, granulär motor och tidssträckning finns kvar i en enda instans. Övergången har komplementära vikter med kurvan 3t² − 2t³ under högst 6 ms, begränsat till en tick. Flera ändringar samma tick använder samma utgångsläge. Den ordinarie signalvägen fortsätter när övergången är slut. Ingen dynamisk allokering görs för övergången.

Vid anslag och avbrott släcks övergången. Den befintliga 2 ms-rampen används fortfarande vid anslag. Manuella ändringar av instrumentnivå och filter fångas även vid uppdatering av samma samples instrumentdata i den separata förhandslyssningen. Ingen ny övergång initieras av vanliga sekvenserade FX. Tidpunkten för tillämpning är fortfarande sequencerns nästa tick.

# AMBR 0.2.8 Preview 7b

Effekteditorn behåller råvärdet. SCF använder samma logaritmiska omvandling och heltalsavkortning som instrumentFXCutoff. SRS visar stegets sista SCF eller instrumentets brytfrekvens. Själva reglaget påverkar bara resonansen. Clean och Classic använder en fjärdepotens i filtret. Den mittersta halvan av dragytan motsvarar därför 96–176 med styckvis linjär avbildning i båda riktningar. Övriga modeller har kvar linjär styrning. SVL visar volumeShown men sparar alltid originalets åttabitarsvärde.

AudioCommandQueue jämför ändrade kommandon på ljudande steg vid projektbyte och kontrollerar uppspelningsläge, spår och position vid direktstyrning. Sista kolumnen för samma kommando gäller. En rensning lämnar aktiva Table-värden i fred. Vid verklig manuell ändring på en aktiv samplerröst använder bridgeLiveEdit den befintliga stereorampen från senaste utgående värdet över cirka 2 ms. Detta varken startar om enveloppen eller flyttar läshuvudet. Ordinarie sekvenserade FX, filterkoefficienter, förstärkning, filformat och övriga ljudkällor är oförändrade.

## Preview 7a – styr sändningen för den ljudande noten

DSN och RSN använder samma kommandokö och kontroll av spår, Song-rad, Chain-rad och steg som övriga direktstyrda FX. En separat provlyssning accepterar bara kommandon avsedda för den. Vid projektuppdatering jämförs sändningarna på samma ljudande not i båda versionerna. Det gör att även rensning, byte och ångring återställer rätt sändning. Sista kolumnen för samma kommando gäller. Delade Phrases är fortfarande delade.

Ljudtråden håller två korta ramper per spår utan nya allokeringar. En ändrad sändning övergår till sitt mål på cirka 5 ms, med samma förstärkning i båda kanalerna. Effektbussen hålls aktiv även vid nedgång till noll. Nästa not har sitt eget anslag. Ingen buffert för eko eller rum nollställs av reglaget.

send_gain.h delar mixerns befintliga nivåberäkning mellan ljud och gränssnitt. Motorn läser fortfarande heltalsprocent ur lagrade FX-värden. Vid dragning räknas önskad amplitud tillbaka till en representerbar nivå enligt projektets perceptualEffects. Endast nyval får ett startvärde. Förhandslyssning lånar PCM och kopierar låtens inställningar för effektreturer till en egen motor. Projektformat och befintlig uppspelning är oförändrade.

## Preview 6p – samma koordinater vid ritning och tryck

Android skickar redan pixelmåttet för 48 dp via waveMetrics. SDL läser det mellan gester och låser samma antal synliga rader för ritning, rullning, markering och träfftest. Surface ger de sista 0–3 rutnätsraderna noll höjd och hoppar över dem. Flikarnas och verktygens logiska radnummer är oförändrade. Med 640 dp tillgänglig höjd visas sex Phrase-steg, med 800 dp nio. Utan mätvärde behålls standardlayouten.

PhraseContext använder befintlig PhraseUsage och historikrevisionen för delning. Kontexttexten ligger inom samma rubrik och löper ut med en monoton klocka. Ingen timer eller ny kontroll körs på ljudtråden. Inget skrivs i projektfilen. Spårbyte, instrumentval, kopiering och borttagning behåller sina tidigare kommandon.

## Preview 6o – hela Song-rader

InstrumentHold känner igen radnummer i Song med stängd meny. markSong skiljer radnummer från spårrubrik och Chain-cell. Dock::songRows använder de tre nedre redigeringsraderna. editRow, editTrack och projektets historikrevision skyddar målet. Efter ändring följer markören den infogade eller återstående raden.

SongRowCopy lagrar en ChainCopy per spår samt markeringar och projektläge. Urklippet nollställs vid projektbyte. Repeat kopierar referenser. Duplicate och Paste reserverar först hela radens nya nummer i en lokal lista över lediga platser. Samma sökordning används som för enstaka celler. Även spår med samma ursprungliga nummer får var sitt nytt nummer. Tomma spår använder inga platser.

editSongRow kontrollerar platsen i Song och fångar Song och berörda Chains eller Patterns i en EditHistoryScope före första skrivningen. Alla 256 rader inklusive songHighlight kan flyttas. Efter avslutad ändring publiceras projektet till ljudmotorn. Inga ändringar av ljudfiler eller projektformat behövs.

## Preview 6n.2 – nummer och namn per spår

allocateTrackSlot söker i Android-bygget först bland de tio numren från 10 × (spårindex + 1), sedan från 90 till sista giltiga numret, därefter 0–9 och sist i övriga tiotal. Alla ursprungliga platser kan användas. Övriga plattformar behåller sina hexadecimala serier. findEmptyPatternForTrack använder samma sökning och skyddar även motsatta mappningsriktningen. Projektets tre separata uppsättningar av Chains, Patterns och Phrases behåller sin egen kontroll av upptagna platser. Befintliga referenser ändras aldrig av sökningen.

Project.trackNames har 16 byte per spår. Frivilliga rader med prefixet ## AMBR name T följer övriga namn och har nollbaserat spårindex. ProjectInit nollställer fälten. Ett eget historikobjekt lagrar bara det ändrade spårnamnet. Dialogen öppnas på spårrubriken i Song och sparar spår och historikrevision. Projektbyte eller en ny revision gör ett gammalt svar ogiltigt. Ingen ändring av ljudmotorns signalbehandling.

## Preview 6n.1 – val och provlyssning av referenser

touch_arrangement.h bygger vid öppning en lista över unika nummer och deras första kända position. Den aktuella cellen prioriteras, därefter aktuell Chain, aktuellt spår, andra spår och använt material utan Song-position. touch_arrangement.inc hanterar pekgester och Androids dialoger. Målspår, rad, referens och editHistoryRevision kontrolleras före ändring. En förälder som saknas och den valda frasen placeras inom samma EditHistoryScope. Ett namnbyte har egen historik.

chipnomadAuditionReference skickar spår, typ, nummer och transponering via LatestFrame. Ljudtråden stoppar tidigare uppspelning och använder sequencerns Chain- eller Phrase-läge. Före varje tick lånar den den första Song-raden i audioProject och vid behov första takten i Chain och Pattern 0. Efter ticken återställs de fälten och playheadMode. Redigerarens projekt och publicerade kopia lämnas orörda. Stop tar även bort en väntande provlyssning. Arbetet kräver ingen kopia av hela projektet per tick.

Chain, Pattern och Phrase har ett namnfält om 16 byte inklusive avslutande nolla. Projektskrivaren lägger frivilliga rader med prefixet ## AMBR name före EOF. C avser Chain, B avser Pattern och P avser Phrase. Saknade namn får tomma fält. Namngivna tomma objekt skyddas vid sökning efter lediga nummer. Historik och kopiering följer de befintliga objekten.

## Preview 6n – frikoppla en enskild Phrase

PhraseUsage räknar referenser i Song, Chains och Patterns i gränssnittstråden. En Phrase kan vara delad genom sin överordnade Chain även om bara en enda Chain-rad nämner numret. En sparad men inaktiv referens räknas också. Cachen för ritning följer projekt och editHistoryRevision, inklusive Undo och Redo. resetSounds nollställer projektkopplingen.

openPhraseActions sparar Song-rad och Phrase-nummer tillsammans med befintligt val av spår, Chain och rad. canMakeUnique jämför målet när kommandot visas och trycks. makeUnique kontrollerar aktuella referenser igen och reserverar lediga platser med befintliga spårregler. Ändringar av Song, Chain eller Pattern och Phrase fångas i en EditHistoryScope. Ingen projektskrivning görs före sista reservationen. Vid delad förälder kopieras hela strukturen inklusive dolda rader och längd. Enbart Phrase-numret på vald rad byts. Song-referensen skrivs sist.

Ett lyckat kommando anropar appPublishProjectEdit. Ljudmotorn, instrumentpoolen och projektformatet är oförändrade. Det behövs ingen extra lagring av ljudfiler eller delningssymboler.

## Preview 6m – tomt rutnät och första redigering

TrackDestination läser endast projektet. TrackCursor sparar den senaste positionen per spår i minnet. Återanvändning kräver samma Song-rad, Chain och Phrase på den sparade Chain-raden. Vid första besöket används källspårets steg och om möjligt samma Chain-rad. I annat fall används första tillgängliga frasen eller ett tomt rutnät.

Skärmen öppnas med setup(-2) vid spårbyte. Befintliga scratchPhraseRows och en skrivskyddad tom Phrase används för läsning utan projektplats. prepareTouchPhrase kopplar in createAtCursor inuti redigeringens historik. openCell hanterar en tom Song-cell. En befintlig kedja får bara den aktuella tomma referensen ifylld. En vanlig not och de nytillkomna referenserna ingår i samma ångrasteg. Instrumentets ljudimport har sin egen livscykel.

InstrumentReturn skiljer på Note och Instr och kontrollerar destinationen innan ljudet tilldelas. Val av spår skickar inget nytt Play. Ljudmotorns befintliga projektuppdatering publicerar den första ändringen. Ingen ändring av .cct-formatet, ljudmotorn eller antal steg.

## Preview 6k1 – redigering och lagring

- Navigering håller reda på aktiv Song-cell separat från skapande med openCell. Tom Chain visar ett explicit mål för första Phrase. Resample väljer inspelningskälla och öppnar Sample. Inspelning startar först på Record.
- Instr visar avrundat råvärde × 127 / 255. Bara vid redigering översätts användarvärdet tillbaka till instrumentets åttabitarsnivå. Phrase behåller sin egen 0–127-nivå. Instrumentets och notens förstärkning multipliceras fortfarande.
- InstrumentSample lagrar det exakta halvöppna intervallet [trimFirst, trimLast) i källans ljudramar. Projektfältet `Trim frames` är valfritt. De gamla markörerna finns kvar för äldre läsare. Sample-röst, förhandslyssning, stretch och export använder samma gränser. RegionPreview publicerar region och loopflagga atomärt.
- Threshold analyserar regionen en gång och filtrerar sedan de starkaste transienterna mot reglagets nivå. Snitten ligger i ett utkast fram till Apply. Lazy använder den aktiva förhandslyssningens källposition. Lyssning på en chop ändrar inte instrumentets loop.
- Historiken växlar markördata eller ljudbuffertar i kronologisk ordning. Nya ändringar efter Undo släpper den övergivna grenen. Högst 64 steg sparas i Sample. Äldre steg gallras över 64 MiB ljuddata, med undantag för senaste ljudändringen.

## Preview 6k – uppspelning av markerat område

I Sample går Play och Loop till ChopEditor när inspelning är inaktiv. Området hämtas från trimutkastet eller instrumentets start och slut. Under drag skickas gränserna direkt från gestens utkast till RegionPreview. Avbruten gest återgår till förra gränserna. Markörhistoriken är oförändrad. Zoom styr bara visningsfönstret.

RegionPreview använder befintlig SampleVoice med egen metadata och lånar PCM under provlyssningen. Den binds under ljudlåset och kopplas loss före projektbyte eller bearbetning. Ljudtråden läser start, slut och Loop i ett gemensamt atomiskt värde per buffert. Inget PCM kopieras när en markör flyttas. Uppspelningen följer källans samplingsfrekvens utan instrumentets tonhöjd, stretch eller sliceval. En kort övergång mot första ljudvärdet vid omslaget begränsas till 0,7 ms och högst en sextondel av loopen.

Spelpositionen behålls inom området. En ny start framför positionen flyttar uppspelningen till starten. Ett nytt slut bakom positionen leder till omslag med Loop och avslut annars. En avslutad engångsspelning kräver ett nytt Play. Låtens transport, instrumentets loopstart, projektformatet och de fyra chopmetoderna använder befintlig logik.

## Preview 6j – grafisk EQ och spektrum

EQGraph delar geometri mellan SDL och pekhanteringen. Frekvens mappas logaritmiskt över tre dekader. En punkt visar bandets inställda gain. En streckad linje förbinder punkten med den sammanlagda responsen där de skiljer sig. Kurvan använder instrumentEQResponseDb och samma avrundade biquadkoefficienter som ljudmotorn. Grafen räknas om vid ändrad EQ, bypass, samplingsfrekvens eller storlek.

Varje besök i EQ-redigeraren utgår från en kopia av en vald nivå. Den första markerade noten ger utgångsvärden för Note EQ och identifierar instrumentet. Tomma steg hoppas över. När endast bypass ändras behålls individuella värden. En delad instrumentbank delas upp först vid bekräftelse av en filterändring. Note EQ lagrar tre valfria Q-värden i fältet `q=` efter `edit=` och före eventuell `timing=`. Värdet noll ger motsvarande standardvärde från tidigare versioner.

LatestFrame överför det senaste utkastet via tre förallokerade platser med en producent och en konsument. Ljudmotorn läser på tickgränsen. För redan klingande toner används spårets liveSong, liveChain och liveStep. Instrument matchas på instrumentnummer. Master ligger efter spårens bearbetning. Vid ändring och förbikoppling blandar InstrumentEQFilter gammal och ny signal under 128 ljudramar. Apply publicerar projektet innan utkastet släpps. Cancel tar bort utkastet. Ordningen är Note EQ → Instrument EQ → Master EQ för vanliga samplingsspår.

När EQ är öppen skickar ljudtråden 4 096 sammanhängande stereoramar åt andra hållet utan att vänta. Gränssnittstråden använder ett Hann-fönster och befintliga Signalsmith Linear för en komplex FFT med vänster och höger kanal. Positiva och negativa frekvensers energi summeras så att motfas inte släcker signalen. 96 logaritmiska staplar visar toppvärden mellan −72 och 0 dBFS med avklingning. Uppdateringen är cirka 11 gånger per sekund vid 44,1 kHz. Inget nytt externt beroende.

## Preview 6i – rytm under uppspelning

RhythmPreview utgår från en kopia av projektets valda Phrase och GrooveSettings vid varje ändring. Enskild Timing sätter ett absolut värde med gränser från grannstegen. Markeringens Timing är relativ. Samma Batch::apply och Batch::setGroove används vid bekräftelse i writeBatch. Cancel, skärmbyte och byte av projekt släpper utkastet. Spår och Phrase kontrolleras före publicering och skrivning.

Under ett drag överför gränssnittstråden högst en ny kopia per uppdatering till AudioCommandQueue. Tre förallokerade platser och ett atomiskt index förmedlar det senaste värdet från en producent till ljudtråden. Ljudtråden hämtar det vid nästa motortick utan att återställa röster, spårpositioner eller effektkedjor. Ett väntande komplett projekt har företräde. Producenten försöker då igen. När en annan projektändring måste överföras samtidigt inkluderas utkastet i den fullständiga ljudkopian. Cancel och bekräftelse publicerar det aktuella projektet och ersätter väntande utkast.

Humanize använder förslagets frö, stegets index och ett separat slumptal per parameter och OFF-kolumn. Timing väljer heltal inklusive noll inom återstående utrymme för ±5 ticks. Om alla förskjutningar hittills är lika prövas ett annat tillåtet värde. Eager påverkar sannolikheten för ett ensidigt intervall. Feel påverkar bland annat taktslag, svaga noter och gradvis tidsförskjutning. Velocity och Length använder heltalsdelen av respektive procentuellt spelrum. Ingen effektkolumn byts ut. Original och förslag behöver inga nya fält i projektfilen.

## Preview 6h – startskärm och arbetsyta

TitleLayout använder fönstrets pixelmått för både teckning och tryck. Android visar originalets AMBR-logotyp direkt ur titeltexturen och ritar texten med gränssnittets teckensnitt. Autosparningsfel har företräde framför korta meddelanden. Makefile.android för in versionName från Gradle via AMBR_VERSION. Skriptet för APK använder samma versionsnamn.

gridFirst och gridEnd beskriver den första raden och gränsen efter den sista synliga raden. Chain och not- eller chopval börjar på skärmrad 2, övriga rutnät på 3, räknat från noll. Samma omräkning används för teckning, pekning, färggrupper, markering, spårbyte och redigerare. Enskild Timing använder fortsatt setTiming och befintlig historik.

I Sample bestämmer waveBottom nedre gräns för både vågform och markeringshandtag. sampleReturnRow tar hänsyn till ångrahistorik och trim. Övergripande Stop stoppar både provlyssning och transport. Stop rec avslutar bara tagningen.

## Preview 6g – gester i rutnätet och provlyssning

SDLSurface skickar den sista rörelsen före fingersläpp även när Android hoppat över en MOVE. SDL 2 använder den senast registrerade positionen vid UP. Vid ACTION_CANCEL reserveras negativt tryck för att avbryta kontakten i corelib_mainloop. Vid vybyte, avbrott eller ny kontakt rensas gestens tillstånd.

GridContact i touch_grid.inc äger rörelsen från första kontakt till släpp. En rörelse utanför tröskeln för tryck förblir en rörelse. RowDrag nollställer överskott vid ändlägen. Vid markering sparas första absoluta steget och den tidigare bitmasken. Varje ny räckvidd kombineras med masken. tickGrid använder SDL-tid oberoende av antal pekhändelser. De yttre tre fjärdedelarna av första och sista synliga raden ger cirka 2–12 steg per sekund. Bara Phrase har flerstegsmarkering.

deliverOnRelease provspelar en kopia av raden. Vid enkeltryck används samma writeTapNote i befintlig redigeringshistorik efter 270 ms eller när en annan cell trycks ned. Ingen extra provspelning vid skrivning. Dubbeltryck i samma cell öppnar väljaren. För vanlig tonal notinmatning används fyrdubbla oktavstorleken med samma reservvärde som i motorn. Automatisk C4 går förbi skalans notlås. Manuellt notval följer låset. Choppade instrument använder spårets tidigare not och behåller explicit Slice FX. Projektformat, ljudtråd och lagring är oförändrade.

## Preview 6f – Androids ingångar och en gemensam vågform

Auto representeras av att ingen ingång är sparad. SDLAudioManager filtrerar inspelningsbara AudioDeviceInfo vid både upptäckt och anslutning. SDL får is_capture för källor. Enhetshändelser uppdaterar listan på gränssnittstråden när den är ledig. Ett borttaget oöppnat ljudkort ska inte avbryta andra tagningar. chooseRecordingInput används av både visning och inspelning. En manuellt vald källa måste matcha namnet. Android kontrollerar identiteten hos den routade ingången efter läsning. Förlorad källa avvisar blocket. SDL:s frånkopplingshändelse går via finishCable eller touchFinishExternal före omstart av ljudet. recordStop tömmer skrivkön, stänger en aktiv WAV och förkastar en tom tröskelväntan.

Record och Load sample använder befintlig sökning efter lediga platser. Import från Sample byter plats först när filen har kommit tillbaka. Aktivt val av ersättning i instrumentredigeraren har kvar sin separata funktion.

Android skickar skärmens marginal och greppstorlek i pixlar vid layoutändring. WaveArea används av både SDL-renderaren och gesttolkningen. Målet är 28 dp marginal eller systemets sidogest plus 4 dp, samt 48 dp grepp. På små ytor begränsas de till en femtedel respektive en fjärdedel av bredden. Drag beräknas från ursprungsläget. Nypning tar över och kasserar ett pågående flyttförslag. Trim är ett förslag tills Apply trim. Loopstart och snitt registreras vid släpp. En återanvänd PCM-adress får inte föra över historik till en ny session. Det är därför Sample nollställer verktygen vid start men behåller historiken mellan tillfälliga menyer.

## Preview 6e – navigering utan sidknappar

Surface använder gridRow för både träfftest och cellinnehåll. Phrase har nio steg i normalvy och vid flerval. Öppna värdeeditorer har åtta. phraseOffset håller nedersta steget inom frasens 16 rader vid byte av vy. Radnummer går till markering och värdekolumner till scrollning. Vid scrollning i flervalsläget behålls masken med absoluta stegnummer. Färg och taktstreck följer också stegnumret.

I Song ligger rubriker och spårceller i samma horisontella klippområde med radnumren utanför. Under svepet ritas även den angränsande gruppen. Vid släpp efter minst en sjättedel av skärmens bredd väljs motsvarande kolumn eller sista befintliga spår i en kortare grupp. Bara markören flyttas. Direktval och svep i Song går via touchSelectSong utan openCell. I Chain hoppar svep över tomma Song-celler. Explicit val via Track behåller tidigare funktion för att skapa en kedja.

## Preview 6d – spårval i Chain

Dock::tracks återanvänder spårvalet från Phrase. RowDrag låser dragningen till en axel. Sidbyte sker vid släpp efter minst en sjättedel av skärmens bredd. Svep söker en befintlig kedja före selectTrack eftersom openCell annars kan skapa nytt innehåll. Direktval behåller tidigare beteende för tomma platser.

## Preview 6c – pekytor och redigeringshistorik

Surface använder samma radgränser för rendering, träfftest och spårgenvägar. En öppen editor får åtta rader. I stängd vy flyttas spårvalen i Chain ned en rad. RowDrag räknar hela rader från startpunkten. SDL klipper återstående förskjutning till listan och nollställer den vid släpp. En scroll förbrukar trycket och avbryter väntande långtryck.

ChopEditor lånar PCM och håller preliminära instrumentmarkörer i pending. Förhandslyssning av trim använder en temporär patch. Apply trim överför ändrade markörer och skapar ett historiksteg. Reset trim återställer markeringsintervallet. Historik för enbart inre skärpunkter lämnar zoomfönstret orört. WaveWindow begränsas till instrumentets intervall utanför trimläget. Crop och Delete region är separata operationer som skapar redigerade WAV-kopior.

Load sample använder befintlig Androidväljare och importSlot. WAV-menyn kopplas till instrumentnamnet. Android använder projectInitTouchSong för nytt projekt och tom start utan sparat projekt. 80 BPM vid 24 tick per fjärdedel ger 32 tick/s. Filinläsning, import och övriga plattformar behåller befintliga vägar. Inga nya beroenden eller ändringar av projektformatet.

## Preview 6b – uppspelningsmarkör

Efter varje renderat förlyssningsblock publicerar ljudtråden SampleVoice::playbackFrame() atomärt. Pekvyn kontrollerar att instrumentets PCM hör till aktuell sampling och räknar om positionen till skärmpixlar i intervallet [viewStart, viewEnd). Markören ritas sist. Ljudutgångens buffertfördröjning kompenseras inte.

### Gester i Sample och BPM

Androids SDL-loop lämnar vågform och BPM till touch_direct.inc före vanlig cellhantering. En kontakt äger gesten till släpp eller avbrott. Vid en nypgest ignoreras båda släppen. Panorering och zoom utgår från samma ursprungliga fönster under hela gesten. Omritningar slås ihop per bildruta. Ett drag använder en tillfällig kopia av instrumentets metadata med lånad PCM och återanvänder vågformens omslagskurva. Ändringen publiceras först vid släpp, vilket gör att nypning kan avbryta ett drag.

touch_wave_edit.h räknar om skärmpositioner till ljudramar. Skärpunkterna lagras i befintliga sliceBounds. Äldre jämna indelningar utan punkter får explicita gränser vid första redigering. Trim använder motorns två olika 8-bitarsomvandlingar. MarkHistory sparar upp till 64 steg utan PCM per redigeringssession. Operationer som byter ljudfil använder befintlig separat historik.

Tempoändringar följer projektets interna klocka, 24 tick per fjärdedelsnot, och publiceras via appPublishProjectEdit. Tap Tempo återanvänder ProjectTapTempo med upp till fyra intervall.

# AMBR 0.2.8 Preview 6a

recordStop och recordClear uppdaterar editorns förhandsbild efter att fönstret anpassats till den nya längden. renderPCM16Preview beräknar minsta och största värdet för alla kanaler per kolumn. Mono har samma beräkning som tidigare.

I Android används touchWaveLayers för att läsa editorns befintliga bitmapp och markörmasker på gränssnittstråden. Under pågående inspelning visas enbart inspelarens signal. En tom plats ger tomma lager. drawTouchWave ritar i samma område som touch för Trim och Chop, utan att kopiera ett utsnitt från originalgränssnittet. Inga nya ljudbuffertar eller ändringar i ljudtråden.

# AMBR 0.2.8 Preview 6

Song-rubriken och sparkommandona i Menu går via samma spar- och backupkod i touch_storage.inc. StorageMenu använder 6 för namndialogen och 7 för Recent med bekräftelse. Filåtgärd 8 exporterar trimområdet genom en tillfällig kopia av samplehuvudet. wavRegion lånar PCM och justerar startadress per kanal samt antal ramar under synkron skrivning. Uppspelningsfönstret får samma exklusiva slutram som vid Crop. Projektets ljuddata och markörer är oförändrade.

Sample lagrar målet oberoende av provlyssningens instrumentnummer. Samma returnToStep som i Instr jämför spår, Song-rad, Chain-rad och Phrase innan instrumentcellen skrivs. Separat retur med fliken Phrase använder sparad markör. Den förenklade samplern har en enda Record-yta under vågformen. transportKey översätter resterande transportfält till befintliga kommandon. Resampling använder originalets spårinspelning. Val av enhet sparas separat och öppnar ingen inspelning i sig.

För befintliga noter får TapPair minnas att första provlyssningen redan utförts. Därmed kan ett andra tryck fortfarande öppna redigering utan dubbelt ljud. Tomma celler inväntar andra trycket före skrivning. Dock::chops och Dock::chopNumber delar träffytor och rendering med övriga trackerfält. Notindex och SLI följer Preview 5. Direktval och cellval använder samma skrivväg.

Humanize lagrar tre parameteruppsättningar med separata slumpfrön. Förslaget skickas enbart till ljudkopian fram till Done. Vid parameterändring hålls det aktiva förslagets frö fast. Cancel återställer projektets ljudkopia. swingTicks är samma beräkning för uppspelningen och visningen, före individuell timing och begränsning till ±5 tick. Ingen ändring av projektformatet.

# AMBR 0.2.8 Preview 5

Äldre koder 0–192 och Equal 128 (254) läses som tidigare. InstrumentSample.slice är 16 bitar. Nya koder från 256 lagrar grupper om 64 för lägena Equal, Auto och Lazy. Manual använder Lazy. Markörerna har 128 positioner i källans ljudramar. Projektrader läses i en 2 048 bytes buffert. Projektet lagrar markörerna separat från PCM.

Notväljaren utgår från notindex och använder SLI när delens index överskrider tonlistan. Detta kräver en ledig effektkolumn eller en befintlig SLI. En vanlig not återställer SLI till 0 vid direktval. Övriga effekter bevaras. En enskild referens till originalet räcker för samtliga delar.

Vågformsfönstret följer samma koordinater vid rendering och beröring. Edit audio bearbetar en kopia och sparar den till en ledig fil innan PCM byts med pausad ljudmotor. En alternativ ljudversion hålls i editorns befintliga ångerminne. Spår som använder samma instrument hör samma ändring.

# AMBR 0.2.8 Preview 4

Inspiration från [SampQOL v0.5.2](https://snarebes.github.io/SampQOL-OS/#humanize-notes). Självständig implementation. Timing begränsar individuell förskjutning till 0–5 tick. Velocity anger procent av varje nots volym. Feel minskar spridningen och ger accent på fjärdedelarna, lätt fördröjning för svaga slag och gradvis drift inom frasen. Eager väger in en gemensam riktning. Vid ±100 % används hela förskjutningen åt samma håll. Length varierar befintlig OFF-tid i procent. OFF tillåts nu tillsammans med microtiming. Inställningar kopieras vid Shuffle. Senaste tre uppsättningarna och deras slumpfrön sparas tillfälligt. Projektet ändras endast genom Done.

# AMBR 0.2.8 Preview 3

Varje Humanize-förslag har ett fast slumptillstånd. Vid byte skapas en ny kopia av frasen från projektet på redigeringstråden. Bara kopian i ljudkön ersätts. Apply räknar fram samma värden från den oförändrade frasen och använder befintlig historik. Två eller fler giltiga noter får minst två olika tidsförskjutningar när timing är på. Tomma rader hoppas över.

# AMBR 0.2.8 Preview 2

Redigering gäller en fras på ett spår. Batch använder 16 bitar och befintlig skrivisolering och historik. Humanize väljer heltalsavvikelser vid Apply. Velocity avser Phrase-volym 1–127, med 100 som bas för utelämnat värde. Tyst volym lämnas tyst. Swing lagras separat och räknas vid spelning. Rad går före spår som går före globalt värde. Inherit tar bort en lokal regel. Vid 50 % spelas raka steg. MPC förskjuter varannan sextondel och SP varannan grupp om två steg. Fördröjningen är två gånger avvikelsen från 50 % gånger gruppens längd, avrundad till tick. Note timing läggs till före begränsning till ±5 tick.

Projektet lagrar valfria edit-fält på frasrader, EQ bypass på instrument och AMBR groove före EOF. Det befintliga timingfältet skrivs sist på raden. Uppspelning kopierar Note EQ vid notstart. Ett återanvänt filter per spår ligger före instrumentets EQ-bank och masterfiltret ligger på mixen. Vid redigering av en delad instrumentbank väljs en ledig bank. Nytt läge i Phrase använder befintliga textceller och tillfälliga verktyg.

StemSplit arbetar på en PCM-kopia i en bakgrundstråd. Hannfönster på 1 024 sampel med 50 % överlapp. Positiv spektral förändring ger en transientmask, låga frekvenser viktas till bas och centrerat mellanregister till sång. Other får resten. Export bevarar kanalantal och frekvens och söker lediga gruppnamn i samples/Stems. Inga nya externa bibliotek eller modeller.

# AMBR 0.2.8 Preview 1

Trim och uppdelning ändrar instrumentets markörer. Originalets PCM behålls. De senaste 64 ändringarna ligger i en lokal historik medan editorn är öppen. Equal 128 använder den tidigare reserverade koden 254 med beräknade gränser. Övriga lägen behåller 64 lagrade punkter. Lazy läser positionen under ljudlås från en separat förhandslyssning. Threshold använder spektralflöde med omvänd känslighetsskala. MediaExtractor och MediaCodec avkodar första ljudspåret på filväljarens arbetstråd via temporär PCM16-WAV och lämnar över till befintlig import. Ingen ny extern bibliotekslicens. Steg 1 kan läsas i slutet av föregående fras utan att den synliga spelmarkören flyttas.

# AMBR 0.2.7.12e – Utökad Timing

Timing använder samma valfria projektsuffix som 12c. Originalvärdena −1, 0 och +1 behåller sin betydelse. Motorn jämför återstående tick med nästa nots försprång och sparar måltick för en fördröjd not. Två överlappande noter prioriteras i radordning.

# AMBR 0.2.7.12c – Timing och FX-hjälp

PhraseRow har ett separat timingfält i tick. Textprojekt får ett valfritt suffix timing=-1 eller timing=1. Saknat suffix ger noll. Värdet tar ingen FX-plats. Uppspelningen läser nästa lämpliga notrad ett tick i förväg eller väntar ett tick och behåller den ordinarie spelmarkören. Tidiga rader hoppas över vid själva steggränsen. Ljudmotorns befintliga bytevärden för effekter behålls. Touch visar signerade offsetvärden. Hjälpen återanvänder instrumentets befintliga beskrivning och kompletterar med exempel för vanliga effekter.

# AMBR 0.2.7.12a – Live FX

EffectEditor skriver via touchWriteFX och följer nytt frasindex efter isolering. editHistoryGesture samlar en reglagegest. Ljudtråden tar emot Live FX via den befintliga kommandokön. Spår och notens ursprung i Song, Chain och Phrase avgränsar uppdateringen. Stoppad transport använder en separat förhandslyssning med radens effekter och instrument på plats 0. Uppspelningspositionen för den aktiva noten ingår bara i körminnet. Projektformatet är oförändrat.

# AMBR 0.2.7.12

PhraseRow har tre FXCell med 16-bitars kommando-ID och ett värde på åtta bitar. effectColumns styr endast visningen. Kommandon och värden visas på separata rader i samma cell. EffectEditor lagrar ett utkast tills OK. touchFXList använder originalets grupp- och instrumentfilter och återställer den äldre väljarens tillstånd. Instrument söks med lookupInstrument från aktuell rad. touchWriteFX använder canonicalWritable, historik och canonicalFinishEdit precis som övriga stegredigeringar. Uppspelaren och projektformatet är oförändrade. Se [FX_CATALOG.md](FX_CATALOG.md).

# AMBR 0.2.7.11b

Time Stretch återanvänder speedPercent, stretchMode och speedAlgorithm i InstrumentSample. Sync av ger fri hastighet 1–500 procent. Vid Sync på styr 24, 48, 96, 192, 384, 576 eller 768 tick längden. Fyra slag per takt. Filkod 6 betyder fortfarande åtta takter. Ny kod 7 betyder sex takter. Pekvyn sorterar dessa musikaliskt. Motorn använder Signalsmith för synk. Övergång mellan motorernas två läspositioner kan förskjuta positionen under spelning. Ingen ny PCM-kopia krävs för en ändring. Skivade ljud behåller sina markörer och använder Granular.

Vid outputSeek förbrukar Signalsmith även inputLatency ramar. När ljudkällan tar slut matar motorn motsvarande antal nollramar innan den tömmer utgången. Detta ändrar längden på engångsljud i Clean och Sync. Kallstart utan förläsning får ingen kompensation.

# AMBR 0.2.7.11a

Preview spelar en kopia på plats 0 i en separat ljudmotor. SDL samlar ändringar per bildruta. refreshInstrumentPreview kontrollerar källinstrumentet och publishPreviewControls kopierar enbart reglagevärden. Motorns ordinarie kö byter parameteruppsättning utan ny not eller ny PCM-buffert. Vid upptagen kö görs ett nytt försök nästa bildruta. Stop rensar kopplingen.

# AMBR 0.2.7.11

Page::sound delar instrumentval och flikar med Instr. touch_sound.inc kopplar rader till motorns värden och ändringshistorik. WAV-byte använder filväljarens befintliga återanrop och kräver samma aktiva plats när resultatet kommer tillbaka. Ändringen gäller alla noter på instrumentet. Table använder originalets navigering till cInstrument och skapar ingen ny tabellreferens.

InstrumentSample har fått fineTune i cent från −99 till +99. Vid normal uppspelning adderas värdet till halvtoner och notens finjustering. Ett aktivt SPT-kommando behåller sin befintliga överskrivning av tonhöjden. Projektfilen får raden `- Sample fine: N` enbart vid annat värde än noll. Äldre projekt får noll. Samplerns tider följer motorns kvadratiska kurva upp till 5 sekunder. Markörerna visas i procent av antalet ramar med originalets konvertering.

# AMBR 0.2.7.10

Android visar namn- och valdialoger. JNI lämnar resultat till SDL-tråden som sparar eller öppnar genom befintliga projekt- och WAV-funktioner. Recent håller högst åtta sökvägar i SharedPreferences. Save As skapar en ny fil under projects. Save i Song kopierar den befintliga CCT-filen till en temporär fil och byter namn till .bak.cct före skrivning. Om kopieringen misslyckas avbryts Save. Kopian gäller projektfilen, externa ljudfiler kopieras inte. Resume använder befintligt autosparande. Efter Resume eller återställning krävs nytt namn för att undvika att fel projekt skrivs över.

Mic och Line In använder samples/Recordings. När en tagning laddats lossas sökvägen från editorns tillfälliga filhantering. Save as WAV sparar en separat 16-bitars kopia av hela ljudbufferten. Export WAV gör samma sak och öppnar Androids dokumentväljare. Kopian finns kvar även vid avbruten export. Rename instrument ändrar visningsnamnet, källfilen behåller sitt namn.

Gestgranskning. På fylld not i Phrase ger korttryck provlyssning, dubbeltryck notval och långtryck radering. På spår väljer korttryck spår, dubbeltryck växlar Mute och långtryck Solo. I WAV-listan provspelar korttryck och dubbeltryck laddar. Namnfälten öppnar sina val med ett korttryck.

# AMBR 0.2.7.9

Före start ackumuleras fyra poäng per stereoram med minst en kanal vid eller över tröskeln. En poäng dras av per ram under tröskeln, med golv noll. Gränsen motsvarar cirka 0,5 ms sammanhängande signal. Förinspelningen behåller anslaget. Mätare och vågform följer ingången även under väntan. Längre störningar kan fortfarande utlösa start.

# AMBR 0.2.7.8

SignalRecorder körs på befintlig skrivartråd. Sista ljudblocket behandlas även efter att tråden stoppats. En cirkulär stereobuffert håller upp till 100 ms av ljudet före tröskeln. En topp i endera kanal startar tagningen. Silence stannar efter en sekund med båda kanalerna under halva startamplituden. Manual ignorerar tystnad. Release använder ofiltrerad inspelning och stopp vid fingersläpp. UI läser tillstånd atomärt. Stop under väntan stänger och tar bort den tomma inspelningsfilen och frigör en ny temporär instrumentplats. Övriga inspelningar använder direktläge.

# AMBR 0.2.7.7

Vid SDL_FINGERUP kunde en ändrad träffyta skriva över det utlösta långtrycket med en dragrörelse. releaseMotion bevarar en redan hanterad gest så att finishCable körs för samma finger oberoende av ny träffyta.

# AMBR 0.2.7.6

Vid öppning av en tom sampler återställs en avslutad inspelningssession även om platsnumret är samma. Endast sökvägen i inspelningssessionen töms. Den tidigare WAV-filen raderas inte av återställningen. Ingångslistan ligger ovanpå den aktuella vyn. Valet sparar enhetsnamn via befintliga inställningar. Vid inspelning kontrolleras vald enhet på nytt. En otillgänglig sparad ingång ska inte ersättas med mikrofonen.

# AMBR 0.2.7.5

Nottryck använder befintlig separat förhandslyssning i högst två sekunder. Saknad stegvolym ger 100. Effekter och tidigare steg simuleras inte. Vald ingång matchas mot sparat enhetsnamn. Namnkollisioner får Android-ID och kan behöva väljas om efter återanslutning. Utan sparat val prioriteras en entydig kabel, annars en ensam mikrofon om ingen kabel finns. Vid saknad vald ingång avbryts snabbstarten. Android verifierar fortfarande routning vid läsning.

Efter Stop läses WAV i separat buffert. En gemensam faktor används för båda kanalerna. Under −50 dBFS lämnas ljudet orört, maximal höjning är 18 dB. Därför kan låg nivå kvarstå. Detta är ett nivåskydd och ingen brusklassificering. Sparning via temporär fil föregår bytet i motorn. Vid skrivfel försöker appen läsa tillbaka originaltagningen. Bearbetningen görs på gränssnittstråden, så långa tagningar kan ge väntetid. CLIP bygger på visade toppvärden och kan missa korta toppar.

# AMBR 0.2.7.4

PhraseCopy sparar alla 16 steg och radens transponering separat från Chain-urklippet. Instrumenten delas via sina nummer. Befintlig allokering reserverar en ledig Phrase i samma historikpost som Chain eller Pattern. I förenklat läge får nästa tomma rad efter sista aktiva raden texten Paste när urklippet har innehåll. Dolda referenser skrivs aldrig över. Projektbyte tömmer urklippet via resetSounds.

# AMBR 0.2.7.3

ChainCopy håller en ögonblicksbild av Chain eller Pattern inklusive dolda värden och referenser. Återställs vid screensInitAll. Paste och Duplicate använder befintlig spårallokering och grupperar Song och den nya platsen i en ångring. Samplets grundton beräknas som i updateSampleVoices. Skivade samplingar behåller tidigare notval för att inte byta slice. Ingen ändring av ljudmotor eller projektformat.

# AMBR 0.2.7.2

WavBrowser öppnas endast för touch-wav. SAF-frågor körs på en separat tråd. En generationsräknare avvisar sena resultat. MediaPlayer spelar direkt från URI och frigörs vid byte, paus och avslut. WavTap har separat tillstånd för korta samplingar. Importen behåller tidigare synkron kopiering och sampleReady. Stora filer kan därför blockera gränssnittet vid import. Recent anger kopierade filer, inte bekräftad avkodning. Borttagning av favorit tar bort genvägen och behåller läsåtkomst för Recent.

# AMBR 0.2.7.1f

InstrumentReturn håller reda på ursprungscell och rullposition oberoende av provlyssnat instrument. Kontrollera spår, Song-rad, Chain-rad och Phrase före tilldelning via assignSlot. Huvudflikarna lämnar tilldelningsläget.

# AMBR 0.2.7.1d

Android och testbyggen jämför föregående och ny projektversion vid ljudtrådens publiceringsgräns och vid ombyggnad av röster med pausat ljud. Endast ett stoppat spår utan kö eller aktiv MIDI som får en första spelbar fras på aktuell Song-rad ansluter. Det utgår från första frasen och följer steg, groove, hastighet och loop från första spelande Song-spåret på raden. Inga ljudröster kopieras. Offlineexport med stopRange undantas.

# AMBR 0.2.7.1c

Surface::bounds delar rubrikytan i två rader och tre kolumner. Ritning och pektest använder samma rektanglar. De sex flikarna har egna ID inom den befintliga rubrikraden. Valdialogerna behåller sina egna kontroller.

# AMBR 0.2.7.1b

quickWav använder den befintliga laddaren utan att öppna Sample. Den kontrollerar vy och tom målplats vid återkomst. Vid misslyckad avkodning återställs den nya platsen. Line In behåller sitt inspelningsflöde.

# AMBR 0.2.7.1

Pekredigering går genom touchEditStep med befintlig historik och skrivskydd för delade fraser. touch_note.h ändrar endast not, instrument och volym. Snabba tryck på olika noter slutför föregående val före nästa träff. Vid stopp används en separat förhandslyssning på upp till 500 ms. Play använder Song även från Phrase och Chain. Instrumentradering anropar originalets setInstrumentType via touchSelectType och lämnar referenser och filer kvar.

# AMBR 0.2.7

Spårval återanvänder openCell och originalets Song-markör. Väljaren delar rad 11–12 med tillfälliga verktyg. TapPair väntar 270 ms på ett andra tryck. En annan cell slutför väntande spårbyte innan nästa träff beräknas. Långtryck efter 450 ms. Spårminnet återställs i screensInitAll. Efter laddning härleds namn från första giltiga instrumentet från aktuell Song-rad. Ingen ändring av filformatet eller ljudmotorn.

## 0.2.6 – kabel och gestval

SDL skiljer kort tryck, dubbeltryck inom 270 ms på samma tomma plats och långtryck efter 450 ms. Övriga celler behåller sin befintliga tryckhantering. touch_capture.inc återanvänder inspelaren och WAV-laddaren. Stegets index och fras sparas för återgång.

Java märker varje källa enligt AudioDeviceInfo. Automatiskt kabelval accepterar endast USB, Wired eller Line. Vid flera ingångar krävs en entydig sparad träff. SDL kontrollerar källtypen igen vid öppning. AudioRecord jämför faktisk rutt med valt enhets-ID innan ljud lämnas vidare. Vid enhetsbortfall stängs en extern tagning före omstart av ljudet. Inga nya beroenden.

## 0.2.5 – långtryck på instrumentceller

InstrumentHold mäter tid i SDL-millisekunder från fingerkontakt. Det aktiveras enbart för Instr i de åtta synliga stegen i Phrase. Rörelse utanför toleransen eller byte av cell avbryter långtrycket. När listan visas konsumeras resten av gesten. touch_step_instruments.inc håller kvar frasindex och stegrad och anropar touchEditStep med samma historik som numeriskt instrumentval. En ledig plats kan tilldelas en typ med väljaren från 0.2.4.

## 0.2.4 – instrumentval

touch_instruments.inc delar instrumentkatalog och typbyte med screen_instrument.cpp. Både en tom rad och typfältet i den äldre vyn går till samma väljare. Väljaren håller reda på aktiv instrumentplats, kategori och eventuellt väntande byte. Först efter ett slutligt val anropas originalets selectInstrumentType. Projektformat och ljudmotor är oförändrade.

Surface använder hela bredden för varje instrumentrad. Typväljaren har en egen sida så att tryck och drag där inte påverkar parametrarna under listan. Pekytorna omfattar även tomrummet intill texten.

## 0.2.3 – separata nivåer i trackern

Den senare användarinstruktionen ersätter förslaget i SPECIFICATION.md §6 om integrerad Chain. I trackern används tre flikar och ett tillfälligt verktygsfält. Sample nås via Menu. De separata ljudverktygen behåller sin egen navigering.

touch_tracker.inc ritar Chain utifrån vald Song-position och delar markören pChainRow med originalmotorn. Song använder assignSongValue, Chain använder projektets kedja eller mönster direkt. Hänvisningar delas mellan positioner. Ändringar av kedjerader gäller alla positioner som länkar till samma kedja. Transponering tolkas som signerad byte enligt uppspelningen. Värden lagras i ett utkast fram till OK. New, Clear och Reset är direkta historikoperationer. Vybyte kastar utkastet. Den tidigare snabbvägen från Sample bevaras för en tom Song-cell.

Surface delar rit- och träffgeometri för infällda och öppna verktyg. De åtta raderna växer när verktygen fälls in. Inget nytt projektformat eller ljudberoende.

## 0.2.2 – import och direktredigering

Import Audio använder befintligt ACTION_OPEN_DOCUMENT. Markören touch-wav väljer direktimport till samples med ett slumpmässigt filnamnssuffix. Efter stängd fil skickas bara det sanerade namnet via JNI. SDL-tråden hämtar namnet under ett kort mutexlås, bygger sökvägen via arbetsmappen och anropar befintlig WAV-laddare utanför låset. Om samplern lämnas finns kopian kvar för Load WAV. PCM byts med befintlig ljudpaus. Originalets Files-flöde finns kvar.

Varje pekrad reserverar åtta ID:n. Samma Surface används för ritning och träfftest. Reglage fångar dragningen före scroll. Volym för frassteg ändras vid släpp i en historikoperation. Kopiering omfattar samtliga tre effektkolumner. Instrumentprov använder ljudmotorns befintliga förhandslyssning. Mätarna läser monitorDisplayTrackPeak. Projektformat, ljudmotor och externa beroenden är oförändrade.

## 0.2.1 – pekvyer

Android använder touch::Surface för gemensam geometri vid rendering och träfftest. SDL skickar celltryck och vertikal förflyttning till appens händelsehantering. touch_surface.inc läser projektet och uppspelningsstatus. Specialvyer använder den tidigare pekpanelen. More öppnar detaljläget.

touch_song.h använder projektets lediga platser och EditHistoryScope. En ny Song-referens publiceras sist när både kedja eller mönster och fras finns. För befintliga referenser öppnas första giltiga frasen. Notknapparna använder phraseScreenRecordMidi med valt instrument och velocity 100. Ljudtråden och filformatet är oförändrade.

# Pekgränssnitt i 0.2

Android använder stående läge i både manifestet och SDL. På stora skärmar kan Android själv bestämma orientering. Den gamla 40 × 20-vyn i överdelen behåller projektets fält, markörer och pekmappning. Under den finns sju rader. touch_panel.h delar samma pixelgränser mellan rendering och träfftest och definierar Amber-paletten. corelib_gfx.cpp ritar text med originalets teckenatlas och markerar aktiv flik med understrykning. SDL-versionerna för andra plattformar behåller sin tidigare layout.

corelib_mainloop.cpp följer ett finger från nedtryckning till släpp. En panelknapp aktiveras först vid släpp i samma ruta. Vertikal dragning i rutnätet förflyttar markören ett steg per tröskel. Horisontell justering använder befintlig touchAdjust. Appens UI-tråd tolkar panelens touchTap med x = −1 och y = knappnummer. touch_actions.inc använder screenSetup och ordinarie redigeringshändelser. Undermenyer och inspelning begränsar flikbyten för att behålla existerande retur- och avslutslogik.

Notknapparna använder phraseScreenRecordMidi med aktuellt instrument och velocity 100. Funktionen skriver ett steg och inkluderar instrument och volym. Den väljer en ton enligt projektets befintliga regler. Samplerfliken väljer första Sample från aktuell instrumentplats i cirkulär ordning. Om ingen finns väljs första tomma plats och användaren måste trycka +Sample för att skapa instrumentet. Mic/USB väljer första aktiverade hårdvaruingången utan att öppna en ny ljudström.

# ChooChoo Touch 0.1

Utgångspunkt är ChooChooTracker 16654065. Sökvägar nedan utgår från roten.

## Android och ljud

- Java i `tracker/platforms/android/app/src/main/java` startar SDLActivity via ChooChooTrackerActivity. Namnrymden behålls för JNI och resursklassen R. Android skiljer apparna åt med applicationId. Varianten store kopierar resurser till privat lagring och erbjuder SAF genom Working folder. En egen mapp hindrar samtidig åtkomst till originalets projekt. Bakgrundstjänsten gäller uppspelning.
- `tracker/Makefile.android` samlar C++17-kod genom Makefile.common. SDL_main i libchipnomad.so använder libSDL2.so för grafik, händelser och ljud. `tracker/platforms/sdl2/corelib_audio.cpp` ansluter ljudåteranropet till `tracker/src/audio_manager.cpp`. Där hanteras även förhandslyssning. `chipnomad_lib/chipnomad_lib.cpp` renderar instrument, spår och mix. Effekter finns bl.a. i insert_fx.cpp och playback_fx_*.cpp.
- `chipnomad_lib/project.h` definierar Project, Pattern och PatternBar samt kedjor och fraser med 16 rader vardera. PhraseRow har not, instrument, volym och effekter. Behåll både mönster och Song → Chain → Phrase. Följ playback.cpp vid radbyte, playback_instruments.cpp för röster och project_io.cpp för kompatibilitet. Undo och kopiering finns i tracker/src/edit_history.cpp och copy_paste.cpp.
- `tracker/src/screens/screen_audio_input.cpp` listar ingångar. `audio_input_manager.cpp` begär stereo PCM16, 512 bildrutor per block. SDL/Android kan kräva större buffert. En ringbuffert separerar inspelning från WAV-skrivaren på egen tråd. Samplerns REC i Sample-instrumentet har redan spårkällorna T1–T8. Se docs/USER_MANUAL.md under Recording audio input. En separat stereoexport av hela mixen behöver provas för resampling.

## USB-prototyp

Originalets AAudio/OpenSL ES-val passerar inte SDLAudioManager.captureOpen. Touch väljer därför SDL-drivrutinen android för både AudioTrack och AudioRecord. Det kan ändra latens och buffertstorlek. Jämför på samma telefon med samma projekt. Oboe behövs inte för detta försök. Om latensen ökar, utvärdera separat AudioRecord-ingång med AAudio-utgång och trådsäker överföring till befintlig ring.

SDL använder numeriska enhets-ID:n. Java hämtar ingångar från GET_DEVICES_INPUTS, begär RECORD_AUDIO vid öppning och sätter önskad ingång. Efter varje positiv läsning jämförs getRoutedDevice med valt ID. Vid avvikelse lämnas blocket inte vidare till SDL. SDL får ett negativt resultat och app.cpp hanterar audioDeviceRemoved. Första verifierade vägen visas kort och loggas. Detta mäter aktuell rapporterad väg vid läsning, inte varje enskilt ljudsamples ursprung. Kontrollera urkoppling mitt i ett block fysiskt. Android får bara öppna en armerad ingång. Identiska produktnamn vid återanslutning kräver ytterligare test.

## Direktredigering och tal

SDL_FINGER-händelser i corelib_mainloop.cpp kan redan mappas via gfxGetTouchGridPosition i corelib_gfx.cpp. app.cpp vidarebefordrar touchTap och touchAdjust till screens/screens.cpp. screenTouchTap väljer värdeceller och aktiverar knappceller i EditHistoryScope. I 0.2 kan samma onEdit-anrop användas med större träffytor beräknade i dp. Separera radnummer, parameterhandtag och scrollbar yta vid nedtryckning. Lås gestens riktning efter rörelsetröskeln. Ge en alternativ knapp för varje gest. Ersätt touchNavigate som simulerar Shift med explicita navigeringskommandon. Behåll fullSensor och originalkontroller i 0.1.

I 0.3 bör varje fält få en typad formatterare och motsvarande parser. Ersätt exempelvis %02X i screen_phrase.cpp med decimalt presentationsvärde och bredare kolumn. Volym 0–127 kräver tre siffror. Visa 65535 som tomt eller ärvt, bevara originalvärdet vid oförändrad visning. Dela upp packade effektfält innan siffrorna visas. Använd aldrig avrundade procent som lagring. Testa format → tolkning för hela domänen, sentinelvärden, noll, gränser och sparade projekt. Ändra inte project_io eller importformat.

DEL i playback_fx_common.cpp väntar på en räknare innan readPhraseRow. Det ger fördröjning. För tidigare noter behöver schemaläggaren läsa nästa steg i förväg med aktuell groove och tempo, köa ett tidsstämplat event och förhindra dubbel triggning. Testa hopp, stopp, loopgränser, tempoändringar och första steget innan ett eventuellt versionsmärkt filformat införs.

## Ljud från filer och andra appar

openDocument använder ACTION_OPEN_DOCUMENT. Dagens sampleimport godtar .wav. För 0.4 används ContentResolver med MediaExtractor för att välja audio/* i MP4/WebM eller en skärminspelning. Avkoda med MediaCodec på arbetstråd. Hantera ändrat PCM-format, kanalantal, samplingsfrekvens och slutbuffert. Skriv till temporär WAV och importera först efter validering. Rensa vid avbrott, saknat ljudspår, skyddat innehåll, ont om utrymme eller saknad avkodare. Testa även icke sökbara URI:er med privat temporär kopia. Codecstöd beror på telefon och container.

För direkt internt ljud krävs Android 10+, AudioPlaybackCaptureConfiguration, RECORD_AUDIO, MediaProjection med användarsamtycke och rätt förgrundstjänst för OS-versionen. Respektera källappens inspelningspolicy och avbryt när tillståndet upphör. Dessa två vägar är utredningar inför senare versioner.
