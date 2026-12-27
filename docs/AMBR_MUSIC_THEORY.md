# Hur väljer Evolve nästa slag?

**Samlad musikteoretisk förstudie · AMBR 0.3.0 Preview 38a · 7b58d684**

Min rekommendation är att börja med en enda fråga i Fill. **Var ska nästa slag hamna?** Behåll sedan dagens val av vilket ljud som spelas där. Då kan samma rytmidé fungera för hi-hats, trumchops och en stämd bas.

> **Störst nytta för dig som arbetar med samplingar**\
> Du skriver några slag som bär loopen. AMBR föreslår mellanrum att fylla. Du kan höra vad som tillkommer, få en kort förklaring och behålla det du gillar. Din skrivna rytm ligger kvar.

### Tre beslut i rätt ordning

1. **Förklara först.** Börja med att visa varför ett extraslag hamnade på en viss rad och vilket ljud det hämtade. Dagens Scale har redan information om första extraslaget. Låt vald rad styra förklaringen.
2. **Prova två rytmer.** Jämför dagens sätt att fylla luckor med ett euklidiskt mål. Behåll dagens metod som förval. Ett låst grundmönster gör exakt jämn fördelning omöjlig i många fall.
3. **Prova musikaliska svar.** Låt en annan sampling svara i luckorna och låt en stämd ton leda tillbaka till en skriven ton. Båda ger ett tydligt musikaliskt samband. De kräver olika kunskap om ljudet.

### Fem hi-hats i en takt

Tänk dig en takt med fyra pulsslag. Du sätter en hi-hat på steg 01 och vill ha fem anslag totalt. Lyssna särskilt på hur tätt de första tre skulle komma.

| Metod | Anslag på steg | Avstånd runt loopen |
|---|---|---|
| Fill i 38a | 01 · 03 · 05 · 09 · 13 | 2 + 2 + 4 + 4 + 4 |
| Euklidiskt mål | 01 · 05 · 08 · 11 · 14 | 4 + 3 + 3 + 3 + 3 |

Vid 80 BPM varar ett steg 187,5 ms här. Dagens två första avstånd blir 375 ms vardera. Med det andra förslaget blir de 750 respektive 562,5 ms. Båda landar på ettan igen efter tre sekunder. Vilken som passar låten är en lyssningsfråga.

**Omfattning.** Förstudien innehåller ett fristående experiment, källgranskning och ett förslag till utvärdering. App, ljudmotor, projektformat och versionsnummer är oförändrade. Förslagen nedan kräver separat beslut.

<!--PROV-->

## 1. Vad händer redan i AMBR?

### Vilka luckor kan användas?

Dagens Activity kan låta egna anslag vila med Thin eller Build, eller lägga till slag med Fill. Fill utgår från en markering. En lämplig skriven not blir ljudkälla. Tomma rader efter den kan få extraslag. Vid en olämplig rad eller ett avbrott i markeringen behövs en ny källa. Sista ljudet i loopen lånas aldrig automatiskt till början.

En rad som ser tom ut kan bära exempelvis timing, EQ eller en effekt. Då skyddas den. En normal källa har bland annat eget instrument, giltig volym, uppspelning utan loop, 100 % hastighet och inga motstridiga effekter. Ett giltigt Slice-kommando kan följa med. Fill prioriterar mitten av stora luckor. Vid lika avstånd avgör en fast stegrang. När uppbyggnaden fortskrider tillkommer slag i samma ordning.

### Sedan väljs ljudet

| Val i Fill | Vad som styr resultatet |
|---|---|
| **Repeat** | Föregående användbara skrivna ljud i området. Upprepa till exempel en stängd hi-hat. |
| **Existing** | Lånar skrivna ljud inom ett sammanhängande område. Fördelningen tar hänsyn till vilka ljud som redan använts. Samma instrument med olika chops kan ge flera ljud. |
| **Scale** | Behåller källan och föreslår ett separat tonintervall. Tonart, instrumentets stämning, tillåtet omfång och Near eller Wide påverkar alternativen. |
| **Mutation** | Kan låta de valbara extraslagen växla mellan alternativ över tid. Det påverkar vilket ljud eller vilken ton du får på samma plats. |
| **Ghost Notes** | Låter extraslagen få en svagare roll genom sin nivå. Vilka steg som valdes kan hållas konstanta när du jämför. |

### EUC finns redan

Originalets effekt EUC återtriggar samma not och instrument. Den packar högst 15 pulser och upp till 16 steg i ett värde. Ny not, stopphändelser eller nytt kommando påverkar förloppet. För en ensam upprepad not finns alltså redan en euklidisk mekanism i motorn.

Det nya användningsområdet är **flera skrivna slag, olika ljud, markerade luckor och gradvis uppbyggnad i Evolve**. Aktiv EUC konkurrerar redan med annan schemaläggning. Därför bör experimentet använda Fill-planen och lämna det ursprungliga kommandot i fred.

## 2. Välj rytm efter vad du vill höra

En takt i exemplen består av 16 lika långa steg i 4/4. Pulsslagen börjar på 01, 05, 09 och 13. En fras kan ha en annan längd och flera spår kan gå i olika cykler. En viss rad är alltså bara en stark plats i förhållande till den puls du faktiskt spelar mot.

### Jämnhet och grupper

**Euklidisk rytm** sprider ett antal anslag så jämnt som möjligt över en cykel. Tre över åtta kan höras som 3 + 3 + 2. Att rotera flyttar hela mönstret i förhållande till ettan. När AMBR skyddar dina egna slag kan bara extraslagen flyttas. Ordet *Exact* får då bara användas när hela resultatet verkligen passar.

**Additiv rytm** utgår från ordnade grupper. På åtta steg ger 3 + 3 + 2 och 2 + 3 + 3 samma avstånd i olika fas. Däremot ger 3 + 2 + 2 + 3 + 3 + 3 en annan följd än två likadana grupper om 3 + 3 + 2. Gruppering passar bra för accenter, till exempel ett starkare trumchop i början av varje grupp. Undvik flera förval som bara är rotationer av varandra.

### Tyngd, förväntan och synkop

**Metrisk hierarki** beskriver hur vissa positioner upplevs som tyngre än andra. Prova att förstärka befintliga slag på gruppstarter med Velocity. Då kan ett tätt hi-hatmönster bli tydligare utan fler anslag. Ett framtida *Accent* bör känna till taktstarten, även när markeringen börjar på rad 06.

**Synkop** uppstår bland annat när en svag plats betonas och en väntad stark plats får stå tom eller täcks av ett kvarhängande ljud. En extra hi-hat på 04 följd av en tydlig kick på 05 är ofta en upptakt. Bara placeringen på 04 räcker inte för att avgöra vad lyssnaren upplever. Först bör AMBR prova ett accentmönster eller utnyttja redan lediga starka platser.

**Kluster och pauser.** Ett litet antal täta svar i slutet av takten kan ge riktning. Avgränsa först med markering och befintlig Fill. Fler egna knappar för *Cluster*, *Random* och *Syncopation* behöver motiveras av lyssningsprov. Slump, täthet och musikalisk funktion är tre olika saker.

I Witek med fleras försök med trumbreaks gav måttlig synkopering ofta störst rörelselust och uppskattning. Det ger en anledning att pröva flera nivåer. Studien bestämmer ingen idealisk procentsats för AMBR.

## 3. Vad rytmprovet faktiskt visade

### Ett test där egna slag har företräde

Jag jämförde alla 65 535 icke-tomma kombinationer på 16 steg. Alla skrivna steg var giltiga ljudkällor och hela frasen var markerad. En separat C++-körning använde AMBR:s riktiga Fill-plan. Webbdemonstrationen fick **samma källrad och turordning på samtliga steg i alla kombinationer**.

Varje grundmönster provades med alla nåbara mål som lägger till minst ett slag och lämnar minst en paus. Det gav 425 986 kombinationer av mönster och mål. Ett mönster med många lediga platser bidrar med fler försök. Det här är ett systematiskt stresstest. Procentsatserna säger ingenting om hur ofta en viss rytm förekommer i dina låtar.

| Resultat | Antal fall |
|---|---|
| Exakt mål med fast start på 01 | 43 509 av 425 986 · 10,2 % |
| Exakt mål med bästa rotation | 139 763 av 425 986 · 32,8 % |
| Anpassning krävs även efter rotation | 286 223 av 425 986 · 67,2 % |
| Samma slutplacering som dagens Fill före reservregeln | 89 989 av 425 986 · 21,1 % |

### När idealet blir sämre

För samma antal slag jämförde jag summan av de kvadrerade avstånden, inklusive sista avståndet runt loopen. Lägre tal betyder jämnare avstånd. Måttet fångar varken hur hårt ett slag spelas, var ettan ligger eller hur det låter.

| Fördelning mot dagens Fill | Jämnare | Lika | Ojämnare |
|---|---:|---:|---:|
| Exakt mål | 18 276 | 121 487 | 0 |
| Anpassat mål | 69 502 | 176 452 | 40 269 |

Om egna slag ligger på 01 och 02 och ett tredje ska till, föreslog modellen 07. Dagens Fill valde 09. Avstånden blev 1 + 5 + 10 mot 1 + 7 + 8. **När avsikten är jämnhet bör 09 vinna.** Demonstrationen väljer dagens ordning om den ger lägre slutsumma.

Det ger 87 778 jämnare slutlägen och inga ojämnare enligt just detta mått. Under uppbyggnaden var ändå 293 521 av 1 294 334 mellanlägen ojämnare. Därför måste även resan fram till målet bedömas. Ett slutvärde räcker inte.

## 4. Låt grunden ligga kvar

### Ett mål per uppbyggnad

Med bara ett slag på 01 kan en exakt femdelning vara 01, 05, 08, 11, 14. Om AMBR i stället räknar om mönstret för sex slag från samma start försvinner fyra av de fem tidigare positionerna. Även med bästa rotation där 01 ligger kvar behöver minst två bytas. En sådan omfördelning kan låta som ett mönsterbyte mitt i en stegring.

Förslaget beräknar därför slutmålet en gång. I femslagsexemplet kommer extraslagen i ordningen **08, 05, 11, 14**. När Recovery tar tillbaka variationen försvinner de i omvänd ordning. Ett mellanläge kan medvetet avvika från en perfekt fördelning. Om du ändrar själva målet för hand måste planen räknas om. Det är en separat situation.

### Algoritm att pröva

1. Låt `n` vara antal steg i den aktiva cykeln. Låt `k` vara antalet användbara skrivna slag plus önskat antal nåbara extraslag. Arbeta först med en sammanhängande hel cykel. Avgränsade markeringar och pauser med data kräver egna prov.
2. I nollbaserade steg får `i` ett målslag vid rotation `r` om `(((i − r + n) mod n) × k) mod n < k`. Det följer samma pulsregel som EUC. Räkna hur många mål som redan täcks plus hur många som kan fyllas, begränsat av antalet extraslag.
3. Välj rotationen med flest nåbara träffar. Vid lika resultat vinner lägsta rotationen. Prioritera lediga målsteg. Välj där störst cirkulärt avstånd till närmaste redan placerade slag, sedan lägsta stegnummer.
4. Jämför slutavstånden med befintlig Fill. Vid sämre jämnhet, behåll befintlig ordning. Håll sedan en enda rangordning genom hela uppbyggnaden. Skrivna rader flyttas aldrig.

### Tre gränser för tolkningen

- Med kick på alla fyra pulsslagen kan fem jämnt fördelade anslag inte innehålla alla fyra. Exemplet behåller 01, 05, 09, 13 och lägger till 11. Det är en anpassning.
- I testet räknas skrivna anslag per position. En paus före första noten saknar källa även när den skulle passa idealet.
- En jämn spridning på stegnätet kan låta ojämn efter Swing, Microtiming och Drift. Det är en del av framförandet. Rytmvalet bör göras före sådana tidsförskjutningar.


## 5. Tonval som går att förstå

### Vad motorn faktiskt föreslog

Jag provade AMBR:s Scale-plan med en sampling vars naturliga ton var A2, neutral C4 på 01, 05, 09, 13, a-moll, omfång ±5 halvtoner och fast startvärde 2. Rad 03 fick följande fyra kandidater i prioriteringsordning. Det här är möjliga ersättningar för ett enda extraslag.

| Läge | Alternativ på rad 03 |
|---|---|
| Near | B2 (+200 cent), G2 (−200), C3 (+300), F2 (−400) |
| Wide | D3 (+500 cent), E2 (−500), C3 (+300), F2 (−400) |

AMBR använder internationella tonnamn. 100 cent motsvarar en halvton.

Scale sparar upp till två alternativ på var sida och utesluter mittläget. Första riktning påverkas av frasens startvärde och luckans ordningsnummer bland användbara luckor. Den följer därmed inte nödvändigtvis ordningen du hör extraslagen i. Mutation kan välja andra alternativ senare. Med okänd grundton gav samma absoluta prov noll användbara luckor.

### Tre frågor för rätt ton

- **Vilket ljud hörs?** Root Note beskriver samplingens ursprungliga ton med oktav. C4 spelar normalt originalhastigheten. För ett trumchop anger noten ofta vilket utsnitt som ska spelas. Att ändra chop och att transponera samma ljud är olika beslut.
- **Vilka toner är tillåtna?** Project Key eller This Phrase anger skalan. Relative kan ge användbara intervall på okända ljud. En skala i relativa intervall garanterar ingen bestämd klingande tonart. En hel loop kan innehålla flera samtidiga toner och växlande ackord.
- **Vilken tillåten ton passar bäst nu?** I dagens Fill avgör bland annat omfång och Near eller Wide. Evolve Pitch arbetar även med hur skrivna toners intervall rör sig över tid. Together behöver ett gemensamt tillåtet intervall. Dessa vägar måste fortsatt gå att förstå var för sig.

**Förslag på kort förklaring.** Tryck på ett genererat slag. På rad 03 kan texten vara *From 01 · A2 → B2 · +2 st* och därefter *A minor · Near*. Om tonen är okänd, visa exempelvis *Chop 6 · Relative +2 st*. På en tom plats kan *Needs Root Note* förklara varför Scale avstår.

## 6. Ge en ton en uppgift i frasen

### Börja med grann- och genomgångstoner

En **grannton** lämnar en ton ett skalsteg och återvänder. Om dina två skrivna bastoner är A2 kan AMBR välja G2 eller B2 i mellanrummet. En **genomgångston** binder ihop två olika toner med stegvis rörelse. Mellan ett skrivet A2 och C3 kan B2 leda framåt i a-moll. Det är lätt att förklara för örat och i text.

Föreslagen första melodimodell använder ett säkert kommande ankare i samma markering, samma stämda instrument och samma kända tonart. Filtrera först bort otillåtna intervall. Välj sedan en möjlig genomgång, annars en granne vid lika målton. Vid flera val prioriteras liten rörelse och därefter frasens fasta startvärde. Saknas säkert mål används dagens val. En fri grannrörelse bör inte förutsätta att sista steget leder till första när en annan fras kan följa.

### Ge variationen en längre riktning

| Verktyg | Musikaliskt syfte och möjlig gräns |
|---|---|
| **Motiv och kontur** | Återanvänd en kort gest, exempelvis uppåt följt av ett mindre steg nedåt. Bevara pauser och ändra en avslutning. Det fungerar även med chopföljder om man bevarar ordningen mellan ljudroller utan att tolka deras nummer som tonhöjd. |
| **Fråga och svar** | Spara första delen av en markerad figur och variera slutet på nästa varv. Låt det vara ett valbart förlopp över en eller flera fraser. |
| **Ackordtoner** | Om användaren anger C-durackord får C, E och G prioritet på tunga platser. D kan leda från C till E. Tonarten C-dur räcker inte för att veta vilket ackord som klingar just där. |
| **Spänning och upplösning** | När en målton är känd kan rörelsen gå längre bort före en återkomst. En kadens kräver harmoniskt sammanhang. Automatisk landning på grundtonen i varje takt blir lätt förutsägbar. |
| **Bordun och modal färg** | Låt ett spår hålla en referenston. Prova lånade toner bara vid uttryckligt val. C-dur kan till exempel låna f-moll med F, Ass och C från sin varianttonart c-moll. Det kan skära mot inspelade ackord. |

**Prioritet.** Prova grann- och genomgångstoner före ackordföljder. Vänta med harmonisering och modal blandning tills det finns ett begripligt sätt att ange harmoni över tid. En ackordklang kräver även hänsyn till vilka spår som redan används.

## 7. När spåren lyssnar på varandra

### Låt två samplingar dela på en rytm

**Hocket** fördelar en linje mellan flera röster som turas om. Ett första prov i AMBR kan använda en torr kick på T1 och ett kort trumchop på T2. Du placerar båda grundljuden. Låt T2 fylla två av luckorna mellan T1:s slag. T1 ligger kvar och T2:s egna skrivna slag skyddas. Den här försiktiga varianten ger ett svarsmönster. Strikt hocket skulle dessutom kräva att alla berörda röster turas om.

En användbar skärmrad vore *Answer T1 · 2 gaps*. Tryck på den för att byta källa. Vid en redan skriven kollision visas orsaken. Befintlig Interaction och Memory ger erfarenhet av påverkan mellan spår och historik, men ett svar i en framtida lucka kräver vetskap om kommande händelser.

### Grupper, fas och avdrift

- **Olika cykellängd.** Två kontinuerliga perioder om 16 och 7 steg återfår sin gemensamma start efter 112 steg, alltså sju takter med samma steglängd. Om T1 slår på sin rad 01 och T2 på sin rad 02 krockar de på gemensamt steg 65. Kontroll av bara första takten missar detta.
- **Förskjutning.** Två lika långa figurer kan ligga ett steg isär hela tiden. Det är en fast fasrelation. Olika grupperingar kan skapa spänning även när pulsen är gemensam. Att sprida fem slag på 16 heltalssteg ger avstånd på tre och fyra steg. Fem exakt lika långa intervall på samma tid skulle kräva 3,2 steg per intervall.
- **Drift.** När hela spårets tidsläge ändras gradvis påverkas avståndet till andra spår. Att två steg ligger på olika rader garanterar då ingen hörbar lucka. Evolve Timing kan dessutom flytta enskilda anslag. Ett långt ljud kan fortsätta in i nästa anslag.

**Kontrapunkt** tillför självständiga stämmor. Ett enkelt framtida prov är motrörelse, där en känd stigande bas kan besvaras med ett fallande intervall. Regler ur en viss kontrapunktstil ska vara frivilliga. För slagverk är tidsavstånd viktigare än tonintervall.

**Säker första avgränsning.** Jämför samma puls och känd fas på två spår, med en enda riktning på påverkan. Använd först den skrivna källrytmen. Ange tydligt om rådet gäller steg eller faktiskt klingande ljud. Tillåt inga cirkulära beroenden mellan två planer.

## 8. Ett musikaliskt minne med begriplig verkan

### Förväntan, återkomst och överraskning

En loop blir lättare att känna igen om något består medan en mindre del byter roll. Ett prov för AMBR är att låta en kort figur återkomma, ändra dess svar och slutligen föra tillbaka originalsvaret. Antal varv ska vara ett användarval. Detta är en möjlig musikalisk form, ingen regel om hur en låt måste byggas.

**Praktiskt prov med egna chops.** Välj ett bärande ljud och två svar. Behåll de bärande stegen. Prova först samma svar varje gång, sedan växling, sedan Mutation med återgång. Om du kan känna igen var svaret kommer men är nyfiken på vilket ljud du får, har variationen en tydlig uppgift.

### Vad en enkel Markovmodell kan lära sig

Anta att A, B och C bara är identiteter på tre ljud. I en cirkulär följd `A B A C A B A C` följer antingen B eller C efter A, lika ofta. Efter B och C följer alltid A. Med minne av två ljud går det i detta lilla exempel att skilja fallen. Efter B A följer C och efter C A följer B.

| Kontext som räknas | Uppmätt osäkerhet i exemplet |
|---|---|
| Ingen tidigare identitet | 1,5 bitar per ljud |
| Föregående ljud | 0,5 bitar per ljud |
| Två föregående ljud | 0 bitar per ljud |

Det sista resultatet betyder att modellen kan upprepa exemplet perfekt. Det är lätt att lära sig en kort loop utantill. **Låg osäkerhet säger inget om musikalisk kvalitet.** Upprepning av samma skrivna fras ger heller inte ny oberoende information.

### AMBR:s egen möjlighet

Låt en variation lämna ett kortvarigt spår. Ett nyligen använt extrasvar kan få lägre chans direkt efteråt. Efter vila blir det valbart med full vikt igen. Prova bara när minst två likvärdiga svar finns och ge en fast återgång till grundfiguren. Visa exempelvis *Last used 1 bar ago* vid behov.

Detta vore ett minne för **val av ljud**. Dagens Memory följer anslag och vila för styrkan på en källrad. Age kan påverka klangen. Healing kan återföra ett tillstånd. Håll valminnet åtskilt så att samma händelse inte oavsiktligt sänker både sannolikhet, nivå och klang. Börja med enkel återhållsamhet och jämför med befintlig Mutation innan statistisk inlärning prioriteras.


## 9. Så kan det kännas i handen

### En liten förändring i en bekant vy

**Förslag för en första prototyp.** På en befintlig fras öppnar du Activity och Fill. Tryck på raden med antalet extraslag. Där kan du i försöket växla mellan *Current* och *Euclid*. Öppna aldrig en ny helskärmsmeny enbart för detta. När detaljen stängs räcker en kort sammanfattning. Vid en ny fras ska ingen förändring börja av sig själv.

- **Du skriver första slaget.** Välj *+4 hits* och *Repeat*. På samma rad kan *1 + 4 = 5* förklara varför ett euklidiskt mål nu innehåller fem slag.
- **Du provar rytmen.** Tryck på *Euclid*. Förhandsläget visar var de fyra extraslagen hamnar vid full verkan. Under uppspelning skiljer en liten symbol faktiskt aktiva extraslag från ännu vilande mål.
- **Du undrar varför.** Tryck på en rad i förhandsvisningen. Den befintliga informationsytan visar exempelvis *08 · From 01 · Repeat*. I vanliga Phrase ska dina tryck för notinmatning och provlyssning fortsätta fungera.
- **Du växlar ljudkälla.** Behåll rytmen när du provar Existing. Om Scale behöver utesluta en källa ska vyn visa den konkreta orsaken innan du sparar.
- **Du behåller ett resultat.** Cancel återställer, Apply behåller den levande inställningen. Print to Phrase används när du vill göra de kommande varven redigerbara.

### När AMBR behöver säga något

| Situation | Kort text att prova |
|---|---|
| Målet nås helt | *5 in 16 · Exact* |
| Egna slag hindrar målet | *5 in 16 · Adapted* |
| Dagens ordning vinner | *Current is more even* |
| Källan är okänd | *Needs Root Note* |
| Steg före första källan | *No earlier hit* |
| Skyddad rad med data | *Row has timing* eller den faktiska orsaken |

*Exact* gäller slutläget. Under stegringen behövs antalet aktiva extraslag, till exempel *+2 of 4*. Om en text inte ryms ska hela förklaringen få plats efter ett tryck. Antalet rader, läsbarheten och befintliga gester ska kontrolleras på telefon.

**Skala bort.** Inga pads, inga ständiga reglage för rotation, slump, entropi eller musikteori. Upplägget får bara gå vidare om en användare kan förutsäga vilken del av sitt mönster som blir kvar.

## 10. Teknisk integrationsplan

### En gemensam beräkning för det användaren ser och hör

1. **Läs originalet.** Återanvänd `evolveFill::Plan::prepare` för användbara källor, tomma rader och gränser. Behåll `from`. Använd en separat rangordning för alternativa rytmer. I första försöket bör ofullständiga cykler och avbrott i markeringen behålla nuvarande metod med tydlig orsak.
2. **Beräkna möjliga val före rang.** Med Repeat kan luckorna bedömas direkt. Existing använder rang när alternativen fördelas. Rang måste därför vara färdig före `chooseExisting`. Scale har särskilda krav på grundton, chop, omfång och transponering. Beräkna spelbara luckor per sammanhang före slutplanen. Undvik att skapa hål genom att bara stryka ogiltiga toner efteråt.
3. **Förbered utanför ljudtråden.** Det fristående förslaget kräver som mest kvadratiskt arbete i antalet steg och linjärt arbetsminne. Vid 128 steg är en full rotationssökning högst 16 384 positionsprov. Det tillkommer arbete för avstånd och kandidater. Detta är en räknegräns, ingen mätning av faktisk ljudprestanda.
4. **Spela en färdig plan.** Låt spelaren läsa rang och antal aktiva slag från en sammanhängande version av planen. Ändra aldrig ett redan köat anslag i efterhand. Behåll befintlig plan vid saknat sammanhang tills det går att byta sammanhängande. Mät väntetiden vid liveändring.
5. **Håll resultat reproducerbara.** Använd samma indata för vy, uppspelning och utskrift. Återanvänd frasens startvärde. Låt transportens musikaliska position styra eventuell variation. Grafisk uppdateringsfrekvens och ljudbuffertstorlek får inte ändra tonföljden.

### Vad som behöver bevaras

**Cycle och delning.** Räkna på källpositioner i den aktiva cykeln. En fras som återkommer i Chain kan börja på olika fas med Continue. Roteringsvalet får inte börja om godtyckligt. Två spår som spelar samma fras får inte skriva över varandras transponering eller beräkning.

**Filer och ångra.** Befintliga Fill-projekt ska spela som tidigare. Provkoden skriver inga projekt. Vid en framtida integration behövs versionshanterade fält för en ny metod och dess inställningar, med nuvarande ordning som standard. Kontrollera gamla filer, spara om, Duplicate, länkar, Cancel, Undo och Redo.

**Freeze och Print.** Ett fryst tidsläge kan ge andra klingande toner om tonart eller instrument senare ändras. Print lagrar kommande anslag i redigerbara rader. Prova fryst läge, sparad kopia och utskrift var för sig. Bevara Slice-val och separata intervall.

## 11. Prioritering och lyssningsprov

| Ordning | Nytta och kostnad | Beslut efter prov |
|---|---|---|
| **0 · Tajta anslag** | Säkerställ att jämförelsen går att lita på. Redan dokumenterade timingfall finns i 38a. | Kontrollera nuvarande Step Editor och två anslag inom samma tick innan en ny rytm döms efter gehör. |
| **1 · Förklaring** | Hög nytta, liten påverkan på ljudvägen. | Kan du förutse varför ett slag finns och vilket ljud det spelar? |
| **2 · Euclid** | Tydlig skillnad med få skrivna slag. Måttlig teknisk risk med Repeat. | Behåll bara om fler användbara alternativ uppstår med egna samplingar. |
| **3 · Accent och grannrörelse** | Två små försök för olika material. | Prova först Accent om trumchops dominerar. Bedöm stämda ljud separat. |
| **4 · Svar och motiv** | Hög möjlig musikalisk nytta. Kräver fas, beroenden och tydlig källa. | Gå vidare med ett källspår åt gången. |
| **5 · Valminne och harmoni** | Mer tillstånd, fler förklaringar. | Vänta tills ett hörbart behov kvarstår efter enklare variation. |

### Gör ett rättvist A/B-prov när en prototyp finns

1. Ta en egen kort hi-hat, två kontrasterande chops från samma instrument och en stämd baston. Börja med neutral nivå, 80 BPM, en takt, oförändrad Swing och avstängd Drift, Age, Timing, Mutation och annan variation. Jämför samma antal anslag med samma ljud.
2. Prova 01 med fyra extraslag, sedan 01, 05, 09, 13 med ett extraslag. Byt ordning på A och B mellan försöken. Låt gärna någon annan dölja vilket läge som hörs. Lyssna på både uppbyggnad, fullt läge och återgång under minst två hela förlopp.
3. Anteckna om grundrytmen känns igen, om svaret är användbart, om övergången stör och vilken version du skulle behålla. Tillåt *ingen skillnad*. Upprepa med egna chops och byt sedan till bas. Jämför en parameter i taget.
4. Slå till sist på önskad groove. Prova att förklara en vald rad och skriv ut fyra takter. Jämför vad du hör, vilka steg som skapades, deras källa och deras timing efter återöppning.

**Stoppvillkor.** Flyttade originalslag, oväntade källbyten, hörbara avbrott eller skillnad mellan förhandsvisning och utskrift behöver åtgärdas före utökning. Om den musikaliska fördelen är liten, behåll förklaringen och avstå ytterligare val.

## 12. Belägg och begränsningar

### Vad som har kontrollerats

- **Källkod.** Granskningen avser `7b58d684`, Preview 38a. Under `chipnomad_lib` finns `phrase_fill.inc`, `phrase_fill_scale.inc`, `phrase_pitch.h`, `phrase_evolve.h`, `phrase_memory.h`, `phrase_print.h`, `project.h`, `project_io.cpp`, `chipnomad_lib.cpp` och `playback.cpp`. Gränssnittet jämfördes med `tracker/src/touch_activity.inc` och användarguiden `docs/AMBR_EVOLVE.md`.
- **Riktiga kodvägar.** `tools/ambr_theory/probe.cpp` anropar planeringen för Fill och Scale direkt. Förutom alla 16-stegsmönster kontrollerades enstaka fall med 1 och 128 steg, Cycle 7, bruten markering, timingdata på en tom rad och okänd grundton. Ingen ljudfil renderades.
- **Fristående beräkning.** `model.js` och `check.js` prövar 8 256 kombinationer av längd och pulsantal från 1 till 128. De kontrollerar antal och avstånd i grundmönstret. Dessutom provades 381 mål med en källa och 5 065 oberoende kontroller av exakt placering på små nät. Det är ingen uttömmande genomgång av alla längre fraser.
- **Upprepa provet.** Kör `sh tools/ambr_theory/run.sh` i projektroten på Linux med g++ för C++17 och modern Node.js. Jämför med `tools/ambr_theory/results.txt`. Webbrapporten skapas med `python3 tools/ambr_theory/report.py studie.html` och Pandoc.

### Vad som återstår

Jämförelsen gäller stegens placering. Den omfattar ingen ljudrendering, bedömning av groove, installation, Androidemulator eller fysisk telefon. Resultaten för Scale avser kandidatlistor före spelning. Kommande kontroller behöver bland annat täcka varierande BPM, korta och långa samples, chops över tonområdet, transponering, övriga effekter, MIDI, offlineexport, åtta samtidiga spår och flera buffertstorlekar.

**Känd begränsning i 38a.** I ett tidigare isolerat Linuxprov kom det andra anslaget 10 ms sent när avståndet var 12,5 ms inom samma tick. Ett redan köat anslag kan också påverkas en gång efter Cancel. Se `TESTING.md` och `KNOWN_ISSUES.md`. Dessa observationer kommer från det tidigare projektarbetet och har inte mätts om här.

**Slutsats.** En kombination av fasta grundslag, förklarbara extraslag och ett minne för variation passar AMBR:s inriktning. Det musikaliska värdet och enkelheten återstår att visa med dina egna samplingar.

## 13. Teori och forskning

Länkarna nedan är underlag för begrepp och jämförelser. Prioriteringarna, algoritmen för skyddade slag och förslagen till skärmtexter är egna bedömningar för AMBR.

### Rytm och puls

- Godfried Toussaint, [The Euclidean Algorithm Generates Traditional Musical Rhythms](https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf), 2005. Jämn spridning av anslag, cykliska representationer och relationer till faktiskt förekommande rytmer. Liknande fördelning säger lite om framförande eller genretillhörighet.
- *Open Music Theory* om [takt och pulshierarki](https://viva.pressbooks.pub/openmusictheory/chapter/simple-meter-and-time-signatures/), [synkop och betoning](https://viva.pressbooks.pub/openmusictheory/chapter/other-rhythmic-essentials/), [asymmetriska grupper och polymetrik](https://viva.pressbooks.pub/openmusictheory/chapter/twentieth-century-rhythmic-techniques/) samt [metrisk dissonans](https://viva.pressbooks.pub/openmusictheory/chapter/metrical-dissonance/).
- Maria Witek med flera, [Syncopation, Body-Movement and Pleasure in Groove Music](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0094446), 2014. Resultat om synkopering, entropi och lyssnarbedömning i det studerade materialet.
- *Encyclopaedia Britannica*, [Hocket](https://www.britannica.com/art/hocket). Stämmor som delar på en musikalisk linje.

### Melodi och harmonik

- *Open Music Theory* om [melodi och frasering](https://viva.pressbooks.pub/openmusictheory/chapter/melody-and-phrasing/), [grann- och genomgångstoner samt borduntoner](https://viva.pressbooks.pub/openmusictheory/chapter/embellishing-tones/), [harmoni och frasslut](https://viva.pressbooks.pub/openmusictheory/chapter/intro-to-harmony/), [kontrapunkt](https://viva.pressbooks.pub/openmusictheory/chapter/first-species-counterpoint/) och [modal blandning](https://viva.pressbooks.pub/openmusictheory/chapter/modal-mixture/). Stilbundna principer behöver prövas på samplat material.

### Förväntan och minne

- David Huron, [Sweet Anticipation](https://mitpress.mit.edu/9780262582780/sweet-anticipation/), MIT Press. Förlagets översikt om musikalisk förväntan.
- Marcus Pearce och Geraint Wiggins, [Auditory Expectation](https://doi.org/10.1111/j.1756-8765.2012.01214.x), 2012. Marcus Pearce, [Statistical learning and probabilistic prediction in music cognition](https://doi.org/10.1111/nyas.13654), 2018. Artikelsammanfattningar och referensprojektet [IDyOM](https://github.com/mtpearce/idyom). Räkneexemplet i avsnitt 8 är en enkel separat beräkning av observerade övergångar.

## 14. Vad andra verktyg redan gör

### Fyra sätt att arbeta med euklidisk rytm

**Monome Norns** har en [dokumenterad funktion](https://monome.org/docs/norns/reference/lib/er/) med antal pulser, längd och rotation. [Källkoden](https://raw.githubusercontent.com/monome/norns/main/lua/lib/er.lua) gör den till en användbar referens för hur man separerar mönstret från ljudet.

**Ableton Live 12** beskriver i [MIDI Tools, avsnittet Euclidean](https://www.ableton.com/en/live-manual/12/midi-tools/) en generator med upp till fyra röster. För AMBR är lärdomen att ett mönster går att förhandsgranska och sedan bearbeta vidare som noter.

**Squarp Hapax** beskriver [Euclid i MIDI Effects](https://squarp.net/hapax/manual/modefx/), med fast ton eller inkommande toner. Verktyget skiljer rytmisk behandling från skalor och harmonisering. I AMBR ger det stöd för att hålla placering och ljudval separata.

**TidalCycles** visar hur ett booleskt rytmmönster kan [styra var andra händelser släpps fram](https://tidalcycles.org/docs/reference/conditions/). Motsvarande idé i AMBR vore att först pröva tillåtna positioner mot användarens skyddade material.

### Att känna igen något som återkommer

**Mutable Instruments Marbles** beskriver i [manualens avsnitt om Déjà Vu](https://pichenettes.github.io/mutable-instruments-documentation/modules/marbles/manual/) hur slumpval kan återanvändas tills en upprepning låses. För AMBR är den relevanta frågan hur mycket av ett svar som bör bevaras för att lyssnaren ska känna igen det nästa gång.

### Vad AMBR kan göra till sitt

En försvarbar ambition är att kunna följa **en enda skriven not hela vägen**. Se var den fick ett svar, vilket chop som lånades, hur minnet påverkade nästa varv och hur resultatet kan skrivas tillbaka till redigerbara steg. Det är den sammanhängande upplevelsen jag skulle prioritera.

Jämförelsen bygger på dokumentation och angiven offentlig källkod. Ingen konkurrerande hårdvara eller app har speltestats i förstudien. Urvalet ger exempel på redan etablerade idéer och saknar grund för anspråk på världsunika funktioner.
