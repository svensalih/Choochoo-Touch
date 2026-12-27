# Förstudie inför Preview 35 · Mutation

> Den här förstudien gjordes före implementationen. Se [guiden till Preview 35](AMBR_EVOLVE.md#mutation-35) för funktionen i appen.

[PDF och interaktiv modell för mobilen](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview35-study-zip/AMBR-Preview-35-Forstudie.zip) · [Testprotokoll](../TESTING.md#preview-35-study) · [Resultat](../tools/ambr_mutation_study/results.txt)

**Rekommendation på High.** Låt ett extraslag i taget byta ljud medan de andra ligger kvar. Börja med **Fill → Existing**. Behåll de skrivna slagen, placeringen, antalet extraslag vid målet och inställningarna för Ghost Notes. Låt Mutation vara av från början. Detta är ett fristående försök med [Preview 34](https://github.com/svensalih/Choochoo-Touch/tree/2d619f4c43998059b740023f89dab321c2aec34d) som grund. Appen och CCT 40 är oförändrade.

## En låt i praktiken

Låt en stadig kick ligga på T1. Lägg tre korta chops på T2. Kalla dem A, B och C. På steg 01, 05, 09 och 13 skriver du A, B, C och A. Samma fras får återkomma åtta gånger i Chain. Med fyra fjärdedelar och 16 steg tar en takt tre sekunder vid 80 BPM. Börja med Fill +4, Existing, Duration 4 Bars, Recovery Off och Ghost Notes av.

Så här blev **extraslagen** i försöket med frö 1. De fyra egna slagen låg kvar. Andra fraser kan ge en annan ljudföljd.

| Takt | 03 | 07 | 11 | 15 | Händelse |
|---|---|---|---|---|---|
| 1–4 | | | | | Fill bygger gradvis upp rytmen |
| 5–6 | B | C | A | B | Alla extraslag är på plats |
| 7–8 | **C** | C | A | B | 03 byter ljud |
| 9–10 | C | **A** | A | B | Chain börjar om. Bytet på 03 ligger kvar |
| 11–12 | C | A | **B** | B | 11 byter ljud |
| 13–14 | C | A | B | **C** | Alla fyra har fått en tur |
| 15–16 | **B** | A | B | C | 03 har återgått till sitt första lånade ljud |
| 21–22 | B | C | A | B | Hela utgångsvariationen hörs igen i detta fall |

När en variation passar en övergång är målet att du ska kunna trycka **Freeze → Save as Phrase** och få just den variationen som en egen redigerbar fras på den aktuella platsen i Chain. Freeze gäller ett ögonblick. Ett förlopp över flera takter behöver resamplas om du vill fånga hela rörelsen som ljud.

### Prova på telefonen

Packa upp ZIP-filen och öppna **AMBR-Preview-35-Mutation.html** i en webbläsare med JavaScript. Provet börjar vid takt 5. Tryck Nästa två gånger. Jämför Existing och Mutation på samma takt. Ett streck och ↻ markerar bytet. Tryck på ett extraslag för att se var det började. Välj gärna tre egna korta WAV-filer, högst 2 MB per fil. De stannar lokalt. Ingen testlåt medföljer.

**Lyssna** spelar åtta takter. Freeze i modellen startar om aktuell takt och upprepar den. Övriga inställningsändringar stoppar provet. Ghost Notes ger 25 % i modellen. Prova två ljud och sedan ett. Bedöm om ljudbytena känns avsiktliga och om det går för lång tid mellan dem. Modellen demonstrerar 16 steg efter uppbyggnaden med lika grundvolym, ett instrument och hela frasen markerad. Webbläsarens spelare kortar föregående ljud vid nästa anslag med en kort uttoning.

## Förslag till appens reglage

Använd en tryckbar textrad **Mutation Off** i detaljerna för Existing när minst ett extraslag kan byta ljud. När den öppnas får reglagen ta över detaljytan och dela Evolve-utkastets förhandslyssning, Apply, Cancel och Bypass. Undvik en permanent rad i Phrase. Behåll ett sätt att stänga av ett tidigare sparat val även om nya noter gör det overksamt.

| Reglage | Prova först | Innebörd |
|---|---|---|
| Amount | 1 av 4 | Antal valbara extraslag som står på tur samtidigt. 1 av 4 motsvarar 25 %. Antal gör även 1 av 3 entydigt. |
| Every | 2 Bars | Tid mellan byten, mätt i takter då just frasen är aktiv på spåret. Prova 1, 2, 4 eller 8 takter. |
| Return | 50 % | Hur ofta ett förändrat slag hittar hem. Hem är det ljud som Existing ursprungligen valde för just detta steg. |

**Return behöver en förklaring.** Procenten i modellen är en regelbunden andel av tillfällena då slaget befinner sig borta. Ett slag som precis kommit hem ska lämna hemmet nästa gång. Vid 100 % går det därför hem varannan egen tur. Vid 50 % går det hem en av tre, vid 25 % en av fem. Vid 0 % går det runt bland övriga ljud. Den korta hjälpraden i modellen visar frekvensen. Testa om direkttext som **Every 3rd turn** är lättare att förstå. Första återgångens placering kan variera med fröet.

Finns endast två tillåtna ljud för en lucka får dessa turas om. Annars kan ett första byte med Return 0 % låsa rytmen. Dölj Return om alla valbara luckor har just två möjliga ljud. Med bara ett ljud lämnas luckan åt Existing. Vid blandade förutsättningar påverkar Return bara luckor med minst tre ljud.

**Recovery** styr antalet hörbara extraslag. **Return** styr deras ljudval. I försöket fortsätter tiden även när ett extraslag tillfälligt är tyst. Det gör att valet finns kvar nästa gång slaget hörs. Under en uppgång och återgång på fyra takter vardera var 8 av 32 bytesögonblick på en tyst plats vid Every 2 Bars. Börja därför lyssning med Recovery Off. Bevara användarens eget Recovery-värde.

## Jämförelse av idéerna

1. **Nytt frö för Existing vid varje intervall.** Enkelt men svårstyrt. Med fyra extraslag och tre ljud ändrades i genomsnitt 2,028 ljud per intervall. Vid 724 av 4 096 försök ändrades inget. Vid 505 ändrades alla fyra. Det kan dessutom påverka andra parametrar som delar fröet om frasens eget frö byts.
2. **Oberoende val för varje lucka.** Föregående byten kan leva kvar. I vårt tvåljudsprov gav 15 996 av 40 960 intervall inget byte. Med tre ljud fick alla fyra extraslagen samma ljud 798 gånger. En sällsynt accent kan då ta över.
3. **Gemensam rotationsriktning och en turordning.** Rekommenderat försök. Med samma ljudgrupp ordnas alternativen i samma riktning från varje stegs utgångsljud. Stegen står på tur i radordning. I motsvarande två-, tre- och fyrljudsprov uteblev inget byte och de fyra fick aldrig alla samma ljud. Detta gäller de testade rytmerna. Olika källgrupper, transponering och närbesläktade samplingar kan ge ett annat hörbart resultat. Följden är repeterbar och kan bli för regelbunden. Det är en musikalisk avvägning att lyssna på.
4. **Vila och nya slag samtidigt.** Den [äldre planen](../ROADMAP.md) innehåller också en mer ingripande Mutation där egna noter kan vila. I Preview 34 ger Fill noll vilande egna slag även när Activity 50 % annars hade tystat två av fyra. Samtidiga vilor kräver ett eget beslut om Protect, avsiktliga pauser, källnoter, Memory, Interaction och vilka slag som får ersättas. Behåll idén för en separat bedömning. Ingen befintlig funktion tas bort.

Proven för alternativ 2 och 3 omfattar 128 frön, fem Return-värden och 64 intervall per ljudantal i den visade typen av rytm. Det är jämförelser av ljudidentiteter. De mäter varken upplevd musikalisk kvalitet eller garanterad hörbar skillnad.

## Teknisk väg till en eventuell Preview 35

- **Förbered källorna.** Utgå från [Fill-planen](../chipnomad_lib/phrase_fill.inc) i redigeringskön. Behåll rang och basval. Beräkna tillåtna, distinkta alternativ för varje valbar lucka. Ta med samma instrument och not eller effektiva chop som ljudidentitet. Behåll närmaste användbara källrad för varje alternativ och kopiera dess styrka och Slice med ordinarie resolve. Respektera mask, Cycle, ogiltiga rader och spärren för ärvt instrument, volym och Slice. Skrivna steg påverkas aldrig. Protect av egna anslag hindrar inte automatiskt att deras ljud lånas, precis som i Fill.
- **Låt klockan sköta historiken.** [EvolveMemory](../chipnomad_lib/chipnomad_lib.cpp) räknar per spår och fras. Kör med den nominella anslagstiden från atAttack och tillämpa timeAt för Freeze. Använd samma fråga vid tidig kontroll och senare utlösning. Beräkna antalet intervall efter första uppbyggnaden med heltalsdivision av aktiva tick, 96 per fyrslagstakt. Vid t ≤ Duration gäller Existing. Nästa byte sker först ett helt Every senare. Med N valbara steg och H byten per tillfälle fördelas H × intervall i turordning på N positioner. Slå upp ljudet från stegets tur, frö och Return. Samma fråga ger samma svar oavsett blockstorlek eller antal förfrågningar.
- **Tid, Loop och Cycle.** Ett varv genom en 5-stegscykel räknas inte som en takt. Ett byte kan hamna mitt i en längre fras. När en annan fras spelar vilar klockan för den första. Spår som spelar samma fras lika länge får samma val. Vid skilda aktiva tider kan de skilja sig. Stop följt av Play återställer ofrysta klockor. Bypass ska jämföra med originalet medan klockan löper. Att ändra Every eller Amount mitt i ett långt förlopp kan räkna om tidigare val. Prova om en omstart vid nästa takt behövs innan det beteendet fastställs.
- **Minnesgräns.** [Modellen](../tools/ambr_mutation_study/mutation.h) gör uppslag utan växande historik eller extra PCM. Donatorer lagras som ett byte per källindex. Med 128 steg är antalet källor gånger antalet luckor högst 4 096. Värdprovet gav 544 byte metadata utöver Fill och 3 969 källindex i ett tätt fall. Det är logisk storlek, inte uppmätt Androidminne. Undvik att lägga maxstorlek i samtliga 1 024 fraser i den aktiva banken och de tre projektköplatserna. Bara listorna skulle då ta 16 MiB. Förbered kompakt oföränderlig lagring för använda fraser och låt producenten sköta livstid. Flytta aldrig provets vektorallokering till ljudtråden.
- **Memory och Healing.** Låt liveFill använda samma tidiga retur som i dag. De lånade slagen ska inte förbruka minne för den skrivna källan. Det hindrar inte att de hörs eller påverkar en lyssnande Interaction-länk. Kontrollera Age för vald chop, ärvda FX och pågående röster separat.
- **Sparande.** [renderFrozenPhrase](../chipnomad_lib/phrase_evolve.h) återskapar i dag Existing. På 32 frysta tidpunkter skilde det 80 av 128 källor från försöket, väntat i en app som saknar Mutation. Låt Freeze, Save as Phrase, export och live använda samma uppslag. I försöket ersattes extraslagen i kopian före sparning. Källorna och styrkan gick att läsa tillbaka. En fryst kopia gäller samma underlag. Senare ändrat sample, källnoter eller delad fras kan påverka resultatet.
- **Formatförslag.** Om funktionen godkänns, välj ett nytt format, förslagsvis CCT 41 om ledigt, endast när Mutation behövs. Spara antal, intervall och återgång samt versionsbestäm valregeln. Återanvänd frö och frozenTick. Äldre projekt får Mutation av. Behåll CCT 40 för vanlig Existing och CCT 39 för vanlig Repeat. Prova blandade projekt, ogiltiga värden, nedväxling och Undo.

## Villkor inför integration

Verifiera hela kedjan med den riktiga ljudtråden, olika blockstorlekar, gemensamma fraser, Cycle Continue, Drift, Swing, långa ljud, tidiga slag, förändrade inställningar under uppspelning, Bypass, Cancel, Freeze, Undo och export. Lyssna särskilt efter kapade ljud, hörbar obalans och om en sällsynt accent återkommer för ofta. Mät svarstid och minnesanvändning på telefon. Förstudien har inga resultat för ljudlatens eller användbarhet på en fysisk Androidtelefon.
