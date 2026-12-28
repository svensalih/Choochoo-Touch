## 1. Groove i Phrase

**Rekommendation.** Börja med en musikalisk uppgift som går att höra direkt. Du har lagt en kick på T1 och vill att ett ljud på T2 ska svara i luckorna. Markera ett område på T2, välj **Autofill → Suggest** och tryck på **Between T1**. Du ska kunna lyssna på hela låten medan du väljer.

Du ska kunna byta till **With T1** om ljuden passar bättre tillsammans. Vid samma antal tillägg hör du vad placeringen gör. Ditt ursprungliga mönster ligger kvar.

### Ett exempel från beräkningen

En takt i 4/4 med 16 steg. T1 spelar **01, 07, 09, 12**. På T2 har du redan skrivit **03 och 11**. Du vill ha fyra nya slag. Tabellen visar endast de nya slagen.

| Val | Nya steg på T2 | Samtidigt med T1 |
| --- | --- | --- |
| Even | 01, 06, 09, 14 | 2 av 4 |
| Independent | 01, 06, 08, 14 | 1 av 4 |
| Between T1 | 05, 08, 13, 15 | 0 av 4 |
| With T1 | 01, 07, 09, 14 | 3 av 4 |

Hör efter vad som händer kring steg 07–09. I **Between** får T2 en upptakt på 08 mellan två kickar. I **With** förstärker T2 båda kickarna. Båda kan vara rätt. Ett tunt klick kan ge kicken ett tydligare anslag. Ett brett, långt chop kan behöva mer plats.

### Vad förstudien kan avgöra

Vi kan kontrollera vilka slag som behålls, mäta avstånd och se hur förslagen reagerar när du ändrar ett annat spår. Vilket förslag som svänger bäst beror också på ljuden, stilen och din avsikt. Det är frågan för blindprovet.

**Status.** Fristående förstudie av AMBR 0.3.0 Preview 42. Funktionsnamnen ovan är förslag. Det finns ingen ny APK eller ändring av projektformatet.

## 2. Vad forskningen säger om groove

### Gör pulsen möjlig att hitta

När en lyssnare hör en tydlig puls kan ett anslag på en svagare plats skapa förväntan. På en sextondelsgrid kan ett slag på 08 få extra kraft om 09 lämnas fritt i samma stämma. Ett annat spår kan fortfarande markera 09.

[Witek med flera, 2014](https://doi.org/10.1371/journal.pone.0094446) fann störst rörelselust och njutning vid måttlig synkopering i sina funkexempel. Det motiverar att testa en måttlig variant. Studien anger inget universellt antal slag. Att räkna upptakter är en förenkling av [synkopering](https://viva.pressbooks.pub/openmusictheory/chapter/other-rhythmic-essentials/), där längd och betoning också spelar roll.

### Låt tajt spel vara ett fullvärdigt alternativ

[Davies med flera](https://doi.org/10.1525/mp.2013.30.5.497) fick i regel lägre omdömen när systematiska timingavvikelser lades till syntetiska rytmer. [Senn med flera, 2016](https://doi.org/10.3389/fpsyg.2016.01487) fann höga omdömen för både originalspel och kvantiserade versioner av två professionella framföranden. Överdrivna avvikelser fick lägre omdömen.

I [en uppföljning om täthet](https://doi.org/10.3389/fpsyg.2017.01709) spelade även mängden anslag och hur förskjutningarna skapats roll. För AMBR talar det för att först pröva placeringen och sedan jämföra samma rytm med och utan extra timing. Låt Humanize och Drift vara egna val.

### Lyssna på relationen mellan ljuden

[Nelias med flera, 2022](https://doi.org/10.1038/s42005-022-00995-z) fann att en solist med något sena pulsslag och synkroniserade mellanslag kunde stärka swingkänslan i jazz. Slutsatsen gäller den studerade relationen mellan solist och komp. Att lägga alla ljud sent skulle ändra relationen.

[Danielsen med flera, 2026](https://doi.org/10.1111/nyas.70306) undersökte hur ljudpar uppfattas i tid. Snabba attacker kan väga tungt för var ett kombinerat slag upplevs ligga. För chops bör en senare analys därför beakta tystnad före anslaget och attackens form. Den hörda pulspunkten kan inte avläsas säkert från samplens första bildruta.

*Underlag för forskning är originalartiklarna om synkopering, timing och täthet samt publicerade sammanfattningar för Davies, Nelias och Danielsen.*

## 3. Vad AMBR kan låna och bygga vidare på

| Förebild och källa | Relevant arbetssätt | Beslut för AMBR |
| --- | --- | --- |
| [Dirtywave M8, s. 15](https://cdn.shopify.com/s/files/1/0455/0485/6229/files/m8_operation_manual_v20260421.pdf?v=1776791699#page=15) | Fyller en markering direkt i Phrase. | Börja i markerade rader. |
| [Polyend Tracker CE](https://github.com/polyend/tracker-ce/blob/24e7d401c815c6336936ddaae8dbd4f7a5e30388/core/source/mtSequencer_patternEdit.cpp#L236-L297) | Separata villkor för tomma platser, intervall och euklidisk spridning. | Skydda befintliga data vid varje förslag. |
| [Torso T‑1](https://docs.torsoelectronics.com/t1/core-concepts/custom-rhythms/) | Egna tillagda slag ligger kvar när pulserna ändras. | Låt skrivna slag och uttryckligt valda pauser ligga fast. |
| [Grids](https://pichenettes.github.io/mutable-instruments-documentation/modules/grids/manual/) | En gemensam rytmisk struktur med individuell täthet för tre kanaler. | Använd ett referensspår. Låt täthet vara en separat fråga. |
| [Digitakt II, avsnitt 10.3](https://www.elektron.se/media/2026/10/Digitakt-2-User-Manual_ENG_OS1.17_260930.pdf#page=44) | Två pulsmönster kan kombineras eller subtraheras på ett spår. | Låt användaren höra ett svar på ett annat spår. Tillåt en avsiktlig kollision. |
| [Hapax Algo](https://squarp.net/hapax/manual/modealgos/) och [Euclid](https://squarp.net/hapax/manual/modefx/) | Skiljer mönsterredigering från löpande MIDI-effekter. | Autofill skriver ett valt resultat. Evolve sköter fortsatt förändring. |
| [Ableton Live, kapitel 15](https://www.ableton.com/en/live-manual/12/using-grooves/) | Kan extrahera timing och dynamik. De kan påverka ett klipp olika mycket och skrivas in. | Behåll kontroll över varje dimension. Testa ett gemensamt Feel-reglage först när delarna har provats var för sig. |

### En viktig skillnad för dig som använder samplingar

Om Chop 12 och Chop 6 ligger på samma instrument kan nästa anslag kapa det första. Vid 80 BPM ligger två raka sextondelar 187,5 ms från varandra. Har det första ljudet ett viktigt anslag efter 210 ms kan det försvinna helt. Ett problem med avklippta ljud kan därför upplevas som dåligt groove.

Förslaget är att varna eller välja en annan plats där en befintlig ton riskerar att kapas. Sätt aldrig in ett nytt slag som automatiskt flyttar en befintlig not. Låt användaren välja ett kortare chop om det är just den rytmen som önskas.

*Jämförelsen bygger på dokumentation och öppen källkod. Hårdvaran har inte speltestats.*

## 4. Experiment med två spår

**Fråga.** Ändrar en enkel spårrelation resultatet även när täthet, tempo, ljud och nivå hålls lika? För detta prov är referensen T1. T2 har två fasta slag på 03 och 11 och fyra nya. Alla jämförelser avser en rak takt utan extra timing.

Det finns **1 820** sätt att lägga fyra slag på T1. För varje grund finns **1 001** sätt att lägga fyra nya slag bland de 14 lediga stegen på T2. Vi jämförde alla 1 821 820 kombinationerna för varje relation.

### Resultat

| Modell | Nya slag på samma steg som T1 | Andel |
| --- | --- | --- |
| Independent | 1 820 av 7 280 | 25,0 % |
| Complement, föreslaget namn Between | 239 av 7 280 | 3,3 % |
| Follow, föreslaget namn With | 4 333 av 7 280 | 59,5 % |

Måttet räknar endast de fyra nya slagen i varje valt resultat. Befintliga slag sammanföll med T1 totalt 910 gånger och lämnades orörda. Modellerna premierar själva fler eller färre samtidiga anslag. Siffrorna kontrollerar att regeln fungerar. De är inga lyssnarbetyg.

### Tre slutsatser som påverkar designen

1. **Förslaget kan redan finnas.** I 671 av 1 820 fall med Complement var två av de fem jämförda alternativen identiska. Visa då ett gemensamt alternativ. Om bara en vettig placering återstår räcker det med ett förslag.
2. **Referensspåret gör skillnad.** När alla referensslag flyttades ett steg ändrades Complement i 1 648 fall. Om en vald kick ändras under redigering behöver förslaget kunna uppdateras uttryckligen. Låt ett pågående lyssningsval ligga still.
3. **Välj referens tidigt.** Bland de 32 bästa oberoende alternativen fick Follow sämre träffantal i 197 fall och Complement i ett fall jämfört med full sökning. Låt relationen ingå redan när förslagen skapas. Antalet 32 är ingen kvalitetsgräns.

**Begränsning.** Alla möjliga fyrslagsmönster har samma vikt i beräkningen. De motsvarar inte hur ofta olika rytmer förekommer i riktiga låtar. Resultatet gäller denna takt, dessa två fasta slag och de valda reglerna.

## 5. Så räknar förslagen

Lyssningsprovet använder fem metoder. Första frågan är om du över huvud taget föredrar något som tar hänsyn till ett annat spår.

- **Regular** lägger de nya slagen på 01, 05, 09 och 13.
- **Random** väljer fyra skilda lediga steg med en fast slumptalsstart. Detta är ett enda reproducerbart exempel på slump.
- **Euclid** sprider alla sex slagen över takten. Den första rotation som rymmer 03 och 11 används. Principen beskrivs av [Toussaint](https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf).
- **Independent** söker ett igenkännbart rytmiskt motiv med en mindre variation i andra halvan.
- **Complement eller Follow** använder samma sökning som Independent. Även var T1 spelar vägs in.

### En enkel regel som går att ifrågasätta

För varje möjligt resultat räknar vi en kostnad. Det lägsta värdet vinner. Detta är våra försöksvikter och de kan behöva ändras efter lyssning.

| Egenskap | Beräkning |
| --- | --- |
| Spridning | Summera de sex avstånden i steg i kvadrat, inklusive sträckan över taktgränsen. |
| Tydlig puls | Lägg till 6 för varje helt tom fjärdedel. |
| Upprepning | Räkna slag på samma plats i båda takthalvorna. Lägg till 5 gånger avvikelsen från två sådana par. |
| Upptakt | Lägg till 4 gånger avståndet till en upptakt. Här räknas ett slag precis före ett tomt fjärdedelsslag, även över taktgränsen. |
| Relation | För varje nytt slag som sammanfaller med T1, lägg till 6 i Complement eller dra bort 6 i Follow. I Independent är tillägget noll. |

Vid lika värden används ett fast val utifrån stegens bitmask. Det kan gynna tidiga steg och bör jämföras med andra sätt att bryta lika resultat. En enda regel kan missgynna avsiktligt glesa och ojämna rytmer. Behåll därför ett helt oberoende alternativ.

**För längre markeringar** bör nästa prov jämföra sökning i korta delar med en begränsad lista som tar hänsyn till avstånd över gränser. Full sökning i 128 steg är olämplig. För 3+3+2 och udda cykler måste gruppering och fas anges i stället för att förutsätta fyra jämna taktslag.

## 6. Vad befintlig kod faktiskt gör

Källgranskning och ett separat kompilerat C++-prov mot [Preview 42](https://github.com/svensalih/Choochoo-Touch/tree/9d36d21460ea6938aeada1d42e94f8c8237612b2). Mätningen avser beräknade tidpunkter. Ingen ljudutgång har mätts.

### Swing ska räknas en gång

I [playback.cpp](https://github.com/svensalih/Choochoo-Touch/blob/9d36d21460ea6938aeada1d42e94f8c8237612b2/chipnomad_lib/playback.cpp#L1214-L1219) väljs Swing först från raden, sedan från spåret och sist från projektet. För radens Swing används källraden. Ärvd Swing följer spårets klocka. Manuell timing i ticks adderas. Den här delen begränsas till ±5 ticks. Det finns även separat finare timing, Evolve och Drift.

| Tempo | Ärvd Swing 58 | Om samma tick även skrivs i noten |
| --- | --- | --- |
| 80 BPM | 31,25 ms | 62,50 ms |
| 100 BPM | 25,00 ms | 50,00 ms |
| 120 BPM | 20,83 ms | 41,67 ms |

Vid sex ticks per steg gav [hjälpfunktionen](https://github.com/svensalih/Choochoo-Touch/blob/9d36d21460ea6938aeada1d42e94f8c8237612b2/chipnomad_lib/swing_ticks.h) fyra olika tidsförskjutningar för sextondelsvärden 50–75 på ett påverkat steg. Tabellen visar risken med att kopiera total förskjutning till nya slag. Vi har inte visat att dagens app gör den dubbelräkningen.

### En rad kan betyda olika saker över tid

Med Cycle 5, Continue och fem upprepningar av en 16-stegsfras användes källrad 01 hela 16 gånger. Bara fyra av gångerna föll på ett helt taktslag. Ett fast val på rad 01 påverkar alla tillfällen. Analysera de faktiska förekomsterna. Vid motstridiga resultat, visa ett oberoende förslag eller erbjud en unik kopia.

### En tom notcell kan vara upptagen

[Autofill](https://github.com/svensalih/Choochoo-Touch/blob/9d36d21460ea6938aeada1d42e94f8c8237612b2/tracker/src/touch_batch.h#L396-L439) kan avsiktligt skriva över steg. För Suggest kan vi återanvända [tomhetskontrollen i Evolve](https://github.com/svensalih/Choochoo-Touch/blob/9d36d21460ea6938aeada1d42e94f8c8237612b2/chipnomad_lib/phrase_fill.inc#L1-L67). Den avvisade tolv fall med bland annat effekter, pauser, EQ, volym och timing. Sökningen efter källslag stannade vid effekt och lucka i markeringen. I den separata modellen testades 16 384 kombinationer av blockerade steg. För 470 fanns för få platser för fyra nya slag. Där ska AMBR visa hur många som ryms.

## 7. Lyssningsprov och nästa beslut

### Prova med dina ljud

1. Öppna den fristående HTML-filen i Chrome. Välj ett kort grundljud till T1 och ett annat kort ljud till T2. Börja gärna med kick och stängd hi-hat. Välj filer där ljudet börjar direkt.
2. Börja med **Grund 1, Complement, 80 BPM**. Tryck Spela. Låt varje bokstav gå minst två varv. Byten hörs vid taktgränsen. Original spelar grunden och dina två fasta anslag.
3. Välj vilken bokstav du helst skulle behålla eller **Ingen favorit**. Resultatet visar var de fyra nya slagen ligger. Om du väljer Visa metoder i förväg avslutas blindprovet utan röst.
4. Behåll samma ljud. Byt grund, välj sedan Follow. Byt en sak i taget. Prova till sist en annan ljudkombination, gärna ett kort chop med mjukare attack. Ta en skärmbild av Dina val innan du stänger sidan.

Bokstäverna blandas. När rytmerna blivit välbekanta blir testet mindre blint. Omgångarna mäter personlig preferens för ett litet antal exempel. De räcker inte för en allmän rangordning.

### Vilket beslut kan vi ta?

- Föredrar du samma variant oavsett kick? Börja enkelt med oberoende förslag.
- Ändras favoriten när T1 ändras? Pröva om Between eller With sparar manuellt arbete i egna låtar.
- Hör du främst avklippta ljud? Prioritera skydd för långa samplingar före fler rytmregler. Blindprovet kortar alla ljud till högst 92 procent av en sextondel och kan inte bedöma långa svansar.

### Rekommenderad första implementation efter godkännande

Lägg **Suggest** i befintliga Autofill. Visa upp till tre olika förslag och ett tryckbart spårnamn. Föreslå ingen koppling när sammanhanget är oklart. Beräkna på en kopia utanför ljudtråden. Behåll samma val under uppspelning. Kontrollera att underlaget är oförändrat vid Apply. Skriv vanliga steg i en Undo-åtgärd. Cancel ska kasta hela utkastet.

Testa först ett känt ljud på ett målspår mot ett valfritt referensspår. Kontrollera delade fraser, urval, chops, Cycle, FX, svansar, sparning, Undo och ljudstabilitet på telefon före utökning. Vänta med att flytta noter, tolka ljud automatiskt och ändra dynamik tills placeringen visat sitt värde.

**Verifiering av provet.** Fem skärmbredder i Chromium. 56 schemalagda anslag med tysta WAV-filer. Ingen färdig låt ingår. Musikaliskt omdöme, Android och fysisk hårdvara återstår.
