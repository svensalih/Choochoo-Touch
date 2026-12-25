# History i AMBR

**Förstudie på High · Preview 25a · d23cfb3f**

**Börja med att låta musikern fånga en tidigare takt på ett spår och göra en ny redigerbar Phrase.** Det löser ett problem som dagens Freeze lämnar öppet. En och samma not kan ha låtit olika varje gång den återkom. Den intressanta variationen kan ha passerat innan musikern hann reagera.

[Prova den ljudlösa modellen](../tools/ambr_history/model.html). Välj Cycle 4 och jämför med Freeze. Gå tillbaka till History, tryck Save as Phrase och ändra en av de fyra nivåerna. Modellen visar tre separata prov, utan någon anslutning till appen. Inga projekt eller ljud sparas.

## Ett konkret musikaliskt val

Tänk dig en hi-hat på T2. Du gillar hur de fyra anslagen tonade bort för två takter sedan. Under tiden har du fortsatt jobba på basen på T3. Du vill få tillbaka hi-hatens rörelse och behålla det du nyss gjorde på basen.

| Du vill | Val som passar |
| --- | --- |
| Hålla kvar en bra nivå just nu | Befintlig Freeze. Unfreeze släpper fram utvecklingen igen. |
| Redigera just de slag du nyss hörde | Föreslagen History på T2. Spara de spelade anslagen i en ny fras. |
| Bevara hela klangen med Age, filter och effektsvansar | En ljudupptagning. Dagens Resample måste startas i förväg. Ett kort ljudminne kan utredas senare. |
| Spola tillbaka hela låten och fortsätta från exakt samma läge | Kräver även klockor, tidigare händelser och ljudprocessernas tillstånd. Fortfarande ett forskningsmål. |
| Ta tillbaka en felredigering | Befintlig Undo. |

**Värdet ligger i att kunna välja efteråt.** Om musiken består av ett statiskt mönster som upprepas identiskt räcker vanlig kopiering. History blir särskilt användbart när samma källrad återkommer med olika styrka eller när Cycle fortsätter över taktgränsen. I en ny kopia kan du flytta ett enda slag och senare sätta ny Evolve på frasen. Det startar en ny utveckling.

## Vad försöket visade

[Provkod](../tools/ambr_history/probe.cpp) och [mätvärden](../tools/ambr_history/results.txt). Linux, C++17, verklig motor och numeriska testdata. Inga testlåtar, inga utgående ljudfiler och ingen fysisk telefon. Försöken läser anslagsfaktorer eller jämför digitala värden. De mäter inte hur stora skillnaderna upplevs.

### 1. Sista läget och hela takten

Ett fristående sample med Volume 100 på rad 01, Memory 60 %, Healing 4 turns och Cycle 4. Under en takt i 80 BPM startade källraden fyra gånger. Efter sista slaget använde provet motorns frysta radvärde och befintlig Save as Phrase. Den nya frasen spelades i nästa kedjeposition.

| Andel av anslagsstyrkan | 01 | 05 | 09 | 13 |
| --- | ---: | ---: | ---: | ---: |
| Första takten | 100 % | 85 % | 70 % | 55 % |
| Kopia av slutläget | 55 % | 55 % | 55 % | 55 % |
| Försökskopia med en rad per anslag | 100 % | 85 % | 70 % | 55 % |

**Detta följer dagens Freeze-regel.** Samma källrad har en sparad belastning. Att lagra fler ögonblicksbilder en gång per takt ger fortfarande bara ett värde för den raden i varje bild.

I en separat kontroll läste provet det spelade värdet för varje förekomst och använde [renderFrozenPhrase](../chipnomad_lib/phrase_evolve.h) för respektive rad. Resultatet lades i en fristående 16-stegsfras med Cycle och Evolve av. Försöksfrasen sparades och laddades genom CCT 31. Kontrollen gällde startposition på stegnivå, nivå vid anslag och bibehållen styrfaktor för Interaction. Den ursprungliga frasen var oförändrad.

| Cycle med Continue | Takt | Återlästa steg | Nivåer i procent |
| --- | ---: | --- | --- |
| 4 | 1 | 01, 05, 09, 13 | 100, 85, 70, 55 |
| 5 | 2 | 05, 10, 15 | 40, 40, 40 |
| 7 | 1 | 01, 08, 15 | 100, 85, 70 |

Alla 48 steg stämde för dessa tre fall. Största avvikelse i anslagsfaktor efter återläsning var cirka 0,0000076, motsvarande 0,00076 procentenheter. Cycle 5 visar varför historiken måste utgå från uppspelad position. Den andra takten börjar mitt i cykeln. En kopia som startar om på 01 ger fel rytm.

**Avgränsning.** Endast ett engångsljud på ett spår, med en källrad och utan förskjutning. Testprogrammet läste motorn efter varje steg. En app måste samla riktiga anslag i ljudmotorn, även när de kommer mellan två uppdateringar av skärmen. Fler instrument, chops, tidiga och sena starter, FX, ärvda värden och överlapp har inte verifierats för den här omvandlingen. Det första försöket att öppna provfilen föll på ett testprojekt med en spårkolumn och en layout som krävde åtta. Det slutliga filprovet behöll åtta kolumner och lämnade sju tomma.

### 2. Kan man återskapa hela låten genom att spela om den?

Tre instanser körde tolv takter med åtta spår, olika fraslängder, Cycle, länkad Drift, Age, Evolve med Memory samt båda Interaction-lägena. Två fick samma ändring av T1:s första rad från 100 till 12 före takt 4, med 256 respektive 117 ramar per anrop. Den tredje fick ingen ändring. Alla utgick från samma förutsättningar i samma Linuxbygge.

| Tempo | Jämförda kanalvärden | Avvikelser vid samma ändring | Avvikelser utan ändringen |
| --- | ---: | ---: | ---: |
| 80 BPM | 3 456 000 | 0 | 2 553 934 |
| 120 BPM | 2 304 000 | 0 | 1 701 934 |

Att starta en ny motor från början med frysta Evolve-värden från slutet av takt 9 gav andra värden än den spelade nionde takten vid båda tempona. Flera tillstånd ändrades samtidigt i detta prov. Det isolerar ingen enskild orsak.

**Slutsats.** En upprepning från känd start med kompletta, tidsatta indata är värd att pröva vidare. I det loggade provet tog själva renderingen cirka 1,92 respektive 1,34 sekunder av processtid för 36 respektive 24 sekunder ljud. Start, projektladdning och ljudutgång ingick inte. Det demonstrerar ingen omedelbar sökning på Android. [utilsRandom](../chipnomad_lib/utils.cpp) har dessutom ett delat statiskt tillstånd som gör parallell omspelning osäker för vissa slumpfunktioner. Provet omfattade inte dessa, MIDI, mikrofon eller externa ljudkällor.

### 3. Kan man höra precis det som spelades?

En separat cirkulär buffert tog emot motorns färdiga stereovärden i minnet. Tio läsningar per tempo, inklusive hela takt 9 efter tolv takter, gav exakt samma byte som referensen. För gamla och framtida intervall avvisades. Storleken var fyra takter plus 17 ramar för att provocera läsning över minnesgränsen.

Detta verifierar kopiering och gränskontroll i en tråd. Det återställer varken röster eller slumpförlopp. Trådsäker läsning medan motorn skriver, sömlös övergång och hörbarhet återstår. Använd inte mikrofon, Line In eller andra övervakade ingångar i en automatisk ljudhistorik. Om de redan är blandade med huvudutgången ska insamlingen stängas av eller en separat intern signal tas fram.

## Förslag till arbetsflöde

1. Välj spåret som redan ligger framför dig i Phrase. Öppna **Menu → History**. I [den befintliga menyn](../tracker/src/touch_tracker.inc) kan rubrikraden prövas som **Ph 20 · Evolve · History**. Testa textstorleken på smala telefoner. Ingen ny huvudflik eller permanent transportknapp behövs.
2. Visa de senaste kompletta takterna först. En rad per takt med exempelvis **2 bars ago · 6 s** och en liten markering per spelat steg. Beräkna tiden från ljudramar så att ett tempobyte inte ändrar gamla tidsangivelser. Lås listans referenstid medan den är öppen. En vald takt ska aldrig flytta sig under fingret.
3. Tryck på en takt för att höra den föreslagna kopian på valt spår mot **dagens** övriga spår. Växla vid nästa taktgräns. Märk förhandslyssningen **Phrase preview**. **Cancel** tar bort jämförelsen. Första isolerade motorprovet bör börja med stoppad transport tills påverkan på andra spårs minne har testats.
4. **Save as Phrase** skapar en ny fras i den valda positionen. Visa målspår, Chain och plats före bekräftelse. Använd befintlig väg för [separat kopia](../tracker/src/touch_song.h) och ett Undo-steg. Behåll källfrasen och andra förekomster. Blockera om målet ändrats, om en referens blivit ogiltig eller om det saknas plats.
5. Vid en senare utökning kan **Save as Sample** passa när en inspelad ljudreferens finns. Visa det bara om rätt ljud faktiskt är tillgängligt. Ett spårutdrag och en hel mix måste namnges tydligt.

**Stop bör behålla de senaste avslutade takterna** i samma session. Märk ny uppspelningsstart med ett nytt ID. Blanda aldrig två tagningar i samma takt. Vid projektbyte eller stängning rensas historiken. Spara bara det användaren uttryckligen valt. En ändrad bas på T3 ska inte i sig spärra en användbar hi-hat på T2. Kontrollera berörda beroenden lokalt. Vid osäker identitet efter byte av sample eller instrument ska förhandslyssning och sparande spärras.

## Teknik och minnesbudget

| Alternativ | Kostnad | Vad som kan återskapas |
| --- | ---: | --- |
| 64 enkla lägesbilder för åtta spår | 76 KiB | Tid, referenser och senaste Evolve-avläsning. Saknar enskilda upprepningar. |
| Händelser per anslag, föreslagen budget | 256 KiB | 64 takter × 8 spår × 16 platser × 32 byte. Tillkommer index, revisionsdata och arbetskopior. |
| Stereo från färdig mix, 48 kHz float32 | 8,79 MiB för 24 s | Ljudet under åtta hela taktlängder vid 80 BPM. Vid öppning mitt i en takt kan bara sju hela takter finnas kvar. |
| Samma ljud för 64 takter i 80 BPM | 70,31 MiB | Cirka 3 min 12 s mix. Åtta separata stereospår kräver åtta gånger så mycket. |
| Kopior av Project, Age och PhraseMemory | 678 MiB för 64 bilder, avrundat | Fortfarande ofullständigt. Inga djupa kopior av pekade resurser eller hela DSP-kedjan. |

Den första raden bygger på provets Point på 1 216 byte, inklusive åtta EvolveReading på 140 byte vardera. Sista raden bygger på uppmätta 6 889 056 + 2 105 616 + 2 115 568 byte per bild i Linuxbygget. Ljudstorlekar är beräknade. Händelsebudgeten är ett designmål. Verifiera storlekar, fördröjning och marginal på ARM64. En buffert på 256 ramar vid 48 kHz ger 5,33 ms för all ljudbehandling. [Preview 25a](../TESTING.md) hade redan enstaka tidsöverskridanden i Linux.

### Var informationen finns

- **Original.** Project och [CCT](../chipnomad_lib/project_io.cpp) innehåller användarens musik och valda frysta värden. [Undo](../tracker/src/edit_history.cpp) har separata budgetar för redigeringar och resurser. Håll uppspelningshistoriken utanför båda. Den föreslagna fasta frasen ryms i befintliga radfält för de testade värdena.
- **Musikaliskt läge.** [EvolveMemory](../chipnomad_lib/chipnomad_lib.cpp) räknar per spår och fras. [PhraseMemory](../chipnomad_lib/phrase_memory.h) innehåller även ännu olästa frysta nivåer, vila och provlyssning. [Age](../chipnomad_lib/synth/sample_age.h) har historik per spår, instrument och chop. [Interaction](../chipnomad_lib/interaction.h) har styrka, avklingning och beslut. Senaste procentvärdet räcker inte för att fortsätta ett förlopp.
- **Uppspelning.** [PlaybackState](../chipnomad_lib/playback.h) innehåller Cycle-fas, tidiga läsningar och väntande händelser. [Drift](../chipnomad_lib/drift.h) har sin egen tidslinje. Klingande röster, effektsvansar, filter och ljudkällor måste hanteras separat. Ingen rå kopiering av motorns pekare.
- **Tid.** Utgå från transportens 24 tick per beat och 96 tick per 4/4-takt. Förankra startgränser i verkligt renderade ramar, med sessions-ID och monotont taktnummer. Använd halvöppna intervall. Märk ett slag vid faktisk start efter fördröjning och spara även dess nominella källrad. I motorn kan status publiceras före fördröjd noteOn. Att läsa skärmen en gång per takt kan förlora anslag. Ett lokalt frasbyte på ett spår är ingen global taktgräns.
- **Realtid.** En möjlig prototyp skriver fasta poster på ljudtråden med ett förallokerat, enkelriktat köflöde till en arbetstråd. Publicera färdiga takter med sekvensnummer och kopiera vald bild till en egen oföränderlig plats. Inga lås, filanrop, dynamiska allokeringar eller väntan i callbacken. Vid överflöde ska takten markeras som ofullständig och uppspelningen fortsätta. Håll provlyssning, interna renderingar och export utanför inspelningen.

### Viktigaste avgränsningen

En kopia måste veta vad som redan ligger i noten. Fäst bara frasens eget bidrag. Om dämpningen från en aktiv Interaction-mottagare bakas in i volymen kan den påverkas två gånger. Detsamma gäller Swing, Drift och transponering. Behåll separat styrnivå för källspår enligt [Preview 25a](../ARCHITECTURE.md). Riktig jämförelse under spelning behöver isolera Age, Healing och mottagarnas historik. Cancel kan inte göra redan hörda slag ogjorda.

## Beslut och nästa prov

**Rekommendation på Extra High efter telefonprovet och nytt klartecken.** Gör först ett fristående motorprov för en takt på ett spår med engångsljud och chops, Memory, Velocity och Cycle. Börja med normal hastighet, en 16-stegs målplats och högst ett anslag per steg. Ingen automatisk förkortning av en längre fras. Visa tydlig begränsning vid överlapp, ofullständiga takter, förändrade källor eller funktioner som inte kan representeras rätt. Det är en avgränsning av History-provet. Befintliga musikfunktioner ska finnas kvar.

Krav före eventuell integration i appen:

- Rätt källrad, instrument, chop, not och styrfaktor i samtliga testade starter, även över en Cycle- och Chain-gräns. Kontrollera också vila, tidiga och sena slag samt ändrat tempo. Underkänn felplacerade eller förlorade slag.
- Samma planerade respons på länkade spår utan dubbel påverkan. Testa Cancel, Undo, full fraspool, ändrat sample, omladdning och delad Chain. Källprojektet ska vara oförändrat efter avbrutet val.
- Jämför samma körning med insamling av och på. Kräv identisk ordinarie utgång, inga tillkommande allokeringar på ljudtråden och mätningar på telefon innan beslut om standardläge.
- Låt musikern hitta en händelse från två respektive åtta takter tillbaka utan att räkna frasnummer. Jämför tiden och antalet fel med manuell programmering. Om det viktiga visar sig vara ljudklangen, prioritera ett kort ljudminne före fler händelsetyper.

På längre sikt kan exakt fortsättning utredas som en kombination av återställningspunkter och tidsatta händelser. En sådan lösning behöver testas mot obruten rendering även efter ändringar, loopgränser och riktiga ljudkällor. Ingen automatisk lagring av hela låtar, nya filer på telefonen eller ny APK ingår i denna förstudie.
