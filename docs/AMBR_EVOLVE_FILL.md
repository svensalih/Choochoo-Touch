# Preview 33 · Förstudie av Fill, Repeat och Ghost Notes

> Preview 33 finns nu som [testversion](../BUILD.md). Se [spelguiden](AMBR_EVOLVE.md#fill-33) och [integrerade tester](../TESTING.md#preview-33). Nedan följer den ursprungliga förstudien mot Preview 32.

[Hämta PDF och mobilmodell som ZIP](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview33-study-zip/AMBR-Preview-33-Forstudie.zip) · [Modellens källkod](../tools/ambr_fill_study/model.html) · [Mätvärden](../tools/ambr_fill_study/results.txt) · [Så fungerar Activity i Preview 32](AMBR_EVOLVE.md#activity-32)

**Beslutsförslag.** Lägg Fill bredvid Thin och Build. Låt ett drag ange antalet extraslag, till exempel **+4** med målet **4 → 8**. Använd Repeat som ljudkälla. Ett tryck på Ghost Notes växlar mellan full och svagare styrka på extraslagen. Börja med att prova 15–45 % och låt användaren justera båda gränserna. Behåll neutral start i en ny fras.

**Status.** Fristående studie på High mot [Preview 32](https://github.com/svensalih/Choochoo-Touch/tree/e8fcfe9ea8781ecc31d37739aff6db393fda1068). Den befintliga ljudmotorn har spelat separata, statiska kopior från modellen på Linux. Den installerade appen, projektformatet och Android-bygget är oförändrade. Nedan skiljer vi provresultat från förslag till senare integration.

## Prova med ett eget ljud

1. Öppna HTML-filen ur ZIP-arkivet i en webbläsare. Välj ett kort eget ljud, gärna WAV under 2 MB. Du kan också köra tyst. Inget ljud skickas iväg.
2. Välj **Original → Spela takt**. Rutorna med en punkt visar fyra egna slag på 01, 05, 09, 13. Tryck på ett steg om du vill ändra grundrytmen. **Återställ** tar fram exemplet igen.
3. Välj **Fill → Spela takt** för åtta jämna slag. Välj sedan **Ghost Notes → Spela takt**. Lyssna särskilt på om de fyra egna slagen fortfarande leder rytmen. Öppna raden med 15–45 % för att jämföra med ett snävare intervall.
4. Välj **Förlopp**. Vid 80 BPM går det tre sekunder till målet och tre tillbaka. Prova +12. Bedöm om extraslagen kommer in i en ordning som känns naturlig. Ett drag eller en ändring av rytmen stoppar webbprovet.

Mobilmodellen visar hela frasen med 16 steg, ett ljud och fast tempo. Original, Fill och Ghost Notes är tre snabba jämförelser i modellen. I appförslaget är Ghost Notes en inställning i Fill. Modellen spelar högst tre sekunder per anslag med kort nedtoning vid nästa. Den saknar AMBR:s övriga ljudbehandling. Den kan varken läsa eller skriva projekt.

## Hur rytmen förändras

| Vid målet | Antal | Extraslag med fyra egna slag på 01, 05, 09 och 13 |
|---|---:|---|
| Original | 4 | Inga |
| Fill +2 | 6 | 03, 11 |
| Fill +4 | 8 | 03, 07, 11, 15 |
| Fill +6 | 10 | 02, 03, 07, 10, 11, 15 |
| Fill +12 | 16 | Alla tolv luckor |

**Placering.** Dela de största luckorna först. Välj steget längst från de närmaste upptagna stegen på båda sidor. Slutet på urvalet räknas som gräns. Vid lika avstånd används den befintliga funktionen `evolveBeatPriority` på stegets nollbaserade index. I exemplet är ordningen 03, 11, 07, 15, 02, 10, 06, 14, 04, 12, 08, 16. Med fyra extraslag gav fyllning från vänster tre i första fjärdedelen och ett i andra. Förslaget gav ett i varje. Detta är mätt för just detta mönster. Lyssningsprovet får avgöra vilken rytm som känns bäst.

**Antal.** Ett procentreglage med heltalsvärden kan bara ange 101 olika lägen. Med ett eget slag och 127 luckor saknades 27 möjliga antal. Ett reglage för antal nådde samtliga 128 lägen inklusive noll. Visa tillgängligt antal och aktuellt mål. Begränsa effektivt mål till lediga steg när markering eller Cycle krymper. Spara användarens önskade antal så att det återkommer när utrymmet återställs. Föreslaget startvärde är ett extraslag per egen spelbar not, begränsat till antalet luckor. Reglaget får sedan fylla alla luckor.

**Tid.** Använd samma Duration, Recovery och frysta tick som i Evolve. Runda mål gånger aktuell andel till närmaste heltal. Om resultatet är tre, välj de tre första i den fasta ordningen. Ett högre antal behåller tidigare extraslag. Recovery tar tillbaka de sist tillagda först. Off håller målet. Vid +12 blev det tio hörbara positioner under första uppbyggnadstakten i tidsmodellen och sexton i ögonblicksbilden vid målet. Flera av de tillagda stegen hade redan passerat när de blev aktiva. Märk därför räknaren som mål.

**Vad tas bort?** Under Recovery försvinner enbart extraslag. Thin kan låta egna slag vila. Build tar tillbaka dem. Ett läge som samtidigt låter egna slag vila och tillför nya hör till den senare studien av Mutation. Protect ska ligga kvar när man lämnar Thin eller Build och slippa ta plats i Fill. Alla egna slag behålls av Fill.

## Hur Repeat väljer ljud

- Utgå från föregående programmerade, godkända samplenot i samma sammanhängande markering. Läs alltid från originalraderna. Genererade slag blir aldrig nya källor. En lucka vid början lämnas tyst. Modellen lånar inget från föregående fras, ett annat spår eller urvalets slut.
- Kopiera not, instrument och grundstyrka. För en chop följer även ett enda giltigt Slice-kommando, inklusive 0 för återgång till notval. Inga andra FX, ingen dubblerad PCM och ingen kopiering av källans enskilda EQ, swing eller tidsförskjutning. En ändrad skriven not ska ge ny beräkning. Vid pågående Pitch, Start och Velocity föreslås den programmerade källan som referens så att varje extra har en känd utgångspunkt.
- I [studiekoden](../tools/ambr_fill_study/model.h) används `evolveStartEligible` och extra skydd för redan fryst dynamik. Det avgränsar provet till laddade one-shots med explicit instrument och positiv volym, vanlig hastighet, giltiga gränser, utan loop, stretch, aktiv Table eller modulation. Detta kan senare utvidgas efter prov. Befintliga Thin och Build använder fortsatt sina tidigare regler.
- En helt tom målrad kräver tom not, instrument och volym samt orörd FX, EQ, swing, timing och dynamik. Note Off, sparad Rest, även ett ensamt parametervärde eller en otillåten källa bryter kedjan fram till nästa godkända not. En avsiktlig tom lucka går inte att skilja från en ledig ruta. Begränsa därför markeringen. Ett separat skydd för tomma rader får bedömas i telefonprovet.
- Räkna på frasens källrader inom Cycle. Continue kan börja mitt i samma mönster. En upprepad källrad behåller sin tilldelning även om den råkar spelas först i nästa varv. Räknaren avser valda källrader. Det faktiska antalet uppspelade anslag kan avvika vid korta cykler.
- En enda källa med en ledig ruta räcker. Om markeringen är helt tom, förklara att en egen samplenot behövs. Med full fras, visa att det saknas plats. Föreslå ingen automatisk fyllning från senaste instrumentet utanför markeringen.

## Ghost Notes och ärvd volym

Tilldela varje målrad ett reproducerbart heltal i intervallet med det befintliga fröet och radnumret. Räkna om från den egna källans styrka vid varje beslut. Vid 15–45 % och källa 80 får man ungefär 12–36. Lika ändpunkter ger jämn styrka. Med Ghost Notes av används 100 % av källan. Vid Volume 1 kan både källa och extra visas som 1 trots en mätbar skillnad. Visa procenten i detaljvyn.

**Mätning i oförändrad ljudmotor.** En egen not med volym 100 följdes av ett extra slag och sedan en not utan angiven styrka. Vi mätte toppnivå relativt samma förlopp utan extraslag.

| Önskad styrka | Extra med dämpning per anslag | Nästa not med dämpning per anslag | Nästa not med sänkt radvolym |
|---:|---:|---:|---:|
| 15 % | 15 % | 100 % | 15 % |
| 25 % | 25 % | 100 % | 25 % |
| 45 % | 45 % | 100 % | 45 % |

Använd `StepDynamics.input` och `gain` för den utskrivna kopian. [Uppspelningen](../chipnomad_lib/playback.cpp) kan då behålla det ärvda ingångsvärdet och [ljudmotorn](../chipnomad_lib/chipnomad_lib.cpp) applicerar rätt nivå vid anslaget. Skillnaden i tabellen gäller syntetiska testpulser. Filter, distorsion och kompression kan ändra den upplevda skillnaden.

**Långa samplingar.** Ett nytt anslag på samma spår kan starta om rösten. I ett 8 kHz-prov med en 688 ms lång signal och ett extraslag efter 187,5 ms blev signalnivån vid mätpunkten efter omstarten 25 % av ursprunglig nivå. Det är en hörbar risk även när de programmerade noterna är orörda. Behåll denna trackerprincip och testa först med korta ljud. Utvärdera behovet av en kort förklaring i Fill vid längre ljud.

## Teknisk väg till en senare appversion

1. **Markering och kontroller.** [Batch](../tracker/src/touch_batch.h) hoppar i dag över tomma noter. [canAddEvolve](../tracker/src/touch_batch.inc) kräver två godkända anslag för Activity. Behåll en separat markering med både källor och luckor och öppna Fill direkt om endast en källa kan användas. Använd befintlig Activity-panel, med Thin, Build och Fill. Visa Repeat som källa. När fler källor finns kan texten öppna valet. Låt inställningar för svaga slag visas först vid behov. Håll isär från befintlig Autofill som skriver fasta celler.
2. **Lagring och beräkning.** Förslag till nästa lediga format, för närvarande CCT 39, endast när ett aktivt Fill behöver sparas. Egen mask om 128 bitar, antal, läge, aktivering och intervall. Återanvänd frö, tid och Freeze. Uppdatera validering i [projektläsaren](../chipnomad_lib/project_io.cpp), `enabled()`, `any()`, längdändring, upprepning, klipp, kopiering, historik och förhandsvisning. Ingen tyst översättning av äldre Activity. Planen i modellen är 260 byte och tar högst 127 sökvarv över 128 rader. Beräkna vid relevant redigering utanför ljudtråden. Publicera planen tillsammans med motsvarande projektversion. Ett uppslag per steg räcker vid uppspelning. Avvisa föråldrade förslag vid ändrad rad.
3. **Samma rad genom hela kedjan.** [readRowOrJump](../chipnomad_lib/playback.cpp) hämtar källraden före groove och tidsbokningar. [Tidiga anslag](../chipnomad_lib/phrase_timing_dispatch.inc), Drift, Interaction och `attack` kan också läsa direkt från projektets rad. Ett tillfälligt utbyte på en enda plats räcker därför inte. Låt en gemensam funktion ge en effektiv rad med ursprung, målsteg och förutbestämd dämpning. Gör beslutet en gång per nominellt steg. Använd det även vid uppskjutet anslag, export och upprepning. Ändra aldrig originalraden vid uppspelning. Prova särskilt aktiva, ärvda Slice- och andra spåreffekter. Om exakt val inte kan garanteras, hoppa över den berörda luckan med tydlig anledning.
4. **Samverkan.** Håll genererade rader utanför den befintliga urvalsordningen för Velocity, Pitch, Start och Timing. En extra ska inte flytta accenterna på de skrivna noterna. [Memory](../chipnomad_lib/phrase_memory.h) räknar på valda källrader. Använd den separata masken så att extraslag inte belastar källans minne eller minskar dess Healing. Age och Interaction behöver egna lyssningsprov. Prova att låta varje spelat extraslag påverka Age för sin chop och sända sin nivå till Interaction exakt en gång. Bestäm först efter jämförelse med utskriven kopia.
5. **Spara och ångra.** Apply sparar inställningar i frasen. Cancel återställer utkastet. Bypass ger originalet. Freeze håller samma urval och styrkor med fryst tid och källversion. Prova att redigera en källa efter Freeze och varna eller frigör frysningen före en ändring som annars skulle göra fångsten inaktuell. [renderFrozenPhrase](../chipnomad_lib/phrase_evolve.h) ska beräkna befintliga rörelser på originalet först. Fyll därefter luckor i kopian utifrån samma ursprungliga plan. [Save as Phrase](../tracker/src/touch_evolve_save.h) får skriva en fristående kopia med rätt referens, utan aktiv Fill och utan ny ljudfil. En enda Undo ska återställa länken.

## Vad är bevisat?

- [C++-provet](../tools/ambr_fill_study/probe.cpp) klarade 6 619 136 kombinationer av alla åttastegsmönster, markeringar och heltalsprocent. Kontrollerna för antal, växande delmängd och skydd av originalrader passerade. Separat prov av 16 sorters hinder, 16 768 kombinationer av längd, Cycle och Continue, 9 797 fall för tid och 12 573 nivåfall. Kontroller av Memory och Healing på två spår med separerad markering.
- Befintlig Linux-motor spelade statiska kopior med två växlande instrument, 16 slag i följd och en sampling där endast chop 128 innehöll signal. Nivåproven jämfördes med 64, 117, 250 och 512 samplingsramar per block. 24 projekt med fristående kopior sparades och lästes tillbaka med rätt noter, instrument och styrkor. Inga Fill-inställningar sparades i dessa filer.
- Mobilmodellens ordning stämde mot C++ för samtliga 65 536 mönster à 16 steg. Chromium utan nätverk eller högtalarutgång vid 320, 360, 390 och 591 pixlars bredd. Pekytor, redigering, val av WAV, avvisade filer och stopp provades. Ett fullt upp- och nedförlopp kontrollerades vid 390 pixlar. [Reproducerbara prov](../TESTING.md#preview-33-study).
- **Återstår.** Verklig liveuppspelning i appen, röstbyten i längre samplingar på telefon, val av spår, hög belastning på åtta spår, missade eller dubbla slag vid timingförskjutningar, klick, fryst Fill, Undo, export, CCT för levande inställningar och kompatibilitetstest med äldre projekt. Inga emulator- eller telefonprov. Inga påståenden om vilken variant som låter bäst.

**Nästa beslut.** Bedöm först Preview 32 på telefon, särskilt Build, Wander, långa fraser och ett äldre projekt. Prova mobilmodellens Ghost Notes med egen hi-hat och en längre chop. Vid godkänt upplägg rekommenderas Extra High för implementationen eftersom samma beslut måste överleva tidiga anslag, ljudtråden, liveändringar och frysta kopior. Existing, Mutation och Scale prövas senare.
