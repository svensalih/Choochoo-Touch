# Evolve Sample Start · Teknisk förstudie

Granskad version [AMBR 0.3.0 Preview 18](https://github.com/svensalih/Choochoo-Touch/tree/db1f00b7c3e5b8415361d613fcdbd71102490832). Förstudien består av en kodgranskning, ett fristående [C++-prov](../tools/ambr_sample_start/probe.cpp) och en [tyst modell för webbläsaren](../tools/ambr_sample_start/model.html). Appen och projektformatet är oförändrade.

## Rekommendation

**Prova ett enda reglage i Phrase → Menu → Evolve.** Låt Sample Start ange hur långt in i en sampling eller chop ett valt anslag som mest får börja. Behåll Duration, Recovery och Freeze. Börja med Off i både nya och äldre projekt. Ett lämpligt första lyssningsprov är 10 ms över fyra takter med fyra takters återgång.

En trumma har ofta en kort, skarp början. Om flera anslag använder samma ljud kan ett slag få behålla hela sin början medan de andra får mindre av den. **Timing** flyttar tidpunkten då rösten startar. **Sample Start** flyttar läspositionen i ljudet vid samma tidpunkt. Om början innehåller tystnad kan en senare läsposition göra att ljudet upplevs tidigare. Om all energi finns i början kan slaget bli nästan ohörbart. Det behöver bedömas med egna samplingar.

### Så skulle det kännas i Phrase

Markera de slag som får förändras. Lämna det viktigaste slaget utanför markeringen. Välj Sample Start i Evolve och dra i reglaget under uppspelning. Varje nytt anslag får en egen förflyttning. Ett pågående ljud ska få klinga färdigt utan att läspositionen hoppar. Återgången följer samma väg tillbaka.

| Tid från start | Valt slag A | Valt slag B | Skyddat slag |
| --- | ---: | ---: | ---: |
| 0 takter | 0 ms | 0 ms | 0 ms |
| 2 takter | 10 ms | 2,5 ms | 0 ms |
| 4 takter | 20 ms | 5 ms | 0 ms |
| 6 takter | 10 ms | 2,5 ms | 0 ms |
| 8 takter | 0 ms | 0 ms | 0 ms |

Exemplet använder en 80 ms lång chop, ett tak på 20 ms och två fasta vikter på 100 % respektive 25 %. Tabellen visar läget vid givna tidpunkter. Varje slag läser sitt värde när det faktiskt triggas. Öppna den fristående modellen och dra i Förlopp för att följa förflyttningen.

## Vad Preview 18 gör i dag

1. [EvolveMemory](../chipnomad_lib/chipnomad_lib.cpp#L199) har redan en klocka per spår och fras. [Evolve](../chipnomad_lib/phrase_evolve.h#L17) räknar 96 transporttick per fyrslagstakt. Freeze använder den exakta tiden. En rad som återkommer via Cycle har samma källindex medan tiden fortsätter gå.
2. [sampleRegion](../chipnomad_lib/chipnomad_lib.cpp#L4213) väljer redan rätt chop efter slumpval, explicit Slice eller slutlig tonhöjd. [Transponering i Chain](../chipnomad_lib/playback.cpp#L1087) kan påverka tonhöjden när instrumentet tillåter det. Förutsätt aldrig att rånotens nummer ensamt räcker.
3. [SampleVoice::configure](../chipnomad_lib/synth/sample_voice.cpp#L353) fastställer fönstret för uppspelning. Sparade gränser har företräde. Äldre jämna indelningar beräknas i det trimmade området. [Exakt trimning](../chipnomad_lib/project_instruments.h#L532) kan anges i ljudramar. Slutgränsen är den första ramen utanför området.
4. [SampleVoice::noteOn](../chipnomad_lib/synth/sample_voice.cpp#L658) ställer läspositionen när anslaget börjar. Uppspelningen har redan en kort övergång på cirka 2 ms. [Drift kan skjuta upp ett anslag](../chipnomad_lib/chipnomad_lib.cpp#L3355) och låta föregående ljud fortsätta under väntetiden. Då finns det två olika tillstånd att hålla isär.
5. Befintliga SST och dess alias STA ändrar en startmarkör för hela ljudet. Ett steg på en sekund vid 44,1 kHz gav 172 ljudramar, cirka 3,9 ms. På tio sekunder blir motsvarande steg cirka 39 ms. I provet ändrade den markören heller inte början av en chop med sparade gränser. Därför bör Sample Start använda en lokal förflyttning i ljudramar. Alla tre FX-kolumner kan då behållas.

### Två fall som lätt missas

**Chop 109–128**

[Standardtabellen](../tracker/src/pitch_table_utils.cpp#L156) rymmer 108 noter. [writeChop](../tracker/src/touch_note.h#L65) använder kommandot SLI när en chop ligger ovanför notområdet. Efter byte till en lägre chop kan SLI med värdet 0 ligga kvar. [Evolves urval](../chipnomad_lib/phrase_evolve.h#L8) hoppar över rader med alla slags FX, inklusive dessa två fall. Det gäller vilka slag Evolve kan påverka. De höga chopnumren går fortfarande att välja och spela.

**Hastighet**

Kontrollen av stretch och hastighetsalgoritm i vanliga Evolve räcker inte för att avgöra om rösten läser ljudet på vanligt sätt. [Rösten](../chipnomad_lib/synth/sample_voice.cpp#L435) kan även använda granulär uppspelning när Speed skiljer sig från 100 %. Enbart en flytt av den vanliga läspositionen räcker då inte.

## Förslag till första försök

### Ett eget villkor för Start

- Behåll samma markering i Phrase. Låt Start godta vanliga framåtriktade engångsljud och chops med egen not, angivet instrument, volym över noll, giltiga ljuddata och normal Speed. Tillåt en enda SLI som väljer en giltig chop eller innehåller 0 på ett choppat instrument. Ändra aldrig själva FX-cellen under prövningen.
- Behåll den tidigare gruppen och inbördes ordningen för Velocity, Timing och Activity. Annars kan ett högt chopnummer ändra vilka andra slag som vilar i gamla projekt. Hantera även ett urval där **bara** Start är möjligt. Det kräver ändringar i [urval och utkast](../tracker/src/touch_batch.h#L24), [menyn](../tracker/src/touch_batch.inc#L104), räknaren, [radmarkeringarna](../tracker/src/touch_evolve_view.h) och [kopieringen](../chipnomad_lib/phrase_evolve.h#L176).
- Undanta tills vidare andra rad-FX, slumpmässig Slice, Tables, modulation, omvänd uppspelning, loopar, stretch, lager, ackord, MIDI och separat förhandslyssning. Kontrollera även den effektiva rösten vid anslaget, inklusive kvarvarande FX. Vid osäkerhet ska Start vara inaktivt för slaget. Behåll övriga funktioner på dessa rader.
- Ett vilande anslag ska inte starta en röst. Age ska få samma chopnummer och samma antal anslag som tidigare. Om en ny kopia har en vilande not ska dess sparade start kunna återfås när användaren väcker noten.

### Hur långt får ljudet flytta sig?

Föreslagen skala är **Off och 1–50 ms av källjudet**, räknat från den redan trimmade början eller från vald chop. Vanlig kromatisk uppspelning och Pitch behåller sin tonhöjd. Sluttiden i källjudet ligger kvar, så mindre ljudmaterial återstår. Vid dubblerad uppspelningshastighet motsvarar 10 ms av källjudet cirka 5 ms av spelad tid.

Prova följande skydd. Hoppa över högst en fjärdedel av området och lämna minst 5 ms kvar om det finns så mycket ljud. Ljud på högst 5 ms behåller hela sin början. Gränserna är förslag för lyssning. De kan inte garantera ett hörbart slag.

| Områdets längd | Halvvägs | Vid full effekt | Återstår |
| ---: | ---: | ---: | ---: |
| 4 ms | 0 ms | 0 ms | 4 ms |
| 6 ms | 0,5 ms | 1 ms | 5 ms |
| 20 ms | 2,5 ms | 5 ms | 15 ms |
| 80 ms | 10 ms | 20 ms | 60 ms |
| 200 ms | 10 ms | 20 ms | 180 ms |

Modellvärden vid 48 kHz, reglaget på 20 ms, vikt 100 % och ingen tidigare sparad förflyttning. Begränsa **innan** rörelsen skalas med förloppet. För en 20 ms lång chop fortsätter rörelsen då från 2,5 till 5 ms under andra halvan. Begränsning först efter skalning skulle få rörelsen att stanna redan efter en fjärdedel av tiden.

### Beräkning och minne

1. Välj ett reproducerbart mål per markerad källrad. Ett ensamt slag får hela rörelsen. Vid flera slag kan ett få hela rörelsen, ett få 25 % och övriga få stabila mellanvärden från frasens seed och radnummer. Använd en separat nyckel för Start. Pröva först samma roller varje varv. Rör aldrig sequencerns slumpgenerator.
2. Läs samma tid som Evolve Velocity för det aktuella anslaget. Förbered värdet tillsammans med [stageEvolve](../chipnomad_lib/chipnomad_lib.cpp#L4244). Bind till den aktuella rösten och använd värdet en enda gång i noteOn efter att slutlig chop och fönster har bestämts. Konsumera eller rensa även vid avbrutet anslag, ogiltig röst, Stop, provlyssning och nytt instrument. Ett fördröjt anslag får inte ändra den utgående röstens position.
3. Låt N vara antalet ljudramar i det giltiga fönstret och R vara källans frekvens i Hz. Beräkna taket i ramar som det minsta av ⌊N/4⌋, ⌊R/20⌋ och max(0, N − ⌈R/200⌉). Skydda ogiltiga gränser och saknad frekvens före subtraktion. Använd 64-bitars mellanresultat. En stereoram räknas en gång.
4. Börja vid eventuell sparad förflyttning, begränsad till taket. Begränsa den nya rörelsen till återstående utrymme. Multiplicera med radens vikt och Evolves förlopp och avrunda till närmaste ram. Räkna från samma grundvärde vid varje anslag. Undvik arbete per ljudram, sökning efter nollgenomgång, nya lås och minnesallokering på ljudtråden.
5. Behåll rörelsen på vald sida om chopgränsen. Återanvänd befintlig övergång vid anslag och kontrollera klick innan ytterligare toning övervägs. En lång toning kan ta bort just den attack användaren vill höra.

## Freeze, Apply och Save as Phrase

| Val | Föreslaget resultat |
| --- | --- |
| Bypass | Hör grundfrasen inklusive redan sparade förflyttningar. Evolves klocka fortsätter. |
| Cancel | Återställ tidigare inställningar och urval. Nästa anslag använder dem. |
| Freeze | Håll Evolves exakta tidpunkt och använd samma mål vid varje upprepning. En redan klingande röst fortsätter. |
| Apply | Spara inställningen på originalfrasen, inklusive eventuell frysning. Alla referenser delar inställningen. |
| Save as Phrase | Spara den aktuella förflyttningen per not i en ny, redigerbar fras på aktuell Chain-rad. Bevara ljudfiler, instrument och chopgränser. |

För att **Save as Phrase** ska bli exakt behöver AMBR kunna avgöra vilken chop som spelas. [renderFrozenPhrase](../chipnomad_lib/phrase_evolve.h#L176) får i dag fras och utkast. Beräkningen behöver också ta hänsyn till den [aktuella Chain-raden](../tracker/src/touch_evolve_save.h#L8), inklusive transponering. Dela beräkningen av fönster mellan röst och kopiering. Om utfallet är tvetydigt ska kopieringen avbrytas med begriplig information, utan att förbruka en plats eller tappa utkastet. Testa detta även med stoppad transport.

[EvolveSettings och StepDynamics](../chipnomad_lib/project.h#L431) saknar fält för Start. Den föreslagna ändringen av projektformatet är CCT 26 för projekt som använder funktionen. Behåll lägsta möjliga äldre version för övriga projekt. Uppdatera versionskontroll, [läsning av notvärden](../chipnomad_lib/project_io.cpp#L784), [Evolve-inställningar](../chipnomad_lib/project_io.cpp#L1618), [val av format](../chipnomad_lib/project_io.cpp#L2296) och skrivning. En fras med enbart Start måste vara giltig, liksom en sparad kopia utan aktiv Evolve. Testa felaktiga fält och avbruten inläsning.

Spara förslagsvis det frysta resultatet som 0–50 000 mikrosekunder per not, relativt aktuell början. Beräkna alltid säkerhetsgränsen igen efter trimning, byte av chop eller nytt instrument. Behåll värdet vid kopiering och Undo. Rensa det när noten raderas. Erbjud återställning i befintlig stegredigering. Testa vad som händer vid ny not i samma cell och vid en andra generation av Save as Phrase.

På testdatorn upptar StepDynamics 6 byte, PhraseRow 38 byte och EvolveSettings 32 byte. Två extra byte per rad motsvarar 256 KiB för 1 024 × 128 rader per projektbild, före eventuell utfyllnad. Flera projektbilder kan finnas samtidigt. [Undo](../tracker/src/edit_history.cpp#L19) har en egen minnesbudget och sparar hela fraser. Mät verklig strukturstorlek, antal Undo-steg och minnesåtgång på ARM64 innan beslut.

## Förslag till pekgränssnitt

Behåll ett enda nytt reglage i den befintliga Evolve-vyn. Prova **Sample Start** direkt efter Now/Peak. Samla förlopp och status i den befintliga rubrikytan så att Freeze, Apply och Save as Phrase ligger kvar. Bevara synlig varning för delad fras och ersatt urval. Testa kort tryck för **Skip the start of each hit** och vågrät dragning för värdet. Använd informationsraden tillfälligt för exempelvis **20 ms max, 5 ms here** när ett enda slag är valt och begränsat.

Behåll `x` för vila och `~` för ett förändrat slag. Markera en faktisk ändring av läspositionen först när minst en ljudram flyttas. När enbart Start kan användas på en del av markeringen behöver det framgå hur många slag som får Start. Låt Now/Peak fortsätta beskriva Activity. Inga nya flikar eller permanenta transportknappar behövs.

## Provresultat och begränsningar

På Linux från projektroten kan provet upprepas med `bash tools/ambr_sample_start/run.sh`. Det använder projektets riktiga SampleVoice, notval, urval, markörer och förloppsberäkning samt en separat modell av den föreslagna förflyttningen.

| Kontrollerat | Resultat |
| --- | --- |
| Notval i en fras med 128 möjliga chops | Alla 128 gick att välja. Med standardtabell accepterade dagens Evolve 108 av 128 i provet. Med en tabell på 48 noter accepterades 48 av 128. Det föreslagna Start-villkoret accepterade 128 av 128 i båda fallen med ledig FX-plats. |
| Verklig läsposition före rendering | En trimmad sampling och 1 008 chopområden stämde med respektive början och sista inkluderade ram. Testet använde 4, 8, 16, 32, 64 och 128 delar med sparade jämna, ojämna och äldre implicit jämna gränser. |
| Separat beräkningsmodell | 1 386 000 kombinationer godkändes vid 8, 22,05, 44,1, 48, 96 och 192 kHz. Kontrollerna omfattade bland annat mycket korta områden, befintlig förflyttning, stigande fas, speglad återgång, frysning och omvandling från ramar till mikrosekunder och tillbaka. |
| Avrundning | Första provet vid 22 050 Hz visade att 50 ms avrundat till 1 103 ramar överskrider 50 000 mikrosekunder. Modellen avrundar nu det hårda taket nedåt till 1 102 ramar. |
| Tidigare funktioner | 98 befintliga tester i Preview 18 godkändes lokalt med 380 724 kontroller. Urvalet täcker bland annat Evolve, Drift, SampleVoice och chopval. |
| Tyst visning | I Chromium kontrollerades 560 kombinationer på bredderna 320, 360, 412 och 768 pixlar. Markörerna följde den föreslagna modellen vid 48 kHz. |

Det fristående provet läser startpositioner utan att rendera ljud. Det prövar lagrade gränser, inte själva transientdetekteringen eller gesterna vid inspelning. Ingen modifierad spelmotor, ny projektfil, export med Start, emulator, fysisk telefon eller lyssning har verifierats. Adderad CPU-kostnad och risken för klick är fortfarande öppna frågor.

## Nästa beslut

1. **Lyssningsprototyp på Extra High efter klartecken.** Begränsa första försöket till förhandslyssning i en spelande fras med egna samplingar. Jämför Off, 5, 10 och 20 ms på kort slagverk och en längre chop. Håll Velocity, Timing, Activity, Drift och Age avstängda först. Växla Bypass vid samma nivå. Jämför även en fast förflyttning med den gradvisa.
2. **Krav före permanent införande.** Ljudet ska utvecklas användbart över flera varv och komma tillbaka. Avbryt eller minska området om det främst ger bortfall, klick eller kraftiga nivåskillnader. Testa tyst början, täta slag, sista chop, kort trimning och samma instrument på två spår. Kontrollera att Off ger exakt tidigare resultat.
3. **När lyssningsprovet är godkänt.** Verifiera Freeze och Save as Phrase mot samma läsposition i verklig uppspelning. Testa höga chopnummer, transponering, Cycle, delade fraser, fördröjd Drift, Age, byte av instrument, Undo, äldre projekt samt WAV och separata spår vid olika buffertstorlekar. Mät åtta samtidiga spår på telefon.

Ingen Preview 19 eller ändring av projektformatet har startats.
