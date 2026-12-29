<a id="pattern-50"></a>

# Preview 50 · Human i Autofill

**Låt kicken ligga still och variera de nya hi-hatslagen.** Human lägger till små individuella skillnader i tid och anslagsstyrka medan du provar rytmer. Samma förslag återkommer varje varv. Efter Apply kan du redigera varje not i Phrase.

1. Använd en fras med 16 steg, Cycle av och 80 BPM. Låt en kick på T1 markera 01, 05, 09 och 13. På T2 lägger du en kort hi-hat på 01 med Volume 100. Använd olika fraser på spåren. Tryck Play.
2. Dra över radnumren i Phrase på T2 och välj **All → Autofill → Pattern → Euclidean**. Sätt Hits till 8, Grid till 1/16 och Shift till 0. Du kan också välja en namngiven figur i Pattern.
3. Välj **Accent → Beat** med Amount 50 %. Gå tillbaka med rubriken upptill. Öppna **Groove → Human** på raden med Original. Human är av tills du öppnar det. Vid första trycket får du Take 1 med Amount 50 %.
4. **Soft only** väljer de nya slag som Accent har sänkt. I exemplet är det 03, 07, 11 och 15. Om det saknas svaga slag vid första trycket väljs **All new**. Din egen 01 är alltid skyddad. Tryck på ett nytt slag för att växla mellan paus X och ton.
5. Dra **Amount** eller tryck, skriv procent och välj Set. Vid 0 % är Human av. Prova 100 % om variationen känns för liten. **Shuffle** ger ett nytt förslag. **Previous** går ett förslag bakåt med aktuellt Amount och urval. Det fungerar även flera gånger.
6. **Apply** för in allt i Phrase. **Menu → Undo** ångrar hela ändringen inklusive nya toner. **Cancel** lämnar originalet orört.

| Amount | Största tidsändring | Största nivåändring |
| --- | ---: | ---: |
| 0 % | 0 ms | 0 % |
| 25 % | ±3 ms | ±4 % |
| 50 % | ±6 ms | ±8 % |
| 100 % | ±12 ms | ±16 % |

Små avvikelser är vanligare än stora. På 50 % kommer 03 i första förslaget ungefär 1,1 ms tidigt och 07 cirka 4,3 ms sent. Nivåerna i exemplet på 03, 07, 11 och 15 blir 48, 48, 47 och 49. En svag not förblir svagare än en stark. Redan låga nivåer kan avrundas till samma värde.

## Lyssna och jämför

- **Human A/B** stänger tillfälligt av Human. Betoning och vald Groove är kvar. **Hear Human** återgår till förslaget.
- **Original** spelar frasen före Autofill. **Hear new** tar tillbaka hela förslaget. Apply är dolt under jämförelsen.
- Tryck på rubriken **< Groove** för att gå tillbaka med inställningarna kvar. **Groove A/B** tar bort både ny timing och Human under jämförelsen. **Hear all** tar tillbaka dem. Swing som redan finns på spåret eller projektet ligger kvar.
- I Human visas endast det tillägg i ms som kommer från Human. I Groove visas summan av de nya förskjutningarna. Med Swing 1/8 på 50 % blir 03 i exemplet cirka +61,4 ms. I Accent ser du de nya nivåerna. En stjärna framför stegnumret betyder din egen not.

**No soft hits** betyder att det valda mönstret saknar svaga mål. Välj All new, ändra Accent eller dra Amount till 0 %. Vid **Hits cross** behöver avståndet mellan slagen öka. Sänk Amount eller justera Groove. **Inherited level kept** betyder att ett senare slag ärver sin nivå. Human skyddar nivån som skickas vidare.

**Humanize** finns kvar när du vill markera redan skrivna noter och styra timing, nivå och längd var för sig. För rörelse över flera upprepningar finns Drift och Evolve.

[Avprickningsbar testlista](AMBR-Preview-50-Testlista.html) · [Begränsningar](../KNOWN_ISSUES.md#pattern-50) · [Förstudie](AMBR_AUTOFILL_HUMAN.md)

<a id="pattern-49"></a>

# Preview 49 · Låt hi-haten svänga

**Börja med åtta jämna slag och välj Swing 1/8.** Lyssna på hur vartannat mellanrum blir längre och vartannat kortare. Kicken på ett annat spår kan fortsätta markera samma puls.

1. Ställ in 80 BPM. Använd två olika fraser om 16 steg på samma rad i Song, med Cycle av. Lägg en kick på T1 på steg 01, 05, 09 och 13. Lägg en kort hi-hat på T2 på 01 med Volume 100. Låt det loopa.
2. I Phrase på T2 drar du över radnumren och släpper. Välj **All → Autofill → Pattern → Euclidean**. Välj Hits 8, Grid 1/16 och Shift 0. Tryck Play och öppna **Groove >**.
3. Straight visar *Try Swing 1/8*. Tryck på **Swing 1/8** till höger om Accent. Vid Amount 50 % kommer fyra av de sju nya slagen 62,5 ms senare. På 05, 09 och 13 möts kicken och hi-haten som tidigare. Din egen 01 ligger kvar.
4. Växla mellan **Straight A/B** och **Hear groove**. Du hör samma slag och styrkor med eller utan ny swing. **Original** spelar bara din ursprungliga fras på T2. Tryck Hear new för att återgå.
5. Dra Amount, eller tryck och skriv ett värde. Set använder det närmaste steget som visas. På varje ny not står stegnummer och ungefär hur många ms som tillkommer. Tryck på +07 för att lämna en paus med X. Tryck igen för att ta tillbaka slaget.
6. **Apply** sparar alla tillägg tillsammans. **Menu → Undo** ångrar dem. **Cancel** före Apply lämnar frasen som den var.

| Val | Vilka steg kan komma senare? | Amount | Fördröjning vid 80 BPM |
| --- | --- | --- | --- |
| Swing 1/8 | 03–04, 07–08, 11–12, 15–16 | 0, 25, 50, 75, 100 % | 0, 31,25, 62,5, 93,75 eller 125 ms |
| Swing 1/16 | 02, 04, 06, 08, 10, 12, 14, 16 | 0, 50, 100 % | 0, 31,25 eller 62,5 ms |

**Om inget händer.** De åtta jämna slagen ligger på udda steg. Swing 1/16 träffar inget av dem. *No move. Try 1/8* tipsar om en fungerande delning. Med Hits 16 kan du höra båda. *No steps move* betyder att båda delningarna missar. Välj Straight, ändra Hits eller flytta rytmen med Shift. Förslaget ändras med rytmen, men ditt val av delning ligger kvar.

**Flytta bara svaga slag.** Prova Hits 16. I Groove, välj **Accent > → Offbeat** och låt Accent Amount stå på 50 %. Tryck på rubriken upptill för att gå tillbaka. Välj Groove, Swing 1/8 och **Soft only**. Nu behåller 03, 07, 11 och 15 sin betoning och sin tid. Bara de svagare slagen på 04, 08, 12 och 16 försenas. Med **All new** försenas samtliga åtta nya slag som träffas av delningen. Befintliga noter är skyddade i båda lägena.

**Redigera efteråt.** För att se sparad swing, börja markeringen på ett flyttat steg och välj **Swing → Selection** i markeringsmenyn. Det värdet är andelen av ett slagpar. Amount 50 % i Autofill motsvarar 59 % där. Timing i Step Editor visar separat finjustering och kan vara noll. Vid dubbelt tempo halveras fördröjningen i ms. Laid Back och Ahead behåller däremot sina ms-värden.

**Track swing active** eller **Song swing active** betyder att spåret redan följer en swinginställning. Välj Straight för att lägga in nya slag med den befintliga svängen. Vill du styra svänget här, kontrollera först Track och Global i den vanliga Swing-menyn. Tänk på att en ändring där kan höras även på andra fraser.

[Avprickningsbar testlista](AMBR-Preview-49-Testlista.html) · [Begränsningar](../KNOWN_ISSUES.md#pattern-49)

<a id="pattern-48"></a>

# Preview 48 · Lägg hi-haten framför eller bakom pulsen

**Snabbaste vägen.** I Phrase, dra över radnumren, släpp och välj **All → Autofill → Pattern**. Välj en figur eller Euclidean. Tryck på **Groove >** bredvid Accent. Starta Play och växla mellan Laid Back och Ahead. Vill du bara höra en del av frasen, välj just de raderna i stället för All. Markeringen begränsar var nya slag kan läggas.

## Testa fyra svaga slag mot en kick

1. Välj två olika 16-stegsfraser på samma rad i Song, Cycle av, 80 BPM. Lägg en kick på T1 på steg 01, 05, 09 och 13. Lägg ett kort hi-hatljud på T2 på 01 med Volume 100. Låt det loopa.
2. Öppna Pattern på T2. Välj Euclidean, Hits 8, Grid 1/16, Shift 0. Tryck **Accent → Beat** och behåll Amount 50 %. Tryck på rubriken upptill för att komma tillbaka.
3. Välj **Groove → Laid Back → Soft only**. Nu visas fyra av sju nya slag. Steg 03, 07, 11 och 15 kommer 10 ms senare. 05, 09 och 13 ligger kvar tillsammans med kicken. *01 är din egen not.
4. Dra **Amount** eller tryck på värdet och skriv 100 följt av Set. Prova **Ahead**. Du växlar då mellan 20 ms sent och 20 ms tidigt. Accent har ett eget Amount för styrkan. Prova minst två varv när 01 ska komma tidigt.
5. Tryck **Apply** för att spara tilläggen tillsammans. Du kan sedan trycka på ett radnummer i Phrase och ändra dess Timing i Step Editor. **Menu → Undo** tar bort hela tillägget. **Cancel** före Apply lämnar den ursprungliga frasen.

## Vilka slag hör jag?

| Val | Vad ändras? |
| --- | --- |
| All new | Alla nya slag. Ingen redan skriven not flyttas. |
| Soft only | Endast nya slag som Accent faktiskt sänker efter skydd för ärvda nivåer. Om valet saknas, prova Accent → Beat med både starka och svaga slag i förslaget. |
| Straight | Inget nytt tidstillägg. Projektets och spårets befintliga swing gäller fortfarande. |
| Straight A/B | Tar tillfälligt bort förskjutningen. Hear groove tar tillbaka den. |
| Flat A/B i Accent | Jämnar ut nivåerna. Den aktuella förskjutningen ligger kvar. |
| Original | Spelar frasen före alla tillägg. Hear new återgår till utkastet. |

**Läs rutorna.** `+03 +10` är ett nytt slag på steg 03 som fått 10 ms senare start. Ett minustecken före tiden betyder tidigare. 0 betyder att Groove inte tillför någon tid. Tryck på en ny not för att reservera en paus med X. På räknaren betyder `3/3 +1` att tre av tre mål är fyllda och att en egen not ligger utanför figuren.

**Om något saknas.** *No soft hits* kan visas efter att Accent eller X ändrats. Välj All new eller en betoning med kontrast. *Check Groove* öppnar samma val igen. Om förskjutningen får slag att byta ordning, minska Amount. När *Hearing Straight* visas hör du de nya noterna utan extra timing. Du kan välja Straight för att spara på det sättet. En ny Chain-plats får sin fras först vid Apply.

[Avprickningsbar testlista](AMBR-Preview-48-Testlista.html) · [Begränsningar](../KNOWN_ISSUES.md#pattern-48)

<a id="pattern-47"></a>

# Preview 47 · Ge nya slag olika tyngd

Låt en 16-stegsfras med en kort hi-hat på 01 loopa. Välj ett ljud med Volume 100 och lämna resten tomt. Stäng av Cycle eller välj 16. Du kan låta en kick i ett annat spår markera 01, 05, 09 och 13.

1. I **Phrase**, dra över radnumren, släpp och välj **All → Autofill → Pattern**. Välj en figur eller tryck **Euclidean** och sätt Hits till 8 med Grid 1/16.
2. Tryck **Play**. Öppna **Accent** till höger om antalet slag. Flat är förvalt. Prova Beat och Offbeat medan det spelar. Nya slag visar plus, stegnummer och volym. *01 är din egen not och behåller sin nivå.
3. Dra **Amount** vågrätt eller tryck, skriv ett tal från 0 till 100 och välj **Set**. Vid 50 % går svaga slag från 100 till 50. Vid 75 % hamnar de på 35. De betonade behåller sin ursprungliga nivå.
4. **Flat A/B** låter dig höra samma tillägg med jämna nivåer. **Hear accent** återställer dynamiken. **Original** spelar den tidigare frasen utan tilläggen. **Hear new** återgår till förslaget. Apply är dolt under jämförelse.
5. Tryck på ett nytt slag för att lämna en paus med X. Tryck på X igen för att frigöra det. Rubriken tar dig tillbaka till samma figur med dina val kvar. `Accent *` visar att du har valt ett accentläge.
6. **Apply** lägger in de nya noterna med vanliga Volume-värden. Redigera dem direkt i Phrase. Undo och Redo gäller hela ändringen. **Cancel** lämnar originalet orört.

| Läge | Betoning |
| --- | --- |
| Flat | Alla nya slag får ljudets grundnivå. |
| Beat | På 01, 05, 09, 13 där det finns nya slag. |
| Offbeat | På 03, 07, 11, 15 mellan pulsslagen. |
| 3+3+2 | På 01, 07 och 13 i takten. |
| Spread | Fördelar betoningarna jämnt över figurens slag. De följer med vid Shift. |
| Random | Slumpar lika många positioner som Spread. Fördelningen upprepas tills du byter med Shuffle eller ändrar figuren. |

**Prova Shift +1 med åtta jämna slag.** Spread betonar nu 02, 08 och 14. Fasta 3+3+2 missar hela figuren. Då visas *No contrast* och nivåerna förblir jämna. Låga grundnivåer, egna slag och skyddade steg kan också göra att alla tillägg får samma nivå.

**Keep 15 for next hit** betyder att steg 15 fått behålla grundnivån eftersom nästa slag kan ärva volymen. Kontrollera också *Shared* om frasen används på flera platser. På en helt ny Chain-plats skapas frasen först vid Apply. Använd en befintlig fras om du vill provlyssna direkt.

[Avprickningsbar testlista](AMBR-Preview-47-Testlista.html) · [Begränsningar](../KNOWN_ISSUES.md#pattern-47)

<a id="pattern-46"></a>

# Preview 46 · Flytta rytmen mot kicken

Använd två olika 16-stegsfraser på samma rad i Song, med Cycle av. Lägg en kick på T1 på 01, 05, 09 och 13. Lägg ett kort ljud på T2 på 01 och lämna resten tomt. Låt fraserna loopa.

1. Öppna **Phrase** på T2. Dra över några radnummer, släpp och välj **All → Autofill → Pattern → Euclidean**. Tryck Play. **Hits** anger hur många slag förslaget siktar på i hela takten.
2. Börja med **3**. Byt **Grid** medan låten spelar och lyssna på det sista slaget mot kicken. Grid påverkar bara förslaget.
3. Välj **1/8**. Dra **Shift** vågrätt eller tryck på värdet och välj **+1**. Varje steg motsvarar en rad i Phrase. Plus flyttar senare och minus tidigare. Ett slag som går förbi 16 fortsätter på 01.
4. Jämför **Original** och **Hear new**. **Cancel** lämnar frasen orörd. **Apply +3** skriver tre vanliga noter som du kan flytta eller ångra tillsammans. På en delad fras gäller ändringen överallt där den används.

| Grid | Shift | Tre mål | Mot kicken |
| --- | --- | --- | --- |
| 1/16 | 0 | 01, 07, 12 | Det sista slaget kommer strax före den fjärde kicken. |
| 1/8 | 0 | 01, 07, 13 | Det sista slaget träffar kicken. |
| 1/4 | 0 | 01, 09, 13 | Alla tre träffar kickar. |
| 1/8 | +1 | 02, 08, 14 | De tre nya slagen ligger en rad senare. Ditt 01 är kvar. |

**Egna slag och pauser.** En stjärna är ett eget slag. Tryck på ett plus för att skydda en paus med X. Tryck på X igen för att frigöra den. Mönstret räknas från 01 även om du bara markerar 06–16. Vid 1/8 och Shift 0 ger det mål på 07 och 13 i markeringen. Skydda 07 så återstår 13. Med Shift +1 över hela takten och ditt eget 01 ser du *3 of 3, 1 extra*. X på 07 ligger kvar.

**Samma rytm på flera Grid.** Fyra slag ger 01, 05, 09 och 13 vid Shift 0 på alla tre rutnäten. Prova tre för att höra skillnaden. För nio slag behövs 1/16. Appen ber dig sänka Hits om ett valt rutnät har för få platser.

**Fasta figurer.** Välj Patterns och tryck exempelvis på Tresillo. Shift fungerar även här. En ny figur börjar på 0. Du kan gå in i Euclidean och sedan tillbaka via Patterns till den föregående figuren med dess förskjutning.

**Tail risk 13 > 01** betyder att 01 kan kapa ljudet från 13 när takten börjar om. Lyssna på övergången. Du kan behålla effekten, skydda en paus eller prova ett annat Grid.

[Avkryssningsbar testlista](AMBR-Preview-46-Testlista.html) · [Förstudie och mätningar](AMBR_PATTERN_SHIFT.md)

# Preview 45 · Välj en rytm med Pattern

Prova med en kick på varje fjärdedel. På nästa spår räcker ett kort ljud för att höra hur olika placeringar ändrar rytmen.

1. Använd två olika fraser på samma rad i Song. Välj 16 steg och stäng av Cycle. Lägg en kick på **T1** på 01, 05, 09 och 13. Lägg ett eget kort chop eller en hi-hat på **T2** på 01.
2. Öppna **Phrase** på T2. Dra över några **radnummer** längst till vänster, släpp och välj **All → Autofill → Pattern**. Pattern finns under Suggest rhythm. Du börjar på **Original**.
3. Tryck på **Play** och välj **Tresillo**. Ditt slag på 01 ligger kvar. Lyssna efter 07 mellan två kickar och 13 tillsammans med fjärde kicken. Växla till **Cinquillo** och sedan tillbaka till **Original**. Om ljudraden visar en pil kan du trycka på den för att byta ljud för de nya slagen.
4. Välj Tresillo igen. Tryck på **+07** för att skydda pausen. **X07** stannar kvar även om du byter mönster. Du ser **2 of 3** eftersom 01 och 13 är med. **Apply +1** skriver enbart 13. Tryck på X07 igen för att få båda förslagen tillbaka.
5. **Cancel** lämnar frasen orörd. **Apply +2** skriver 07 och 13 som vanliga noter. **Menu → Undo** ångrar tilläggen tillsammans. Spara projektet som vanligt.

| Mönster | Mål i hela frasen | Lyssna efter |
| --- | --- | --- |
| Offbeat | 03, 07, 11, 15 | Slag mitt emellan kickarna |
| Backbeat | 05, 13 | Markering av andra och fjärde pulsen |
| Tresillo | 01, 07, 13 | Tre anslag med avstånden 3 + 3 + 2 åttondelar |
| Cinquillo | 01, 05, 07, 11, 13 | Två tätare svar i samma takt |
| Double tresillo | 01, 04, 07, 10, 13, 15 | Fyra avstånd på tre sextondelar och två på två |

**Så läser du rutorna.** `*` är ett eget slag, `+` är ett förslag, `X` är en skyddad paus och `-` är en spärrad plats. Tryck på en spärrad plats för information. **Extra** räknar egna slag vid sidan av mönstret. Exempelvis finns 01 kvar även om du väljer Offbeat.

**Markera en del.** Välj 06–16 och gå direkt till Autofill utan All. Tresillo föreslår 07 och 13 om de är lediga. Steg 01 ligger utanför markeringen. Inget slag flyttas för att fylla en lucka.

**När passar andra val?** Pattern kräver 16 steg med Cycle av eller 16. Välj **Suggest rhythm → Even** för att själv bestämma antal slag och fördela dem jämnt. Välj **Use track** där för att följa ett annat spår. Om du ser Shared kan du först göra frasen självständig med **Make unique** i Chain.

[Öppna testlistan för Preview 45](AMBR-Preview-45-Testlista.html) · [Bakgrund och källor](AMBR_RHYTHM_PATTERNS.md)

# Preview 44 · Låt ett annat spår styra placeringen

En kick ligger på T1. Du vill höra två varianter av en hi-hat på T2. I den ena fyller hi-haten luckorna i kicken. I den andra förstärker den kicken.

1. Använd två olika fraser på samma rad i Song. Sätt kick på 01, 07, 09 och 12 på T1 och hi-hat på 03 och 11 på T2. Börja med 16 steg utan Cycle.
2. Öppna **Phrase** på T2. Dra över några **radnummer** längst till vänster. Släpp och välj **All → Autofill → Suggest rhythm**.
3. Dra på **Add** till 4. Tryck på **Use track** bredvid Original och välj **T1**. I listan syns spårets namn eller instrumentets namn om ett sådant finns.
4. Tryck på **Play**. Växla mellan **Between T1**, **With T1** och **Original** medan låten spelar.

| Val | Nya hi-hats | Varför |
| --- | --- | --- |
| Between T1 | 05, 08, 13, 15 | Alla fyra ligger mellan kickarna. |
| With T1 | 01, 07, 09, 12 | Alla fyra ligger på samma steg som kickarna. |
| Original | Inga | Du hör dina två egna hi-hats igen. |

**Prova en paus.** Tryck på +07 i With. **Add 4** är önskemålet och **Fits 3** visar hur många tillägg som ryms. X håller steget fritt. Tryck på X igen för att frigöra steget. Om inga steg passar visas No free hits eller No free gaps och inga tillägg kan bekräftas.

**Läs rutnätet.** Före siffran betyder `*` ett eget slag och `+` ett förslag. Efter siffran markerar ett lodrätt streck ett skrivet slag på referensen. `~` betyder att samma källrad både träffar och missar under frasen med Cycle. `?` markerar en osäker eller skyddad plats. De två sista hoppas över av Between och With.

**Välj om.** Tryck på spårnamnet bredvid Original och välj ett annat spår eller No reference. Even, Push och Answer finns kvar även när du jämför med ett annat spår. Apply skriver vanliga noter på T2. Ändrar du senare kicken ligger hi-haten kvar. Använd Menu → Undo för att ångra tilläggen tillsammans.

**Om T1 saknas** behöver det finnas ett användbart skrivet slag under samma tidsavsnitt. T1 och T2 behöver olika fraser. Om en fras är delad kan du välja Make unique i Chain först. Hastighetskommandon och hopp kan göra spårets placering osäker.

**Hur långt gäller jämförelsen?** Den utgår från första genomspelningen av den valda frasen efter Play från aktuell Song-rad. En kortare fras kan börja om mitt i en annan. Placeringen bygger på skrivna steg. Swing, Drift och Evolve kan påverka vad som sedan hörs. Nya varv kan få en annan fas.

[Öppna testlistan för Preview 44](AMBR-Preview-44-Testlista.html)

# AMBR Preview 43 · Hitta en rytm i Phrase

Du har redan lagt två slag och vill höra vad som skulle kunna passa i mellanrummen. **Suggest rhythm** i Autofill föreslår upp till tre sätt att placera fler slag. Du kan lyssna på förslagen medan övriga spår spelar.

## Börja med två slag

1. Öppna **Phrase** och välj ditt spår. Lägg samma korta ljud på 01 och 05 i en tom fras på 16 steg. Stäng av Cycle för det här provet.
2. Dra över några **radnummer** längst till vänster och släpp. Välj **All** för hela frasen. För ett kortare avsnitt markerar du bara de önskade raderna och hoppar över All.
3. Tryck på **Autofill** under Timing och sedan på **Suggest rhythm >**. Med två egna slag visar **Add 3 of 14** att du får tre nya slag på de fjorton lediga platserna.
4. Tryck på **Play**. Lyssna två varv per val. Växla till **Original** när du vill höra dina första två slag igen.

| Val | Nya steg i exemplet | Vad du kan lyssna efter |
| --- | --- | --- |
| Even | 08, 11, 14 | Slagen sprids så jämnt det går runt dina egna slag. |
| Push | 03, 08, 12 | Slagen på 08 och 12 kommer precis före nästa fjärdedel. |
| Answer | 09, 13, 15 | Rytmen från första halvan hörs igen i andra halvan, med ett extra slag på slutet. |

Alla val utgår från samma original. Push ändrar placering i steg. Du kan finjustera enskilda slag med Timing efteråt. Answer använder rytmen i den valda frasen. Den analyserar inga andra spår. Om flera val ger exakt samma rytm visas den bara en gång.

## Forma och behåll förslaget

- Dra på **Add** för färre eller fler slag. Raden med instrument, ljud och volym visar vad som läggs till. Tryck på den när du ser **>** för att växla mellan tillgängliga ljud.
- **\*** är ett befintligt slag, **+** ett föreslaget slag och **−** en spärrad plats. Tryck på en ledig eller föreslagen plats för att skydda en paus med **X**. Tryck igen för att frigöra den. X gäller bara under jämförelsen. **Next >** bläddrar mellan grupper om 16 steg.
- **Apply** skriver nya, vanliga noter. **Menu → Undo** ångrar alla tillägg på en gång. **Cancel** lämnar frasen orörd. **< Autofill** tar dig tillbaka till manuell ifyllnad.
- **Shared** betyder att samma fras används på flera ställen. Alla referenser får ändringen. Skapa först en egen variant med **Make unique** i Chain om du bara vill ändra ett ställe.
- **Tail risk** betyder att ett nytt slag kan avbryta utklingningen av ett tidigare ljud. Jämför med Original och tryck på det störande förslaget för att hålla platsen tyst.

## Om du saknar ett val

Välj ett spelbart instrument och markera några tomma steg. Rader med exempelvis en effekt, en sparad paus eller en aktiv Evolve-markering kan vara upptagna även om notkolumnen är tom. Med Cycle används bara de första källstegen i cykeln. Om du ser **New Phrase after Apply** finns ännu ingen fras att spela upp. Lägg en första not före jämförelsen om du vill provlyssna direkt.

[Öppna testlistan](AMBR-Preview-43-Testlista.html) · [Läs förstudien om groove](AMBR_GROOVE_STUDY.md)
