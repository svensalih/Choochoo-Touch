# AMBR · Stabilitet i Preview 19

> **Uppföljning i [Preview 19a](../TESTING.md).** Drift vid chopbyte och återkommande slitage efter lång vila är åtgärdade. Enstaka långa beräkningar kvarstår. Rapporten nedan beskriver den tidigare versionen.

**Rekommendation. Åtgärda Drift vid byte av chop före nästa utbyggnad av Evolve.** Ett tidigare val av chop 128 kan lämna kvar en effekt som gör att en hel fras och ett länkat spår slutar driva. Användaren kan möta exakt samma notnummer på skärmen och ändå få olika rytm.

Granskningen gäller AMBR 0.3.0 Preview 19, [motorkod f7f100d0](https://github.com/svensalih/Choochoo-Touch/tree/f7f100d0). Inga ändringar i ljudmotor, app, inställningar eller projektformat. Lyssning och belastningsmätning på Android återstår.

## 1. När Drift försvinner

I provet styr T2 ett annat spår med Follow 100 %. T2 har 128 chops, Behind 17 ms, Bounce och Cycle 7. Ett värde i första cellen ändras. Varje fall startar från samma transportläge och körs genom motorn i fyra sekunder vid 120 BPM. Tabellen visar största förskjutning i respektive spårs Drift-klocka.

| Val i Phrase | FX i cellen | T2 | Följare |
|---|---|---:|---:|
| Välj chop 108 direkt | Tom | 17 ms | 17 ms |
| Välj chop 128 | SLI 128 | 0 ms | 0 ms |
| Byt från 128 tillbaka till 108 | SLI 0 | 0 ms | 0 ms |
| Töm den kvarvarande FX-cellen efter bytet | Tom | 17 ms | 17 ms |
| Lägg i stället 128 på steg 8, utanför Cycle 7 | SLI 128 | 17 ms | 17 ms |

**Tillfälligt råd för Preview 19.** Om du har gått tillbaka till ett lågt chopnummer och Drift försvunnit, öppna **Phrase → FX +**. Leta efter **SLI 0** på raden. I en fras utan tidigare aktiva Slice-kommandon kan du trycka på den cellen och välja **Clear FX**. Prova frasen från början. Låt SLI med positivt värde vara kvar på höga chops. De behöver det för att välja rätt ljud. Ett nollvärde kan också avsiktligt avsluta ett tidigare Slice-val. Kontrollera därför sammanhanget innan du tar bort det. Kontrollen ovan använde den tomma FX-cell som Clear FX skriver. Pekvägen har lästs i källkoden och återstår att prova på telefon.

### Förklaring och avgränsning

- [Chopväljaren](../tracker/src/touch_note.h#L65) tar hjälp av Slice FX (SLI) över nottabellens gräns. I standardtabellen gäller det 109–128. Vid återgång till ett lägre nummer får kommandot värdet noll. [Valet av ljudregion](../chipnomad_lib/chipnomad_lib.cpp#L4258) kan då använda noten igen.
- [Kontrollen av riktad Drift](../chipnomad_lib/playback.cpp#L2762) spärrar en hel fras när någon nåbar rad innehåller FX. Den spärren skyddar bland annat förtida schemaläggning. I detta fall träffar den även det automatiska Slice-valet och kvarvarande SLI 0. Den länkade klockan förlorar sin förskjutning. Vanlig Free med liten förskjutning har en annan kontroll per anslag.
- [Evolve](../chipnomad_lib/phrase_evolve.h#L8) hoppar över den enskilda FX-raden för Velocity, Activity och Timing. Sample Start har ett eget urval och godtar ett giltigt Slice-kommando. Dessa skillnader är avsiktliga i Preview 19. En generell ändring av urvalet kan påverka tidigare sparade variationer.

**Förslag till nästa avgränsade ändring, Extra High.** Skilj automatiskt chopval från övriga effekter. Börja med reproduktionsfallen ovan och kontrollera även när ett tidigare kommando måste nollställas. Kontrollera framförhållning vid Ahead, rätt region vid transponering, Age per chop, länkade spår och export. Bevara äldre projekts uppspelning. Ändra inte ordningen för Evolve utan ett separat beslut.

## 2. Belastning på åtta spår

Provet använder den riktiga [renderingsfunktionen](../chipnomad_lib/chipnomad_lib.cpp#L3717) på Linux med projektets simulerade plattform. Åtta spår har data på varje steg, fyra med engångsljud och fyra med åtta chops. Indata är konstanta tal i minnet. De gör oavsiktlig tystnad och skillnader mellan körningar lätta att upptäcka. Ingen testlåt ingår.

Fraserna har 15–128 steg. Cycle varierar mellan 3 och 17 steg med Continue. Drift omfattar Behind, Ahead, Free, Pendulum, Full Cycle och två länkar med 100 % respektive −50 %. Age använder samtliga fyra klangtyper i Hits och Time. Evolve använder Velocity, Timing och på sex spår även Activity med Follow Velocity. Två spår har Activity av så att de alltid ska ge signal.

### Vad kostar funktionerna var för sig?

Varje rad motsvarar 60 sekunders uppspelning efter fyra sekunders uppvärmning. 48 kHz, 123 BPM, 256 stereoramar. CPU anger rendertrådens processortid som andel av en kärna vid uppspelning i realtid. P99 anger tiden som 99 procent av de hela buffertarna klarade sig inom. Budgeten är 5,33 ms per buffert.

| Aktiverat | CPU | P99 | Över budget i väggtid |
|---|---:|---:|---:|
| Grundlast | 2,52 % | 0,320 ms | 0 av 11 220 |
| Cycle | 2,60 % | 0,367 ms | 4 av 11 220 |
| Drift med länkar | 2,55 % | 0,367 ms | 1 av 11 220 |
| Age | 5,01 % | 0,605 ms | 1 av 11 220 |
| Evolve | 2,57 % | 0,353 ms | 0 av 11 220 |
| Alla fyra | 5,42 % | 0,717 ms | 4 av 11 220 |

Age gav den tydligaste kostnadsökningen i detta prov. Mät de fyra klangtyperna var för sig på ARM64 inför eventuell optimering. Små skillnader mellan enstaka körningar kan bero på mätmiljön.

### När Sample Start justeras under spelning

Samma kombination med ett utkast på T2. En ändring per sekund, var åttonde sekund återställs hela projektbilden. Två minuters mätning per storlek vid 48 kHz och 123 BPM. [Androids standardinställning](../tracker/src/common.cpp#L19) är 48 kHz och 256 ramar. En fysisk enhets faktiska ljudkedja kan skilja sig.

| Ramar | Budget | P99 | Över budget i väggtid |
|---:|---:|---:|---:|
| 128 | 2,67 ms | 0,473 ms | 35 av 45 000 |
| 256 | 5,33 ms | 0,855 ms | 6 av 22 440 |
| 512 | 10,67 ms | 1,626 ms | 0 av 11 160 |
| 1 024 | 21,33 ms | 3,063 ms | 0 av 5 520 |

Vid 44,1 kHz, 80 BPM och 256 ramar överskred 10 av 20 640 anrop budgeten 5,80 ms. P99 var 1,189 ms. Resultaten motiverar mätningar på telefon innan någon standardbuffert ändras. Större buffert kan öka fördröjningen.

### Långkörning och snabb redigering

- **30 minuters beräknad uppspelning** vid 48 kHz, 123 BPM och 256 ramar. 1 575 uppdateringar av utkastet och 225 återställningar efter uppvärmningen. CPU 5,55 %. P99 0,857 ms. Det långsammaste anropet tog 37,30 ms.
- **99 av 336 600** hela anrop tog mer än 5,33 ms i väggtid, cirka 0,029 %. 92 överskred även budgeten i rendertrådens uppmätta CPU-tid. Av dessa var 89 vanliga anrop, 3 tog emot utkast och 0 tog emot en full återställning. Underlaget räcker inte för att förklara topparna. Korta svarstider för flertalet anrop utesluter inte ljudavbrott.
- **Minne.** Processens residenta minne inklusive mätverktyg, motor och testdata gick från 91 748 till 91 708 KiB. Högsta avlästa värde efter uppvärmning var 91 748 KiB. Inga anrop till övervakade allokerings- eller frigöringsfunktioner registrerades i renderingen. Detta utesluter inte läckor i andra kodvägar. En Age-bank för hela motorn upptog 1 581 320 byte.
- **Snabba ändringar.** Åtta fraser med 128 valda steg vardera vid 180 BPM under en minut. 1 874 uppdateringar av Sample Start, cirka 31 per sekund. Två av 11 250 hela anrop överskred CPU-budgeten. Samtliga buffertar fylldes.
- **Kontinuitet.** I halvtimmesprovet förekom varken ofullständiga svar, icke-ändliga värden eller stereoramar med exakt noll i båda kanalerna. Högsta absoluta nivå var 0,124 och största skillnad mellan två efterföljande värden i en kanal var 0,00216 avrundat uppåt. Grundlasten hade samma maximala skillnad. Dessa tal gäller de konstanta testvärdena. Klick, klippning vid högre nivåer och faktiska avbrott måste bedömas med riktiga samplingar och en ljudenhet.

## 3. Timing, upprepning och återhämtning

**Identiska numeriska resultat vid olika buffertindelning.** Sex parvisa jämförelser över 32 sekunder vardera vid 44,1 och 48 kHz jämförde 256 ramar med en växlande följd av 117, 512, 128, 1 024, 65 och 257 ramar. Grundlast, alla fyra funktionerna och kombinationen med redigering ingick. Alla 17 683 200 jämförda kanalvärden var lika. Stickprov varje sekund gav samma transporttick, frassteg, Evolve-tick, Age-slitage och senaste Sample Start.

**Transportklocka.** Efter 30 minuter plus uppvärmning låg nästa beräknade tickgräns 2 stereoramar före en exakt klocka, cirka 0,042 ms. Den avvikelsen gäller den gemensamma transporten. Avsiktliga förskjutningar från Drift och Evolve ingår inte i beräkningen. En separat beräkning med [motorns flyttalsrest](../chipnomad_lib/chipnomad_lib.cpp#L3075) gav samma resultat. Vid simulering av åtta timmar för 80, 120, 123 och 127 BPM vid båda frekvenserna var den största absoluta skillnaden 47 ramar vid 44,1 kHz, cirka 1,07 ms. Ingen åttatimmarskörning med ljud gjordes.

**Age Hits kan återfå gammalt slitage.** Ett isolerat test av [Age-minnet](../chipnomad_lib/synth/sample_age.h#L204) gav ett anslag på nivå 100 med en takts halveringstid. Funktionen som läser föregående slitage gav 0 % efter 16 777 214 tick utan anslag på samma region, men 27,56 % ett tick senare. En takt efter att räknaren gått runt var värdet 13,78 %.

Åtta av tidsstämpelns 32 bitar används för positionen inom ett tick. En kontroll tillåter ett anslag ett tick i förväg. Tillsammans gör det att gammalt slitage kan återkomma strax före 2²⁴ tick. Det motsvarar drygt 97 timmar vid 120 BPM. Det förutsätter fortsatt transport och en region som ligger oanvänd så länge. Prioriteten är låg för vanliga sessioner. Utred bredare tidsstämpel eller säkert åldrande av historiken med bibehållen precision för Drift. Mät minneskostnaden först.

## 4. Projekt och regressioner

- **169 av 169 riktade tester** och **431 100 kontroller** godkända. Urvalet inkluderar CCT 15–25, giltiga och felaktiga fält, äldre format, Age i CNI, Freeze, fraskopior, Undo, länkad Drift och samtliga sju Sample Start-prov. 1 444 andra testfall ingick inte i denna körning.
- I ett separat kombinationsprov sparades projektet före, under och efter ett aktivt utkast. Alla tre CCT-filer var byte för byte identiska, 3 480 823 byte vardera. Vid återöppning kontrollerades bland annat längder, Cycle, Evolve, Age, Full Cycle och länkens −50 %. Tillfälligt Sample Start följde inte med. De numeriska testvärdena fanns i minnet. Inläsning av användarens externa ljudfiler ingick inte i detta prov.
- Tidigare fullständiga resultat för Preview 19 finns i [testprotokollet](../TESTING.md). Denna granskning använder projektets host-tester. Android, emulator, USB, faktisk uppspelningslatens, temperatur, batteri och lyssning är ännu inte verifierade här.

## 5. Uppföljning på telefon när det passar

1. Använd en kopia av ett eget projekt. Välj ett instrument med 128 chops. Låt ett annat spår följa källan med Follow 100 %. Prova 108 → 128 → 108 och kontrollera även **SLI 0** under **FX +**.
2. Jämför samma projekt med Age av och på. Prova att dra i Sample Start på ett spår under uppspelning med åtta spår. Notera var eventuella klick inträffar och om telefonen är varm.
3. Prova att avbryta utkastet, spara och öppna igen. Originalattackerna ska finnas kvar. Spela även en äldre kopia med Freeze och kontrollera att den låter som tidigare.

## 6. Reproduktion och mätgränser

[Verktyg](../tools/ambr_stability/probe.cpp) · [Mätvärden](../tools/ambr_stability/preview19.txt) · [Byggskript](../tools/ambr_stability/run.sh)

Linux x86-64, AMD EPYC 9V74 i delad miljö, CPU-kvot två kärnor. GCC 14.2, C++17, optimering O2 och projektets testplattform. Kör från projektroten med ett skrivbart, körbart temporärt filsystem och förutsättningarna för värdbygget.

```bash
bash tools/ambr_stability/run.sh short
bash tools/ambr_stability/run.sh full
bash tools/ambr_stability/run.sh edges
(cd tracker && ulimit -s 65536 && build/tests/run_tests \
  -tc='Evolve*,*Drift*,*Age *,*Cycle*,*CCT*,*chop*,*Phrase length*')
```

Bygg värdtesterna enligt [TESTING.md](../TESTING.md) inför sista raden. Kortläget gör en snabb mätning, jämför buffertindelningar och provar klockorna. Full körning inkluderar även de långa mätningarna och gränsfallen. Läget edges isolerar chopbyten, snabba redigeringar och projektprovet. Gränsfall som kräver produktbeslut rapporteras som observationer. Skriptets slutstatus ensam säger inget om antalet tidsöverskridanden eller om SLI spärrar Drift.

Mätningen använder CLOCK_MONOTONIC för väggtid och CLOCK_THREAD_CPUTIME_ID för CPU-tid. Arbetet körs utan väntan på en ljudenhet. Varje hel sekund avslutas med en förkortad buffert när det behövs. Dessa buffertar ingår i totalsumman för CPU men utelämnas från tidsfördelningen och antalet överskridanden. Uppdateringen av utkastet skickas utanför tidtagningen. Mottagandet sker på rendertråden. Kostnaden för mätklockorna ingår i CPU-tiden. RSS läses en gång per sekund. Räknarna täcker vanliga new/delete och direktlänkade malloc/calloc/realloc/free på rendertråden. Interna biblioteksanrop och specialallokeringar kan undgå mätningen. Körningarna gjordes utan ljudenhet och utan samtidig pektråd.

I rådata betyder läge 0 grundlast, 1 Cycle, 2 Drift, 4 Age, 8 Evolve, 15 alla fyra och 31 även utkast. Tider anges i mikrosekunder. Första körningen av det täta provet används. Kontrollen med tömd FX-cell tillkom vid upprepning av chopprovet. Miljön påverkar tidsmätningarna.
