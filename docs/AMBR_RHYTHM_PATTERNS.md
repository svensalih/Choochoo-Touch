# Vilket slag gör skillnaden?

**AMBR Pocket Tracker · Musikteoretisk förstudie inför Preview 45**

Underlag är [Preview 44](https://github.com/svensalih/Choochoo-Touch/tree/709f299433b3a7736e8547f4f6e8c4f6ef1758b0) och ett fristående [lyssningsprov](../tools/ambr_groove/patterns/listen.html) för egna ljud. Appen är oförändrad.

> **Min rekommendation är ett val som heter Pattern i Autofill.** Behåll Even när du vill sprida slag fritt. Välj ett namngivet mönster när du redan vet hur det ska kännas. Du ska kunna höra båda med samma sampling och sedan fortsätta i Phrase.

## Prova med ett kort ljud

Tänk dig en kick på varje fjärdedel. På nästa spår vill du ha tre slag med ett kort chop. På en tom, spelbar takt med 16 steg ger dagens Even och det föreslagna Tresillo två olika svar.

| Spår eller val | Puls 1 | Puls 2 | Puls 3 | Puls 4 |
|---|---|---|---|---|
| Kick | 01 | 05 | 09 | 13 |
| A · Even | 01 | 07 | **12** | – |
| B · Tresillo | 01 | 07 | – | **13** |

I **A** hör du chopet strax före fjärde kicken. I **B** landar de tillsammans. Vid 80 BPM skiljer det 187,5 ms. Båda har tre lika starka anslag. Ingen slump, swing eller mikroförskjutning behövs för att höra skillnaden.

**Prova nu.** Öppna AMBR-Rytmprov.html i webbläsaren. Välj en kort egen hi-hat eller ett chop och lägg gärna till en kick under *Lägg till ett eget ljud för pulsen*. Tryck på Spela och jämför A med B i prov 01. Bytet sker vid nästa varv. Prova sedan 03 och 06.

## Tre beslut inför nästa bygge

1. **Behåll den snabba vägen.** Suggest rhythm, Even, Push, Answer, Between och With ska ligga kvar. Ett önskat mönster ska gå att välja direkt från Autofill.
2. **Låt notvärdet styra formen.** Tre slag fördelade över åtta åttondelar och tre över sexton sextondelar får olika placering. Visa vad det betyder i vanliga steg.
3. **Värna spelarens pauser.** Om ett slag i en namngiven rytm är spärrat ska användaren få se och höra luckan. Byt inte rytm i smyg.

**Bedömning.** Börja med placering. Därefter kan samma mönster användas för att betona en tätare stämma. Upplevt sväng och arbetsflödets hastighet återstår att prova på telefon.

# Hur mycket gör Even redan?

På en tom markering med ett valt ljud sprider Even det önskade antalet slag över alla markerade steg. För varje möjlig startposition provar AMBR hur väl mönstret passar redan skrivna slag och lediga platser. Vid lika resultat väljs den första rotationen. Om det behövs fyller Even återstående antal i andra luckor.

**Mätning.** I samtliga 8 256 kombinationer med 1–128 sammanhängande, lediga steg och 1 till hela längdens antal slag gav Even samma resultat som AMBR:s Euclid vid rotation 0. En ny knapp som bara upprepar denna beräkning ger samma toner.

## Ett annat rutnät ger andra rytmer

En takt i exemplen är 4/4 med 16 rader. Åttondelarna börjar på 01, 03, 05, 07, 09, 11, 13 och 15. Välj tre av de åtta platserna så jämnt det går. En möjlig följd av avstånd är tre, tre och två åttondelar. Det är Tresillo. En rak triol skulle dela tiden i tre exakt lika delar.

| Mål | Steg i takten | Vad som behövs utöver Even |
|---|---|---|
| Four on the floor | 01, 05, 09, 13 | Samma som fyra jämna slag |
| Offbeat | 03, 07, 11, 15 | Vrid fyra slag två steg |
| Backbeat | 05, 13 | Vrid två slag fyra steg |
| Tresillo | 01, 07, 13 | Tre av åtta åttondelar |
| Cinquillo | 01, 05, 07, 11, 13 | Fem av åtta med bestämd start |
| Double tresillo | 01, 04, 07, 10, 13, 15 | En särskild ordning på avstånden |

**Prov 03 är viktigt.** Sex jämna slag ger 3+3+2 följt av 3+3+2 i sextondelar. Double tresillo ger 3+3+3+3+2+2. De har samma antal korta och långa avstånd. När de två korta samlas i slutet ändras rörelsen in i nästa takt. Rotation ensam kan aldrig göra den ena till den andra.

```text
Puls                 1      2      3      4
A  Två lika halvor   o..o | ..o. | o..o | ..o.
B  Double tresillo   o..o | ..o. | .o.. | o.o.
```

Bokstaven o står för ett anslag och punkt för en paus.

För AMBR:s funktion är Tresillo här E(3,8) med rotation 0 och Cinquillo E(5,8) med rotation 6, i båda fallen med två rader per plats. Rotationsnumret beror på algoritmens startkonvention. Visa hellre namnet och rutorna. [Toussaint 2005, fig. 1](https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf) och [Open Music Theory om Tresillo och dubbelvarianten](https://viva.pressbooks.pub/openmusictheory/chapter/rhythm-and-meter-in-pop-music/) ger de musikaliska förlagorna.

# Fyra sätt att tänka i cykler

## En referens som andra stämmor förhåller sig till

David Locke beskriver hur en klockstämma organiserar tiden i Yewevu hos Ewe i Ghana och Togo. Flera pulser och betoningar kan höras mot samma cykel. En användbar följd för AMBR är att låta ett hörbart spår bära sammanhanget. Prova att behålla ett och samma träslag på T1 medan du byter mönster på T2. Ibland är ett gemensamt anslag själva poängen. [Locke, särskilt avsnitt 14–17 och 24](https://mtosmt.org/issues/mto.10.16.4/mto.10.16.4.locke.html).

## Två takter som hör ihop

I en vanlig räkning av **son clave 3–2** finns tre slag i första takten och två i andra. Här används åtta åttondelsplatser per takt. I **2–3** växlar sidorna plats. Siffrorna anger hur fem slag fördelas, inte en polyrytm med tre mot två.

| Tvåtaktsval | Takt 1 · lokala steg | Takt 2 · lokala steg |
|---|---|---|
| Son 3–2 | 01, 07, 13 | 05, 09 |
| Son 2–3 | 05, 09 | 01, 07, 13 |
| Rumba 3–2, en variant | 01, 07, 15 | 05, 09 |

Prova 07 med en tydlig frasstart. En ensam loop utan referens kan låta likadan om man bara byter startpunkt. I prov 08 flyttas det tredje slaget två sextondelar. Föreslå 32 steg för denna läsning och låt aldrig en markering på 16 steg tyst halvera längden. [Toussaint 2002, fig. 3](https://archive.bridgesmathart.org/2002/bridges2002-157.pdf).

## Ett mål för en fras

I nordindisk hindustansk musik är **sam** en viktig återkomstpunkt i tidsstrukturen tāl. Sexton pulsslag i tīntāl motsvarar inte sexton sequencerrader vid fyra rader per puls. [Sādhana, Raag Hindustani](https://raag-hindustani.com/Rhythm.html). Förslag till AMBR är **Land on 1**. Markera sista halvtakten och låt ett svar leda mot nästa skrivna etta. Bevara ettan och lägg inga toner utanför markeringen. Visa osäkerhet om nästa fras är okänd.

## Två ljud som bildar en figur

I balinesisk gamelan kan två musiker fläta samman stämmor, *kotekan*. [Tenzer, avsnitt 2.2 och 3.8](https://mtosmt.org/issues/mto.00.6.2/mto.00.6.2.tenzer.html). I AMBR kan man pröva att välja en gemensam figur och låta T2 spela de avsedda platser som T1 lämnar fria. Dagens Between söker fritt bland luckorna. Här har båda spåren en gemensam målfigur. Traditionerna ger idéer om samspel. Ett stegmönster ensamt återger bara en aspekt av dem.

# När rytmen får liv

## Placering, betoning och klang

Pröva åtta jämna hi-hats. Låt 01, 07 och 13 behålla sin nivå och sänk övriga fem med 9 dB. Tresillo blir en betoning inne i en stadig ström. Slagen mellan accenterna kan bära pulsen. Därför är prov 06 en bra jämförelse med de tre ensamma anslagen i prov 01.

```text
Steg    01  03  05  07  09  11  13  15
A       H   H   H   H   H   H   H   H
B       H   -   -   H   -   -   H   -
```

H är ordinarie nivå och streck är ett lägre anslag. Klappa A jämnt. Räkna sedan ETT två tre, ETT två tre, ETT två. Betona varje ETT.

**Redan i Preview 44.** Lägg hi-hats på udda steg med samma nivå. Välj *Phrase → Menu → Evolve → + Parameter → + Velocity → Accent → 3+3+2*. Prova 75 %, Duration 1 Bar och Recovery Off. När förloppet är fullt utvecklat motsvarar det ungefär 9 dB dämpning av mellananslagen på lämpliga noter. [AMBR:s Accent-guide](AMBR_EVOLVE.md#accent-live-41).

**Möjlig fortsättning.** I Autofill kan Accent senare skriva en engångsändring på befintliga noter. Behåll skillnaden mellan deras ursprungliga nivåer, visa om inga kontraster uppstår och ändra inga instrument. Ghost kan gälla bara nya slag. Vid chops kan det vara mer musikaliskt att varva två klanger än att växla volym. Börja med ett manuellt valt chop och prova sedan växling mellan två uttryckligen valda chops.

## Några vanliga missförstånd

- **Upptakt och synkop.** En hi-hat på 04 kan leda in i pulsslag två på 05. Om ett ljud på en svag plats blir betonat och sträcker sig över den väntade starka platsen, eller om den lämnas tyst, kan det uppstå en synkop. Testa också med långa ljud. [Open Music Theory](https://viva.pressbooks.pub/openmusictheory/chapter/other-rhythmic-essentials/) och [Witek med flera, 2014](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0094446). Måttlig synkopering fick höga omdömen i det senare försöket med funk. Ett universellt optimalt värde kan inte utläsas.
- **Polyrytm.** För tre mot två i samma tidsrymd kan man dela tolv platser i 01, 05, 09 mot 01, 07. På sexton platser kräver en exakt tredelning finare tid än hela steg. Vid sex ticks per steg finns 96 ticks i en sådan takt och tredjedelarna börjar på 0, 32 och 64. Detta är en beräkning. Samverkan med Swing, Drift och ändrad ticklängd behöver verifieras i spelaren.
- **Olika looplängder.** Cycle 5 med Continue mot 16 flyttar deras inbördes läge. Båda börjar tillsammans igen efter 80 steg om de fortsätter ostört. [Polymetrik](https://viva.pressbooks.pub/openmusictheory/chapter/twentieth-century-rhythmic-techniques/) bygger på flera upplevda metriska indelningar. Olika längder kan ge den effekten men garanterar den inte.

# När spelarens slag redan finns

> Du har skrivit 01 och skyddat 07 som paus. Even får uppgiften att lägga till två slag. Tresillo får uppgiften att följa en bestämd figur. Båda ska respektera pausen.

I prov 09 blir Even **01, 06, 12**. En strikt Tresillo-mall ger **01, 13**. Den har två av tre målplatser och ett enda tillägg. Texten *2 of 3 · +1* är mer upplysande än bara ett antal efter Apply. Ett tryck på den spärrade platsen kan förklara varför slaget saknas.

## Hur ofta går allt ihop i stresstestet?

För varje rytm placerades två egna slag på alla möjliga par av 16 steg. En av återstående 14 platser skyddades som paus. Det gav 120 × 14 = 1 680 fall per mönster. Övriga steg var lediga. Exakt betyder att samtliga skrivna positioner motsvarar hela målet utan extra eller saknade slag.

| Mönster | Exakt vid given start | Exakt vid någon rotation |
|---|---:|---:|
| Tresillo | 39 | 432 |
| Cinquillo | 110 | 736 |
| Double tresillo | 150 | 1 344 |
| Offbeat | 72 | 288 |
| Backbeat | 14 | 112 |

**Tolkning.** Spelarens egna slag hamnar ofta utanför en given mall i detta konstruerade prov. Till exempel täcker 1 326 av Tresillo-fallen hela figuren men har även egna slag utanför den. Resultaten säger ingenting om fördelningen i användarnas låtar. Den högra kolumnen tillåter varje förskjutning med hela sextondelar, även de som förändrar en rytms funktion.

## Beslut för redigeringen

1. **Förankra** namngivna mönster i takten. Vridning ska vara ett medvetet val. Visa exempelvis *Shift +2 steps* och lyssna mot en stadig puls. En flyttad backbeat kan annars hamna på ett och tre.
2. **Lägg bara till** där målet, markeringen och de säkra lediga platserna sammanfaller. Upprepa inte samma eget slag. Markera eventuella extra egna slag separat. Visa *No new hits* om inget tillkommer.
3. **Förklara luckorna.** Visa X för skyddad paus och ange om en rad ligger utanför markeringen, är skyddad eller har en effekt. Flytta aldrig en missad träff till en godtycklig granne i Pattern. Behåll dagens friare Even för den som prioriterar antal.

# En snabb väg från idé till Phrase

## Förslag till arbetsflöde

Markera radnummer och välj **Autofill → Pattern**. Återanvänd ytan där man nu väljer Suggest rhythm i Autofill och ge båda valen stora tryckytor. Låt provlyssning, Original, Apply och Cancel fungera som i dagens förslag. Song, Chain och ordinarie Phrase behöver inga nya knappar.

| Det du trycker på | Det du hör eller ser |
|---|---|
| Tresillo | Tre målplatser i takten. Dina egna slag ligger kvar. |
| Mönstrets namn | Byt direkt till exempelvis Cinquillo. |
| En föreslagen ruta | Håll den fri. Tryck igen för att frigöra den. |
| Original | Jämför med läget innan du öppnade verktyget. |
| Apply | Nya redigerbara noter. En gemensam Undo. |

Börja med två separata 16-stegsfraser på olika spår med korta ljud. Om du redan spelar ska jämförelsen kunna höras utan omstart. Om frasen först skapas vid Apply saknas i dag motsvarande Play i förslagsvyn. Visa det tydligt. Ingen tom Chain ska skapas bara för att du provlyssnar.

## Vad andra lösningar lär oss

- [monome norns](https://monome.org/docs/norns/reference/lib/er/) skiljer pulser, platser och rotation. [Ableton Live, 12.3.5](https://www.ableton.com/en/live-manual/12/midi-tools/) skiljer även stegets notvärde från längden. För AMBR kan namnen öppna rätt inställningar direkt. Exponera Hits, Grid och Shift vid eget mönster.
- [Torso T‑1](https://docs.torsoelectronics.com/t1/core-concepts/custom-rhythms/) kombinerar genererade och manuella slag. [TidalCycles](https://tidalcycles.org/docs/reference/conditions/) använder rytmiska villkor. I AMBR kan samma målplatser avgränsa vilka steg som får fyllas, betonas eller besvaras.
- [Grids](https://pichenettes.github.io/mutable-instruments-documentation/modules/grids/manual/) låter flera stämmor dela en grundfigur med egen täthet. [GrooVAE](https://magenta.tensorflow.org/groovae) undersöker hur ett mönster och ett framförande kan påverka varandra. Vänta med inlärda modeller. Deras nytta, licenser, minne och svarstid på telefon kräver egna prov.

**Förslag efter grundprovet.** Välj ett gemensamt mål och låt T2 bara fylla de målplatser där T1 är tyst. Har T1 redan 01 och 13 av Tresillo får T2 enbart 07. Kopplingen kan senare avgränsa Between och With.

**Generativ variation med ett tydligt motiv.** I en fyrataktsfras kan de tre första takterna upprepas. Prova på fjärde takten att flytta ett enda föreslaget slag till en ledig granne som leder mot nästa etta. Skydda egna slag och pauser. Rangordna giltiga varianter efter om motivets första slag ligger kvar och om ett långt chop får klinga ut. Välj mellan lika förslag med ett sparat slumptal per utkast. Först ett aktivt omval får ändra förslaget.

# Vad ska byggas först?

## Rekommenderad ordning efter utvärdering

| Etapp | Innehåll och villkor för att gå vidare |
|---|---|
| Preview 45 · förslag | Ett Pattern-val med Offbeat, Backbeat, Tresillo, Cinquillo och Double tresillo. En takt på 16 steg. Återanvänd vald sampling, skydd, förhandslyssning och Undo. Mät om användaren kommer fram snabbare än med manuell inmatning. |
| Därefter | Om figurvalet uppskattas, prova eget notvärde och förskjutning, tvåtaktsfigurer och referensspår. Om kapade ljud är vanligast, prioritera i stället ljudsvansar och bättre varning. |
| Dynamics | Jämför samma figur som nya slag, Accent respektive Ghost. Introducera ett val åt gången. Lyssna särskilt på intensitet och befintlig Humanize. |
| Senare | Prova svar över flera takter och två chops, därefter Groove och eventuell extraktion av timing och dynamik. Behåll History och tidigare planer som separata frågor. |

**Stilar.** Four on the floor, offbeat och backbeat kan kombineras till en utgångspunkt för exempelvis house. Habanera kräver ett preciserat rytmval. Bossa nova och dembow bygger på samspelet mellan stämmor. Broken beat, boom bap, techno och jungle rymmer stor variation. Testa därför arbetsuppgifter som *ge kicken plats* eller *svara i slutet*. En stiletikett säger för lite om en enda rad med steg.

## Så avgör vi om funktionen är värd platsen

1. **Preview 44 på telefon.** Prova 01–04 i den tidigare testlistan. Kontrollera hur tydliga Use track, Add och Fits är. Anteckna om korta chops kapas och om en delad fras är lätt att upptäcka.
2. **Fristående jämförelse.** Prova 01, 03 och 06 med samma korta ljud och puls. Växla ordning nästa gång och tillåt svaret *ingen skillnad*. Prova 09 med din egen paus i åtanke. Vilket resultat hade du behållit? Provet är öppet och visar alternativen. Det visar en preferens, inte ett vetenskapligt belägg för bättre groove.
3. **Efter en godkänd prototyp.** Skapa samma figur manuellt och med Pattern. Jämför tid, feltryck och antal korrigeringar. Upprepa med ett längre chop och en äldre projektkopia. Kräv oförändrade egna steg, hörbar överensstämmelse mellan förslag och Apply samt säker Cancel, Undo och återöppning innan fler val läggs till.

# Teknisk bilaga och verifiering

## Var funktionerna hör hemma i Preview 44

- **Spelaren.** EUC i `chipnomad_lib/playback.cpp` återtriggar noter. I Evolve gör `phrase_euclid.h` en plan för Fill med skyddade egna steg, rotation och reservregel. `phrase_accent.inc` markerar Beat, Offbeat och 3+3+2 utifrån källraden. Behåll de levande förloppen där.
- **Redigering.** Manuell Autofill i `tracker/src/touch_batch.h` använder intervall och antal på varandra följande träffar. RhythmSuggestions i `touch_suggest.h` använder redan Euclid::pulse, ljudval, StepMask, kontroll av ärvda parametrar och varning för ljud som kan kapas. Använd denna försiktigare väg för nya noter. Dagens Even utgår från markeringens bredd. Fill i Evolve räknar över den klingande cykeln.
- **Pekskärm.** `touch_batch.inc` och `touch_suggest.inc` hanterar val och kontroll av aktuell redigering. RhythmPreview utgår från en kopia. Föreslagen mall är en temporär uppsättning målplatser. Förankra den vid frasens första taktstart i det avgränsade 16-stegsprovet. En markering som börjar på 06 ska därför bara kunna lägga till 07 och 13 i Tresillo.
- **Skydd.** Pröva bara tillåtna rader. Behåll spärrar för Evolve, rad-FX, ärvt instrument och ärvd nivå. Vald Slice ska kunna följa med utan kopiering av annan automation. Granska `touch_reference.h` före kombination med andra spår. Delade fraser, Cycle med blandade träffar, hopp och ändrad steglängd kräver extra försiktighet. Kontrollera källan igen före Apply.
- **Kostnad.** En 128-bitars mall upptar 16 byte. En fast variant kräver en genomgång av högst 128 steg. Leta inte igenom rotationer på ljudtråden. Inget nytt projektfält behövs för att skriva vanliga noter. Faktisk belastning på en telefon är omätt.

## Reproducera

Kör `sh tools/ambr_groove/patterns/run.sh` från projektroten med g++ för C++17. Provet anropar Even i redigerarens riktiga beräkning på syntetiska lediga steg, kontrollerar 707 264 rotationer och prövar spärrar i en separat modell. Jämför med `results.txt`. Antal distinkta rotationer för H jämnt spridda slag över N platser är N delat med största gemensamma delaren till N och H.

Kör `python3 tools/ambr_groove/patterns/check.py` med Playwright och Chromium. Nio par på fem bredder, två tysta WAV-filer och anropens tider över ett varvbyte har kontrollerats. HTML-provet använder högst 160 ms av egna ljud. Ingen APK, ljudbedömning, Androidemulator, fysisk telefon eller projektkonvertering ingår. Alla framtida etapper ovan är förslag.
