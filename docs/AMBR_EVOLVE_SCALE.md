# Förstudie inför Preview 36 · Scale i Fill

> Förstudien skrevs före implementationen. [Öppna guiden för Preview 36](AMBR_EVOLVE.md#scale-36).

[PDF och mobilmodell](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview36-study-zip/AMBR-Preview-36-Forstudie.zip) · [Testprotokoll](../TESTING.md#preview-36-study) · [Mätvärden](../tools/ambr_scale_study/results.txt)

**Rekommendation på High.** Låt Scale sätta toner på extraslagen i Fill. Behåll de skrivna slagen. Låt det fungera från en enda användbar samplad ton. Prova först med en bas eller en kort pianoton. Grövre rytmiska samplingar passar ofta bättre för Existing. Utgångspunkten är [Preview 35](https://github.com/svensalih/Choochoo-Touch/tree/a63884bd91224375a6d03c2f088d06ac1ce87cee). Studien ändrar varken Androidappen, ljudmotorn eller projektformatet.

## Hur det skulle kännas att bygga en låt

T1 spelar trummorna. På T2 finns en kort bas med grundton A2. Du triggar den i originalhastighet med C4 på 01, 05, 09 och 13. Tonarten är A-moll. Du vill få lite rörelse mellan slagen utan att programmera om basgången.

1. Öppna **Phrase → Menu → Evolve → Activity → Fill**. Behåll Repeat som förval. Välj **Scale** bredvid Repeat och Existing. Låt **+4 hits**, **Duration 4 Bars**, **Recovery Off** fylla steg 03, 07, 11 och 15.
2. Börja med **Project · A minor**, **Range ±5 st** och **Near**. Tänk på ±5 som högst fem halvtoner från föregående skrivna anslag. **Wide** tar större språng inom samma gräns. Prova även **Ghost Notes** om basen tar för stor plats.
3. När tonerna passar, behåll dem eller slå på **Mutation**. Prova **Amount 1**, **Every 2 Bars**, **Return 50 %**. Första bytet kommer i takt 7. Vid 80 BPM i 4/4 med 16 steg och normal hastighet är det efter 18 sekunder. Markeringen i tabellen visar bytet jämfört med föregående visat val.

| Variant | 03 | 07 | 11 | 15 |
|---|---|---|---|---|
| Repeat | A2 | A2 | A2 | A2 |
| Scale · Near, takt 5 | B2 | G2 | B2 | G2 |
| Scale · Wide, takt 5 | D3 | E2 | D3 | E2 |
| Near med Mutation, takt 7 | **G2** | G2 | B2 | G2 |
| Near med Mutation, takt 9 | G2 | **B2** | B2 | G2 |

Det är tonerna som väntas klinga utifrån en korrekt märkt sampling. Tabellen jämför bara extraslagen. På 01, 05, 09 och 13 spelar grundslagen fortfarande A2. Andra val kan ge andra följder. Scale följer en skala, vilket inte garanterar att varje ton passar varje ackord. Ett ackord i en sampling flyttas som helhet. Långa ljud kan avbrytas av nästa slag på samma spår.

**När variationen sitter.** Målet är att Freeze ska hålla aktuell variation och att Save as Phrase ska ge en redigerbar kopia. Ett längre förlopp fångas med resampling. Evolve Pitch kan samtidigt röra skrivna slag. I första försöket utgår Scale från den skrivna källan så att rörlig Pitch inte får extraslagen att byta ton igen. Memory och tillfälliga variationer i anslagsstyrka ska inte bakas in i tonvalet.

## Prova jämförelsen nu

Packa upp ZIP-filen och öppna **AMBR-Preview-36-Scale.html** i webbläsaren. Den fungerar offline och börjar tyst. Fyllda rutor visar dina slag och streckade visar extraslagen. Jämför Repeat, Scale och + Mutation. Tryck Nästa för att hoppa två takter, tryck på en ruta för intervallet och jämför Near med Wide. Takt 5 är första takten med alla fyra extraslagen. Bakåt och Nästa gäller bara Mutation.

Välj gärna en egen kort WAV-fil på högst 2 MB. Ange själv ljudets ton och välj tonart. Ingen fil skickas iväg. Lyssna spelar två varv av den valda takten. Du väljer nästa takt manuellt. Webbläsaren spelar ljudet med ändrad uppspelningshastighet. Modellen har fyra lika grundslag, fast rytm, fem skalor och ett fast frö. Den visar varken appens riktiga sampler, chops, automatiska analyser, Freeze eller projektsparande.

## Så lite gränssnitt som möjligt

| I Fill | Förslag |
|---|---|
| Källa | **Repeat · Existing · Scale**. Mutation är ett tillägg för Existing och Scale. |
| Tonart | Tryck på **Project · A minor** för att öppna den befintliga tonartsväljaren. Låt Phrase ha ett eget undantag. Återställ till Inherit med ett tryck. |
| Omfång | **±2 · ±5 · ±7 · ±12** halvtoner från varje källa, förval ±5. |
| Rörelse | **Near · Wide**. Ingen extra slumpknapp. Vid enbart ett möjligt val döljs Mutation för det valet. |
| Problem | **Choose key**, **Set Root Note** eller **No new note · widen range**. Tryck på texten för att rätta det som saknas. Undvik att skapa vanliga upprepningar i hemlighet. |
| Förhandslyssning | Visa exempelvis **03 · A2 → B2** i befintlig statusrad. Visa antal spelbara extraslag när delar av urvalet saknar mål. Applicera, avbryt och jämför med befintliga Apply, Cancel och Bypass. |

Håll detaljerna i Fill. Visning av Root Note, skala och intervall behövs bara när Scale har valts. Stäng aldrig av ett tidigare valt läge dolt vid byte av källa. Ett utkast ska kunna återgå till Repeat och Existing. Att öppna eller avbryta utkastet får inte ställa om tonarten för låtens andra fraser.

### Samplingen avgör vad som går att lova

- **Ren ton med Root Note.** Beräkna klingande ton från instrumentets naturliga ton, Pitch, Fine Tune, nottabell, tillämplig Chain-transponering och aktiv spårkvantisering. Först därefter väljs en ton ur rätt skala. C4 är normalt oförändrad uppspelningshastighet. Root Note beskriver ljudet vid filens hastighet.
- **Okänd ton.** Erbjud befintlig Auto Detect eller manuell inställning med direkt återgång till utkastet. Tonartsanalysen av ett musikstycke ger inte automatiskt en grundton för varje ljud. För Free behövs ett aktivt val av skala. Chromatic tillåter samtliga halvtoner.
- **Chops, trummor och okända ljud.** Föreslå ett uttryckligt **Relative** för intervall. Behåll not, eventuellt SLI och den upplösta regionen. Flytta tonhöjden efter valet av region. Ett intervall räknas från varje ljud som egen utgångston. Visa t.ex. **Chop 12 · +3 st**. Garantera ingen absolut tonart. En gemensam Root Note för hela filen säger för lite om enskilda chops. I blandade markeringar ska kända toner kunna fungera utan att resten byter läge automatiskt.
- **Inget giltigt alternativ.** Låt luckan vila och förklara orsaken. I C Custom med enbart C och ±5 kan en redan stämd C-ton bara upprepa sig. ±12 ger två nya oktavlägen. Ett trångt omfång kan ge samma resultat i Near och Wide.

## Tekniska fynd och förslag

1. **Rytm först.** [Plan::prepare och resolve](../chipnomad_lib/phrase_fill.inc) hittar luckor och hämtar not, instrument, volym och eventuell SLI. Existing och dess Mutation väljer bland källrader. Scale behöver ett eget tonval för varje lucka utan krav på två olika källor. Använd samma spärrar för Cycle, markering, saknat instrument, ärvd volym, FX, Tables och befintlig steginformation. I [modellen](../tools/ambr_scale_study/model.h) undantas ogiltiga källor innan luckorna rangordnas. Vid ändring av tonart kan rangordningen därmed ändras. Visa detta i förhandslyssningen.
2. **Tonart utan krav på Pitch.** [EvolveSettings::key](../chipnomad_lib/project.h) ger Free när pitchMode är noll. [TouchBatch](../tracker/src/touch_batch.h) kopplar också lokalt val till aktiv Pitch. Dela en tonartsväljare men ge Fill en egen väg att läsa den effektiva tonarten. Behåll äldre Pitch-lägen oförändrade. Försöket använder en kopia av inställningarna till [PitchPlan](../chipnomad_lib/phrase_pitch.h) utan att aktivera Pitch i projektet.
3. **Tonval.** Rangordna intervall på var sida om källan i cent. Hoppa över samma halvton och enbart stämningskorrigering. Near behåller de två närmaste på varje sida. Wide börjar längst ut. Varva sidorna, högst fyra alternativ per lucka. Förstahandsriktningen följer frö och luckans ordningsnummer. Denna regel kan låta mekanisk. Jämför senare med rörelse mot nästa skrivna ton. Slump ska i så fall fortfarande gå att upprepa.
4. **Tiden.** Studien använder Preview 35:s faktiska sourceAt med små alternativnummer i en separat tabell. Speltid, Freeze, Every och Return räknas från samma klocka. Återgång gäller första Scale-tonen i respektive lucka. Återanvänd samma regel i appen utan två fullständiga planer. Förbered endast aktiva fraser, håll alternativ i begränsad lagring och undvik allokering på ljudtråden. En och samma fras kan få olika intervall på olika spår eller Chain-rader. En plan per fras är då otillräcklig. Välj aktuell kontext även vid tidiga uppslag, export och Save as Phrase.
5. **Kritisk skillnad mellan live och sparat.** I [EvolveMemory::attack](../chipnomad_lib/chipnomad_lib.cpp) returnerar liveFill direkt efter volymberäkningen. Att bara lägga pitchCents i en ny rad skulle kunna ge rätt ton i kopian men fel under uppspelning. För över ett explicit, förberäknat tonintervall vid anslaget efter regionval, utan att applicera Pitch två gånger. [SampleVoice::noteOn](../chipnomad_lib/synth/sample_voice.cpp) stöder detta för normala one-shots. Verifiera aktiva ärvda FX, finjustering, gränsnoter och transponering innan en ton utlovas. Låt [renderFrozenPhrase](../chipnomad_lib/phrase_evolve.h) använda samma resultat. Där exakt samma ljud kan återskapas med en vanlig redigerbar not är det önskvärt. Annars behövs synligt intervall på den sparade raden. Ett sparat intervall i fel transponeringskontext kan låta annorlunda.
6. **Kompatibilitet.** [Projektläsaren](../chipnomad_lib/project_io.cpp) tillåter bara 0/1 i existing och kräver aktivt pitchMode för ownKey. Skrivaren nollställer lokalt val utan aktiv Pitch. Föreslå CCT 42 bara för aktiv Scale med tydligt källval, omfång, rörelse, eventuellt Relative och validerad gemensam tonart per fras. Granska också Mutation utanför Existing, blandade fraser, återgång till 39–41, Undo, Save As, okända fält och avbruten laddning. Inget format har ändrats i studien.

## Beslut inför implementation

**Gå vidare i två kontrollerade steg efter nytt klartecken.** Börja med en säker grundton och kontrollera att live, fryst kopia och WAV verkligen stämmer för samma fras i olika kontexter. Koppla sedan på Mutation och det uttryckliga relativa läget för chops. Kräv prov med både naturliga toner och svårtolkade samplingar innan ett förval ändras. Ordinarie Fill ska fortsätta starta i Repeat. Bedöm också om skillnaden mellan Near och Wide motiverar ett eget val. [Testprotokollet](../TESTING.md#preview-36-study) skiljer mätningar från återstående lyssnings- och telefonprov.
