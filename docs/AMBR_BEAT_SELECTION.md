# Beat Selection i Evolve · Förstudie inför Preview 31b

**Rekommendation.** Gå vidare med Beat som tredje val i Whole Sample. Låt AMBR föreslå tempo och en flyttbar etta på inspelningen. Behåll källans uppspelningshastighet. Vid osäker puls ska musikern kunna ange BPM och peka ut ettan direkt. Håll automatisk tidssträckning och kartor över skiftande tempo utanför första versionen.

[Skiss och svensk guide i ZIP](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31b-study-zip/AMBR-Preview-31b-Beatstudie.zip) · [Provkod](../tools/ambr_beat_study/) · [Mätvärden](../tools/ambr_beat_study/results.txt) · [Testplan](../TESTING.md#beat-study).

Studien utgår från [AMBR 0.3.0 Preview 31a](https://github.com/svensalih/Choochoo-Touch/tree/0326dfe430b7705b3f01c1b765a69f283986c1e0). Androidappen, versionsnumret, ljudmotorn och filformatet är oförändrade. C++-provet analyserar syntetiska testsignaler med befintliga funktioner. Den fristående HTML-skissen använder ditt eget ljud och manuellt tempo. Beskrivningen av den framtida Androidvyn är ett förslag.

## Musikerns första minut

Använd en inspelning med jämn puls. Lägg samma instrument på raderna 01, 05, 09 och 13 i en vanlig 16-stegsfras. Låt första raden vara orörd om du vill känna igen början på varje takt. Markera då bara 05, 09 och 13.

1. Öppna **Phrase → Menu → Evolve → Sample Start → Whole Sample**. Välj **Beat** bredvid Free och Transient. Förvalet är **1 Beat**, **Grid** som längd och tidigare vald rörelse. För en ny inställning föreslås Random och Each hit.
2. Lyssna på det första markerade slaget. Om pulsen är rätt men frasen börjar på fel ställe, dra markören **1** till ettan. Om varje streck stämmer i början men sedan kommer för tidigt eller sent, kontrollera **Source BPM**. Tryck på värdet för att skriva eller välja halvt eller dubbelt tempo.
3. Byt **Grid** under uppspelning. Frasens noter behåller sina tider. Nästa kvalificerade anslag hämtar en bit ur det nya rutnätet. Vänta ett varv efter ändringar. Välj **Freeze → Apply** för att behålla det du hör eller **Save as Phrase** för en fast kopia.

| Önskat resultat | Välj | Vad som händer |
| --- | --- | --- |
| Bryt upp en klang fritt | Free | Starten kan hamna var som helst i sökområdet. |
| Få med anslagen i ojämnt spelade trummor | Transient och Natural | Start och slut följer godkända anslag. |
| Bygg om en loop med jämn puls | Beat och Grid | Urvalet följer källans puls. En paus på ett slag kan också väljas. |
| Bevara samspelet i en längre bit | Beat och 1 Bar | En hel källtakt följer med. Lämna utrymme för den i Phrase. |

**Ett konkret prov.** Ta en åttatakters loop i 4/4 utan upptakt eller eftersvans. Samma material ger 128, 64, 32, 16, 8 eller 4 hela utsnitt vid **¼ Beat, ½ Beat, 1 Beat, 2 Beats, 1 Bar, 2 Bars**. Med 1 Bar och en not på 01 per takt kan taktordningen förändras utan att de enskilda slagen inuti en vald takt flyttas. Med en not på varje fjärdedel avbryts däremot en längre bit av nästa not på samma spår. Att välja 2 Bars gör inte frasen längre.

## Två oberoende tempon

**Source BPM** räknar positioner i inspelningen. **Projektets BPM** styr när raderna triggas. Grid som längd använder intervallet till nästa källgräns. Befintliga fasta längder **ms** och **Beats** behåller sina enheter. Beats är projektslag. Skriv ut **Song beats** i längdvalet om båda måtten syns. Natural behåller sin betydelse under Transient.

| Källa och rutnät | Projekt | Tid till nästa fjärdedel | Hört vid normal tonhöjd, utan effektsvans |
| --- | --- | ---: | --- |
| 120 BPM, 1 Beat | 80 BPM | 750 ms | 500 ms ljud och 250 ms lucka |
| 120 BPM, 1 Beat | 120 BPM | 500 ms | Ett helt källslag ryms |
| 120 BPM, 1 Beat | 160 BPM | 375 ms | Nästa anslag kan bryta de sista 125 ms |
| 120 BPM, ½ Beat | 120 BPM | 500 ms | 250 ms ljud och 250 ms lucka |

Utgå från hastighet 100 %, framåt, normal tonhöjd, utan Loop, Stretch, Tables eller rad-FX. Behåll dagens undantag för giltig Slice. Evolve Pitch kan ändra hur fort biten läses. Drift och Timing kan ändra avståndet mellan faktiska anslag. Att skriva ett annat källtempo ändrar därför **vilka delar** av ljudet som kan väljas. Det ändrar varken projektklockan eller tonhöjden. Om ljudet måste följa ett annat tempo kontinuerligt behövs en separat utvärdering av tidssträckning.

## Hur lite behöver synas?

- Återanvänd [detaljvyn](../tracker/src/touch_cut.inc) och [radindelningen](../tracker/src/touch_panel.h). På befintlig typ-rad ryms **Free · Transient · Beat**. Ersätt Sensitivity i Beat med **Source 120 BPM · Grid 1 Beat**. Tryck Grid för sex alternativ i två tillfälliga rader. Behåll vågform, From, To, rörelser och transport. Inga nya permanenta knappar i Phrase.
- Sätt ettan med ett finger på en märkt flik överst i vågformen. Lås dragets funktion vid start. Behåll From och To i sina nuvarande grepp, nyp för zoom. När markörerna ligger på varandra, använd **Beat 1** i tempoeditor för exakt tid och förhandslyssning. Kräv inga flergester för normal inmatning. En numerisk väg behövs även för zoomat läge.
- Visa **Check beat 1** vid automatisk uppskattning. Vid för kort ljud, ojämnt tempo eller oklar puls erbjud **Set source BPM** och manuell etta. Gör **Transient** till ett synligt alternativ. Vid tomt urval visa **No full beat · shorten grid**. Behåll föregående godkända uppspelning tills det finns ett giltigt val. Gör aldrig ett dolt byte till ett fritt slumpställe i Beat.
- Vid ett enda möjligt utsnitt visa **1 choice**. Visa antal och vilken bit som senast spelades på vald rad. Utan upplåst källa ska Freeze och Apply vänta. Cancel återställer hela utkastet inklusive de ändrade källvärdena.

## Det som redan fungerar i Preview 31a

[Tempoanalysen](../tracker/src/touch_tempo_detect.h) undersöker trimmat ljud från 1,5 s, mono eller stereo, 8–192 kHz. Den använder högst 24 s eller 2 304 000 ramar, delade på tre utdrag för längre material. Energi i tre band ger toppar var femte millisekund. Tidsavstånden uppskattar en period, i praktiken ungefär 40–220 BPM. Resultatet innehåller status och ett flyttal. Det säger inget om taktens etta eller taktart. [Editor](../tracker/src/touch_root.h) och [tempoverktyg](../tracker/src/touch_tempo.h) kan omtolka och tillämpa förslaget på projektet. Källtempo sparas ännu inte som del av instrumentet.

[Urvalet](../chipnomad_lib/evolve_cut.h) kan redan välja positioner med Rotate, Random, Wander, Wave och Together. Använd samma frö, rad, nominella gridposition, Amount, Duration och Recovery. För Random → Each hit används samma regel som i Transient för att undvika direkt upprepning när minst två val är nåbara. Each cycle ska förbli stabilt inom samma förlopp. Behåll uppdelningen mellan musiktid och faktisk förskjutning i [spelaren](../chipnomad_lib/chipnomad_lib.cpp).

[SampleVoice](../chipnomad_lib/synth/sample_voice.cpp) kan redan spela ett avgränsat fönster i originalets upplösning. [SampleCut](../chipnomad_lib/sample_cut.h) innehåller första ram, exklusiv slutram och identitet. [Batch](../tracker/src/touch_batch.h) håller senaste faktiskt spelade utsnitt per rad. Varken PCM-kopior per not eller nya instrument behövs för Beat. Den befintliga [projektkoden](../chipnomad_lib/project_io.cpp) känner till CCT 36 för Transient och CCT 35 för fasta utsnitt.

## Vad försöket visar

Kör [provet](../tools/ambr_beat_study/probe.cpp) enligt [testprotokollet](../TESTING.md#beat-study). Mätvärdena kommer från testpulser, tysta buffertar och enstaka impulser. De är inte ett mått på träffsäkerhet i riktiga låtar.

| Prov | Utfall | Beslut som föreslås |
| --- | --- | --- |
| 108 jämna signaler, 6 frekvenser, 6 tempon, 3 starttider | Största fel 0,028 BPM och 2,23 ms till första puls, avrundat uppåt | Föreslå tempo och en flyttbar etta |
| 80 BPM med lika starka mellanslag | 160 BPM | Visa halvt och dubbelt vid tryck på tempo |
| Upptakt vid 137 ms, avsedd etta vid 637 ms | 135,58 ms trots fullt stöd för pulsen | Låt musikern ange rätt etta även vid hög säkerhet |
| 120 följt av 90 BPM, tystnad och för kort ljud | Tre skilda tillstånd utan tempoförslag | Låt användaren ange tempo eller välja Transient |
| 43 s och tre analysutdrag | Första puls 138,77 ms och 36,85 ms efter 100 ms trim | Använd absoluta lägen och kontrollera trim |
| Fyra hela takter, 60 försök | 52 med strikt slut, 60 vid 5 ms tolerans | Låt sista biten bli upp till 5 ms kortare vid filslut |
| 127,35 BPM avrundat till 127,4 | 94,67 ms fel efter 512 slag | Spara minst tusendels BPM och räkna från ettan |
| 1 440 gränsfall och 69 120 rörelseval | Inga fel i provade positioner eller intervall | Beräkna index vid anslag |
| 500 ms på 48 kHz, oförändrad röst | 24 000 ramar, 12 000 vid +12 halvtoner och 48 000 vid −12 före avslutning | Behåll Pitch och originalhastighet |

### Föreslagen beräkning

[Prototypen](../tools/ambr_beat_study/grid.h) återanvänder toppar från tempodetektorn. Lägg tillbaka varje utdrags absoluta start relativt trim. Beräkna avståndet från varje topp till den närmaste pulsen för varje tänkbar fas. Välj fasen med störst sammanlagd vikt inom det minsta av 25 ms och 12 % av ett slag. Kräv minst fyra toppar och 60 % av vikten. Visa första matchande attacken i första utdraget som flyttbart förslag. Dessa två trösklar är experimentella. En svag upptakt på samma puls kan aldrig säkert uteslutas med denna metod. Den kan också avstå från att föreslå fas i en tät mix.

Förslaget räknar om topparna i ett separat prov. Återanvänd dem i samma bakgrundsjobb vid integration. Den parvisa jämförelsen är kvadratisk i antalet toppar och ska kunna avbrytas. Mät tidsåtgång på telefon innan integration. Undvik att skapa parallella analyskopior för många instrument. Vid användning av redan analyserat ljud, kontrollera källa och trim innan ett resultat används. Använd aldrig en gammal puls från ett ersatt ljud.

Med `u` lika med 1, 2, 4, 8, 16 eller 32 fjärdedelar av ett slag, `m` som tusendels BPM och `R` som källans samplingsfrekvens gäller

```
ram(i) = etta + round(i × R × 15000 × u / m)
utsnitt(i) = [ram(i), ram(i+1))
```

Håll beräkningen i 64 bitar med validerade värden och genomförbar indexgräns. Välj från och med ettan. En upptakt före ettan förblir tillgänglig i de två andra lägena. **From/To** begränsar vilka hela intervall som ryms. Att flytta From ska därför behålla alla övriga positioner. För manuella gränser gäller strikt slut. Vid den naturliga filgränsen kan sista intervallet göras högst 5 ms kortare. Lägg aldrig till ljud utanför filen. Fasta längder kräver att hela biten ryms. Testet av tolerans är separat från grundberäkningen.

Ett intervall kan räknas fram i konstant tid utan ett fält för varje tänkbart slag. Tre minuter vid 120 BPM innehåller exempelvis 360 fjärdedelar. [Vågformen](../tracker/src/touch_panel.h) har plats för 128 gränser. Skicka bara de synliga och gallra täta linjer vid utzoomning. Markera vald rad och ettan separat. Gallring får aldrig utesluta positioner i ljudmotorn.

### Lagring, återställning och flera instrument

- **Förslag.** Spara källtempo och etta per fras och instrument. Återanvänd analysen som ett förslag där samma ljud förekommer. Då kan musikern flytta ettan i en fras utan att påverka andra fraser. Byt källans inställningar via befintligt Row. Visa om en annan vald källa ännu saknar tempo.
- Låt rutnätets storlek, rörelse och längd vara gemensamma för markeringen. För en rad med egen chop ska rörelsen utgå från närmaste tillåtna rutnätsstart till den ursprungliga regionen. Provet testar odelade ljud från första tillåtna läge. Chopankare, flera instrument, reglering av fasta längder och byte av projekt under analys återstår.
- Använd små, räknade poster per aktiv fras och instrument med giltig källidentitet, BPM och absolut etta. Undvik stora fält på varje rad. Nästa lediga filformat är för närvarande CCT 37. Skriv det bara om Beat behöver det. Kontrollera id, gränser, dubbletter och värden innan projektbyte. Befintliga filer och frysta utsnitt ska fungera som tidigare. Ändringar av ljud, trim eller chops måste valideras. Återanvänd inte bekräftade värden utan kontroll.
- **Freeze** behöver ramar som faktiskt har startat. Ogiltigförklara gamla avläsningar vid ny etta, BPM eller Grid även när övriga parametrar är oförändrade. **Save as Phrase** skriver fasta utsnitt. En sådan kopia ska klara ändrad projektpuls utan att välja om dem. Pröva Copy, Duplicate, Undo, Apply och Cancel med delade fraser.

## Nästa beslut

Föreslagen första etapp på **Extra High** är ett manuellt rutnät med Source BPM, Beat 1, Grid och alla fem rörelser. Kontrollera först att källa, fras, ljud och visning är överens och att äldre projekt går att öppna. Lägg därefter till det avbrytbara tempoförslaget och testa med ojämnt spel, upptakt och stereo. Avsluta med telefonprov av vana handgrepp, hörbarhet och prestanda. Invänta separat klartecken före ändringar i appen.
