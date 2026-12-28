# Connect i Evolve

**Förstudie inför Preview 42** · AMBR Pocket Tracker · Utgår från Preview 41

Tänk dig att du har spelat in en ensam baston. Du använder samma ljud för att spela **A2 på steg 01** och **C3 på steg 05** i a-moll. Du ber Fill om ett extraslag på vägen. Vad ska hända på steg 03?

| Tonval | 01 | 03 | 05 |
| --- | --- | --- | --- |
| Dina noter | A2 | – | C3 |
| Near, ett möjligt val | A2 | G2 | C3 |
| Connect | A2 | **B2** | C3 |

**Near** utgår från A2 och kan gå både upp och ned. **Connect** tittar också på vart du är på väg. B2 ligger mitt emellan i skalan. Du hör en stigande rörelse i stället för en sväng nedåt före C3. Ibland väljer Near redan B2. Då hörs ingen skillnad.

**På telefonen** visar Phrase vilken tangent som spelar upp samplingen. Med en sampling av A2, neutral stämning och ingen transponering skriver du **C4** på 01 och **D#4** på 05. Tabellen visar de klingande tonerna. Connect finns ännu bara i förstudien.

<!--LAB-->

### När ger det mest?

- **Bas och enkla melodier.** Skriv de viktiga tonerna själv. Låt Fill lägga till en ton som leder mot nästa. I motsatt riktning, från C3 till A2, blir valet också B2.
- **En ton som återkommer.** Mellan två A2 kan G2 eller B2 ge en liten utflykt och återgång. Near klarar redan detta.
- **Trummor och chops.** Välj hellre Repeat eller Existing. Chop 3 och 4 kan ha helt olika klang och deras nummer berättar inget om tonhöjden.

**Rekommendation.** Prova Connect som ett frivilligt val i den befintliga Scale-vyn. Behåll Near som standard. Ge musiken utrymme för avsiktliga hopp genom att låta användaren välja själv.

## 1. Hur ska Connect välja?

Behåll alla skrivna noter. Fill och Euclid bestämmer **när** extraslaget kommer. Connect får bara påverka **vilken ton** det spelar. Det ändrar varken avståndet mellan slagen eller deras styrka.

### Fyra situationer i a-moll

| Dina toner | Förslag | Förklaring i Steps |
| --- | --- | --- |
| A2 → C3 | B2 fyller det enda skalsteget mellan tonerna. | Pass to C3 |
| A2 → E3 | B2 ger ett första steg mot E3. Hoppet som återstår hörs. | Toward E3 |
| A2 → A2 | Låt Near välja G2 eller B2. | Neighbour |
| A2 → B2 | Det finns ingen skalton emellan. Behåll Near. | Near · Adjacent |

På större avstånd väljer modellen det första tillåtna skalsteget i rätt riktning. En sådan ton är ingen fullständig genomgång. I en glest byggd skala kan även ett enda skalsteg vara ett stort hopp.

### Förslag för telefonen

1. Markera från den första skrivna tonen till och med den andra. Öppna **Phrase → Menu → Evolve → + Parameter → + Activity → Fill → Scale**.
2. Välj **Connect** bredvid Near och Wide. Ett stämt sample behöver rätt **Root Note**. För exemplet används **A Minor**, ett extraslag och ett intervall på ±5 halvtoner.
3. Tryck på förloppsraden för **Steps**. På steg 03 ska det gå att se både källan 01 och målet 05. Exempelvis **B2 · 01 → 05** med förklaringen **Pass to C3**. Behåll accentnivån när Accent används.
4. Jämför med Near under uppspelning. **Cancel** ska lämna originalet orört. **Apply** ska spara valet.

**När målet är oklart** ska Steps ange varför Near används. Exempel är en annan instrumentplats, slutet på en markering eller flera planerade extraslag mellan samma två toner. En tom plats förblir tom om Scale saknar spelbar ton.

## 2. Vad visar provet?

Provet använder Preview 41:s riktiga Fill- och Scale-planer. En fristående funktion ändrar ordningen på redan tillåtna tonval i en kopia. Testet gäller tonval före ljuduppspelning. Ingen appversion eller projektfil har ändrats.

### 128 jämförelser

Åtta toner från A2 till A3 i naturlig a-moll ger 64 ordnade par. Varje par provades med två startvärden för Near. En enda lucka fylldes på steg 03 mellan steg 01 och 05.

| Situation | Prov | Annat tonval |
| --- | --- | --- |
| Samma ton | 16 | 0 |
| Intilliggande skaltoner | 28 | 0 |
| En ton emellan | 24 | 12 |
| Flera toner emellan | 60 | 30 |

I **42 av 128** fall hamnade extratonen närmare den följande skrivna tonen. I övriga 86 blev resultatet detsamma. Den strikta genomgången ensam hade bara ändrat 12 fall. Därför är det värt att även prova riktning vid större hopp. Andelen gäller denna testmatris och säger inget om hur ofta en egen låt blir bättre.

### Kontroller och kvarstående prov

I 576 kombinationer av spår, transponering, finstämning, intervall, rytmval och startvärde ändrades tonvalet i 96. Provet jämförde alla 16 steg vid 193 tidpunkter under uppbyggnad och återgång. Placering, instrument och nivå stämde överens med Near. Även 18 begränsningsfall, rad 128 och Custom provades.

**Kvar att lyssna på.** Prova en kort bas med ett tydligt anslag. Jämför först A2 → C3, sedan A2 → E3. Bedöm om den riktade rörelsen hjälper eller blir för förutsägbar. Kontrollera särskilt om du vill ha fler än en extraton mellan två skrivna toner. Det avgör om tätare melodier bör ingå senare.

**Avgränsning.** Riktig Android-uppspelning, samtidig Pitch och Mutation, täta förlopp, verklig Freeze, Print, sparning och kompatibilitet behöver provas i en framtida appversion. En kort ljudfil i webbdemot spelas med webbläsarens enkla omsampling.

Bakgrund finns i [Open Music Theory om grann- och genomgångstoner](https://viva.pressbooks.pub/openmusictheory/chapter/embellishing-tones/). Valet av första skalsteget vid större hopp är vårt eget förslag för AMBR.
