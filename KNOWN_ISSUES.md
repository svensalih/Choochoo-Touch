<a id="step-51"></a>

## Preview 51 · Timing, effekter och Evolve

- **Spara först en kopia.** Ett projekt med en sparad förskjutning i Beats använder CCT 46. Preview 50 kan inte öppna den filen. Att enbart visa ett äldre tidsvärde i Beats ändrar inget i projektet. Ett nytt sidodrag i den vanliga Phrase-vyn använder fortsatt ms eller ticks.
- Börja med ett engångsljud eller chop, eget instrument, tydlig nivå och sex ticks per steg. Annan hastighet, vissa Tables, ytterligare radkommandon, Loop eller Stretch kan begränsa timingen. En tidigarelagd not kan inte börja före Play. På samma spår kan ett sent slag sammanfalla med ett annat.
- Varje egen sändning behöver en FX-plats på raden. FX full skyddar befintliga värden. Hörbarheten beror på effektreturen i Mixer. Äldre projekt med sändningar och samtidigt aktiv timing, Drift eller Evolve kan låta annorlunda eftersom de raderna nu kan delta i förskjutningen eller urvalet.
- Evolve på en delad fras gäller alla länkar. Använd Make unique i Chain om du vill ändra en förekomst. Apply bekräftar ändringen i projektet. Spara även projektet till fil.
- Separata testbyggen har olika signeringsnycklar. Installation, ljudkvalitet, uppspelning under pekgester och läsbarhet på fysisk telefon behöver provas. [Testlista](docs/AMBR-Preview-51-Testlista.html)

<a id="pattern-50"></a>

## Preview 50 · Human i Autofill

- Använd Pattern eller Euclidean med 16 steg, Cycle av eller 16, en kompatibel engångssampling eller ett chop och sex ticks per steg. Förhandslyssning kräver en befintlig fras. Vissa Tables, tempoeffekter, Loop eller Stretch kan blockera funktionen. Amount 0 % tar bort Human ur förslaget.
- Den visade gränsen gäller per slag. Vid svag Accent, små värden och ärvda nivåer kan variationen i styrka bli liten eller utebli. En tidig första not kan tidigast höras vid Play. Lyssna även över nästa taktstreck.
- Tidskontrollen gäller den aktuella spårklockan och den kända övergången. Framtida tempoändringar, andra användningar av en delad fras, dynamiska effekter eller andra spårinställningar kan ändra utfallet. Tail risk är en uppskattning av om ett längre ljud kapas. Välj Make unique i Chain om bara en förekomst ska ändras.
- Human är en statisk redigering. Förslagsnumret finns under redigeringen. Projektet sparar de färdiga noterna, nivåerna och tiderna. Separata testbyggen har olika signaturer. Installation, ljudkvalitet och pekkomfort på fysisk Androidtelefon återstår. [Telefonprov](docs/AMBR-Preview-50-Testlista.html)

<a id="pattern-49"></a>

## Preview 49 · Swing i Autofill

- Pattern och Euclidean kräver 16 steg med Cycle av eller 16. Precis som tidigare kräver förhandslyssning en existerande fras. Använd en kort engångssampling eller ett chop utan Stretch, Loop eller Tables och en jämn klocka på sex ticks per steg. Avvikande hastighet, vissa effekter och modulation kan blockera timingen.
- Swing följer projektets tempo. Visade ms är en beräkning utifrån projektets klocka. Rutorna avrundar till högst en decimal. Redan köade slag, tempoeffekter, Drift och Evolve kan påverka det hörda utfallet. Mätningarna är gjorda i ljudmotorn på dator.
- En befintlig swing på spår eller projekt kan blockera tillägget. Välj Straight för att använda befintlig inställning. Swing som sparats på raden har företräde framför en senare spårändring. Step Editor visar bara radens separata finjustering. Använd Swing → Selection för att läsa radens swing.
- Shared betyder att ändringen hörs på alla platser som använder frasen. Råd och kontroll av ärvd swing samt Tail risk utgår från valt spår och aktuell förekomst. Andra användningar kan ha andra inställningar. Välj Make unique i Chain om ändringen bara ska gälla här.
- Testpaketet har egen temporär signatur. Installation, ljud på fysisk Androidtelefon, längre lyssning och pekprecision återstår. [Telefonprov](docs/AMBR-Preview-49-Testlista.html)

<a id="pattern-48"></a>

## Preview 48 · Groove i Autofill

- Pattern använder 16 steg med Cycle av eller 16. Förhandslyssning kräver en existerande fras. Shared påverkar samtliga förekomster av frasen. Efter Apply redigerar du vanliga steg. Groove-panelen är till för nya tillägg.
- Fin timing kräver en kompatibel engångssampling eller ett chop, sex ticks per steg och normal spårhastighet. Loop på instrumentet, Stretch, vissa avspelningsalgoritmer, modulation, Tables, gridstyrande FX eller avvikande liveklocka kan blockera förskjutningen. Välj Straight för att använda enbart Pattern och Accent.
- Steg 01 kan inte börja före kallstart. Senare varv kan börja tidigt. Redan köade anslag kan behöva passera innan en justering hörs. Tidigare swing och Drift kan ändra den hörbara summan. Vyn visar det nya tillägget i ms.
- Tail risk uppskattar ljudlängd vid källans frekvens och avstånd mellan kända slag. Kontrollen avser vald förekomst, ett känt varv eller första skrivna slaget i direkt följande fras på Song-vägen. Tonhöjd, effekter, dynamisk Drift och Evolve, fasskillnader, manuella hopp, andra användningar av en delad fras och efterföljande tempoändringar kan ändra resultatet.
- Befintliga projektfält för fin timing kan välja CCT-format 33 vid sparning. Arbeta på en kopia om du även använder äldre versioner. Installationsprov, längre lyssning och pekprecision på telefon återstår. Varje testbygge har en tillfällig signatur.

<a id="pattern-47"></a>

## Preview 47 · Accent

- Pattern använder 16 steg med Cycle av eller 16. Förhandslyssning kräver en redan skapad fras. Ändringar av en delad fras hörs på alla platser där den används.
- Om en vald figur saknar både betonade och svaga nya slag samtidigt visas No contrast. Vid låg grundnivå kan avrundning ge samma resultat. Shuffle lämnar fördelningen kvar om inget nytt förslag med kontrast hittas inom 64 försök.
- Skyddet för ärvd volym avser dämpning jämfört med Flat vid kända övergångar i Song och Chain. Vid Cycle Continue 16 och osäker slutposition kan hela förslaget få jämna nivåer. Manuella hopp, liveköer, effektstyrd uppspelning och senare omarrangering kan ge andra följder. Kontrollera särskilt nästa not om Volume är tomt.
- Testbyggen har tillfälliga signaturer. Behåll tidigare installation och säkerhetskopiera egna projekt. Installation och musikaliska lyssningsprov på fysisk telefon återstår.

<a id="pattern-46"></a>

## Preview 46 · Shift och Euclidean

- Pattern kräver 16 steg med Cycle av eller 16. På andra längder finns Suggest rhythm. Grid delar en takt i raka fjärdedelar, åttondelar eller sextondelar. Vid vissa antal slag blir placeringen identisk. Shift ±8 ger samma rotation.
- Tail risk uppskattar speltid vid källans samplingsfrekvens med sex ticks per steg. Pitch, envelope, tempoändringar, timing, loopar och effekter kan ändra den hörbara längden. Pattern varnar över taktgränsen bara när samma fras väntas igen. Den första möjliga kollisionen visas.
- X gäller under pågående redigering. Apply skriver de nya noterna. En delad fras påverkas på alla sina platser. På tom Chain-plats skapas frasen först vid Apply och Play saknas i utkastet.
- Testnyckeln är tillfällig. Välj ett bygge per telefon. Installationen, läsbarheten och ljudet på fysisk telefon återstår att kontrollera.

<a id="pattern-45"></a>

## Preview 45 · Pattern

- [Förstudien inför Preview 46](docs/AMBR_PATTERN_SHIFT.md) visar en lucka i **Tail risk**. I en tom fras kan två föreslagna slag kapa varandra utan varning. Vid 80 BPM, sex ticks per steg och loopad Tresillo ryms 750 ms från 13 till 01. Prova med ett 800 ms långt ljud. Själva varningslogiken är kontrollerad i kod, den hörbara effekten återstår att bedöma på telefon.
- Kräver 16 steg och hela frasen spelbar, med Cycle av eller 16. Använd Suggest rhythm på andra längder. Pattern använder en fast placering i frasen. En delmarkering begränsar vilka steg som får ändras.
- **X** gäller bara den pågående jämförelsen. Egna extra noter behålls och spärrade mål hoppas över. Räkningen visar steg i markeringen. Swing, Drift och Evolve kan påverka vad du faktiskt hör.
- **Shared** betyder att samma fras används på fler ställen. Använd Make unique i Chain för en lokal variant. På en tom plats i Chain går det att skriva med Apply, men Play för jämförelsen kräver att frasen redan finns.
- En lång sampling kan kapas när nästa slag spelas på samma spår. Tail risk är en uppskattning. Lyssning, pekgester och installation på telefon återstår. Olika testnycklar för samma paket kan hindra uppdatering mellan lokalt bygge och Actions.

## Preview 44 · Referensspår

- Between och With utgår från skrivna steg under den valda frasens första genomspelning från aktuell Song-rad. Uppspelning startad på annan rad, nästa varv med Continue, ändrad hastighet, Swing, Drift, Evolve, Tables, mute och effekter kan ge en annan hörbar relation. En not på samma steg behöver inte börja i samma millisekund.
- Om en källrad träffar både slag och lucka inom frasen kan inget entydigt förslag ges för den raden. Redan skrivna slag och skyddade pauser begränsar antalet tillägg. Ett spår som använder målfrasen kan inte vara referens. Kontrollera delning med Make unique.
- Separat testsignatur. Kontrollera svarstid vid spårval, läsbarhet och hörbar effekt med egna samplingar på fysisk telefon. Preview 43:s begränsningar om Tail risk och nya, ännu oskapade fraser gäller också.

## Preview 43 · Rytmförslag

- Jämförelse med Play kräver en redan skapad fras. En tom plats i Chain kan fyllas med Apply. En delad fras påverkar samtliga referenser. Använd Make unique i Chain för en lokal variant.
- **Tail risk** uppskattar längden från originalets samplingsfrekvens och uppspelningsfönster vid sex ticks per steg. Pitch, envelope, effekter, avvikande timing och nästa fras kan ändra den hörbara längden. Ett senare slag på samma spår kan kapa ett tidigare ljud även utan varning.
- **X** skyddar en paus under den aktuella jämförelsen. Referensspår, ljudanalys och automatisk justering av timing ingår inte. Känsla, latens och ergonomi på telefon återstår att bedöma.

## Preview 42 · Connect

- Börja med Save As. Preview 41 kan inte öppna CCT 45. De separata testpaketen kan använda samma arbetsmapp om du väljer den. Installera en enda variant av Preview 42 eftersom lokala byggen och GitHub kan använda olika testcertifikat.
- Ett enda planerat extraslag mellan två skrivna toner behövs för riktad rörelse. Flera extraslag, pågående Evolve Pitch och osäkra mål lämnar Near aktivt i mellanrummet. Connect håller sig inom markeringen och spelar aldrig mot ett antaget mål i nästa fras. Steps visar målet eller en fryst tidpunkt. Kraftig timingförskjutning kan ändra den hörbara ordningen.
- Använd en stämd sampling. Relative för chops och Mutation kan användas med Near eller Wide. Bedöm klang, täta slag, gränssnitt och latens på en fysisk telefon.

## Preview 41 · Accent

- Gör en kopia med Save As innan du sparar med Accent. Projekt i CCT 44 kräver Preview 41 eller senare. Installation, lyssning och fysisk pekskärm återstår att verifiera. Testsignaturen gäller det enskilda bygget.
- **No contrast** avser de spelbara positionerna vid full täthet. Det går att ha kontrast i planen även om det första betonade extraslaget ännu inte kommit in. Vila i Activity och andra effekter kan göra skillnaden svårare att höra. Med Recovery Off kan man lyssna på det fullt utvecklade läget.
- Mönstren utgår från ett rutnät med fyra steg per pulsslag. 3+3+2 avser åttondelar. En kort Cycle återgår till första källsteget vid varje omlopp. Växling under uppspelning påverkar nästa anslag.
- Ghost och redan svaga ljud kan bli mycket tysta tillsammans med hög mängd. Prova Ghost Off och 50 % Accent först. Steps visar mål eller fryst ögonblick före andra spårs påverkan.

## Preview 40 · Euclid

- En äldre app kan sakna stöd för CCT 43. Testa i en kopia med Save As. Utan aktiv Euclid i någon fras använder AMBR tidigare formatval.
- Auto jämför jämnhet på det skrivna stegnätet vid full täthet. Delsteg på väg mot målet kan vara ojämnare än i Current. Rotationer kan låta likadant om många platser är låsta. Urvalet avser hela frasen eller Cycle med markeringen som begränsning.
- Scale kan behöva hoppa över en källa efter transponering eller byte av grundton. Då kan färre slag vara möjliga. Steps visar första målet eller fryst tid. Lyssna även efter hur egna tidsförskjutningar påverkar rytmen.
- Installationen, reglagen, uppspelning under snabba ändringar samt längre lyssning på telefon återstår. Tillfällig testsignatur och separat paket för 40.

## Preview 39 · Steps i Fill

- Target avser första fulla läget. Frozen följer sparad tid. Listan varken loggar redan hörda anslag eller följer efterföljande Mutation-varv i realtid. Cycle visar källraderna. Gå tillbaka till Fill och öppna Steps på nytt efter en inställningsändring.
- Vid Scale avser en visad ton beräkningen för valt instrument och vald Chain-position. Relative anger ett intervall. En senare ändring av tonart, instrument eller transponering kan påverka resultatet.
- Telefonkontroll av den nya vyn och utvärderingen av täta anslag från 38a återstår. Det lokala testpaketet har en tillfällig signatur och kan installeras parallellt med 38a.

## Preview 38a · Kvar att bedöma

- Två anslag på samma spår inom samma tick kan hamna tätare än motorn klarar exakt. Vid 80 BPM och 12,5 ms mellan två testimpulser kom den andra 10 ms sent. Båda hördes. Vid 27,5 ms i jämförelseprovet låg båda rätt.
- Cancel efter ett slags ursprungliga tidpunkt kan låta ett redan köat sent slag höras en gång. Nästa varv återgår till sparad timing. Schemaläggningen är oförändrad i 38a.
- Vid stopp kan editorn inte förutse framtida hastighets- eller groove-kommandon. Under uppspelning avser indikeringen valt spår. En annan förekomst av samma fras kan ha andra villkor. Sparade långa tider kan begränsas av tempot vid uppspelning.
- Androidinstallation, gester, batteri, faktisk latens och längre lyssning på telefon återstår. Enstaka ljudblock tog längre tid än sin tidsbudget på testdatorn. [Mätvärden](tools/ambr_stability/preview38a.txt)

## Preview 38 · Reproducerade i stabiliseringsanalysen

- Vid 80 BPM kan en liten sidodragning i en utskriven not på ±375 eller ±750 ms tvinga värdet till ±250 ms. Undvik att dra dessa noter före rättning. Använd Menu → Undo vid oavsiktlig ändring.
- En kort inledande sidoförflyttning kan låsa en scrollgest på noten till timingredigering. Scrolla gärna i Instr eller Volume.
- Noll ticks kan dölja förskjutningar i ms även vid flerval. Enbart visningsbyte bevarar värdet. I ett groove med fem eller sju ticks per steg gav en ändring i ms ingen hörbar förskjutning i provet. Hela ticks fungerade.
- [Resultat, avgränsningar och råd](docs/AMBR_STABILITY_PREVIEW38.md). De fyra editorproblemen ovan gäller Preview 38 och har rättats i 38a.

## Preview 38 · Step Editor

- Visningen avser notens egna ticks, finjustering och i normalvyn den beräknade Evolve-rörelsen. Det är ingen mätning av faktisk ljudutgång. Swing, Drift, tillfälliga uppspelningsgränser och kollisioner på ett enstämmigt spår kan påverka vad som hörs. Evolve kan fortsätta modulera grundvärdena under redigering.
- För exakt timing i ms krävs en kompatibel fristående samplenot eller chop. Övriga noter får heltalsticks. I ett blandat urval används hela ticks för alla. Start och Pitch följer motorns regler för samplens hastighet, loop, effekter och Tables. n/a anger att valet saknar stöd. Ett redan aktivt radkommando kan också begränsa utfallet.
- Start kan flyttas högst 50 ms och högst en fjärdedel av ljudområdet. Minst 5 ms måste finnas kvar. Vid flera val gäller det kortaste tillåtna intervallet. Tryck på siffran för att se intervallet.
- Installationen, läsbarheten på telefon, hörbar latens och gester under längre uppspelning återstår att kontrollera. Testpaketet installeras separat från Preview 37.

## Preview 37 · Print to Phrase

- Första versionen avser ett spår med fristående samplenoter och chops i en vald Chain-rad. Under tagningen krävs samma fras och transponering. Blandade fraser med t.ex. syntar, ärvda fält eller avancerade radkommandon kan nekas. Prova från stopp för att loopa bara den valda frasen.
- Ett längre resultat förlänger aktuell Chain-rad. Andra spår fortsätter följa sina egna längder. Tidiga och sena slag påverkas av vad som spelas precis före och efter kopian. Vid kollisioner gäller fortfarande spårets enstämmiga uppspelning.
- Print sparar sequencervärden. Externa bidrag från bland annat Drift, Interaction, Age och mixern kan ändra hur kopian låter. Vid behov av hela ljudsignalen används resampling.
- Androidinstallation, gesthantering, faktisk latens och längre användning med flera samtidiga spår återstår att kontrollera på telefon.

## Preview 36a · Verifiering på telefon återstår

De tre fallen i analysen av Preview 36 har rättats och jämförts i värdprovet. En upprepad Cycle-rad har en enda markering även när den ibland vilar och ibland spelar för nästa not. Då visas inget x för hela raden. Kopian kan behålla den villkorliga vilan. När uppspelningen är stoppad utgår förhandsvisningen från den valda platsen i Song med normal loop och ingångsfas noll. Live-köer och senare ändringar i arrangemanget kan ge andra följdnoter. Verifiera med egen musik på Android.

[Åttaspårsprovet](TESTING.md#preview-36a) registrerade sena buffertar i både 36 och 36a. 36a hade fler totalt och resultaten varierade mellan omgångarna. Kontrollera särskilt ljudavbrott under längre redigering på Android. Inget emulator- eller telefonprov har genomförts för 36a.

## Preview 36 · Stabiliseringsanalys av Evolve

[Reproduktion och mätvärden](docs/AMBR_STABILITY_PREVIEW36.md). Gäller Preview 36. Se rättningarna i 36a ovan.

- **Freeze → Unfreeze → Cancel** kan ändra var Evolve befinner sig under pågående uppspelning. Spår som använder samma fras kan förlora tidsavståndet mellan sina variationer. Tryck Cancel medan Freeze fortfarande är på om du bara vill provlyssna.
- **Rest** kan höras även i en omvandlad kopia när följande not ärver instrument eller volym. Ange båda på den följande noten.
- **~ Changed** kan ligga kvar vid byte av spår när samma fras använder olika kvantisering. Beräkningsfelet är uppmätt. Det fullständiga skärmbytet på Android är oprövat.
- Korta toppar över buffertens tidsbudget på delad Linuxvärd. Kontrollera om faktiska ljudavbrott uppstår under spelning på telefon.

## Preview 36 · Scale

- Telefonprov återstår. Felaktig Root Note, ostämda ljud och ackord kan låta fel även med rätt tonart. Relative behåller en chop och flyttar det ljud som finns där. Det finns ingen separat automatisk tonanalys för varje chop.
- Vid saknad grundton anges den i Instr. Avsluta utkastet först. Välj annars Relative. Free måste ersättas med en faktisk skala. För få tillåtna toner kan ge färre extraslag eller samma resultat för Near och Wide.
- Vanliga begränsningar för Fill gäller, även vid ärvda effekter. Ett nytt slag kan korta föregående ljud. Pitch påverkar samplingshastigheten och därmed längden. Kontrollera särskilt delade fraser med aktiv tonartskvantisering eller FX som ändrar den under uppspelning. Utskriven ton gäller den valda placeringen.
- Preview 35 kan inte öppna CCT 42. Säkerhetskopiera äldre projekt med Save As. Testpaketets signatur är tillfällig.

## Preview 35 · Mutation

- Antalet valbara extraslag kan vara mindre än antalet luckor. En lucka vid en ofullständig not eller frasgräns kan sakna ett säkert alternativ. Två olika instrumentnummer eller chops kan ge nästan samma ljud.
- Ett byte kan infalla när ett steg vilar under Recovery eller mitt i en längre fras. Prova först Recovery Off. När Amount, Every, Duration eller underlaget ändras räknas variationen från den aktiva speltiden. Flera källor kan därför ändras samtidigt vid själva redigeringen.
- Freeze sparar tid och regler för den delade frasen. En senare ändring av källnoter, samplingar eller chops kan ändra ljudet. Save as Phrase skriver en fristående följd av noter med delade instrument. Använd resampling för att bevara själva ljudet.
- Äldre versioner kan inte läsa CCT 41. En fryst eller tillfälligt overksam Mutation räknas fortfarande. Använd Save As på en separat kopia. Praktisk utvärdering av pekytor, klick, långa ljud, minne och latens på telefon återstår.

## Preview 34 · Existing

- Vissa luckor får samma ljud som Repeat. Nästa ofullständiga rad eller fras kan ärva instrument, styrka eller Slice. I dessa fall tillåts endast källor med motsvarande värden. Ljud med samma not och instrument räknas tillsammans även vid olika volym. Två olika instrumentnummer kan låta likadant.
- Längre ljud kan kapas när ett nytt slag startar på samma spår. Kontroll på telefon återstår, särskilt vid snabba byten under uppspelning och vid delade fraser.
- Preview 33 kan inte läsa CCT 40. Använd **Save As** och behåll originalet. En fras med Existing i Bypass räknas fortfarande. Byt alla sådana fraser till Repeat för att spara ett projekt med Fill som CCT 39.

## Preview 33 · Fill

- Ett nytt slag startar om rösten på samma spår. Lyssna särskilt efter avbrutna utklingningar och klick på längre ljud. Telefonprov med flera spår, pekreglage och äldre projekt återstår.
- [Källkrav och avgränsning](docs/AMBR_EVOLVE.md#fill-33). En avsiktlig paus ser ut som en ledig ruta. Begränsa markeringen för att behålla pausen. Räknaren avser valbara källrader inom Cycle i det aktuella ögonblicket.
- Freeze håller förloppet på plats. Redigering av rytmen eller samplet kan förändra resultatet. Använd Save as Phrase för en fristående rytm. Den delar instrument med originalet. Ärvt spår-FX, Age, Drift och Interaction kan påverka vad som hörs.
- Preview 32 kan inte öppna CCT 39. Använd Save As på en kopia innan du sparar Fill.

## Preview 32 · Evolve Activity

- Telefonprov av ljud, pekytor och äldre projekt återstår. Spara som projektkopia. CCT 38 kan inte öppnas av 31g. Testpaketen installeras parallellt.
- Aktivitetens räknare visar ett ögonblick. Lång utklingning, ärvda parametrar och andra processer kan påverka vad som hörs. Befintlig begränsning för bland annat explicit SLI kvarstår. Protect styr endast Evolve Activity.
- När Build börjar om kan Rotate byta ut samtliga aktiva anslag i ett jämnt mönster. Använd Protect på viktiga slag. Wander kan ligga kvar flera förlopp. Välj Recovery över noll för fortsatt rörelse.

# AMBR 0.3.0 Preview 31g · Beat 1

- Med okänd puls ger provlyssningen upp till en halv sekund. Om både tempo och tonart saknas kräver instrumentets befintliga lagringsformat att du anger BPM eller tonart innan du kan spara en förflyttning. Beat Chop kräver alltid tempo.
- Manuell tidsinmatning utgår från trimmad start. Vid placering nära slutet kan provet bli mycket kort. Exact loop återställer ettan till trimstart. Ändrad trim kan kräva ny analys.
- En markerad etta i Sample info används för nya indelningar. Tidigare sparade chops och lokala inställningar i Evolve ändras inte. Välj Use i Evolve för att läsa in de aktuella värdena.
- Hörbara klick, lyssningslatens, upplevd precision och Androids kantgester behöver bedömas på telefon. Inga manuella telefon- eller emulatorprov är genomförda.

# AMBR 0.3.0 Preview 31f · Harmony

- Strict kan missa mjuka övergångar, korta ackord och mer komplexa klanger. More cuts kan föreslå extra snitt vid stark bas eller melodi. Lyssna på delarna och dra linjerna vid behov. Använd Manual för täta byten. Före Follow beat tillåts minst 320 ms mellan föreslagna inre snitt.
- Välj ett trimområde från en sekund upp till 60 s eller 16 MiB PCM per analys, det som nås först. Vid stereo 96 kHz är längsta tiden 43 s och vid 192 kHz 21 s. Vid fler än 128 delar måste du korta området eller byta läge. Ingen del kapas automatiskt.
- Follow beat kräver källtempo och förutsätter jämn puls. Kontrollera första slaget. Med högst 50 ms justering kan alla snitt ligga kvar.
- Apply ersätter tidigare chops och stänger av Stretch för alla fraser med instrumentet. Andra utkast försvinner när du lämnar Harmony. Använd Save As före test och Undo direkt i Sample om resultatet blev fel.
- Telefonprov återstår för klangbyten i verkliga inspelningar, hörbar precision, dragning och respons under samtidig uppspelning.

# AMBR 0.3.0 Preview 31e

- Beat utgår från en fast puls och fyra slag per takt. Smart Beat kan välja fel anslag i tätt ljud eller låta snittet ligga kvar när tempot rör sig mycket. Lyssna på första slaget och justera före uppdelning. Ingen automatisk tidssträckning.
- Beat och Smart Beat skapar ett nytt förslag när man byter läge eller indelning. Dra linjerna sist. Apply ersätter instrumentets gamla snitt och stänger av Stretch. Befintliga noter kan då spela andra ljuddelar. Använd Undo eller en projektkopia.
- Det finns plats för högst 128 delar inklusive eventuell upptakt. Vid en upptakt blir första hela slaget början av Chop 2. Intervall på högst 5 ms vid ytterkanterna går in i närmaste del.
- Telefonprov återstår för markörprecision, flöde, hörbar kvalitet, CPU-tid och lyssning under belastning. Kontrollera särskilt 128 snitt på långa stereoinspelningar.

# AMBR 0.3.0 Preview 31d

- En automatisk tonart är ett förslag. Relativ dur och moll kan förväxlas. Några få toner, trumslag och tonartsbyten räcker ofta inte för en säker bedömning. Enskilda ackord identifieras inte. Kontrollera även halvt eller dubbelt tempo och lyssna på första slaget.
- Informationen hör till en instrumentplats och det aktuella trimmade ljudet. Två separata instrument med samma WAV kan ha egna tolkningar. Äldre appar kan släppa den frivilliga informationen vid omsparning. Testa på en kopia.
- En lagrad analys identifieras med format, trim och 64 stickprov per kanal. En lokal ändring av PCM mellan stickproven i en externt ändrad fil kan undgå kontrollen. Välj Detect och spara om vid tveksamhet.
- Inget lyssningsprov eller test på fysisk Androidtelefon ännu. Kontrollera stora filer och täta byten under uppspelning. Se även begränsningarna från 31c.

# AMBR 0.3.0 Preview 31c

- Den rapporterade inspelningen fanns inte kvar. Prova egna ljud. Estimate är ett förslag och kan följa en underdelning eller en annan puls. Beat söker en jämn puls på ungefär 40–220 BPM. Ett enda tempo fungerar dåligt vid stora tempoväxlingar. Kortare ljud än 1,5 sekunder kräver ett manuellt värde.
- När ett Song beats-utsnitt inte ryms används radens fasta utsnitt eller originalet enligt tidigare uppspelningsregel. Rörliga markeringar förnyas på nästa användbara anslag.
- Enstaka tidsöverskridanden förekom i Linuxmätningen. Lyssningsprov, faktisk installation, Androidlatens och belastning vid långa samplingar på telefon återstår.
- CCT 37 kräver minst Preview 31b. Behåll tidigare installation och använd Save As med nya filer vid test.

# AMBR 0.3.0 Preview 31b

- Beat använder en jämn puls i 4/4 och kan välja upptakten, halvt eller dubbelt tempo. Kontrollera Hear beat 1 och justera markören. Variabelt tempo över en hel inspelning kräver ofta Transient i stället. Automatisk analys kräver minst 1,5 s. Beat stöder 8–192 kHz mono eller stereo.
- Valet av rutnät tidssträcker inte ljudet. Nästa not kan avbryta en bit. Pauser kan förekomma när projektet är långsammare. Ett område utan hela bitar kräver kortare längd eller ett bredare intervall.
- Källans identitet omfattar gränser och stickprov i PCM. En förändring mellan stickproven kan missas. Efter trim, ändrade chops eller ljudbyte kan det behövas ny analys i Beat. Frysta val kan falla tillbaka på ordinarie ljud om källan ändras.
- När flera instrument berörs måste alla spelbara källor ha användbara inställningar före Apply. Row byter referensrad. Etta och tempo gäller samma instrument i hela frasen. Två länkar till samma fras delar dess inställningar.
- Äldre versioner kan inte öppna CCT 37. Spara en kopia med Save As. Testpaketet installeras separat från 31a. Signeringen är för test. Telefonprov, ljudkontroll och mätning av toppminne och svarstid vid flera långa ljud återstår.

# AMBR 0.3.0 Preview 31a

- Transient uppskattar anslag utifrån förändringar i ljudet. Den kan missa mjuka attacker, blanda ihop täta slag eller markera brus. Högst 128 kandidater per instrument sparas. Det minsta avståndet är 50 ms och kan vara större vid låg samplingsfrekvens.
- Vid **0 hits – Free** används fria utsnitt inom sökområdet. Med fasta längder kan en träff falla bort nära To. Välj Natural eller kortare längd. Även vid Natural kan nästa not på spåret avsluta ljudet tidigare.
- Vid analys kan Free höras tillfälligt. Vänta tills räknaren visar dina träffar innan du fryser. Två likadana starter kan följa på varandra om bara ett alternativ är nåbart, exempelvis i början av uppgången.
- Trim, redigerat PCM eller ändrade chops kan göra en tidigare analys inaktuell. Källkontrollen använder stickprov. Ändringar mellan dem kan missas. Android kan analysera om källan medan projektet spelas. Frysta val med annan källidentitet kan förbigås.
- Spara en kopia för att behålla en äldre projektfil. Aktiva Transient-inställningar kräver Preview 31a. Beat-synkroniserad detektion av startpunkter ingår inte.
- Installation, tidsåtgång på telefon, UI-respons och hörbarhet i riktiga inspelningar behöver telefonprov.

# AMBR 0.3.0 Preview 31

- Använd framåtriktade engångsljud med Speed 100 %. Undvik loop, stretch, Tables, ackord, modulation och styrande rad-FX. Explicit Slice kan användas upp till chop 128. Random Slice och Sample Start FX kan ta över ett anslag.
- Fria utsnitt kan starta i tystnad. Ett kort område kan bara ge ett val. Ett nytt anslag på samma spår kan klippa föregående ljud. Vid ändrad tonhöjd beskriver Length mängden källjud.
- Freeze av All Chops och Whole Sample utgår från den aktiva frasen på valt spår. Låt alla önskade rader höras före Freeze. En fras som delas av flera spår delar också de frysta valen. Current använder fryst tid.
- Vågformen är ett begränsat stickprov och kan missa enstaka toppar i långa filer. Identitetskontrollen av källjudet kan missa ändringar mellan stickproven. En ändrad trim eller chopindelning kan inaktivera gamla val.
- Använd Save As på en kopia. CCT 35 kräver Preview 31. Behåll även ljudfilerna. Projektfilen refererar till dem.
- Androidinstallation, gestprecision, hörbara övergångar, belastning och återöppning med egna ljud på telefon behöver provas. Inga nya hårdvarutester har utförts.

# AMBR 0.3.0 Preview 30b

- BPM är en uppskattning av pulsen i originalinspelningen. Synkoper, täta underdelningar och svaga slag kan ge halvtempo, dubbeltempo, annat värde eller inget förslag. Prova Half, Double eller trimma fram en tydligare del. En tempoändring i mitten av ett längre stycke kan missas.
- Analysen behöver minst cirka 1,5 sekunder och fyra tydliga anslag. Längre ljud analyseras i utdrag. Välj gärna 8–16 sekunder med tydlig puls. **Exact loop** förutsätter att trimningen omfattar ett känt antal hela 4/4-takter utan extra tystnad. Felaktiga gränser ger fel tempo.
- Set Project BPM ändrar projektets klocka. Det ändrar varken PCM, hastighetsreglage eller tonart. Befintliga tempoföljande funktioner som synkroniserad Stretch kan påverkas när låtens tempo ändras. Ingen automatisk placering av första slaget. Vid extern klocka kan resultat läsas men projektets tempo är låst.
- Analyserade BPM visas och överförs med en decimal. Långa loopar kan över tid avvika från rutnätet. Manuell inmatning, Tap tempo och dragning väljer hela BPM som tidigare. Ta gärna en kopia med Save As innan du ändrar ett äldre projekt.
- Träffsäkerhet på inspelningar, minnesförbrukning, väntetid och samtidig uppspelning på fysisk telefon återstår att kontrollera.

# AMBR 0.3.0 Preview 30a

- Tonarten är ett förslag. Dur och parallellmoll har samma toner. De två första raderna visar alltid dur följt av moll. Lita på örat vid stark bas, ackord utan tydligt centrum, modala melodier, mycket trummor, övertoner eller tonartsbyten. En tydlig ton kan visas även i en mix.
- Minst åtta fönster om cirka 200 ms behövs för Sample Key. Prova att trimma fram ett sammanhängande avsnitt med flera ackord. Ett helt stycke representeras av högst åtta sekunders utspridda utdrag. Ingen analys av en enskild chop eller justering för Pitch, Speed, FX eller Chain Transp.
- Copy sparas bara under arbetet med aktuellt projekt. En sparad tonart är ett självständigt val och följer inte senare redigering av ljudet. Grundtonen på målinstrumentet behöver stämma för att Evolve Pitch ska kunna välja absoluta toner.
- Syntetiska prov ger ingen uppskattning av träffsäkerhet på färdiga inspelningar. Verkliga ljud, batteri, väntetid, minnestoppar och samtidig uppspelning behöver provas på Android.

# AMBR 0.3.0 Preview 30

- Använd Save As på äldre filer. Nya rörelser och en ändrad Project Key kräver CCT 34. Även en vald grundton tillsammans med Free kan sparas i det formatet. Classic behåller tidigare rörelse tills en ny väljs.
- Utan Root Note används relativa intervall. En grundton gäller hela instrumentet. Chops från olika ackord eller toner kan därför klinga utanför skalan. Ange en grundton per instrument där absolut tonhöjd är viktig. En felstämd inspelning kan behöva stämmas för hand.
- Pitch avser samplade engångsljud och chops vid Speed 100 % med eget instrument och positiv Volume. En Slice och en Pitch FX per rad tillåts. Andra radkommandon, aktiva Tables, modulation, Loop och Stretch kan göra att Pitch saknas. Prova först utan dessa.
- Together kräver en gemensam förflyttning för de valda tonerna. Olika finstämningar, smalt intervall eller få valda toner kan ge No common shift. Tonhöjden ligger då kvar. Med aktiv skala kan även den första tonen flyttas om den ligger utanför skalan.
- Freeze sparar förloppets tid. Sparade fraskopior behåller fasta centvärden beräknade för vald förekomst. Senare transponering, annan stämning eller ändrad ljudkälla kan ändra den klingande tonen. En tillfällig spelkvantisering från ett annat spårs FX kan skilja sig från projektets värde vid kopiering.
- Fysisk installation, hur tydligt de fem rörelserna hörs i en mix och pekytorna på olika telefoner återstår att kontrollera.

# AMBR 0.3.0 Preview 29

- Auto Detect är avsett för en tydlig ton. Kraftiga övertoner, ackord, brus, glidande tonhöjd och trummor kan ge fel oktav, en delton eller inget säkert svar. Kontrollera med Preview och justera manuellt.
- Automatisk uppskattning kräver minst 40 ms, tillräckligt många perioder och 8–192 kHz mono eller stereo. Analysområdet är ungefär 26–4000 Hz beroende på ljudets längd och samplingsfrekvens. Långa ljud analyseras i upp till fem utsnitt. Trimma till en uthållen ton om den hamnar mellan utsnitten.
- Grundtonen gäller hela instrumentet. Den är gemensam för alla chops. Kontrollera grundtonen igen om trimningen byter ton. Projekttonart och skalor tillkom i Preview 30.
- En äldre version kan tappa grundtonen när projektet sparas om. Använd Save As. Installation, fysisk provlyssning och påverkan på telefonens prestanda är ännu inte verifierade.

# AMBR 0.3.0 Preview 28

- Använd Save As före ändringar i äldre projekt. Projekt med nya Timing-lägen eller sparade utökade förskjutningar behöver Preview 28 eller senare. En sparad fraskopia behåller sin tid i ms vid tempobyte. En fryst Evolve-inställning i Beats följer fortfarande tempot.
- Om två anslag på samma spår ska starta inom ett tick får det ordinarie anslaget företräde. Nästa anslag väntar tills ett tick är ledigt. Ett tick är cirka 31 ms vid 80 BPM. Använd olika spår för samtidiga ljud.
- En ton kan tidigast spelas vid start. Ingen förinspelad upptakt finns. En sen ton som skulle starta efter Stop eller utanför en avslutad export kan utebli. Redan reserverade sena slag kan höras efter en ändring. Upprepade förskjutningar i fraskopior begränsas vid uppspelning till det större av ett beat och 250 ms, högst 50 tick.
- Använd vanliga engångsljud eller chops med egna instrumentnummer och angiven volym. Normal spårhastighet och sex tick per steg krävs. En ensam Slice-effekt stöds i de nya lägena. Undvik aktiva Tables, modulation, stretch, loopade instrument och hoppkommandon. Classic har kvar den äldre gränsen inom ett tick.
- Enstaka ljudblock överskred sin tidsbudget i det tyngsta åttaspårsprovet på delad Linuxvärd. Kontrollera särskilt ljudglapp med maximal Timing och Drift Link. Telefonens ljudutgång, gestmarginaler och stabilitet under långvarig uppspelning behöver fysisk verifiering.

# AMBR 0.3.0 Preview 27

- Ett projekt sparat med Rotate, Wander eller Random kräver Preview 27 eller senare. Välj Save As för att behålla det äldre projektet.
- Classic, Timing och Activity utelämnar fortfarande rader med Slice FX. Rotate, Wander och Random tillåter ett giltigt Slice-kommando. Andra radkommandon, aktiva Tables, modulation, loopar och stretch kan fortfarande utesluta anslag.
- Med många aktiva parametrar nås Follow Velocity via Activity. Softest anger ett nedre gränsvärde. Wander och Random behöver inte nå den nivån.
- Lyssning i en verklig mix, porträttläge och installation behöver kontrolleras på telefon.

# AMBR 0.3.0 Preview 26

- Velocity, Timing och Activity utelämnar fortfarande rader med Slice FX, bland annat chop 109–128 med den vanliga tontabellen. Sample Start och Memory kan hantera ett giltigt Slice-kommando. När bara vissa valda noter passar visas antalet på parametern.
- Bråket anger vilka noter en parameter kan påverka. Det faktiska antalet hörbara slag kan variera med exempelvis Activity. Alla parametrar i Evolve delar fortfarande frasens markering.
- Gestmarginal och finjustering behöver verifieras på telefon. Tidigare begränsningar för ljud och filkompatibilitet kvarstår.

# AMBR 0.3.0 Preview 25a

- **Öppna äldre projekt med Save As först.** Projekt med en ny kopia som har separat styrnivå kräver Preview 25a eller senare. En kopia skapad i Preview 25 saknar uppgift om hur stor del av dämpningen som kom från Memory. Gör vid behov en ny kopia från den frysta originalfrasen i 25a.
- **Procenttalet i Evolve** avser bara Memory. Ljudet kan också påverkas av exempelvis Velocity, Interaction och mixern. Stop → Play börjar om med tomt rörligt minne. En sparad frysning finns kvar.
- Kopior använder 16-bitars avrundning för båda faktorerna. Testerna täcker de rapporterade exemplen. Extremt nära en tröskel för Activity kan avrundning påverka ett beslut.
- **Android** behöver fortfarande provas på telefon. Linuxmätningen i [testprotokollet](TESTING.md) kan inte avgöra om en fysisk ljudutgång får avbrott.

# AMBR 0.3.0 Preview 25

- **Unfreeze efter öppning.** Rader som inte hunnit spela kan börja på full nivå. Låt alla frysta rader spela innan du släpper frysningen.
- **Save as Phrase och Interaction.** En kopia av en Memory-fras kan ändra styrkan eller rytmen på mottagarspåret. Behåll Freeze + Apply på källan när samspelet är viktigt. Apply påverkar alla användningar av frasen.
- **Memory vid dragning.** Visad nivå kan ändras före nästa anslag. [Reproduktion och uppföljande mätningar](docs/AMBR_STABILITY_PREVIEW25.md).
- **Memory saknas i listan.** Välj ett självständigt sampleanslag inom Cycle. Ange eget instrument, Volume över noll, Speed 100 % och stäng av instrumentets Loop, stretch, modulation och Tables. Ett explicit Slice-kommando går bra. Välj Unfreeze före tillägg. Memory kan redan ligga i huvudlistan i Evolve.
- **Allt blir bara svagare.** En obruten rad når sitt lägsta värde efter fyra spelade slag. Prova att låta Interaction Activity lämna plats ibland eller växla till en annan fras. Healing räknar från nästa väntade återkomst. Pauser med annan fraslängd kan ge en bråkdel av ett varv. Mute är ingen garanti för vila om motorn fortfarande startar rösten.
- **Delade fraser.** Minnet under uppspelning är separat per spår. Freeze + Apply sparar det valda spårets radvärden på alla användningar. Använd Save as Phrase för en lokal kopia. Visningen anger senaste anslagets Memory-faktor före andra hörbara nivåskillnader. Cancel kan inte återspela utelämnade anslag.
- Börja med **Save As**. Tidigare versioner läser inte CCT 30. Behåll de ursprungliga projekten. Lyssning, pekgester, installation och belastning på fysisk telefon återstår.
- I Linuxprovet utan parallell kompilering tog 17 av 33 660 buffertar mer än 5,33 ms. Mätvärdena gäller simulerad uppspelning i en delad byggmiljö. Prova åtta samtidiga spår på telefon och lyssna efter avbrott vid redigering. [Mätningar](TESTING.md).

# AMBR 0.3.0 Preview 24

- **Need 2 hits** visas när en ensam användbar rad passerar. Om alla rader är olämpliga kan Last hit stå kvar på ett streck. Välj två eller fler fristående one-shots eller chops i mottagarens fras inom Cycle, med eget instrument, positiv Volume, Speed 100 % och normalt sex tick per steg. Undvik Loop, stretch, Tables, modulation och andra radkommandon än ett explicit Slice.
- Thinning anger känslighet. Vid svag källa, gles rytm, ärvda värden eller egen Evolve Activity kan fler slag skyddas än man väntar sig. Last hit avser det senaste beslutet i Interaction. Källans Mute slutar fylla minnet och Recovery avgör när det är tomt.
- Cancel återgår till sparade inställningar för kommande slag. Det går inte att spela tidigare vilor i efterhand eller backa den Age-historik som uppstod under provlyssning. Vid Drift kan en enda ljudram avgöra om ett slag vilar.
- Installation, lyssning och belastning med flera samtidiga spår på fysisk telefon återstår. Börja med Save As eftersom Preview 23 inte kan läsa projekt med Interaction Activity. Växla samtliga sådana länkar till Velocity eller Source Off och bekräfta innan du sparar för en äldre version.

# AMBR 0.3.0 Preview 23

- Lyssningsprov och installation på fysisk telefon återstår. Med Drift kan ett anslag gå från lite tidigare till exakt samtidigt och få en märkbar nivåändring.
- Välj vanliga framåtriktade one-shots eller chops med Speed 100 %, eget instrument och positiv volym på raden. Loop, stretch, lager, ackord, modulation, Tables och andra radkommandon än ett explicit Slice ingår inte. **Last hit** visar kvarvarande andel för senaste giltiga anslaget, även medan en lång ton klingar. Mätaren visar ingen ljudnivå i dB.
- Källans anslagsstyrka styr minnet. Mute eller Solo som tystar källan stoppar nya bidrag. Ett neddraget volymreglage i Mixer låter kopplingen fortsätta. Förlyssning av en enskild cell driver inte minnet.
- CCT 28 kräver Preview 23. Behåll originalet med Save As. Efter Source Off och Apply på samtliga mottagare väljer nästa sparning lägsta format som övriga funktioner kräver.

# AMBR 0.3.0 Preview 22

- Test på fysisk Androidtelefon återstår. Kontrollera särskilt korta tryck på namn nära siffrorna och att alla val kan nås på en liten skärm.
- Om en parameter saknas i **+ Parameter**, kontrollera om den redan visas, om valda anslag ligger inom Cycle och om samplet stöds. Activity kräver minst två nåbara anslag. Begränsningarna för Pitch och Sample Start är samma som tidigare.
- Vid många synliga reglage kan den extra informationsraden tillfälligt döljas. Tryck på det öppna parameternamnet för att återgå. Vid Freeze är Duration och Recovery låsta tills du väljer Unfreeze.

# AMBR 0.3.0 Preview 21

- **Behåll originalet med Save As.** Projekt med Pitch Evolve eller fast förskjutning på någon not kräver CCT 27. Preview 20 kan inte öppna dem. Kontrollera även fraser som finns kvar i projektet utan att spelas.
- Pitch ändrar uppspelningshastigheten. Ett sänkt ljud kan bli längre än mellanrummet till nästa anslag på samma spår. Den vanliga monofona uppspelningen gäller.
- Använd framåtriktade engångsljud och chops, Speed 100 %, eget instrument och positiv volym på varje vald rad. Loop, stretch, modulation, Tables, ackord, lager och andra rad-FX än ett Slice och ett Pitch är utanför stödet. Effekter som ärvts från ett tidigare anslag kan också hindra förändringen. Sample Start har kvar sina egna gränser och utesluter Pitch FX.
- Testa med **Play**. Provlyssning direkt på en cell återger grundljudet. Ett anslag som redan klingar behåller sin tonhöjd när Evolve ändras.
- I det [simulerade halvtimmesprovet](tools/ambr_stability/preview21.txt) på Linux tog 67 av 336 600 buffertar längre än 5,33 ms. Kortare jämförelser visade enstaka tidsöverskridanden både med Pitch på och av. Orsaken och eventuell hörbar påverkan på telefon är fortfarande okända.
- Installation, hörbarhet och prestanda på telefon återstår att kontrollera.

# AMBR 0.3.0 Preview 20

- **Använd Save As för arbetskopian.** Preview 19a och äldre kan inte öppna CCT 26. Glöm inte att även en fras som ligger kvar i listan utan att spelas kan innehålla Sample Start.
- Förflyttningen gäller framåtriktade engångsljud och chops med Speed 100 %, eget instrument och positiv volym. En giltig Slice får finnas. Övriga rad-FX, aktiva Tables, modulation, omvänd uppspelning, loopar och stretch är undantagna. Kvarvarande effekter från tidigare slag kan också hindra en förflyttning.
- En fryst kopia sparar ett läge i varje berörd not. En pågående röst, Drift, Age och effekternas tillstånd ingår inte i kopian. Efter byte till en kortare chop kan AMBR minska förflyttningen för att skydda slutet av ljudet.
- Installation och längre sessioner med åtta spår återstår att prova på telefon. I [belastningsprovet på Linux](tools/ambr_stability/preview20.txt) överskred 31 av 336 600 buffertar tidsgränsen. Lyssna efter avbrott vid vanlig uppspelning och vid redigering.

# AMBR 0.3.0 Preview 19a

- Begränsningen med ett ensamt giltigt SLI i Drift från Preview 19 är åtgärdad, liksom gammalt slitage efter lång vila i Hits. Projekt med ett tidigare blockerat spår kan nu låta annorlunda när Drift är på.
- Drift kräver fortfarande lämpliga engångsljud och en egen not med instrument. Dubbla eller ogiltiga Slice-val, andra radkommandon och aktiva Tables omfattas inte. Velocity, Timing och Activity i Evolve behåller sina tidigare radval. Sample Start är fortfarande tillfälligt.
- [Belastningsprovet](TESTING.md) gav färre sena buffertar men en längre topp på 92,14 ms under halvtimmen. Androids faktiska ljudbuffertar, CPU, temperatur och lyssning behöver kontrolleras på telefon. Gemensam tickprecision och standardbuffert har lämnats oförändrade.

# AMBR 0.3.0 Preview 19

- **Drift och chops.** Ett nåbart Slice-kommando kan spärra riktad Drift i hela frasen, även för en följare. Efter 128 → 108 kan SLI 0 ligga kvar. [Granskningen](docs/AMBR_EVOLUTION_STABILITY.md) beskriver när Clear FX kan användas. Ta hänsyn till tidigare Slice-val.
- **Age Hits.** En region som vilar i cirka 16,8 miljoner transporttick under samma uppspelning kan återfå gammalt slitage. Det motsvarar drygt 97 timmar vid 120 BPM. Återskapat med accelererad räknare.
- **Ljudbuffertar.** Ett fåtal anrop tog längre tid än buffertens speltid i Linuxprovet. Faktiska ljudavbrott och CPU-kostnad på Android återstår att mäta.

- **Sample Start** gäller under provlyssning i Evolve. Om du stänger menyn försvinner förflyttningen. Den sparas inte i projekt, en fraskopia eller WAV-export. Använd Cancel för att återställa utkastet eller Turn Sample Start off för att arbeta vidare med övriga reglage.
- Provet gäller framåtriktade engångsljud och chops med Speed 100 %, egen not, instrument och positiv volym. Loop, stretch, modulation, ackord, lager, MIDI, Tables och andra FX än ett giltigt Slice-val undantas. Ärvda aktiva FX kan göra att ytterligare anslag lämnas orörda. Last start visar det senaste berörda anslaget på aktuellt spår. Vid aktiverad Activity visas i stället Now och Peak.
- Ett kort slag kan förlora sin tydligaste transient. Inledande tystnad kan göra att slaget upplevs tidigare. Lyssning, klick, svarstid, fysisk skärm och belastning med åtta spår återstår att kontrollera på telefon.

# AMBR 0.3.0 Preview 18

- **Now** och symbolerna i Phrase visar Evolves aktuella urval av nåbara anslag. Ett steg som Cycle upprepar räknas en gång. Redan klingande ljud, mute och solo påverkar inte siffran. Spelmotorn kan skydda ett anslag som nästa not behöver för att ärva instrument eller volym. Täta anslag, spårhastighet och aktiva Tables kan begränsa utfallet.
- Radmarkeringarna visas i den vanliga Phrase-vyn. När en markering eller ett redigeringsverktyg är öppet har dess information företräde. En sparad kopia använder fortfarande **Rest** i notcellen.
- Tydlighet på fysisk skärm, dragkänsla, installation, ljud och latens behöver provas på Android. Telefonproven för Preview 16 och 17 är uppskjutna.

# AMBR 0.3.0 Preview 17

- Save as Phrase sparar en variation vid en tidpunkt. Drift, Age, spåreffekter och instrumentinställningar fortsätter att påverka ljudet. Alla kopior använder samma instrument och ljudfiler.
- För varje ny fras behövs ett ledigt frasnummer. Om flera Song-celler använder samma Chain behövs även en ledig Chain. Om utrymme saknas ligger det frysta utkastet kvar.
- **Rest** följer Activitys skydd. Ett slag kan behöva spelas om nästa not ärver instrument eller volym. De tidigare begränsningarna för spårhastighet, Tables, rad-FX och loopade samplingar gäller. Prova först med korta ljud, eget instrumentnummer och angiven volym på varje rad.
- Styrkan i Volume avrundas till en hel nivå. Motorn behåller en finare justering. Ny inmatning i Volume eller enskild Timing ersätter respektive finjustering. Sparad och ny Evolve Timing begränsas tillsammans till ±30 ms och av tillgängligt utrymme mellan anslagen.
- Projekt med nya notvärden kräver CCT 25. Använd **Save As**. Installation, lyssning och minnesanvändning på telefon återstår.

# AMBR 0.3.0 Preview 16

- **Freeze** kräver att den valda frasen spelar med Evolve aktivt och Bypass av. Vid **Waiting for phrase** behöver du vänta på rätt fras. Ändringen gäller kommande anslag. Ett redan påbörjat ljud spelar vidare.
- **Frozen** visar en avrundad procent. Två lägen med samma procent kan skilja sig åt beroende på omgång och riktning. **At peak** visar målet vid full effekt. Duration och Recovery är låsta fram till Unfreeze.
- Alla spår som använder samma fras får samma frysta tidpunkt. Spårens Drift, Age och effekter kan ge olika ljud ändå. Välj **Make unique** i Chain före Freeze om bara en förekomst ska ändras.
- Projekt med fryst Evolve kräver CCT 24. Använd Save As. Installation, lyssning och fördröjning på telefon återstår.

# AMBR 0.3.0 Preview 15

- Follow Velocity utgår från varje anslags beräknade styrka vid full effekt. Den upplevda volymen kan variera mellan samplingar och med instrumentinställningar, Age och effekter. Även vid olika prioritering kan samma slag bli kvar i båda lägena.
- Valet syns när både Velocity och Activity är på. Om något av reglagen är av vid Apply sparas Original. Recovery Off håller första omgångens prioritering. Ett snabbt förlopp och en lång fras kan göra att vissa steg aldrig spelas exakt vid toppen.
- Begränsningarna för valbara anslag och skydd för ärvda inställningar från Preview 14 gäller också här. Projekt som använder Follow Velocity kräver Preview 15 eller senare. Telefonprov återstår.

# AMBR 0.3.0 Preview 14

- Activity kräver minst två valda och nåbara engångsljud eller chops med egna instrumentnummer och positiva volymer. Använd normal spårhastighet och sex tick per steg. Loopade och stretchade samplingar, rader med egna FX samt aktiva Tables och modulation undantas.
- **At peak** visar målet för valbara källrader. Omarkerade slag spelar vidare. Skydd för nedärvda värden kan låta fler slag spela. Motorn söker efter beroenden högst 128 steg framåt. Kontrollera äldre arrangemang med längre luckor särskilt.
- Activity prioriterar sparad Volume. En tillfällig dämpning av Velocity påverkar hörbarheten men ändrar inte rangordningen. Låg Velocity kan göra ett kvarvarande slag svårt att höra.
- Spara en separat kopia av projektet. Tidigare versioner läser inte CCT 22. Telefonprov med den nya panelen och rytmen återstår.

# AMBR 0.3.0 Preview 13a

- Wear uppdateras i transportens takt, 24 gånger per beat. Ett fördröjt anslag kan synas upp till ett tick innan det hörs. Långa återhämtningstider ger ibland samma avrundade värde under flera sekunder.
- Vid Freeze avrundas den sparade nivån till närmaste av 256 nivåer. Det kan ge ungefär 0,2 procentenheters skillnad. Vid täta anslag i Hits kan Wear pendla inom ett smalt intervall. Välj Time för full återgång under ständig upprepning.
- Telefonprov och upplevd läsbarhet återstår. Begränsningarna för Evolve Timing i Preview 13 gäller även här.

# AMBR 0.3.0 Preview 13

- Timing 0–30 ms är önskad maximal förskjutning. Motorn begränsar den till mindre än ett tick i vardera riktningen, cirka 31,25 ms vid 80 BPM och 20,83 ms vid 120 BPM. Free delar samma utrymme. Täta slag, stark Drift och redan förskjutna noter kan ge mindre rörelse. Befintliga kollisioner i grundmönstret repareras inte.
- Timing gäller de enkla engångsljud och chops som kan tidsförskjutas med vanlig spårhastighet och sex tick per steg. Vid köade hopp, gränser i markerad uppspelning eller export av en markering kan en förskjutning utebli. En attack som redan är schemalagd kan höras även om Bypass eller Cancel trycks alldeles före slaget.
- CCT 21 kräver Preview 13 eller senare. Använd Save As innan ett äldre projekt sparas med Timing. Fysisk telefon, belastning och lyssning med egna samplingar återstår.

# AMBR 0.3.0 Preview 12a

- Projekt från Preview 12 behåller reglage och urval. Frasernas ljudbalans ändras där Evolve används. Behåll originalprojektet och Preview 12 för att kunna jämföra.
- En återkommande not kan träffa samma fas varje gång. Prova Recovery Off och vänta tills samma fras spelas igen. Vid en enda spelbar källrad varierar hastigheten efter varje återgång medan målet är detsamma. Långa ljud behåller anslagets nivå.
- Softest visar lägsta mål i hela procent före eventuella effekter på spår och master. Lyssning i en mix på telefon återstår.

# AMBR 0.3.0 Preview 12

- Evolve gäller nya anslag på enkla samplade instrument och chops med angivna värden. Se [guiden](docs/AMBR_EVOLVE.md) för undantag. Långa ljud behåller anslagets styrka. Ändringar av tidsreglagen kan flytta det aktuella procentvärdet.
- Använd Save As. Projekt med Evolve kräver Preview 12 eller senare. Rörlig tid sparas inte. Kontrollera uppspelning i AMBR eller exportera ljud för att bevara variationer, eftersom främmande trackerformat saknar Evolve.
- Hörbar balans, långa körningar, beröring på telefon samt samtidiga förlopp på åtta spår återstår att utvärdera på Android.

# AMBR 0.3.0 Preview 11

- Äldre projekt öppnas i Hits. Aktiva Soft, Digital och Unstable kan låta annorlunda. Använd Save As för att behålla en äldre kopia. Äldre appar kan sakna stöd för Time och långa återhämtningstider.
- En takt i Time är fyra beats, oavsett Phrase-längd och Cycle. Växling mellan Hits och Time nollställer rörligt slitage. I Hits bestäms nivån vid nästa anslag.
- Vid mycket höga samplingsfrekvenser begränsas maximalt svaj av fördröjningsbufferten. Ljudkvalitet, latens och belastning vid många samtidiga röster återstår att kontrollera på telefon.

# AMBR 0.3.0 Preview 10a

- Om en tidigare version redan skrivit över steg 16 kan appen inte avgöra det tidigare värdet. Kontrollera raden och jämför vid behov med en äldre projektkopia.
- Det återstår att bekräfta radvalet med pekskärm på fysisk Androidtelefon. Kontrollera särskilt gränsen mellan steg 16 och 17 och sista raden efter scrollning.

# AMBR 0.3.0 Preview 10

- Print bearbetar ett enda anslag i originalhastighet. Tonhöjd, stretch, loopar, andra effekter, omslag och mix ingår inte. Använd spårinspelning för hela signalkedjan. Regionen får innehålla högst 8 MiB okomprimerat 16-bitarsljud för att rymmas i Undo. Korta den vid behov.
- Freeze sparar slitage i 256 nivåer. En tidigare ospelad chop förblir på noll tills Unfreeze. Unstable kan få en annan startfas om instrumentet flyttas till ett annat nummer. Använd Print för att bevara själva ljudet.
- Äldre versioner kan tappa fryst läge vid omsparning. Behåll originalprojektet. Test av Androids mapprättigheter, uppspelning under Print och lyssning på telefon återstår.

# AMBR 0.3.0 Preview 9

- Äldre versioner förstår inte blandningen och kan spela enbart Soft eller förlora de nya inställningarna vid omsparning. Behåll en separat projektkopia.
- Unstable får mest tid att höras på längre ljud. Vid stort slitage ingår korta nivåfall avsiktligt. Modulationens fas beror på spår och startpunkt. Två spår med Unstable kan därför låta olika vid samma slitage.
- Vid mycket höga samplingsfrekvenser begränsas svajets fördröjning till 254 ramar. Lyssning, pekytor och ljudprestanda på fysisk Androidtelefon återstår att kontrollera. Begränsningarna för ljudkällor och startpunkt i Preview 8 gäller fortsatt.

# AMBR 0.3.0 Preview 8

- Age gäller sequencerns vanliga samplade instrument. MIDI-spel, separata lager, syntar och förhandslyssning bygger ingen egen Age-historik i denna version.
- Displayen visar upp till två spår och första rösten vid ett ackord. Ett värde visas när anslaget schemaläggs och kan föregå ljudet inom en tick. Återhämtning syns vid nästa anslag.
- Ändrad Recovery används på tiden sedan senaste anslaget. Mute och Bypass låter historiken fortsätta. Export från mitt i låten börjar med tom historik.
- Äldre versioner kan tappa Age-reglagen vid omsparning. Behåll en separat projektkopia. Lyssning, pekytor och belastning på telefon återstår att kontrollera.

# AMBR 0.3.0 Preview 7

- Full Cycle ger samma fas efter ett helt varv om materialet faktiskt upprepas med den valda längden. För flera olika fraser i en återkommande kedja väljer du Chain. Växlande låtpartier, fristående Phrase Cycle med Continue, Swing eller olika Microtiming kan ge olika anslag vid samma fas.
- Fortsatt Repeat och No end kan lägga klockorna långt ifrån varandra. Byte till en kort gräns, Bypass och sena länkar kan då behöva tid att komma ikapp. Stop följt av Play återställer utgångsläget. Vid en liveändring med mer än 252 ticks mellan två klockor saknas exakt historik för den tidigare kurvan.
- Ändrar du fraslängd eller kedjans innehåll under en rörelse behåller Drift den gamla längden till nästa start eller byte av referens. Begränsningarna för instrument och radkommandon från Preview 6 gäller fortfarande.
- Spara en separat kopia av projektet. Preview 6 kan inte läsa CCT 19. Installation, ljudkvalitet och belastning på fysisk telefon återstår att kontrollera.

# AMBR 0.3.0 Preview 6

- En källa kan styra flera följare direkt. En följare kan inte i sin tur styra andra spår. Välj samma källa på samtliga följare. Källspåret måste vara igång med aktiv Drift för att ge avdrift. Mute går bra.
- Använd korta one-shots eller chops med egna instrumentnummer och utan rad-FX, aktiva Tables, stretch eller loop. Begränsningarna från Preview 5 gäller fortfarande. Egna Swing- och Microtimingvärden, olika sample-start, tystnad i ljudfilen och skydd för mycket täta noter kan ge olika anslag trots 100 %.
- Liveinkoppling och stora byten av Follow amount sker gradvis. Vid lång Continue kan det ta tid att hinna ikapp. Starta om transporten för omedelbar gemensam start. Vid motsatt rörelse bortom historikens 252 ticks uppskattas äldre värden med den tidigare lutningen. Snabba parameterändringar i den situationen kan avvika från exakt spegling.
- Spara en kopia innan du använder länkar. Äldre versioner kan inte öppna CCT 18. Apply off stänger av både egen Drift och koppling. Använd Own för att behålla det egna värdet.
- Telefonprov av styrning, anslag och långa körningar med åtta spår återstår.

# AMBR 0.3.0 Preview 5

- Riktad Drift och större rörelser gäller spår med enkla samplingar eller chops. Använd normalt tempo på spåret, sex ticks per steg och instrumentnummer på alla noter. Ett undantag som rad-FX, en aktiv Table, modulering, Note Off, stretch, loop eller ett annat slags instrument kan göra att hela den spelade delen av frasen visar Phrase bypassed. Byten till sådana fraser kan ge en övergång medan klockan går tillbaka. Undvik att blanda dessa med riktad Drift i samma spår.
- Continue har ingen fast gräns. Bypass och Cancel går gradvis tillbaka till ordinarie tid. Efter lång Continue kan det ta lång tid. Stop och Play börjar direkt på noll. Med olika spårklockor kan ett spår sluta tidigare eller senare vid uppspelning av ett ändligt arrangemang. MIDI-export följer ordinarie tider.
- Extrem Microtiming med nästan samtidiga anslag kan skjuta det andra anslaget till nästa tick. Now visar spårklockan, inte en mätning av det ljud som kommer ur telefonen.
- Verifiering på fysisk Androidtelefon återstår. Spara alltid en kopia för äldre versioner innan du använder CCT 17.

# AMBR 0.3.0 Preview 4

- Första Drift-provet gäller samplade engångsljud och chops med instrumentnummer på raden, sex ticks per steg och vanlig spårhastighet. Undvik rad-FX, aktiva Tables, modulering, loopade eller tidssträckta instrument. Syntar och MIDI omfattas inte. MIDI-export följer ordinarie tider.
- Första tonen kan inte börja före Play. Vid korta ticktider, täta toner, köade byten eller markerade delområden kan rörelsen begränsas eller tidigareläggning utebli. En redan förläst not kan höras med föregående inställning vid en liveändring. Bypass och ny start återställer kurvans början.
- Aktiverad Drift kräver CCT 16. Spara en kopia för äldre versioner. När Amount är noll på alla spår sparas inga Drift-värden.
- Fysisk telefon, ljud vid hög belastning, redigering av ljudfiler under uppspelning, långa samplingar och avancerade kombinationer med trackerkommandon behöver fler prov.

# AMBR 0.3.0 Preview 2

- Appen behöver provas på fysisk Androidtelefon, särskilt markören, ljud vid ändring, minne och längre låtar. Telefonproven från tidigare versioner kvarstår.
- Cycle börjar på första raden. Steg efter cykeln går att redigera men hörs i sekvensen först om du ökar längden på Cycle eller väljer Off. Fortsättning kräver samma cykellängd och Continue i båda fraserna. Transportens Loop styr om arrangemanget upprepas. En enskild exporterad takt förlängs aldrig automatiskt till fem.
- Ett spår stoppas om 256 radläsningar i följd leder till omedelbara hopp i en enda tick. Granska HOP och SNG om ett spår stannar efter att Cycle aktiverats.
- Prova vanliga noter först. HOP, SNG, markerade delområden, upprepade BEG/END-kurvor över Song-loopar och livebyten av Chain behöver fler kombinationsprov. MIDI-export är kvantiserad. M8 saknar Cycle.
- CCT 15 kan inte öppnas i Preview 1 eller 7h. Använd Save As på en kopia. Även en oanvänd fras med Cycle kan kräva CCT 15.

# AMBR 0.3.0 Preview 1

- Använd en separat mapp eller privat lagring. Gör en kopia med Save As innan du ändrar ett äldre projekt. 7h kan inte öppna CCT 14. Separat paketnamn skyddar inte filer i en gemensam arbetsmapp.
- M8-export har 16 fasta steg. Den avbryts med ett meddelande om en refererad Phrase har annan längd. Avancerade sidor från originalet och äldre externa filformat behöver ytterligare granskning. Använd AMBR:s vanliga Phrase-vy.
- Rest antar gemensam puls. Det manuella snabbvalet är fortfarande 1–16 hela takter. En föreslagen paus i steg kan placeras direkt. Pauser är fixerade vid insättning. Hastighetskommandon, groove och hopp kan ändra faktisk speltid.
- Testa minne och ljud vid långa samplingar, många spår, export och redigering samtidigt. Första versionen använder fasta rader per fras. Mycket stora operationer kan nå befintlig minnesgräns för Undo.
- Installation, beröring, ljudkvalitet och stabilitet på fysisk telefon är ännu inte verifierade. 7h:s telefonprov kvarstår.

# AMBR 0.2.8 Preview 7h

- Rest får sin längd vid insättning. Om en annan Chain senare förlängs följer pausen sin sparade längd. Olika hastigheter, lokala grooves och hopp kan fortfarande förskjuta spår.
- Note Off släpper den föregående tonen. Release, delay och reverb kan klinga ut. En vanlig tom Song-cell fortsätter att stoppa eller loopa spåret enligt tidigare regler.
- En paus kräver en ledig Chain eller Pattern samt en ledig Phrase för en takt, två för längre pauser. Takt 2 och framåt delar samma tomma Phrase inom pausen. Använd Make unique före individuell redigering av en delad Phrase.
- Telefonprov av gester, textstorlek, sparning och ljud återstår. Övriga lagringsbegränsningar i 7g gäller fortsatt.

# AMBR 0.2.8 Preview 7g

- Vanlig Song-export följer uppspelningen från vald rad. Ett spår utan spelbar första Phrase där kan utebli även om det har material längre fram. Export av ett markerat Song-avsnitt har andra väntregler. Ändring av detta musikaliska beteende kräver ett eget beslut.
- Stems är separat rendering av trackerns spår. Att separera sång och trummor ur en färdig ljudfil är en annan funktion. Exporten ger ingen garanti att summan av separata renderingar med gemensamma effekter motsvarar mixen.
- Stems sparas i exportmappen. Androids dokumentdialog för en separat kopia gäller enskilda filer. Kontroll på fysisk telefon av lagringsbehörigheter, full mapp, filkopiering, svansar och långa låtar återstår. Klassisk WAV har en storleksgräns strax under 4 GiB per ljuddatadel.
- Om en dokumentleverantör ignorerar exklusiv öppning kan den inte garantera skydd mot samtidiga skribenter. Avbrott vid strömförlust eller nekad radering kan lämna ofullständiga filer.

# AMBR 0.2.8 Preview 7f

- Line In, mikrofon, kabelbrott, skärminspelningar med Androids avkodare och hörbar kontinuitet vid själva ljudbytet återstår att verifiera på telefon.
- Kopieringen i biblioteket kan avbrytas mellan läsningar. Androids filkälla kan fördröja ett avbrott. Om filen hunnit kopieras men destinationen blivit inaktuell kan en fullständig WAV ligga kvar i samples.
- Den avslutande läsningen av WAV sker fortfarande på SDL-tråden. Väldigt stora ljud eller långsam lagring kan fördröja redigering. Motorn har kvar sin gräns på 64 MiB WAV-data.
- Automatiskt platsval kräver en ledig, orefererad plats. Gamla referenser kan återanvändas genom att välja en numrerad plats uttryckligen.

# AMBR 0.2.8 Preview 7e

- En ofullständig kopia kan inte återskapa det saknade ljudet. Ladda rätt ljud i det angivna instrumentet eller öppna en komplett kopia innan vanlig sparning kan fortsätta. Relativa sökvägar i äldre låtar kan kräva att ljudfilerna följer med vid flytt.
- Skyddet kan identifiera saknade refererade ljud och trasiga arkivposter. En helt borttagen WAV-post utan sparad sökväg går inte att skilja från en avsiktligt tom plats.
- SAF garanterar inte atomiskt filbyte. Om både huvudfil och .ambr-recovery.cct finns efter ett avbrott lämnas båda kvar. Använd Save As med ett nytt namn och bevara båda tills du öppnat och lyssnat på kopian. Undvik att redigera samma fil i flera appar samtidigt.
- Prover med fysiska Android-enheter, olika dokumentleverantörer och uppdatering med permanent signering återstår.

# AMBR 0.2.8 Preview 7d

- Cancel vid ett nytt stopp lämnar det senast tillämpade värdet kvar. Redan sparade stopp spelar som tidigare. Skyddet gäller FX-redigering och Autofill. Andra sätt att kopiera befintliga stopp kan fortfarande ge stopp.
- Clip risk visas vid positiv Makeup oberoende av insignal. Faktisk toppnivå mäts inte av varningen. En del projekt saknar Compressor i spårets effektplatser.
- Negativ LST kan sakna hörbar effekt när loopstarten redan ligger i början av samplet. Telefonprov återstår.

# Samlad ljudkontroll efter Preview 7c.1

- GRV väljer groove per spår och GGR för alla spår. Väljs ett tomt groove stannar berörda spår. Motorn använder 32 platser medan Phrase FX kan visa fler värden. Välj 0 i en ny låt. I äldre låtar kan tomma platser vara avsiktliga.
- LST visas som 0–255 trots att förskjutningen har tecken. 255 betyder −1, 128 betyder −128. Vid loopstart noll kan negativa förskjutningar därför låta oförändrade.
- F24 med Compressor i andra effektplatsen kan överstyra vid höga Makeup-värden. Sänk förstärkningen i den kedjan vid behov. Övriga effekter på samma plats har andra parametrar.

# AMBR 0.2.8 Preview 7c.1

- Effekter från 7c behåller sin kurva även när Drive ändras. På en kopia av projektet kan du förbikoppla den gamla effekten och välja Saturation på en tom plats. Om båda är upptagna kan du ta bort en effekt på kopian och lägga till den igen. Då återställs dess reglage. Äldre appversioner spelar nya effektplatser med den gamla klangen och tappar kurvvalet vid omsparning.
- Nivåskyddet gäller det nya effektljudet före Mix. Flera samtidiga spår eller efterföljande förstärkning kan fortfarande överstyra. Drive 0 dB lämnar Tone och Level aktiva. Jämför rent ljud via Bypass.
- Pröva snabba drag, anslag, brus i svaga partier och belastning på telefon. Vid kraftig distorsion kan höga toner få vikningsdistorsion. Ingen översampling har införts.

# AMBR 0.2.8 Preview 7c

- Level i Saturation är en medveten utgångsförstärkning för effektljudet. Börja vid 0 dB. Positiva värden visar en varning och kan överstyra. Ingen ny automatisk begränsning har lagts till i befintliga låtar.
- Track FX redigerar Saturation och Bitcrusher på spår. Andra moduler skyddas mot ersättning. Reglagen visar sparade grundvärden. Phrase eller Table kan styra effekten på nytt vid nästa kommando.
- Telefonprov av gester, belastning och hörbara störningar återstår. Användaren upplevde liten skillnad mellan resonanslägena i 7b.2. Behåll båda och återkom senare.

# AMBR 0.2.8 Preview 7b.2

- Äldre projekt använder Legacy. Välj AMBR via Instr → Filter → Cutoff → Response för att pröva samma ljud med ny resonans. Spara en kopia. Äldre appversioner återger endast sin gamla filterkurva och kan tappa det nya valet vid omsparning.
- Starka toner kring Cutoff kan bli betydligt högre. Börja med låg lyssningsnivå. Begränsningen gäller den enskilda filterutgången. Flera spår, EQ eller efterföljande effekter kan fortfarande överstyra mixen.
- Ingen självsvängning utan insignal. Vid 20 kHz kan resonansen fortfarande vara svår att höra. Lyssning och CPU-belastning på telefon återstår.

# AMBR 0.2.8 Preview 7b.1

- 7b gav enligt telefonprovet ett svagt sprak när reglagen drogs. 7b.1 minskar en mätbar störning vid små rörelser. Kontrollera snabba och små rörelser i både Phrase och Instr på telefon. Vid ett extremt resonanshopp ökade största skillnaden mellan intilliggande sampel i jämförelseprovet. Se TESTING.md.
- En manuell ändring väntar på nästa tick, cirka 0–31 ms i testprojektet vid 80 BPM. Androids egen latens tillkommer. Den korta överlappningen innebär extra filterarbete på redigerade röster. Belastning på en fysisk telefon återstår att mäta.
- SRS kan vara svår att höra om ljudet saknar energi runt brytfrekvensen. Prova ett ackord med SCF 128 och höj SRS gradvis. Höga värden kan sänka övriga frekvenser. Visad frekvens är inställningen före eventuell modulation.

# AMBR 0.2.8 Preview 7b

- SRS betonar ett område nära brytfrekvensen. Vid maximal resonans kan kroppen i ljudet bli mycket svagare. Prova SCF 128 på samma steg innan du höjer lyssningsvolymen. Befintlig nivåkompensation i filtret är kvar.
- SCF och SRS aktiverar vald filtermodell på steget även om instrumentets filter är av. Om själva modellen är Off måste den väljas i Instr. Visat Hz är inställningen före modulation och modellens eller samplingsfrekvensens begränsningar.
- SVL ersätter instrumentnivån. Note volume, tabeller, modulation och mixning kan påverka resultatet. Level är en avrundad visning, inte en uppmätt ljudnivå.
- SCF, SRS och SVL följer motorns tick. Vid 32 tick per sekund kan det ta upp till cirka 31 ms innan en ändring börjar höras, utöver telefonens fördröjning. Den mjuka övergången på cirka 2 ms börjar vid denna tidpunkt.
- Mjuk övergång gäller direkta ändringar på en klingande sampling. Ett avslutat ljud i låten ändras vid nästa anslag. Snabba drag, klick, upplevd ljudstyrka och installation återstår att kontrollera på telefon. Separat testpaket och tillfällig signering.

# AMBR 0.2.8 Preview 7a

- Send anger signalen in till effekten före eventuell modulation. Hur mycket som hörs beror också på låtens retur och effektinställningar. Heltalsprocent i mixern ger små steg. Knappsatsen behåller alla värden 0–255.
- Vid 80 BPM och 12 ticks hörs första ekot efter cirka 375 ms. Ett avslutat slag under låtuppspelning får den nya inställningen nästa gång det spelas. Vid separat provlyssning kan ett avslutat sample spelas om när du släpper. En ljudande ton fortsätter.
- Telefonprov återstår för hörbara klick, snabba drag och fördröjning. Testversionen har egen lagring och tillfällig signering.

# AMBR 0.2.8 Preview 6p

- Radhöjden är en avvägning. På 640 dp blir den cirka 47 dp. På ännu kortare skärmar kan den bli mindre. Anpassningen påverkar Song, Chain och Phrase. Många öppna FX-kolumner kan fortfarande ge smala celler.
- Stjärnan vid ett Phrase-nummer anger delning. Vid projektnamnet anger den osparade ändringar och i Song-celler manuell markering. Även sparade referenser utanför det synliga arrangemanget räknas vid delningskontrollen.
- Telefonprov återstår för läsbarhet med långa namn, korta hjälprader, faktisk tryckprecision och byte av ljudkälla. Testpaketet har egen privat lagring.

# AMBR 0.2.8 Preview 6o

- Radmenyn omfattar även spår som inte syns på skärmen. Delete tar bort placeringarna på hela raden. Undo återställer dem.
- En förskjutning nedåt avbryts om rad 256 innehåller musik eller markeringar. Repeat och Duplicate kräver en plats under källraden. Paste kan fylla en tom rad utan förskjutning.
- Duplicate och Paste behöver ett ledigt Chain- eller Pattern-nummer per fyllt spår. Båda delar underliggande Phrases. Ändringar av noter i en delad Phrase påverkar alla användningar tills du väljer Make unique.
- Långtryck nära skärmkanten, rullning och redigering under fysisk ljuduppspelning återstår att kontrollera på telefon.

# AMBR 0.2.8 Preview 6n.2

- Serien är en hjälp när ett nytt nummer behövs. Delat material, egna nummerval, fulla serier och äldre låtar kan ha andra nummer. Chain och Phrase kan ha olika nummer även på samma spår.
- Ett spårnamn får ha 15 tecken med A–Z, a–z, siffror, mellanslag, bindestreck och understreck. Spårrubriker visar högst fem tecken av namnet, Phrase-raden upp till åtta. Sparning med filhanteringen från 6n.1 tar bort spårnamnen. Använd en kopia i äldre versioner.
- Långtryck intill en svepgest, tangentbord och läsbarhet behöver kontrolleras på telefon.

# AMBR 0.2.8 Preview 6n.1

- Provlyssning i listan tar över transporten. Starta låten igen med Play efteråt. Mute, Solo och målets transponering kan påverka vad som hörs.
- Dubbeltryck återanvänder ett nummer. Om rubriken i Phrase-listan visar shared påverkar ändringar i kedjan alla dess placeringar. Använd Duplicate för en separat Chain, eller Make unique för att variera en delad Phrase på en plats.
- Längden i listan räknar sammanhängande takter från början fram till första tomma raden. Varje Phrase har 16 steg. Effekter som ändrar spelförloppet kan ge annan faktisk speltid.
- Egna namn kan ha upp till 15 tecken ur A–Z, a–z, siffror, mellanslag, bindestreck och understreck. Filhanteringen från 6n tappade dessa namn vid omsparning i kompatibilitetsprovet. Använd en kopia i äldre versioner.
- Pekgester, tangentbord, ljudutgång och läsbarhet på en fysisk telefon återstår att prova.

# AMBR 0.2.8 Preview 6n

- Stjärnan i Chain räknar även frasreferenser i kedjor som för tillfället saknas i Song och dolda Pattern-rader. Det skyddar material som kan återanvändas senare.
- Make unique gäller stegen i en Phrase. Redigering i Instr påverkar fortfarande alla som använder samma instrument. Övriga Phrases i en kopierad Chain kan vara delade.
- En ledig Phrase krävs. Om flera Song-celler använder samma Chain behövs även en ledig Chain. Saknas plats avbryts hela åtgärden.
- Långtryck, läsbarhet, ljud under uppspelning och installation återstår att kontrollera på Androidtelefon.

# AMBR 0.2.8 Preview 6m

- Telefonprov återstår för markör, snabb import, mikrofon, Line In och uppspelning under redigering. Filväljare och Androids hantering av ljudfokus kan påverka pågående ljud.
- Markörminnet gäller under sessionen och sparar senaste besökta position per spår. Det skrivs inte till .cct. Ett nytt spår kan använda det senast valda ljudet. Håll på en helt tom notcell för att välja ett annat.
- Timing, Swing, Humanize och EQ via flermarkering förutsätter en befintlig Phrase. Autofill kan starta på ett tomt spår. Delade Phrases fungerar som tidigare.

# AMBR 0.2.8 Preview 6k1

- På telefonen har det andra ljudet ibland uteblivit på angränsande steg. Användarens originalprojekt saknas. Provet med separata frekvenser på T1 vid 80 BPM återger båda ljuden. Behåll ärendet öppet.
- Threshold analyserar högst 60 sekunder och kan ge högst 128 chops. Ljud med lika starka anslag kan ge samma antal över delar av reglagets område. Sänk nivån för fler snitt.
- Stäng av Zero och zooma in för exakt placering. Äldre appversioner kan tappa den nya precisionen vid omsparning. Behåll en kopia.
- Historiken gäller under redigering i Sample och blir kortare för långa ljud. Nya instrument på nivå 100 kan låta starkare än i 6k där 100 av 255 användes. Äldre sparade nivåer räknas bara om för visning.
- Telefon, fysisk USB-ingång, enhetslatens och faktisk pekrespons återstår att prova.

# AMBR 0.2.8 Preview 6k

- Play i Sample kräver framåtriktade gränser. För äldre instrument med omvända markörer visas en uppmaning. Instrumentet ändras inte automatiskt.
- Start och slut har projektets befintliga upplösning på 256 värden vardera. Vid långa ljud kan avståndet mellan möjliga gränser märkas även när vågformen är inzoomad.
- Ljudet vid snabba drag, korta loopar och övergångar mellan låt och provlyssning behöver bedömas på telefon. Androids ljudbuffertar påverkar den hörbara fördröjningen.

# AMBR 0.2.8 Preview 6j

- Kurvan visar en vald EQ-nivå. Mix spectrum visar utgången med samtliga hörbara spår och effekter. Stapelhöjder och kurvans ±15 dB har olika skalor. Större sammanlagd förstärkning eller dämpning når grafens kant. Flera höjda band kan ge överstyrning.
- Redigera en nivå i taget. Byte mellan Note EQ, Instr EQ och Master förkastar ett obekräftat utkast. När noter har olika inställningar visas första markerade notens värden. När en kurva ändras och bekräftas får alla markerade noter den. Enbart Bypass bevarar skillnaderna.
- Motorn begränsar filtrets mittfrekvens till 45 procent av samplingsfrekvensen. Vid 44,1 kHz blir det som mest 19 845 Hz. Äldre appversioner som öppnar och sparar ett nytt projekt kan tappa de nya Q-värdena för noter. Arbeta med kopior.
- Ett lokalt SDL-prov täcker layout med syntetiskt ljud. Respons, pekprecision, värme och ljudavbrott vid längre körning återstår att kontrollera på telefon. Ingen körning på Androidemulator eller fysisk enhet.

# AMBR 0.2.8 Preview 6i

- Ändringen hörs när motorn nästa gång planerar den berörda noten. En redan spelad eller schemalagd not kan behöva nästa varv. Motorns befintliga regler för spårhastighet, stegtid och kombinationer med andra effekter gäller. Sammanlagd förskjutning med Swing begränsas till ±5 ticks.
- Stegets Swing har företräde framför Track som i sin tur har företräde framför Global. Flera procenttal kan ge samma antal ticks. Vid olika värden i en markering visas det första stegets värde. Apply utan justering behåller skillnaderna.
- Length varierar befintliga positiva OFF-värden på markerade noter. Det skapar inga nya OFF-kommandon. Små procentändringar kan motsvara mindre än ett helt tick eller volymsteg.
- Byt nivå i Swing eller lämna en enskild Timing-redigering utan Done för att förkasta utkastet. Bekräfta först om du vill behålla ändringen.
- Pekprecision, hörbara störningar och belastning under långvarig uppspelning på Android återstår att kontrollera. Grafisk EQ hör till nästa planerade uppdatering.

# AMBR 0.2.8 Preview 6h

- Telefonprovet är uppskjutet. Avläsning på små skärmar, start med återställningsvarning och växling mellan väljare under pågående uppspelning behöver bedömas på Android.
- Spårval i Chain öppnas genom ett nytt tryck på den aktiva fliken. Enskild Timing visas vid tryck på ett radnummer med en not. Dessa genvägar har inga permanenta extraknappar.
- För att avbryta provlyssning i Sample används Stop överst. Den stoppar även eventuell låtuppspelning. Stop rec och Stop all har olika uppgifter vid inspelning. Ändrad funktion för Play och Loop i Sample hör till den planerade 6k.

# AMBR 0.2.8 Preview 6g

- Första trycket på en tom notcell kan höras även om du sedan dubbeltrycker. Ingen not skrivs vid dubbeltryck. Den visuella ändringen vid enkeltryck kan dröja upp till dubbeltrycksfönstret på 270 ms plus omritning.
- För originalhastighet används en vanlig sampling med Speed 100, Pitch 0 och utan transponering, synk eller påverkande effekter. Ett choppat instrument använder noten till att välja chop. Befintlig volym 0 ger avsiktlig tystnad.
- Känslan i kantzonerna, avbrutna Androidgester, provlyssningslatens och ljud vid pågående uppspelning behöver bedömas på telefon. Prov med syntetiska pekhändelser täcker bara delar av händelsekedjan. Markering finns i Phrase, upp till 16 steg.

# AMBR 0.2.8 Preview 6f

- Auto kräver att Android rapporterar en inspelningsbar extern ingång. En kabel som bara laddar eller ger ljud ut räcker inte. Flera externa ingångar samtidigt kräver ett manuellt val. Vid flera inbyggda mikrofoner väljer Auto den första. En sparad manuell ingång kan behöva väljas på nytt om dess namn eller id ändras.
- Verklig ljudväg, behörigheter, latens, urkoppling och Androids kantgester återstår att testa på telefon. Väntan på tröskeln utan ljud sparar ingen tagning.
- Trim och loopstart använder instrumentets befintliga 8-bitarsvärden. Snitt använder ljudramar. Vid täta snitt kan du behöva zooma för att flytta rätt punkt. Trim får inte korsa befintliga inre snitt.
- Reset trim återställer markerad spelregion. Crop skapar en ny ljudkopia. Ångrahistoriken hör till den öppna redigeringssessionen. Behåll alltid originalet och säkerhetskopiera projekt.

# AMBR 0.2.8 Preview 6e

- Horisontell och vertikal känslighet behöver utvärderas på telefon. I Phrase markerar dragning över radnumren. Scrolla i övriga kolumner.
- Song visar upp till fyra spår i taget. Om en grupp är kortare väljs dess sista spår när motsvarande kolumn saknas.
- I Chain flyttar svep enbart mellan befintliga kedjor. Direktval av ett tomt spår via Track kan skapa en ny kedja och fras.

# AMBR 0.2.8 Preview 6c

- Telefonprov återstår för svep, nypzoom, medhörning, filväljaren och ljud. Använd hörlurar vid medhörning.
- Reset trim gäller instrumentets aktuella ljudfil. Crop skapar en ny fil. Använd Undo edit i samma redigeringssession eller ladda originalet för att ångra en beskärning.
- Trim använder motorns befintliga 256 markörvärden. Inre skärpunkter begränsar ändpunkternas rörelse. Delete region kräver en del av ett ljud utan chops.
- Specialfunktioner i den äldre samplevyn nås med långtryck på Edit audio. Den vyn använder fortfarande originalets gränssnitt.
- Testbyggen har separat appdata och tillfälliga signaturer. Behåll föregående installation tills projekt och ljud är säkrade.

# AMBR 0.2.8 Preview 6b

- Prova latens och fingerprecision på telefon. Uppspelningsmarkören följer renderade ljudblock. Bluetooth och ljudbuffertar kan ge en synlig förskjutning. En pil visar riktningen om ljudet lämnar vyn.
- Nyp isär vid täta chops. Vid för små avstånd är flytt och radering spärrade för att undvika felval. Första trycket i ett dubbeltryck kan höras.
- Att flytta en markör behåller numret. En ny eller borttagen markör kan ändra vilken del senare noter och Slice FX spelar. AMBR skriver inte om fraserna. Undo och Redo för markörer gäller under pågående redigering av samma ljud.
- Trim har 256 lägen per handtag. Inre skärpunkter har precision i ljudramar. Zero söker en övergång i en kanal inom cirka 5 ms, högst 2 048 ljudramar, för inläggning och flytt. Equal behåller exakta intervall. Crop kräver att inre punkter ligger i den valda regionen.
- BPM styr låtens interna klocka, 3–500 BPM. Fritt spelade ljud behåller sin egen hastighet. Extern klocka spärrar ändringar.
- APK:n är en separat testsignerad installation. Behåll tidigare version och använd projektkopior.

# AMBR 0.2.8 Preview 6a

Högerkanalsfallet har reproducerats lokalt. Det är ännu okänt vilken orsak som gav användarens symptom. Visningen efter inspelning, byte mellan instrument, zoom, mörka och ljusa markörer samt prestanda behöver provas på Android. Behåll Preview 6 och använd en projektkopia.

# AMBR 0.2.8 Preview 6

- Telefonprov återstår. Snabb förhandslyssning kan höras även vid första trycket i ett dubbeltryck. Den totala latensen beror på telefonen. Radhöjden är fortfarande knuten till tillgänglig höjd.
- En markerad Phrase kan användas flera gånger i låten. Alla referenser hör ändringarna. Humanize från radmenyn gäller 16 steg. Vid behov, markera ett begränsat antal först.
- Swing visar tillskottet vid första hastigheten i grundgrooven. Variabla hastigheter, effektprioritet, individuella förskjutningar och vilka steg som spelas kan ge annat utfall. Den tidigare tickupplösningen gäller.
- Höga chops kan behöva en ledig effektkolumn. Antalet rader i väljaren ändrar inte hur SLI, transponering eller RNS påverkar ljudet.
- Export trimmed WAV avser hela det framåtriktade Trim-området, även om en enskild chop är vald. WAV sparar PCM utan chopmarkörer och instrumenteffekter. Behåll projektfilen och tillhörande ljud. En lokal WAV-kopia skapas före Androids exportdialog.
- Källvalet visar en sparad preferens tills inspelningen aktiveras. Tidräkningen är en visuell uppskattning från registrerad start. Verifiera fysisk ingång och urkoppling på telefon. Vid test av skärminspelning behövs en video med läsbart ljudspår.
- Preview 6 använder ett separat paket och tillfällig testsignering. Blanda inte APK från olika byggen med samma paketnamn. Säkerhetskopiera filer före eventuell avinstallation.

# AMBR 0.2.8 Preview 5

- Zoom och panorering styrs med text och pilar. Trim har 256 lägen per markör. Skärpunkter i Manual använder ljudramar. För Crop måste uppdelningen vara av.
- A / B omfattar senaste ljudoperationen under pågående redigering. Sparade WAV-kopior finns kvar på disk. Långa ljud kan fördröja gränssnittet vid bearbetning och kräva mycket minne och lagring.
- Om en chop ligger över nottabellen behöver den SLI. Tre upptagna FX-kolumner utan SLI blockerar valet. RNS och transponering kan påverka vad som hörs. Äldre appversioner förstår inte de nya markörkoderna. Arbeta med projektkopior.
- Inget nytt kvalitetstest av stemseparering eller videoimport på telefon i detta steg.

# AMBR 0.2.8 Preview 4

Skillnader mot SampQOL gäller frasomfång, heltalstick, drift inom 16 steg och längd endast för OFF. Inga garantier mot sammanfallande slag vid stora förskjutningar. Preview ger ett ångersteg vid Done. Avbryt återställer direkt utan historik. Förslagen påverkar samtliga referenser till den förhandslyssnade frasen. Ingen mätning mot fysisk MPC.

# AMBR 0.2.8 Preview 3

Provlyssningen gäller alla referenser till samma Phrase i ljudkopian. Redigering under provlyssning kan ändra underlaget. Samma begränsningar för timing som i Preview 2 gäller. Vid enbart en not kan en liten slumpvariation ibland låta som originalet.

# AMBR 0.2.8 Preview 2

- Swingprofilerna är tolkningar utan mätdata från MPC60 eller SP-1200. Flera procenttal kan ge samma tick. Tidigareläggning av första steget hörs först vid återkomst. Vanlig spårhastighet och minst tre tick behövs. DEL och flera avancerade FX har företräde. En markering gäller steg i en Phrase.
- Stems är en experimentell frekvens- och transientuppdelning. Sång och instrument kan blandas, särskilt i mono. Långa ljud måste trimmas till högst 2 880 000 bildrutor (60 s vid 48 kHz). Stäng inte appen under export. Vid maxlängd i stereo behövs ungefär 55 MiB extra PCM-minne och 46 MB ledigt filutrymme.
- Befintliga EQ-banker är begränsade. Om alla används kan en ny bank inte tilldelas. Kraftiga positiva EQ-värden kan aktivera utgångsbegränsaren.
- Verifiera med projektkopior. Äldre appar kan tappa nya värden. Ljudkort, faktisk Android-latens, sporadisk felaktig hastighet och effektstyrka på musik är inte slutverifierade.

# AMBR 0.2.8 Preview 1

Testversion. 128 gäller endast Equal och kräver en ny AMBR-läsare. Övriga lägen har högst 64 delar. Threshold analyserar upp till 60 sekunder och kan göra gränssnittet tillfälligt trögt. Stretch inaktiveras vid chopping. Trim är icke-destruktiv med 256 markörlägen. Off tar bort aktiv uppdelning före ny trimning. Lazy kan påverkas av ljudlatens. Projektkopior rekommenderas.

Androids avkodare måste stödja ljudspåret. Första ljudspåret, mono/stereo PCM16, högst 64 MiB avkodat. Skyddade filer och videor utan ljudspår kan inte importeras. Steg 1 spelas på slaget vid första start. Earlier kräver en föregående spelad rad och gäller inte alla områdesloopar eller köade byten.

# AMBR 0.2.7.12e – Utökad Timing

Standardgroove har sex tick per steg. Markeringen 1/2 utgår från projektets standardgroove och kan vara missvisande vid groovebyte. Kortare steg och angränsande noter kan begränsa förskjutningen. Tidigareläggning gäller från steg 2 inom en fras. Begränsningarna för DEL, specialkommandon, spårhastighet och områdesloop från 12c kvarstår. 12c och 12d förstår bara ±1. Spara kopior.

# AMBR 0.2.7.12c – Timing och FX-hjälp

Timing är ett första test på ±1 tick vid normal spårhastighet med minst tre tick per steg. Early gäller inom frasen från steg 2 och kan utebli vid områdesloop, köat byte eller pågående DEL. Rader med exempelvis DEL, HOP och villkor behåller ordinarie timing. Testa först med en ren not. Äldre appar kan tappa det nya suffixet vid omsparning. Använd projektkopior. Specialeffekter har ibland bara parameternamn och ett generellt råd om värdeområdet. PAN har kvar 128 som mittpunkt.

# AMBR 0.2.7.12a – Live FX

Direkt ändring under en klingande not gäller PAN, TPN, VOL, SVL, SCF, SRS, SCF2/3, SRS2/3, SSP och SPT där instrumentet stöder dem. Övriga effekter, byte från en tidigare effekt och radering kan behöva nästa genomspelning för full verkan. En rad utan egen not ger ingen automatisk förhandslyssning. Korta ljud kan hinna ta slut under dragningen. Tryck då på värdet. Separat förhandslyssning återger inte hela mixen eller andra spår.

# AMBR 0.2.7.12

Tre samtidiga FX-kolumner gör cellerna smalare. Standard är noll vid start. Välj en eller två vid behov. För sammansatta värden används det kombinerade decimaltalet. Den nya vyn redigerar befintliga Table-kommandon. Själva tabelleditorn är fortfarande originalets. En bekräftad ändring hörs när uppspelaren läser steget nästa gång.

# AMBR 0.2.7.11b

Äldre versioner kan läsa sex takter som avstängd synk. Arbeta med en kopia. I den nya vyn är Sync och Clean spärrade när slicing är aktivt. Originalmotorns Clean begränsar tidsförhållandet till mellan 1/32 och 64 gånger källans längd. Mycket korta ljud kanske därför inte fyller en lång taktindelning. Byte mellan Granular och Clean kan höras eftersom de har separata läspositioner.

# AMBR 0.2.7.11a

Preview uppdaterar en aktiv röst. Ett avslutat engångsljud upprepas inte automatiskt. Använd Loop för korta ljud under justering. Ny Attack hörs tydligast vid nästa anslag. WAV-byte och Undo stoppar provlyssning.

# AMBR 0.2.7.11

Table och More leder till äldre vyer i denna version. Finjustering i cent gäller sampleinstrument. Äldre programversioner kan ignorera det valfria fältet och förlora finstämningen vid omsparning. En del syntar använder egna envelope- och filtermodeller och redigeras vidare via More. WAV-byte gäller hela instrumentplatsen, inklusive alla fraser som använder den.

# AMBR 0.2.7.10

Ny namninmatning stöder A–Z, a–z, siffror, mellanslag, bindestreck och understreck. Max 24 tecken för projekt och WAV, 15 för instrument. Välj ett ledigt WAV-namn även vid export. Recordings behåller färdiga tagningar efter byte av ljud och kan växa över tid. Recent kan innehålla flyttade filer. Kontrollera sparning med den aktuella Android-lagringen innan värdefulla projekt används.

# AMBR 0.2.7.1d

Vid olika hastigheter på samma Song-rad används första aktiva spårets puls. Kontrollera på telefon med egna ljud. Androids filväljare och laddning av ljud kan fortfarande ge tillfälliga avbrott.

# AMBR 0.2.7.1

- Parameters och andra äldre vyer finns kvar under övergången. Filväljaren har fortfarande WAV-import utan intern provlyssning.
- Ett kort nottryck kan vänta 270 ms på ett andra tryck. Utvärdera fördröjning och ljud på telefon.
- Delete tömmer instrumentplatsen. Referenser finns kvar och kan spela ett nytt ljud om platsen återanvänds. Varningen söker direkta referenser i fraser och lager.
- Testversionen har eget paket och tillfällig signering. Använd kopior av projekt.

# AMBR 0.2.7

- Spårval kan skapa tom Chain och Phrase redan vid navigering. Ångra vid behov. En befintlig kedja utan fras öppnas i Chain.
- Korta namn visar upp till sju tecken och kan sammanfalla. Egna sparade namn och aktivitetsindikatorer saknas. Senaste not och instrument lagras bara under sessionen.
- WAV använder Androids filväljare. Line In, samtidiga ljud, gesttiming och ikonens maskning behöver telefonprov. Testpaketets nyckel är tillfällig.

## 0.2.6

- Kabelstödet är en testkandidat. Appen behöver en inspelningskälla som Android faktiskt exponerar. Kontrollera Inputs och Refresh om den inte syns. Äldre sparade ingångsnamn kan behöva väljas om. Första behörighetsfrågan kan kräva ett nytt försök.
- Hållinspelning börjar efter gestgränsen och öppning av ljudet. Starta gärna bandet med lite marginal. Uppspelning och inläsning kan påverkas av ljudomstart. Kanalantal och ljudkvalitet är inte verifierade.
- Kort tryck på None inväntar dubbeltrycksgränsen 270 ms. Ogiltig WAV eller avbruten start efter instrumentinitiering kan lämna en tom sampler. Dubbeltryck öppnar ännu bara WAV. Bibliotek, MP3 och skärminspelningar följer planen.

## 0.2.5

- Gränsen för långtryck är 450 ms. Känslan och rörelsetoleransen återstår att prova på telefon. I Phrase skapar None ett instrument på den lediga platsen. Ett nytt Sample behöver därefter en ljudfil eller inspelning.

## 0.2.4

- Instrumentval, provlyssning, pekprecision och öppning av samplern behöver provas på Android. Vissa ljud kräver en fil, MIDI eller en aktiv ljudingång innan de hörs.
- Äldre specialvyer och teckeninmatning kan fortfarande använda den tidigare panelen. I Parameters ligger extrakommandon under Tools. Trackerflikarna och den numeriska redigeringen från 0.2.3 finns kvar.

## 0.2.3

- Numeriska celler använder pilar och steg om tio. Direkt tangentbordsinmatning återstår. Tryck OK innan du byter cell eller flik om du vill behålla det nya numret.
- New skapar en ny hänvisning med ett ledigt nummer. OK på ett befintligt nummer delar innehåll. Ändringar i en delad kedja påverkar alla positioner som använder den.
- I förenklade projekt följer redigeringen projektets längd och delningsregler. Om en tidigare rad saknas kan den behöva fyllas först. Klassiska projekt är huvudfallet för testet.
- Sample, Instr, Mixer och de avancerade vyerna behåller delar av tidigare navigation. Fysisk testning krävs för pekprecision, uppspelning och läsbarhet.

## 0.2.2

- Import Audio stöder WAV i originalets format. MP3 och video återstår. Kopieringen sker på Androids UI-tråd och laddningen pausar ljudet kortvarigt. Stora filer kan ge märkbara avbrott. En ogiltig WAV kan lämna en kopia eller tom instrumentplats.
- Use as Instrument väljer ljud för nästa not. Lägg själv noten i Phrase. Delade fraser kan påverka flera positioner.
- Volym på ett steg bekräftas när fingret släpps. Instrumentval i Phrase visar nummer. Instr visar namn. Pitchreglaget gäller sampleinstrument. Instrument-, mixer- och markörändringar har ingen ny ångrahistorik.
- Inspelning på en upptagen plats börjar med New recording som väljer en ny plats. Kontrollera ingången och tryck Record. Start, specialvyer och More använder fortfarande den äldre panelen.
- Telefonprov krävs för läsbarhet, JNI-import, markörernas placering, förhandslyssning, mikrofon, USB och mätare.

## 0.2.1

- Start, filhantering, dialoger och avancerade sidor kan fortfarande använda den mindre vyn. De fem flikarna och transporten visas i huvudvyerna. 15 rader kan ge mindre än 48 dp på korta skärmar.
- En befintlig kedja helt utan fraser kräver Chain. Plus i Song gäller lediga celler. Phrase på en tom vald cell skapar också en fras.
- Sample kan lägga till ett instrument om inget sampleinstrument finns. Rec från andra huvudvyer öppnar Sample. Kontrollera källan innan inspelning. Loop väljs inför nästa start.
- Separata testinstallationer har egen privat lagring. Lokalt bygge och Actions kan ha olika testcertifikat.

# Öppna frågor i 0.2

- Första versionen av pekpanelen kräver telefonprov. Den övre redigeringsytan har fortfarande originalets täta rader, hexadecimala värden och flera engelska förkortningar. Alla celler uppnår inte 48 dp. Testa även skärmutskärningar, systemgester och små skärmar.
- Panelen använder originalets redigeringskommandon. Specialfunktioner som tidigare krävde hållna knappar, flervalskombinationer eller rörelsespakar har ännu inte fullständiga egna pekflöden. Kontrollera särskilt undermenyer och filnamnsinmatning. En del skärmar visar enbart grundkommandon. Chain är kvar som egen undersida.
- Notknapparna visar tolv kromatiska toner per oktav. Anpassad stämning, andra skalor, velocityval och bevarande av befintlig stegvolym behöver vidare arbete. Välj en tom rad när du testar.
- Ingångar visas i Androids ordning. Arm 1–4 följer listan, inte permanenta enhetsnummer. Den tidigare observationen Input disconnected på SM-S942B är ännu oförklarad. Pekändringen ändrar inte drivrutinen. Fysisk USB-inspelning, fullständig ljudexport och uppdatering är fortfarande oprövade.
- Tidigare licens- och signeringsbegränsningar gäller även denna version.

# Öppna frågor i 0.1

- ARM64, Android 8+ är det enda byggda målet. Användaren bekräftade senare installation, start och ljud. Offlinefunktion, bakgrundsljud och uppdatering återstår. Inga resultat från emulator eller USB-hårdvara.
- SDL Android ersätter AAudio som standard i prototypen. Latens, CPU-kostnad för kontroll av ljudväg, hårdvarans stereostöd och beteende vid urkoppling måste mätas. En enhet åt gången. Kort utan Android-drivrutin, med för hög strömförbrukning eller utan kompatibelt inspelningsformat kan nekas. Samma produktnamn kan ge tvetydigt återval. Aktiv källa visas tillfälligt.
- Originalgränssnittet har kvar virtuella kontroller, hexadecimala värden, originalets versionssträngar och fullSensor. Link är inaktivt trots att befintliga menyer kan nämna funktionen. Två samplemappar undantas enligt LICENSE_NOTES.md.
- Videoimport och direkt systemljud är utredda men inte införda. Androids befintliga sampleimport kräver WAV. Tidigareläggning av noter behöver en separat schemaläggningslösning.
- Gradle-distributionen kunde inte hämtas via wrappern i den lokala miljön. Det verifierade SDK-skriptet bygger bara store för ARM64. Bygget ger befintliga C++-varningar och Java-varningar om äldre API:er. Ingen permanent signeringsnyckel har installerats.
