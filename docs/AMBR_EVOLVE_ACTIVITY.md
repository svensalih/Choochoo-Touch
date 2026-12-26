# Evolve Activity · Förstudie inför Preview 32

**Rekommendation på High** · Utgå från nuvarande Activity i Phrase. Låt användaren välja vilka anslag som får vila, behålla viktiga slag med Protect och vända förloppet med Build. Behåll Weakest och Thin som förval, med Activity på 0 i en ny fras. Prova detta före nya anslag på tomma steg.

Undersökningen utgår från AMBR 0.3.0 Preview 31g, appkod `c1d097ce`. De sex urvalen, Thin, Build och Protect har provats separat från appen. APK, projektfiler och ljudmotor är oförändrade. Förslagen om gränssnitt, lagring och integration behöver fortfarande byggas och testas.

[Hämta PDF och mobilmodell som ZIP](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview32-study-zip/AMBR-Preview-32-Forstudie.zip) · [Jämförelse i HTML](../tools/ambr_activity_study/model.html) · [Mätvärden](../tools/ambr_activity_study/results.txt) · [Befintlig Evolve](AMBR_EVOLVE.md)

## Ett musikaliskt exempel

Tänk dig åtta jämna hi-hats på rad 01, 03, 05, 07, 09, 11, 13 och 15. Du vill behålla pulsen på 01 och 09 medan resten av rytmen ändras. Protect ger de två slagen företräde. Ett slag som vilar utlöser inget nytt anslag. Ett långt ljud från ett tidigare slag får klinga vidare. Informationen i Phrase finns kvar.

| Inställning | Start | Efter fyra takter | Efter fyra takters Recovery |
|---|---|---|---|
| Thin 50 % | Alla åtta | 01, 09 och två till | Alla åtta |
| Build 50 % | 01, 09 och två till | Alla åtta | 01, 09 och två till |
| Thin 75 % | Alla åtta | Bara 01 och 09 | Alla åtta |
| Build 75 % | Bara 01 och 09 | Alla åtta | Bara 01 och 09 |

**Jämför lägena vid 50 %.** Vid 75 % med dessa två skydd är det glesaste urvalet detsamma i alla lägen. Lyssna då även halvvägs mot målet när ytterligare tre slag är aktiva. Med 100 % och tre skyddade slag finns alla tre kvar.

Procenten anger hur stor del av de valda anslagen som får vila när det är som glesast. Antalen beskriver ett ögonblick. I AMBR fattas beslutet vid varje anslag. En takt som inleds med två aktiva rader kan därför innehålla tre hörbara anslag om ett slag återvänder under takten. I beräkningen för första återgångstakten gav Wave tre anslag och Weakest två.

### Prova med ett eget ljud

1. Packa upp ZIP-filen och öppna HTML-filen i en webbläsare. Välj ett kort trumljud, gärna en WAV på högst 2 MB. Du kan också jämföra helt tyst.
2. Börja med Thin, 50 % och Till målet. Tryck på ett namn för att höra en takt. Jämför Wander och Random. Tryck på Förlopp för att gå framåt, och tryck på namnet igen.
3. Testa Rotate utan skydd. Växla mellan första och andra förloppet. De fyra slagen på 01, 05, 09 och 13 ersätts av 03, 07, 11 och 15. Skydda nu 01 och 09 och jämför igen.
4. Välj 75 %. Prova Build och dra tiden till Start. Följ hur fler slag kommer in. Gå tillbaka till Thin för att höra motsatt rörelse. Under Protect kan du prova andra kombinationer.

Modellen visar åtta förlopp och spelar ett stillastående urval vid 80 BPM. Du hör upp till 280 ms av ditt eget ljud per anslag. Filen stannar i webbläsaren. Olika nivåer ändrar de programmerade grundstyrkorna. För Follow Velocity används Rotate 75 % som underlag för ordningen. Webbläsaren spelar bara grundstyrkorna så att urvalet går att urskilja. Fortlöpande Evolve, andra spår och AMBR:s ljudbehandling ingår först i ett framtida appprov.

## Sex sätt att bestämma ordningen

| Läge | Urval i modellen | När det är användbart |
|---|---|---|
| Weakest | Lägst programmerad Volume vilar först. Vid lika styrka behålls nuvarande spridning av vilorna. | Behåll de skrivna accenterna när versen lugnar sig. |
| Follow Velocity | Använd den beräknade styrkan vid maximal påverkan av Evolve Velocity för det här förloppet. | Låt rytmen följa skiftande accenter. Kräver aktiv Velocity i appen. |
| Random | Varje rad får en poäng från frasens seed, källraden och numret på förloppet. Samma start ger samma följd. | Få nya variationer som går att återskapa och frysa. |
| Rotate | Flytta ett utspritt mönster ett anslag framåt varje förlopp. | Växla mellan puls och mellanliggande slag. |
| Wander | Varje anslag har en egen långsam kurva för sin prioritet. Slag byter plats när kurvorna korsas. | Behåll en igenkännbar figur med små förändringar över längre tid. |
| Wave | Låt en sammanhängande grupp vila runt ett centrum som flyttas ett anslag framåt per förlopp. Gruppen kan gå över frasens början. | Skapa en lucka som flyttar sig genom rytmen. |

Rotate och Wave räknar valda, spelbara anslag i ordning. Ett tomt steg flyttar aldrig mönstret. En skyddad not kan bryta upp en sammanhängande lucka. För Follow Velocity används beräknad nivå före Memory, Interaction och mixern. På så sätt påverkar ett uteblivet anslag aldrig sitt eget urval.

## Hur ofta förändras rytmen?

Ett Evolve-förlopp består av Duration och Recovery. Med fyra plus fyra takter i 4/4 vid 80 BPM går det **24 sekunder** till nästa ordning om frasen är aktiv hela tiden. Antalet vilande slag ändras längs vägen. Med Recovery Off hålls målet kvar. Den som vill höra nya slumpval snabbt kan prova en plus en takt, alltså sex sekunder vid samma tempo. Phrase Cycle styr vilka källrader som upprepas och har egen funktion.

Vi jämförde 256 övergångar i det glesaste läget. Åtta jämnstarka slag, fyra aktiva, seed 1123, Velocity Rotate 75 %. En ersättning betyder att ett tidigare vilande slag tar platsen för ett aktivt. Tabellen visar medelvärdet per övergång.

| Läge | Ersatta av fyra | Helt oförändrade av 256 | Ersatta med skydd 01 och 09 |
|---|---:|---:|---:|
| Weakest | 0,00 | 256 | 0,00 |
| Follow Velocity | 4,00 | 0 | 2,00 |
| Random | 2,05 | 2 | 1,35 |
| Rotate | 4,00 | 0 | 2,00 |
| Wander | 0,46 | 146 | 0,29 |
| Wave | 1,00 | 0 | 0,75 |

Siffrorna beskriver ett bestämt testmönster. Andra grundstyrkor och andra Velocity-lägen påverkar framför allt Weakest och Follow Velocity. Wander lämnade ofta samma fyra slag kvar. I modellen används `wanderDepth(key, cycle / 12.0)`. Lyssningsprovet bör avgöra om rörelsen behöver bli snabbare innan vi överväger ett eget reglage.

### Ett vägval för Build

När Build börjar om är urvalet som glesast. Med Rotate kunde alla fyra aktiva slag bytas samtidigt vid gränsen trots oförändrat antal. Två skyddade slag begränsade bytet till två. Thin börjar i stället om när alla är med.

Vi provade även att byta ordningen när samtliga slag redan var med. Då blev det noll byten vid den glesa gränsen i alla sex lägen. Priset är att Recovery kan ta bort slagen i en annan ordning än den som nyss byggde upp rytmen. Även kopplingen till Follow Velocity blir svårare att förutse.

**Förslag för första versionen** · Behåll samma ordning under hela förloppet och låt återgången gå baklänges. Välj nästa ordning när nästa förlopp börjar. Visa hur Protect håller fast pulsen. Ta upp alternativet igen om bytet vid Build känns störande på telefonen.

## Föreslaget arbetsflöde i AMBR

- I Phrase markerar du slag som i dag och öppnar Evolve. Dra Activity för att höra förändringen direkt. Vid 0 % förblir rytmen orörd. Duration och Recovery behöver bara synas när de används.
- Tryck på texten **Activity** för att öppna detaljer på samma yta som övriga Evolve-detaljer. Visa exempelvis **Thin 8 → 4** och **Build 4 → 8**, ordningens namn och en enkel bild av aktiva, skyddade och vilande slag. Behåll transporten tillgänglig. Låt Follow Velocity visa en kort förklaring om Velocity är av.
- Tryck på **Protect** och sedan direkt på de valda noterna för att slå av och på skyddet. Visa en diamant och radnummer. För längre fraser behöver markeringen gå att rulla, med samma tryckytor som i Phrase. Håll panorering skild från ändringar. Vid fullt skydd ska exempelvis **8 → 8** förklara varför rytmen står still.
- Låt ett tryck på valets namn växla läge i detaljvyn och ge en kort förklaring. Undvik fler permanenta knappar i Phrase. Återvänd till Evolve med utkastet kvar. Apply ska ge en ångringsbar ändring. Cancel återställer hela utkastet. Bypass ger ett tillfälligt original för jämförelse.

## Vad koden i 31g redan gör

| Område | Verifierat i källan | Betydelse för Preview 32 |
|---|---|---|
| [Urval, prioritering och frysning](../chipnomad_lib/phrase_evolve.h) | `EvolveGroup::prepare` avgränsar markeringen med längd och Cycle. `rank` ordnar efter Volume eller beräknad Velocity. `renderFrozenPhrase` använder samma regler. | Behåll beräkningen för äldre fraser och återanvänd ett enda beslut i uppspelning, visning och sparad kopia. |
| [Klocka](../chipnomad_lib/chipnomad_lib.cpp) och [timing](../chipnomad_lib/phrase_timing.inc) | Evolve-tiden följer spår och fras. Tidigarelagda anslag behöver beslut inför kommande rad. Freeze använder sparad tick. | Två spår med samma fras delar inställningar. Deras förlopp kan ligga olika långt fram. Pröva gränsen med tidiga och sena slag. |
| [Uppspelning](../chipnomad_lib/playback.cpp) | Bland annat `dynamicsHit` och `suppliesNextHit` skyddar anslag och värden som behövs senare. | Ett beräknat urval ger ingen garanti för exakt antal hörbara anslag i alla projekt. Kontrollera ärvd volym och instrument. |
| [Interaction](../chipnomad_lib/interaction.h) och [Memory](../chipnomad_lib/phrase_memory.h) | Interaction har egen användning av `restOrder`. Memory får information om faktiska anslag. | Separera Activity från prioriteringen i Interaction. Ett skydd gäller bara vilan i Evolve Activity. Övriga effekter, Mute och Healing fortsätter fungera. |
| [Inställningar](../chipnomad_lib/project.h) och [filformat](../chipnomad_lib/project_io.cpp) | Evolve hör till frasen. CCT 22 införde Activity, 23 Follow Velocity, 24 Freeze och 25 fasta ändringar i en kopia. Nuvarande läsare stöder upp till 37. | Spara med lägsta nödvändiga version. Äldre appar kan avvisa nyare format. |
| [Redigering](../tracker/src/touch_batch.inc), [markering](../tracker/src/touch_evolve_view.h), [längd](../tracker/src/touch_length.h) och [kopia](../tracker/src/touch_evolve_save.h) | Gränssnittet förhandsvisar ändringar och kan skriva fryst resultat till en egen fras. | Uppdatera jämförelse av utkast, omritning, ångring, längdändring, duplicering och den kopia som ska bli fristående. |

**Viktig begränsning för chops.** Activity använder `evolveEligible`. Det kräver en vanlig spelbar samplenot med eget instrument, positiv angiven volym och utan tidigare Rest, rad-FX, aktiva Table-kommandon, modulation, loop, stretch eller alternativ hastighetsalgoritm. Exempelvis kan en chop med en giltig SLI 128 delta i nyare Velocity-lägen medan Activity hoppar över den. Provet bekräftade just den skillnaden. Visa hur många valda slag som kan styras. Undersök ett separat stöd för en enda giltig SLI innan den begränsningen lättas, inklusive uppspelning, ärvda värden, tidiga anslag och fryst kopia. Äldre fraser ska behålla sitt urval.

## Förslag till teknik

1. **Räkna källrader.** Låt N vara antalet valda, godkända källrader som nås med frasens längd och Cycle. Låt P vara antalet skyddade bland dem. Upprepade förekomster av samma källrad delar skydd. Vid färre än två godkända rader vilar ingen.
2. **Beräkna det glesaste läget.** Använd `min(N − P, evolveRestCount(N, amount))`. Den befintliga funktionen avrundar till närmaste heltal med halvor uppåt och behåller minst ett anslag. Rangordna med de ursprungliga positionerna bevarade och hoppa sedan över skyddade rader. Ett skydd ska inte flytta alla efterföljande raders ordningsnummer.
3. **Använd samma tidskurva.** För värdet p från `evolveProgress` multipliceras antalet vilor i det glesaste läget med p för Thin och med 1 − p för Build. Avrunda en gång efter multiplikationen. Avstängt läge och Bypass ger alltid noll vilor. Automatisera ingen nystart när Chain upprepar frasen. Behåll nuvarande förhållande mellan låttid, fras och Freeze.
4. **Behåll reproducerbarheten.** Förbered prioritet en gång per relevant förlopp och vid ändrade förutsättningar. Använd redan sparad seed, källrad, läge och förloppsnummer. Avgör lika resultat med fast radordning. Vid hopp i tiden ska urvalet gå att räkna fram direkt. Förbered på nytt när exempelvis källa, volym, markering, skydd, Cycle eller Velocity ändras. Kontrollera båda sidor om en gräns vid förhandsberäkning.
5. **Håll ljudarbetet begränsat.** Provet använder fasta arrayer, som mest 128 rader och en prioritet per rad. En `Ranking` tog 136 byte i Linuxprovet. En skyddsmask på 128 bitar kostar 16 KiB för 1 024 fraser i varje projektkopia före flaggor och utfyllnad. Behåll arbetsdata per spelande spår och gör ett uppslag vid anslag. Undvik allokering, filåtkomst och kopiering av hela inställningar per anslag. Mät värsta ljudblock på Android när åtta spår byter förlopp samtidigt.
6. **Spara utan att ändra äldre projekt i onödan.** Förslaget är ett gemensamt lägesvärde, en riktning och fyra 32-bitars ord för Protect. Översätt befintlig Follow-flagga vid läsning och skrivning. Äldre projekt får Thin och tomt skydd. Om 37 fortfarande är senaste version vid integration, reservera CCT 38 för nya uppgifter. Validera okända lägen och maskbitar. Skydd ska följa noter vid duplicerad förlängning och rensas utanför längd eller permanent bortvald markering. En tillfälligt kortare Cycle får bara dölja skydden utanför sitt område.
7. **Frys samma urval som hörs.** Använd sparad tick, inklusive riktning och genomförda förlopp. Save as Phrase ska ge en egen redigerbar fras med fasta vilor. Originalet och övriga referenser ska vara oförändrade. Kontrollera kombinationen med fryst Memory och omstart efter Apply.

## Prov och gränser

[Modell](../tools/ambr_activity_study/model.h) · [Testkod](../tools/ambr_activity_study/probe.cpp) · [Webbprov](../tools/ambr_activity_study/check_web.py) · [Protokoll](../TESTING.md#preview-32-study)

- **Befintlig motor.** 160 riktade testfall passerade på Linux. Den fristående modellen matchade 3 145 728 radbeslut för äldre urval och jämfördes med 256 verkliga anrop till `renderFrozenPhrase` för dem. Jämförelsen gäller de testade fallen med Thin utan skydd.
- **Föreslagna regler.** 310 272 kombinationer med sex lägen, två riktningar, 256 skyddsmasker och 101 procentvärden klarade kontrollerna. Ytterligare 100 608 kombinationer omfattade längder 1–128 med Cycle och Continue. 108 prov av frysning, omberäkning och Recovery Off nådde upp till fyra miljarder ticks. Inga nya inställningar skrevs till projekt.
- **Healing.** Med 60 % Memory och Healing över fyra varv jämfördes två spår i den befintliga komponenten. Efter fyra anslag hoppade det ena spåret över ett tillfälle. Nästa nivåfaktor blev 0,55 mot 0,40 vid obruten upprepning. Provet matade komponenten direkt. Komplett samspel med de nya lägena kräver prov i spelaren.
- **Webbläsare.** Offline i Chromium med simulerad pekskärm vid 320, 360, 390 och 591 pixlars bredd. Alla ordningar jämfördes med C++-provet. Filval, schemaläggning, avbrott och felhantering kontrollerades med avstängd ljudutgång. Inget fysiskt telefonprov eller lyssningsomdöme ingår.

Kör från projektroten på Linux med Bash, C++17 och GNU-länkare. Webbprovet kräver även Python med Playwright och lokalt Chromium. Miljövariabeln `CHROMIUM` kan ange sökvägen.

```sh
tools/ambr_activity_study/run.sh
tools/ambr_activity_study/run.sh --catalog
python3 tools/ambr_activity_study/check_web.py
```

## Föreslagen fortsättning efter klartecken

1. **Preview 32 på Extra High.** Integrera urval, Thin, Build och Protect bakom oförändrade standardvärden. Börja med jämförelser mot 31g, sedan uppspelning, filformat, Freeze och Save as Phrase. Koppla gränssnittet när dessa ger samma beslut.
2. **Lyssningsprov på telefon.** Prioritera Build vid omstart, Wander över flera förlopp, de kortaste fraserna, täta chops och samtidig Timing. Kontrollera att alla skydd går att förstå, ändra och ångra. Återöppna äldre och nya projekt. Mät ljudavbrott under redigering.
3. **Senare efter utvärdering.** Fill med Repeat och Ghost Notes, därefter Existing, Mutation och Scale. Nya anslag kräver separata regler för tomma steg, tonart, chops och ljud som redan klingar. [Utvecklingsplan](../ROADMAP.md).
