# Samma slag, ny tyngd

**AMBR Pocket Tracker · Förstudie inför Preview 47 · High**

> **Rekommendation.** Placera Accent i **Autofill → Pattern**. Behåll Flat som utgångsläge. När användaren väljer en betoning får den höras direkt. Apply skriver vanliga volymvärden på de nya slagen. Alla tidigare noter ligger kvar.

## Lyssna på en hi-hat

Åtta jämna anslag kan följa kicken, svara mellan kickarna eller bilda två långa grupper och en kort. Här har varje anslag samma ljud. På T1 ligger en kick på 01, 05, 09 och 13. T2 får åtta nya hi-hat-slag från Pattern. Bara nivån varierar.

| T2 · 50 % | 01 | 03 | 05 | 07 | 09 | 11 | 13 | 15 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Flat | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 |
| Beat | **100** | 50 | **100** | 50 | **100** | 50 | **100** | 50 |
| Offbeat | 50 | **100** | 50 | **100** | 50 | **100** | 50 | **100** |
| 3+3+2 | **100** | 50 | 50 | **100** | 50 | 50 | **100** | 50 |

Ingen not flyttas. Snabbheten i de tätaste anslagen är densamma. Lyssna efter hur hi-haten ibland förstärker kicken och ibland svarar på den.

## Prova på en minut

1. Öppna [AMBR-Accentprov-47.html](../tools/ambr_groove/accent/try.html) i webbläsaren. Välj ett eget kort ljud och gärna en separat kick. Börja med låg lyssningsvolym.
2. Tryck **Spela**. Växla mellan **Beat**, **Offbeat** och **3+3+2**. Låt varje läge gå två varv. I webbläsaren hörs byten från nästa takt.
3. Tryck **Jämför med Flat** och sedan **Återgå**. Dra Amount från 25 till 75 %. Prova också med 7 slag och **Spread**.

Provet är fristående och fungerar offline. Det innehåller ingen testlåt och använder bara ljud du väljer. Utan ljud syns nivåerna och spelmarkören. Androidappen är kvar på [Preview 46](https://github.com/svensalih/Choochoo-Touch/tree/e912586c8f2628880999acdfa0501fd45b322f69).

# Vilka betoningar är värda platsen?

**Första förslaget har sex val på två rader.** Varje läge ger en bestämd fördelning tills du själv ändrar den. Alla nio jämförelser finns i lyssningsprovet.

| Val | Vilka slag blir betonade? | Musikaliskt syfte |
| --- | --- | --- |
| Flat | Alla behåller grundnivån. | Dagens Pattern och en direkt jämförelse. |
| Beat | 01, 05, 09, 13. | Ge kicken stöd på pulsen. |
| Offbeat | 03, 07, 11, 15. | Svara på åttondelen mellan två pulser. |
| 3+3+2 | 01, 07, 13. | Dela åtta åttondelar i tre grupper. |
| Spread | En jämn fördelning över mönstrets slag. | Ge även förskjutna eller udda figurer en egen tyngd. |
| Random | Samma antal betoningar som Spread, på slumpade platser. | Hitta en alternativ frasering. Shuffle ger ett nytt förslag. |

## Varför Spread när Euclidean redan finns?

Euclidean i Pattern placerar noter. Spread fördelar betoningar på dessa noter. I provet avrundas en tredjedel av antalet mål uppåt. Detta är ett förslag för AMBR. Den musikaliska nyttan behöver bedömas med olika ljud.

Med åtta jämna slag ger Spread samma 01, 07 och 13 som 3+3+2. Prova nu **Shift +1**. Spread följer figuren till 02, 08 och 14. Fasta 3+3+2 hittar då inga slag att betona och lämnar nivån orörd. Med sju slag på 16 steg betonar Spread 01, 08, 13. Avstånden i faktisk tid kan vara olika.

## Tre alternativ att avvakta med

- **Downbeat** betonar bara 01. Har du redan skrivit den själv får funktionen ingen verkan enligt skyddsregeln. Den fungerar däremot på en tom takt.
- **Pickup** provar en form av synkopering. Det sista slaget en eller två rader före en tom fjärdedel får tyngd. Prova Cinquillo och lyssna på 07 före den tomma 09. Modellen utgår från en loop och täcker bara ett av flera sätt att skapa synkoper.
- **Alternate** betonar vartannat mål. På åtta jämna slag låter det som Beat vid Shift 0. Om fler kontroller visar sig behövas kan samma funktion rymmas i Spread med valbart antal betoningar.

# Vad gav mätningen?

För varje situation provades **528 inställningar**. Fem namngivna mönster och 28 kombinationer av Hits och Grid prövades i 16 rotationslägen. −8 och +8 är samma rotation. Flera inställningar ger identisk rytm.

**Kontrast** betyder här att minst en ny not behåller grundnivån och minst en annan får lägre nivå. Grundnivån är 100 och Amount 50 %. Tabellen visar antal inställningar där respektive val uppfyller detta. Ett eget slag räknas aldrig som en ny not.

| Läge | Tom fras | Eget 01 | Eget 01 och X07 |
| --- | ---: | ---: | ---: |
| Minst två nya slag | 480 | 472 | 459 |
| Beat | 260 | 249 | 247 |
| Offbeat | 260 | 258 | 247 |
| 3+3+2 | 302 | 269 | 197 |
| **Spread** | **480** | **468** | **451** |
| Random med frö 47 | 480 | 468 | 453 |
| Downbeat | 199 | 0 | 0 |
| Pickup | 252 | 286 | 267 |
| Alternate | 480 | 468 | 453 |

## Det viktigaste för arbetsflödet

Med eget 01 gav minst ett av de tre fasta lägena från Evolve kontrast i **325 av 472** fall. Med Spread fanns ett användbart val i **472 av 472**. Med både eget 01 och X07 täckte de fyra lägena 458 av 459. Random gav ett alternativ i det sista fallet med valt frö.

**När alla skulle få samma nivå** bör appen lämna det jämna förslaget kvar och visa *No contrast*. Behåll samma plats för varje val. Om du växlar figur ska inget annat accentläge väljas åt dig.

> Antalen visar vilka fördelningar som går att skapa. De säger ingenting om hur ofta en musiker väljer dem, vad som låter bäst eller hur mycket groove en rytm får.

# Så kan det kännas i handen

**Phrase → markera radnummer → All → Autofill → Pattern.** Välj en figur. Raden som visar valt ljud kan delas i två tryckytor när det finns ett förslag. Tryck på ljudet för att byta som i dag. Tryck på **Accent** för att låna platsen där mönstren visas.

```text
   Pattern                      Accent
   T2 Ph20  Shared              T2 Ph20  Shared
   I02 Hat    Accent >          I02 Hat   < Pattern
   8 of 8                       4 strong   4 soft
   Offbeat    Backbeat          Flat     Beat    Offbeat
   Tresillo   Cinquillo         3+3+2    Spread  Random
   Double tresillo              Amount    50%   100 / 50
   Original   Euclidean >       Original     Flat A/B
   Shift 0 steps                New hits only
   16 steg                      Samma steg med nivåer
   Apply +8                     Apply +8
   Play   Stop   Cancel         Play   Stop   Cancel
```

Skissen visar placeringen. I Android bör rubriken ge en entydig väg tillbaka till exakt samma Pattern eller Euclidean med Shift, Hits, Grid och X kvar. Behåll fullständig instrument- och chopidentitet. Om raden blir för trång på en liten telefon bör **Accent** dela räkningsraden i stället. Prova särskilt Chop 128 och *Tail risk*.

- **Flat som standard.** Första aktiva valet föreslår 50 %. Ett tryck väljer mönster. Dra Amount eller tryck för sifferinmatning. Endast Random använder den lediga raden till Shuffle.
- **Två jämförelser.** Flat spelar samma förslag utan dynamik. Original spelar frasen före Autofill. Jämförelse får aldrig råka skriva ett annat läge än det man hör. Blockera Apply under tillfällig jämförelse och visa hur man återgår.
- **Justera på steget.** Visa stegnummer, faktisk nivå och tydlig markering av egna slag. Ett tryck behåller betydelsen X. Gör nivåerna redigerbara på vanligt sätt i Phrase efter Apply.
- **Ett ångrasteg.** Apply skriver både placering och nivå. Cancel lämnar originalet. Inga nya permanenta reglage i Phrase.

Webbprovet jämför Flat och accent. Original, sparning och Ångra ingår i förslaget för Android.

# Hur stor ska skillnaden vara?

Behåll den valda ljudkällans nivå på betonade slag. Dämpa övriga nya slag med samma kurva som Evolve Accent vid full verkan. Räkna från källvärdet vid varje ändring. Ett andra drag på reglaget ska aldrig multiplicera föregående sänkning.

| Amount | Från 100 | Från 73 | Från 40 | Uppmätt från 100 |
| --- | ---: | ---: | ---: | ---: |
| 0 % | 100 | 73 | 40 | 0,00 dB |
| 25 % | 71 | 52 | 28 | −2,97 dB |
| **50 %** | **50** | **37** | **20** | **−6,02 dB** |
| 75 % | 35 | 26 | 14 | −9,12 dB |
| 100 % | 25 | 18 | 10 | −12,04 dB |

Dämpningen beräknas som 12 dB × Amount / 100. Multiplicera nivån med 10 upphöjt till minus dämpningen delad med 20. Avrunda en gång till heltal med lägst 1 för ett spelbart slag. En tyst rad får aldrig göras hörbar. Vid låga värden kan avrundning ta bort skillnaden. Visa då de faktiska värdena.

## Det som har mätts

Ett fristående C++-prov körde AMBR:s volymberäkning och SampleVoice med en isolerad testimpuls vid 44,1 och 48 kHz. Tabellen visar förhållandet mellan signalernas effektivvärden vid lika långa mätningar. Resultaten stämde på båda frekvenserna. Samtliga 12 827 kombinationer av källnivå 1–127 och Amount 0–100 gav samma avrundning som Evolve-kurvan vid full verkan.

En halverad amplitud säger inte hur starkt ljudet upplevs. Olika samplingar, kompression, filter, instrumenttabeller och effektkommandon kan påverka resultatet. Provet omfattar varken hela mixen eller en fysisk telefon.

## När ska man använda vad?

Välj **Autofill Accent** när betoningen ska vara en del av de nya noterna direkt. Välj **Evolve Accent** för en fras som ändras med Duration och Recovery, även på befintliga spelbara noter. Välj **Humanize** för individuella avvikelser i en skriven sekvens. En senare ändring i Evolve kan dämpa en redan svag not ytterligare.

# Skydda frasen och nästa takt

**Utgångspunkt.** [RhythmSuggestions](https://github.com/svensalih/Choochoo-Touch/blob/e912586c8f2628880999acdfa0501fd45b322f69/tracker/src/touch_suggest.h#L272-L287) skriver i dag samma nivå på samtliga tillägg. [RhythmPreview](https://github.com/svensalih/Choochoo-Touch/blob/e912586c8f2628880999acdfa0501fd45b322f69/tracker/src/touch_batch.h#L505-L520) arbetar på en kopia. [writeBatch](https://github.com/svensalih/Choochoo-Touch/blob/e912586c8f2628880999acdfa0501fd45b322f69/tracker/src/screens/screen_phrase.cpp#L2224-L2279) har redan en gemensam gräns för ångring.

1. Börja i Pattern med 16 steg och Cycle av eller 16. Håll Accent i redigerarens utkast. Behåll manuell Autofill, Suggest rhythm, projektformatet och ljudtråden som de är.
2. Bygg fördelningen från hela figuren. [EvolveAccent](https://github.com/svensalih/Choochoo-Touch/blob/e912586c8f2628880999acdfa0501fd45b322f69/chipnomad_lib/phrase_accent.inc) ger fasta steg och dämpningskurvan. Spread använder [Euclid](https://github.com/svensalih/Choochoo-Touch/blob/e912586c8f2628880999acdfa0501fd45b322f69/chipnomad_lib/phrase_euclid.h) på målens ordningsnummer före Shift. Random väljer lika många utan återläggning med sparat frö i utkastet.
3. Tillämpa markering, egna slag, X och skydd efter fördelningen. Vid omräkning på återstående slag ändrades andra betoningar i 2 416 av 3 056 prov med en borttagen position. Bevarad ordning höll kvar placeringarna i samtliga prov före kontrollen av kontrast.
4. Använd samma nivåberäkning i förhandslyssning och Apply. Kontrollera alla destinationer före första skrivning. Ändra bara nya noters nivå med `setLevel`. Behåll instrument och Slice. Spara vanliga noter. Inget slumpfrö behövs efter Apply.

## Ett konkret gränsfall

Sista nya slaget i fras A på 15 sänks från 100 till 50. Fras B börjar med en not där Volume är tom. [Spelaren behåller föregående nivå](https://github.com/svensalih/Choochoo-Touch/blob/e912586c8f2628880999acdfa0501fd45b322f69/chipnomad_lib/playback.cpp#L1162-L1166). Följden kan bli ett svagare första slag i B, trots oförändrade noter där.

**Verifierat i kodprovet.** [Kontrollen för referensspår](https://github.com/svensalih/Choochoo-Touch/blob/e912586c8f2628880999acdfa0501fd45b322f69/tracker/src/touch_reference.h#L48-L66) flaggade den tomma nivån och släppte igenom uttrycklig 73. Detta var ett prov av data och kontrollfunktion, ingen uppspelning av två fraser.

**Före integration** bör alla berörda förekomster av delade fraser kontrolleras. Behåll den sista påverkande notens Flat-nivå om en senare not kan ärva sänkningen. Räkna om kontrasten och visa varför. Vid oklar följd behöver appen vara försiktig. Ändra aldrig nästa fras automatiskt.

# Beslut efter lyssning

## Vad andra lösningar bidrar med

- [Ableton Live 12, Rhythm, avsnitt 12.3.1](https://www.ableton.com/en/live-manual/12/midi-tools/) skiljer grundnivå och accentnivå och erbjuder frekvens och förskjutning av betoningar. I AMBR kan ljudets grundnivå och ett gemensamt Amount ge ett kortare första arbetsflöde.
- [Torso T‑1, Custom Rhythms](https://docs.torsoelectronics.com/t1/core-concepts/custom-rhythms/) kombinerar manuella slag, generering och accent. AMBR:s förslag behåller egna slag på plats även under Shift.
- [Mutable Instruments Grids](https://pichenettes.github.io/mutable-instruments-documentation/modules/grids/manual/) har separata signaler för strukturellt viktiga slag. I AMBR bör användaren kunna se vilka slag som får tyngd direkt i rutnätet.
- [Godfried Toussaint, avsnitt 4](https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf) beskriver hur nollor även kan representera obetonade noter. Det motiverar ett försök med euklidisk fördelning av betoningar. Namnet Spread, mängden och skyddsreglerna är förslag för AMBR.
- [Witek med flera, 2014](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0094446) fann störst rörelselust och njutning vid måttlig synkopering i sina funkexempel. Studien ger inget generellt optimalt reglagevärde. Pickup är en avgränsad hypotes.

## Tre frågor som avgör nästa steg

1. **Hör du förändringen direkt?** Prova 25, 50 och 75 % med samma hi-hat. Byt till ett kort chop med mjuk attack. Välj lägsta mängd som ger tydlig skillnad utan att svaga slag försvinner.
2. **Ger Spread något extra?** Prova sju slag och Shift +1. Jämför med 3+3+2. Skydda en paus och kontrollera att övriga betoningar sitter där du väntar dig.
3. **Är Random användbart?** Lyssna flera varv. Välj Shuffle och jämför med Flat. Bedöm om du får en användbar variation snabbare än med manuell ändring av volym.

**Förslag till beslut.** Gå vidare med den lilla Pattern-panelen om den känns tydlig. Testa först skydd, ångring, sparning och jämförelselyssning på telefon. Besluta sedan om fler Autofill-lägen. Inget nytt Androidbygge har gjorts i denna förstudie.

[Reproducerbara prov och begränsningar](../TESTING.md#accent-47)
