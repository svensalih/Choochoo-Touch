# Accent i Evolve

**Förstudie för Preview 41 · High · Utgångspunkt Preview 40**

Jag rekommenderar **Accent som ett val under Velocity**. Börja med Beat, Offbeat och 3+3+2. Använd samma reglage för hur tydlig skillnaden ska vara. Låt Duration bygga upp skillnaden och Recovery ta den tillbaka. Låt alla egna noter, pauser, tonhöjder och chopnummer ligga kvar.

### Hör skillnaden på en hi-hat

Tänk dig åtta jämna slag i en takt med 16 steg. Prova först samma ljud på varje slag. Ett betonat slag behåller sin nivå. De andra spelas svagare. Med samma klang och samma antal slag kan takten då kännas stadig, studsande eller mer uppdelad.

| Val | Steg som får behålla sin nivå | Lyssna efter |
|---|---|---|
| Beat | 01, 05, 09, 13 | Hi-haten följer pulsen. |
| Offbeat | 03, 07, 11, 15 | Hi-haten svarar mellan pulsslagen. |
| 3+3+2 | 01, 07, 13 | Två längre grupper och en kort. |

Det här är tre olika sätt att betona **samma åtta anslag**. I den tidigare skissen fick 3+3+2 och Euclid samma symboler. Det stämmer för tre jämnt spridda pulser på åtta platser med den rotationen. På **16** platser ger Euclid med tre pulser och rotation 0 däremot 01, 07, 12. Gruppindelningen 3+3+2 i åttondelar ger 01, 07, 13. Ett separat fjärde accentval skulle därför behöva förklara vilket rutnät som avses. Jag skulle behålla Euclid i Fill.

<!--LAB-->

### Kortaste vägen i appen, om vi går vidare

Öppna **Phrase → Menu → Evolve → Velocity → Accent**. Välj Beat, Offbeat eller 3+3+2. Dra mängden, lyssna och tryck Apply. Bypass ska tillåta jämförelse. Cancel ska återställa utkastet enligt samma regler som i övriga Evolve.

**Förslaget är fristående.** Appen ligger kvar på Preview 40. I HTML-versionen av studien finns ett interaktivt prov med valfritt eget ljud. Det behövs ingen testlåt.

## 1. Vad får musikern ut av det?

### Börja med egna samplingar

Behåll kicken på sitt eget spår och lägg hi-haten på ett annat. På hi-haten kan du förstärka känslan av en gemensam puls genom att välja Beat. Växla till Offbeat för att ge plats åt kicken. Du slipper lägga om noterna eller flytta dem i tid. Jämför med 3+3+2 under fyra takter medan kicken ligger kvar.

Byt sedan till två egna chops. Om det ena redan är mycket svagare kan en betonad chop fortfarande låta svagare än den andra. Betoning betyder här att AMBR låter anslaget behålla sin egen styrka. Det är ingen automatisk normalisering.

### Fyra verktyg med olika uppgifter

| Verktyg | Vad ändras? | Hur det samspelar |
|---|---|---|
| Humanize | Ett förslag till ändrade värden på skrivna rader. | Accent använder de godkända värdena. Samma förslag ska ligga kvar när Accent ändras. |
| Velocity | Styrkan kan redan variera med Rotate, Wander, Random och Classic. | Accent blir ett alternativ som går att förutsäga från steget. Ett läge åt gången. |
| Fill → Euclid | Placering av tillåtna extraslag. | Accent bedömer var extraslaget hamnar, även när det lånar sitt ljud från en annan rad. |
| Ghost | Extraslag får en egen lägre nivå. | Accent multiplicerar den nivån en gång. Stäng av Ghost för ett tydligt första prov. |

**Exempel från provet.** Humanize med ±20 %, Feel 0 och ett fast slumpfrö gav 110 på 01 och 113 på 03. Vid Beat och 50 % Accent skulle resultatet bli ungefär 110 och 57. En ny beräkning utgår åter från 110 och 113. När Accent går tillbaka till noll återstår hela Humanize-variationens ursprungliga värden.

### Undvik fler menyer

Behåll befintlig lista över parametrar. Lägg Accent i rörelsevalet när Velocity är öppet. Låt de tre mönstren låna raden under valet. Visa en kort förklaring med betonade steg när namnet trycks. I en tät panel får hjälpen låna befintlig informationsyta. Play, Apply och Cancel måste alltid vara nåbara. Behåll Classic även för användare med äldre projekt.

## 2. Hur ska slagen väljas?

### Stegnumret ska styra

Räkna från källfrasens början. Ett urval från 06 ska behålla nästa Beat på 09. Tar du bort 03 ligger nästa betoning kvar på 05. Om vi i stället räknade vartannat kvarvarande ljud skulle alla efterföljande betoningar kunna byta plats när ett slag tas bort eller Fill lägger till ett nytt.

För varje 16 steg används samma mönster. En kort Cycle återanvänder källstegens betoningar. Med Cycle 7 kan en betoning därför vandra mot kicken på ett annat spår. I den första versionen ska den följa samma källa som Steps och Freeze. Global synk samt fri rotation behöver egna beslut. Swing, Timing och Drift flyttar när ett redan valt slag hörs.

### När ett val saknar verkan

Fyra kickar på 01, 05, 09 och 13 träffar alla Beat. Offbeat träffar ingen. Båda valen ska lämna hela nivån i fred. Föreslagen text är **No contrast**. Med 3+3+2 behåller 01 och 13 styrkan. Prova även luckan efter en borttagen hi-hat för att se att betoningen ligger kvar.

| Alla 65 535 icke-tomma urval på 16 steg | Båda sorterna | Bara betonade | Inga betonade |
|---|---:|---:|---:|
| Beat | 61 425 | 15 | 4 095 |
| Offbeat | 61 425 | 15 | 4 095 |
| 3+3+2 | 57 337 | 7 | 8 191 |

Tabellen räknar alla kombinationer av spelbara positioner en gång. Den säger inget om hur ofta en musiker väljer dem. Ett läge utan kontrast bör förklara varför det saknas kontrast och lämna hela spårets volym i fred.

### När det finns Fill

Lägg ett eget slag på 01 och välj Euclid, Auto och +4. Vid full effekt hörs 01, 05, 08, 11 och 14. Beat betonar 01 och 05. Offbeat betonar 11. Det räcker alltså inte att kopiera betoningen från källan 01. Steps ska exempelvis kunna visa **11 · From 01 · Offbeat** och låta dig se både den lånade nivån och hur Accent påverkar den.

## 3. Hur stark ska kontrasten vara?

### Börja utan extra förstärkning

Jag föreslår 0–12 dB dämpning av övriga slag. Vid 50 % behåller de ungefär halva amplituden vid full verkan. Ett betonat slag behåller 100 % av sin ingångsnivå. Detta är ett förslag till lyssningsprov. Halv amplitud innebär inte att ljudet upplevs som hälften så starkt.

| Mängd | Dämpning | Övrigt slag från 100 | Ghost från 40 |
|---|---:|---:|---:|
| 0 % | 0 dB | 100 | 40 |
| 25 % | 3 dB | 71 | 28 |
| 50 % | 6 dB | 50 | 20 |
| 75 % | 9 dB | 35 | 14 |
| 100 % | 12 dB | 25 | 10 |

Nuvarande Rotate kan vid 50 % nå en faktor på 0,22. Med ett redan svagt Ghost-slag på 40 skulle en sådan ytterlighet motsvara cirka 9. Därför är det värt att jämföra en mildare kurva som ändå ger hörbar kontrast. Inga toppar förstärks av själva faktorn. Den upplevda medelnivån kan sjunka. Kontrollera även att låga slag överlever på en telefonhögtalare.

### När ska dämpningen börja?

Vid uppbyggnad av Fill kan de första betonade slagen komma sent. Börja dämpa när en betonad position är möjlig. Finns en sådan från början följer dämpningen hela förloppet. Om första betoningen är ett extraslag med ordning r bland m öppnar den vid andelen q = (r − 0,5) / m. Utan möjlig betoning förblir faktorn 1. För övriga slag blir effekten proportionell mot återstående del från q till full verkan. Recovery följer samma väg tillbaka.

**Prov med Current och +4.** En takt upp, en tillbaka och 50 % Beat. Om dämpningen väntar på båda sorterna kommer det enda svagare slaget på 03 precis när dämpningen är noll. Ingen anslagsnivå påverkas under de två takterna. Om det räcker att betoningen på 01 är tillgänglig blir 03 i stället 5,25 dB svagare. I Euclid-fallet ändrades tre slag under samma tidsperiod med som mest 3,75 dB. Det här är beräknade anslagsvärden på raka steg.

**Vänta med automatisk flytt.** Ett direkt byte mellan Beat och Offbeat vid full styrka skulle kunna ge ett språng på 6 dB vid 50 %. I alla 81 provade kombinationer med Recovery på möttes kurvorna i stället vid 0 dB när återhämtningen var klar. Det är en bra tidpunkt för ett framtida byte. I de nio fallen med Recovery Off kom ingen ny cykel. Låt först styrkan utvecklas och prova senare om ett flyttande mönster ger tillräckligt mycket utöver Rotate.

## 4. Vad krävs i AMBR?

### Verifierat i Preview 40

- **Humanize** i `touch_batch.h` utgår från radvolymen. Feel gynnar redan steg där index är delbart med fyra. En bekräftad ändring av radnivån rensar tidigare sparad finjustering på den raden. Prova även Humanize efter Print.
- **Velocity** i `phrase_evolve.h` använder valda skrivna rader. Ett giltigt Slice-kommando kan kvalificera ett chop även högt i listan. Dagens vanliga Velocity får faktor 1 vid våra genererade slag. Fill har en egen väg för Ghost i `phrase_fill.inc`.
- **Uppspelning** i `chipnomad_lib.cpp` tar en genväg för Fill utan separat tonhöjd. Även vid Scale utesluts Fill ur det vanliga Velocity-villkoret. Interaction läser källstyrka separat. **Save as Phrase** i `renderFrozenPhrase` fortsätter förbi Velocity när Fill redan har skapat en rad. En ändring endast i dagens Velocity-formel skulle därför missa extraslagen.
- **Formatet** i `project_io.cpp` läser Velocity-lägen till och med Random. I pekgränssnittet förutsätter flera uttryck fyra lägen. CCT 43 innehåller inget fält för Accent.

### Förslag till tekniskt beslut

1. Beräkna masken för valda, spelbara skrivna steg med samma grundvillkor som nyare Velocity-lägen. Använd källsteg i frasen. För extraslag krävs dessutom en nåbar lucka i Fill och eventuell filtrering i Scale. Ta bara med den aktiva cykeln.
2. Beräkna första möjliga betonade rang från den färdiga planen. Spara per sammanhang när transponering påverkar Scale. Räkna aldrig om Euclids placering för Accent. Engångsarbete på producenten och en linjär uppdatering vid ombyggnad av Scale räcker i modellen.
3. Använd en gemensam funktion för huvudslag och extraslag. Tillför faktorn precis en gång efter grundnivå och Ghost. För skrivna slag ersätter den vald Velocity-rörelse. Samma styrka före Memory ska nå Interaction och Print. Ändra aldrig nästa ärvda volym. Låt ordinarie Memory, Healing, Age och skydd för vila behålla sina roller.
4. Kontrollera Follow Velocity mot samma toppnivå före vila. Undvik en cirkel där beslutet att vila förändrar samma rang. Kontrollera Bypass, Freeze, fryst kopia, Print, exporter och Steps mot samma tid och källsteg. Bevara både `input` och `sourceGain` vid lagring.
5. Reservera nya lägesvärden först i ett versionsstyrt format, exempelvis CCT 44 om numret är ledigt. Det ska fortfarande gå att skriva äldre format när Accent inte används. Avvisa ogiltiga värden utan att ersätta det öppna projektet.

## 5. Beslutsunderlag och nästa prov

### Vad som är testat

Det fristående C++-provet utgår från **26aafaec**. Det använder Preview 40:s funktioner för Humanize, Fill, Euclid, Ghost, tidsförlopp, fryst tid och källurval. Själva Accent-formeln tillhör försöket. Det finns ingen ny APK eller ändring av ljudmotorn.

- Åtta fall jämfördes. De omfattar jämna åttondelar, Euclid, Current, Ghost 40 %, Humanize, fyra kickar, borttaget slag och fyra kickar med ett anpassat extraslag.
- 11 805 aktiva stegbedömningar stämde för motsvarande fram- och återgång. Fryst beräkning behöll tiden. Urval, ärvd nivå, rad-FX, Cycle och Slice 128 provades separat. Inga skrivna rader ändrades av Accent-beräkningen.
- 8 256 kombinationer av måltäthet och inträdesrang höll den föreslagna kurvan inom gränserna. 102 616 fall med simulerad lagring av finjusterad styrka hade ett högsta absolut fel under 1/65 535 i linjär faktor. Det är ett räkneprov av befintligt fältformat.
- Diagrammets beräknade nivåer jämförs med C++-värden. Webbläsarens valfria ljud använder ditt eget korta ljud. AMBR:s mixer, tidsschemaläggning och Androidljud ingår inte.

### Testa med egen musik före beslut

1. Välj åtta hi-hats och växla Beat, Offbeat och Bypass. Hör du tydligt vilken del av pulsen som får plats? Prova 25, 50 och 100 %.
2. Välj Humanize och sedan hi-hats utan 03. Kontrollera att slag 05 behåller sin roll och att variationen återkommer efter Bypass.
3. Jämför Euclid med och utan Ghost. Prova automatisk uppbyggnad och återgång. Kan du fortfarande höra vad som händer på 11? Om ett betonat Ghost försvinner i mixen bör vi pröva samspelet innan vi lägger till fler mönster.
4. Prova fyra kickar med Offbeat. Ingen generell volymsänkning ska uppstå. Jämför sedan med 3+3+2.

**Beslutspunkt.** Prioritera enkelhet och tydlig hörbar skillnad med egna ljud. Om resultatet är användbart rekommenderas Extra High för implementationen eftersom samma slag kan nå flera ljud- och sparvägar. Telefonprov av Preview 40 och täta anslag från 38a kvarstår.

### Underlag

[AMBR:s musikförstudie](AMBR_MUSIC_THEORY.md) och [Evolve-design](AMBR_EVOLVE_DESIGN.md). För begrepp finns [Open Music Theory om puls och takt](https://viva.pressbooks.pub/openmusictheory/chapter/simple-meter-and-time-signatures/) och [Toussaint om euklidiska rytmer](https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf). Valet av nivåkurva och inträdesregel är egna förslag för AMBR.
