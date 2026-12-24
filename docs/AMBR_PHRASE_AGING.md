# Phrase Aging i AMBR

**Förstudie på High · Underlag från 0.3.0 Preview 11 · Beslutsförslag**

## 01 · Låt vissa anslag förändras

**Börja med styrka i en markerad del av en Phrase.** Behåll de viktiga slagen precis som de är. Låt några andra slag bli svagare och några starkare över flera varv. Låt sedan alla hitta tillbaka. Då kan samma korta fras bära ett längre förlopp utan att du behöver programmera kopior.

### Så skulle du använda det

1. Öppna din befintliga Phrase. Markera de noter du vill förändra. Lämna de slag som håller ihop rytmen utanför markeringen.
2. Välj **Evolve** i markeringens meny. För hela frasen föreslår jag **Phrase → Menu → Evolve**. Använd samma panel i båda fallen.
3. Prova **Velocity ±20 %**, **Duration 16 Bars** och **Recovery 16 Bars**. Lyssna medan du drar. **Bypass** låter dig jämföra. **Apply** behåller inställningen. **Cancel** tar tillbaka det du hade när du öppnade panelen.

På en fyrataktersloop tar förändringen fyra varv och återgången ytterligare fyra. Vid 80 BPM blir det 48 sekunder åt varje håll. En återkommande not närmar sig sitt eget mål. En annan kan röra sig åt motsatt håll. Efter återgången börjar samma förlopp om. **Recovery Off** håller kvar slutläget.

### När är funktionen värd att använda?

| Om du vill … | Välj |
|---|---|
| hitta en variation som är likadan varje varv | Humanize |
| upprepa de första stegen i en annan längd | Cycle |
| förskjuta spårets puls mot ett annat spår | Drift |
| förändra själva klangen i ett sample | Age i Instr |
| låta enskilda anslag förändras och återkomma | Evolve i Phrase, föreslaget |

**Avgörande lyssningsfråga.** Vill du behålla själva vägen mellan två varianter? Om du bara gillar resultatet i slutet är Humanize redan en snabbare väg. Om du vill höra något nytt varje varv behöver vi senare prova en mer föränderlig modell.

## 02 · Vad minns en återanvänd Phrase?

**Förslag.** En inställning följer frasnumret. Varje spår håller sin egen tid för den frasen. Använd samma Phrase så många gånger du vill i en Chain. En annan fras pausar förloppet. När den första kommer tillbaka fortsätter den från sin tidigare nivå. Sångrad och Chain-nummer påverkar inte minnet.

### Exempel med fyra lika långa fraser på T2

Varje rad i exemplet varar en takt. Båda fraserna har Duration 4 Bars. Procenttalen anger hur långt förändringen har kommit.

| Efter en takt med | Phrase 20 | Phrase 21 |
|---|---|---|
| 20 | 25 % | väntar |
| 20 igen | 50 % | väntar |
| 21 | 50 % · paus | 25 % |
| 20 igen | 75 % | 25 % · paus |

Om T3 har spelat Phrase 20 i en takt står T3 på 25 %. Vill du ha olika **inställningar** på T2 och T3 använder du **Make unique**. Visa att en Phrase är delad i själva redigeringspanelen innan Apply. En kopia med eget nummer får samma inställningar och startar med tomt minne.

### Varför välja aktiv tid?

- En räknare per anslag skulle ändra en tät fras snabbare än en gles. En räknare per varv skulle ge olika fart för 5 respektive 64 steg. En gemensam låtklocka skulle låta ett oanvänt parti åldras innan det hörts.
- Räkna tid medan frasen är aktiv, även över tomma rader och vid Mute. Pausa vid frasbyte. Det skiljer sig från instrumentets **Age → Time**, som fortsätter efter första anslaget även när andra fraser spelas.
- **Cycle** återanvänder källraden. Om rad 1 är skyddad är alla dess upprepningar skyddade. Vid Cycle 5 över 16 steg med Continue börjar nästa varv på källrad 2. Ingen extra åldring ska ske för att Cycle läser samma rad flera gånger.
- **Stop → Play** börjar från noll. **Bypass** låter tiden gå. Fristående provlyssning ska lämna förloppet orört. Återstart mitt i låten gäller från vald startpunkt. Att rekonstruera all tidigare historia vid ett hopp är en separat fråga.

## 03 · Vad koden tillåter och vad som kan gå fel

### Styrka först

AMBR sparar nivå 0–127. En tom volymcell kan ärva tidigare nivå. I motorn kan ändrad volym ligga kvar till nästa rad. Att skriva variationen direkt i cellen eller spårets volym riskerar därför att även påverka nästa skyddade not.

Beräkna i stället ett tillfälligt värde per anslag från dess ursprungliga nivå. Behåll det på rösten tills nästa anslag. Låt nivå 0 förbli tyst. Begränsa övriga nivåer till 1–127. Med 100 och ±30 % blir yttergränserna 70 och 127. En not på 127 kan alltså bara förändras nedåt. Bevara den lagrade nivån, accentflaggan, Table och övriga volymkällor.

**Klang och styrka ska kunna testas var för sig.** Age i Hits läser notens nivå när det beräknar slitage. Låt i första försöket Hits använda grundnivån. Prova först enkla one-shots och chops med angivet instrument och nivå. Lämna rader med ärvda värden, FX, aktiva Tables, lager, stretch eller specialvillkor opåverkade tills respektive kombination är testad. Visa hur många valda anslag som kan påverkas.

### Timing behöver en egen säkerhetskontroll

Med sex tick per steg kan en not ligga tre tick sent och nästa två tick tidigt. Då återstår ett enda tick mellan dem. Läggs ytterligare ett tick på den första sammanfaller anslagen. Vid 80 BPM är en tick ungefär 31 ms.

I det fristående provet gav **21 av 954** kombinationer sammanfallande eller omkastade tider. Det gäller en uttömmande beräkning med två från början ordnade steg, befintliga avvikelser −5 till +5 och ytterligare −1, 0 eller +1 tick per steg. Det är en risk före motorns skydd, ingen uppmätt felfrekvens i appen.

Samma beslut måste användas vid förläsning, fördröjning och uppspelning. Begränsa den nya rörelsen först och behåll befintlig timing om plats saknas. Prova sedan finare förskjutning i ljudramar tillsammans med Swing och Drift. Drift Link ska fortsatt följa spårets rörelse.

### Activity sist

Prova gradvis uttunning. Låt utvalda svaga anslag vila i stabil ordning och komma tillbaka i omvänd ordning. Skydda sista spelbara anslaget. Hoppa aldrig över Note Off, hopp, tempo eller styrkommandon. Prova hur en föregående samplings svans låter när nästa anslag uteblir. Ett slumpbeslut per varv skulle överlappa befintlig Probability.

## 04 · Tekniskt beslut och provresultat

### Modell för ett första försök

- **Original.** Behåll noterna och alla Phrase-värden. Spara senare en valfri inställning per fras med markering, styrka, tid, återgång och reproducerbart startvärde. Saknad inställning betyder avstängd. Använd projektformatets versionskontroller innan något sparas.
- **Minne.** En aktiv klocka per spår och fras. Välj ett stabilt mål per källrad från frasens startvärde, rad och parameter. Samma inställning ger samma riktning på olika spår. Endast klockan är separat. Ändringar av ett reglage ska behålla de andra målen. Rör aldrig sequencerns slumptillstånd.
- **Uppspelning.** Formen är linjär. Avvikelsen är målet gånger förloppets andel. Beräkna alltid från grundvärdet. Räkna 96 transporttick per fyrslagstakt. Vid bred Drift kan flera källtick inträffa under ett transporttick. Räkna en gång per transporttick utifrån den aktiva frasen vid den ordinarie gränsen. Förläsning ska endast läsa. Verifiera gränser och liveändringar i motorn.

Detta ger minne av **hur länge** en fras har spelats. Tidigare slag påverkar ännu inte riktningen för nästa förändring. Jämför senare med en begränsad slumpvandring som utgår från föregående tillstånd. Den modellen ger mer överraskning men kräver mer historik vid hopp, Freeze och export.

### Verifierat i förstudien

Ett [fristående C++-prov](../tools/ambr_phrase_aging/probe.cpp) använder projektets riktiga Phrase, CyclePhase och StepMask. Kontrollerna godkändes för **2 146 560** källpositioner med längd 1–128, Cycle av eller 1–längd, Continue och tre varv. Modellen klarade 90 kombinationer av uppgång och återhämtning samt exemplet med T2 och T3. Endast styrvärden beräknades. Provet har fasta testmål och använder ingen ljudutgång.

Åtta spår gånger 1 024 fraser med en 32-bitarsräknare kräver 32 KiB. En markering kräver 16 byte per fras. Ett flyttal för varje möjlig rad på varje spår och fras skulle ensamt kräva 4 MiB. Måtten gäller en uppsättning data före övriga inställningar, projektkopior och Undo.

Även **90 befintliga tester** i Preview 11 godkändes lokalt. Dessa kontrollerar bland annat Timing, Drift, Cycle, Age och Humanize. Ingen integrerad Evolve-funktion, Androidprestanda, ljudkvalitet eller export av förändrade fraser har verifierats.

## 05 · Förslag till nästa beslut

### Ett litet försök före integration

1. **Lyssna klart på Preview 11.** Kontrollera Soft, Digital, Unstable, återgång och Freeze med dina egna samplingar. Åtgärda eventuella ljudavbrott först.
2. **Prova Velocity på en kopia i uppspelningen.** Jämför oförändrad fras, ett fast Humanize-förslag och samma mål som nås gradvis. Använd samma sample och samma uppspelningsnivå. Låt en grupp slag vara orörd. Ingen ny permanent knapp eller ändring av projektformatet behövs i försöket.
3. **Godkänn om du hör en användbar utveckling.** De skyddade slagen ska ligga kvar, vägen tillbaka ska vara tydlig och originalet vara exakt återställt. Avbryt om det mest låter som en gemensam volymändring. Prova då andra mål per rad innan fler reglage läggs till.
4. **Pröva därefter Timing och Activity var för sig.** Behåll Sample Start som senare möjlighet. Freeze och Save as Phrase behöver egna prov. En statisk Phrase kan inte lagra olika värden för flera återkomster av samma Cycle-rad. Frys därför först en enda tidpunkt. Utvärdera sparande av hela förlopp separat.

### Krav för en senare appversion

- Kontrollera 0 %, Bypass och Cancel mot omodifierad uppspelning. Säkerställ samma resultat vid samma start, även vid olika ljudbuffertar, låtexport och separata spår.
- Prova delade fraser, Duplicate, Make unique, Undo, kortare längd, redigering under spelning och start mitt i en Chain. Kontrollera steg 16, 17 och 128. En ny not på en tidigare tömd rad ska kräva ett aktivt val för att ingå.
- Prova åtta spår på telefon. Mät ljudavbrott, minne och CPU med kombinationer av Drift, Age och Evolve. Inga nya lås eller minnesallokeringar i ljudtråden.

### Källor och avgränsning

Granskad version [9c2d62eb](https://github.com/svensalih/Choochoo-Touch/tree/9c2d62ebdbe48652abd4791bb58ee79db0f33127). [Fraser och markeringar](../chipnomad_lib/project.h#L428), [volym och gränser](../chipnomad_lib/project_constants.h#L6), [villkor](../chipnomad_lib/playback.cpp#L123), [volymarv](../chipnomad_lib/playback.cpp#L1148), [Timing och Drift](../chipnomad_lib/playback.cpp#L1194), [förläsning](../chipnomad_lib/playback.cpp#L2657), [Drift-klocka](../chipnomad_lib/playback.cpp#L2797), [Age och uppspelning](../chipnomad_lib/chipnomad_lib.cpp#L4147), [Humanize](../tracker/src/touch_batch.h#L125), [Phrase-menyn](../tracker/src/touch_tracker.inc#L252).

[Mutable Instruments Marbles](https://github.com/pichenettes/eurorack/blob/master/marbles/random/random_sequence.h#L108) visar hur en sekvens kan minnas och spela om tidigare värden. [SuperCollider Pbrown](https://github.com/supercollider/supercollider/blob/develop/HelpSource/Classes/Pbrown.schelp) visar en begränsad slumpvandring. Båda är jämförelser. Förslagets värde i AMBR behöver bedömas genom lyssning. Ingen extern kod har införts i appen.
