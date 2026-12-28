# Human i Autofill

**AMBR Pocket Tracker · Förstudie inför Preview 50 · Utgångspunkt Preview 49**

Jag rekommenderar att prova **Human som ett val i Groove**. Det passar bäst när du redan har lagt några viktiga slag för hand och låter Autofill fylla mellanrummen. Du ska kunna lyssna på variationen medan du fortfarande väljer rytm.

> Den största vinsten är att Autofill kommer ihåg vilka slag du själv skrev och vilka svaga slag som just tillkom. I dag behöver du välja ut de svaga slagen igen när du öppnar Humanize.

## Ett exempel med hi-hat

Kicken på T1 håller pulsen vid 80 BPM. På T2 har du själv lagt en hi-hat på steg 01 med nivå 100. Välj åtta jämna slag över 16 steg i Euclidean och sätt Accent till Beat med 50 %. Nu har du sju nya slag, varav fyra är svagare.

Så här blev ett förslag med **Human 50 % · Soft only** i provet. Tiden anger tillägget till den valda rytmen, avrundat till tiondels millisekunder.

| Steg | 01 | 03 | 05 | 07 | 09 | 11 | 13 | 15 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Före | 100 | 50 | 100 | 50 | 100 | 50 | 100 | 50 |
| Nivå | 100 | **48** | 100 | **48** | 100 | **47** | 100 | **49** |
| Tid i ms | 0 | **−1,1** | 0 | **+4,3** | 0 | **−4,3** | 0 | **−1,8** |

Steg 07 kommer lite sent och 11 lite tidigt. Din egen hi-hat och de nya starka slagen ligger kvar tillsammans med kicken. Nästa varv låter likadant. Shuffle ger dig ett annat förslag att jämföra med.

## Tillsammans med Swing

Med Swing 1/8 på 50 % i Preview 49 försenas steg 03 med 62,5 ms vid 80 BPM. Med variationen ovan landar det cirka 61,4 ms efter den raka pulsen. Swing formar rytmen. Human ger enskilda slag små skillnader runt den.

**Det här är ett förslag.** Appen ligger kvar på Preview 49. Du kan prova med egna ljud i [AMBR-Humanprov-50.html](../tools/ambr_groove/human/try.html). Sista sidan ger ett kort lyssningsprov.

# Räcker dagens Humanize?

**För en färdig fras fungerar Humanize bra.** Du kan redan markera exakt 03, 07, 11 och 15. Då lämnas din egen not på 01 i fred även med dagens verktyg. Humanize ger tre förslag, Shuffle och jämförelse med originalet.

Humanize har också separata reglage. Eager påverkar om slag oftare hamnar före eller efter pulsen. Feel håller tillbaka variationen på starka slag, påverkar betoning och ger svagare slag en tendens att komma senare. Length varierar befintliga OFF-kommandon. De möjligheterna bör finnas kvar.

## Två skillnader spelar roll

1. **Urvalet.** I dag bekräftar du först rytmen, markerar rätt rader, öppnar Humanize och bekräftar igen. Väljer du hela frasen kan din egen not ändras. Det hände i 3 998 av 4 096 försök. Med rätt fyra rader markerade ändrades den aldrig.
2. **Tidsstegen.** Humanize varierar tiden i hela ticks. Ett tick är 31,25 ms vid 80 BPM, 20,83 ms vid 120 och 15,63 ms vid 160. Med ±1 tick vid 80 BPM kan ett rakt slag flytta sig 31,25 ms åt något håll eller ligga kvar. Förslaget Human kan flytta det exempelvis 2 ms.

## Samma fyra slag i tre jämförelser

Vid 80 BPM provades 4 096 förslag per metod, totalt 16 384 svaga slag per metod. Alla fick variera nivån med upp till 8 % av 50. Humanize hade ±1 tick och övriga reglage på noll. Båda Human-varianterna hade ±6 ms.

| Metod | Tid, RMS | Nivå, RMS | Mer än 4,5 ms |
|---|---:|---:|---:|
| Humanize med rätt urval | 25,64 ms | 2,57 | 11 027 slag |
| Human med jämn fördelning | 3,47 ms | 2,34 | 4 109 slag |
| Human med fler små avvikelser | 2,46 ms | 1,66 | 1 062 slag |

RMS mäter avvikelsens storlek utan att tidiga och sena slag tar ut varandra. Den sista metoden höll fler slag nära pulsen och är mitt förstaval. Båda Human-metoderna har samma yttergränser. Skillnaden mot Humanize beror också på att tidsskalan är finare.

> Siffrorna visar hur mycket anslagen flyttar sig. Vilken rytm som känns bäst behöver du avgöra med dina egna ljud.

# Ett reglage medan du väljer rytm

**Förslag till arbetsflöde i AMBR.** I Phrase väljer du Autofill, sedan Pattern eller Euclidean och öppnar Groove. Du kan fortsätta som i Preview 49. Human är av tills du själv väljer det.

## När du trycker på Human

1. **Lyssna.** Första trycket provar 50 % i det aktuella förslaget. Finns svaga nya slag väljs Soft only. Annars visas All new. En kort rad visar antal och intervall, exempelvis `4 soft   ±6 ms   ±8%`.
2. **Dra Amount.** Vid 0 % hör du grundrytmen med vald Accent och Swing. Dra upp mot 100 % för tydligare variation. Vid samma inställning får du tillbaka precis samma slag.
3. **Välj en annan variation om du vill.** Shuffle gör ett nytt förslag. Previous tar tillbaka det förra. Human A/B låter dig höra samma rytm med och utan just Human. Original spelar frasen före Autofill.
4. **Tryck Apply en gång.** Alla nya slag, nivåer och tider ska sparas i ett ångersteg. Cancel lämnar frasen orörd. Du kan sedan redigera varje not som vanligt.

## Placering på skärmen

Jag skulle dela jämförelseraden i Groove i tre tryckytor med **Original**, **Groove A/B** och **Human ›**. Groove A/B jämför med rak timing utan Human, med Accent kvar. Inne i Human ersätts de mittersta reglagen tillfälligt. Rutnätet, transporten och Apply ligger kvar.

```text
< Groove          Human
 4 soft   ±6 ms   ±8%
 All new       Soft only
       Amount 50 %
 Previous        Shuffle
 Original      Human A/B
```

Visa den valda jämförelsen tydligt. Inaktivera Apply när användaren lyssnar på en jämförelse. Att gå tillbaka till Groove behåller utkastet. Avgränsa Soft only för Human separat från Swing så att en redan vald rytm består.

**Varför inte bara öppna Humanize med rätt markering?** Det skulle spara markeringen men behålla stegen i hela ticks och två separata redigeringar. En liten funktion i Groove löser båda problemen. Prova detta i stående läge innan vi bestämmer den slutliga placeringen.

# Varje slag får ett eget värde

**Förslag till beräkning.** Utgå alltid från frasen före Autofill. Lägg på mönstret, Accent och vald Groove. Beräkna sedan Humans tillägg för varje vald ny not utifrån dess stegnummer och förslagets sparade slumptal.

| Amount | Tid | Relativ nivå | Möjlig nivå från 50 |
|---|---:|---:|---:|
| 0 % | 0 ms | 0 % | 50 |
| 25 % | ±3 ms | ±4 % | 48–52 |
| 50 % | ±6 ms | ±8 % | 46–54 |
| 100 % | ±12 ms | ±16 % | 42–58 |

För tid respektive nivå används medelvärdet av två separata slumptal vardera. Då blir små förändringar vanligare än stora. Tidsgränsen är densamma i ms när tempot ändras. Nivåns maximala förändring avrundas nedåt till ett helt steg.

Nivåerna hålls inom 1–127. Vid verklig accentkontrast skiljer gränsen mitt mellan nivåerna starka från svaga slag. Det bevarar betoningen. På mycket låg nivå kan en variation avrundas till noll.

## När Soft only fungerar

Vi prövade 528 inställningar med olika figurer, delningar, antal slag och förskjutningar. Flera inställningar ger samma rytm. Tabellen räknar inställningar där minst ett slag var möjligt.

| Fras före Autofill | Nya slag | Svaga med Beat | Svaga med någon Accent |
|---|---:|---:|---:|
| Tom | 528 | 260 | 480 |
| Egen not på 01 | 525 | 249 | 472 |
| Egen 01 och paus X på 07 | 522 | 247 | 459 |

Ett mönster med bara starka slag saknar svaga mål. Om användaren redan valt Soft only och sedan byter mönster ska appen visa **No soft hits** och erbjuda All new. Ett byte till fler mål kräver ett aktivt val.

## Vad som ska ligga still

Ett X ska lämna övriga slumptal i fred. Steget kan ändå få andra gränser om dess betoning eller efterföljande not ändras. I 541 av 4 096 förslag hamnade alla fyra svaga slag på samma sida av pulsen. Använd Shuffle om det drar för mycket åt ett håll. Att tvinga snittet till noll skulle koppla ihop slagen.

# Vad ljudmotorn klarar

Provet byggdes separat mot källkoden till **Preview 49**. Det använder AMBR:s riktiga mönster, Accent, Humanize, uppspelning och projektformat. Human är en fristående beräkning utanför appen.

## Verifierat på Linux

- **120 ljudrenderingar.** Samtliga 48 testanslag per körning kom med. Vid 80, 120 och 160 BPM låg den största uppmätta avvikelsen från beräknad tid på fyra ljudramar, under 0,1 ms. Två olika blockstorlekar gav samma anslagstider. Mätningen använde korta impulser.
- **Förhandslyssning.** Kön för redigerade fraser kunde växla mellan grundrytm, variation och original under uppspelning. Vid återgång till variationen kom samma anslag tillbaka i hela takter.
- **Spara och öppna.** Ett CCT-projekt bevarade valet av chop 128, nivå 48, Swing 1/8 och tidsförskjutningen −1,062 ms. Det verifierar sparade värden. Ljudet från ett verkligt långt chop behöver lyssningstestas.

## Två skydd krävs före en appversion

**1. Ärvd volym.** En senare not utan egen volym kan ärva nivån från sista nya slaget. I ett konstruerat prov med Flat skulle nivån ha ändrats i 245 av 256 förslag. Genom att låsa nivån på just det slaget blev utfallet 0 av 256. Dess timing kan fortfarande variera.

**2. Krock vid taktstrecket.** Vi lämnade medvetet bara 5,5 ms mellan två slag. I 36 av 256 förslag skulle de spelas i fel ordning, både vid loop och inför en annan fras i Chain. Provet upptäcker krocken. Appen behöver kontrollera de färdiga tiderna före lyssning och Apply. Visa vilka steg som krockar och föreslå lägre Amount.

## Minsta tekniska ändring

Beräkna utkastet i redigeraren med `added()` och `softHits()`. Spara fin tid i `dynamics.micros` och bevara `row.swing`. Kontrollera båda ändarna av varje intervall i `checkTails()`, även nästa fras. Skicka samma kontrollerade utkast till förhandslyssning och Apply. Inga nya projektfält eller beräkningar av slumptal på ljudtråden behövs för detta prov.

Behåll först stödet för 16 steg, normalklocka med sex ticks per steg och kompatibla enstaka samplingar och chops. Testa delade fraser och klockbyten särskilt. [Mätprotokoll](../TESTING.md#human-50)

# Lyssna med dina egna ljud

Öppna **AMBR-Humanprov-50.html** i en webbläsare med ljudstöd. Välj en kort hi-hat utan tystnad i början och gärna en kick som referens. Använd egna WAV-filer på högst 12 sekunder och 8 MB vardera. Ljuden stannar på enheten. Utan ljudfiler kan du följa stegen visuellt.

## Fyra korta jämförelser

1. **Börja på låg volym.** Tryck Spela och välj Grund. Lyssna i två takter. Växla till Human med Endast svaga och Amount 50 %. Följ de fyra svaga slagen mellan kickarna. Ändringar i provet hörs vid nästa takt.
2. **Hör du för lite?** Höj till 100 %. Öppna Fler jämförelser och prova Bara timing, sedan Bara nivå. Gå tillbaka till Timing och nivå. Vid 50 % kan skillnaden vara mycket liten, särskilt med långsamma anslag.
3. **Jämför med Humanize.** Provet simulerar dagens verktyg med samma fyra steg markerade. Lyssna efter vilket läge som behåller pulsen bäst. Välj Human igen. Prova Shuffle och gå tillbaka med Föregående.
4. **Pröva med swing.** Välj Swing 1/8 och jämför Grund med Human igen. Växla från Endast svaga till Alla nya. Nu får även de nya starka slagen röra sig. Din egen 01 ska fortfarande ligga kvar med kicken.

En tidig 01 i en tom fras kan höras först vid Play. I motorprovet kom den vid start och sedan 10,71 ms före pulsen på nästa varv. I lyssningsprovet är 01 alltid din skyddade not.

> Jag skulle gå vidare om du hittar en variation du vill behålla och det känns enklare att välja den direkt i Autofill. Om du alltid föredrar Grund är en snabbare väg till befintliga Humanize mer värd att pröva.

## Förebilder och begränsningar

[Squarp Hapax · Swing](https://squarp.net/hapax/manual/modefx/) har en Human-kontroll för små variationer av swingade noter. [Ableton Live 12 · Using Grooves](https://www.ableton.com/en/live-manual/12/using-grooves/) skiljer slump och anslagsstyrka åt och kan skriva resultatet till klippet.

[Senn med flera, 2016](https://doi.org/10.3389/fpsyg.2016.01487) lät 160 personer bedöma två framföranden. Original och kvantiserade versioner skattades lika högt, överdrivna avvikelser lägre. Studien fastställer ingen optimal gräns i ms för AMBR. Webbläsarprovet ersätter inte lyssning och pektester på en Androidtelefon.
