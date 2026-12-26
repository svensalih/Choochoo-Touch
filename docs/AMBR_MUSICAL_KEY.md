# Tonart från en musiksampling

[Använd Sample Key i Preview 30a](AMBR_EVOLVE.md#sample-key) · [Teknisk implementation](../ARCHITECTURE.md#musical-key-detection). Nedan följer den ursprungliga förstudien.

**AMBR · Förstudie för Preview 30a · Extra High · Utgångspunkt [Preview 30](https://github.com/svensalih/Choochoo-Touch/tree/a69889900de0445dd11e21c6bdf56cb8929a1fc7)**

**Rekommendation.** Gå vidare med en separat tonartsanalys bakom samma **Auto Detect**. Låt musikern prova förslaget på exempelvis basen till en loop. Visa när olika tonarter delar tonerna. Skriv aldrig en gissad oktav i Root Note. Fråga innan Project Key ändras. Godkänn en begränsad prototyp i AMBR först efter jämförelser med egna samplingar.

[Hämta PDF och fristående provsida i ZIP](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview30a-study-zip/AMBR-Preview-30a-Forstudie.zip) · [Mätresultat](../tools/ambr_key_study/results.txt) · [Nuvarande Evolve Pitch](AMBR_EVOLVE.md#pitch)

Den här studien lämnar app, ljudmotor, projektformat, versionsnummer och APK oförändrade. Försöken använder mätdata. Användarens musikstycke och en fysisk telefon har inte ingått i mätningarna.

## Prova med din sampling

1. Packa upp ZIP-filen och öppna Tonartsprov.html i en webbläsare med JavaScript. Välj en okomprimerad **PCM-WAV**, 16 eller 24 bitar, mono eller stereo, 8–192 kHz. En förhandsvisning i en filhanterare kan sakna stöd för JavaScript.
2. Analysen startar vid filval. Ändra vid behov start och slut i sekunder. Tryck **Analysera**. Jämför först ett parti på 8–16 sekunder med ett annat i samma musikstycke. Välj gärna ett parti med flera ackord. Ett ensamt ackord kan passa i många tonarter.
3. Tryck på ett förslag. De understrukna tonerna ingår i skalan. När två alternativ delar toner visas dur först oavsett poäng. Exempelvis F Major och D Minor delar samma sju toner. Örat får avgöra vilken som känns som hemma. Ett eventuellt tredje alternativ har en annan tonsamling.
4. Vill du testa resultatet i Preview 30 kan du välja en annan fras med exempelvis en samplad baston med känd Root Note. Gå till **Phrase → Menu → Evolve → Pitch → Project Key → This Phrase**. Lägg först till Pitch via **+ Parameter** om den saknas. Prova föreslagen ton och skala. Välj Cancel för att ångra. Om frasnumret används på flera ställen omfattar This Phrase alla dess förekomster.
5. Anteckna om tonerna fungerar mot loopen. Om olika delar ger olika förslag kan det vara musikaliskt motiverat. Om resultatet växlar i samma avsnitt är det ett fel att undersöka.

Provsidan hämtar små PCM-utdrag med filväljarens läsbehörighet. Ingen uppspelning, uppladdning eller lagring. Den har ingen anslutning till AMBR. Den är en separat metod för att prova skalor, med en egen WAV-läsare. I appen bör redan avkodat ljud användas även vid import från video.

## Vad behöver musikern veta?

| Uppgift | Svar som hjälper | Vad som kan gå fel |
|---|---|---|
| Spela en ensam bas eller röst i rätt tonhöjd | **Root Note** med oktav, till exempel F3 | Ett basljud i en mix kan dominera utan att ange tonarten. |
| Lägga en ny bas över en loop | **Sample Key**, exempelvis D Minor, och en möjlig parallelltonart | Tonart beskriver inte varje ackord. En skalton kan skära sig mot ett enskilt ackord. |
| Stämma två hela loopar mot varandra | Förslag till en fast transponering först efter val av källtonart och mål | Halvtoner flyttar alla toner. Dur förblir dur. Vid vanlig sampling ändras även längden. |
| Hitta toner i chops | Välj en viss region. Prova Root Note där en ensam ton finns | En chop kan innehålla flera toner. Att lagra en grundton per chop kräver egen hantering när gränserna flyttas. |

Behåll den vanliga tonhöjden på källspåret. Ett rent basljud i ett annat spår kan använda den föreslagna skalan för Evolve. Vid transponering av hela musiksamplingen kan ackord, bas och slagverk flyttas tillsammans. Evolve Pitch kan inte garantera att alla dessa toner hamnar i målskalan.

**Ett konkret exempel.** Lägg en loop i T1 och låt den spela vid originalhastigheten. Förslagen F Major och D Minor för loopen ger samma tonförråd för en korrekt stämd bas i T2. Välj ett av dem för T2, sätt Pitch till 5 st och jämför Wander med Bypass. En okänd grundton på T2 ändrar förutsättningarna. Då används relativa intervall. Ange instrumentets verkliga ton innan du jämför.

## Varför Preview 30 visar No clear single note

[Input::copy och detect](../tracker/src/touch_root_detect.h) tar upp till fem utsnitt på högst 220 ms från hela det trimmade området. Kanaler analyseras separat. Det krävs minst 40 ms. En period måste vara tydlig, grundfrekvensen måste finnas och minst 62 % av den viktade signalen i de medräknade fönstren måste ge en användbar bedömning. En spridning på mer än 65 cent mellan de godkända uppskattningarna räcker för att avstå.

[Provet med Preview 30:s detektor](../tools/ambr_key_study/baseline.cpp) kördes i Linux på en fyra sekunder lång buffert vid 48 kHz. Tystnad, en stationär treklang och två olika toner i separata halvor gav inget förslag. Varje halvdel för sig gav väntad ton när trimgränserna flyttades in i respektive del. En ren 440 Hz-signal gav A4. En stark 110 Hz-signal samtidigt med en svagare treklang gav A2.

**Slutsats.** Enstaka toner kan bedömas rätt. En mix kan både avvisas och feltolkas som en ensam ton. En lösning som försöker hitta tonart endast efter ett misslyckat försök med Root Note skulle missa det senare fallet. Exakt vilket villkor som utlöste meddelandet i användarens fil är okänt.

## Hur det bör fungera i appen

- **Ett tryck på Auto Detect** i den befintliga instrumentvyn. Kör ett kort tonprov och sök samtidigt efter flera tonklasser i tillräckligt långa regioner. Använd samma vy för resultatet. Manuellt tonval, Preview, Apply och Cancel ska vara kvar.
- **En tydlig ensam ton** ger nuvarande Root Note med oktav. **Musik med flera toner** ger förslag under Sample Key. Vid motstridiga signaler får användaren växla mellan Note och Key direkt på resultatet. Ett avslag ska förklara vad användaren kan göra, exempelvis välja en längre del eller ett avsnitt med mer harmoni.
- **Vid tvekan** visas två närliggande val eller inget förslag alls. Visa högst tre när det finns en konkurrerande skala. Använd aldrig en otestad procentsiffra. Ett färgbyte får inte vara enda bekräftelsen.
- **Ingen automatisk ändring.** Föreslagen första integration visar resultatet där Auto Detect redan finns. Ett separat, uttryckligt val kan föra resultatet till ett utkast för Project Key. Visa innan Apply hur många ärvande fraser som berörs. Behåll This Phrase, Custom och Classic. Om användaren kom direkt från Instr kan aktuell Phrase vara orelaterad. Välj då ingen målfras åt användaren.
- **Snabb väg till en annan fras.** I ett följande försök kan den senast analyserade tonarten erbjudas under This Phrase i Pitch-vyn medan samma projekt är öppet. Visa alltid vilket instrument den kom från. Rensa förslaget vid ändrad ljudkälla eller trimning. Ingen ny permanent flik.

## Teknisk jämförelse

| Metod | Styrka | Bedömning för AMBR |
|---|---|---|
| Befintlig periodanalys | Ger ton med oktav för ett stabilt ljud | Behåll för Root Note. Saknar sammanhang för musikstycken. |
| Räkna hur mycket som ligger i varje skala | Billigt, begripligt och testbart | Dur och naturlig parallellmoll delar alla toner. Oavgjort i alla 24 grundproven. |
| Tonklassprofil och tonala vikter | Tar hänsyn till vilka toner som är framträdande. Kan ge en alternativ tolkning | Rekommenderad första metod. Testa mot basdominans, genre, modal musik och korta slingor. |
| Ackordföljd och hur musiken avslutas | Kan skilja tonarter med samma toner när harmoniken är tydlig | Jämför senare på egna längre inspelningar. Många loopar saknar tydligt slut. |
| Färdig analysmotor eller tränad modell | Kan utvärderas mot annan repertoar | Utred modellstorlek, licens, träningsmaterial, Androidkostnad och oberoende nytta först. Inga nya beroenden har lagts till. |

### Fristående signalprov

[Provsidan](../tools/ambr_key_study/model.html) tar högst 40 utsnitt à 200 ms, spridda över markerat område med en liten bestämd variation för att undvika att mäta på samma slag i varje varv. Den kräver minst åtta fönster, ungefär 1,6 sekunder. Det är en provgräns. Mer harmoniskt innehåll brukar behövas för en hel tonart.

1. Dra bort likspänning och använd Hann-fönster. Kör FFT per kanal och summera effekt för att hantera motfas. Välj upp till 20 lokala toppar kring 65–3 200 Hz, med interpolering av frekvensen.
2. Uppskatta en gemensam finstämning ur avvikelserna från närmaste halvton. Lägg topparnas vikt i tolv tonklasser oavsett oktav och normalisera varje fönster. Jämför båda halvorna. Avstå vid för få ledtrådar, olika tonala avsnitt eller stämning nära en halvtonsgräns.
3. Beräkna täckningen för alla tolv dur- och tolv naturliga mollskalor. I försöket läggs 0,75 gånger en viktad summa av grundton, ters och kvint till täckningen. Vikterna är 0,60, 0,25 och 0,15. Dessa val är hypoteser. En skillnad mellan första och andra poängen är ingen sannolikhet.
4. Visa alltid den högst rankade kandidatens dur- och mollpar tillsammans, dur först, utan förvalt svar. En annan nära skala kan ge en tredje kandidat. Om mängden användbar information är liten är det bättre att föreslå ett annat avsnitt.

### Vad försöken visade

[Beräkningar och testvektorer](../tools/ambr_key_study/probe.cjs) använder oberoende konstgjorda spektrum med samtidiga toner. Varje grupp innehåller 24 fall, ett för varje tänkt dur- och mollcentrum. Den ordning som råpoängen ger är skild från den presenterade ordningen. Testerna visar avsiktligt både styrkor och fel. Materialet beskriver inte hur ofta algoritmen lyckas på musik.

| Testgrupp | Råmodellens förstaval motsvarade avsedd referens | Referensen ingick i det visade paret |
|---|---:|---:|
| Grundprov | 24 av 24 | 24 av 24 |
| Gemensam förskjutning +28 cent | 24 av 24 | 24 av 24 |
| Övertoner, tillsatt brus och motfas, tre separata grupper | 72 av 72 | 72 av 72 |
| Svag grundton | 21 av 24 | 24 av 24 |
| Stark kvint | 24 av 24 | 24 av 24 |
| Parallelltonartens grundton betonad | 0 av 24 | 24 av 24 |
| Förskjutning +56 cent över halvtonsgränsen | 0 av 24 med ursprungsetiketten | Avstod i alla 24 |

I parallellprovet hade 20 av 24 ett tydligt utslag enligt de första heuristiska gränserna trots att grundtonen i referensen inte vann. En annan tolkning av de konstruerade signalerna är musikaliskt möjlig. Huvudpoängen är att ett starkt utslag inte är belägg för säker tonart. Vid +56 cent ligger nästa tempererade ton närmare. Den ursprungliga etiketten kan inte entydigt härledas ur ljudet. Provsidan visar därför ett stämningsmeddelande nära gränsen.

Separata kontroller avvisade bland annat tystnad, ensamt sinusljud, en stationär treklang, brus och korta brusimpulser. Två olika tonala delar gav ett råd om att välja kortare utsnitt. Kontrollerna påverkade utvecklingen av reglerna och är inte ett oberoende valideringsmaterial. Sju samplingsfrekvenser provades från 8 till 192 kHz.

### Kopplingen till Pitch och projektfiler

[PitchPlan](../chipnomad_lib/phrase_pitch.h) använder samplets Root Note, instrumentets stämning, eventuell transponering och befintlig tonhöjdsförskjutning för att hitta tillåtna intervall. [Det separata kodprovet](../tools/ambr_key_study/targets.cpp) jämförde alla tolv par av dur och naturlig parallellmoll, tolv kända grundtoner och tre transponeringar. Alla 432 jämförelser gav identiska målmängder. När grundtonen saknades skilde sig samtliga 36 målmängder. Därför kan två förslag hjälpa lika mycket när en bas med känd grundton ska följa samplingen. Detta test mäter möjliga förflyttningar, inte hur alla toner låter ihop.

- [Instrumentets rootMidi](../chipnomad_lib/project_instruments_io.cpp) är en ton med oktav eller okänd. Ett musikstycke i D-moll ger ingen information om vilken oktav D ska ha. Behåll värdet vid alla tonartsförslag.
- [Project Key och This Phrase](../tracker/src/touch_pitch_key.inc) kan redan lagra Major och Minor via [CCT 34](../chipnomad_lib/project_io.cpp). Första steget behöver bara ett tillfälligt analysresultat. Ingen ny filversion behövs om endast en uttryckligt vald tonart förs till ett av dessa befintliga fält. Ett bestående Sample Key per instrument kräver en separat plan för CCT, CNI, export, kopiering och äldre läsare.
- Resultatet avser den trimmade källan vid originalhastighet. Vid en fast förskjutning, till exempel +2 st från D Minor, hörs E Minor på en vanlig C-4 utan övriga ändringar. Transponeringar i Chain, flera nothöjder och Pitch FX kan ge olika klingande tonarter för samma material. Visa **Source key** och varna för transponering vid överföring. Påstå aldrig att en enda analys beskriver hela låtens slutmix.
- **Chops.** Börja med det trimmade musikstycket. En enskild chop kan senare analyseras på uttryckligt val. Så länge instrumentet bara lagrar en Root Note får analys av en enskild chop inte skriva över alla andra. Behåll sliceval och timing.

### Android och resursbudget

Återanvänd [redigerarens avbrytbara bakgrundsarbete](../tracker/src/touch_root.h) och [trimgränser](../chipnomad_lib/project_instruments.h). Ta en ägd kopia av nödvändiga PCM-fönster i små omgångar utanför ljudtråden. Lägg till ett generationsnummer för ändringar i ljudet på samma minnesadress. Kontrollera projekt, instrument, generation, kanalantal, samplingsfrekvens, trim och eventuellt sliceval före publicering. Avbryt vid ny analys, manuellt val, byte av ljud, projektbyte eller Cancel. Ett gammalt jobb får inte skriva över ett nyare. Håll analysen borta från uppspelningens och inspelningens realtidskod.

AMBR använder redan [Signalsmith Linear](../chipnomad_lib/synth/sample_transient.cpp) med [MIT-licens](../chipnomad_lib/external/signalsmith/signalsmith-linear/LICENSE.txt). Ett separat [C++-prov](../tools/ambr_key_study/fft_cost.cpp) mätte endast 80 FFT-beräkningar, två kanaler för 40 fönster. Medianen av elva körningar efter uppvärmning på Linux x86-64 med GCC 14.2 och -Os redovisas nedan. Fönsterkopiering, spektraltoppar, klassning, vyer och Android ingår inte.

| Källa | FFT-storlek | PCM om alla utdrag kopieras | Endast FFT |
|---|---:|---:|---:|
| 44,1 kHz | 16 384 | 1 411 200 byte | 28,45 ms |
| 48 kHz | 16 384 | 1 536 000 byte | 32,29 ms |
| 96 kHz | 32 768 | 3 072 000 byte | 35,67 ms |
| 192 kHz | 65 536 | 6 144 000 byte | 187,45 ms |

Arbetsminne för FFT tillkommer. Jämför på telefon med lågpassfiltrering och sänkt analysfrekvens för 96 och 192 kHz innan beslut. Mät även uteblivna ljudbuffertar under samtidig uppspelning. Fristående HTML använder egen JavaScript-FFT och läser en liten del åt gången. Tabellen gäller endast det separata C++-provet.

## Beslut och nästa prov

**Gå vidare med ett begränsat försök efter godkännande.** Behåll Auto Detect för enstaka toner, visa parallelltonarter när musik känns igen och tillåt att analysen avstår. Skjut upp ackordidentifiering, automatisk transponering och lagring per chop. Den här förstudien ger inga belägg för att de skulle vara tillförlitliga.

1. Prova fristående med 5–10 egna avsnitt. Ta med en tydlig harmonisk loop, en bastung mix, ett ensamt ackord, ett trumavsnitt och en inspelning med varierande hastighet. Notera tidsgränser och vad som passar vid gehör.
2. Innan en produktionsalgoritm väljs, jämför på en separat samling med tillstånd att använda materialet. Märk flera delar per låt, men håll samma låt på samma sida av gränsen mellan justering och utvärdering. Tillåt osäker, modal, skiftande eller ingen tonart. Mät exakt förstaval, rätt tonförråd, referens bland visade alternativ, fel vid starkt utslag och hur ofta analysen avstår. Redovisa kategorierna var för sig.
3. I en senare Androidprototyp, kontrollera sparad Root Note, CCT/CNI, Cancel, Undo, snabba omval och att annan fras eller projekt aldrig ändras utan Apply. Jämför responstid, minnestopp, ljudavbrott och batteripåverkan på minst en enklare och en nyare telefon. Testa importerat videoljud efter avkodning, liveinspelning efter Stop, långa filer och motfas.
4. Godkänn först när användaren upplever att resultatet hjälper till att lägga en stämma till en riktig sampling snabbare. Om rätt tonförråd är användbart men toncentrum varierar, behåll parvis presentation. Om falska förslag dominerar, behåll manuell skala och utvärdera bättre separation av tonalt och rytmiskt innehåll.

## Källor och reproduktion

- Essentia [HPCP](https://essentia.upf.edu/reference/std_HPCP.html) beskriver hur spektraltoppar sammanställs i en tonklassprofil. [KeyExtractor](https://essentia.upf.edu/reference/std_KeyExtractor.html) och [Key](https://essentia.upf.edu/reference/std_Key.html) beskriver stämning, profiljämförelser, skillnaden mellan de starkaste kandidaterna och alternativa profiler. Förstudien har egna förenklade vikter. Ingen kod, modell eller profil från Essentia följer med. [Licensvillkor](https://essentia.upf.edu/licensing_information.html) behöver granskas separat vid eventuell framtida integration.
- [mir_eval.key](https://mir-eval.readthedocs.io/latest/api/key.html) skiljer exakt resultat, kvintrelation, parallelltonart och samma grundton med olika modus. Det är en utvärderingsmetod mot kända svar. En sådan poäng är ingen säkerhetsprocent för en ny fil.
- Kör `bash tools/ambr_key_study/run.sh` från projektroten med Linux, g++ och Node 24. [Rårapporten](../tools/ambr_key_study/results.txt) anger antal fall, rätt rått förstaval, antal starkare utslag, avvikande förstaval bland dem, osäkra svar, avstådda svar, rätt par och referensen bland samtliga visade alternativ.
- Kör `g++ -std=c++17 -Os -Ichipnomad_lib/external/signalsmith tools/ambr_key_study/fft_cost.cpp -o /tmp/ambr-key-fft && /tmp/ambr-key-fft` för separat tidsprov. Tider varierar.
- Kör `python3 tools/ambr_key_study/offline_check.py` med Playwright, Chromium och Node för provsidans innehåll. Testet laddar HTML direkt i ett isolerat webbläsarfönster. Filval, 16/24-bitars PCM, motfas, felaktig fil, tidsval, avbrott, tonval och bredder 320–591 px kontrollerades utan externa anrop. Den hanterade webbläsaren blockerade direkt navigering till lokala filsökvägar. Att öppna den nedladdade HTML-filen från en telefon är fortfarande ett manuellt prov.
