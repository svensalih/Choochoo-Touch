<a id="step-51"></a>

## 0.3.0 Preview 51 · Step Editor och Evolve

- Tryck på en annan not för att redigera vidare. En giltig siffra stannar på föregående not. Tryck på en tom notcell för att lägga till ett slag i samma utkast. Done och Undo omfattar hela redigeringen.
- Timing i Beats på kompatibla samplingar och chops. Välj tidigare eller senare med reglaget eller ange ett värde från −1 till +1 Beat. Åtta snabbval. Tryck på Timing för att växla till ms och ticks.
- Reverb och Delay per not använder mixerns sändningar och befintliga FX-platser. Ljudmotorn kan nu kombinera dessa effekter med exakt timing, Drift och Evolve på i övrigt kompatibla rader.
- Apply to Phrase bekräftar inställningarna och lämnar dig kvar vid samma reglage i Evolve. Du kan fortsätta, välja Done eller avbryta senare justeringar med Cancel.
- [Testlista](docs/AMBR-Preview-51-Testlista.html) · [Guide](docs/AMBR_EVOLVE.md#step-51) · [Projektkompatibilitet](KNOWN_ISSUES.md#step-51)

<a id="pattern-50"></a>

## 0.3.0 Preview 50 · Human i Autofill

- **Phrase → Autofill → Pattern → Groove → Human** varierar timing och anslagsstyrka individuellt på nya slag i Pattern och Euclidean. Första öppningen provar 50 %. All new eller Soft only, eget Amount, Shuffle och Previous. Original och Human A/B för jämförelse under uppspelning.
- Groove visar den sammanlagda nya timingen och Accent visar de nya nivåerna. Skydd för ärvd volym, X, egna noter och krockar vid taktstrecket. Ett gemensamt ångersteg. Vanliga Humanize finns kvar.
- [Spelguide](docs/AMBR_AUTOFILL.md#pattern-50) · [Testlista](docs/AMBR-Preview-50-Testlista.html) · [Begränsningar](KNOWN_ISSUES.md#pattern-50)

## Förstudie inför Preview 50 · Human i Autofill

- [Jämförelse med Humanize](docs/AMBR_AUTOFILL_HUMAN.md), [fristående prov med egna ljud](tools/ambr_groove/human/try.html) och [reproducerbara mätningar](TESTING.md#human-50). Provet varierar tid och nivå på nya slag medan Accent och Swing ligger kvar. Identifierat risker vid ärvd volym och mycket täta slag över taktstrecket.
- Endast studiematerial och verktyg. Androidappen, versionsnumret och projektformatet är oförändrade.

## 0.3.0 Preview 49 · Swing i Autofill

- **Phrase → Autofill → Pattern → Groove** erbjuder Swing 1/8 och Swing 1/16 på en vald figur eller i Euclidean. Straight föreslår en delning. När en delning missar alla mål kan du välja den andra med ett tryck.
- Amount visar hörbara lägen i ticks och fördröjningen visas i ms vid projektets tempo. Ändra genom att dra eller skriva. Båda delningarna minns sin styrka medan förslaget är öppet.
- All new och Soft only styr vilka av de nya slagen som får swing. Straight A/B låter dig höra samma rytm utan tillägget. Apply sparar befintliga fält för swing, nivåer och noter i ett enda ångersteg. Skydd för spår- och projektswing, reserverade pauser och tidskrockar.
- [Spelguide](docs/AMBR_AUTOFILL.md#pattern-49) · [Telefonprov](docs/AMBR-Preview-49-Testlista.html) · [Begränsningar](KNOWN_ISSUES.md#pattern-49)

## 0.3.0 Preview 48 · Groove och Timing i Autofill

- **Phrase → Autofill → Pattern** visar Groove bredvid Accent när du har valt en figur. Straight behåller grundrytmen. Laid Back och Ahead ger upp till 20 ms senare eller tidigare anslag. Dra Amount eller tryck för att skriva ett procentvärde.
- Välj All new för alla nya slag eller Soft only för dem som Accent sänker. Straight A/B låter dig höra samma rytm med betoning. Original låter dig höra frasen före redigering. Flat A/B behåller tidsförskjutningen.
- Apply sparar vanliga noter, nivåer och tider tillsammans. Befintliga noter och X skyddas. Tail risk räknar även med förskjutning och känd övergång till nästa fras. Vid krockande slag eller saknade mål hörs förslaget utan ny timing tills du justerar det.
- [Guide](docs/AMBR_AUTOFILL.md#pattern-48) · [Telefonprov](docs/AMBR-Preview-48-Testlista.html) · [Begränsningar](KNOWN_ISSUES.md#pattern-48)

## Förstudie inför Preview 48 · Groove och Timing i Autofill

- [Förstudie](docs/AMBR_AUTOFILL_TIMING.md) och [lyssningsprov för egna ljud](tools/ambr_groove/timing/try.html) jämför Straight, Laid Back, Ahead, Swing, Human och Follow. Den föreslagna kopplingen till Accent kan låta pulsen ligga kvar medan svagare slag flyttas.
- [Motorprovet](TESTING.md#timing-48) mäter anslag, tempobyte, upprepning, ärvd swing och risken för avkortade samplingar. Förslag och mätningar hålls utanför appen. Senaste appversion är fortfarande Preview 47.

## 0.3.0 Preview 47 · Accent och dynamik i Autofill

- I **Phrase → Autofill → Pattern** visas Accent efter val av figur. Välj Flat, Beat, Offbeat, 3+3+2, Spread eller Random. Dra Amount eller skriv värdet. Shuffle ger en annan fördelning där det finns utrymme för den.
- Jämför samma rytm med jämna nivåer via Flat A/B eller hör frasen före redigering via Original. Apply sparar nivåer och placeringar i ett ångrasteg. Egna noter och X skyddas.
- När en följande not kan ärva en sänkning behåller det berörda slaget sin grundnivå. Kontrollen omfattar även fraser som återanvänds i Song. Projektformat och ljudmotor är oförändrade.
- [Guide](docs/AMBR_AUTOFILL.md#pattern-47) · [Telefonprov](docs/AMBR-Preview-47-Testlista.html) · [Begränsningar](KNOWN_ISSUES.md#pattern-47)

## Förstudie inför Preview 47 · Accent och dynamik i Autofill

- [Förstudien](docs/AMBR_AUTOFILL_ACCENT.md) jämför nio sätt att fördela betoningar, inklusive Flat. [Lyssningsprovet](tools/ambr_groove/accent/try.html) körs lokalt i webbläsaren med egna ljud.
- [Mätningarna](TESTING.md#accent-47) omfattar Pattern, volymkurvan och risken för att nästa fras ärver en sänkt nivå. Androidappen är kvar på Preview 46. Ljudmotorn och projektformatet är oförändrade.

## 0.3.0 Preview 46 · Shift, Grid och Euclidean

- **Phrase → Autofill → Pattern** har fått Shift för de fem fasta figurerna och ett nytt Euclidean-läge. Dra på Hits eller Shift, eller tryck för att välja ett tal. Grid erbjuder 1/4, 1/8 och 1/16.
- Växla mellan Original och Hear new. Apply skriver tilläggen som vanliga noter i ett ångrasteg. Egna slag, skyddade steg och pauser med X ligger kvar under jämförelsen.
- **Tail risk** visar vilket slag som kan kapa ett ljud, även mellan två nya slag. Vid känd upprepning tar Pattern med övergången till nästa takt. Projektformat och ljudmotor är oförändrade.
- [Guide](docs/AMBR_AUTOFILL.md#pattern-46) · [Testlista](docs/AMBR-Preview-46-Testlista.html) · [Begränsningar](KNOWN_ISSUES.md#pattern-46)

## Förstudie inför Preview 46 · Shift, Grid och Euclidean

- [Jämförelse med Preview 45](docs/AMBR_PATTERN_SHIFT.md) och [fristående rytmprov](tools/ambr_groove/shift/try.html) för egna ljud. Kontrollerar exakt stegplacering, skyddade pauser, delmarkering, växling mot Original och avstånd över taktgränsen. Dokumenterar en begränsning i Tail risk. Androidappen, ljudmotorn och projektformatet är oförändrade.

## 0.3.0 Preview 45 · Pattern i Autofill

- Markera steg i Phrase och välj **Autofill → Pattern**. Växla mellan Offbeat, Backbeat, Tresillo, Cinquillo, Double tresillo och Original under uppspelning.
- I en 16-stegsfras räknas mönstret alltid från steg 01. Egna slag ligger kvar. X skyddar en paus även när du byter mönster. Antalet nya slag syns före Apply och tilläggen ångras tillsammans.
- **Suggest rhythm** behåller Even, Push, Answer, Between och With. Projektformat och ljudmotor är oförändrade. [Guide](docs/AMBR_AUTOFILL.md) · [Testlista](docs/AMBR-Preview-45-Testlista.html)

## Förstudie inför Preview 45 · Rytmmönster

- [Musikteoretisk jämförelse](docs/AMBR_RHYTHM_PATTERNS.md) med nio fristående lyssningsprov för egna ljud. Kontrollerar vad Even redan kan, hur notvärde och rotation påverkar placering och hur skrivna slag och skyddade pauser begränsar en mall. Appen, projektformatet och Preview 44 är oförändrade.

## 0.3.0 Preview 44 · Between och With

- Välj **Use track** i Phrase → Autofill → Suggest rhythm för att använda ett annat spårs skrivna rytm. **Between** fyller luckor och **With** förstärker befintliga slag på referensspåret med valt ljud på målspåret.
- **Add** anger önskat antal. **Fits** visar hur många som ryms. Skydda en paus med X, jämför med Original och bekräfta med Apply. En Undo ångrar tillägget. Even, Push, Answer och manuell Autofill finns kvar.
- Olika fraslängder och Cycle räknas från vald Song-rad. Rader med motstridiga träffar hoppas över. Inga nya projektfält. [Guide](docs/AMBR_AUTOFILL.md)

## Förstudie inför Preview 44 · Between och With

- Fristående jämförelse med två egna ljud, redigerbara spår, skyddade pauser och valbart antal nya slag. [Förstudien](docs/AMBR_AUTOFILL_REFERENCE_STUDY.md) dokumenterar resultat och begränsningar. Preview 43 och projektformatet är oförändrade.

## 0.3.0 Preview 43 · Autofill i Phrase

- Nytt val **Suggest rhythm** i Autofill. **Even** sprider slag, **Push** föreslår upptakter och **Answer** svarar på ett rytmiskt motiv i markeringen.
- Lyssna med övriga spår, jämför med **Original**, dra på **Add** och tryck direkt i rutnätet för att hålla en plats tyst. Du kan välja mellan tillgängliga ljud och se var en lång sampling riskerar att kapas.
- **Apply** lägger till vanliga noter i en gemensam ångra-åtgärd. Befintliga noter ligger kvar. Inga nya projektfält eller permanenta reglage. [Guide](docs/AMBR_AUTOFILL.md)

## Förstudie efter Preview 42 · Groove

- [Groove i Phrase](docs/AMBR_GROOVE_STUDY.md) med sju förebilder, forskningsunderlag, beräkningar och ett fristående blindprov för två av användarens egna ljud. Försöket jämför placering med bibehållna slag, tempo och nivå.
- Koden i `tools/ambr_groove` används enbart i studien. Androidappen, ljudmotorn, projekten och paketversionen är oförändrade.

## 0.3.0 Preview 42 · Connect i Fill → Scale

- Valet **Connect** kan leda en extraton uppåt eller nedåt mot nästa skrivna ton på samma instrument. En enda mellanliggande skalton ger **Pass to** och ett större avstånd ger **Toward**. Near är fortfarande standard.
- Steps visar källrad och målrad, förklarar när Near används och behåller nivåinformationen från Ghost och Accent. Tonvalet delas med uppspelning, frysta kopior och Print.
- CCT 45 används för projekt med aktiv Connect. Tidigare lägen behåller sina format. Separat Android-testpaket med versionskod 127.
- [Guide](docs/AMBR_EVOLVE.md#connect-live-42) · [Testlista](docs/AMBR-Preview-42-Testlista.html) · [APK](BUILD.md#connect-live-42)

## Inför 0.3.0 Preview 42 · Connect, förstudie

- [Jämförelse med Near](docs/AMBR_CONNECT_42.md) och fristående prov för grannrörelse, genomgångstoner och större melodiska hopp. Webbdemot kan spela tre anslag från en egen ljudfil.
- Inga ändringar i appen, ljudmotorn, paketet eller projektformatet.

## 0.3.0 Preview 41 · Accent i Evolve

- **Velocity → Accent** med Beat, Offbeat och 3+3+2. De betonade stegen behåller sin nivå. Övriga kan dämpas med upp till 12 dB. Duration och Recovery styr när kontrasten växer och avtar. No contrast förklarar när alla slag hör till samma grupp.
- Fill räknar på extraslagets plats och tar hänsyn till Euclid, Ghost och de toner som är möjliga i Scale. Steps visar dämpningen och extraslagets sammanlagda nivå.
- Samma beräkning används vid uppspelning, Follow Velocity, Interaction, Freeze, Save as Phrase och Print. Äldre Velocity-lägen finns kvar. Aktiv Accent sparas i CCT 44. En låt utan Accent använder tidigare formatval.
- [Så använder du Accent](docs/AMBR_EVOLVE.md#accent-live-41) · [Testlista](docs/AMBR-Preview-41-Testlista.html) · [APK](BUILD.md#accent-live-41)

## Inför 0.3.0 Preview 41 · Accent, förstudie

- [Studie av tre accentmönster](docs/AMBR_ACCENT_41.md) med jämförelse av skrivna slag och extraslag från Fill. Fristående mobilanpassat lyssningsprov med valfri egen ljudfil samt sexsidig läskopia.
- Reproducerbara beräkningar i `tools/ambr_accent`. Appen, versionen, projektformatet och befintliga projekt är oförändrade.

## 0.3.0 Preview 40 · Euclidean Rhythm i Evolve

- **Fill → Rhythm → Euclid** fördelar extraslag över frasen eller Cycle. Auto söker bästa rotation utifrån dina egna slag. Dra Rotation för en egen förskjutning. Current är grundinställningen.
- Steps visar ordning, vald rotation och eventuell anpassning. Samma plan styr uppbyggnad, återhämtning, fryst läge och redigerbara kopior.
- CCT 43 används för sparade Euclid-inställningar. Äldre projekt behåller sitt beteende. [Guide](docs/AMBR_EVOLVE.md#euclid-40) · [Testlista](docs/AMBR-Preview-40-Testlista.html) · [Bygge](BUILD.md#euclid-40).

## 0.3.0 Preview 39 · Steps i Evolve

- Tryck på **Steps >** i Fill för att se egna steg, tillagda slag och vilken rad som levererar ljudet vid Target eller Frozen. Tryck på en rad för att läsa om källa, turordning och nivå. Scale visar ton eller relativt intervall.
- En rullbar lista upp till 128 steg följer fyrgrupperna i Phrase. Tillbaka återgår till samma Fill-detalj. Skrivna steg, ljudbehandling, Undo och projektformat är oförändrade.
- [Testlista för telefon](docs/AMBR-Preview-39-Testlista.html) och [bygginstruktion](BUILD.md#fill-steps-39).

## Förstudie efter 38a · Gemensam design och arkitektur för Evolve

- [Förslag för Steps i Fill](docs/AMBR_EVOLVE_DESIGN.md) med interaktiv lässkiss, jämförelse av fyra gränssnitt och stegvis teknisk plan. Fristående tester av rang, ljudkälla, intervall och fryst tid mot redigerarens och motorns kod.
- Ingen uppdatering av app, ljudmotor, projektformat eller version.

## Förstudie efter 38a · Musikteori i Evolve

- [Rytm, tonval, samspel och minne](docs/AMBR_MUSIC_THEORY.md) med källor och lyssningsprotokoll. Ett fristående försök jämför befintlig Fill med ett euklidiskt mål under uppbyggnad och återgång.
- [Mätningarna](tools/ambr_theory/results.txt) omfattar även verkliga kandidater i Scale för Near och Wide. Inga ändringar av app, ljudmotor, projektformat eller version.

## 0.3.0 Preview 38a · Säkrare timing i Phrase

- Långa tider efter Print kan redigeras upp till ljudmotorns gräns. Vid 80 BPM är det ±750 ms. Små rörelser tillbaka från ett äldre värde utanför gränsen behåller sin storlek.
- En kort sidoförflyttning i början av en scroll räcker inte längre för att ändra en not. Radmarkering och etablerade sidodrag behåller sina funktioner.
- Timing visar hela förskjutningen i ms och ticks. Mixed jämför exakta tider. Step Editor anpassar inmatningen efter spårets groove och visar om spårhastigheten hindrar timing.
- Oförändrad stängning utan skickat utkast begär ingen full projektuppdatering. Cancel återställer även efter ett utkast som dragits tillbaka. Oförändrat projektformat och oförändrad ljudmotor.
- [Spelguide](docs/AMBR_EVOLVE.md#step-38) · [Testlista](docs/AMBR-Preview-38a-Testlista.html) · [Kontroller](TESTING.md#step-38a)

## Analys inför 0.3.0 Preview 38a

- Separat [stabiliseringsanalys](docs/AMBR_STABILITY_PREVIEW38.md) av Preview 38 och nya Linuxprov för Print, timing, gester, täta anslag, Cancel och ljudbelastning med åtta spår.
- Dokumenterade gränsfall och föreslagen ordning för rättningar. App, ljudmotor, projektformat, versionskod och publicerad APK är oförändrade.

## 0.3.0 Preview 38 · Step Editor

- Phrase visar riktning och storlek på notförskjutningar med en punkt under noten. Dra i sidled för att ändra timing. Ett lodrätt drag behåller scrollningen.
- Tryck på ett radnummer eller markera flera steg och välj Edit. Ändra timing, anslagsstyrka, tonhöjd och startpunkt. Provlyssna medan uppspelningen går, välj Done för en gemensam Undo eller Cancel för att återställa.
- Tools ger åtkomst till tidigare radverktyg. Print och manuella ändringar använder befintligt filformat. [Spelguide](docs/AMBR_EVOLVE.md#step-38) · [Begränsningar](KNOWN_ISSUES.md) · [Testprotokoll](TESTING.md#step-38)

## 0.3.0 Preview 37 · Print to Phrase

- Evolve kan fånga 1, 2, 4 eller 8 takters förändringar i en ny fras på 16–128 steg. Välj längd direkt, följ räknaren och bekräfta med Use new Phrase.
- Kopian använder samma instrument och har Evolve av. Originalet behålls och kopplingen kan ångras med ett Undo. Freeze → Save as Phrase finns kvar.
- [Spelguide](docs/AMBR_EVOLVE.md#print-37) · [Avgränsningar](KNOWN_ISSUES.md) · [Testprotokoll](TESTING.md#print-37)

## 0.3.0 Preview 36a · Evolve

- Freeze → Unfreeze → Cancel bevarar tidsavståndet mellan spår som spelar samma fras. Apply behåller provlyssningens läge även när reglagen åter står på sina ursprungsvärden.
- Ett slag som behövs för nästa not räknas som hörbart i Activity. Protect, Phrase och Save as Phrase tar hänsyn till ärvd volym och instrument. En kort förklaring visas på befintlig hjälprad.
- Pitch-markeringen ~ uppdateras vid spårbyte och ändrad uppspelningskvantisering.
- Oförändrade projektformat och reglage. Eget Android-testpaket med versionskod 120.

## Analys efter Preview 36 · Evolve

- [Rapport](docs/AMBR_STABILITY_PREVIEW36.md), [fristående Linuxprov](tools/ambr_stability/review36.cpp) och [mätvärden](tools/ambr_stability/preview36_analysis.txt) för förhandslyssning, Freeze, kopiering, markeringar och CCT 38–42.
- Reproducerade tre avvikelser som föreslås för 36a. App, uppspelning, projektformat, versionsnummer och publicerad APK är oförändrade.

## 0.3.0 Preview 36 · Scale

- **Phrase → Menu → Evolve → Activity → Fill → Scale** ger melodiska extraslag från en enda användbar sampling. Repeat är fortfarande förval. Remove finns längst till höger.
- Project Key eller This Phrase fungerar utan aktiv Pitch. Near och Wide väljer mellan skaltoner inom ±2, ±5, ±7 eller ±12 halvtoner. Relative spelar intervall med bibehållen chop.
- Mutation växlar mellan tonvalen. Ghost Notes, Freeze, Save as Phrase och export använder samma val. Projekt med aktiv Scale sparas som CCT 42. Övriga behåller tidigare format.
- Eget Androidpaket touch030p36, versionskod 119. [Spelguide](docs/AMBR_EVOLVE.md#scale-36) · [Verifiering](TESTING.md#preview-36).

## Förstudie inför Preview 36 · Scale

- [Teknisk förstudie](docs/AMBR_EVOLVE_SCALE.md) om melodiska extraslag, gemensam tonart, grundtoner, chops och Mutation. Val av tonart utan aktiv Pitch och tonhöjd på extraslag i realtid behöver särskild hantering.
- [Jämförelsemodell](tools/ambr_scale_study/model.html) med valfri egen WAV-fil samt [mätningar](TESTING.md#preview-36-study). Androidappen, versionsnumret och CCT 41 är oförändrade.

## 0.3.0 Preview 35 · Mutation

- **Evolve → Activity → Fill → Existing → Mutation** byter ljud på extraslag i turordning. Inget byte är aktivt från start. Amount, Every och Return nås direkt i detaljvyn.
- Ljudval beräknas från frasens aktiva tid på spåret, även när Chain börjar om. Uppspelning, Freeze, Save as Phrase och export använder samma val. Skrivna steg och ursprungliga samplingar finns kvar.
- CCT 41 används för projekt med Mutation. CCT 40 och 39 behålls för vanlig Existing respektive Repeat. Separat Androidpaket touch030p35, versionskod 118.
- [Spelguide](docs/AMBR_EVOLVE.md#mutation-35) och [prov](TESTING.md#preview-35).

## Förstudie inför Preview 35 · Mutation

- [Teknisk analys](docs/AMBR_EVOLVE_MUTATION.md) och [resultat](TESTING.md#preview-35-study) för gradvisa ljudbyten i Fill. Jämförde nytt frö, oberoende val och cirkulära byten.
- Verifierade frasens klocka över en omstart av Chain. Granskade ärvda inställningar, Memory och skillnaden mellan en fryst modell och en kopia med dagens Existing.
- [Fristående jämförelse för mobilen](tools/ambr_mutation_study/model.html) kan användas tyst eller med egna WAV-filer. Ingen ändring av Androidappen, ljudmotorn eller projektformatet.

## 0.3.0 Preview 34 · Existing

- I **Evolve → Activity → Fill** väljer du Repeat eller Existing på samma rad. Existing lånar andra ljud ur markeringen och behåller valen vid upprepning. Med enbart ett möjligt ljud visas Repeat only.
- Samma plan för förhandslyssning, uppspelning, export och Save as Phrase. Vid risk för ärvda inställningar begränsas ljudvalet.
- Projekt med Existing sparas som CCT 40. Repeat använder fortsatt CCT 39. Separat Androidpaket touch030p34, versionskod 117.
- [Spelguide](docs/AMBR_EVOLVE.md#existing-34) och [prov](TESTING.md#preview-34).

## Förstudie inför Preview 34 · Existing

- [Teknisk analys](docs/AMBR_EVOLVE_EXISTING.md), [mobilmodell](tools/ambr_existing_study/model.html) och [provresultat](TESTING.md#preview-34-study) för fyra sätt att välja källor till extraslag.
- Reproducerade hur en efterföljande not kan ärva fel instrument eller volym. Prövade en spärr för riskabla byten och sparade statiska kopior i den befintliga motorn.
- App, APK och filformat är kvar på Preview 33. Ingen testlåt eller ljudfil ingår.

## AMBR 0.3.0 Preview 33 · Fill, Repeat och Ghost Notes

- Under **Phrase → Menu → Evolve → Activity** kan Fill lägga till ett exakt antal extraslag. Repeat utgår från föregående skrivna samplenot i markeringen. Ett enda giltigt slag med ledigt utrymme räcker.
- Ghost Notes ger varje extraslag en fast andel av källans styrka. Förvalet är 15–45 %. Av ger full grundstyrka. Duration bygger upp rytmen och Recovery tar bort extraslagen igen.
- Liveändringar, Bypass, Cancel, Apply, Freeze, Save as Phrase och ljudexport använder samma placering. Thin, Build och Protect finns kvar.
- Projekt med levande Fill använder CCT 39. Separat Androidpaket med versionskod 116. [Guide](docs/AMBR_EVOLVE.md#fill-33) · [Prov](TESTING.md#preview-33)

## Förstudie inför Preview 33 · Fill, Repeat och Ghost Notes

- [Studie av tillfälliga extraslag](docs/AMBR_EVOLVE_FILL.md) med [mobilmodell](tools/ambr_fill_study/model.html), jämförelse av två placeringsmetoder och mätning av hur svaga slag påverkar nästa ärvda not.
- [Testresultat](TESTING.md#preview-33-study) för fristående C++-modell och statiska kopior i befintlig ljudmotor. App, APK och filformat är kvar på Preview 32.

## AMBR 0.3.0 Preview 32 · Evolve Activity

- **Phrase → Menu → Evolve → Activity** har Weakest, Follow Velocity, Random, Rotate, Wander och Wave. Välj Thin eller Build och se antalet aktiva slag från start till mål.
- **Protect** låser enskilda källrader för Activity. Tryck på radnumret, rulla genom upp till 128 steg och följ vilorna i realtid. Cycle, upprepad förlängning, Freeze och Save as Phrase använder samma källrader.
- Stop avbryter även en tidsstyrd start som ännu väntar i kön. En ny start som begärs efter Stop fungerar fortfarande.
- CCT 38 används för nya lägen, Build eller skydd. Befintliga urval behålls. Separat Androidpaket med versionskod 115. [Användning](docs/AMBR_EVOLVE.md#activity-32).

## Förstudie inför Preview 32 · Evolve Activity

- [Teknisk analys](docs/AMBR_EVOLVE_ACTIVITY.md) och [fristående jämförelse](tools/ambr_activity_study/model.html) med eget ljud. Prova sex sätt att välja vilka slag som får vila, vänd förloppet med Build och skydda enskilda slag.
- Mätt hur ofta urvalet byts och vad som händer när Build börjar om. [Testprotokoll](TESTING.md#preview-32-study). App, APK och filformat är kvar på 31g.

## AMBR 0.3.0 Preview 31g · Beat 1 på vågformen

- **Sample eller Instr → BPM / Key → Beat 1** visar en dragbar etta på det trimmade ljudet. Tryck för att sätta den, dra för korta prov och släpp för att höra slaget. En vit linje följer ljudet. Nyp för att zooma och dra vid sidan om ettan för att panorera.
- Tryck på tidsvärdet för exakt inmatning i millisekunder. To start går till trimstart. Set tar valt läge till Sample info. Apply bekräftar det för instrumentet. Cancel avbryter respektive nivå.
- Separat Androidpaket med versionskod 114. Samma projektformat, trim, chops och låttempo. [Guide](docs/AMBR_EVOLVE.md#beat-marker).

## AMBR 0.3.0 Preview 31f · Harmonic Chop

- **Sample → Chop → Harmony** söker klangbyten i det trimmade ljudet. Växla mellan Strict och More cuts. När källans BPM är känt kan Follow beat flytta snitt högst 50 ms till närmaste slag. Grundläget är av.
- Lyssna, loopa, zooma och dra inre markörer i vågformen. Justeringarna finns kvar vid växling mellan förslagen under samma redigering. Cancel behåller tidigare chops. Apply ersätter dem som en enda ångringsbar ändring.
- Analys på egen tråd med kopierade ljuddata och gräns på 60 s eller 16 MiB. Stöd för upp till 128 vanliga chops. Samma projektformat, ljudmotor, tonart och Evolve. Separat Android-testpaket med versionskod 113. [Guide](docs/AMBR_EVOLVE.md#harmony).

## Förstudie inför Preview 31f · Harmonic Chop

- [Teknisk analys och fristående lyssningsprov](docs/AMBR_HARMONIC_CHOP.md) för egna WAV-filer. Jämför en försiktig analys, friare snitt och ett manuellt slagrutnät.
- Isolerade tester av snitt, namngivning, tidsåtgång och risken med att välja delar enbart efter ackordnamn. Inga ändringar i app, ljudmotor, projektformat eller APK.

## AMBR 0.3.0 Preview 31e · Beat Chop och Smart Beat

- **Sample → Chop** erbjuder sex indelningar från 2 Bars till 1/4 Beat. Förslaget siktar på åtta delar efter en eventuell upptakt. Saknas tempo öppnas Sample info.
- **Smart Beat** flyttar inre snitt till tydliga anslag i närheten. Första slaget och trimgränserna ligger fast vid den automatiska beräkningen. Tryck för att lyssna och dra en linje för att finjustera.
- **Apply** sparar alla snitt som en ångringsbar ändring. Cancel kastar förslaget. Samma PCM, projektformat, källtempo och låttempo. Ett sparat snitt kan användas direkt i Phrase. Separat Android-testpaket med versionskod 112. [Guide](docs/AMBR_EVOLVE.md#beat-chop).

## AMBR 0.3.0 Preview 31d · Gemensamt källtempo och tonart

- Sample och Instr visar samma BPM och tonart. Tryck på värdena för att rätta förslaget, höra första slaget eller välja dur och moll. Apply sparar i instrumentet. Originalljud, Root Note, projektets tempo och tonart ligger kvar.
- Evolve Beat hämtar källtempo och första slag när en egen inställning saknas. Ett nytt värde kan hämtas till en sparad fras med Use … BPM. Pitch erbjuder källans tonart som lokalt val för ett instrument i markeringen.
- Valfria värden i projekt och enskilda instrument. Oförändrad ljudmotor. Separat Android-testpaket med versionskod 111. [Guide](docs/AMBR_EVOLVE.md#sample-info) · [Testprotokoll](TESTING.md#preview-31d).

## AMBR 0.3.0 Preview 31c · Stabilisering och BPM

- **Detect** provar även förändringar i frekvensinnehållet när den första analysen saknar tydlig puls. **Estimate** flaggar ett försiktigare förslag i Evolve och Instrument. Beat visar pågående analys och skäl till uteblivet förslag. Misslyckad omanalys bevarar tidigare källtempo.
- **Song beats** släpper gamla markeringar när låttempot ändras. Grid, millisekunder och frysta gränser ligger kvar. Lokal redigering begränsar omräkningen till spår som använder den redigerade frasen. Projektets tonart uppdaterar alla spår.
- Testets Batch-initialisering anger typen explicit för Ubuntus GCC. Android 8+, ARM64, separat testpaket med versionskod 110. Oförändrat projektformat CCT 37. [Guide](docs/AMBR_EVOLVE.md#beat-selection).

## Förstudie inför Preview 31c · Stabilisering

- Reproducerade felet i Ubuntus testbygge och provade en separat testkopia med explicit typ.
- Nytt [motorprov](tools/ambr_stability/preview31_check.inc) för sparade Beat-utsnitt, tempobyten och snabb redigering på åtta spår. [Resultat och telefonprov](docs/AMBR_STABILITY_PREVIEW31C.md). Appen är kvar på 31b.

## AMBR 0.3.0 Preview 31b · Beat Selection

- **Beat** i Evolve → Sample Start → Whole Sample. Sex rytmiska indelningar från 1/4 Beat till 2 Bars och val mellan Grid, ms eller Song beats.
- Automatiskt tempoförslag, flyttbar etta, Hear beat 1, manuell decimalinmatning och Half, Double och Detect. Eget källtempo och egen etta per fras och instrument.
- De fem rörelserna, Freeze och Save as Phrase använder ljudets faktiska ramar. Aktiva Beat-projekt använder CCT 37. Äldre lägen fortsätter använda tidigare format.
- [Guide](docs/AMBR_EVOLVE.md#beat-selection) · [Verifiering](TESTING.md#preview-31b) · [APK](BUILD.md).

## Förstudie inför 0.3.0 Preview 31b · Beat Selection

- [Teknisk analys](docs/AMBR_BEAT_SELECTION.md) och fristående prov av puls, upptakt, filslut och sex rytmiska indelningar med de fem Evolve-rörelserna.
- [Interaktiv skiss](tools/ambr_beat_study/model.html) med egen WAV, flyttbar etta, separata tempon och Freeze. Manuell inmatning i skissen. Det automatiska förslaget utvärderas separat i C++.
- Versionsnummer, Androidapp, projektformat och produktionskod är kvar på Preview 31a. Ingen APK i studiepaketet.

## AMBR 0.3.0 Preview 31a · Transient och Natural Length

- Whole Sample får valet **Free / Transient**. Analysen markerar möjliga anslag i vågformen, även på odelade samplingar. Free är kvar som grundval.
- **Sensitivity** filtrerar markeringarna direkt. **Natural** spelar fram till nästa godkända anslag eller To. Fasta längder i ms och Beats kan fortfarande väljas.
- Random med Each hit undviker att ta samma start i följd på samma instrument och spår när det finns alternativ inom räckhåll. Tidigare frysta val och instrumentets chops behålls.
- CCT 36 sparar Transient-inställningar och analyserade anslag. Äldre lägen fortsätter använda tidigare format. [Användning](docs/AMBR_EVOLVE.md#transient-och-natural-length) · [Test](TESTING.md#preview-31a) · [Installation](BUILD.md).

## AMBR 0.3.0 Preview 31 · Evolve Sample Start

- **Whole Sample** väljer fria utsnitt från en hel trimmad inspelning. **All Chops** väljer bland färdiga chops. **Current** flyttar startpunkten inom det aktuella ljudet. Det tidigare ms-läget finns kvar.
- Fem rörelser och Amount. Random har Each hit och Each cycle i All Chops och Whole Sample. Välj Length i ms eller Beats i Whole Sample.
- Pekstyrd vågform med gränser, zoom, radvisning och senast spelat utsnitt. Freeze visar antalet spelade källrader. Save as Phrase sparar fasta utsnitt i en ny fras med samma instrument.
- CCT 35 för de nya inställningarna och utsnitten. Äldre projekt behåller tidigare format när ingen ny funktion krävs. [Guide](docs/AMBR_EVOLVE.md#prova-free-chop-och-chop-selection) · [Test](TESTING.md#preview-31-app) · [APK](BUILD.md).

## Kompletterande förstudie inför Preview 31 · Chop Selection och Free Chop

- [Beslutsunderlag och provmodell](docs/AMBR_CHOP_SELECTION_FREE_CHOP.md) för slumpval ur befintliga chops och fria utsnitt inom trim, med styrning per anslag eller Evolve-varv.
- [Isolerade prov](TESTING.md#preview-31-chop) av sannolikhetsfördelning, båda ljudgränserna, sparade utsnitt, rörelser och webbgränssnitt. Dokumenterad risk när samplerrösten konfigureras om under en ton.
- App och projektformat är oförändrade. Ingen ny APK.

## Förstudie inför Preview 31 · Evolve Sample Start

- [Teknisk analys](docs/AMBR_EVOLVE_SAMPLE_START_31.md) av fem rörelser, lokal start inom varje chop, markör, begränsningar och kompakt lagring av längre förflyttningar.
- Fristående pekmodell för egen WAV och [isolerade prov](TESTING.md#preview-31) av läspositioner, frysta förlopp och renderade impulser.
- Ingen ändring av Android-appen, projektformatet eller versionsnumret. Senaste app är Preview 30b.

## AMBR 0.3.0 Preview 30b

- **Instr → Root Note → Auto Detect** analyserar även BPM vid originalhastighet. Sample Key visar en direktlänk till Sample BPM. Puls utan tonartsförslag öppnar tempot direkt.
- **Half**, **Auto** och **Double** utgår från samma mätning. **Exact loop** beräknar tempo från 1, 2, 4, 8 eller 16 hela takter i 4/4 och exakt trimlängd.
- Bekräfta med **Set Project BPM → Apply**. Stöd för tiondels BPM i pekgränssnittet och befintligt filformat. Ingen automatisk tidssträckning. Tap tempo, sifferinmatning och vertikal dragning arbetar fortsatt i hela BPM.
- [Separat ARM64-testpaket](BUILD.md) och [tio prov på telefon](TESTING.md).

## AMBR 0.3.0 Preview 30a

- **Instr → Root Note → Auto Detect** söker både en enskild ton och tonart i det trimmade ljudet. Sample Key visar upp till tre möjliga tolkningar. Tryck på ett förslag för att se skalans toner.
- **Copy for Phrase → Copy** gör tonarten tillgänglig i Evolve Pitch. **Set Project Key → Apply** visar först hur många fraser som följer projektet. Inget förslag ändrar samplingen eller dess Root Note.
- Lokal analys med befintligt FFT-bibliotek. Begränsat ljudutdrag, separata stereokanaler och kontroll mot aktuellt ljud före användning. Inga nya behörigheter, filfält eller ändringar i ljudmotorn.
- [Separat ARM64-testpaket](BUILD.md) och [telefonprov](TESTING.md).

## Förstudie för Preview 30a • Musical Key Detection

- [Teknisk analys](docs/AMBR_MUSICAL_KEY.md), fristående WAV-prov och reproducerbara kontroller av tonarter, Root Note och Evolve Pitch. Ingen ändring av Androidappen, ljudmotorn, filformatet eller APK:n.

## AMBR 0.3.0 Preview 30

- Evolve → Pitch har fått Rotate, Random, Wander, Wave och Together. Ny Pitch börjar med Rotate och ±5 halvtoner. Tidigare fraser öppnas med Classic.
- Välj Project Key, This Phrase eller Inherit. Sju fasta lägen inklusive Free och Chromatic samt Custom med direktval av toner. Tonart och fras kan provlyssnas, bekräftas eller ångras tillsammans.
- Tonvalet tar hänsyn till Root Note, instrumentets stämning, Pitch FX och transponeringen i Chain. Chops behåller sitt nummer. Utan angiven grundton används relativa intervall.
- Nya rörelser och projekttonart lagras i CCT 34. Separat Androidpaket och [telefonprov](TESTING.md).

## AMBR 0.3.0 Preview 29

- Instr visar Root Note för samplingar. Ange grundton och oktav direkt eller välj Auto Detect. Förslag, avvikelse i cent och indikation på osäkerhet visas i samma vy.
- Preview använder den trimmade originalsignalen. Apply sparar instrumentets grundton, Cancel lämnar den orörd. Varken C-4, Pitch, Fine Tune, chops eller Evolve ändras.
- Projekt och instrument kan innehålla en valfri grundton. Ny WAV eller en ny inspelning i samma plats rensar den. Separat Androidpaket för telefonprov.

## AMBR 0.3.0 Preview 28

- Evolve → Timing har Rotate, Random, Wander, Wave och Together. Välj Ahead, Behind eller Both. Tryck på Timing för att visa eller dölja detaljerna. Andra aktiva parametrar fortsätter spela när detaljerna öppnas.
- Dra mellan 0 och 250 ms med extra plats för 0–30 ms, eller välj ett av sex värden mellan 1/32 och 1 beat. Den nya funktionen stöder enskilda Slice-kommandon upp till chop 128.
- Förskjutna anslag kan passera steg, fras och Chain. En separat kö håller reda på varje förekomst. Noter i rutnätet och befintlig Microtiming ligger kvar.
- Motorn återanvänder beräknade tidpunkter inom varje tick för att minska CPU-belastningen med Drift Link.
- Äldre projekt öppnar sparad Timing i Classic. För nya rörelser och deras fasta förskjutningar i Save as Phrase används CCT 33. Nytt separat testpaket på Android.

## AMBR 0.3.0 Preview 27

- Lägg till Velocity för att starta med Rotate 50 %. Tryck på parameterns namn för att byta till Wander, Random eller Classic. En ny fras börjar fortfarande utan Evolve.
- De nya lägena ger större dynamik genom att dämpa vissa slag. De fungerar med alla 128 chops, inklusive de som behöver ett eget Slice-kommando. Timing och Activity behåller den gamla radordningen.
- Follow Velocity, Freeze och Save as Phrase använder det valda rörelsemönstret. Ett äldre projekt med Velocity öppnas i Classic. Spara med Save As innan du väljer nya lägen som använder CCT 32.
- Nytt separat Androidpaket och reproducerbar ljudmätning på Linux.

## AMBR 0.3.0 Preview 26

- Evolve öppnar en ny fras utan förvald Velocity. Välj första effekten via + Parameter. Sparade fraser behåller sina val. Duration och Recovery hör till tidsstyrda parametrar.
- Reglagen följer Androids gestmarginal. Båda ändlägena går att nå från det visade värdet. Raden ligger kvar när fingret vänder vid noll.
- Den neutrala vyn räknar markerade anslag. Ett bråk vid en parameter visar hur många den kan påverka. Tryck på namnet för vägledning vid exempelvis Cycle eller Slice FX.
- Eget Androidtestpaket. Samma ljudmotor, Velocity-kurva och projektformat som 25a.

## Planering under telefonproven av Preview 25a

- Planerade direkt spårkoppling i Memory med Source, Target, Amount, Build och Healing samt flera samtidiga mål med egen styrka och riktning.
- Planerade sex urvalslägen, Thin, Build och Protect för Evolve Activity. Planen omfattar även Fill, Ghost Notes och Mutation med källorna Repeat, Existing och Scale.
- Planerade fem rörelsemönster för Sample Start med valbart intervall i ms eller procent, direktredigering på vågformen och individuell förflyttning inom varje chop.
- Lade till fem rörelsemönster för Pitch, skalor med Custom, gemensam projekttonart med undantag per Phrase samt manuell Root Note och Auto Detect i Instrument i utvecklingsplanen.
- Planerade fem rörelsemönster, tre riktningar och val mellan ms och Beats i Evolve Timing. Preview 25a är oförändrad.
- Lade till en plan för mer lättåtkomliga ändlägen på reglagen och ett telefonprov med Androids gestnavigering.
- Uppdaterade [utvecklingsplanen](ROADMAP.md) med lyssningsprov för tydligare Velocity, de valbara lägena Wander och Random och neutral start i Evolve. Inga ändringar i appen.

## Förstudie av History efter Preview 25a

- [Jämförde Freeze med att spara varje spelat anslag](docs/AMBR_HISTORY.md). I Linuxprovet behöll försöksfraserna skilda nivåer och steg efter sparning och öppning i CCT 31.
- Lade till en [ljudlös, interaktiv modell](tools/ambr_history/model.html) och reproducerbara motorprov. Appkod, projektformat, versionsnummer och APK är oförändrade.

# AMBR 0.3.0 Preview 25a

- **Unfreeze** låter varje fryst rad fortsätta från sin sparade nivå vid nästa anslag på varje spår, även direkt efter att projektet öppnats. Ett uteblivet slag förbrukar ingen nivå.
- **Save as Phrase** behåller nu hur Memory-frasen styr Velocity och Activity på andra spår. Nya kopior med separat styrnivå sparas i CCT 31. Befintliga filer kan fortfarande öppnas.
- **Memory** visar senast spelad nivå medan du drar. Procenttalet vid reglaget uppdateras direkt och raden med % left byter nivå vid nästa anslag.
- [Testprotokoll](TESTING.md) och [formatbeskrivning](ARCHITECTURE.md). Inga nya reglage eller ändringar av standardbufferten.

# AMBR 0.3.0 Preview 25

## Stabiliseringsanalys av Preview 25

- Lade till tre Linuxprov och [resultat med förslag på åtgärder](docs/AMBR_STABILITY_PREVIEW25.md). Återskapade avvikelser vid Unfreeze, Save as Phrase med Interaction och visning av Memory under redigering.
- Appkod, filformat, versionsnummer och installerbar APK är oförändrade.

- **Phrase → Evolve → + Parameter → Memory**. Markerade sampleanslag tappar gradvis i styrka när de upprepas. Varje rad har eget minne på varje spår. **Healing** styr hur snabbt en rad får tillbaka sin styrka när den vilar.
- Detaljvyn visar den senast spelade raden och hur stor andel av styrkan som återstår efter Memory. Första valet av Memory på en ny markering ersätter förvalet Velocity. Sparade reglage behålls.
- Freeze fångar senast hörda nivå per rad på det valda spåret. Apply sparar frysningen med frasen. Save as Phrase överför den till en separat kopia. Tillfällig spelhistorik följer aldrig med som rörligt minne i projektfilen.
- CCT 30 används vid aktiv Memory. När Memory tas bort väljs format utifrån återstående funktioner. Projekt från tidigare versioner börjar med Memory av. [Användning](docs/AMBR_EVOLVE.md) och [telefonprov](TESTING.md).

# Teknisk förstudie av Memory och Healing

- [Rapport](docs/AMBR_MEMORY_HEALING.md) och [ljudlös modell](tools/ambr_memory_healing/model.html) för anslagsminne per rad. Tre sätt att mäta vila jämförs med samma händelser.
- Fristående test av verkliga Cycle-gränser, Interaction-vilor och separata radvärden. Ingen ändring av Preview 24, ljudmotorn eller projektformatet.

# AMBR 0.3.0 Preview 24

- **Mixer → Track FX → Interaction** har två lägen per mottagare. Velocity behåller den tidigare dämpningen. Activity låter svagare slag vila först när källan spelar tätt. Länken använder ingen effektplats.
- Dra på **Thinning** och **Recovery** under Play. **Last hit** visar Played eller Rest. Med ett enda användbart anslag visas Need 2 hits. Jämför med Bypass, lämna med Cancel eller bekräfta med Apply. Undo och Redo omfattar hela ändringen.
- Ett vilande anslag låter tidigare ljud klinga vidare och lämnar noterna i Phrase orörda. Samtidiga slag räknas med källan först oavsett spårnummer. Evolve-vilor, Cycle, chop 128, separata WAV-filer och inspelning av spår ingår i motorproven.
- **Använd Save As för en kopia.** Interaction Activity kräver CCT 29 och Preview 24. Enbart Velocity använder fortfarande CCT 28. Separat Androidpaket med versionskod 97.

# Teknisk förstudie av Interaction Activity

- [Underlag](docs/AMBR_INTERACTION_ACTIVITY.md), [tyst jämförelse](tools/ambr_interaction_activity/model.html) och fristående kontrollprogram för tre sätt att låta anslag vila. Provade särskilt Drift, chop 128 och överlappande vilor från Evolve.
- Appversion, ljudmotor, pekvyer och projektformat är oförändrade i Preview 23.

# AMBR 0.3.0 Preview 23

- **Mixer → Track FX → Interaction** låter en källa dämpa nästa anslag på det valda spåret. Täta, starka anslag ger större verkan. Ett uppehåll låter nästa anslag få tillbaka sin styrka.
- Välj källa och justera **Max reduction** och **Recovery** under uppspelning. **Last hit** visar procenten som blev kvar. Jämför med Bypass, lämna med Cancel eller bekräfta med Apply. Source Off och Apply tar bort kopplingen.
- Inställningarna tillhör spåret och ingår i Undo och Redo. Båda effektplatserna, Drift Link och volymvärdena i Phrase kan användas som tidigare.
- CCT 28 används för projekt med Interaction. Gör en kopia med Save As om du vill kunna återgå till Preview 22.

# Teknisk förstudie av Interaction

- [Beslutsunderlag](docs/AMBR_INTERACTION.md), [tyst jämförelse](tools/ambr_interaction/model.html) och fristående kontrollprogram för samspel mellan spår. Provade anslagsminne, återhämtning och ordning vid fördröjda starter.
- Preview 22, Android-appen och projektformatet är oförändrade.

# AMBR 0.3.0 Preview 22

- Evolve visar endast aktiva parametrar. **+ Parameter** öppnar en lista över möjliga tillägg för de valda anslagen. **Close list** stänger listan utan att ändra ljudet.
- Dra på ett värde för att justera från den nuvarande nivån. Dra tillbaka från noll utan att släppa för att fortsätta på samma rad. Vid noll försvinner parametern när du släpper.
- Tryck på ett namn för hjälp och **Remove**. Pitch visar riktning och enhet. Activity och Velocity visar samspel när båda används.
- **Save as Phrase (copy)** får en egen rad när ett användbart läge har frysts och Bypass är av. Oförändrad ljudmotor och samma CCT-format som Preview 21.

# AMBR 0.3.0 Preview 21

- Evolve får Pitch för valda anslag, med Both, Up och Down. Cents ger finjustering och Semi ger hela halvtoner. Förändringen följer Duration och Recovery.
- Tonhöjden tillämpas efter valet av ljudregion. Ett Slice-kommando kan fortsätta välja chop 128. Pitch FX ger grundvärdet när det används.
- Freeze → Save as Phrase sparar en fast förskjutning per anslag. Reset pitch återställer den på en enskild rad utan att ändra Sample Start.
- CCT 27 används för fraser som innehåller rörlig eller sparad fast Pitch. Äldre projekt behåller sitt format när övrigt innehåll medger det.

# AMBR 0.3.0 Preview 20

- Sample Start sparas med frasens Evolve-inställningar, markering och eventuellt fryst läge. Apply gäller alla referenser till frasen. Cancel återställer projektets värden.
- Freeze → Save as Phrase ger en redigerbar kopia på vald Chain-rad med fasta startlägen. Tryck på ett radnummer i kopian och välj Reset start för att återställa just den noten.
- Ett nytt projektformat, CCT 26, används när en fras eller not innehåller Sample Start. Övriga projekt fortsätter använda det lägsta format som kan lagra innehållet.

# AMBR 0.3.0 Preview 19a

- Drift och Drift Link följer nu även chops 109–128 och byte tillbaka till lägre nummer. Ett ensamt giltigt Slice-kommando på ett eget sampleanslag får följa spårets puls. Övriga effekter och aktiva Tables har kvar sina begränsningar.
- Age Hits kan vila längre än 16 777 214 tick utan att återfå gammalt slitage. Recovery Off, Freeze och fördröjda anslag har kvar sina separata beteenden.
- Minskade arbetet per ljudram i Age. Samma inställningar, projektformat och tillfälliga Sample Start som i Preview 19. Ett äldre projekt med Drift och giltig Slice kan nu få den förskjutning som tidigare uteblev.

# Granskning efter Preview 19

- Ett [fristående mätverktyg](tools/ambr_stability/run.sh) och en [rapport](docs/AMBR_EVOLUTION_STABILITY.md) beskriver samspel mellan Cycle, Drift, Age och Evolve, CPU-tid, minne, buffertar och sparning med åtta spår.
- Dokumenterade hur ett kvarvarande Slice-kommando kan stoppa riktad Drift och hur slitage i Age Hits kan återkomma efter mycket lång vila. Appen och projektformatet är oförändrade.

# AMBR 0.3.0 Preview 19

- **Phrase → Menu → Evolve → Sample Start** provar en gradvis förflyttning in i ljudet vid varje nytt anslag. Off är utgångsläget. Dra upp till 50 ms och jämför med Bypass. Freeze håller förloppet på plats under provet.
- **Last start** visar den faktiskt överhoppade tiden i källjudet när Activity är av. Korta chops har lägre tak. Även chop 109–128 kan väljas i provet.
- **Preview only - not saved** anger att testläget är tillfälligt. Stäng av Sample Start för att använda Apply och Save as Phrase för de tidigare parametrarna. Projektformatet och originalsamplingarna är oförändrade.

# Förstudie efter Preview 18

- [Evolve Sample Start](docs/AMBR_EVOLVE_SAMPLE_START.md) dokumenterar gränser för korta samplingar, hantering av 128 chops, Freeze och sparade variationer. Ett fristående beräkningsprov och en tyst, interaktiv modell har tillkommit. Appen och projektformatet är oförändrade.

# AMBR 0.3.0 Preview 18

- **Now** och **Peak** visar hur många slag som är aktiva just nu och vid full effekt i Evolve. Ett fryst läge visas även när du har tryckt Stop.
- **Phrase** visar ett litet `x` vid vilande slag och `~` vid ändrad styrka eller timing. Notnamn, chops, uppspelningsmarkör och tidigare timingtecken finns kvar.
- Tryck på namnet Velocity, Timing, Activity, Duration eller Recovery för att få en kort förklaring. Dragning över namnet fungerar fortfarande.
- **Freeze** gör det möjligt att spara en kopia. **Apply** visar vilken fras som ändras och **Save as Phrase (copy)** skapar en ny fras. Inga nya permanenta knappar eller projektfält har tillkommit.

# AMBR 0.3.0 Preview 17

- **Phrase → Menu → Evolve → Freeze → Save as Phrase** skapar en självständig, redigerbar variation. Du kan fånga det du hör direkt, även innan du har tryckt Apply.
- Den nya frasen öppnas på samma rad. Om flera Song-celler använder samma Chain får den aktuella cellen en egen Chain. Ett Undo återställer hela bytet. Originalfrasen finns kvar i listan i Chain.
- **Rest** markerar ett vilande slag. Tryck en gång på Rest för att få tillbaka noten. Sparad styrka och finjusterad timing följer med vid redigering, projektsparning och export. Projekt med sådana notvärden använder CCT 25.

# AMBR 0.3.0 Preview 16

- I **Phrase → Menu → Evolve** kan du trycka **Freeze** när du hör en variation du vill behålla. Låten fortsätter spela medan Evolve håller kvar styrka, timing och vilka slag som vilar.
- **Unfreeze** under uppspelning fortsätter i samma riktning. **Cancel** tar tillbaka frasens tidigare inställningar. **Apply** bekräftar läget för alla förekomster av frasen.
- Sparade projekt med fryst Evolve använder CCT 24. Äldre projekt öppnas med Evolve i rörligt läge. Använd **Save As** för att behålla originalet.

# AMBR 0.3.0 Preview 15

- När Velocity och Activity är aktiva i Evolve kan du trycka direkt på **Original** eller **Follow Velocity**. Valet hör till frasen och går att provlyssna på direkt. Cancel återställer och Apply bekräftar.
- Follow Velocity låter de anslag som blir svagast vid full effekt vila först. Återhämtningen följer samma ordning baklänges. Nästa förlopp kan prioritera andra slag. Mixervolym och ljudeffekter lämnar ordningen ifred.
- Original behåller tidigare prioritering efter sparad Volume. Äldre projekt öppnas i det läget. Bara projekt med aktiv Follow Velocity behöver CCT 23.

# AMBR 0.3.0 Preview 14

- **Phrase → Menu → Evolve → Activity** låter en andel av de valda anslagen vila. Panelen visar hur många som är tänkta att spela vid full effekt. Minst ett valbart slag blir kvar.
- Slag med lägst sparad Volume vilar först. Lika starka slag fördelas över urvalet. Recovery tar tillbaka dem i omvänd ordning.
- Velocity, Timing och Activity delar Duration och Recovery. Bypass ger direkt jämförelse. Cancel återställer och Apply sparar. En vilande rad startar ingen ny röst och räknas inte som ett nytt anslag i Age.
- En omstart efter naturligt låtslut börjar med hela rytmen. WAV och separata spår följer samma beslut som uppspelningen.
- Projekt med Activity använder CCT 22. Äldre projekt öppnas med Activity av.

# AMBR 0.3.0 Preview 13a

- Wear i Hits visar med en decimal hur mycket slitage nästa anslag skulle ha. Första anslaget låter rent. Nivån stiger efter anslaget och sjunker mellan slagen.
- Recovery anger halvering i Hits och återgång till noll i Time. En kort förklaring visas där det andra spåret annars skulle stå. Ett andra spår har alltid företräde.
- Ändrad återhämtningstid i Hits gäller framåt från aktuell nivå. Freeze, Print och Undo efter Reset utgår nu från det aktuella slitaget även under vila. Befintliga frysta värden och projektformat är oförändrade.

# AMBR 0.3.0 Preview 13

- Nytt reglage Timing i Phrase → Menu → Evolve. Spelbara, valda anslag kan gradvis gå före eller släpa efter. Velocity och Timing kan användas var för sig eller tillsammans med samma Duration och Recovery.
- Markeringen följer källraden i Cycle. Förskjutningen begränsas när anslag ligger tätt. Bypass jämför under uppspelning. Apply sparar i frasen. Cancel återställer inställningarna.
- Äldre projekt startar med Timing avstängt. Endast projekt som använder Timing behöver CCT 21. Använd Save As för att behålla originalet.

# AMBR 0.3.0 Preview 12a

- Evolve kan nu dämpa enskilda anslag till 70, 35, 10 eller 1 % av den ursprungliga amplituden vid Velocity 25, 50, 75 respektive 100 %. Det starkaste målet ligger kvar på ursprungsnivån. En ensam vald not går mot den lägsta nivån.
- Anslagen utvecklas i olika takt. Efter hel återgång får de nya mål. Recovery Off håller samma mål. Inga nya reglage. Softest visar lägsta målnivå när alla valda noter kan påverkas.
- Ett nytt urval i en fras utan Evolve börjar på 50 % och 4 Bars i vardera riktningen. CCT 20, sparade värden, urval, noternas Volume och tidpunkter är oförändrade. Även tidigare fraser med aktiv Evolve använder den nya dynamiken.

# AMBR 0.3.0 Preview 12

- **Phrase → Menu → Evolve** ger individuella styrkeförändringar på one-shots och chops. Öppna även direkt från en markering. Velocity, Duration och Recovery kan förhandslyssnas med Bypass, Apply och Cancel.
- Minnet är separat för varje kombination av spår och fras. Samma fras kan återanvändas i en Chain. Inställningar och urval sparas i CCT 20 när funktionen används.

# Förstudie efter Preview 11

- [Phrase Aging](docs/AMBR_PHRASE_AGING.md) undersöker återanvända fraser, skyddade noter och samspel med Cycle, Drift, Humanize och Age. Ett fristående prov i `tools/ambr_phrase_aging` kontrollerar styrvärden och möjliga timingkonflikter. Appen och filformatet är oförändrade.

# AMBR 0.3.0 Preview 11

- **Instr → Sound → Age** får två lägen. Hits bevarar anslagsstyrt slitage. Time går från 0 till 100 % på 1–256 takter från varje chops första anslag, även under ett långt ljud. Recovery är valfri.
- Freeze sparar även riktningen under återhämtning. Print fångar den aktuella klangen.
- Soft dämpar diskanten och anslaget mer. Digital har finare kontroll vid låga och medelhöga nivåer. Unstable ger mer tonhöjdssvaj och mindre nivåfall. Warm är oförändrad.

# AMBR 0.3.0 Preview 10a

- Rättat ett fel som kunde styra om tryck på steg 17–128 till steg 16 vid redigering i Phrase. Chops, noter, instrument och volym följer nu vald rad genom hela frasen.
- Samma filformat och ljudmotor som i Preview 10. Projekt som redan sparats med fel värde på steg 16 behöver kontrolleras manuellt.

# AMBR 0.3.0 Preview 10

- **Freeze** bevarar senaste slitaget och fasen för Unstable separat för varje spår och chop på instrumentet. **Unfreeze** låter ljuden utvecklas vidare. Fryst läge följer med vid sparning av projekt och instrument.
- **Reset** nollställer instrumentets slitage under uppspelning. Alla styrkor bevaras. **Undo** tar tillbaka det gamla läget som fryst.
- **Print** skapar en ny WAV och ett nytt instrument av det valda ljudet med Age. Välj spår och fryst chop direkt på Wear-raderna. [Så fungerar det](docs/AMBR_AGE.md).

# AMBR 0.3.0 Preview 9

- I [Instr → Sound → Age](docs/AMBR_AGE.md) kan Soft, Warm, Digital och Unstable kombineras. Tryck på en typ för att slå av eller på. Dra i sidled för att ställa in 0–100 %.
- Age och Recovery styr helheten. Blandningen kan ändras under uppspelning utan att återställa slitaget. Varje spår och chop har fortfarande eget minne.
- Varje typ sparar sin styrka i projektet och instrumentet, även när typen stängts av med ett tryck. Preview 8:s inställningar motsvarar Soft 100 % med övriga typer av.

# AMBR 0.3.0 Preview 8

- Samplade instrument har fått [Age](docs/AMBR_AGE.md) under Instr → Sound. Första anslaget är rent, upprepning mjukar upp ljudet och vila låter det återhämta sig.
- Varje spår och chop har eget minne. Även hela samplingar fungerar. Loopar och övergångar till nästa Phrase behåller historiken.
- Dra direkt i Age och Recovery under uppspelning. Bypass ger en snabb jämförelse. Vyn visar slitaget när ljudet senast spelades på upp till två spår.
- Projekt och instrument sparar reglagen. Ny uppspelning startar med tom historik. Age är av i befintliga projekt.

# AMBR 0.3.0 Preview 7

- I Phrase → Menu → Drift har Ahead och Behind fått två nya lägen. Classic behåller inställningarna och uppspelningen från Preview 5 och 6.
- I Rate väljer du avstånd per tidsintervall och slutvärde oberoende av varandra. Välj Hold, Return, Bounce eller No end.
- Full Cycle förskjuter spåret en takt, en Phrase eller en hel Chain under vald tid. Repeat fortsätter i samma riktning när spåret kommit runt. Cycle visar hur långt det har kommit.
- Drift Link följer källans rörelse. Projekt med Rate eller Full Cycle använder CCT 19. Tidigare format väljs fortfarande när de räcker.

# AMBR 0.3.0 Preview 6

- Drift Link kopplar flera spår till en gemensam Drift-källa. Välj följaren i Phrase och öppna Menu → Drift → Follow. Tryck på ett spår. Första valet ger 100 %. Dra Follow amount från −100 till +100 % eller tryck på ett snabbvärde.
- Källans rörelse gäller även mellan dess anslag. Varje spår behåller sin egen rytm, sina noter och sitt ljud. Own tar tillbaka spårets egna Drift-inställningar.
- Länkar sparas i CCT 18. Utan länkar väljs tidigare format efter projektets innehåll. Testpaketet kan ligga bredvid Preview 5.

# AMBR 0.3.0 Preview 5

- Välj Free, Ahead, Behind eller Pendulum per spår i Phrase → Menu → Drift. Dra Amount från 0 till 500 ms eller välj ett musikaliskt avstånd från 1/32 Beat till 4 Beats. Värdet Now visar klockans förskjutning i ms.
- Ahead och Behind har Hold, Return, Bounce och Continue. Förskjutningen får passera steg, fraser och kedjor utan att flytta noter i projektet. Stora rörelser får längre minsta restid.
- Nya inställningar använder CCT 17. Tidigare Drift-inställningar sparas som CCT 16 när de kan representeras där. Android-testpaketet kan installeras bredvid Preview 4.

# AMBR 0.3.0 Preview 4

- Phrase → Menu → Drift ger en mjuk, reproducerbar variation i anslagstid på valt spår. Amount styr maximal förskjutning i ms, Speed avståndet mellan mål i slag och Return återgång mot pulsen. Bypass ger en snabb jämförelse. Apply sparar i projektet, Cancel återgår till föregående inställningar.
- Första versionen gäller enkla engångsljud och chops med egen instrumentangivelse vid normal spårhastighet. Tidpunkten placeras inom en ljudtick. Noter, Cycle, tonhöjd och BPM bevaras.
- Projekt med aktiv Drift använder CCT 16. Projekt med Drift av använder tidigare format. Testpaketet kan ligga bredvid Preview 3.

# Förstudie inför Preview 4

- [Drift](docs/AMBR_DRIFT.md) undersöker tidsvariation per spår med separata prov för sequencer, samplerröst och lyssning. App, ljudmotor, projektformat och versionsnummer är oförändrade.

# AMBR 0.3.0 Preview 3

- Phrase → Menu → Length har två rader med snabbval för 1 och 2 Beats samt 1, 2, 4 och 8 Bars. Sifferfältet anger fortfarande 1–128 steg.
- Cycle visar både steg och musikalisk längd. Hjälpraden växlar med Continue och Restart.
- Båda panelerna använder en extra rad medan de är öppna. Ljudmotorn och projektformatet är oförändrade.

# AMBR 0.3.0 Preview 2

- Förhandslyssning av tidiga noter följer ändringarna i Timing och Humanize. Skydd mot cirkulära hopp på samma tick påverkar bara berört spår.
- Nytt val **Cycle** i Phrase-menyn. Ange hur många steg från början av frasen som ska upprepas. Snabbvalen är Off, 3, 5, 7, 9 och 12. Skriv andra värden med siffrorna. Växla mellan Continue och Restart och tryck Apply. Cancel lämnar frasen oförändrad.
- Cycle ändrar vilka rader som spelas. Length styr fortfarande när Chain går vidare. Inställningen följer frasen vid kopiering och Undo. Vid delad fras föreslås Make unique. Vid förkortning under cykelns längd krävs bekräftelse och Cycle stängs av.
- Uppspelningsmarkören följer källraden. Rubriken visar cykellängden när Cycle används. Övriga spår och global Swing behåller sin puls. WAV och MIDI tar hänsyn till cykeln.
- CCT 15 används enbart när projektet innehåller en aktiv cykel. Preview 2 har eget Androidpaket och versionskod 71.

# AMBR 0.3.0 Preview 1

- Phrase → Menu → Length ger varje Phrase 1–128 steg. Standard är 16. Välj 4, 8, 16, 32, 64 eller 128 direkt eller skriv ett värde. Växla mellan Add empty och Repeat pattern vid förlängning. Förkortning med innehåll kräver bekräftelse. För en delad Phrase är Make unique förvalt. Tryck på texten för att välja Edit shared.
- Längden följer frasen vid kopiering, Undo och Redo. Radnummer, färger, flermarkering, Autofill, Humanize, EQ, Microtiming och instrumentval omfattar även steg 17–128.
- Varje spår följer egna frasgränser. Global Swing och spårens Swing fortsätter över udda gränser. Enskilda stegs Swing följer radnumret. Spår kan kombinera exempelvis 16, 15, 64 och 7 steg på samma puls.
- Automatiskt Rest-förslag och exporterad längd räknar faktiska steg. Ett förslag med udda längd anges i steg. Äldre projekt med 16 steg behåller modulformat 13 vid sparning. Övriga sparas i format 14.
- Eget Androidpaket för ARM64 med versionskod 70. Ljudprov på telefon återstår.

# AMBR 0.2.8 Preview 7h

- Tryck på en tom cell i Song. Om de andra ifyllda spåren på raden har lika långa Chains kan du välja exempelvis Rest 4 bars direkt. Håll på förslaget för att själv välja 1–16 takter. Rest... öppnar längdvalet om raden är tom eller längden är oklar.
- Song visar exempelvis Rest 4 på den infogade pausen. Ett Undo ångrar hela insättningen. Befintliga tomma celler, loopregler, ljudmotor och projektformat är oförändrade.
- Separat Androidpaket för ARM64, versionskod 69.

# AMBR 0.2.8 Preview 7g

- WAV → Stems börjar på vald Song-rad för samtliga spår. Varje fil får sin egen längd i WAV-huvudet. I Android visas Start row som i Song, från 01 till 256.
- Exporten rapporterar fel om en utfil inte kan skapas eller färdigställas. En kollision med en läsbar tidigare tagning stoppar exporten. Vid fel försöker appen ta bort de filer den öppnat för skrivning i den nya omgången.
- Separat Androidpaket för ARM64, versionskod 68. Oförändrat projektformat, ljudbehandling och uppspelning i trackern.

# AMBR 0.2.8 Preview 7f

- Håll på en tom not eller en instrumentcell i Phrase. Load sound och Record använder en ledig instrumentplats även när hela den synliga listan är full. Numrerade platser, provlyssning, dubbeltryck och långtryck finns kvar.
- Import via Instr öppnad från Phrase återgår till ursprungssteget. En avbruten inspelningsstart lämnar det tidigare instrumentet kvar.
- Filkopiering kan avbrytas i ljudbiblioteket. WAV-läsning och konvertering i samplern sker före ljudpausen vid bytet.
- Separat Androidpaket för ARM64 med versionskod 67. Oförändrat projektformat.

# AMBR 0.2.8 Preview 7e

- Om en ljudreferens saknar laddat ljud visar AMBR instrumentnumret och pausar Save och autosparande. Save As kan spara en separat ofullständig kopia efter bekräftelse. Originalet ligger kvar öppet.
- Ett skadat inbäddat ljud avbryter öppningen. Ett misslyckat försök att öppna ett annat projekt ändrar inte den aktiva låtens sparmapp.
- I en arbetsmapp vald med Androids filväljare bevaras den tidigare projektfilen medan den nya får sitt namn. Gäller även autosparning och föregående sparning.
- Separat Androidpaket för ARM64, versionskod 66. Samma projektformat och ljudmotor som i 7d.

# AMBR 0.2.8 Preview 7d

- Phrase FX visar om GRV och GGR kan spelas. Next used hoppar till nästa användbara groove. Nya stopp kräver bekräftelse även i Autofill.
- Loop Start (LST) visar förskjutning med tecken. Kompressorns Makeup visar förstärkning i dB och varnar för risk för överstyrning.
- Separat Androidpaket för ARM64, versionskod 65. Ljudmotor och projektformat är oförändrade.

# Samlad ljudkontroll efter 7c.1 · Tester och dokumentation

- Två nya motorprov för åtta samtidiga spår, sammanhängande chops, liveändringar, WAV-inspelning, återöppning och Sample FX.
- Jämfört katalogens 38 grupper med källkoden och dokumenterat mätningar per kommando. Noterat tomma grooveplatser, tecken för LST och nivå vid hög kompressorförstärkning.
- Samma appversion. Telefonprovet av 7c.1 återstår.

# AMBR 0.2.8 Preview 7c.1

- Nya Saturation i Mixer → Track FX anpassar Drive efter spårets nivå. Svaga samplingar får tydligare distorsion. En mjuk begränsning efter Level dämpar höga toppar i effektljudet.
- Befintliga effektplatser behåller sin tidigare klang. Lägg till Saturation på en tom plats för att använda den nya kurvan. Reglagen, Bitcrusher och resonans är oförändrade.
- Vid hög distorsion hanteras avrundning till sista punkten i ljudmotorns tanh-tabell före interpolering.
- Separat testpaket för Android ARM64, versionskod 64.

# AMBR 0.2.8 Preview 7c

- Mixer → Track FX ger direkt åtkomst till Saturation och Bitcrusher på ett valt spår. Båda effektplatserna visas, med pekreglage, Bypass, Undo och Redo. Borttagning bekräftas på samma rad.
- Manuella parameterbyten i dessa moduler tonas över under cirka 5 ms. Befintliga filterkurvor, effektvärden, automationskommandon och projektformat är kvar.
- Android ARM64, separat testpaket med versionskod 63. Resonansarbetet är pausat efter användarens prov av 7b.2.

# AMBR 0.2.8 Preview 7b.2

- Clean och Classic får en ny resonans för nya samplade instrument. Ett separat filter förstärker området vid Cutoff. Höga toppar mättas mjukt.
- Tryck på Cutoff under Instr → Filter och växla Response mellan AMBR och Legacy för att jämföra. Äldre samplingar öppnas i Legacy. Valet sparas per instrument och kan ångras.
- SRS kan fortfarande skrivas som 0–255. AMBR ger ett jämnare svep över skärmen. Separat testpaket med versionskod 62.

# AMBR 0.2.8 Preview 7b.1

- Efter återkopplingen på 7b fortsätter vågformen under manuella ändringar av SCF, SRS och SVL. Den gamla och den nya bearbetningen tonas över under högst 6 ms. Även redigering av samma samplade instrument i Preview omfattas.
- SCF visar var filtergränsen ligger. SRS visar betoning och vilket frekvensområde reglaget påverkar. Den korta hjälpen i Phrase beskriver hur de två kan provas på samma steg.
- Projektformat, sparade värden, filterkurvor, uppspelning av befintliga noter och val av filtermodell är oförändrade. Separat Androidpaket med versionskod 61.

# AMBR 0.2.8 Preview 7b

- Preview 7a är godkänd på telefon enligt användaren.
- Dubbeltryck på SCF eller SRS i Phrase. Frekvensen visas i Hz. Vid mycket hög brytfrekvens föreslår SRS att du provar SCF 128. Clean och Classic ger större dragrörelse för de känsliga mellanvärdena.
- SVL visar också Level 0–127. Ett nytt SVL utgår från instrumentets nivå. Exakt inmatning är kvar på 0–255 för alla tre kommandon.
- Snabba manuella ändringar på en klingande sampling får en kort mjuk övergång. Clear FX, byte och Undo följer den klingande raden. Ett avslutat kortljud kan höras igen när du släpper i separat Preview.

# Planering efter Preview 7a

- Variabel Phrase-längd, 1–128 steg per Phrase, ingår i planen för 0.3. Preview 7a har fortfarande 16 steg per Phrase.
- Utvecklingsplanen samlar telefonprovet för 7a och föreslår därefter resonans och nivåhantering, Saturation och Bitcrusher samt kontroll av en hel låt. Äldre prioriteringar finns kvar som historik.
- Förstudien om musikaliskt minne har en separat beslutspunkt. Den här dokumentationsändringen påverkar varken APK, ljud eller projektformat.

# AMBR 0.2.8 Preview 7a

- I Phrase → FX + → Track FX väljer du Delay send (echo) eller Reverb send (room). Dra för att ändra hur mycket av den ljudande noten som skickas till effekten. Redan skapade ekon och efterklang får klinga ut.
- En ny sändning börjar nära halva signalnivån. Send visar nivån i procent. Knappsatsen anger fortfarande Value 0–255. Sparade låtar behåller sina värden och sin ljudkurva.
- Ett kort sample som spelat färdigt vid separat provlyssning kan höras igen när du släpper reglaget. Under låtuppspelning triggas inga extra slag.
- DEL heter Note delay (ticks) i pekvyn. Det senarelägger en not. DSN ger eko.

# AMBR 0.2.8 Preview 6p

- I Chain visar T1 Ch11 spår och kedja i samma rubrik. I Phrase betyder Ph 10* att frasen delas. Ett kort tips förklarar Make unique vid den första delade frasen med stoppad uppspelning. Håll på 10* i Chain för att göra en egen kopia.
- Lediga instrumentplatser visar Load sound. Tryck för import, håll för inspelning och dubbeltryck för typval. I listan för ett steg kan du provlyssna på laddade ljud med ett tryck och välja med två. Tryck på Input för att se inspelningskällorna.
- Långtryck på en not behåller FX. Delete step tömmer hela steget. Remove i Chain tar bort en placering. Delete row i Song gäller alla åtta spår.
- På kortare skärmar får raderna i Song, Chain och Phrase mer plats. Med stängd meny syns 6–9 steg i Phrase. Rulla för att nå resten. Alla 16 steg finns kvar.

# AMBR 0.2.8 Preview 6o

Håll på ett radnummer i Song för att arbeta med alla åtta spåren, även dem utanför skärmen. Den valda raden markeras.

- **Repeat** upprepar raden direkt nedanför med samma Chain-nummer.
- **Duplicate** lägger till en rad nedanför med nya Chains och samma Phrase-nummer. Du kan ändra ordningen i de nya kedjorna. Välj Make unique i Chain för att ändra en enskild delad Phrase.
- **Copy** sparar en rad i ett eget urklipp. **Paste** skapar egna Chains på målraden. En upptagen rad och allt efter den flyttas ned. En tom målrad fylls direkt.
- **Insert** infogar en tom rad på den valda platsen. **Delete** tar bort raden och flyttar upp resten. Musikens Chains, Phrases och instrument behålls.
- **Undo** och **Redo** omfattar alla åtta spår i ett steg. **Done** stänger menyn.

# AMBR 0.2.8 Preview 6n.2

- Nya Chains och Phrases på T1 börjar på 10, T2 på 20 och så vidare till T8 på 80. När de tio numren är upptagna söker appen vidare från 90.
- Duplicate, Paste och Make unique följer målspåret när ett nytt nummer behövs. Dubbeltryck i listan återanvänder fortfarande det valda numret. En kopierad Chain behåller sina Phrase-referenser.
- Håll på en spårrubrik i Song och skriv exempelvis Bass. Namnet visas även i Phrase och Mixer. Töm namnfältet för att återgå till automatisk visning. Undo och Redo gäller också spårnamn.
- Äldre projekt behåller sina nummer, namn och ljud.

# AMBR 0.2.8 Preview 6n.1

- Tryck i en spårkolumn i Song för att välja Chain, eller i Phrase-kolumnen i Chain för att välja en takt. Listan visar nummer, namn, spår och längd. Tecknet > visar vad som redan ligger i cellen.
- I listan kan du trycka en gång för att lyssna på en del, dubbeltrycka för att lägga in den och hålla kvar för att öppna dess befintliga plats. Om delen saknar placering får du först bekräfta var den ska ligga.
- Name döper det valda numret. Alla som använder samma nummer ser samma namn. New chain och New phrase skapar nytt i en tom cell. Number, Edit och Clear gäller målcellen. Placering och namnbyte kan ångras var för sig.
- Långtryck direkt i rutnätet behåller menyn för bland annat Copy, Paste och Make unique.

# AMBR 0.2.8 Preview 6n

- I Chain visar en stjärna efter numret att en Phrase är delad. Håll på numret och välj **Make unique** för att variera just den takten. Den får ett eget nummer på samma rad.
- Vid en delad Chain får bara aktuell ruta i Song en ny Chain. Alla andra takter behåller sina Phrase-nummer och samma transponering. Undo och Redo omfattar hela ändringen.
- Kopian behåller alla 16 steg, inklusive instrumentnummer, volym, FX, not-EQ, timing och swing. Instrumenten och ljudfilerna förblir gemensamma. Copy, Paste och Duplicate fungerar som tidigare.

# AMBR 0.2.8 Preview 6m

- I Phrase öppnar T1–T8 även oanvända spår direkt. Markören följer med vid första besöket. Återbesök återställer spårets egen position och kolumn i samma arrangemang. Val av spår startar inte om transporten.
- Tomma spår visar ett tomt rutnät. Första redigeringen skapar saknade referenser. Att bläddra mellan spår och avbryta ett ljudval skapar ingen Chain eller Phrase.
- Håll på en helt tom Note-cell för att välja ett annat ljud direkt. Om inget ljud kan användas räcker ett kort tryck. Tryck på en ledig instrumentplats för import eller håll på den för snabbinspelning. Från Note sätts även en not när ljudet tilldelas. Från Instr tilldelas enbart instrumentet. Befintliga noters gester är kvar.
- Behåller spårens instrumentminne och kontrollerar att returen till Phrase avser rätt spår, Song-rad, Chain-rad och Phrase. Inga nya permanenta reglage.

# AMBR 0.2.8 Preview 6k1

- Song har New bredvid Save och frågar innan osparade ändringar kastas. Val av spår flyttar markören mellan vyerna utan att fylla tomma spår. Tryck direkt på en tom Song-cell eller + Phrase i en tom Chain för att skapa innehåll. Deselect tömmer markeringen och Cancel stänger den.
- Välj Resample i Sample, tryck på spårets namn i Mixer eller välj Menu → Resample Tn i trackern. Starta med Record.
- Dra de yttre gränserna med precision ned till en ljudram vid tillräcklig zoom. Threshold visar skärpunkter och antal under drag. Första Cut i Lazy startar ljudet. Slå på Loop och tryck på en chop för att upprepa den.
- Undo och Redo i Sample håller flera markör- och ljudändringar i samma historik.
- Volume i Instr och Phrase visar 0–127. Dra uppåt eller nedåt, eller tryck och skriv ett värde. I Phrase väljer du först cellen. Nya importer och inspelningar i tomma instrument får nivån 100.
- Lagt till ljudtest för två intilliggande chops. Telefonfelet är fortfarande öppet.

# AMBR 0.2.8 Preview 6k

- I Sample spelar Play upp området mellan start och slut i originalhastighet. Utan trim hörs hela samplet. Loop kan slås på före Play eller under uppspelning. Stäng av Loop för att spela till slutet en sista gång.
- Dra i markörerna medan ljudet spelas. Även det obekräftade området hörs. Cancel, Undo, Redo och Reset uppdaterar en pågående loop. Nyp för att zooma utan att ändra uppspelningsområdet.
- Sample har en egen Loop som lämnar låt och instrument oförändrade. Tryck på en chop för att lyssna på just den. Stop stoppar både provlyssning och eventuell låtuppspelning.

# AMBR 0.2.8 Preview 6j

- I Phrase kan du dra över radnumren och välja EQ. Välj Note EQ, Instr EQ eller Master överst. På en tom markering öppnas instrumentet eller master.
- Dra en numrerad punkt i sidled för frekvens och uppåt eller nedåt för gain. Välj Low, Mid eller High under grafen om punkter ligger ovanpå varandra. Dra på Hz och dB för finjustering. Ändra Q för att göra bandet bredare eller smalare.
- Kurvan visar den sammanlagda responsen för vald EQ. De mörkare staplarna visar spektrum för hela stereomixen. Alla tre nivåerna kan justeras under pågående uppspelning.
- Bypass låter dig jämföra. Reset ställer hela den valda EQ:n plant. Apply bekräftar och Cancel återgår till utgångsläget. Bekräfta före byte av nivå om du vill behålla ändringarna.
- Äldre projekt får samma Q som tidigare. Nya projekt kan spara individuell bandbredd per not.

# AMBR 0.2.8 Preview 6i

- Tryck på ett radnummer i Phrase och ändra Timing. Tecknet vid raden följer förhandslyssningen. Tryck på Done för att behålla ändringen eller Cancel för att återställa den.
- Dra över radnumren för att markera flera steg. Dra i värdet under Timing, Swing eller Humanize medan låten spelar. Minus och plus finns kvar för små ändringar.
- Swing visar det sparade värdet för vald nivå. Inherit tar bort en lokal inställning. Ett byte av nivå lämnar det förra utkastet.
- Humanize räknar från varje nots ursprungsläge. Eager styr riktningen. Feel betonar taktslag och är avstängt från början. Length visas som tillgängligt när en markerad not har en positiv OFF-tid.
- Shuffle ger ett nytt förslag. Original, Latest, Previous och Older går att jämföra. Done sparar det valda förslaget i ett ångrasteg. Projektformatet är oförändrat.

# AMBR 0.2.8 Preview 6h

- Startskärmen centrerar logotyp, Pocket Tracker, aktuell version och meny. Ett nytt projekt kan skapas direkt via New. Resume visas när ett projekt kan återupptas.
- Song visar projektnamn, osparad ändring och Save. Chain får tolv synliga rader. Tryck på den redan aktiva fliken Chain för att välja T1–T8. Svepning mellan spår finns kvar.
- Phrase visar nio steg även vid not- eller chopval. Tryck på ett radnummer för Timing. Tryck på minus eller plus, dra över värdet eller tryck på det för noll. Vid flermarkering finns Timing som tidigare.
- Instr har större ytor för Sound, Play/Stop och BPM. Pool finns kvar via Sound → More → Tools.
- Tryck på vågformen i Sample för provlyssning och använd Stop överst. Manual har större vågform. Genvägen tillbaka till Phrase använder den lediga raden när trimning och historik saknas.
- Ljudmotorn och projektformatet är oförändrade.

# AMBR 0.2.8 Preview 6g

- Dra över Note, Instr, Volume eller FX i Phrase för att scrolla. Vänd direkt vid första eller sista steget. Song och Chain har samma hantering av vertikala drag och behåller sidbytet.
- Dra över radnumren i Phrase. Håll kvar vid kanten för att markera vidare. Tidigare val ligger kvar när du börjar ett nytt drag i samma markering.
- Tryck kort på en tom notcell för att höra och lägga in C4 med valt instrument och volym 100. Redan angivet instrument, volym, timing och effekter ligger kvar. Choppade ljud behåller sin notmappning. Saknas användbart instrument öppnas instrumentvalet.
- Dubbeltryck öppnar not- eller chopval utan att skriva en tillfällig not. Långtryck på en befintlig not raderar som tidigare. Inga ändringar i ljudmotorn eller projektformatet.

# AMBR 0.2.8 Preview 6f

- Auto föreslår Line In när Android hittar en extern ljudingång och Mic när den saknas. Tryck på källans namn för att byta manuellt eller återgå till Auto. Från Sample går det också att spela in ett spår.
- Record och Load sample hittar en ledig instrumentplats om ljud redan finns. New slot har tagits bort.
- Dra de nedre handtagen inåt i Sample. Provlyssna på vågformen, välj Apply trim eller Cancel. Använd Reset trim för att visa hela ljudet igen. När instrumentets loop är på går det även att dra loopstarten upptill.
- Håll för att sätta ett snitt, dra för att flytta och dubbeltryck på snittet för att ta bort det. Chop öppnar metodvalet. Tryck på ljudnamnet för bearbetning, Save / WAV, Split stems och Advanced.
- Inga ändringar i ljudmotorns musikaliska funktioner eller projektformat.

# AMBR 0.2.8 Preview 6e

- Phrase visar nio steg. Dra lodrätt över en värdekolumn för att scrolla och över radnumren för att markera. Markeringen följer med vid scrollning. All finns i markeringsvyns rubrik. T1–T8 finns kvar.
- Song visar elva rader. Svep åt vänster till nästa spårgrupp och åt höger för att återgå. Radnumren ligger kvar. Tryck på spårnamnet för att välja spår utan att redigera en cell.
- Chain behåller spårval via Track och svep mellan befintliga kedjor från 6d. Inga ändringar i ljudmotor eller projektformat.

# AMBR 0.2.8 Preview 6d

Chain visar elva rader. Svep åt vänster för nästa spår med kedja på samma Song-rad och åt höger för föregående. Tryck på Track i rubriken för direktval, mute och solo. Phrase behåller synliga spår.

# AMBR 0.2.8 Preview 6c

- Song och Chain följer fingret och visar upp till tio respektive nio rader. Tryck på ett värde för att redigera. Undo och Redo finns under Menu när det går att använda dem.
- Sample har större vågform. Tryck för att lyssna och välj Load sample för både ljud och video. Tryck på namnet i huvudvyn för att spara eller exportera WAV. Record väljer en ledig plats om den aktuella redan innehåller ljud.
- Dra ändpunkterna och lyssna. Apply trim visar bara valt område. Cancel avbryter. Reset trim visar hela ljudet igen. Att ångra en flyttad skärpunkt bevarar zoomen.
- Input → Advanced inputs ger medhörning. Trim / Chop → Edit audio ger bland annat Silence och Delete region på arbetskopior. Håll Edit audio för äldre specialfunktioner som loopstart.
- Nya låtar börjar i 80 BPM. Direktinmatning ersätter tempot utan Erase. Sparade låtar behåller sitt tempo.

# AMBR 0.2.8 Preview 6b

Sample visar ett ljust streck med mörk kant och en liten topp under Preview, Hear region och uppspelning av chops. Markören följer källpositionen i den synliga delen av vågformen och döljs när ljudet slutar.

- Nypzoom, panorering och direkt redigering av inre skärpunkter och yttre trimhandtag. Tidsvärden visas medan fingret rör sig. Trim, Lazy och Manual får större vågform.
- Håll för ny skärpunkt, dra för flytt och dubbeltryck på en inre skärpunkt för sammanslagning. Undo och Redo under redigering. Valfri Zero söker nollgenomgång vid nya eller flyttade skärpunkter.
- Trim och Crop kan behålla befintliga chops. Crop gör en ny fil och räknar om skärpunkternas positioner.
- BPM syns på huvudflikarna. Tryck för siffror, dra vertikalt eller håll för Tap Tempo. Projektformatet är oförändrat.

# AMBR 0.2.8 Preview 6a

- Sample räknar om vågformen när inspelningen stoppas eller töms. Tidigare kunde en gammal eller tom bild ligga kvar.
- PCM16-visningen tar med topparna i båda stereokanalerna. Den hanterar ljud som bara hörs i höger kanal samt signaler i motfas.
- Androids pekvy ritar vågform, urval, trim- och chopmarkörer direkt ur editorns bilddata. Ljuddata och projektformat är oförändrade.

# AMBR 0.2.8 Preview 6

- Spara från Song med Save. Tryck på projektnamnet för fler val. Menu i Song, Chain och Phrase ger Save, Save As och Recent. En stjärna visar projektets ändringsflagga.
- Sample visar stegets spår och nummer när ett ljud kan tilldelas. Tryck på Use T2 step 13 för att återgå med det valda ljudet. Fliken Phrase går tillbaka utan en sådan tilldelning.
- I Sample öppnar ingångsraden Mic, Line In och Resample from track. Väntan, inspelning och stopp har egna texter. Import audio/video leder till bland annat Screen recordings. WAV skiljer lokal kopia, full export och trimmat utsnitt.
- Förhandslyssning i vågformsvyn anger Hear region eller Hear chop. Clear cuts ersätter Off. Undo edit och Redo edit visar nästa åtgärd för den senaste ljudbearbetningen.
- Dubbeltryck på en choppad not i Phrase för nummerordning. Tryck på intervallet mellan Prev och Next för att skriva 1–128 inom det aktuella instrumentets gräns. Vid synliga FX förkortas exempelvis Chop 128 till #128. Vanliga instrument har kvar klaviaturen.
- Ett befintligt steg provspelas vid fingersläpp. Ett andra tryck öppnar väljaren. Spåren behåller T-numret tillsammans med ett förkortat namn.
- Humanize visar omfattning, erbjuder tre förslag direkt och uppdaterar den valda varianten när parametrarna ändras. Tom markering expanderas inte till hela frasen. Swing visar tick vid angiven steglängd. Autofill räknar vilka steg som kommer att skrivas.

# AMBR 0.2.8 Preview 5

- Sample → Trim / Chop. Zoom in och ut, flytta fönstret med pilarna och lyssna på en del genom att trycka på vågformen i översikten.
- Edit audio ger Crop, Normalize, Reverse, Fade in, Fade out och Preview för det trimmade området. Varje bearbetning skapar en ny WAV i Recordings och växlar instrumentets ljud. A / B växlar mellan senaste bearbetningen och ljudet precis före den. Spara sedan projektet.
- Equal har snabbval 4, 8, 16, 32, 64 och 128. Threshold, Lazy och Manual kan nu lagra upp till 128 delar. Antalet beror på ljudet och markeringarna.
- Dubbeltryck på en not i Phrase för att välja chop. Notnamn och nummer visas tillsammans. Previous och Next byter oktav. Samma instrument och ljudfil används för alla delar.

# AMBR 0.2.8 Preview 4

Humanize följer nu arbetsflödet med Shuffle från SampQOL på MPC Sample. I Phrase trycker du på ett radnummer och sedan Humanize för hela frasen. Dra över radnumren för att begränsa urvalet. Tryck Play och Shuffle upprepade gånger. Original, Latest, Previous och Older jämför originalet med de tre senaste förslagen. Done sparar det hörda valet. Cancel lämnar originalet.

# AMBR 0.2.8 Preview 3

Humanize ger automatiskt tre förslag i Phrase. Varje markerad not får en egen timing och velocity. Växla mellan Original, Light, Natural och Loose, eller välj New ideas. Apply behåller den hörda varianten. Cancel återgår till originalet.

# AMBR 0.2.8 Preview 2

- Dra över radnumren i Phrase eller tryck på ett radnummer och välj Select steps. Tryck på fler rader eller välj All. Timing, Humanize, Swing, Autofill och EQ visas i markeringen. Apply samlar ändringen i ett ångersteg.
- Autofill upprepar ett antal träffar per intervall. Välj hel träff, not, instrument, volym, timing eller ett FX-värde. FX utgår från första markerade raden och skyddar andra kommandon i samma kolumn.
- Note EQ, Instrument EQ och Master EQ har tre band, frekvens, gain, Reset och bypass. Provspelning från Phrase tar med radens effekter.
- SCF och SRS aktiverar nu samplets filter medan kommandot är aktivt, även om filtret är av i instrumentet. Det kan ändra ljud i äldre låtar. Distortion och Doubler har exakt torr signal vid Mix 0.
- Extern inspelning använder ingångens konfigurerade frekvens för WAV och tröskeltid. Track bounce använder motorns frekvens. Chain Copy, Paste och Duplicate återanvänds.
- Sample → Trim / Chop → Split stems to WAV delar det trimmade området i fyra uppskattningar. Välj Recordings / Stems i filväljaren. Tryck för att lyssna och dubbeltryck för att ladda.

# AMBR 0.2.8 Preview 1

Sample → Trim / Chop öppnar verktyg för trimning, Equal, Threshold, Lazy och Manual. Tryck på vågformen i översikten för att höra en slice. Import Audio → Screen recordings öppnar Androids videoväljare. Steg 1 stöder Earlier vid normala frasövergångar och loopar.

# AMBR 0.2.7.12e – Utökad Timing

Dra på Timing-raden för att välja värde direkt. Timing går från −5 till +5 tick. Dubbeltryck på en not öppnar fortfarande pianot. Earlier och Later ändrar ett tick per tryck. Tryck på värdet i mitten för att återställa. Vid standardgroove är tre tick ett halvt steg. Hjälpen i effektlistan från 12d ingår.

# AMBR 0.2.7.12d

Tryck på förkortningen i effektlistan för hjälp, eller på namnet för direktval. Back to effects återgår till samma plats. Use this effect väljer effekten. Hjälpen finns även kvar i värdevyn.

# AMBR 0.2.7.12c – Timing och FX-hjälp

Dubbeltryck på en not i Phrase för Early -1, Timing 0 eller Late +1. Ett tecken vid radnumret visar förskjutningen. SPT, PIT, PBN, FIN, PRD, VOL, REP och VSL visar signerade värden med noll i mitten. Tryck på +/- i textraden för att byta tecken. Tryck på effektnamnet (i) för engelsk hjälp. Clear FX behåller reglaget.

# AMBR 0.2.7.12b

Clear FX rensar cellen och behåller reglaget. Preview återställer inte effekten. Ny inmatning aktiverar effekten igen.

# AMBR 0.2.7.12a – Live FX

I Phrase sparas effektval, siffror och reglage direkt. När låten står still spelas noten automatiskt. Tryck på värdet eller Preview för att höra den igen. Tryck på Phrase eller ett tomt område i värdevyn för att återgå. Undo i Phrase ångrar en dragning.

# AMBR 0.2.7.12

I Phrase visar FX + en kolumn till. Hide döljer samtliga. Tryck på ett kolumnnamn för att dölja den kolumnen och de till höger. Korttryck på en cell väljer kommando, dubbeltryck på en fylld cell går till värdet och långtryck rensar cellen. Reglage och sifferfält använder decimaler. OK skriver värdet och Cancel avbryter. Uppspelning kan fortsätta under redigering.

# AMBR 0.2.7.11b

Instr → Sound → Stretch visar Speed, Sync, Length och Quality för sampleinstrument. Välj mellan Granular och Clean vid fri hastighet. Synk använder Clean och följer projektets tempo. Sex takter är nytt. Hastighet, längd och algoritm skickas till aktiv Preview.

Korrigerad längd vid avslut av engångsljud i Clean och Sync. Motorn hinner nu behandla de återstående ljudramarna efter förläsningen.

# AMBR 0.2.7.11a

Pågående Preview följer reglagen i Instr och Sound. Att öppna Sound, växla filter eller flytta ett reglage i instrumentlistan avbryter inte längre provlyssningen.

# AMBR 0.2.7.11

Instr → Sound ersätter Parameters. Tryck på ett värde och justera med reglaget eller minus och plus. Sampleinstrument har WAV-byte med bekräftelse, Pitch, Fine tune, Start, End och fem looplägen. Volume och Pan finns även för andra instrument. Envelope och Filter visas om instrumentet använder motorns gemensamma kontroller. Table öppnar instrumentets standardtabell. More behåller originalets specialfunktioner.

# AMBR 0.2.7.10

Song har Save, Save As, Recent och återställning från föregående snabbsparning. Recent finns även på startsidan. Sample har Save as WAV, Rename instrument och Export WAV. Avslutade externa inspelningar sparas i Recordings och kan laddas direkt från WAV-väljaren. Vid signalstart visar mätaren ett lodrätt streck vid vald tröskel. Ingen ändring av ljudtröskeln eller gesternas betydelse.

# AMBR 0.2.7.9

Vid signalstart visas vänteläge med tröskel och Cancel. En enstaka ljudtopp startar inte längre snabbinspelningen. Vanlig Record och läget Release startar fortfarande direkt.

# AMBR 0.2.7.8

Snabbinspelning startar vid signal och fortsätter efter att fingret släppts. Tryck Stop för att avsluta eller avbryta väntan. Välj via Input eller Menu → Settings → Recording. Start växlar mellan −30, −42 och −18 dBFS. Stop växlar mellan Manual, Silence 1 s och Release. Normalize finns i samma lista. Vanlig inspelning med korttryck på Record behåller direktstart.

# AMBR 0.2.7.7

Släpp avslutar snabbinspelningen även när Sample har öppnats och fingret nu ligger över en annan cell. Stop på inspelningsraden använder samma avslut under snabbinspelning.

# AMBR 0.2.7.6

En raderad instrumentplats kan användas igen för snabbinspelning. Tryck på Input i listan från Phrase eller i Instr för att välja ingång. Efter släpp återgår du till ursprungsraden eller till Instr vid fristående inspelning. En avslutad snabbinspelning visar inte längre <bad> när ljudingången stängs.

# AMBR 0.2.7.5

Korttryck på befintlig not provspelar, dubbeltryck öppnar notval och långtryck rensar. Håll en tom instrumentplats för mikrofon eller Line In. Input visar nivå och CLIP under inspelning. Inspelningar får instrumentvolym 100. Menu → Settings → Norm On/Off växlar automatisk normalisering.

# AMBR 0.2.7.4

Långtryck på Phrase-numret i Chain öppnar Copy, Paste, Duplicate, Delete, Undo och Done. Redo visas under menyn. Duplicate söker nästa tomma rad nedanför. Paste på en tom rad skapar ett nytt Phrase-nummer. Delete tar bort referensen. Korttryck på befintliga celler fungerar som tidigare.

# AMBR 0.2.7.3

002. Preview följer projektets grundton för oskivade samples. Tidigare spelades not 36 även när grundtonen var 48.

001. Långtryck i Song öppnar en tillfällig meny. Mark behåller tidigare markering. Duplicate kopierar till nästa lediga rad nedanför på samma spår. Copy och Paste skapar en självständig Chain i vald tom cell. Ändringar inne i en delad Phrase hörs i båda.

# AMBR 0.2.7.2

Korttryck provspelar WAV. Dubbeltryck på samma fil importerar via befintligt instrumentflöde. Favorites sparar mappar och Recent visar de 24 senaste kopierade filerna.

# AMBR 0.2.7.1f

Behåller vanliga Instr i stället för experimentet med en separat lista i 0.2.7.1e. Provlyssna med korttryck och dubbeltryck för att välja när Instr öppnats från Phrase.

# AMBR 0.2.7.1d

Ett nyskapat spår på en Song-rad som spelas ansluter från aktuell stegposition. Redan passerade noter väntar på nästa varv. Pågående spår startas inte om.

# AMBR 0.2.7.1c

Direktåtkomst till Mixer, Instr och Sample från samma flikrad under Song, Chain och Phrase. Återgång till samma Phrase återställer steg och rullposition.

# AMBR 0.2.7.1b

Direkt WAV-import från tom plats i Instr eller Phrase utan automatisk öppning av samplern. Tryck på Sample i Phrase-rubriken för valt sample.

# AMBR 0.2.7.1a

Phrase använder stegets nummer för bakgrundsfärgen. Linjer markerar steg 01, 05, 09 och 13.

# AMBR 0.2.7.1

- Gemensam Play för alla spår i pekvyerna.
- Notinmatning med volym 100 vid tomt värde, provspelning vid stopp och dubbeltryck för radering. Långtryck öppnar klaviaturen.
- Instr visar Delete vid vald ljudkälla. Bekräftelse före tömning av instrumentplatsen.

# AMBR 0.2.7

- Ny Android-ikon och uppstart med POCKET TRACKER. Nytt testpaket .touch027.
- Nytt projekt öppnas i Phrase. Direkt spårbyte i Chain och Phrase, kortnamn, mute och solo.
- Tryck på tom notcell med valt ljud för att sätta spårets senaste not. Tom instrumentplats har korttryck för WAV, långtryck för Line In och dubbeltryck för typ.

# ChooChoo Touch 0.2.6 – test av kassettinspelning

- None har kort tryck för typ, dubbeltryck för WAV och långtryck för kabelinspelning. Från Phrase kopplas en lyckad tagning eller import till utgångssteget.
- USB, trådbundet headset och analog linjeingång identifieras utifrån Androids enhetstyp. Kabelgenvägen väljer aldrig en inbyggd mikrofon.
- Långtryck på Song-cell växlar markering utan trippeltryck. ROADMAP.md innehåller reviderade etapper och acceptansprov.

# ChooChoo Touch 0.2.5 – välj ljud på ett steg

- Kort tryck på Instr i Phrase öppnar nummerredigeringen som tidigare.
- Håll kvar i 450 ms för att se instrumentnummer och namn. Tryck på ett namn för att tilldela det till steget. None öppnar typvalet. Cancel avbryter.
- Äldre Edit-hjälptexter täcker inte längre kolumnrubrikerna i de stora pekvyerna.

# ChooChoo Touch 0.2.4 – välj instrument direkt i listan

- Tryck på None för att välja kategori och ljud. Hela raden går att trycka på. Tryck på ett befintligt namn för att välja och provlyssna. Typen visas ovanför listan. Tryck där för att byta ljud.
- En upptagen plats kräver bekräftelse vid typbyte. Val av Sample öppnar samplern. Tomma kategorier döljs.
- Instrumentvyn visar sju platser, Song, Chain och Phrase som textflikar samt relevanta värden. Volume, samplets Pitch och Cutoff kan justeras direkt.
- Den äldre parameterpanelen har direkttryck på typ, namn, Load och Save. Extra kommandon finns under Tools.

# ChooChoo Touch 0.2.3 – Song, Chain, Phrase

- Tre flikar i trackern. Song innehåller kedjenummer. Chain visar frasnummer och transponering per rad. Phrase öppnar den valda raden.
- En cell öppnar tillfälliga pilar för steg om 1 eller 10. OK sparar, Cancel avbryter. New väljer en ledig plats. Clear tar bort hänvisningen. Tryck på Note för klaviaturen eller stegnumret för att kopiera, klistra in och radera.
- Menyn samlar Sample, Instr, Mixer, Project, Record, Loop, BPM, More, Undo, Redo, Settings och Files. Spela och stoppa går direkt i alla tre vyer.

# ChooChoo Touch 0.2.2 – från WAV till spelbar not

- Sample öppnar Androids filväljare med Import Audio. En WAV kopieras under eget namn och laddas i samplern. En upptagen sampleplats behålls och en ledig används vid ny direktimport.
- Preview provspelar instrumentet. Use as Instrument öppnar Phrase för vald Song-cell. Dra vid vågformens närmaste markör för att justera start eller slut.
- Phrase visar en oktav med ljusa och mörka tangenter, instrumentval eller volymreglage beroende på kolumn. Copy, Paste och Delete gäller hela steget. Undo ångrar stegredigering.
- Instr visar namn och provlyssning, volym, samplepitch och filter där motorn stöder det. Mixer visar fyra vertikala reglage med mätare per sida, panorering, Mute och Solo. < Song återgår till arrangemanget.

# ChooChoo Touch 0.2.1 – snabbare väg till första noten

- Tryck på + i Song för att skapa en fras och öppna den. Tryck på en siffra för att öppna första befintliga frasen.
- Åtta steg i taget, tolv notknappar och direktval av instrument och volymfält. Tryck på rubriken över stegnumren för att byta halva.
- Större huvudvyer med flikar och transport. Sample hittar ett sampleinstrument eller skapar ett i en ledig plats. Mixer har direktval för nivå, panorering, mute och solo.
- Separat Androidpaket för telefonprov. Samma projektformat och ljudmotor.

# ChooChoo Touch 0.2.0 – första pekversionen

- Stående Androidläge med statisk startskärm och Amber Terminal som standard. Pekpanelen ersätter de virtuella spelkontrollerna.
- Song, Phrase, Sample, Instr och Mixer. Välj cell genom tryck, flytta mellan rader vertikalt och justera värden med plus och minus. Tolv notknappar och oktavval i Phrase.
- Direktval av ljudingång från Inputs och av aktiverad mikrofon eller USB-ingång från Sample. Lägg till en sampler i en tom instrumentplats med +Sample. Load WAV öppnar befintlig filbläddrare.
- Separat test-ID för parallell installation med 0.1. Inga ändringar av filformatet eller ljudmotorn.

# ChooChoo Touch 0.1.0 – testkandidat

- Separat Android-ID, privat arbetsyta och offlinebygge utan Link. Originalets motor, projektformat, gränssnitt och versionshistorik bevaras.
- Android använder SDL AudioRecord/AudioTrack. Ingång och utgång slås upp i rätt enhetslistor. Behörighetsfråga, kontroll av rapporterad källa och spärr mot dubbla ingångar har tillkommit.
- ARM64-bygge med Android SDK, automatiskt testpaket och separat signeringsväg. Två samplemappar undantas enligt LICENSE_NOTES.md.
- Lagt till krav, testprotokoll, simulerat ingångstest och teknisk dokumentation.

# ChooChooTracker changelog

## v1.0.27-beta (draft)

Changes since v1.0.26-alpha.

- Add native CLAP instruments and insert effects, with selectable parameters,
  module-based browsing, supported FX/modulation destinations and native presets.
  Preserve selected controls and plugin state in projects and instrument presets.
- Add Fatclipper (formerly Finisher), Transient and Amp inserts. Expand their
  controls and cabinet voicings, group the insert picker by purpose, and extend
  distortion/saturation drive ranges to 24 dB.
- Add experimental PS4 homebrew and Haiku / RenkuOS ports.
- Add MIDI default note length and `MLG`/`MLN` legato/note-length commands.
  Remember the last phrase when entering a Classic chain and simplify the
  Android HUD by removing its build timestamp.
- Align application, Android, F-Droid and NextUI Pak versions at 1.0.27-beta;
  increment Android version code to 27.

First beta: back up projects before upgrading. Existing Finisher, Transient and
Amp settings can sound different; newer projects may not open in older versions.
CLAP plugins must match the host OS/CPU and are not bundled. PS4, Haiku / RenkuOS
and SNDStation remain experimental; an SNDStation startup/boot failure was
reported during local validation and still needs investigation.

## v1.0.26-alpha (draft)

Changes since v1.0.25-alpha.

- Add spatial insert effects with track sidechain ducking, plus an experimental
  SNDStation package for TrimUI Smart Pro with local volume and rotation controls.
- Audition WAV files in the browser while holding PLAY. Support multiple game
  controllers at once and improve audio capture, sidebar visuals and tap tempo.
- Improve NextUI H700 support and experimental USB audio input while preserving
  console audio output; clarify sampling setup and PortMaster installation.
- Align Simplified Song creation with Classic defaults, improve Classic slot
  allocation and picker behavior, and refine controller navigation and NTH hints.
- Align application, Android, F-Droid and NextUI Pak versions at 1.0.26-alpha;
  increment Android version code to 26.

Alpha release: back up projects before upgrading. SNDStation is experimental;
rendering performance is still under investigation.

## v1.0.25-alpha (November 18, 2026)

Changes since v1.0.24-alpha.

- Add Launchpad Mini MK3 song-grid navigation, scene launch, playback, recording
  and urgent controls, with input tracking and an optional hardware test Pak.
- Add experimental stereo Link Audio streaming and receive, with adjustable
  compensation and improved handheld audio continuity. Fix gaps in internal
  Audio In routing and stabilize MIDI input and launch boundaries.
- Add bounded undo/redo for Phrase, Chain, Song and Table editing. Record mapped
  MIDI CC changes as phrase FX and retry recording when an FX row is full.
- Allocate and copy Simplified patterns independently per track, while keeping
  per-track instruments and track IDs stable when switching editing modes.
- Extend AY Trance Gate presets to 32 steps, keep user gates running across
  notes and align playback with edited preset patterns.
- Add curved parameter transitions and modulation trigger/retrigger behavior.
  Reduce synth retrigger/cut clicks, soften ADSR defaults, stabilize Layer
  modulation and Audio In retriggers, and correct Beads semitone tuning.
- Add M8-style `NTH` loop conditions: Phrase nibbles gate cells left/right of
  the command, while Table values gate columns to its left.
- Fix Layer TLT glitches at extreme values by removing the nonlinear low-value
  drive stage while retaining the lightweight per-track Tilt filter.
- Use the theme cursor color for focused values across screens, and consume
  Project/Settings edit input locally so A does not fall back to Song.
- Allocate new Classic chains and phrases in one-based track banks. Remember
  the last MIDI CC destination, theme and font while the app stays open.
- Improve PortMaster and NextUI metadata, source licensing, duplicate gamepad
  input handling, cover art and launcher packaging. Add four retro/readable
  fonts and update Web showcases and distribution assets.
- Align application, NextUI Pak and Android version names at 1.0.25-alpha;
  increment Android version code to 25 and prepare the matching F-Droid build.

## v1.0.24-alpha (November 10, 2026)

Changes since v1.0.23-alpha.

- Add MIDI note recording using REC: stopped Phrase step entry, live Quantized
  and Free recording, velocity and NOTE OFF. Auto Channel follows
  editor context and unique instrument/track associations without moving the UI.
- Audition highlighted samples, wavetables, native/FM presets and SoundFont/SFZ/EXS
  presets through Auto MIDI while stopped, without committing selections or
  writing phrases. Preserve pitch, velocity, release and cancellation.
- Unify Simplified editing around automatic bar isolation in the canonical
  arrangement. Switch Classic/Simplified/Groovebox without converting projects;
  add pattern length defaults and merge-up actions in Song and Chain.
- Add track audio envelope following and WAVE, AM, RING, DIODE, FOLD, XOR,
  COMPARE and formant-preserving VOCODER cross-modulation. Muted sources remain
  available to modulation; changing a source clears its old route and depth.
- Add Fatty, the modern 808 bass engine, and DigiSophie drum models. Improve
  Fatty transient handling, release and bounce stability; redesign Bogie Clap
  with retriggered hands and an independent tail.
- Add diffusing Echoverb, looping EUC and persistent REP/RTO sequencer commands,
  contextual FX hints and cross-platform export controls, including Web.
- Fix stopped MIDI audition transport counters, pending editor navigation,
  volume-slide scaling, slow-tempo WAV export, insert transitions, Song
  selections and playback sequencing.
- Keep motion DEL limited to matching stick-destination FX; preserve notes,
  instruments, velocity, MIDI note delay and unrelated FX.
- Improve handheld remapping and console-only stick calibration; fix ROCKNIX
  Select input, Android working-folder BMP loading and F-Droid source builds.
- Add experimental universal Intel/Apple Silicon macOS packages, validated on
  both architectures. Improve PortMaster asset extraction and Library packaging,
  preserve writable macOS resources and reduce unnecessary Layer processing.
- Align application, NextUI Pak and Android version names at 1.0.24-alpha;
  increment Android version code to 24.

Compatibility: existing Bogie Clap presets still load but sound different;
their Noise and FM/ToneMix controls now mean Width and Slaps. Experimental
projects using the removed engine-specific audio FM/PM modes are rejected
explicitly rather than silently changing sound. Back up projects before upgrading.

## v1.0.23-alpha (draft)

Changes since v1.0.21-alpha, including the v1.0.22-alpha NextUI hotfix.

- Add Layer instruments combining up to three referenced instruments, with
  independent tuning, level and modulation, and a Stereo Width insert.
- Add master EQ and technical instrument EQ presets in banks 01-14 for new
  projects; bank 00 stays flat and existing projects remain unchanged.
- Add Sintered gate mode for sustained notes, clearer model-specific modulation
  labels and insert parameter descriptions, and preserve modulation assignments
  when changing instrument engines.
- Expand MIDI CC mapping to 64 rows per project, improve destination selection
  and controller learning, and support momentary-button toggles.
- Add customizable animated backgrounds using theme accent colors, battery
  percentage/runtime displays, and a playback counter visibility setting.
- Add a Song-context minimap on the Chain screen, toggled with a persistent
  OPT double tap; fix Windows tracker rendering after resizing.
- Improve startup time, audio callback and input routing, filter coefficient
  caching, mono sample playback, sampler grain windows and block rendering.
- Fix audio output cycling around unavailable devices and Android background
  audio continuity.
- Add the NextUI Pak Store package for TrimUI Brick and Smart Pro, fix controls
  and button labels, add short-Power-press suspend, and fix battery detection.
- Restore the known Miyoo SDL runtime and allow release archive refreshes.
- Add F-Droid metadata and Android listing resources, web font-generation
  resources, and consolidate tests with a faster test build target.
- Align the application, Android version name/code and Pak metadata on release
  23. Release downloads cover Windows, Android, Linux AppImage, Raspberry Pi,
  PortMaster, NextUI, MiyooPorts and Web.

## v1.0.19-alpha (October 19, 2026)

- Added SoundFont instruments with collection browsing and Lane FX, plus
  MonkSynth, a vocal synthesiser with ten-voice unison and stereo delay.
- Added the Beads granular insert and reverb send, a synchronized tape echo
  send, a Trance Gate insert and Sequence modulation source, and vocal/formant
  controls with longer LFO cycles.
- Added Ableton Link tempo and transport sync, improved incoming MIDI clock,
  and a BPM display for sampler editing.
- Added microphone and USB audio input recording, track bounce to samples,
  and recovery after audio device disconnection.
- Improved Android gamepad support, sensor input, workspace loading, and USER
  preset loading; fixed Windows WAV export directory detection.
- Fixed CRD chord inversion pitches and exposed drop voicings in the editor;
  improved instrument waveform stability and insert FX navigation.
- Added a Raspberry Pi OS 64-bit release package and Android release signing
  to GitHub Actions. Android now uses version code 19.

## v1.0.16-alpha (October 14, 2026)

- Reworked the Project screen's Ableton Link UI: selecting **Ableton Link** as
  the clock source turns the **Tempo** row into a **Link** row holding the
  session connect/disconnect toggle (`[Connect]` / `[Connecting]` /
  `[Disconnect]`) with a status message (`Wait...`, `No net`, `No sess`,
  `Err`); while connected the status alternates between `connected` and
  `Peers: N` once a second. The session owns the tempo in Link mode, so no
  BPM is shown or edited on the screen.
- Added MIDI clock sync (desktop, PortMaster and Android): the Project screen
  gained a **Clock source** row switching between **Internal** and **Midi
  Clock**. With Midi Clock selected, the tracker follows an external
  sequencer's clock, Start/Continue/Stop transport and measured tempo (shown
  greyed out on the **Tempo** row). The old **Tick rate** row is now shown as
  **Tempo** in BPM; projects still store the tick rate in Hz, so existing
  `.cct` files load and save unchanged.
- Audio input disconnects now rebuild the audio handler automatically on all
  platforms: when SDL reports a removed or failed audio device (USB audio
  interfaces often take the output down with them), the tracker stops any
  active recording, disarms and re-enumerates capture inputs, re-arms the
  devices saved in settings, and reopens the output device. The helper box
  shows an animated "Input disconnected: Restarting audio handler" notice
  while the restart runs.
- Android audio input listing now shows only usable inputs: the always-present
  built-in microphone and connected USB audio interfaces (telephony, FM
  tuner, loopback and other virtual inputs are filtered out), and device
  names are resolved to human-readable product names instead of raw numeric
  ids. The numeric id is still used internally to open the device.
- Expanded the Sample Edit Slice row into three modes: **EQUAL** divides the
  Start/End window evenly, **AUTO** places slices on transients found by a
  spectral-flux detection (adjustable sensitivity, falls back to an even
  division on silence), and **LAZY** starts with one whole-window slice that
  grows by editing. Slice points are stored per instrument and saved in the
  project as `- Sample slice bounds:`.
- Added slice editing on the Slice row: navigate slices with EDIT + UP/DOWN,
  split the current slice at its midpoint with EDIT (tap), delete it with
  EDIT + OPT, and nudge its start frame with EDIT + LEFT/RIGHT (fine) or
  UP/DOWN (coarse); markers stay inside their own slice.
- Added the LAZY playback workflow: tap PLAY to toggle a full-sample preview
  that keeps running after the key is released, with a bright position marker
  on the waveform; every EDIT click while it plays drops a slice at the
  playback position (slices closer than 50 ms to an existing one are
  rejected). Song playback treats LAZY samples as unsliced.
- Added a save-destination dialog for sliced samples: SAVE TO SAMPLE writes
  the slice points into the WAV as cue chunks (visible as markers in DAWs),
  SAVE TO PROJECT keeps them in the project only, and a "Don't ask again in
  this project" checkbox stores the choice as `- Sample save choice:` in the
  .cct.
- Loading a WAV that contains cue chunks into an unsliced Sampler instrument
  now seeds AUTO slicing from the cue positions.
- Slice and Stretch are mutually exclusive: enabling one disables the other.
- Android now builds in two flavors. `store` keeps projects and samples private
  to the app (no storage permission). `direct`, for F-Droid and APK downloads,
  lets the user pick one workspace folder with the system folder picker (no
  broad storage permission): the engine's file calls are routed to that folder
  through the Storage Access Framework, while bundled banks and demo content
  stay in the app as a read-only overlay. **Settings > Working folder** changes
  the folder (optionally copying the files) or goes back to private storage.
- The file browser always offers `..` in empty or unreadable folders, and on
  Android stops at the user storage root.

## v0.1.0-prealpha.5 (October 3, 2026)

- Added a Mode row to the Scale screen with a second mode, Note Lock:
  notes typed into phrases are snapped to the nearest note of the picked
  scale (EDIT + RIGHT/UP step up, other edits snap down), while notes
  already stored stay intact when the scale changes. SCL FX is a
  Quantizer-mode command and is ignored while Note Lock is active; chord
  quantization via CRD still applies in both modes.
- Added pattern fill and randomize for the phrase selection's note column:
  OPT + LEFT cycles eight fixed 16-step rhythm patterns (aligned to absolute
  phrase rows, so partial selections only receive the steps inside them),
  OPT + RIGHT applies randomized fills of 3-8 notes with 7 and 8 less
  probable, cycling indefinitely while OPT is held; every press erases the
  selection's notes first, the step after the last pattern erases only
  before the pattern cycle restarts, releasing OPT resets it, and placed
  notes carry the last used instrument.
- Added mutate for the phrase selection's note column (OPT + UP): every
  press shifts 1-3 of the placed notes by a random amount within an
  octave, weighted toward small shifts; Note Lock snaps the results back
  into the scale (sliced Sampler instruments stay chromatic), nothing is
  erased, the 8th press restores the original notes and the cycle
  restarts, and releasing OPT resets it.
- Added slice spread for the phrase selection's note column (OPT + DOWN):
  the placed notes of every sliced Sampler instrument become a chromatic
  run - the instrument's first note keeps its value and each following
  note rises one semitone above the previous one - with several sliced
  instruments spreading independently, notes on non-sliced instruments
  untouched and no scale snapping applied; the last note the spread writes
  becomes the last note used in note input.
- Added random arp for the phrase selection's note column (OPT + DOWN
  when the selection holds no sliced-instrument note): a random chord
  from the CRD palette - sized so selections of 1-3 notes don't repeat
  it - with its root on a random note of the project scale inside the
  selection's register (any chromatic note on tracks the scale doesn't
  apply to), spread across the placed notes randomized, up, down and
  up+down on consecutive presses; the 5th press restores the original
  notes, the next press picks a fresh chord, the chord name shows in the
  status bar and releasing OPT resets the process. Selections mixing
  sliced and non-sliced instruments spread the slices on the first press
  and hand the remaining notes to the arp from the second press on.
- Expanded the PCM Sample screen into a sample editor: the waveform zooms
  in around the Start/End marker while fine-adjusting and returns to the
  full view on coarse steps.
- Added an independent processing selection (Sel.S/Sel.E) in absolute
  frames with zoom-aware handles, tap-to-copy from the playback markers
  and one-key clear.
- Added destructive process operations — Crop, Normalize, Delete, Silence,
  Fade In, Fade Out — with a one-level toggle undo, running with the audio
  callback suspended.
- Added Save (overwrite with confirm), Save As (name + folder browser) and
  Rename flows backed by a new 16-bit PCM WAV writer, plus a `*` marker
  when the sample in RAM differs from the file on disk.
- Added end-to-end engine tests for the editor workflows and a 32 MB
  large-sample stress case (392 test cases total).
- Compressed the Sample Edit screen into five rows (Region, Select, Slice,
  Process, File) with a taller waveform: the zoom readout and the frame
  count in the format line are gone, Region/Select show START and END
  values side by side, process operations use their full names, and the
  File row cycles Save/Save As with a single GO (Rename removed).
- Rebound the Region and Select rows: Region now owns the playback
  Start/End markers and Select is the processing selection only, and the
  rows swapped places so playback boundaries sit on top.
- Fixed the waveform zoom to a constant one-second window on fine
  adjustments instead of one eighth of the sample; samples that fit inside
  the window keep the full 1:1 view and coarse steps still return to it.
- Made the fine-adjust zoom transient: the waveform zooms in while EDIT is
  held and returns to the full 1:1 view when EDIT is released.
- Stepped the fine adjustment on the Region row by 1 marker unit and on
  the Select row by 15 frames.
- Reset the playback Region to the full sample when a new WAV is loaded
  into a Sampler instrument.
- Seeded the processing selection with the playback Region span when the
  Sample Edit screen is entered - the whole sample with the default
  markers - so process operations act on the region out of the box.
- Added the Reverse process operation, which plays the selected region
  backwards in place (stereo image preserved, length and markers
  unchanged).
- The Sampler instrument (renamed from PCM Sample) now loads 24-bit PCM
  WAV files in addition to 8-bit and 16-bit, and sits at the top of the
  SAMPLE category in the instrument type picker.
- Fixed a build failure on non-ARM hosts: the vendored stmlib dsp header
  selected ARM `vsqrt` inline assembly whenever `TEST` was undefined;
  the guards are now architecture-aware (398 test cases total).

## v0.1.0-prealpha.4 (August 17, 2026)

- Added PCM Sample speed control and one-shot, looping and ping-pong playback.
- Added sample time-stretch and per-track auto-mix controls.
- Refined the shared instrument layout and envelope display.
- Centralized synth model labels and the shared filter/ADSR instrument panel.
- Regenerated the browser bundle for the current tracker sources.

## v0.1.0-prealpha.3 (August 13, 2026)

- Added a continuous `00`–`FF` envelope Shape control, shared by Sample,
  Braids and Plaits voices: logarithmic through linear to exponential.
- Unified tracker RET and KIL note events across AY, Sample, Braids, Plaits
  and Plaits-Alt voices.
- Added live waveform activity displays for Sample, Braids, Plaits and
  Plaits-Alt tracks, with an envelope-level guide.
- Kept Filter, Slope, Cutoff and Resonance grouped in the instrument UI;
  corrected the Project and Settings screen-map indicators.
- Updated the PortMaster package metadata, cover reference and credits.

## v0.1.0-prealpha.1 (August 9, 2026)

- Added the 47 accessible Mutable Instruments Braids models as one instrument type.
- Added one monophonic Braids voice per tracker track with AY/Braids mixing.
- Added 12/24 dB low-pass, band-pass and high-pass filtering plus audio-rate ADSR.
- Added Braids modulation destinations, instrument editing and project persistence.
- Added a native MSYS2 Windows build at 96 kHz and automated Braids integration tests.
- Added a Docker-free WSL2 ARM64 build and PortMaster package for the RG353V.
- Added the `MSCPIT` mixer navigation, fixed its startup crash and added an audio CPU meter.
- Renamed the native project format to `.cct` and the application to ChooChooTracker.
- Added a clean PCM16 mono/stereo Sample instrument with pitch, start/end, volume, ADSR and 12/24 dB LP/BP/HP filtering.
- Added instrument-aware Braids and Sample FX in the existing FX lanes.
- Fixed default linear-pitch initialization and Braids' non-linear octave offset.
- Added PCM8 WAV loading and longer Sample import error messages.
- Skipped unused AY renderers on empty, Braids and Sample tracks.
- Added all 24 Mutable Instruments Plaits engines with Main/Aux blend, filtering, ADSR, modulation, project persistence and instrument-aware FX.
- Added per-track Reverb and Delay sends, a shared Clouds Reverb, and a tick-synchronized filtered ping-pong delay.
- Added `PRO` probability, `MOD` iteration conditions and persistent per-track `SPD` ratios.
- Added Reverb and Delay sub-screen indicators around Mixer in the screen map.
- Added an English ChooChooTracker user manual based on the local ChipNomad and Mutable documentation.
- Renamed the settings label to AY Sample dithering to make its scope explicit.
- Fixed Plaits retriggering on consecutive notes and made VCA envelope retriggers continue from the current level to prevent clicks.

## v1.0.4 (July 12, 2026)

- The all-new modulation system similar to M8 tracker. Use 4 sources to modulate different values.
  - 3 modulation types:
    - ADSR — attack-decay-sustain-release
    - AHD — attack-hold-decay
    - LFO with 10 types: Triangle, Sine, Unipolar Triangle, Unipolar Sine, Ramp Down, Ramp Up, Exp Down, Exp Up, Square, Random
- AY Plus Instrument. It uses synth-like approach to AY with using the oscillator concept.
  - Tone, Noise, and Envelope oscillators
  - Software oscillator with multiple types:
    - Pulse — software square wave with pulse width control (16/256 steps)
    - Sync Tone — hard sync'ish effect for the Tone oscillator
    - Sync Envelope — hard sync for the Envelope oscillator
    - Wavetable — 32-step wavetables (up to 256 waves per project)
    - Tone FM — simple FM for the Tone oscillator
    - Envelope FM — simple FM for the Envelope oscillator
  - All software oscillators support simple FM
- AY Sample Instrument:
  - Load 8/16/24/32 mono/stereo WAVs of any lenth. They will be converted to 8-bit mono and truncated up to 16kb.
- New phrase/table FX commands to control new instruments and the modulation system
- New Wavetable screen (under the Table screen) to edit/load/save AY wavetables
  - Copy/paste wavetables same way as Instruments: **SHIFT**+**OPT** — Copy, **SHIFT**+**EDIT** — Paste
- VSL FX command — volume slide
- Mix Volume scaling was adjusted to make 100% a usable value (values over 65% could previously cause audible distortion)
- VGM Export
- 24TET (quarter-tone) linear pitch table added to the bundled content
- *FIX*: Automatic trimming of text fields to prevent accidental leading and trailing spaces
- *FIX*: Screen Map could disappear after visiting modal screens (character edit, FX selection, etc)
- *FIX*: Arpeggio settings (ARC FX) were not reset on loading a project
- *FIX*: Pitch tables with more than 127 notes worked incorrectly

## v1.0.0 (April 25, 2026)

- *PLATFORM*: Android (phones, tablets, handhelds), Miyoo Mini (Miyoo Ports)
- Press Opt+Left/Right at the Song screen to solo all tracks to the left/right
- Custom font loading
- FX implementation was re-built to match M8 and LSDj behavior
- Confirmation dialog before creating/loading a project is there are unsaved changes
- When entering a note with empty instrument, note preview looks up the instrument above in the track
- *FIX*: Division by zero in auto envelope logic
- *FIX*: You could open table FF for editing which led to unexpected behavior
- *FIX*: Env shape display was incorrect at the instrument screen
- *FIX*: Unexpected behavior when "cutting" values at screens other than Phrase and Table
- *FIX*: Phrase transpose was affecting notes playing from the previous phrase
- *FIX*: THO behavior in tables now match M8
- *FIX*: RET FX was stopping after a single row and didn't work in tables
- *FIX*: Changing vibrato speed over time caused weird phase issues
- *FIX*: Volume column in aux tables didn't work
- *FIX*: Random crash on project load and changing the number of chips
- *FIX*: Loading instruments didn't load the instrument table
- *FIX*: Loading color theme wasn't setting the theme name

## v0.1.0b (January 25, 2026)

- *PLATFORM*: Linux x86_64 package for Linux desktops and Steam Deck
- *BREAKING CHANGE*: PIT now sets offset in semitones. New FIN command sets fine pitch offset
- Vortex Tracker 2 tracks (.vt2) import (by [Pator](https://github.com/paator))
- Gamepad support for desktop builds
- Support QWERTZ and other keyboard layouts for desktop builds (by [koppi](https://github.com/koppi))
- User-definable key mapping with up to 3 physical buttons for each of 8 logical buttons
- Support for 2x and 3x AY/YM chips
- Linear pitch option (pitch tables are defined in cents)
- SNG FX to jump between song positions
- HOP FX now supports conditional loops both in Tables and Phrases
- ARP should work with octaves of any size, not just 12 notes
- Schematic waveform display
- Loop selection: select a range at Phrase, Chain, or Song screens and playback will loop over this range
- Mixer controls in AY instrument screen (tone on/off, noise on/off, env shape)
- LSDJ-style paired rows edit in Groove screen for easier swing creation (by [laamaa](https://github.com/laamaa))
- Triple-tap B on a chain at Song screen to highlight it (useful to visualize song structure)
- Mute/solo tracks (B + Select/Start on Song screen. Release B first to keep mute/solo)
- Clean up of unused instruments, unused/duplicate phrases and chains
- Chain and Phrase screens show asterisk next to chain/phrase number if it's used elsewhere in the song
- B+A on an empty cell at the Song screen now moves the whole column up (same as in LSDJ and M8)
- Project and Instrument save functions now check for empty filename before saving
- AY/YM emulator filter quality setting (lower quality - lower CPU load)
- Looping cursor in the file browser
- Color theme edit, load, and save
- Stems export and starting row for export
- *FIX*: Chip settings were not initialized when loading a project
- *FIX*: UI was monochrome in RG35xx build
- *FIX*: All saved values are correctly reset on loading or creating a new project now
- *FIX*: Multi edit bug on FX columns in phrases and tables
- *FIX*: Project title is lost when you load a project with an empty author
- *FIX*: Chain deep clone created one more copy of a chain

## v0.0.3a (November 22, 2025)

- *PLATFORM*: proper macOS app bundle with the icon
- Added support for different screen resolutions (bonus: Mac Retina display support)
- New font and a convenient bitmap font generator for all screen resolutions from TTF fonts
- Copy/cut/paste functionality on Song, Chain, Phrase, Table screens
- Deep cloning chains (clones both chain and phrases in the chain)
- Edit multiple values in selection mode on Song, Chain, Phrase, Table screens
- Copy/paste instruments
- Save/load instruments
- Vortex Tracker 2 instruments (.vts) import (by [Pator](https://github.com/paator))
- Instrument pool screen with instrument reordering functionality
- Instrument preview on Instrument and Instrument Pool screens (A + Start)
- Additional FX help on FX selection screen
- New TXH effect: same as THO, but for aux table. THO now jumps in the instrument table only.
- Special case for TIC: when TIC is on the last row in the table, it sets the column speed on table start
- Special case for NOA: when NOA value is FF, it stops noise period output in the track/instrument. Convenient for resolving noise period conflicts
- Improved logic for finding next empty chain/phrase - looking for item not yet referenced in the project
- Settings screen with two functions: AY phasing conflict highlight, and Quit button
- Lowercase character entry in all text fields
- Create folder function in the file browser
- Show BPM for tick rate (only for default groove with 6 ticks per phrase row)
- 0.75MHz AY/YM clock option
- Export to WAV and PSG (AY register dump) formats
- *FIX*: Crash on deleting a chain under the playhead during playback
- *FIX*: OFF in note field stopped active track FX
- *FIX*: Playback now stops on project load and song position is reset to start
- *FIX*: Cursor could be drawn incorrectly at some screens
- *FIX*: Chain transpose column color could be wrong
- *FIX*: GGR command was working incorrectly

## v0.0.2a (October 11, 2025)

- *PLATFORM*: PortMaster build
- Project settings screen
- AY/YM chip settings
- Project save/load
- Pitch table save/load
- ARP and ARC effects for arpeggio (by [laamaa](https://github.com/laamaa))
- *FIX*: Random crash on app startup because of audio callback race condition (by [Alexander Kovalenko](https://github.com/alexanderk23))
- *FIX*: Random loss of instrument and volume values in Phrase editor
- *FIX*: App crash when deleting a chain or a phrase under playhead during playback
- *FIX*: Instruments of NONE type now don't output any sound
- *FIX*: PVB started from the lowest pitch offset instead of zero

## v0.0.1a (May 8, 2025)

- *PLATFORM*: pre-2024 Anbernic RG35xx with GarlicOS 1, Windows, macOS
- Core editing functionality
- Project auto save/load
