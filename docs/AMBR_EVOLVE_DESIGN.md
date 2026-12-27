# Så kan Evolve förklara ett slag

**Gemensam förstudie för AMBR · Preview 38a · High**

**Rekommendation.** Behåll Evolve som en sammanhållen del av Phrase. Låt ett tryck på *Steps* i den befintliga förloppsraden visa vilka extraslag Fill planerar. Tryck på ett steg för att se varifrån ljudet kommer och varför det hamnar där. Det ska gå att stänga förklaringen och fortsätta exakt där du var.

<!--STEPS-->

### Fyra frågor som hör ihop

| Fråga | Vad du behöver kunna se |
|---|---|
| **Rhythm** · Varför här? | Ett tomt steg valdes i en stor lucka. Det kommer som nummer ett av fyra extraslag. |
| **Sound** · Vilket ljud? | Existing lånar Chop 2 från rad 05. Ghost Notes ger det 40 % av källans nivå. |
| **Melody** · Varför den tonen? | På ett stämt ljud kan Scale föreslå G2 från A2 i a-moll. Avståndet är två halvtoner nedåt. |
| **Memory** · Vad ändrades? | Mutation kan byta vilken källa som används. Dagens Memory påverkar i stället anslagsstyrkan hos valda skrivna slag. Visa bara den mekanism som gäller. |

Dessa frågor är ett sätt att ordna designen och koden. **Fyra nya flikar skulle göra det svårare att följa en enskild not.** En trumchop behöver sällan en utläggning om tonart. På en bas kan just tonarten vara det viktigaste.

### Vad som är klart

Förstudien jämför gränssnitt, beskriver hur informationen kan tas fram och provar den mot AMBR:s befintliga C++-kod. Den medföljande webbskissen visar fem exempel vid tre tidpunkter. Inga ljud spelas. Appen, projektformatet och versionen är oförändrade.

### Föreslagen ordning

Slutför först telefonkontrollen av 38a. Börja sedan med en läsbar förklaring av befintlig Fill. Prova euklidisk rytm när det finns ett begripligt sätt att visa skillnaden. Vänta med nytt minne och samspel mellan spår tills det går att följa en förändring inom en enda fras.

## 1. Följ rad 03 i en loop

Säg att du har fyra korta trumljud från samma sampling. I Phrase ligger Chop 1 på rad 01, Chop 2 på 05, Chop 3 på 09 och Chop 4 på 13. Du vill behålla det du redan har spelat in och provar fyra extraslag.

**Uppmätt exempel.** Den befintliga Fill-planen väljer i turordning 03, 11, 07 och 15. Det första extraslaget ligger mellan två skrivna ljud. Vid halva uppbyggnaden är 03 och 11 aktiva. Först senare tillkommer 07 och 15. Turordningen beskriver hur mönstret växer. När alla fyra är aktiva spelas de i frasens vanliga tidsordning.

| Val i provet | Vad rad 03 får | Kort förklaring |
|---|---|---|
| Repeat vid målet | Chop 1 | Föregående användbara slag är 01. |
| Existing vid målet | Chop 2 | Ett annat skrivet ljud lånas från 05. |
| Existing ett varv senare | Chop 4 | Mutation byter givare till 13. Placeringen är kvar. |
| Scale i ett separat basprov | G2 | Grundton A2, a-moll, Near, −200 cent. |
| Tom rad med timing | Inget extraslag | Radens egna +1 tick skyddas. Nästa tomma rad saknar källa. |
| Bas utan Root Note | Ingen absolut ton | Scale saknar underlag för tonhöjden. |

Alla exempel har 16 steg, hastighet 100 %, volym 100 på de fyra skrivna slagen och fyra begärda extraslag. Ghost Notes är satt till exakt 40 % i provet. Den interna radvolymen blir 40. Det beskriver nivån före andra led i ljudkedjan.

### Hur ska jag läsa det?

En tom lucka kan ha **två olika källor att hålla isär**. Rad 01 gör 03 möjlig. Rad 05 kan ändå leverera ljudet. Därför ska kolumnen *From* visa 05 när Existing använder Chop 2. Den som bara ser ett källnummer ska kunna trycka sig tillbaka med *‹ Fill* utan att någonting skrivs in i frasen.

Vid Mutation är det extra viktigt att visa tidpunkten. Rad 03 kan få olika svar på två varv. Att lyssna på det senaste anslaget och att granska planens aktuella val är två olika uppgifter.

## 2. Välj den kortaste vägen som behåller sammanhanget

### Jämförelse av fyra möjliga lösningar

Bedömningen avser en redan öppen Fill-panel. Antalet tryck bygger på skisserade vägar. Det är ingen mätning av hur snabbt en van användare arbetar.

| Lösning | Till vald rad | Vad den kostar |
|---|---|---|
| Ändra vanliga Phrase-celler | 1 tryck från synlig rad i Phrase | Mycket tydligt på plats. Konkurrerar med notinmatning, provlyssning, radering, markering och Step Editor. |
| Fyra huvudflikar i Evolve | Minst 2 tryck med rätt flik | Kräver att du vet om svaret finns under Sound eller Memory innan du kan fråga. Tar permanent höjd. |
| Alltid visa ett litet rutnät | 1 tryck på synlig rad | Snabbt för korta loopar. Gör reglagen trängre och skalar illa till 128 steg. |
| **Steps via förloppet** | **1 för översikt, 2 för synlig rad** | Behåller alla gester och lånar panelen vid behov. Kräver tydlig ledtråd och rullning till avlägsna steg. |

### Från en tom Evolve till en förklaring

1. I Phrase väljer du din fras eller markerar ett område. Öppna *Menu → Evolve → + Parameter → + Activity*. Ett enda lämpligt ljud kan redan öppna Fill direkt. Med flera ljud väljer du *Fill*.
2. Välj *Repeat*, *Existing* eller *Scale* precis som nu. Tryck på namnet för att visa inställningar. Dra på värdet för att ändra mängden.
3. I föreslagen design syns *Steps ›* i den ordinarie förloppsraden när Fill-detaljen är öppen. Tryck för att läsa av stegen. Första gången väljs första aktiva extraslaget, annars den första användbara förklaringen.
4. Tryck på valfri rad. Den ligger kvar under fingret även om uppspelningen går vidare. *‹ Fill* återför dig till samma inställningar. Inget extra OK behövs.

**Avgränsning.** Första skissen är en läsvy. Ingen inspelning, ny not, kopiering, Freeze eller Print får startas genom att du granskar en rad. Apply och Cancel fortsätter att tillhöra hela Evolve-utkastet.

## 3. En skärm med plats för fingret

### Hur mycket ryms?

I dagens `EvolvePanel` finns högst 15 åtgärdsrader. `append` ignorerar nya rader när listan är full. `layoutEvolve` kan därför avstå från Info och Print när det är trångt. `Surface::y` fördelar cirka 95 % av höjden jämnt. En extra permanent rad skulle kunna dölja en funktion eller göra alla träffytor lägre.

Följande är en beräkning på tillgänglig höjd i dp, efter eventuella systemfält. Förslaget reserverar sex rader för retur och läge, rubrik, två förklaringsrader, en sammanfattning samt transport. Resterande yta tillhör listan. Vid behov kan rubrik och sammanfattning slås ihop.

| Höjd | 15 lika rader i dag | Föreslagen synlig lista |
|---|---|---|
| 568 dp | cirka 36 dp per rad | 5 steg à minst 48 dp |
| 640 dp | cirka 41 dp per rad | 6 steg à minst 48 dp |
| 720 dp | cirka 46 dp per rad | 8 steg à minst 48 dp |
| 800 dp | cirka 51 dp per rad | 9 steg à minst 48 dp |

### Pekregler och läsbarhet

- Använd samma amberfärger, stegsiffror och fyrgrupper som i Phrase. En understrykning markerar vald rad. `+` betyder extra. *Own* är skrivet. En punkt betyder paus. Ett eventuellt spelhuvud ska ha en egen symbol.
- En hel rad är en tryckyta. Lodrätt drag rullar listan. När rullningen väl börjat ska ett lyft aldrig välja en rad. Ingen långtrycksmeny eller dubbeltrycksfunktion behövs i läsvyn.
- Behåll valt steg och rulläge när status ändras. Visa upp till tre siffror för rad och chop, inklusive 128. När en rad ligger utanför Cycle, visa det utan att dölja den skrivna noten.
- Återanvänd *Progress* som ingång i vanlig Fill. Respektera hjälptext för Mutation och Scale. Vid platsbrist går deras förklaring först. *Steps* ska då alltid kunna nås efter återgång till den vanliga Fill-detaljen.
- Behåll transporten i appen. Webbskissen visar ett utsnitt. Provet av CSS-pixlar säger inget säkert om fysisk pekprecision i SDL på telefon.

## 4. En gemensam modell för fyra frågor

### Vilket lager äger svaret?

| Område | Befintlig uppgift | Beslut för nästa försök |
|---|---|---|
| **Rhythm** | Activity använder antingen Thin och Build för skrivna slag eller Fill för luckor. Timing och Swing påverkar tid. Cycle avgör källsteget. | Behåll dagens rangordning. Visa steg, prioritet och aktiv mängd separat. Ett framtida rytmval hör till placering av extraslag. |
| **Sound** | Repeat utgår från en tidigare källa. Existing fördelar tillåtna skrivna ljud. Sample Start kan ändra utsnitt. | Visa vald givare och ljudidentitet. Behåll skillnaden mellan chopval, förflyttning i ett ljud och byte av instrument. |
| **Melody** | Scale bygger extraslag från en källa och ett intervall. Pitch kan förändra befintliga noter. | Visa beräknad ton bara när grunden är känd. Vid Relative visas ett intervall. Ett chopnummer betecknar ett utsnitt. |
| **Memory** | Memory och Healing påverkar styrkan utifrån spelade och uteblivna möjligheter. Mutation väljer nya ljud eller intervall enligt sitt förlopp. | Skilj på återhämtning och ljudbyte. Håll instrumentets Age och påverkan från andra spår åtskilda från båda. |

**De fyra frågorna beskriver information.** De ska inte kopplas som fyra effektsteg som automatiskt bearbetar samma slag. I `attack` hanteras en genererad Fill-rad särskilt. Ett vanligt extraslag använder sitt redan lösta värde. Scale-intervallet går vidare som en färdig tonhöjdsändring. Vald källrads levande Memory, Pitch och Sample Start får inte slentrianmässigt beräknas en gång till på kopian.

### Två identiteter och ett klockslag

- **Källposition.** I en Cycle kan samma lagrade rad återkomma flera gånger. Planen avser denna rad. `liveStep` och `livePosition` skiljer källsteg från positionen före mappning.
- **Förekomst.** Ett spår, en Song-rad och en Chain-position ger en viss förekomst av frasen. Samma fras kan ha olika transponering på två ställen.
- **Tid.** Spår och fras har eget förlopp. Läs exakt antal ticks. Visad procent är avrundad. En rad som planeras nu kan ha spelats med ett tidigare värde.

## 5. Visa rätt förklaring utan att påverka ljudet

### Vad betyder uppgiften på skärmen?

| Läge | Underlag och vad vyn lovar |
|---|---|
| *Target* | Visa första fulla läget vid `evolveRise(e)` med valt sammanhang. Använd när uppspelningen står still eller spåret spelar en annan fras. Det är en prognos. |
| *Plan now* | Använd det aktuella spårets publicerade tid endast när fras och sammanhang stämmer. Det är ett beräknat val om steget skulle utvärderas vid den tidpunkten. |
| *Frozen* | Använd sparad `frozenTick`. Visa samma plan även när transporten stannat. Tonart och instrument måste fortfarande stämma med beräkningen. |
| *Bypass* | Inga aktiva extraslag. Låt det finnas en läsbar förklaring till att den skrivna frasen hörs. |
| *Updating* | Ett nytt utkast väntar på ljudsidan eller sammanhanget är osäkert. Visa utkastets mål märkt *Target* eller vänta med resultatet. |

Prioritetsordningen är ogiltigt sammanhang, Bypass, Frozen, bekräftad aktuell plan och i övriga fall Target. En rad som saknar grundton eller ligger utanför Cycle ska få den mest specifika kända orsaken.

**Undvik formuleringen “nyss spelat”.** `EvolveReading` har bland annat tid, procent, senast rapporterad Memory-nivå och utsnitt. `PlaybackTrackState` har `liveFill` och `filledRow`. Dessa räcker inte för att säkert veta vilken av två likadana givarrader som valdes vid varje tidigare anslag. Dessutom använder `atAttack` framförhållning. En korrekt plan är inte ett kvitto på att ett ljud hördes.

### Enkelt första steg

Börja med *Target* och *Frozen* där uppgiften kan beräknas entydigt. För ett pågående förlopp får den ordinarie förloppsraden fortsätta visa tid. Visa *Plan now* först när rätt utkast kan kopplas till ljudstatusen. Webbskissens tidpunkter är kända i förväg.

### Om man senare behöver verklig händelsehistorik

Koppla i så fall källrad och versionsnummer till beslutet som följer anslaget genom kön. Publicera ett litet, fast fält per spår först vid genomfört anslag. Ett förberett anslag som avbryts får aldrig visas som spelat. Förväntad nytta behöver prövas innan något läggs till på ljudtråden.

## 6. Tekniskt vägval och kontroll mot befintlig kod

### Varför en kopia av rätt plan spelar roll

I `touch::Batch::prepareEvolve` skapar redigeraren både `repeatPlan` och en bredare `fillPlan`. Den senare förbereder alternativ för samtliga luckor så att reglagen kan visa hur många val som är möjliga. I uppspelningen använder `Plan::prepareFor` däremot begärt antal extraslag när Mutation är aktiv. Antalet och ordningen på besöken påverkar vilken källa som gäller.

Jag provade tre sätt att svara på frågan om varifrån Existing hämtar ett ljud. Underlaget är 670 aktiva extraslag i ett avgränsat exempel med Mutation. Samma slag kan förekomma i flera mätpunkter.

| Sätt att hämta källrad | Avvikelser från motorns plan |
|---|---:|
| Visa Repeat-källan för varje slag | 665 av 670 |
| Fråga redigerarens plan med alla alternativ direkt | 90 av 670 |
| Beräkna samma begränsade plan från aktuellt utkast | **0 av 670** |

**Detta är en risk för en framtida förklaringsvy.** Nuvarande editor använder den bredare listan för andra ändamål. Testet ger inget belägg för att uppspelningen väljer fel ljud.

### Föreslagen arbetsdelning

1. **Ta en sammanhängande ögonblicksbild** på gränssnittssidan. Läs projektets redigeringsversion, fras, valt spår, position i Song och Chain, transponering, tonart, skala, källornas identitet och `Batch::evolveValues(true)`.
2. **Bygg vid ändring.** Använd `Plan::prepareFor` en gång för det aktuella utkastet på gränssnittssidan. Vid Scale behövs även `ScalePlan::build` med rätt `ScaleContext`. Vid samma inställningar och ny tid återanvänds planen.
3. **Läs raden.** Använd `active`, `rank`, `sourceAt` och `resolve` för aktuellt läge. Scale har egna rangnummer och `interval`. Hämta nivå och tonförskjutning från det lösta resultatet. Identifiera orsaken till en paus med samma behörighetsregler som motorn.
4. **Rita utan att skriva.** Spara markerad rad och rulläge i panelens lokala tillstånd. Skicka inga projektkommandon, ljudhändelser eller Undo-poster när användaren läser. Bygg aldrig listor med ljuddata för vyn.

## 7. Ett kontrakt som kan växa

### Vad en rad behöver innehålla

Förslaget är ett tillfälligt läsresultat för en fras. Skapa bara det som behövs för synliga rader och vald förklaring. Inga nya fält krävs i projektfilen för den första läsvyn.

| Fält i läsresultatet | Användning |
|---|---|
| Sammanhang och tid | Spår, fras, källsteg, förekomst, planversion, tick och läge. Förhindrar att T1:s uppgifter hamnar på T2. |
| Beslut | Skrivet, aktivt extra, väntande, paus, spärrat eller utanför urvalet. Separat orsakskod utan färdig text från motorn. |
| Placering | Prioritet, aktiv mängd och nåbart mål. Visa begärt mål separat när alla extraslag inte kan skapas. |
| Ljud | Föregående ankare och vald givare som olika fält, instrument, Slice-val där det finns och beslutad nivå. |
| Ton och tid | Relativt intervall i cent, eventuell känd ton, rörelse och aktuellt förändringssteg. Okänt värde visas som okänt. |

**Gränser.** Motorn använder nollbaserade index men vissa fält som `from` är redan ettbaserade med noll för saknad givare. Konvertera exakt en gång vid presentation. Vid aktiv Cycle ska radnummer avse källraden och eventuell position i den längre frasen namnges separat. Kontrollera 01 och 128 särskilt.

### Bevara arbetsflödet och filerna

- **Tillbaka och Cancel.** Tillbaka från Steps ändrar bara vyn. Cancel i Evolve återtar förhandsändringar enligt dagens arbetsflöde. Ett redan köat anslag kan fortfarande höras en gång.
- **Apply och länkning.** Bekräfta inställningarna på frasen. Om samma fras används flera gånger delar förekomsterna dess inställningar. Tiden för spåren kan skilja sig.
- **Freeze och Save as Phrase.** Frys utvecklingens läge. En kopia via Save as Phrase använder den frysta beräkningen i vald förekomst. Den är fortfarande beroende av sina instrument.
- **Print to Phrase.** Fånga kommande 1, 2, 4 eller 8 takter från valt spår. Kontrollera att förklaringen inte utlovar en inspelning av hela ljudkedjan. Drift, Interaction, Age och mixerbehandling har egna roller.

Inspektion ska ge oförändrad fil och inga nya beroenden i appen. Om ett nytt sparat rytmval senare tillkommer behövs en separat formatgranskning. Äldre projekt måste behålla nuvarande rangordning.

## 8. Hur fler musikaliska funktioner kan få plats

### Rhythm · nytt val under Fill

Låt en framtida rytmprototyp jämföra dagens val med *Euclid* under Fill. Förbered slutmålet en gång. Använd en stabil ordning när extraslag läggs till och omvänd ordning vid återgång. Om skrivna slag kräver anpassning, visa *Adapted*. Placeringen ska kunna förklaras redan innan lyssnaren provar ett nytt ljud.

Börja med Repeat i en hel aktiv cykel. Existing väljer ljud i prioritetsordning. En ny rytm behöver därför bestämma rangen **före** fördelningen av givare. Scale kan dessutom förlora kandidater på grund av stämning, urval, chop eller omfång. En ny algoritm måste då rangordna spelbara luckor i det aktuella sammanhanget.

### Sound och Melody · behåll det enkla valet

Spara de tre befintliga valen *Repeat*, *Existing* och *Scale*. De är snabba att jämföra. Att införa två oberoende reglage för källa och melodi redan nu skulle ge kombinationer utan tydlig innebörd, exempelvis ett okänt trumchop som automatiskt ska följa ett ackord.

Pröva senare en funktion för grann- och genomgångstoner i Scale med två säkra skrivna ankare. Där kan *A2 → B2 → C3* förklaras med en ledande rörelse mot nästa skrivna ton. Om ett lämpligt ankare saknas används dagens val. En känd tonart hos en längre ljudfil räcker inte för att fastställa toner i varje chop.

### Memory · låt förändringarna få ett begripligt ursprung

Visa först vad som faktiskt orsakar skillnaden. Vid ett ljudbyte är det *Mutation*. Vid en återhämtande skriven not är det *Memory* eller *Healing*. Vid ändrad klang kan inställningen finnas under *Age* i instrumentet. Lägg inte till ett generellt värde som blandar dessa.

För ett senare prov kan nyligen använda svar tillfälligt få lägre prioritet. En sådan regel ska kunna frysas, återställas och återges deterministiskt. Registrera aldrig ett val som använt bara för att vyn frågade efter det. Vid svar mellan spår bör första försöket ha en tydlig riktning och en dokumenterad tidsreferens.

**Invänta lyssningsprov.** Ingen av dessa utvidgningar är implementerad. Deras värde behöver bedömas separat mot dagens enklare val.

## 9. Verifiering, risker och nästa beslut

### Genomfört i förstudien

Den fristående C++-körningen använde projektets `touch::Batch`, `evolveFill::Plan` och `ScalePlan`. Fem exempel × åtta mål från +1 till +8 × 21 tidpunkter från 0 till 480 ticks × 16 steg gav **13 440 jämförelser av rader**. Beräkningarna använde samma produktionskod på båda sidor för att kontrollera hur planerna matas med data. Provet visar att läsmetoden hämtar samma beslut. Det säger inget om huruvida alla musikaliska beslut är riktiga.

- Förekomst, not, instrument, radvolym och tonintervall stämde för testade beslut. Bypass lämnade inga genererade extraslag.
- Vid 2 680 aktiva extraslag höll fryst tid kvar not, volym och intervall när den yttre klockan flyttades fram 113 ticks. Telefonens Freeze-gest och filhantering återstår att prova.
- De 240 raderna i webbskissen är ett urval ur provet med +4, en takts Duration och Recovery av. 48, 96 och 192 ticks motsvarar halv uppbyggnad, första mål och ett varv senare i detta exempel. Mutation använder en ändring varje takt vid Existing och Scale.
- Inga ändringar av appen. Ingen ny APK, ljudrendering, Androidemulator eller fysisk telefon har använts.

### Beslut innan implementation

1. **Kontrollera 38a.** Repetera telefonprovet för redigering och utskrift. Det finns ett tidigare Linuxfall där andra slaget kom 10 ms sent vid 12,5 ms mellan anslag på samma spår. Bedöm detta separat från valet av extraslag.
2. **Prova skissen på egna villkor.** Hittar du källan till rad 03 utan en manual? Ser du varför rad 03 ibland är tom? Kan du återvända utan att fundera på om något sparas? Om svaret är nej ska texten eller placeringen ändras först.
3. **Möjligt nästa uppdrag på High.** Implementera enbart läsning av *Target* och *Frozen* i Fill. Jämför samma projekt med vyn öppen och stängd. Kontrollera orörda filer, ljudkö, Undo, gestkonflikter, transponering, Cycle 7, 128 steg, länkade fraser och svaga Androidtelefoner.
4. **Därefter Extra High vid ändrad ljudlogik.** Testa en aktuell plan efter synkronisering eller en euklidisk prototyp i ett eget uppdrag. Välj en förändring i taget och jämför med dagens arbetssätt.

## 10. Underlag för fortsatt arbete

### Granskad kod

Underlaget är appkoden i `7b58d684` samt den föregående musikteoretiska förstudien i `da423887`. Sökvägarna är relativa till projektets rot.

| Fråga | Kod och dokument |
|---|---|
| Var får informationen plats? | `tracker/src/touch_panel.h` och `touch_batch.inc`, särskilt `EvolvePanel`, `layoutEvolve`, `evolveHit` och `evolveTap`. |
| Vad visar redigeraren? | `tracker/src/touch_activity.inc`, `touch_batch.h` och `touch_evolve_view.h`. Scale-status söker idag rang 1. Markeringar i Phrase visar bland annat vila och förändring. |
| Hur väljs ljudet? | `chipnomad_lib/phrase_fill.inc`, `phrase_fill_scale.inc` och `phrase_evolve.h`. Se `prepareFor`, `chooseExisting`, `sourceAt`, `resolve` och `renderFrozenPhrase`. |
| Vad spelas och när? | `chipnomad_lib/chipnomad_lib.cpp` och dess huvudfil, `playback.cpp` och `playback.h`. Se `atAttack`, `playbackFill`, `attack`, `liveFill` och `EvolveReading`. |
| Vad bevaras? | `chipnomad_lib/project.h`, `phrase_memory.h`, `phrase_print.h` samt `tracker/src/touch_evolve_save.h`. |
| Bakgrund | `docs/AMBR_EVOLVE.md`, `docs/AMBR_MUSIC_THEORY.md`, `ARCHITECTURE.md`, `TESTING.md` och `KNOWN_ISSUES.md`. |

### Återskapa provet

På Linux med g++ för C++17, Python 3 och Pandoc kan följande köras från projektets rot. Webbläsarkontrollen använder även Playwright, Chromium och PyMuPDF.

1. `sh tools/ambr_evolve_design/run.sh` bygger en fristående körning och jämför både fall och sammanfattning med de sparade referenserna.
2. `python3 tools/ambr_evolve_design/report.py studie.html` sammanställer den fristående rapporten med inbyggda data. Den kan användas utan nätverk.
3. `python3 tools/ambr_evolve_design/verify.py studie.html` kontrollerar gränssnittet och skapar en statisk PDF med samma beslut och testresultat.

**Avsiktlig gräns.** Denna studie förbereder ett beslut om en liten förbättring i Fill. Det finns inget godkännande av en ny rytmalgoritm, ändrad minnesfunktion eller ombyggnad av Phrase i detta steg.
