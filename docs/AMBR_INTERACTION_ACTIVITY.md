# Interaction Activity i AMBR

## Användning i Preview 24

**Låt ett spår skapa utrymme för ett annat.** Välj mottagaren T2 i **Mixer → Track FX**, öppna **Interaction**, tryck på källan T1 och välj **Activity**. T1 fortsätter som vanligt. När T1 spelar tätt kan svagare slag på T2 vila. När T1 tystnar kommer fler av T2:s slag tillbaka. Tidigare toner kan klinga vidare. Alla noter ligger kvar i Phrase.

- Börja med två eller fler korta samplingar eller chops i mottagarens fras. Samma instrument går bra. Använd eget instrumentnummer och Volume på varje rad, Speed 100 %, Loop av och inga andra effekter på raderna. Kontrollera även vilka steg Cycle når.
- Prova **Thinning 80 %** och **Recovery 2 beats**. Thinning anger hur starkt källan påverkar mottagaren. Antalet vilande slag varierar. Längre Recovery ger ett längre minne av källans anslag. **Last hit** visar Played eller Rest för det senaste beslutet. En ensam spelbar rad får alltid spela. Då visas Need 2 hits.
- Jämför med **Bypass** eller växla till **Velocity** för att höra samma påverkan som sänkt nivå. **Cancel** lämnar inställningarna som de var. **Apply** bekräftar ändringen och **Source Off → Apply** kopplar bort den.
- Använd **Save As** för en egen kopia. Projekt med Interaction Activity sparas i CCT 29. Enbart Velocity behåller CCT 28. Uppspelningsminnet börjar om vid ny start.

Se [motorbeslut](../ARCHITECTURE.md), [telefonprov och resultat](../TESTING.md) och [begränsningar](../KNOWN_ISSUES.md). Nedan följer den ursprungliga studien av Preview 23. Dess förslag och öppna frågor avser läget före implementationen.

---

**Teknisk förstudie på High · Underlag för beslut efter Preview 23**

[Öppna den tysta modellen](../tools/ambr_interaction_activity/model.html) genom att hämta HTML-filen och öppna den i en webbläsare. Modellen använder inga ljudfiler. Activity mellan spår finns ännu bara i försöket. Appen och dess projektformat är oförändrade.

## Rekommendation

**Prova att låta ett spår skapa utrymme i ett annat genom att låta svaga slag vila först.** Behåll Velocity som förval. Erbjud Activity som ett alternativ i samma Interaction-vy, med samma källa och återhämtning. Börja med en liten prototyp i sequencern som kan bevisa att vilan fungerar. Vänta med en ny APK tills det provet klarar kraven nedan.

En tät kick på T1 kan lämna färre slag åt percussion på T2. När kicken vilar får fler av de redan skrivna slagen plats igen. Den enskilda noten ligger kvar i Phrase. Ett tidigare ljud på T2 kan fortsätta klinga över en vila. Så fort ett nytt slag verkligen spelas gäller den vanliga monofona uppspelningen.

Störst nytta finns när källan ändras under låten, exempelvis när Evolve låter flera kickar vila, när en Chain byter fras eller när Cycle och Drift får spåren att mötas på olika sätt. Vid identiska upprepningar och en känd rytm kan direkt redigering i Phrase vara enklare. En mottagare med ett enda spelbart slag får ingen gallring med förslaget.

## Prova på en minut

1. Börja med **4** anslag på T1, **80 %** gallring och **2 beats** återhämtning. T2 har åtta lika starka möjliga slag. Fyra spelas.
2. Välj **0** på T1. Alla åtta spelas. Välj **8**. Tre spelas i det här provet.
3. Välj **4** igen. Öppna **Prova Drift och betoningar** och ändra till **Precis före T1**. T2:s andra slag kommer tillbaka. När slagen börjar samtidigt hinner den andra signalen på T1 påverka beslutet.
4. Välj **Samtidigt** och **Svagt först**. Nu får de starkare slagen företräde. Prova **Jämför tre metoder** och återställ sedan exemplet.

Detta är fristående beräkningar som börjar med tomt minne varje gång du ändrar ett val. Förslaget i en framtida app ska behålla det pågående minnet under justering.

## Vilket problem löser det?

| Val | Vad styr förändringen? | Vad händer? |
|---|---|---|
| Evolve → Activity | Frasens egen utveckling över tid | Utvalda slag kan vila och komma tillbaka. Finns i dag. |
| Interaction → Velocity | Nyligen spelade slag på ett annat spår | Ett nytt slag får lägre nivå. Finns i Preview 23. |
| Interaction → Activity | Samma källa och samma minne | Ett nytt slag spelas med sin egen nivå eller får vila. Förslag. |

Jag skulle börja med **ett läge per mottagare**. När användaren vill kombinera förloppen går det redan att använda frasens Evolve tillsammans med Interaction. Att blanda två olika effekter från samma länk kräver fler val och gör det svårare att höra varför ett slag har försvunnit.

## Föreslaget arbetsflöde

Välj mottagaren i **Mixer → Track FX → Interaction** och tryck på källspåret. Använd det lediga utrymmet i [InteractionEditor](../tracker/src/touch_interaction.inc) för **Velocity / Activity** direkt efter källvalet. Placera första reglaget på den nu lediga raden 7. Ett tryck växlar läge.

- **Thinning** ersätter Max reduction i Activity. Börja vid 60 % för en ny koppling. Mer åt höger låter fler slag vila. Vid 0 % spelas alla slag som annars skulle ha spelats.
- **Recovery** behåller 0,25, 0,5, 1, 2 eller 4 beats. Börja med 2 beats.
- **Last hit** visar **Played**, **Rest** eller ett streck före första beslutet. Visa **Need 2 hits** på den befintliga hjälpraden när frasen saknar tillräckligt många användbara slag. Mottagarens egen Evolve-vila ska aldrig rapporteras som en ny Interaction-vila.
- Behåll **Bypass**, **Cancel**, **Apply**, **Source Off**, Undo och Redo. Behåll riktningen T1 → T2 och båda effektplatserna. Inga nya reglage i Phrase.

En procent anger hur känsligt spåret reagerar. Användaren kan även skriva en accent med ett högre Volume-värde. Ett konstant procenttal ger olika många vilor beroende på källans rytm, återhämtningen och var accenterna ligger.

## Jämförelse av tre metoder

I kontrollprovet har T2 åtta tillfällen med en fjärdedels beat mellan varje. T1 har styrka 100 av 127 och börjar samtidigt, först på de angivna platserna och vilar sedan. Gallring är 80 %, Recovery 2 beats. Varje försök börjar utvilat. Siffrorna anger hur många slag som **spelas** på T2.

| Anslag på T1 | Prioritet | Fast gräns | Löpande summa |
|---|---:|---:|---:|
| 0 | 8 | 8 | 8 |
| 1 | 7 | 8 | 7 |
| 4 | 4 | 5 | 5 |
| 8 | 3 | 2 | 4 |

**Prioritet.** Låt svaga slag vila först. Vid lika styrka sprider befintliga Evolve ut vilorna genom att vända ordningsnumrets bitar. Vid fyra anslag på T1 spelar T2 på plats 1, 3, 5 och 7. Ett viktigt slag kan behålla sin plats även när källan är tät. Nackdelen är att en jämn fras kan få ett regelbundet, förutsägbart resultat.

**Fast gräns.** Låt ett slag vila när påverkan når 50 %. Denna metod är lätt att förklara men har ett långt område där inget händer. Vid maximal styrka kan ett helt spår tystna.

**Löpande summa.** Lägg ihop påverkan vid varje möjligt slag. Vid 100 % vilar ett slag och överskottet följer med tills minnet har återhämtat sig. Metoden kan ge variation mellan varv men kan även välja bort den starkaste accenten. Den kräver ytterligare tillstånd vid Cancel, hopp och export.

I 2 700 systematiska fall försvann hela gruppen 18 gånger med fast gräns och aldrig med de två andra metoderna. Bland 1 620 fall med både källa och reglage över noll spelades alla åtta slag i 573 fall med prioritet, 1 251 med fast gräns och 714 med löpande summa. Testfallen är jämnt uppräknade kombinationer. De anger ingen sannolikhet för en verklig låt. Att varje slag passerar kan vara rätt vid låg känslighet.

## Beräkning och musikaliska gränser

Återanvänd [InteractionEngine](../chipnomad_lib/interaction.h) i Preview 23. Tid räknas i beats, inklusive del av tick. Varje mottagare har ett eget minne. Efter sista källslaget går minnet linjärt tillbaka till noll på den valda återhämtningstiden. Ett giltigt källslag tillför halva den lediga kapaciteten multiplicerad med anslagets styrka efter trim och Evolve, normaliserad till 0–1.

1. Vid mottagarens start är påverkan `d = minne × Thinning / 100`. Framtida källslag får aldrig räknas. Vid exakt samtidig start räknas källan först, även när den har högre spårnummer.
2. Ta fram en egen rangordning för mottagarens nåbara källrader med [EvolveGroup::rank](../chipnomad_lib/phrase_evolve.h). Använd radens sparade Volume. Skydda det högst rankade slaget. Undvik att räkna om ordningen efter varje tillfällig nivåändring.
3. För N möjliga anslag blir antalet vilande positioner vid just det beslutet `min(N − 1, avrunda(N × d))`. Testet rundar först påverkan till 0,01 procentenhet för att göra gränsfallen entydiga. Med färre än två anslag blir det ingen gallring.
4. Slaget får vila bara om dess rang ligger bland dessa positioner och inget skydd gäller. Nästa slag bedöms på nytt vid sin egen start. Det finns ingen förutbestämd kvot för hela varvet.

I kontrollprovet med fyra källslag når påverkan 61,8 % vid det fjärde slaget, 30,9 % ett beat senare och noll efter två beats utan fler källslag. När T1 tystnar återgår alltså möjligheten att spela. Ett redan passerat slag spelas aldrig i efterhand.

**Cycle och chops.** Räkna bara de rader som Cycle kan nå. Följ `Phrase::sourceStep` och den verkliga fasen över en Chain-gräns. Återanvänd `evolveStartEligible` för vanliga one-shots och en explicit Slice, även chop 128. Håll medlemslistan separat från frasens egen Evolve så att gamla projekt behåller sin rangordning. Antalet rader i en Phrase säger inget om antalet giltiga anslag.

**Undantag.** Begränsa första försöket till samma rena sampleanslag som Preview 23, med extra kontroll av att raden kan hoppas över säkert. Låt noter som levererar ärvt instrument eller nivå till nästa not passera. Kontrollera även att ett ärvt Slice-val eller en aktiv Table inte skulle förändras. Undanta MIDI, ackord, lager, stretch, loopar, andra radkommandon och osäkra övergångar. Låt användaren få ordinarie uppspelning när säkerheten inte kan avgöras.

## När Evolve och Activity möts

I ett verkligt prov med Evolve-funktionerna hade två lika starka rader Velocity 75, Activity 50 och Follow Velocity aktivt. Vid tick 96 lät Evolve första slaget vila. Den fristående prioriteringen ville samtidigt låta andra slaget vila. Utan ett gemensamt skydd återstod **noll av två**.

**Föreslagen regel.** Respektera alltid vila från Evolve och sparade vilor. När mottagarens egen Evolve Activity kan gallra, skydda det första faktiskt spelbara anslaget i varje fraspassage. Gör detta efter Evolve. Ett överhoppat slag får aldrig återuppstå. Källans minne fortsätter över frasgränser. Endast skyddet för första slaget börjar om. Vid Cycle Continue ska skyddet följa passagen och den verkliga startfasen.

Testet räknade även igenom 16 533 kombinationer av överlevande slag, styrkor och gallring för grupper med två till åtta slag. Alla hade minst ett slag kvar före Interaction. Utan skydd försvann hela gruppen i 2 970 fall. Med skydd blev antalet noll. I ytterligare 2 419 fall behölls ett extra slag trots att ett annat redan hade klarat sig. Det är kostnaden för att kunna besluta i realtid utan kunskap om framtida Evolve-värden. Ett redan tomt urval ska förbli tomt. Skyddets verkliga återställning vid hopp och tidig läsning återstår att prova i sequencern.

## Vad händer precis vid Drift?

Vid 48 kHz motsvarar en ljudram cirka 0,021 ms. I exemplet med fyra anslag är påverkan vid andra tillfället 27,56 % om T2 kommer en ram före T1 och 48,21 % om de börjar exakt samtidigt. Det räcker för att slå om från **Played** till **Rest**. Prov med en ram efter ger samma beslut som samtidigt i det här exemplet.

Vid jämförelse av 900 grupper med exakt sammanfall ändrades minst ett av åtta beslut i 188 grupper när T2 flyttades en ram tidigare. En ram senare ändrade ingen grupp i denna provserie. Dessa tre lägen är statiska prov av gränsen. Ett kontinuerligt Drift-förlopp i appen har inte testats med det nya läget.

Jag rekommenderar samma regel för samtidighet som i Velocity i första försöket. Lyssna särskilt när ett slag pendlar över gränsen. Om det låter ryckigt, jämför med en kort gradvis ökning av källans bidrag i ett separat prov. Den skulle även minska verkan när slag börjar exakt ihop. Undvik en permanent inställning för denna avvägning.

## Det tekniska beslutet före en ny version

**Den avgörande frågan är när motorn kan avstå från att starta en not.** Analysen avser [Preview 23, aa5b7885](https://github.com/svensalih/Choochoo-Touch/tree/aa5b788563752b34c62b91d6121664e81436fd75).

- I [playback.cpp](../chipnomad_lib/playback.cpp) kan `readRowOrJump` låta en Evolve-not vila före `readPhraseRowDirect`. Här finns skyddet `suppliesNextHit` och hanteringen av tidigt lästa rader. Vid denna tidpunkt kan källspåret fortfarande vänta på sin tur. Slutlig fördröjning kan också justeras senare av `limitDrift`.
- Efter `readPhraseRowDirect` kan bland annat instrument, nivå, EQ och den spelande radens identitet ha ändrats. I [chipnomad_lib.cpp](../chipnomad_lib/chipnomad_lib.cpp) har `advancePlaybackFrame` redan hanterat sends och insertstarter när `updateSampleVoices` samlar alla anslag. Där avgörs dagens Velocity-påverkan. Age kan också ha registrerat det nya slaget när `interaction.finish` körs.
- I [SampleVoice::noteOn](../chipnomad_lib/synth/sample_voice.cpp) startas rösten om även vid noll förstärkning. Provet bytte från chop 1 till 128 med noll i väntande förstärkning. Läspositionen flyttades till ram 130 048 och Age bytte region till 128. En sådan start kan kapa en klingande ton.

### Förslag till avgränsat motorprov

1. **Förbered start och skilj ut beslutet om vila.** Börja med två spår, enkla engångsljud och en enda start per spår och tick. Använd en gemensam, sidoeffektsfri beräkning av de slutliga startpositionerna och källans styrka. Ta hänsyn till sparad trim, Activity, Evolve Velocity, Swing, Microtiming och Drift. En tillfällig beräkning av Drift får arbeta på en kopia av de berörda fälten. Undvik en andra körning av trackerkommandon, slumpval och klockor.
2. **Avgör i ordning efter ljudram.** Vid lika tid gäller källa först. Tidigare mål ser bara äldre minne. Utgå från spelbara starter, inklusive källans Evolve-vila och mute. Använd samma tidsbeslut vid faktisk start. Räkna varje källa en gång även när flera mottagare följer den. Varje mottagare återhämtar sig i sin egen takt.
3. **Förbruka raden utan att trigga.** Hoppa över innan `readPhraseRowDirect` gör ändringar. Behåll befintlig röst, liveStep, Age-region och insertläge. Reserverade tidiga vilor måste märkas med rätt Song- och Chain-position så att de inte triggar en gång till. Klocka, Evolve-tid och tidsbaserad återhämtning fortsätter. Hits-baserad Age får ingen ny träff.
4. **Jämför plan och utfall i testbygget.** Logga avvikelser mellan planerad källa och det anslag som sedan passerar `interactionHit`. Verifiera särskilt sena starter, Evolve vid frasbyte, förskjutning över en tickgräns, stopp och avbruten start. Vid osäkerhet ska mottagarens slag passera. Om modellen kräver att hela sequencern körs dubbelt, avbryt och ompröva innan permanent integration.

En enklare lösning skulle använda enbart avslutade tick. Då försvinner den omedelbara reaktionen på samtidiga slag och även på en källa som hann börja tidigare under samma tick. Vid 80 BPM rymmer en tick 31,25 ms. Att bara ändra spårordningen riskerar andra spårs trackerkommandon. Båda alternativen har nackdelar för det befintliga arbetsflödet.

### Minne, förlyssning och projekt

- Förbered ordningen när en fras eller ett berört instrument ändras. Återanvänd samma ordning för flera spår som spelar samma Phrase. En rang per rad och en räknare per fras kostar teoretiskt 132 096 byte för 1 024 fraser med 128 rader. Detta avser en tabell före eventuella kopior. Jämför med en mindre tabell för aktiva fraser. Ingen allokering, låsning eller ny sortering per anslag i ljudtråden.
- Låt sparade inställningar och utkast följa samma källa var för sig. Bypass ska behålla det förflutna källförloppet. Cancel återgår till sparade beslut framåt. Redan spelade slag, uteblivna starter, klingande ljud och den Age-historik som faktiskt uppstått kan inte ångras genom att återställa länken. Detta behöver ett eget prov när mottagaren använder Age. Apply ska vara ett Undo-steg.
- Behåll reglerna i [GrooveSettings](../chipnomad_lib/project.h). En källa per mottagare, flera mottagare per källa, inga kedjor eller cirklar. Drift Link förblir oberoende. Mute av källan stoppar bidrag, en neddragen mixerkanal gör det inte. Bevara källans tidsinformation vid [separat WAV-export](../chipnomad_lib/export/export_wav.cpp).
- Om försöket lyckas kan InteractionLink få ett lägesfält med Velocity som nollvärde. Uppdatera jämförelse, [packat utkast och Apply](../chipnomad_lib/interaction.h), återkopplingen till pekvyn och [projektläsaren](../chipnomad_lib/project_io.cpp) tillsammans. Ge spelat och vilande slag ett eget statusfält. Last hit i Velocity har redan en betydelse för varje visat procentvärde.
- Behåll CCT 28 för rena Velocity-projekt. Använd ett nytt format endast när Activity sparas, preliminärt CCT 29 om numret är ledigt. Äldre projekt ska öppnas med oförändrad uppspelning. Avvisa okända lägen och felaktiga länkar utan att ersätta det öppna projektet. Frysta Evolve-lägen och Save as Phrase ska fortsätta gälla själva frasen. Fånga hela samspelet med spårinspelning.

## Verifierat och kvar att prova

**Utfört på Linux.** [Kontrollprogrammet](../tools/ambr_interaction_activity/probe.cpp) använder verkliga InteractionEngine, EvolveGroup, chopval och SampleVoice från Preview 23. Det testar styrvärden utan att rendera ljud. Själva beslutet om Interaction-vila och skyddet finns bara i försöket. Gränssnittet för jämförelsen är en separat HTML-modell.

- 6 720 fall täckte alla 56 ordnade spårpar, båda läsordningarna, fyra ticklängder, fem återhämtningstider och tre startlägen. Provet kontrollerade även halv styrka från källan.
- 2 501 568 kontroller av enskilda positioner täckte 1–128 anslag, tre styrkeprofiler och 101 nivåer av påverkan. Testet jämförde avrundningen med Evolve. Det första provet missade ett slag vid avrundning. Exempelvis blir 29 % av 50 i binära flyttal strax under 14,5. Efter justering stämde alla heltalsprocent.
- Chop 1–128 gick att identifiera med både 48 och 108 noter i tonhöjdstabellen. Cycle 5, fortsatt fas, en sparad vila, Bypass, Cancel och nollställning provades separat. En simulerad skyddsflagga testades för ärvda värden. Den verkliga integrationen av detta skydd återstår.
- [Jämförelsen](../tools/ambr_interaction_activity/check.mjs) gav samma beslut i HTML och C++ för samtliga tre metoder i 2 700 fall med tolv avläsningar vardera. Modellen visar de första åtta. De sista fyra följer återhämtningen. Reglage, pekval, återställning och bredderna 320, 360, 412, 591 och 768 CSS-pixlar kontrollerades i Chromium.
- **116 av 116 utvalda befintliga tester** godkändes med 406 060 kontroller. Övriga 1 524 fall ingick inte. Det verifierar utgångsläget i Preview 23. Den nya funktionen har inte byggts in i uppspelningen.

Kör från projektroten med C++17 och Node för HTML-jämförelsen.

```bash
bash tools/ambr_interaction_activity/run.sh
bash tools/ambr_interaction_activity/run.sh --matrix | node tools/ambr_interaction_activity/check.mjs
```

Urvalet efter Linux-bygget kördes från tracker med `run_tests -tc='*Interaction*,*Evolve*,*Drift*,*sample age*,*Sidechain*,*Chop 128*,*track bounce*'`.

## Beslut inför ett eventuellt Preview 24

**Rekommenderad nivå för motorprovet är Extra High.** Det berör när en spelad rad får förändra ljudmotorn. Prova detta innan menyer och filformat ändras. Kräv följande resultat för att gå vidare.

- [ ] En vilande rad låter som en tom rad även med lång svans, Age, EQ och pågående inserts. Ingen ny start eller ändring av ärvda värden.
- [ ] Samma beslut med omvända spår, flera mottagare, olika buffertar och start en ram före, samtidigt respektive en ram efter. En avbruten start ger inget bidrag.
- [ ] Evolve kan lämna ett enda slag kvar utan att Interaction tar bort det. Ett tomt urval förblir tomt. Kontrollera även Cycle Continue, olika fraslängder, tidiga starter och Chain-byte.
- [ ] Avstängt läge och befintlig Velocity ger oförändrad ljudutdata. Testa Apply, Cancel, ångra, stopp, omstart, spårinspelning, separat WAV och sparning innan en APK distribueras.
- [ ] Jämför en jämn och en varierande källa på telefon med egna samplingar. Bedöm om svaga slag får ge plats, om accenterna känns naturliga och om övergången vid Drift är för abrupt. Mät ljudavbrott och CPU-belastning på flera spår.

Ingen Android-emulator, telefon eller lyssning med den föreslagna funktionen ingick i förstudien. Fortsätt bara om lyssningsprovet visar en musikalisk vinst och arbetsflödet förblir enkelt.
