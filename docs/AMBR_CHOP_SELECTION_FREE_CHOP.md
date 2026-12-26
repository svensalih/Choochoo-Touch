# Preview 31 · Kompletterande förstudie av Chop Selection och Free Chop

**Beslut som föreslås.** Ge Sample Start ett enda val av område. Behåll **Current Chop** som utgångsläge för befintligt material. Välj **All Chops** för befintliga bitar och **Whole Sample** för nya utsnitt ur ett helt ljud. Gör **Random → Each hit** till det första förslaget i de två nya lägena. Alla ändringar ska gå att provlyssna på, avbryta och frysa.

**Status.** Fristående försök på [30b](https://github.com/svensalih/Choochoo-Touch/tree/180b104a08d2ebe041e27284d599896330e15798), som tillägg till [första studien av Sample Start](AMBR_EVOLVE_SAMPLE_START_31.md). Ingen ändring av appen, projektformatet eller den installerade versionen. Ingen ny APK. [Modell och svensk snabbguide i ZIP](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31-chop-study-zip/AMBR-Preview-31-Chopstudie.zip) · [Källkod till provet](../tools/ambr_chop_study/) · [Resultat](../tools/ambr_chop_study/results.txt) · [Testplan](../TESTING.md#preview-31-chop).

## Musikerns första minut

En fältinspelning på 30 sekunder räcker för ett första försök. I det föreslagna arbetsflödet lägger du fyra noter på raderna 01, 05, 09 och 13 och markerar dem. Öppna **Phrase → Menu → Evolve → Sample Start**. Välj **Whole Sample**, sätt **Length** till **0,5 Beats** och välj **Random**. Vid 80 BPM hörs upp till 375 ms av inspelningen på varje slag vid normal tonhöjd. Med **Each hit** väljs nya ställen i inspelningen när frasen upprepas. Varje slag ligger kvar på sin rad.

Vill du ha ett stabilt första slag, välj bara de tre övriga raderna. Vill du alltid höra början av ett riktigt trumslag, gör först chops vid de naturliga anslagen och välj **All Chops**. Ett fritt utsnitt kan lika gärna börja mitt i ett ljud eller i en paus. Om bara några få ljud passar ihop, dra in de två gränserna kring dessa.

| Val i Sample Start | Vad får variera? | Slutpunkt | Mest användbart för |
| --- | --- | --- | --- |
| Current Chop | Starten inom notens egen chop, eller inom ett odelat ljud | Slutet av samma region | Bevara identiteten hos slaget, variera anslaget |
| All Chops · Chop Selection | Vilken befintlig chop som spelas | Slutet av vald chop | Trummor, omkastade ord, befintliga Lazy- och Manual-gränser |
| Whole Sample · Free Chop | Ett tillfälligt utsnitt i det trimmade ljudet, även när inga chops finns | Start plus Length inom valt område | Röster, ljudmiljöer och nya detaljer ur långa inspelningar |

**Whole Sample utgår från synligt trim.** Det får korsa inre chopgränser, aldrig en trimgräns. Ingen ny bit skrivs in i samplerns choplista. Originalet ligger kvar och inga nya instrument eller ljudfiler behövs. Att byta sampling, transponera en Chain eller ändra klippgränser efteråt kräver särskild kontroll av sparade träffar.

## Prova nu i den fristående modellen

1. Packa upp ZIP-filen och öppna **AMBR-Chop.html** i en webbläsare med JavaScript. Den tysta bilden visar åtta sekunder. Alla tidsvärden nedan utgår från skissen. Välj **Återställ** för att börja om med samma ljud.
2. Börja i **All Chops** med åtta lika stora bitar, **Random**, **Each hit** och Amount 100 %. Raderna visar 7, 4, 3 och 8. Tryck **Nästa takt**. Nu visas 3, 8, 2 och 6. Vid **Freeze** ligger dessa kvar även när du bläddrar. Tryck **Släpp**.
3. Byt till **Each cycle**. Vid oförändrat Evolve-förlopp ger **Nästa takt** samma urval. **Nästa varv** ger nya mål. Ett slumpval får råka upprepa förra värdet. En ny takt och ett nytt Evolve-varv är olika saker.
4. Välj **Whole Sample** och **Återställ**. Vid 80 BPM och 0,5 Beats visar första takten starttiderna 5,998 · 3,572 · 2,188 · 6,984 sekunder. Alla fyra utsnitt är 375 ms. Testa 1 Beat eller 150 ms. Dra i den övre och den nedre gränsen, alternativt skriv tider. Lyser hela området har du bara ett möjligt läge. Förkorta då Length eller bredda området.
5. Sänk volymen. Välj en egen WAV med tydligt olika ljud i olika delar. Tryck **Spela takt** för fyra anslag eller välj en rad och tryck **Spela rad**. Prova **Nästa takt → Spela takt**. Frys ett läge, prova igen och släpp det. Bara ett nytt tryck på en uppspelningskontroll startar ljud.
6. Välj **Wander** eller **Wave** och dra Evolve långsamt. **Amount** begränsar avståndet. I modellen ställer du förloppet själv och kan jämföra samma ögonblick över flera takter. Reglaget börjar på toppen för att du ska höra skillnad direkt. I appen ska förloppet följa Evolves klocka.

I modellen är All Chops en jämn provindelning på 4–128 delar. Whole Sample demonstrerar fallet med ett odelat ljud. Filen stannar i webbläsaren. Läsaren använder högst 30 sekunder PCM-WAV med en eller två kanaler, 16 eller 24 bitar och 8–192 kHz om webbläsaren klarar samplingsfrekvensen. Ingen uppladdning eller lagring. Korta ramper dämpar kanterna. **Freeze i modellen** håller fyra visade val i minnet. Den läser inga AMBR-filer och simulerar varken andra effekter, mobilens filhanterare eller kontinuerlig transport.

## Vad AMBR redan kan

[Random Slice, RNS](../chipnomad_lib/playback.cpp#L1048) kan välja bland färdiga slices för ett samplat instrument. Det finns lägen för nytt val vid varje anslag, ett val per uppspelningsstart och ett val som hålls tills värdet ändras eller spåret nollställs. [Pekgränssnittet](../tracker/src/touch_fx.inc#L71) har redan en kort hjälptext. [Referensproven](../tracker/tests/test_random_fx.cpp#L103) bekräftar bland annat att RNS inte skapar utsnitt ur ett odelat ljud.

| Väg | Styrka | Begränsning |
| --- | --- | --- |
| Befintlig RNS | Snabbaste vägen om du bara vill slumpa färdiga chops | Saknar styrt delområde, Evolve-förlopp och fryst utsnitt per källrad |
| [Skriva nytt chopnummer i Phrase](../tracker/src/touch_note.h#L65) | Tydligt och redigerbart efteråt | Ändrar notdata, kan kräva SLI, kan påverkas av transponering och kan inte ange ett fritt slut |
| Gemensamt val vid anslaget | Behåller not, rytm, övriga noter och ljudfil. Samma beslut kan användas av visning och Age | Kräver ny hantering i rösten, frysning och sparande |

**Slutsats.** Behåll RNS för enkla slumpval och befintliga projekt. Återanvänd dess princip att göra ett val per anslag. Evolve behöver en reproducerbar källa för slumpvärden och ett sätt att spara resultatet. Koppla inte in en andra slumpning efter RNS. När RNS eller en annan otillåten effekt styr raden ska Start visa en kort orsak och lämna raden i fred.

## Förslag till pekgränssnitt

Låt Sample Start visa ett tryckbart områdesnamn över vågformen. Tryck på namnet för de tre valen. Behåll neutral Evolve-start. Ett ljud utan indelning erbjuder Current Chop under namnet **Sample Start** och **Whole Sample**. Visa **All Chops** när instrumentet har användbara chops. Rör aldrig inställningarna automatiskt när ett instrument byts.

- **All Chops.** Handtagen hoppar mellan verkliga gränser. Skriv första och sista chopnummer direkt. Båda ingår. Alla giltiga höga nummer till 128 måste fungera utan nya FX-kolumner. Låt även enskilda mycket korta originalchops spelas hela.
- **Whole Sample.** Gränserna anger hela sökområdet. Visa Length i ms eller Beats. Längden går att ändra oberoende av hur långt starten får flyttas. Ange effektiv längd om området blir kortare. Vid bara ett möjligt läge, visa **Only one position**. Behåll numerisk inmatning och planerad nypzoom från den första studien.
- **Gemensamt.** Återanvänd Amount, rörelse, Duration och Recovery. Visa **Each hit / Each cycle** bara under Random i de två nya lägena. Låt senast valda rad stå kvar i fokus. Visa aktivt utsnitt som ett band, med tydliga markeringar av både start och slut. Förväntad position och verkligt anslag ska gå att skilja åt.
- **Blandad markering.** Samma gränser i procent eller chopnummer tolkas lokalt för varje instrument. Visa exempelvis **3 of 4 notes** om en rad inte är spelbar. Om önskat intervall 10–16 möter ett instrument med åtta chops, hoppa över den raden. Om bara en del finns, begränsa till snittet och visa det. Undvik att välja en helt annan chop genom modulo.
- **Återställning.** Bypass och Cancel följer befintlig Evolve. Apply sparar ett utkast som ett ångersteg. **Reset start** på en kopierad not återställer dess ursprungliga region. En separat appflik, pads och nya permanenta knappar behövs inte. Webbsidans val av fil, provindelning och manuella tidsreglage är provverktyg.

## Provad beräkning

[region.h](../tools/ambr_chop_study/region.h) väljer ett index eller ett intervall i källans ljudramar. Bara ljud inom **[första ram, slutram)** får läsas. Slutramen ingår aldrig. Källans samplingsfrekvens gäller även vid uppspelning i en annan mixfrekvens. All Chops använder lika stora sannolikhetsintervall per chop, oavsett längd. Whole Sample använder lika stora intervall per möjlig startposition. En lång del av inspelningen får därmed större chans i Whole Sample. Det finns inget löfte om att undvika tystnad.

### 1. Bestäm tillåtet område

- **Chop Selection** tar den upplösta originalchoppen som utgångspunkt och väljer ett helt index mellan tillåtna gränser. Hämta sedan båda ramarna från [samplePlaybackWindow](../chipnomad_lib/synth/sample_voice.cpp#L355). Manuellt flyttade och andra sparade gränser har företräde. För äldre jämn indelning beräknas fönstret ur trim. En trasig eller tom gräns ska ge utebliven variation och en varning.
- **Free Chop** utgår från [giltig trim](../chipnomad_lib/project_instruments.h#L536) och valt delområde. Ursprunglig start är början av den upplösta choppen för ett choppat instrument, annars trimstart. Begränsa längden före valet. Sista möjliga start är områdets slut minus den faktiska längden. Ett kort område spelas helt. Det får aldrig fyllas ut med ramar utanför gränsen.
- Förslag till musikalisk längd är 1/960 slag internt, med enkla bråk i appen. Beräkna `round(källfrekvens × 60 × slag / BPM)`. Använd bekräftat projekttempo vid anslaget, även vid decimaltempo. 0,5 slag vid 80 BPM blir 375 ms eller 18 000 ramar vid 48 kHz. Vid ogiltigt tempo ska Beats inte gissas. Provets minsta önskade längd är 5 ms eller hela området om det är kortare.
- **Length är källmaterialets längd.** Vid +12 halvtoner tar samma utsnitt ungefär halva tiden att spela. Ett nytt anslag på samma monofona spår kan avbryta tidigare ljud. Visningen bör säga **Source length** när hastigheten ändras. Ingen extra tidssträckning i denna version.

### 2. Bestäm hur långt starten kan flyttas

Låt `lo` och `hi` vara lägsta och högsta tillåtna index eller startposition, `a` ursprunget begränsat till detta område och `p` Evolves framsteg 0–1. Den provade radien är `round((hi−lo) × Amount/100 × p)`. Begränsa båda sidor om a till området innan valet görs. Vid 100 % och toppen av förloppet är alla positioner möjliga, även när ursprunget ligger vid kanten. Exempelvis kan en rad med chop 4 i ett område 1–8 vid 25 % nå 2–6 vid toppen.

**Amount 0** ska gå direkt till originalet och lämna även längden orörd. När funktionen är aktiv och Recovery når noll återgår starten till det tillåtna ursprunget. Valt område och Free Chop-längd gäller fortfarande. En rad som ursprungligen låg utanför området når närmaste tillåtna läge. Musiker som vill återfå hela ljudet använder Bypass eller stänger av parametern. Detta är ett förslag att lyssningsprova.

| Rörelse | Tolkning inom det område som för tillfället går att nå |
| --- | --- |
| Rotate | Fördela lägena från första till sista. Flytta rang ett steg per helt varv. En ensam rad får fyra möjliga lägen i provet. |
| Random | Välj mellan lika sannolika möjliga index eller ramar. Each hit ändrar slumptalet per nominellt anslag. Each cycle ändrar det per helt varv. |
| Wander | Använd befintlig mjuk [wanderDepth](../chipnomad_lib/phrase_evolve.h#L135). Olika källrader får olika mål. Valet blir stegvis mellan hela chops. En klingande röst söker aldrig runt. |
| Wave | Låt en mjuk våg passera genom raderna i urvalets ordning. |
| Together | Alla går samtidigt mot sista tillåtna start. En rad som redan börjar sist kan stå kvar. |

**Each cycle** håller ett relativt slumpmål. När radien växer eller krymper kan den hörda choppen ändå ändras. **Each hit** fortsätter dra nya värden när Recovery är av och Amount nått sin nivå. Övriga lägen håller då målet enligt [Evolves tid](../chipnomad_lib/phrase_evolve.h#L109). Detta är ett avsiktligt förslag för just de två nya områdena. Current Chop behåller tidigare princip för Random.

### 3. Gör ett enda val och återanvänd det

Modellen återanvänder Evolves frö, källrad och varv. Each hit lägger till den nominella positionen [liveGrid](../chipnomad_lib/playback.h#L129), som [fastställs i sequencern](../chipnomad_lib/playback.cpp#L1085). Förskjutning genom Drift, ljudbuffertens storlek och omritning ska inte bestämma slumpen. Med samma frö och samma nominella position ska man få samma val från samma uppspelningsstart. Om man startar mitt i en låt kan räknaren ha ett annat ursprung. Ett sparat resultat måste därför innehålla själva valet.

Den provade nyckeln har ingen extra spårfaktor. Identiska, synkroniserade fraser kan följa varandra. Mät om användare föredrar oberoende utfall mellan spår innan något ytterligare reglage införs. Vanlig slump tillåter två lika val i följd.

**Varför lika breda intervall?** Vid avrundning av en kontinuerlig position får yttersta alternativen bara en halv intervallbredd. I 65 536 prov med samma nycklar blev utfallet följande.

| Metod | Chop 1 | Chop 2 | Chop 3 | Chop 4 |
| --- | ---: | ---: | ---: | ---: |
| Avrunda mellan fyra positioner | 11 072 | 21 842 | 21 744 | 10 878 |
| Lika breda intervall | 16 627 | 16 287 | 16 287 | 16 335 |

Med 128 alternativ fick alla träffar, mellan 464 och 573 gånger, med 497 direkta upprepningar. Provet jämför två kandidater för Evolve. Det visar ingen konstaterad bugg i befintliga RNS.

## Anslaget i ljudmotorn

1. **Behåll kontrollerna av vilka noter som kan påverkas.** [Evolve Start](../chipnomad_lib/phrase_evolve.h#L41) accepterar explicit spelbara, framåtriktade engångsljud med 100 % Speed, inklusive giltig SLI. Behåll undantag för bland annat tabeller, reverse, loop, stretch, aktivt SPT, andra styrande FX och flera röster. Behåll Pitch Evolve. Den valda regionen ska vara bestämd före tonhöjdsförändringen. Ett choppat instrument får inte börja tolka chopnummer som kromatisk tonhöjd när man väljer Whole Sample.
2. **Lös originalet först.** [sampleRegion](../chipnomad_lib/chipnomad_lib.cpp#L4344) tar hänsyn till RNS, SLI och slutlig ton efter transponering. Behåll den vägen för alla befintliga noter. För godkända rader använder Evolve det upplösta originalet som ankare. Skydda SLI 0 och höga nummer 109–128. [writeChop](../tracker/src/touch_note.h#L65) visar varför rånoten inte räcker.
3. **Väntande och klingande ljud måste hållas isär.** Ta fram en liten oföränderlig post med anslagsnummer, versionsnummer för källan, spår, fras, rad, instrument, chop och båda ramgränserna vid [förberedelsen](../chipnomad_lib/chipnomad_lib.cpp#L4419). Låt föregående ljud behålla sin post under Drift. Bind den nya först när [rösten startas](../chipnomad_lib/chipnomad_lib.cpp#L306). Avbrutet anslag, Activity-vila eller återkallad ljudkälla får inte skriva över det hörda valet. Ingen väntan, filåtkomst eller allokering på ljudtråden.
4. **Behåll båda gränserna.** [configure](../chipnomad_lib/chipnomad_lib.cpp#L4591) räknar om regionen även under en klingande ton. Enbart en ny start i [noteOn](../chipnomad_lib/synth/sample_voice.cpp#L673) räcker inte. I ett kontrollprov läckte en impuls en ram efter slutet igenom när ursprungligt fönster återställdes efter 64 ramar. Med både start och slut kvar för hela tonen förblev utgången tyst. Provet använde en privat instrumentbeskrivning som delade PCM-data. I appen bör rösten få det explicita fönstret, med ursprunglig instrumentidentitet. Behåll befintlig interpolationsgräns och avklingning.
5. **Age måste se samma val.** [Age](../chipnomad_lib/chipnomad_lib.cpp#L4449) och rösten behöver läsa samma beslut. För All Chops rekommenderas minnet för den faktiskt valda choppen. För Whole Sample på odelat ljud används instrumentets vanliga minne per spår. På delat ljud föreslås minnet för den chop där utsnittet börjar, även när det går över en inre gräns. Undvik att skapa ett växande minne för varje möjlig ljudram. Verifiera särskilt uppskjutna och avbrutna anslag med Age, Memory och Interaction.
6. **Markör och lyssning.** Skicka den verkliga, startade posten till vyn med befintlig statusöverföring. Inga ljudpekare på visningssidan. Markera det faktiskt använda bandet. Rensa inaktuella prognoser vid byte av källa, trim, uppdelning eller projekt. Förhandslyssning får inte förbruka nästa slumpval eller förändra minnet för ett spelande spår.

## Freeze och Save as Phrase

**Viktig skillnad mot första studien.** Förut kunde man räkna fram alla raders positioner från en gemensam fryst tid. Med Each hit kan en enda rad ha valt flera olika utsnitt under samma varv. Rekommendationen för de två nya områdena är **senaste faktiskt startade utsnitt per källrad** på spåret där du trycker Freeze. Övriga parametrar i Evolve behåller fryst tid enligt dagens beteende.

- Visa vilka rader som verkligen hörts, exempelvis **Heard 3 of 4**. En rad som ännu inte spelats får inget påhittat senast hört val. Föreslå att den behåller sitt original tills Freeze släpps. Om en källrad återkommer genom Cycle sparas senaste förekomsten för den raden. Den frysta frasen återskapar då ett val per rad. En hel inspelning av allt som hänt kräver resampling.
- **Freeze → Apply** sparar inställningar och hållna val med frasen. Om samma fras används flera gånger delar de frysta materialet. **Save as Phrase** ska följa [befintligt flöde](../tracker/src/touch_evolve_save.h), där den aktuella förekomsten får en separat kopia med fasta värden. Behåll originalnot, instrument och FX. Visa verkligt chopnummer eller tid på kopierade rader. Direkt redigering av chop eller byte av instrument måste uttryckligen hantera en fast tilldelning så den inte ligger kvar och döljer notens nya val.
- Spara verkliga källramar för start och exklusivt slut, eventuell chopidentitet samt beständig identitet för det använda ljudet och dess version. Kontrollera identiteten även efter återöppning. Ett minnesadressvärde är inte en beständig identitet. När trim eller indelning ändras behövs en tydlig regel för inaktuella träffar. Föreslaget säkert beteende är att behålla datan, markera berörda rader och erbjuda **Reset start**. Undvik att spela en annan region som om den var sparad. Undo ska återställa både källa och träffar.
- Vid öppning av en fast kopia ska nya slumpvärden, dagens BPM och en andra Chain-transponering aldrig välja om regionen. Tonhöjd och spelad längd kan fortfarande påverkas av andra inställningar. Exakt samma val av ramar garanterar inte identiskt slutljud med förändrad Age, effekter, tonhöjd eller volym.
- Det finns ännu inget nytt CCT-format. Om båda studierna införs tillsammans, reservera nya fält i samma föreslagna version **35**. Behåll äldre läsning och lägsta nödvändiga version för filer utan nya data. Kontrollera [formatvalet](../chipnomad_lib/project_io.cpp#L2515) och testa oberoende av ordningen mellan gamla och nya fraser. Avvisa skadade uppgifter utan att skriva över originalprojektet.

### Minneskostnad

[Storleksprovet](../tools/ambr_chop_study/layout.cpp) gav samma resultat på Linux och vid korskompilering till Android ARM64, API 26. Det är storlekar för kandidater. Inga telefonmätningar.

| Val | Beräknad kostnad |
| --- | ---: |
| 16 byte för alla 128 rader i alla 1 024 fraser | 2 MiB per projektkopia |
| Ett extra 32-bitars slutvärde i varje rad ovanpå föregående kompakta förslag | 512 KiB per projektkopia |
| Senaste anslaget för 128 rader på vart och ett av 8 aktiva spår | 16 KiB före index och synkronisering |
| Enbart lagrade träffar, 20 byte per post i provet | 2,5 KiB för 128 poster före index |
| Föreslagna inställningar om 16 byte per fras | 16 KiB per projektkopia |

**Förslag.** Förbered ett fast arbetsminne för det pågående urvalet. Vid frasbyte måste en post ha rätt identitet eller ogiltigförklaras. Lagra permanenta poster enbart där det behövs, sammanhållna per fras. Den glesa modellen kan bli dyrare vid ett helt fyllt projekt. Jämför därför en hel grupp lagrade träffar med glesa poster innan beslut. [Historiken](../tracker/src/edit_history.cpp#L355) fångar råa byte från frasen. En separat lagring behöver egen kopia, ångra/återställ och livstid för ljudtrådens ögonblicksbild. Lägg inte ägande pekare i råkopierade strukturer. Planera exakt maxkostnad för projekt, ljudkopia och historik innan integration.

## Testgräns och prioritering

- **Verifierat i referensversionen.** 236 valda testfall med 566 234 kontroller godkända. Där ingår tio med RNS i namnet.
- **Isolerat C++-prov.** 245 520 val bland jämna och ojämna gränser, 68 040 kontroller av fria utsnitt, 288 längdfall i Beats. 1 536 radposter sparades och lästes tillbaka i ett provformat. En simulerad kö omfattade 200 vilor och 97 avbrutna anslag. 90 kombinationer med mono, stereo och tre tonhöjder gav identisk utgång med samma inställningar efter återläsning. Två syntetiska pulser utanför regionen fick inte höras.
- **Webbmodell.** 15 360 jämförelser av startberäkning mot C++. Samma chop i samtliga fall. I två fall skilde den fria starten en ljudram genom avrundning. Använd en gemensam beräkning i appen. Chromium provades med syntetiska gester, nätverket avstängt och tysta WAV-filer. Ingen bedömning av ljudkvaliteten på en telefon.
- **Ej verifierat.** Appens verkliga schemaläggning med båda lägena, projektformat, helkedjan med Age, liveutkast, blandade instrument, ändrad trim efter kopiering, Androids filhanterare, CPU, minne och hörbarhet under normal användning.

### Rekommendation efter godkännande

1. **Börja med gemensamt anslagsbeslut och Free Chop.** Det ger störst nytta för musikern som börjar med en hel inspelning. Prioritera Random, avgränsning, Length, återuppspelning och korrekt slut även vid ny konfigurering. Inför ingen separat release som kan spara ofullständiga projekt.
2. **Koppla in Chop Selection** med riktiga gränser och de fem rörelserna. Testa också SLI 128, urval, Recovery, Freeze och sparad kopia i båda lägena. Låt det enkla RNS-flödet vara kvar.
3. **Samlad lyssningsversion på Android** efter automatiska kompatibilitetsprov. [Förslag på acceptansprov](../TESTING.md#preview-31-chop). Nivå Extra High rekommenderas eftersom samma ändring berör uppspelning, redigering, historik och lagring. Start kräver ett nytt klartecken.
