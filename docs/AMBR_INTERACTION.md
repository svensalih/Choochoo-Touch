# Interaction i AMBR

## Användning i Preview 24

**Velocity** sänker nivån på kommande slag. **[Activity](AMBR_INTERACTION_ACTIVITY.md)** låter en del av slagen vila. Välj ett läge per mottagare direkt under Source Off. Enbart Velocity fungerar som i Preview 23. Börja med Save As när du vill prova Activity.

## Användning i Preview 23

Välj mottagarspår i **Mixer → Track FX → Interaction**. Tryck på ett annat spår under **Source for**. Ett streck visar ett otillgängligt val. Dra på **Max reduction** och **Recovery**. **Last hit 69 %** betyder att 69 % av mottagarens egen nivå blev kvar på det senaste giltiga anslaget. Med **Bypass** kan du jämföra i uppspelning. **Apply** bekräftar länken och **Cancel** lämnar utan att spara. **Source Off → Apply** kopplar loss spåret.

Börja med **Save As**. Projekt med länk använder CCT 28. Se [teknisk beskrivning](../ARCHITECTURE.md) och [telefonprov](../TESTING.md). Nedan följer den ursprungliga studien som låg till grund för implementationen.

---

**Teknisk förstudie på High · Preview 22 · Förslag till lyssningsprov**

[Prova den tysta modellen](../tools/ambr_interaction/model.html) genom att hämta HTML-filen och öppna den i en webbläsare. Varken appen, projektfilerna eller ljudmotorn har ändrats. Alla menyval för Interaction nedan är förslag.

## Rekommendation

**Låt ett spår minnas hur tätt och hur hårt ett annat spår har spelat.** Använd minnet till att dämpa nästa anslag på det mottagande spåret. När källspåret vilar återgår anslagen till sin egen styrka. Låt redan klingande ljud fortsätta.

En kick på T1 och en hi-hat på T2 visar nyttan. En enstaka kick lämnar mycket plats för hi-haten. Efter flera täta kickar blir hi-haten svagare. Om Evolve låter några kickar vila kommer hi-haten fram igen, utan att du behöver programmera motsvarande ändringar på T2.

Det här är mest användbart när källans rytm eller styrka varierar. En upprepad källa med samma styrka och längre tid mellan anslagen än Recovery ger samma reaktion varje gång. För exakt samma variation varje varv går det redan att redigera Volume i Phrase. För att trycka undan en lång ton som redan klingar passar ljudstyrd kompression bättre.

## Så skulle du använda det

1. Välj spåret du vill påverka, exempelvis **T2**, i **Mixer → Track FX**. Tryck på texten **Interaction**.
2. Välj **T1** som **Source**. Visa riktningen **T1 → T2** med eventuella korta spårnamn. Förlyssna direkt under uppspelning.
3. Dra på **Max reduction** och **Recovery**. Börja med 60 % och 2 beats. Prova 80 % för att lättare höra skillnaden.
4. **Bypass** ger en tillfällig jämförelse. **Apply** sparar kopplingen på T2. **Cancel** tar tillbaka tidigare inställningar. **Source Off → Apply** tar bort kopplingen.

Bara två reglage. En liten avläsning, exempelvis **Last hit 69 %**, visar andelen av senaste anslagets vanliga nivå. Ett streck visas innan något har spelats. Använd befintlig amberdesign och låt källvalet öppnas när man trycker på namnet. Välj bland spår med nummer och namn. Inga nya permanenta reglage i Phrase.

**Varför på mottagande spår?** Samma Phrase och samma instrument kan återanvändas på T2 och T3. På T2 kan ljudet ge plats åt kicken. På T3 kan det spela precis som vanligt. Kopplingen fortsätter över Song-, Chain- och Phrase-gränser. Byter du instrument på T2 reagerar nästa lämpliga anslag på samma sätt. Vill du skydda andra slag på T2 måste de i detta första förslag ligga på ett separat spår. Den begränsningen är värd att utvärdera innan vi inför urval per not.

**Varför Track FX?** Där finns redan val av spår, och rad 12 i den aktuella redigeraren är ledig. Använd den för en ingång till funktionen. Behåll båda effektplatserna. Interaction påverkar anslaget före effekterna. Drift Link behåller sin egen källa och uppgift.

## Hur mycket händer?

I räkneexemplet har T1 värdet 100 av 127, Max reduction är 80 % och Recovery är 2 beats. Vid 80 BPM är det 1,5 sekunder. Avståndet mellan källans anslag är en fjärdedels beat. Procenten avser en multiplikator på T2 efter dess egna anslagsändringar. Volymcellen ändras aldrig.

| Tidpunkt för ett nytt anslag på T2 | Kvar av T2:s egen nivå |
|---|---:|
| Samtidigt med första kicken | 68,5 % |
| Samtidigt med andra | 51,8 % |
| Samtidigt med tredje | 42,9 % |
| Samtidigt med fjärde | 38,2 % |
| Ett beat efter fjärde, utan ny kick | 69,1 % |
| Två beats efter fjärde, utan ny kick | 100 % |

Om T2:s egen Evolve redan gett ett anslag halva nivån blir resultatet vid fjärde kicken cirka 19,1 % av den ursprungliga amplituden. Upplevd ljudstyrka beror även på material och efterföljande effekter. **Max reduction** anger ett tak. Ett ensamt slag ska lämna utrymme för nästa att göra större skillnad.

## Verifierat i Preview 22

Källhänvisningarna nedan avser [03f327a6](https://github.com/svensalih/Choochoo-Touch/tree/03f327a63020b46611776728c7551ec8fafedb6b).

| Befintlig funktion | Vad det innebär för förslaget |
|---|---|
| [Compressor och Duck source](../chipnomad_lib/insert_fx.cpp) samt [captureSidechains](../chipnomad_lib/chipnomad_lib.cpp) | Motorn kan redan ta en ljudsignal från ett annat spår och styra kompression eller vissa rumseffekter. [Track FX i pekvyn](../tracker/src/touch_track_fx.inc) har direktredigering av Saturation och Bitcrusher. Interaction skulle reagera på spelade anslag, även när två samplingar har helt olika längd och ljudnivå. |
| [Drift Link](../chipnomad_lib/playback.cpp) i prepareDriftInputs och [GrooveSettings](../chipnomad_lib/project.h) | Källinformation samlas före spårbearbetning. Låna principen för oberoende av spårordning och regeln för giltiga kopplingar. Separera källorna för Drift och Interaction. |
| [EvolveGroup och evolveMultiplier](../chipnomad_lib/phrase_evolve.h) | Activity och Follow Velocity prioriterar anslag inom en fras. [Uppspelaren](../chipnomad_lib/playback.cpp) kan ändå behöva spela ett anslag för att nästa ska få ärvt instrument eller nivå. Läs det faktiska triggerbeslutet. |
| [EvolveMemory och updateSampleVoices](../chipnomad_lib/chipnomad_lib.cpp) | Evolve beräknar anslagets nivå, start och tonhöjd. Age använder sin egen historik. Fördröjda ljud förbereds innan de startar. |
| [SampleVoice](../chipnomad_lib/synth/sample_voice.cpp) | stageEvolve förbereder nivån som tas i bruk vid noteOn. Den föregående rösten behåller sin nivå tills nästa start. |
| [Save as Phrase](../tracker/src/touch_evolve_save.h) | En kopia byggs från den frysta frasen. En dynamisk koppling till ett annat spår kan ge olika resultat varje varv och saknar ett enda korrekt värde att skriva i kopian. |

**Bedömning av egenart.** Envelopper, styrsignaler och kompression mellan spår är etablerade tekniker. Det musikaliskt intressanta i AMBR är hur tidigare anslag, Evolve-vila och olika cykellängder tillsammans påverkar nästa anslag. Ingen slutsats om att detta skulle vara unikt på marknaden.

## Föreslagen beräkning

Varje mottagare har två tal, senaste toppvärdet och hur stor del av återhämtningen som gått. Börja utvilad. Beräkna tiden i beats med musikens klocka, inklusive del av tick. Vid ändring av Recovery behåller vi aktuell nivå och ändrar återgångstakten framåt.

1. Öka andelen återhämtning med förflutna beats dividerat med Recovery. Begränsa till 1.
2. Minnet just nu är `m = topp × (1 − andel)`.
3. När ett giltigt källanslag börjar, beräkna `s = clamp(ingångsnivå / 127 × trim × Evolve, 0, 1)`. Sätt `topp = m + 0,5 × s × (1 − m)` och nollställ andelen.
4. När ett giltigt målanslag börjar, multiplicera dess egen nivå med `1 − (Max reduction / 100) × m`.

Faktorn 0,5 är ett förslag för första lyssningsprovet. Den ger en avtagande ökning med varje anslag. Återhämtningstiden är tiden hela vägen tillbaka efter sista anslaget. Prova ¼, ½, 1, 2 eller 4 beats. Ingen slump, nivåhöjning eller analys av ljudbuffertar behövs.

## Viktigaste risken med Drift

En hi-hat som startar precis innan en kick får bara påverkas av tidigare kickar. Vid exakt samtidig start räknas kicken först. Detta ger en tydlig gräns. I ett isolerat prov med tomt minne, 48 kHz, 80 BPM och samma inställningar som ovan blev utfallet följande.

| Start för T2 relativt T1 | Direkt | Gradvis under 10 ms |
|---|---:|---:|
| En ljudram före | 100 % | 100 % |
| Samtidigt | 68,50 % | 100 % |
| En ljudram efter | 68,50 % | 99,93 % |
| 5 ms efter | 68,61 % | 84,30 % |
| 10 ms efter | 68,71 % | 68,71 % |

**Prova direkt respons först.** Den bevarar samspelet när slagen ligger precis ihop. En mjuk start kan passa fri Drift bättre men missar samtidiga slag. Den andra kolumnen med gradvis påverkan är en jämförelse för ett isolerat slag. Lägg inte till ett lägesval innan ett lyssningsprov visat ett behov. Att jämna ut nivån över en redan klingande ton skulle ändra funktionens musikaliska betydelse.

## Förslag till teknisk integration

- **Två steg före ljudstart.** I [updateSampleVoices](../chipnomad_lib/chipnomad_lib.cpp) samlas först godkända anslag, ursprunglig ingångsnivå, resultatet från EvolveMemory::attack och beslutad fördröjning för varje spår. Anropa attack en gång eftersom den även förbereder Start och Pitch. Förbered sedan slutlig nivå före applyVoiceEvents, inklusive den väg som väntar på Drift. Lägg aldrig till samma anslag igen när renderingen når den fördröjda starten.
- **Ordning.** Använd fördröjningen i ljudramar inom den aktuella tickens verkliga längd. För varje mottagare behövs bara jämförelsen av två tidpunkter. Vid lika tid går källan först, oavsett spårnummer. En tidigare T2 läser det äldre minnet. T1 uppdaterar därefter minnet för kommande slag. Antagandet om högst ett stödd sampleanslag per spår och tick måste verifieras i spelaren, särskilt vid nya uppspelningslägen.
- **Endast sequencern.** Börja med framåtriktade engångsljud och chops, Speed 100 %, eget instrument och positiv volym. Utgå från evolveStartEligible för att få med explicit Slice och chop 128. Kontrollera även aktuell röst, aktiva Tables och ärvda FX vid start. Uteslut ackord, lager, stretch, loopar, MIDI, provtryck, omtriggningar via FX och andra radkommandon. Evolve Pitch kan fortsätta verka. Separat Pitch FX är utanför det första provet.
- **Ingen dubbel dämpning.** För en sparad fraskopia använder uppspelaren redan dynamics.input och trim. Utgå från ingångsnivån och attack-resultatet som inkluderar trim. Utgå aldrig från det avrundade värdet i volymcellen om trim också ska tillämpas. Behåll källans och målets Age, accent, ärvda nivåer och Activity-rangordning. Använd alltid den nya faktorn en gång efter målets egna beräkningar.
- **Transport och mix.** Stop följt av Play börjar utvilat. Frasbyte, Cycle och en omstart av Chain under pågående transport bevarar minnet. Vid byte av källa börjar just den kopplingen om. Mute eller Solo som tystar källan stoppar nya bidrag och låter minnet klinga av. Mixerns volymreglage, instrumentnivå och signalens amplitud styr inte minnet. En nollställd mixerkanal och Mute får därför olika effekt. Detta är ett arbetsflödesval att testa.
- **Kopplingar.** En källa per mottagare, flera mottagare per källa. Avvisa egen referens, kedjor och cirklar inom Interaction. Håll Drift Links graf oberoende. Om T2 får både Drift och Interaction från T1 ska T2:s timing först vara avgjord. Kopplingen ska aldrig skriva tillbaka till Drift.
- **Utkast.** Behåll sparad koppling och utkast parallellt under förlyssning så Cancel kan återgå till läget som skulle ha gällt. Samma källa kan ärva minnet vid öppning. Bypass ger faktor 1 medan utkastets minne fortsätter. Apply ska flytta över utkastet inklusive minnet utan en extra trigger. Gör ett enda Undo-steg. Testa även att en avbruten, redan planerad start inte ger ett spökanslag i minnet.
- **Sparning.** Föreslagen separat fältgrupp i GrooveSettings för källa, maxdämpning och Recovery-index. [Undo](../tracker/src/edit_history.cpp) fångar hela gruppen. Kontrollera alla snapshot- och kopieringsvägar. Spara bara inställningarna. Vid en senare integration kan [CCT](../chipnomad_lib/project_io.cpp) gå från 27 till 28 för aktiva länkar om numret är ledigt. Välj version efter nuvarande formatsökningar. Äldre projekt får Off. Testa felaktiga källor, ogiltiga värden, dubblerade länkar och ny inläsning.
- **Freeze och kopior.** Freeze låser den egna Evolve-rörelsen. En aktiv Interaction följer fortfarande källan. Save as Phrase ska bara ta med frasens egna ändringar, annars riskerar uppspelning på T2 att dämpa kopian två gånger. För att fånga exakt vad som hördes är resampling av spåret bättre. Verifiera [track bounce](../chipnomad_lib/track_bounce.cpp) och export med källan fortsatt aktiv, särskilt om en exportväg använder Solo.
- **Resurser.** Modellens beräkning är linjär i antal spår per tick. På Linux upptog åtta länkar och deras minnen 152 byte. En händelse var 24 byte, alltså 192 byte för åtta. Utkast, status till gränssnittet och projektkopior tillkommer. Inga ljudbuffertar, heapallokeringar eller lås i modellens tick. Detta är ingen mätning av processortid eller latens i Android.

## Utförda kontroller

Kör `bash tools/ambr_interaction/run.sh` från projektroten på Linux med C++17. [Studieprogrammet](../tools/ambr_interaction/probe.cpp) använder originalkod för urval och röster. Koppling, minne och tidsordning är en separat modell. Ingen APK, emulator eller telefon ingick i studien. Testet skapar inga låtar eller ljudfiler.

| Kontroll | Resultat |
|---|---|
| 56 riktade spårpar, 44,1/48/96 kHz, 60/80/123/180 BPM, 16 par av startpositioner per tick, fem återhämtningar, tre dämpningar | 161 280 modellfall godkända. Kontrollerar också följande tick och opåverkade spår. |
| Simulerade block på 64–1 024 ljudramar, även starter precis på en blockgräns | 216 fall stämde med oberoende kontroll ljudram för ljudram. |
| Flera mottagare, otillåtna länkar, vila, Mute, Bypass, källbyte och 100 000 täta uppdateringar | Godkänt i modellen. Nivån stannade inom 0–100 %. |
| Projektets egna regler för Evolve och Slice | Vanligt Evolve-urval accepterade 108 respektive 48 av 128 chops med de två nottabellerna. Start-urvalet accepterade alla 128 i båda fallen. |
| Riktig SampleVoice, en region i taget | 128 av 128. Kontrollerade föregående nivå, Age, förberedd anslagsnivå, en millisekunds startförskjutning och återställning vid nästa start. Anropade ingen ljudrendering. |
| Befintlig Activity med Follow Velocity samt sparad trim | Rangordningen bytte plats som väntat. Kontrollerade hur ingångsvärde, trim och Evolve multipliceras. |
| Tyst HTML-modell i Chromium med simulerad webbsida | Fem bredder från 320 till 768 pixlar. Tryck i grafen, val av Recovery och återställning godkända. 240 par av visade nivåer stämde med en separat formel efter avrundning. |

På Linux godkändes även 107 befintliga testfall i Preview 22 med 403 825 kontroller. Urvalet gjordes med `-tc='*Evolve*,*Drift*,*sample age*,*Sidechain*,*Chop 128*,*track bounce*'`. Övriga 1 524 fall ingick inte i denna körning. De befintliga testerna verifierar utgångsläget. Den nya länken har bara provats i den separata modellen.

## Beslut före en eventuell Preview 23

**Rekommendation på Extra High.** Prova först en avstängd, frivillig koppling från ett spår till nästa anslagsnivå på ett annat spår. Behåll valfri källa och mottagare. Testa fördröjda anslag, liveändringar och återkallning av projekt innan funktionen kan betraktas som stabil.

- [ ] Jämför samma T2 med ett respektive flera täta anslag på T1. Hörs hur T2 kommer tillbaka när T1 vilar?
- [ ] Låt Evolve Activity på T1 utelämna slag. Kontrollera att minnet vilar när ett anslag uteblir. Jämför med Bypass.
- [ ] Låt Drift föra T1 fram och tillbaka över T2. Är nivåbytet musikaliskt användbart eller störande? Jämför omvänd spårordning och olika ljudbuffertar.
- [ ] Spela samma Phrase på T2 och T3. Endast T2 ska påverkas. Kontrollera flera mottagare, olika fraslängder, källbyte, Mute, Solo och Stop → Play.
- [ ] Kontrollera att pågående ljud lämnas ifred. Prova snabba chops, chop 128, Age, Freeze, fraskopia, Apply, Cancel, Undo, Save As, återöppning, export och resampling.
- [ ] Kontrollera bitidentisk uppspelning med funktionen av, frånvaro av nya allokeringar i ljudtråden och belastning på fysisk telefon. Mät även vid tät redigering.

**Fortsätt bara om samspelet tillför något utöver vanlig nivåredigering.** Nästa möjliga mål är Activity, där vissa slag får vila när källan är tät. Timing, Pitch och Age innebär andra musikaliska och tekniska beslut. Att flytta en not tidigare utifrån ett ännu okänt anslag kräver exempelvis en annan tidsmodell. De ingår inte i första försöket.
