# Välj vilka slag som får röra sig

**AMBR Pocket Tracker · Förstudie inför Preview 48 · High**

> Behåll pulsen tillsammans med kicken. Låt de svagare hi-hatslagen komma aningen senare eller tidigare. Det är den första förändringen jag skulle ge användaren möjlighet att höra direkt i Pattern.

## Ett konkret exempel vid 80 BPM

T1 spelar en kick på varje fjärdedel. På T2 föreslår Autofill åtta jämna hi-hatslag på en takt med 16 steg. **Accent → Beat** med Amount 50 % ger starka slag på pulsen och svaga mellan dem. Lägg nu till **Groove → Laid Back → Soft only** med 50 %.

| Steg | 01 | 03 | 05 | 07 | 09 | 11 | 13 | 15 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| T1 · Kick | × | | × | | × | | × | |
| T2 · Nivå | 100 | 50 | 100 | 50 | 100 | 50 | 100 | 50 |
| Senare, ms | 0 | **10** | 0 | **10** | 0 | **10** | 0 | **10** |

Slag 03 ligger nu 385 ms efter 01 och 365 ms före 05. Kicken och de starka hi-hatslagen möts fortfarande. **All new** flyttar i stället hela det nya hi-hatmönstret 10 ms efter kicken. Avstånden inom mönstret blir då 375 ms igen.

Det är två olika musikaliska val. Soft only ändrar hur slagen rör sig **mellan** pulsslagen. All new ändrar hur en ny stämma sitter **mot** ett annat spår. Att flytta alla slag lika mycket kan vara svårt att höra med bara ett spår.

## Prova med dina ljud

Öppna [AMBR-Grooveprov-48.html](../tools/ambr_groove/timing/try.html) i en webbläsare. Välj korta ljud under **T2 · Hi-hat** och **T1 · Kick**. Tryck på Spela. Växla mellan Soft only och All new. **Jämför rakt** behåller betoningen. Titta på markören om du saknar ljud.

Det här är ett fristående lyssningsprov med webbläsarens ljudmotor. Inga ljud lämnar enheten. Appen ligger kvar på Preview 47. Provet startar med en hörbar jämförelse. I appen föreslår jag att Groove börjar i **Straight**.

# Sex sätt att placera ett slag

**Pattern väljer steg. Accent bestämmer styrka. Groove ändrar när ett nytt slag hörs på sitt steg.** Att vrida figuren med Shift ska även fortsättningsvis flytta hela steg. Groove ska lämna stegens nummer i fred.

| Val i provet | Vad som händer vid 50 % | Musikaliskt användningsfall |
| --- | --- | --- |
| Straight | Inget tillägg. Låt befintlig timing gälla. | Behåll ett stramt komp eller låt spårets swing styra. |
| Laid Back | Valda nya slag kommer 10 ms senare. | Låt svaga hi-hatslag släpa lite bakom pulsen. |
| Ahead | Valda nya slag kommer 10 ms tidigare. | Låt en shaker dra in mot nästa kick. |
| Swing | Vid 80 BPM ger 1/8 upp till 62,5 ms i exemplet. 1/16 träffar andra steg. | Skapa växelvis längre och kortare mellanrum. |
| Human | Varje nytt slag får en egen fast förskjutning inom ±6 ms. | Bryt likformighet. Shuffle ger en ny fördelning. |
| Follow | Hälften av ett annat spårs skrivna förskjutning på samma steg. | Låt hi-haten följa en del av kickens förskjutning. |

## Hur mycket är lagom?

Provet använder **0–20 ms** för Laid Back och Ahead. Human använder **0–12 ms** åt varje håll. Samma startvärde och steg ger samma slumpvärde varje varv. Att lägga ett X på en rad ska lämna övriga värden i fred. Gränserna är förslag som behöver lyssningstestas med flera ljud.

**Ahead** motsvarar förslaget Push. Push finns redan i Autofill och placerar slag på hela steg före pulsen. Ahead följer ordvalet i Drift.

## En viktig gräns

När användaren trycker Apply blir resultatet vanliga skrivna värden. De kan redigeras vidare. **Humanize** kan redan variera befintliga noter. **Drift** och **Evolve** kan fortsätta ändra uppspelningen mellan varv. Här ska varje varv upprepas likadant om resten av projektet är oförändrat.

# Vad hörs faktiskt i AMBR?

Jag lät Preview 47:s ljudmotor spela korta testimpulser och mätte när de började. Förslagen skrevs i en arbetskopia av frasen. Ljudmotorn och Androidappen är oförändrade.

## Swing behöver träffa rätt steg

Med åtta jämna slag finns inga noter på 02, 04, 06 och så vidare i exemplet. Swing 1/16 försenar just dessa steg. **Ingen av de åtta tonerna flyttar sig.** Med 1/8 försenas i stället grupper som 03–04 och 07–08. Då flyttas fyra slag.

| På steg 03 | 80 BPM | 160 BPM |
| --- | --- | --- |
| Straight | 0 ms | 0 ms |
| Laid Back 50 % | +10 ms | +10 ms |
| Ahead 50 % | −10 ms | −10 ms |
| Swing 1/8, 50 % | +62,5 ms | +31,25 ms |
| Swing 1/16, 50 % | 0 ms | 0 ms |

Avrundade skillnader mot Straight på andra varvet. Ett separat prov skapade inställningen vid 80 BPM och spelade den vid 160. Swing följde tempot. Laid Back behöll sina millisekunder.

## Hur ofta kan något flyttas?

| Utgångsläge | Nya slag | 1/8 | 1/16 | Minst en delning | Beat + Soft only |
| --- | --- | --- | --- | --- | --- |
| Tom fras | 528 | 432 | 368 | 480 | 260 |
| Eget slag 01 | 525 | 432 | 368 | 480 | 249 |
| Eget 01, X på 07 | 522 | 426 | 368 | 475 | 247 |

Varje rad omfattar 528 inställningar av figur, Grid, Hits och Shift. Flera ger samma mönster. Vi räknar inställningar där minst ett nytt slag kan flyttas. **112** fall i en tom fras får effekt av 1/8 trots att 1/16 missar. I 48 fall missar båda. Då ska appen förklara varför.

## Mätgräns

42 kombinationer av läge, tempo och samplingsfrekvens gav samma anslagspositioner med två olika buffertstorlekar. Största avvikelsen från beräknad tid på andra varvet var tre ljudramar, under 0,07 ms. Det säger inget om telefonens totala fördröjning eller vilket groove som känns bäst.

# Ett tryck från Pattern

**Förslag till appen.** När en figur är vald visar statusraden i Pattern och Euclidean antalet träffar till vänster. Accent och Groove delar resten av raden. Vid trångt utrymme kan hela räknaren stå kvar och Groove dela rad med Shift. Välj placering först efter prov på en smal skärm.

```text
8 of 8      Accent *    Groove >
```

Groove ersätter tillfälligt figurvalen. De 16 stegen, ljudvalet och transporten ligger kvar. Börja med tre val. Visa styrkan när användaren valt en rörelse. Skissen gäller en befintlig fras. På en ny Chain-plats skapas frasen först vid Apply. Visa samma begränsning som i Preview 47.

```text
< Pattern           Groove
T2  Ph20
I02  Hi-hat        Vol 100
4 of 8 late         +10 ms
Straight   Laid Back  Ahead
Amount               50 %
All new          Soft only
Original      Straight A/B
+ New    * Yours    X Rest
+01  0     02    +03 +10    04
+05  0     06    +07 +10    08
+09  0     10    +11 +10    12
+13  0     14    +15 +10    16
          Apply +8
Play       Stop      Cancel
```

- **Tryck eller dra** på Amount. Lämna avstånd till skärmkanterna. Visa riktning, antal och faktisk förskjutning i ms. Behåll stor tryckyta per steg och skriv värden med tecken.
- **Soft only** visas när Accent verkligen sänker några av de nya slagen. Om de försvinner efter en ändring ska ingen annan grupp flyttas automatiskt. Visa *No soft hits* och låt användaren välja All new.
- **Straight A/B** provar samma förslag utan ny timing. **Original** spelar frasen före redigering. Flat A/B ska behålla urvalet för timing även när betoningen tillfälligt tystas. Jämförelserna ska vara ömsesidigt uteslutande.
- **Apply** sparar allt i ett ångrasteg. Dölj Apply under jämförelse. Cancel förkastar förslaget. Tillbaka går till figurvalet utan att förlora inställningarna.

# Där uppspelningen kan överraska

## Ett långt ljud kan kapas

På ett spår med en röst kan nästa anslag avbryta ett chop. Ett ljud på 350 ms ryms normalt mellan åttondelar vid 80 BPM. Vid Swing 1/8 i provet uppmättes **312,46 ms** mellan 03 och 05 samt 15 och nästa 01. Ungefär 38 ms av ljudets slut kan försvinna.

Preview 47:s kontroll av ljudlängd gav ingen varning för det raka mönstret. I nästa version behöver den väga in skillnaden mellan förskjutningarna på **båda** slagen. Ta med befintliga noter och övergången till nästa fras eller varv. Ljudlängden är en uppskattning. En kort utklingning kan göra att inget märkbart hörs.

## Swing kan räknas två gånger

Vid 80 BPM gav projektets ärvda swing redan +62,5 ms på steg 03. Ett avsiktligt felprov skrev samma fördröjning igen som två ticks. Resultatet blev **+125 ms**. Ett avsiktligt tillägg på 10 ms gav däremot +72,5 ms.

> Respektera projektets och spårets befintliga swing. Visa *Track swing* när en ytterligare swing skulle krocka. Visa tydligt om ett millisekundvärde är ett tillägg. Låt Straight ta bort endast det tillägget.

## Ett reglage ska göra vad det visar

Vid sex ticks per steg gav 101 val av Amount bara **tre** lägen för 1/16 och **fem** för 1/8 i det prövade intervallet. Visa de faktiska lägena och deras ms-värden. Föreslå 1/8 för jämna åttondelar. Byt aldrig en redan vald delning i smyg. Om inget kan flyttas, visa *No steps move* och en användbar delning om det finns en.

## Första ljudet vid Play

Med Ahead 10 ms på 01 kom första anslaget precis vid start. I nästa varv kom det 9,98 ms tidigt. Det går inte att spela före Play. Lyssna alltid genom minst en hel övergång.

# Så kan AMBR använda befintlig kod

**Tekniskt förslag baserat på Preview 47, d87773f7.** Kodprovet ligger helt utanför appen. Det undersöker Pattern med 16 steg och utan förkortad Cycle. Övriga Autofill-lägen behåller sitt beteende.

## En arbetskopia för både lyssning och Apply

1. Beräkna figuren i `touch_suggest.h`. Utgå från originalet varje gång. Begränsa timing till `added()` efter markering, egna noter, X och skydd. För Soft only används den faktiska gruppen `levels().soft` i `touch_pattern_accent.h`, efter skydd för ärvda nivåer.
2. Skriv förslaget på en kopia. Använd samma tidsfält som `touch_step_editor.h`. För millisekunder används `dynamics.micros` och `wideTiming`. För rytmisk swing används `row.swing`. Kontrollera tidsordning, överlapp och delade fraser.
3. Skicka kopian via `chipnomadQueueRhythmPreview`. Återanvänd samma beräkning när `screen_phrase.cpp` sparar genom `writeBatch`. Kontrollera att underlaget fortfarande gäller. Ingen ny slump eller beräkning av mönster i ljudtråden.

## När kan vi lova fin timing?

Börja med vanliga engångssamplingar och giltiga chops med en enkel Slice-effekt. Kontrollera sex ticks per steg, normal hastighet och aktiv uppspelningsstatus. Loop, Stretch, Tables, andra radeffekter, köade byten och Drift kan begränsa precisionen. Följ kontrollerna i `phrase_timing.inc` och `phrase_timing_dispatch.inc`. Visa anledningen vid hinder. Avrunda aldrig tyst till hela ticks.

## Redigera, spara och öppna igen

Ett prov sparade och läste Chop 128, nivå 50 och −10 ms genom `project_io.cpp`. Befintligt format 33 kan väljas när fin timing sparas. Äldre appversioners läsbarhet behöver kontrolleras. Testa också manuell redigering i ticks efteråt. En delad fras kan hamna på flera spår med olika swing. Behåll varningen *Shared*.

# Från lyssningsprov till beslut

## Vad vi kan lära av andra

- [Torso T‑1 · Timing & Delay](https://docs.torsoelectronics.com/t1/parameter-reference/groove/timing-delay/) skiljer rörelsen på vartannat steg från förskjutningen av ett helt spår. [Accent & Groove](https://docs.torsoelectronics.com/t1/parameter-reference/groove/accent-groove/) beskriver mönster för anslagsstyrka. AMBR kan låta de faktiskt sänkta slagen styra vilka nya noter som flyttas.
- [Ableton Live 12 · Using Grooves, avsnitt 15](https://www.ableton.com/en/live-manual/12/using-grooves/) skiljer delning, timing, slump och styrka åt. Commit kan skriva resultatet till klippet. I AMBR passar samma arbetsidé med förhandslyssning och Apply.
- [Senn med flera, 2016](https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2016.01487/full) fann i två musikexempel att både kvantiserade och ursprungliga framföranden kunde få höga omdömen. Överdriven tidsvariation fick lägre omdömen. Det finns inget stöd där för ett universellt optimalt antal millisekunder.

## Vad skulle jag bygga först?

1. **Preview 48** med Straight, Laid Back, Ahead och valet All new eller Soft only. Prova först med en kort hi-hat och en kick. Välj sedan ett längre chop och lyssna på slutet när varvet börjar om. Håll Accent konstant. Prova Undo och Redo. Spara, öppna igen och kontrollera egna noter.
2. **Swing** med synlig delning, verkliga tidslägen och skydd mot dubblering. Testa åtta och sexton slag. Lägg till **Human** om en fast slumpfördelning direkt i förslaget sparar tid jämfört med Humanize.
3. **Follow** behöver ett eget test av referensspår. I provet väljer du Follow och trycker på T1 · Rak. T1 får 0, +16, −12 och +8 ms på pulsen. Vid 50 % får T2 då 0, +8, −6 och +4 ms på motsvarande steg. Övriga slag ligger kvar.

Follow kopierar skrivna tider en gång. Det kräver en tydlig källa och gemensam fas. *With* väljer redan samma steg. Drift Link följer rörelse under spelning. Prova delade fraser, skilda längder och ändrad källa innan Follow införs.

[Mätprotokoll](../TESTING.md#timing-48)
