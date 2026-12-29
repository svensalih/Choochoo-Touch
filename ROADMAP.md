# AMBR Pocket Tracker – utvecklingsplan

Android · 0.3.0 Preview 51 · Separat testbygge

## Preview 51 · Step Editor och Evolve

- [Guide](docs/AMBR_EVOLVE.md#step-51) · [Testlista](docs/AMBR-Preview-51-Testlista.html) · [Teknik](ARCHITECTURE.md#step-51) · [Tester](TESTING.md#step-51) · [APK](BUILD.md#step-51)
- Välj flera slag i följd utan att stänga Step Editor. Timing kan följa låtens tempo. Enskilda slag kan få egna nivåer av Reverb och Delay. Apply to Phrase behåller Evolve öppet.
- Nästa beslut efter telefonprov gäller läsbarhet, reglagens känsla på en kort skärm samt hur tydligt det framgår vad Cancel återställer när du har använt Apply flera gånger.

## Preview 50 · Human i Autofill

- [Spelguide](docs/AMBR_AUTOFILL.md#pattern-50) · [Testlista](docs/AMBR-Preview-50-Testlista.html) · [Teknik](ARCHITECTURE.md#pattern-50) · [Tester](TESTING.md#pattern-50) · [APK](BUILD.md#pattern-50)
- Human kan provas direkt i Groove på nya slag. Ett Amount styr variation av tid och nivå. Urvalet påverkar aldrig egna noter. Efter Apply är resultatet vanliga redigerbara steg.
- Nästa beslut efter lyssning på telefon gäller om variationen känns lagom och om Groove och Human går att skilja åt. Testa särskilt prov 01–04, sedan kombinationen med Swing. Bedöm Follow separat efter återkoppling.

## Förstudie inför Preview 50 · Human i Autofill

- [Studie och källor](docs/AMBR_AUTOFILL_HUMAN.md) · [Lyssna med egna ljud](tools/ambr_groove/human/try.html) · [Mätningar](TESTING.md#human-50)
- **Förslag som låg till grund för Preview 50.** Låt Groove variera timing och nivå på nya slag före Apply med ett reglage, Soft only, Shuffle och jämförelse. Samma slag ska återkomma likadant varje varv. Behåll Humanize för manuell redigering av valfria rader.
- **Kontrollpunkter från förstudien.** Lyssna på en egen hi-hat mot en kick vid 80 BPM. Jämför samma fyra slag i Humanize och Human. Skydda ärvd nivå och kontrollera den faktiska tiden för varje anslag även över en taktgräns. Bevara ett gemensamt ångersteg för Autofill. Utvärdera Follow separat.
- Förstudien utgick från Preview 49. Telefonproven för Groove och Swing återstår.

## Preview 49 · Swing i Autofill

- [Spelguide](docs/AMBR_AUTOFILL.md#pattern-49) · [Testlista](docs/AMBR-Preview-49-Testlista.html) · [Teknik](ARCHITECTURE.md#pattern-49) · [Tester](TESTING.md#pattern-49) · [APK](BUILD.md#pattern-49)
- Pattern och Euclidean kan lägga swing på nya slag i åttondelar eller sextondelar. Straight föreslår en delning när det finns slag att flytta. Användaren väljer själv. Soft only kopplar urvalet till Accent.
- Nästa utvärdering på telefon gäller om förslaget går att förstå, hur de olika lägena känns med korta ljud, om ärvd swing är tydlig och hur längre chops låter över taktstrecket. Telefonprovet för Preview 48 är också uppskjutet.

## Preview 48 · Groove på nya slag

- [Spelguide](docs/AMBR_AUTOFILL.md#pattern-48) · [Testlista](docs/AMBR-Preview-48-Testlista.html) · [Teknik](ARCHITECTURE.md#pattern-48) · [Tester](TESTING.md#pattern-48) · [APK](BUILD.md#pattern-48)
- Första etappen av Groove i Pattern och Euclidean. Straight är förvalt. Laid Back och Ahead flyttar alla nya slag eller bara de slag som Accent sänker. Överföringen är statisk, med vanliga redigerbara tider, volymer och noter.
- Utvärdera på telefon om 0–20 ms räcker, om Soft only är enkelt att hitta, om A/B går att förstå och om övergångarna fungerar med egna chops. Testa även en fras som används på flera ställen.
- Efter utvärdering och nytt beslut föreslås Swing med valbar delning och tydliga verkliga tidslägen. Human och Follow ligger kvar för separat bedömning. De sex lägena i lyssningsprovet beskriver hela förstudien.

## Förstudie inför Preview 48 · Groove och Timing i Autofill

- [Beslutsunderlag och källor](docs/AMBR_AUTOFILL_TIMING.md) · [Fristående lyssningsprov med egna ljud](tools/ambr_groove/timing/try.html) · [Mätprotokoll](TESTING.md#timing-48)
- Förslag till första etapp efter godkännande. Börja i Straight. Låt Laid Back och Ahead flytta alla nya slag eller bara de som Accent sänker. Visa antal, riktning och faktiska ms. Behåll den ursprungliga frasen och möjligheten att jämföra samma förslag utan ny timing.
- Före integrering behöver vi hantera befintlig swing, kortare avstånd över taktstrecket, delade fraser och klockor som saknar stöd för fin timing. Lyssna på egna samplingar mot en tydlig kick. Kontrollera steg 01 vid både start och upprepning.
- Sex rörelser är prövade i studien. Utvärdera Swing 1/8 och 1/16 med synliga tidslägen, Human och därefter Follow separat. Inga ändringar i appen eller projektformatet har införts.

## Preview 47 · Accent och dynamik i Autofill

- [Spelguide](docs/AMBR_AUTOFILL.md#pattern-47) · [Testlista](docs/AMBR-Preview-47-Testlista.html) · [Teknik](ARCHITECTURE.md#pattern-47) · [Tester](TESTING.md#pattern-47) · [APK](BUILD.md#pattern-47)
- Pattern erbjuder Flat, Beat, Offbeat, 3+3+2, Spread och Random. Amount styr dynamiken på nya slag. Flat A/B och Original ger två jämförelser innan placering och volymer sparas tillsammans.
- Nästa utvärdering på telefon gäller hur lätt det är att hitta Accent, höra skillnad under spelning, växla tillbaka och läsa nivåerna. Prova gärna med både en kort hi-hat och ett mjukare chop. Kontrollera övergången till en not med ärvd volym.
- [Förstudie](docs/AMBR_AUTOFILL_ACCENT.md) · [Fristående lyssningsprov med egna ljud](tools/ambr_groove/accent/try.html) · [Mätningar](TESTING.md#accent-47)

## Preview 46 · Flytta rytmen i Pattern

- [Spelguide](docs/AMBR_AUTOFILL.md#pattern-46) · [Testlista](docs/AMBR-Preview-46-Testlista.html) · [Teknik](ARCHITECTURE.md#pattern-46) · [Testresultat](TESTING.md#pattern-46) · [APK](BUILD.md#pattern-46)
- Shift flyttar varje figur i steg om en sextondel. Euclidean fördelar 1–16 mål på valt Grid. Både befintliga och tillagda slag ingår i kontrollen av avbrutna samplingar.
- Nästa utvärdering på telefon gäller om Hits, Grid och Shift är lätta att hitta, om jämförelsen med Original hörs direkt och om varningen runt taktskarven stämmer med det man hör. Telefonprovet för Preview 45 är uppskjutet.
- [Förstudie](docs/AMBR_PATTERN_SHIFT.md) · [Fristående rytmprov med egna ljud](tools/ambr_groove/shift/try.html) · [Mätningar](TESTING.md#shift-46)

## Preview 45 · Pattern i Autofill

- [Guide](docs/AMBR_AUTOFILL.md) · [Testlista](docs/AMBR-Preview-45-Testlista.html) · [Teknik](ARCHITECTURE.md#pattern-45) · [Testresultat](TESTING.md#pattern-45) · [APK](BUILD.md#pattern-45) · [Begränsningar](KNOWN_ISSUES.md#pattern-45)
- Implementerat för fraser på 16 steg. Prova fem rytmer mot Original med en egen sampling. Välj vilka pauser som ska vara tysta innan du skriver de nya slagen med Apply.
- Nästa utvärdering på telefon gäller hur lätt det är att hitta Pattern, växla under uppspelning och förstå skyddade steg. Lyssna särskilt efter kapade ljudsvansar på samma spår. Avvakta utvärderingen innan fler mönster eller längder införs.

## Inför Preview 45 · Musikteoretisk förstudie av rytmmönster

- [Studie och källor](docs/AMBR_RHYTHM_PATTERNS.md) · [Fristående jämförelse med egna ljud](tools/ambr_groove/patterns/listen.html) · [Mätningar](TESTING.md#rhythm-patterns)
- Even täcker redan den euklidiska grundfördelningen i en tom markering. Prova först 01, 03 och 06 i lyssningsprovet. Jämför prov 09 med skyddade pauser i Preview 44. Utvärdera spårval, delade fraser och ljudsvansar på telefon.
- Förstudien föreslog en enda ingång via Autofill → Pattern för Offbeat, Backbeat, Tresillo, Cinquillo och Double tresillo i en 16-stegsfras. Behåll Suggest rhythm och skriv bara på tillåtna målplatser. Prioritera eventuella problem med kapade samplingar före fler mönster.
- Därefter kan eget notvärde, rotation, tvåtaktsfigurer, referensspår och Dynamics prövas. Groove, stilar och extraktion av timing kräver egna utvärderingar.

## Preview 44 · Between och With i Phrase

- [Guide](docs/AMBR_AUTOFILL.md) · [Testlista](docs/AMBR-Preview-44-Testlista.html) · [Teknik](ARCHITECTURE.md#reference-44) · [Testresultat](TESTING.md#reference-44) · [APK](BUILD.md#reference-44)
- Klart för telefonprov. Markera radnummer och välj Autofill → Suggest rhythm → Use track. Between föreslår nya slag i referensens luckor, With på samma steg som ett skrivet slag. Apply sparar vanliga noter på målspåret.
- Utvärdera om spårval, markeringar och skillnaden mellan Add och Fits går att förstå med egna ljud. Kontrollera särskilt loopar med olika längd, delade fraser och svansar. Invänta utvärdering och nytt klartecken.

## Inför Preview 44 · Förstudie av referensspår i Autofill

- [Underlag och förslag](docs/AMBR_AUTOFILL_REFERENCE_STUDY.md) · [Tekniska kontroller](TESTING.md#autofill-reference) · [Fristående prov](tools/ambr_groove/reference/).
- Jämför Between i luckor och With på samma steg som ett annat spår. Pröva färre tillägg när platser redan är upptagna. Undersök delade fraser och källrader som växlar mellan träff och lucka med Cycle.
- Förstudien utgick från Preview 43. Den första integrationen finns i Preview 44.

## Preview 43 · Rytmförslag i Phrase

- [Guide](docs/AMBR_AUTOFILL.md) · [Testlista](docs/AMBR-Preview-43-Testlista.html) · [Teknik](ARCHITECTURE.md#suggest-43) · [Testresultat](TESTING.md#suggest-43) · [APK](BUILD.md#suggest-43)
- Klart för telefonprov. Markera radnummer och välj Autofill → Suggest rhythm. Jämför Even, Push och Answer i låten, skydda pauser och bekräfta ett val. Den befintliga manuella ifyllnaden finns kvar.
- Första steget omfattar ett spår. Utvärdera om förslagen sparar tid med egna one-shots och chops, om pauser är lätta att skydda och om långa ljud kapas. Samla omdömen innan ett referensspår för Between och With övervägs. Invänta nytt klartecken.

## Förstudie efter Preview 42 · Groove i Phrase

- [Studie och protokoll](docs/AMBR_GROOVE_STUDY.md) · [Teknik](ARCHITECTURE.md#groove-study) · [Kontroller](TESTING.md#groove-study)
- Lyssna blint på fem metoder med egna korta ljud. Jämför grund 1 och 2 med samma tempo och ljud. Avgör om en relation till ett referensspår sparar arbete jämfört med en oberoende rytm.
- Förslag efter utvärdering och godkännande. Börja med Suggest i befintliga Autofill, använd bara lediga steg, låt användaren välja ett spår och lyssna på unika förslag. Utvärdera lång utklingning och delade fraser innan automatisk timing, dynamik eller analys av ljud läggs till. Inget versionsbyte.

## Preview 42 · Connect i Evolve

- Implementerat som ett val under Fill → Scale. Near förblir standard. Steps visar vilka två steg som hänger ihop, hur tonen valdes och varför Near ibland används.
- [Prova på telefon](docs/AMBR-Preview-42-Testlista.html) · [Guide](docs/AMBR_EVOLVE.md#connect-live-42) · [Verifiering](TESTING.md#connect-live-42) · [Bygge](BUILD.md#connect-live-42)
- Lyssna först på en stämd sampling med ett extraslag per mellanrum. Jämför både riktningar, större hopp, flera extraslag och praktisk läsbarhet. Prova sparning på en kopia. Ta sedan ställning till tätare förlopp och samspel med Mutation. Invänta utvärdering och nytt klartecken.

## Inför Preview 42 · Förstudie av Connect

[Förstudie](docs/AMBR_CONNECT_42.md) · [Tekniskt förslag](ARCHITECTURE.md#connect-42) · [Protokoll](TESTING.md#connect-42)

- Jämför Near och Connect på en egen stämd sampling. Prova först A2 till C3 och sedan A2 till E3. Bedöm om riktningen hjälper vid större hopp och om Near räcker när samma ton upprepas.
- Förstudien gjordes på Preview 41. Beslut om implementation kom efter studien. Tidigare telefonprov kvarstår.

## Preview 41 · Accent i Evolve

- Implementerat som val under Velocity. Beat, Offbeat och 3+3+2 delar mängd, Duration och Recovery. Egna slag och Fill använder stegets position. Steps visar effekten på slaget.
- Nästa beslut efter [telefonprovet](docs/AMBR-Preview-41-Testlista.html) gäller hur tydliga mönstren är vid 50 %, om svaga Ghost-slag hörs och om No contrast hjälper. Tidigare lyssningsprov kvarstår. Ingen automatisk rotation av accentmönster i detta bygge.
- [Guide](docs/AMBR_EVOLVE.md#accent-live-41) · [Bygge](BUILD.md#accent-live-41) · [Automatiska prov](TESTING.md#accent-live-41)

## Inför Preview 41 · Förstudie av Accent

[Studie och lyssningsprov](docs/AMBR_ACCENT_41.md) · [Teknik](ARCHITECTURE.md#accent-41) · [Verifiering](TESTING.md#accent-41)

- Förstudien utgick från Preview 40. Beslutet om implementation kom efter studien.
- Förslag för första försöket är Accent som val under Velocity. Jämför Beat, Offbeat och 3+3+2 på samma anslag. Låt vald mängd styra kontrasten, Duration bygga upp den och Recovery ta tillbaka den. Pröva med egna ljud, Humanize och extraslag från Fill inklusive Euclid och Ghost. Vänta med automatisk flytt.
- Utvärdera om ett svagt Ghost-slag går att uppfatta och om ett läge utan kontrast förklarar sig självt. Lyssningsproven i Preview 40 och 38a kvarstår.

## Preview 40 · Euclidean Rhythm i Evolve

[Guide](docs/AMBR_EVOLVE.md#euclid-40) · [Testlista](docs/AMBR-Preview-40-Testlista.html) · [Kontroller](TESTING.md#euclid-40)

- Implementerat. Current och Euclid i Fill, automatisk och manuell rotation, skydd för skrivna steg, fast ordning genom Duration och Recovery samt förklaring i Steps. CCT 43 vid aktiv Euclid.
- Nästa utvärdering på telefon gäller ett eget slag med fyra extraslag, anpassning med flera egna slag, lyssning under Rotation, sparning och Print. Även tidigare lyssningsprov från 38a och 39 kvarstår.
- Invänta utvärdering och nytt klartecken före nästa uppdatering.

## Preview 39 · Steps i Fill

[Guide](docs/AMBR_EVOLVE.md#fill-steps-39) · [Testlista på telefon](docs/AMBR-Preview-39-Testlista.html) · [Kontroller](TESTING.md#fill-steps-39)

- Implementerat. Target och Frozen visas via förloppsraden i Fill. Listan visar valda givare, prioritet, tonintervall, nivå och förklaringar till pauser. Play och Stop finns kvar. Inga ändringar av ljudmotorn eller projektformatet.
- Nästa utvärdering är att jämföra Repeat och Existing på egna chops, prova Freeze och rulla i en lång fras. Prova även redigering och täta anslag enligt 38a.
- Plan now, nya rytmval och nya minnesfunktioner är separata möjliga uppdrag. Invänta utvärdering och nytt klartecken.

## Evolve · Gemensam design och arkitektur efter 38a

[Förstudie med flöden och avvägningar](docs/AMBR_EVOLVE_DESIGN.md) · [Tekniskt beslut](ARCHITECTURE.md#evolve-design) · [Prov och exempel](TESTING.md#evolve-design)

- Rhythm, Sound, Melody och Memory kan förklara ett valt steg i samma vy. Rekommendationen är att behålla nuvarande parameterlista och prova en tillfällig läsvy via förloppsraden i Fill.
- Efter telefonkontroll av 38a föreslås först Steps med Target och Frozen på High. Behåll pekgesterna i vanliga Phrase. Visa källan även när en annan rad gör luckan möjlig. Vid okänd grundton eller skyddad rad ska det gå att se varför ett steg inte fylldes.
- Besluta separat om aktuell plan när tids- och versionskopplingen har verifierats. Euklidisk rytm, melodiska svar och ett nytt minne för ljudval kvarstår som möjliga framtida försök. Ny implementation kräver klartecken.

## Musikteori i Evolve · Förstudie efter 38a

[Samlad förstudie](docs/AMBR_MUSIC_THEORY.md) · [Mätningar och avgränsningar](TESTING.md#music-theory) · [Råresultat](tools/ambr_theory/results.txt)

- Genomförd analys. Appen ligger kvar på 38a. Telefonprovet och kontrollen av tätt liggande anslag nedan kvarstår.
- Förslag efter utvärderingen är först en förklaring av vald källrad och ton i Fill. Jämför sedan nuvarande ordning med ett euklidiskt mål för Repeat. Bevara alla skrivna slag och följ både uppbyggnad och återgång.
- Pröva därefter accenter på befintliga slag, grann- och genomgångstoner samt svar mellan två spår. Avvakta med statistiskt valminne och ackordföljder tills enklare variationer har bedömts på egna samplingar.
- Inga nya funktioner är beslutade. Föreslå nivå och invänta klartecken före implementation.

## Preview 38a · Stabilisering av Step Editor

[Analys av Preview 38](docs/AMBR_STABILITY_PREVIEW38.md) · [Testlista på telefon](docs/AMBR-Preview-38a-Testlista.html) · [Tekniska prov](TESTING.md#step-38a)

- Genomfört. Större tidsintervall efter Print, säkrare scrollning, total tid i båda enheterna, Mixed och stöd anpassat efter valt spår. Att bara öppna Tools ska inte längre skicka om hela projektet.
- Nästa kontroll är att spela och redigera en egen låt på telefon. Börja med prov 01–04. Lyssna därefter på Cancel, Done och övergången till nästa varv.
- Behåll nuvarande schemaläggning tills täta slag och redan köade anslag har jämförts separat. Invänta utvärdering och nytt klartecken före nästa uppdatering.

## Preview 38 · Step Editor

[Spelguide](docs/AMBR_EVOLVE.md#step-38) · [Bygge](BUILD.md) · [Testlista](docs/AMBR-Preview-38-Testlista.html)

- Genomfört. Timing syns och kan ändras direkt i en notcell. Radnumret öppnar en redigerare för Timing, Velocity, Pitch och Start. Flera markerade noter kan få samma värde.
- Prova med egen musik på telefon, gärna en fyrataktersfras från Print. Kontrollera särskilt om enhandsscrollning fungerar utan timingändringar, om punkten syns tillräckligt tydligt och om förhandslyssningen håller under uppspelning.
- Utvärdera resultatet före nästa uppdatering. De tidigare telefonproven ligger kvar.

## Preview 37 · Print to Phrase

[Spelguide](docs/AMBR_EVOLVE.md#print-37) · [Bygge](BUILD.md) · [Prov](TESTING.md#print-37)

- Genomfört. Från Evolve kan 1, 2, 4 eller 8 takter fångas i en redigerbar kopia. Varje steg sparar sitt eget utfall och kopian har Evolve av.
- Kontrollera på telefon med en egen sampling. Prova fyra takter från stopp, en tagning under uppspelning, Cancel och Undo. Kontrollera andra spår om kopian är längre än källan. Tidigare telefonprov från 32–36a kvarstår.
- Efter utvärderingen, ta ställning till fortsatt stabilisering av Evolve, minnesanvändning och överföringen vid Apply och Cancel.

## Preview 36a · Stabilisering av Evolve

[APK och testlista](BUILD.md) · [Analys av Preview 36](docs/AMBR_STABILITY_PREVIEW36.md) · [Testresultat](TESTING.md#preview-36a) · [Spelguide](docs/AMBR_EVOLVE.md#evolve-36a)

- Genomfört. Cancel bevarar spårens olika tider vid tillfällig Freeze och Unfreeze. Apply behåller den hörda fortsättningen. Memory följer samma val.
- Genomfört. Activity, Protect, Rest och Save as Phrase tar hänsyn till nästa nots behov av instrument och volym. Pitch-markeringar följer spårets kvantisering.
- Utvärdera 32–36a i en egen låt på telefon. Börja med Cancel och Apply, prova sedan Activity och Pitch, spara under ett nytt namn och öppna igen. Kontrollera ljudavbrott vid längre uppspelning.

## Preview 36 · Scale i Fill

[APK och testlista](BUILD.md) · [Spelguide](docs/AMBR_EVOLVE.md#scale-36) · [Förstudie](docs/AMBR_EVOLVE_SCALE.md) · [Teknik](ARCHITECTURE.md) · [Prov](TESTING.md#preview-36)

**Implementerat.** Egna extraslag i vald tonart med en enda samplad grundton, fyra omfång, Near, Wide och frivilligt Relative för chops. Evolve Pitch kan vara av. Project Key och This Phrase delas med Pitch. Scale kan kombineras med Mutation och Ghost Notes. Ljudmotorn räknar separat för varje spår och transponering.

**Utvärdera på telefon.** Prova först en stämd ton och en chop. Lyssna sedan på en upprepad fras med två transponeringar. Jämför Freeze, Save as Phrase och export. Tidigare telefonprov för 32–35 återstår. Se stabiliseringen i 36a ovan.

## Förstudie inför Preview 36 · Scale

[Förstudie på High](docs/AMBR_EVOLVE_SCALE.md) · [Fristående jämförelse](tools/ambr_scale_study/model.html) · [Prov](TESTING.md#preview-36-study)

**Rekommendation.** Erbjud Scale bredvid Repeat och Existing i Fill. En enda användbar baston ska räcka för Scale. Börja med ärvd tonart, undantag i Phrase, omfång ±5 halvtoner och Near. Prova Wide, Ghost Notes och valbar Mutation. Föreslå Relative för chops och okända ljud. Låt rena toner följa Root Note även med avstängd Evolve Pitch.

**Utfall.** Genomförd i Preview 36. Den fristående mobilmodellen ligger kvar för jämförelser.

## Preview 35 · Mutation

[Androidbygge och testlista](BUILD.md) · [Spelguide](docs/AMBR_EVOLVE.md#mutation-35) · [Förstudie](docs/AMBR_EVOLVE_MUTATION.md) · [Verifiering](TESTING.md#preview-35)

I Fill med Existing kan ett eller flera extraslag i taget byta ljud. Egna slag ligger kvar. Amount bestämmer antal, Every anger intervallet i takter och Return styr hur ofta ett ljud återgår. Mutation är av från början. Vid två möjliga ljud växlar de automatiskt.

**Nästa utvärdering på telefon.** Prova tre egna chops, en upprepad fras och en fryst kopia. Kontrollera framför allt om turordningen känns musikalisk, om Return är begripligt och om det är lätt att höra förändringarna även med Ghost Notes och Recovery. Lyssna även vid normal användning av flera spår. Tidigare telefonprov för 32–34 återstår. Samtidiga vilor och nya slag, Scale och skydd av enskilda luckor finns kvar för separat bedömning. Nästa uppdatering kräver nytt klartecken.

## Preview 34 · Existing

[Androidbygge och testlista](BUILD.md) · [Spelguide](docs/AMBR_EVOLVE.md#existing-34) · [Förstudie](docs/AMBR_EVOLVE_EXISTING.md) · [Prov](TESTING.md#preview-34)

Fill har nu två källval. Repeat är förval. Existing väljer bland skrivna toner, instrument och chops i den markerade delen av frasen. Den tidigare planen för placering, förlopp och Ghost Notes används i båda lägena.

**Nästa utvärdering på telefon.** Prova tre egna chops på fyra steg, växla källa under uppspelning och jämför ett fryst läge med Save as Phrase. Bedöm om ovanliga accenter blir för framträdande. Jämför med en ensam hi-hat och med längre ljud. Kontrollera även projektsparande på en separat kopia. Telefonproven för 32 och 33 återstår. Mutation, Scale och skydd av enskilda luckor ligger kvar för senare bedömning. Nästa uppdatering kräver nytt klartecken.

## Preview 33 · Fill, Repeat och Ghost Notes

[Spelguide](docs/AMBR_EVOLVE.md#fill-33) · [Förstudie](docs/AMBR_EVOLVE_FILL.md) · [Prov](TESTING.md#preview-33)

**Nästa utvärdering på telefon.** Prova först fyra korta slag som växer till åtta. Byt mellan svaga och jämnstarka extraslag. Jämför ett längre ljud, två olika chops och en markerad del av frasen. Prova Freeze och Save as Phrase samt en projektkopia. Testa också Thin, Build och Protect från Preview 32, där telefonproven sköts upp.

Bedöm hur placeringen upplevs och om det går tillräckligt snabbt att ställa antal och nivå. Förstudien för Existing finns ovan. Skydd av enskilda tomma steg återstår att bedöma. Nästa uppdatering kräver nytt klartecken.

## Preview 32 · Evolve Activity

**För telefonprov.** [Phrase → Menu → Evolve → Activity](docs/AMBR_EVOLVE.md#activity-32) har sex urval, Thin, Build och Protect. Använd 50 % för att jämföra rytmer och 75 % med 01 och 09 skyddade för att kontrollera att pulsen hålls kvar. Prova även Freeze och Save as Phrase. [Förstudie](docs/AMBR_EVOLVE_ACTIVITY.md) · [Prov](TESTING.md#preview-32)

Transportprovet visade att en tidsstyrd start kunde bli kvar efter Stop. Preview 32 innehåller även en avgränsad rättning av kön.

Lyssna särskilt på gränsen när Build börjar om och hur snabbt Wander ändras. Kontrollera äldre projekt och långa fraser före nästa steg. Förstudien av Fill och Ghost Notes finns ovan. Mutation återstår. Undersök separat stöd för uttryckliga SLI-kommandon. Nästa uppdatering kräver nytt klartecken och en rekommendation om nivå.

## Preview 31g · Beat 1 på vågformen

**För telefonprov.** Justera första slaget på gehör i Sample info från Sample och Instr. Prova främst hur snabbt du hittar ett anslag, om ljudproven är lagom långa och om det går att zooma och panorera utan att flytta ettan. Kontrollera att slagläget går vidare till Beat Chop och Harmony med Follow beat. [Guide](docs/AMBR_EVOLVE.md#beat-marker) · [APK och telefonprov](TESTING.md#preview-31g)

Lyssningsprov för Harmony och tidigare funktioner kvarstår. Ingen ändring av befintliga Evolve-inställningar i fraser.

## Preview 31f · Harmonic Chop

**För telefonprov.** Sample → Chop → Harmony ger två förslag från samma analys. Strict kräver ett tydligt klangbyte. More cuts reagerar även på andra tonförändringar. Follow beat är valfritt när källans tempo är känt. De befintliga snitten ändras först vid Apply. [Guide](docs/AMBR_EVOLVE.md#harmony) · [APK och telefonprov](TESTING.md#preview-31f)

Jämför med Beat och Smart Beat på egna inspelningar. Bedöm hur många manuella rättningar som behövs, särskilt vid stark bas, ackord med fler än tre toner och mjuka övergångar. Fortsatt arbete med Activity och tidigare lyssningsprov står kvar. Automatisk namngivning och urval i Evolve väntar.

## Inför Preview 31f · Harmonic Chop

[Förstudie, källor och mätvärden](docs/AMBR_HARMONIC_CHOP.md) · [Fristående WAV-prov och PDF](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31f-study-zip/AMBR-Preview-31f-Forstudie.zip)

Den fristående förstudien gjordes på 31e. Den finns kvar för jämförelse. Försiktig motsvarar Strict i 31f och Fler snitt motsvarar More cuts.

## Preview 31e · Beat Chop och Smart Beat

I Sample → Chop går det att dela det trimmade ljudet efter källans tempo och första slag. Beat håller jämna avstånd. Smart Beat söker lokala anslag kring samma punkter. Båda använder de vanliga snitten i Phrase. [Guide](docs/AMBR_EVOLVE.md#beat-chop)

**Redo för telefonprov.** [Hämta ZIP](BUILD.md) · [Testresultat](TESTING.md#preview-31e)

Nästa avstämning gäller lyssningsprov med egna raka och löst spelade loopar, upptakt, zoom, Apply och återöppning på Android. Activity och tidigare lyssningsprov står kvar.

## Preview 31d · Gemensam information om samplingen

Sample och Instr delar källtempo, första slag och tonart. Evolve använder dem som utgångspunkt och behåller frasens lokala val. [Guide](docs/AMBR_EVOLVE.md#sample-info) · [Telefonprov](TESTING.md#preview-31d).

Följ upp träffytor, analys av egna ljud och återöppning tillsammans med 31e.

## Preview 31c · Stabilisering och BPM

Utökad tempoanalys i Beat och Instrument, mer återkoppling vid Detect, rättad markering för Song beats och färre omräkningar vid förhandslyssning. [Guide](docs/AMBR_EVOLVE.md#beat-selection) · [Testprotokoll](TESTING.md#preview-31c).

**Nästa avstämning.** Utvärdera egna samplingar på telefon, särskilt svaga slag, ändringar i låttempo och redigering under belastning. Följ upp tillsammans med kvarvarande prov från 31a och 31b. Activity väntar på nytt klartecken.

## Inför Preview 31c · Stabiliseringsanalys

[Analys och rekommendationer](docs/AMBR_STABILITY_PREVIEW31C.md) · [Mätvärden](tools/ambr_stability/preview31_analysis.txt)

**Utrett på 31b.** Föreslagen ordning efter klartecken är att rätta testets initialisering för Ubuntu, rensa inaktuella Beat-markeringar vid tempobyte och följa upp tidsbudget på Android. Behåll CCT 37 och nuvarande ljudbeteende. Telefonprov för 31a och 31b kvarstår. Ingen 31c-APK byggd.

## Preview 31b • Beat Selection

**Redo för telefonprov.** [Guide](docs/AMBR_EVOLVE.md#beat-selection) · [Testprotokoll](TESTING.md#preview-31b) · [Installation](BUILD.md).

Källtempo, justerbar etta och sex indelningar finns nu under Whole Sample. Hear beat 1 låter dig kontrollera en upptakt. Inga nya permanenta knappar i Phrase. Projektets tempo styr fortfarande spelordningen och källans tempo styr positionerna.

**Nästa beslut.** Utvärdera 31a och 31b tillsammans på telefonen. Föreslagen fortsättning är stabilisering av Evolve efter användarens godkännande. Automatisk tidssträckning ligger utanför denna version.

## Förstudie inför Preview 31b • Beat Selection

**Underlag till 31b.** [Förstudie](docs/AMBR_BEAT_SELECTION.md) · [Skiss och guide i ZIP](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31b-study-zip/AMBR-Preview-31b-Beatstudie.zip) · [Prov](TESTING.md#beat-study).

Erbjud Beat intill Free och Transient. Använd samplingens tempo och en flyttbar etta för att dela in ljudet. Projektets tempo fortsätter styra när raderna spelas. Börja med manuellt rutnät, prova rörelser och frysta utsnitt, lägg sedan till ett automatiskt förslag med enkel korrigering. Förstudien är avslutad. Se den genomförda versionen ovan.

## Preview 31a • Transient och Natural Length

**Redo för telefonprov.** [Praktisk guide](docs/AMBR_EVOLVE.md#transient-och-natural-length) · [Testprotokoll](TESTING.md#preview-31a) · [Installation](BUILD.md).

Whole Sample kan välja starter vid anslag och låta varje ljud spela till nästa markerade anslag. Lyssna medan du drar Sensitivity. Freeze och Save as Phrase behåller de valda utsnitten. Spara nya projekt med Transient som kopior för att behålla det äldre formatet på originalen.

**Nästa beslut.** Utvärdera markeringar och ljud med riktiga samplingar samt svarstider vid långa inspelningar. Automatisk placering av startpunkter på beats är ett separat förslag till 31b. Invänta nytt klartecken.

## Preview 31 • Sample Start, Chop Selection och Free Chop

**Redo för telefonprov.** [Praktisk guide](docs/AMBR_EVOLVE.md#prova-free-chop-och-chop-selection) · [Testprotokoll](TESTING.md#preview-31-app) · [Installation](BUILD.md).

Spela valfria utsnitt av en inspelning, välj bland riktiga chops eller flytta startpunkten inom varje chop. Den nya detaljvyn samlar vågform, längd och rörelse i Evolve. Frys valen och spara med frasen eller gör en fristående kopia.

**Nästa beslut.** Utvärdera hörbarhet, precision på liten skärm, Freeze, återöppning och belastning vid samtidiga spår på en fysisk telefon innan nästa version. Invänta nytt klartecken.

### Underlag för beslutet

- [Studie av Sample Start](docs/AMBR_EVOLVE_SAMPLE_START_31.md) · [Första modellen](tools/ambr_start_study/model.html) · [Provresultat](TESTING.md#preview-31).
- [Kompletterande studie av Chop Selection och Free Chop](docs/AMBR_CHOP_SELECTION_FREE_CHOP.md) · [Modell med de tre områdena](tools/ambr_chop_study/model.html) · [Provresultat](TESTING.md#preview-31-chop).

## Preview 30b • Automatisk BPM-detektion

Auto Detect söker puls, tonart och grundton vid samma tillfälle. Lyssna på det trimmade ljudet, jämför Half, Auto och Double eller räkna BPM från känd längd i takter. Set Project BPM kräver Apply och intern klocka. [Användarguide](docs/AMBR_EVOLVE.md#sample-bpm) · [Telefonprov](TESTING.md).

**Utvärdera före nästa uppdatering.** Prova egna loopar med fast och rörligt tempo. Anteckna om uppskattningen blir hälften, dubbelt eller en annan puls. Kontrollera även äldre projekt och långa stereoinspelningar under uppspelning. Sample Start ligger kvar i planen. Rekommendera nivå och invänta klartecken före fortsatt utveckling.

## Preview 30a • Musical Key Detection

**Infört.** Samma Auto Detect för en ensam ton och en musikdel. Sample Key erbjuder dur och parallellmoll, överföring till valfri fras och ett separat val av Project Key. Behåller projektformatet från Preview 30. [Guide](docs/AMBR_EVOLVE.md#sample-key) · [Förstudie](docs/AMBR_MUSICAL_KEY.md).

**Utvärdera före nästa ändring.** Prova egna musikavsnitt på telefonen. Jämför två olika delar av samma inspelning, kontrollera föreslagna tonarter och anteckna när appen borde ha avstått. Mät även svarstid och påverkan på uppspelningen. Sample Start är kvar som nästa planerade område. Rekommendera nivå och invänta klartecken före ny uppdatering.

## Preview 30 • Evolve Pitch

Fem rörelser, skala från Project Key eller ett lokalt val för frasen. Custom redigeras direkt på tonnamnen. [Användarguiden](docs/AMBR_EVOLVE.md#pitch) visar hur du når en bestämd ton från en inspelad grundton. [Telefonprov](TESTING.md) för spelkänsla, tonart, chops och äldre projekt återstår. Sample Start följer efter utvärderingen av tonartsanalys.

## Preview 29 • Root Note

Grundton per samplat instrument. Ange manuellt eller välj Auto Detect, provlyssna på det trimmade ljudet och godkänn med Apply. Inställningen förändrar ingen uppspelning. [Telefonprov](TESTING.md) för oktavfel, trimning, avbrott och sparning. Lyssningsproven för Timing i Preview 28 kvarstår.

## Preview 28 • Timing

Fem rörelser, tre riktningar och två enheter i [Evolve](docs/AMBR_EVOLVE.md). De nya inställningarna och breda tidsförskjutningar i fraskopior sparas i CCT 33. Klassisk Timing behåller den gamla kurvan och de gamla gränserna. Se [telefonproven](TESTING.md) för gränsfall och jämförelser med egna samplingar.

## Preview 27 • Velocity

I [Evolve](docs/AMBR_EVOLVE.md) finns nu Rotate, Wander och Random. Classic behåller tidigare projekts dynamik. Nya lägen hanterar även enskilda Slice-kommandon för chop 109–128. [Testprotokollet](TESTING.md) beskriver mätningarna och hur du jämför skillnaden i en egen mix. Lyssningsprovet på telefon återstår.

## Preview 26 • Evolve på pekskärm

Ny fras börjar neutralt. Androids gestmarginal används för reglagen. Valda anslag räknas vid öppning och partiella urval märks i listan och vid värdet. Prova främst ändlägen och en sparad fras från 25a.

## Evolve • efter Preview 30

Invänta nytt klartecken och rekommendera nivå före nästa uppdatering. Utvärdera särskilt Timing på telefon, tillsammans med Velocity, snabba loopar, Drive, Swing och Drift. Kontrollera hur reglagen upplevs, om anslag som byter ordning hörs tydligt och hur kollisioner låter. Granska övriga horisontella reglage separat.

### Evolve → Pitch • infört i Preview 30

Behåll dagens tonhöjdsområde, Cents, Semi och riktningarna Up, Down och Both. Visa skala och rörelsemönster när användaren trycker på Pitch. Ändringar ska höras från nästa berörda anslag.

1. **Instrument → Root Note, infört i Preview 29.** Ange samplingens klingande ton och oktav vid originalhastighet. Tillåt manuell inmatning och korrigering. Om en inspelad F-ton spelas på C-4 ska skalberäkningen utgå från F. Att ange grundton ska i sig lämna ljudfilen, C-4-hastigheten och befintliga noter orörda.
2. **Instrument → Root Note → Auto Detect, infört i Preview 29.** Analysera det aktiva sampleområdet lokalt på telefonen utanför ljudtråden. Föreslå ton och oktav, visa osäkerhet och låt användaren provlyssna, korrigera, godkänna eller avbryta. Vid otydlig ton, exempelvis brus, slagverk eller ackord, behåll tidigare värde och erbjud manuellt val. För ljud utan säker grundton ska relativa intervall vara möjliga. Hela ackordsamplingen transponeras tillsammans.
3. **Project Key.** Välj gemensam grundton och skala för projektets Evolve Pitch. Låt varje Phrase följa projektet med Inherit eller välja egen grundton och skala, inklusive Free. Ändrad projekttonart påverkar bara ärvande fraser. Återgång till Inherit ska direkt följa aktuell projekttonart. Behåll tidigare projekts fria tonhöjdsrörelse tills användaren väljer skala.
4. **Scale.** Erbjud Free för steglös rörelse, Chromatic för alla halvtoner, Major, Minor, Pentatonic i dur och moll, Blues samt Custom. I Custom väljs tillåtna toner med direkttryck på de tolv tonnamnen. Kräv minst en ton. Respektera riktning och intervall. Visa när inget giltigt mål finns.

| Rörelsemönster | Pitch på markerade noter |
|---|---|
| Rotate | Fördela om tonhöjdsförändringarna i turordning. |
| Random | Ge varje not ett eget slumpat, tillåtet mål per Evolve-cykel. |
| Wander | Låt varje not vandra självständigt från sin föregående ton till närliggande tillåtna toner. |
| Wave | Låt en stigande och fallande rörelse passera genom noterna i frasordning. |
| Together | Transponera alla lika mycket. Välj ett gemensamt intervall som fungerar för alla toner eller visa att ett sådant saknas. |

**Kvar att utvärdera på telefon.** Prova Auto Detect med kända bas- och pianotoner, ostämda ljud, tystnad och ackord. Kontrollera oktavfel, manuella rättelser och avbruten analys vid samplebyte. Testa alla fem mönster med Custom och transponering i Chain. Byt projekttonart med två ärvande fraser och ett lokalt undantag. Kontrollera att chopnumret bevaras, att Freeze och Save as Phrase återger valda toner samt att projekt och instrument kan sparas och öppnas med rätt inställningar.

### Evolve → Sample Start • två förstudier klara, implementation planerad

**Tre områden i samma vy.** Nedan beskrivs Current Chop. [Tillägget](docs/AMBR_CHOP_SELECTION_FREE_CHOP.md) omfattar All Chops för befintliga chops och Whole Sample för tillfälliga utsnitt inom trim. Välj ett område per inställning. Återanvänd de fem rörelserna. Visa Length i ms eller Beats för Whole Sample. Visa Each hit och Each cycle för Random i de två nya lägena. Föreslagen Freeze bevarar senaste spelade region per källrad i dessa lägen. Originalinstrumentets choplista lämnas orörd.

Låt varje markerad not börja på en föränderlig position i sitt ljud. Behåll notens tid i Phrase, originalfilen, trimningen och alla chopgränser. En ändring hörs vid nästa anslag.

- **Intervall och enhet.** Tryck på Sample Start för att välja rörelsemönster, ms eller procent samt lägsta och högsta startpunkt. Mät från början av varje vald chop eller från trimstart för ett odelat sample. Procent följer respektive regions längd. Ett intervall på 10–30 % motsvarar 20–60 ms i en chop på 200 ms och 50–150 ms i en chop på 500 ms.
- **Vågform.** Visa vald region, två dragbara intervallgränser och en separat markör för den faktiska startpunkten vid senaste anslaget. Visa chopnummer och värden i vald enhet. Ge handtagen utrymme från skärmkanterna och stöd nypzoom för finjustering.
- **Individuell rörelse.** Beräkna startläget separat inom varje chop, även när flera noter använder samma instrument. Anpassa för stora ms-värden till spelbart område och visa begränsningen. Starten får aldrig hamna i nästa chop eller efter sista spelbara ljudramen.

| Rörelsemönster | Startpunkt inom intervallet |
|---|---|
| Rotate | Låt olika startlägen rotera mellan de markerade noterna. |
| Random | Ge varje not ett eget slumpat mål per Evolve-cykel. |
| Wander | Låt varje not vandra gradvis från sitt föregående startläge. |
| Wave | Låt startlägena röra sig i en mjuk våg genom frasen. |
| Together | Låt alla följa samma relativa position i sina respektive intervall. |

**Verifiera före integration.** Prova alla fem mönster i båda enheterna med trimmade ljud, mycket korta och olika långa chops samt chop 128. Jämför markören med den verkliga ljudstarten. Kontrollera Duration, Recovery, Bypass, Cancel, Freeze, Save as Phrase, Reset start på en enskild not och återöppning. Bevara ljudet i äldre projekt.

### Evolve → Activity • integrerad i Preview 32

Tryck på Activity för att välja hur markerade anslag prioriteras, riktning och Protect. Behåll programmets noter och volymer. Äldre projekt behåller sitt beteende med Weakest (tidigare Original) eller Follow Velocity och Thin.

| Läge | Hur slagen väljs |
|---|---|
| Weakest | Låt lägst programmerad Volume vila först. Behåll dagens ordning vid lika styrka. |
| Follow Velocity | Prioritera slagen efter beräknad styrka vid maximal Evolve Velocity för aktuell cykel. |
| Random | Slumpa en reproducerbar ordning per utvecklingscykel. Behåll ordningen under återgången. |
| Rotate | Flytta vilorna i turordning mellan de valda anslagen. |
| Wander | Låt varje slags benägenhet att vila förändras gradvis och självständigt. |
| Wave | Låt vilorna röra sig som en våg genom frasen. |

- **Thin** börjar med alla valda slag och glesar ut under Duration. **Build** börjar med det glesa urvalet och tar gradvis in resten av de programmerade slagen. Recovery leder tillbaka till utgångsläget. Off håller slutläget. Visa antalet slag vid start och mål.
- **Protect** låter användaren trycka på enskilda noter för att skydda dem från vila i Evolve Activity. Markera skyddet med en symbol. Behåll minst ett av de valda slagen och alla skyddade slag även vid 100 %. Lämna omarkerade noter orörda. Skyddet påverkar inte andra processer som Mute eller Interaction.
- **Prov.** Jämför först lägena vid 50 % med åtta hi-hats och sedan med skydd på 01 och 09. Testa alla sex lägen i båda riktningarna. Vid 75 % ska Thin gå från åtta till två slag och Build från två till åtta. Testa även fler skyddade slag än målet, enbart skyddade slag, Cycle, Healing, Freeze, Save as Phrase och återöppning.

#### Activity • nya anslag, [Fill](docs/AMBR_EVOLVE_FILL.md) och [Existing](docs/AMBR_EVOLVE_EXISTING.md)

- **Fill** lägger gradvis till anslag på helt tomma steg inom markeringen. Behåll de programmerade slagen.
- **Ghost Notes** ger extraslagen individuellt varierande, lägre styrka inom ett justerbart intervall relativt källans nivå. Prova 15–45 % som utgångspunkt.
- **Mutation** kombinerar tillfälliga vilor på befintliga noter med nya slag på tomma steg. Respektera Protect, avsiktliga Rest, FX och markeringens gränser.

Visa **Source** och styrka för nya anslag när Fill eller Mutation används. **Repeat** upprepar föregående programmerade not med dess instrument och eventuell chop. **Existing** väljer bland befintliga kombinationer av noter, instrument och chops i markeringen. **Scale** väljer en melodisk ton inom projektets skala eller frasens undantag med hänsyn till Root Note. Bevara chopval vid tonhöjdsändring.

Prioritera Fill med Repeat och Ghost Notes, följt av Existing, Mutation och Scale. Håll nya slag tillfälliga under uppspelning. Freeze ska hålla kvar variationen. Först Save as Phrase skriver in slagen i en ny redigerbar kopia. Kontrollera reproducerbarhet, Cancel, Undo, öppning efter sparning, tomma urval, täta slag, långa ljud på samma spår och samspelet med Memory och Healing.

### Evolve → Memory • planerat

Öppna Memory på spåret som ska påverkas. Visa alltid riktningen med spårnummer och namn, exempelvis **T1 Kick → T4 Piano**. Tryck direkt på källan eller effektnamnet för att byta. Hela kopplingen ska gå att skapa, höra och ta bort i Memory utan att öppna Mixer.

| Val | Funktion |
|---|---|
| Source | Välj Self för egna anslag eller ett annat spår som källa. Börja med en källa per koppling. |
| Target | Välj parametern på mottagarspåret. Tryck på + Target för att lägga till fler samtidiga mål. |
| Amount | Dra på varje måls värde för att ställa dess egen riktning och maximala påverkan. Visa tecken och relevant enhet. Noll lämnar grundvärdet orört. |
| Build | Välj hur många källanslag som krävs för full påverkan utan mellanliggande återhämtning. Planerat intervall 1–128 Hits. |
| Healing | Välj återhämtning i Beats eller Bars. Behåll Turns för befintligt beteende vid missade speltillfällen. |

**En källa, flera mål.** Alla mål delar samma minne, Build och Healing. Med Build 8 Hits och Healing 4 Bars kan varje kick gradvis sänka pianots Cutoff, öka Reverb och sänka Pitch. När kicken vilar återgår alla tre mot sina grundvärden. Visa källans anslag, minnets aktuella nivå i procent och status som Building, At limit, Recovering eller Frozen. Skilj varje måls faktiska förändring från inställt maxvärde. Låt användaren jämföra med Bypass och ta bort ett mål utan att övriga återställs.

**Utvecklingsordning.** Verifiera först Velocity, Filter Cutoff och Resonance med två samtidiga mål. Utöka sedan med Pitch, Timing och Sample Start, därefter Activity och Age samt Reverb, Delay, Pan och Saturation. Verifiera styrning och enheter mot ljudmotorn för varje mål. Samordna med Interaction för att undvika dubbel påverkan. Bevara gamla projekts nivåer, frysningar och spårkopplingar.

**Telefonprov.** Låt en testperson koppla T1 Kick till T4 Piano, sänka Cutoff och höja Reverb utan instruktioner. Kontrollera att personen kan identifiera källa, mottagare, riktning och återhämtning med en blick. Prova glesa och täta slag, vila, byte av källa, Freeze, Cancel, Apply, Undo och återöppning. Kontrollera att ett annat spår med samma instrument förblir opåverkat och att inga klick eller ljudglapp tillkommer.

## History • förstudie genomförd

[Motorprov och arbetsflöde](docs/AMBR_HISTORY.md). Föreslagen första funktion är att välja en avslutad takt på ett spår och spara de spelade anslagen i en ny, redigerbar Phrase. Behåll originalet och låt övriga spår vara kvar. En lägesbild vid taktslut missar variationer när Cycle spelar samma rad flera gånger.

Efter telefonprovet av 25a och nytt klartecken rekommenderas **Extra High** för ett isolerat motorprov. Kontrollera tidsgränser, delade fraser, Interaction och kostnaden på ljudtråden före integration. Exakt återställning av hela ljudmotorn får vänta.

## Preview 25a • Stabilisering

De tre problemen från [stabiliseringsanalysen](docs/AMBR_STABILITY_PREVIEW25.md) har åtgärdats i motorn. Unfreeze tar hänsyn till ännu ospelade rader, nya Memory-kopior behåller Interaction-styrkan och statusraden visar senast spelad nivå.

**Nästa avstämning.** Genomför [telefonprovet](TESTING.md) på eget material, gärna också under vanlig redigering med flera spår. Bedöm om ljudet är stabilt och om samspelet låter likadant efter sparning. Avvakta med att integrera History, nya mål och buffertändringar. Rekommendera nivå och invänta klartecken före nästa uppdatering.

## Stabilisering efter Preview 25

[Analys genomförd](docs/AMBR_STABILITY_PREVIEW25.md). Föreslagen ordning efter klartecken med rekommenderad nivå för varje uppdatering.

1. Säkerställ samma nivå efter Unfreeze oavsett när pågående uppspelning startade. Pröva även med delade fraser och förhandslyssning.
2. Bevara hur en kopierad Memory-fras styr Interaction. Utred formatfrågan innan någon ändring av sparade data.
3. Synkronisera statusraden med senast spelade anslag. Bekräfta ljudstabilitet och redigering på telefon före nästa utökning.

## Preview 25 • Memory och Healing för anslagsstyrka

**Implementerad för lyssningsprov.** Varje vald rad får eget minne per spår och fras. Upprepade anslag dämpas. Efter uteblivna slag kan en rad återkomma med en accent medan de övriga ligger kvar. [Reglagen](docs/AMBR_EVOLVE.md), [förstudien](docs/AMBR_MEMORY_HEALING.md) och [den ljudlösa jämförelsen](tools/ambr_memory_healing/model.html).

**Nästa avstämning.** Prova återkomsten med eget material enligt [telefonprovet](TESTING.md). Jämför särskilt en jämn loop med en där Interaction Activity ibland lämnar plats. Bedöm om Memory 60 % och Healing 4 turns är bra startvärden och hur tydligt Freeze fungerar när flera spår delar en fras. Avvakta med fler mål och History tills användaren utvärderat detta. Ny uppdatering kräver eget klartecken och en rekommendation om nivå.

## Preview 24 • Interaction Activity

**Implementerad för lyssningsprov.** I Mixer → Track FX → Interaction kan mottagaren välja Velocity eller Activity. Activity ger plats åt ett annat spår genom att låta svaga slag vila först. En tidigare sampling kan klinga vidare. [Användning och bakgrund](docs/AMBR_INTERACTION_ACTIVITY.md) och [tyst jämförelse](tools/ambr_interaction_activity/model.html).

**Nästa avstämning.** Gör [telefonprovet](TESTING.md) med egna samplingar. Lyssna särskilt på accenter, långa svansar, övergången vid Drift och återhämtningen efter att källan tystnar. Utvärdera innan fler lägen införs. Nästa uppdatering kräver eget klartecken och en rekommendation om nivå.

## Preview 23 • Interaction

Implementerad för lyssningsprov i Mixer → Track FX. Välj mottagaren, källa, Max reduction och Recovery. [Bakgrund och exempel](docs/AMBR_INTERACTION.md). Inställningarna följer spåret och går att spara i projektet. En koppling använder ingen effektplats.

**Nästa beslut.** Utvärdera [telefonprovet](TESTING.md) med egna samplingar. Lyssna särskilt på samtidiga slag och på hur övergången känns när Drift ändrar ordningen. Vänta med fler lägen och nya uppdateringar till separat klartecken.

## Preview 22 • Förenklad Evolve-vy

[Evolve](docs/AMBR_EVOLVE.md) visar aktiva parametrar. Lägg till en via **+ Parameter**, dra direkt på värdet och tryck på namnet för hjälp och extraval. **Freeze** gör det möjligt att spara en fraskopia. Ljudmotorn och projektformatet är oförändrade.

**Nästa avstämning.** Utvärdera med [telefonproven](TESTING.md). Prioritera läsbarhet, kontroll över små ändringar och vägen från en idé till en sparad variation. Length Evolve är uppskjutet. Den senare [förstudien av Memory](docs/AMBR_MEMORY_HEALING.md) utgår från Preview 24.

## Preview 21 • Pitch Evolve

[Pitch i Evolve](docs/AMBR_EVOLVE.md) styr tonhöjden per valt anslag. Prioritera prov med egna samplingar, kombinationen med Sample Start, återöppning och stabilitet med flera spår. Kontrollera även att låga tonhöjder och tätt liggande slag fungerar musikaliskt vid monofon uppspelning. Se [telefonproven](TESTING.md).

## Preview 20 • Spara Sample Start

[Guiden för Evolve](docs/AMBR_EVOLVE.md) beskriver Apply, Cancel, Freeze, Save as Phrase och Reset start. CCT 26 lagrar rörelsen per fras eller en fast startpunkt per not. Preview 19a kan ligga kvar för jämförelse.

**Nästa avstämning.** Utvärdera sparade startlägen, ljudet i korta och transponerade chops och återöppning på Android. Preview 19a har fått lovande första återkoppling. Längre telefonprov av stabilitet och flera samtidiga spår återstår. Inga ytterligare parametrar är beslutade.

## Preview 19a • Stabilisering

Drift och Drift Link tillåter en giltig Slice per komplett sampleanslag. Age har längre klocka och färre beräkningar per ljudram. Se [telefonproven](TESTING.md) och [Drift-guiden](docs/AMBR_DRIFT.md).

Kvar att utvärdera på Android är rätt ljudregion efter byte av chop, långa sessioner med åtta spår, ljudavbrott och CPU-kostnad. Buffertstorleken är oförändrad. Sparat Sample Start följs upp i Preview 20.

## Stabilitetsgranskning efter Preview 19

[Granskningen](docs/AMBR_EVOLUTION_STABILITY.md) omfattar åtta spår, Cycle, Drift Link, Age, Evolve, provlyssning av Sample Start och sparade projekt. Androidprov och lyssning återstår.

**Prioritering inför 19a vid den tidigare granskningen**

1. Återskapa och avgränsa försvunnen Drift vid chop 108 → 128 → 108. Skydda avsiktliga Slice-kommandon, tidigare sparade variationer och länkade spår.
2. Följ upp långsamma ljudbuffertar och kostnaden för Age på Android. Behåll nuvarande buffertstorlek tills mätningarna är gjorda.
3. Hantera äldre slitage i Hits vid mycket lång obruten transport. Mät minneskostnaden först.

Sparat Sample Start kvarstår som ett separat beslut efter lyssningsprovet.

## Preview 19 • Lyssningsprov av Evolve Sample Start

[Guiden](docs/AMBR_EVOLVE.md) beskriver hur två slag kan börja olika långt in i samma ljud och gradvis återfå attacken. Prova med egna ljud. Utvärdera om 5–20 ms ger användbar förändring, om skyddet för korta chops räcker och om anslagen förblir rena under Drift.

**Beslut efter telefonprov.** Om provet godkänns, planera sparade värden per not, exakt fryst kopia vid transponering, ångra, återställning, export och versionshantering. Inget nytt projektformat ingår i Preview 19.

## Förstudie • Evolve Sample Start

[Studien](docs/AMBR_EVOLVE_SAMPLE_START.md) och en [tyst modell](tools/ambr_sample_start/model.html) visar hur valda anslag skulle kunna börja längre in i sin chop. Bevara den nuvarande placeringen i Phrase och använd en säker gräns per ljud. Ett särskilt urval behövs för höga chopnummer som använder Slice FX. Förstudien utgick från Preview 18.

## Preview 18 • Se och förstå Evolve

Evolve visar hur många valda slag som är aktiva nu och vid full effekt. Tryck på parameternamnen för kort hjälp. I Phrase syns vilka slag som vilar och vilka som ändrar styrka eller timing. Freeze, Apply och Save as Phrase har förtydligats inom den befintliga menyn. [Läs guiden](docs/AMBR_EVOLVE.md).

Telefonproven för Freeze och Save as Phrase kan göras samtidigt med Preview 18. Utvärdera tydligheten och känslan i reglagen före nästa beslut.

## Preview 17 • Save as Phrase

[Evolve](docs/AMBR_EVOLVE.md) kan skapa en redigerbar fras av en fryst variation. Kopian tar den valda platsen i Chain. Den behåller instrument, längd, Cycle, nivåer, tidsförskjutningar och vilande slag. Originalet ligger kvar i fraslistan. Telefonprovet för Preview 16 är uppskjutet. Prova Freeze och Save as Phrase tillsammans och utvärdera innan nästa uppdatering.

## Preview 16 • Freeze i Evolve

[Freeze](docs/AMBR_EVOLVE.md) håller kvar en vald tidpunkt i Evolve. Apply sparar den i frasen. Prova att frysa både på väg upp och på väg tillbaka, lyssna på flera varv och öppna en sparad kopia. Kontrollera även delade fraser och Unfreeze under uppspelning. Telefonprovet för Preview 15 är uppskjutet.

## Preview 15 • Follow Velocity

[Evolve](docs/AMBR_EVOLVE.md) kan nu prioritera anslagen efter deras styrka vid full effekt. Original är standard. Prova att växla under pågående uppspelning och lyssna efter en hel återgång. Kontrollera även att valet följer med vid Save As och att äldre projekt behåller sin rytm. Telefonprov och utvärdering återstår.

## Preview 14 • Evolve Activity

[Activity i Evolve](docs/AMBR_EVOLVE.md) låter valda slag vila och återkomma utan att ändra frasen. Prova först Activity för sig och sedan tillsammans med Velocity, Timing och Age. Telefonproven för Timing och Wear i Preview 13 och 13a är uppskjutna.

Förslaget att låta Activity följa Evolve Velocity togs vidare i Preview 15.

## Preview 13a • Wear i realtid

[Age i Instrument](docs/AMBR_AGE.md) visar återhämtningen i Hits även mellan anslag. Kontrollera glesa och täta anslag, frys under vila, jämför med Time och följ upp Evolve Timing från Preview 13 på telefonen. Invänta utvärderingen innan nästa uppdatering.

## Preview 13 • Evolve Timing

Dynamiken i Preview 12a godkändes i telefonprovet. [Timing i Evolve](docs/AMBR_EVOLVE.md) ger nu valda anslag individuella tidsförskjutningar. Jämför först med fast puls, sedan tillsammans med Velocity, Swing och Drift. Kontrollera särskilt täta chops och hur återgången känns. Invänta telefonprovet och ett nytt beslut före Activity. Freeze och Save as Phrase ligger längre fram.

## Preview 12a • Tydligare dynamik i Evolve

[Den nya kurvan](docs/AMBR_EVOLVE.md) håller kvar starka anslag, dämpar andra i olika takt och byter mål efter återgång. Jämför på telefon med Bypass i samma fras vid 25, 50 och 75 %. Utvärdera om de nya startvärdena ger en användbar kontrast och om de svaga slagen försvinner för tidigt. Invänta lyssningsprovet före nästa utbyggnad.

## Preview 12 • Evolve i Phrase

[Velocity, Duration och Recovery](docs/AMBR_EVOLVE.md) är införda för samplade engångsljud och chops. Utvärdera den gradvisa förändringen mot ett fast Humanize-förslag på telefon. Kontrollera att markerade anslag förändras, skyddade anslag låter som tidigare och att återgången känns användbar. Timing och Activity väntar på nytt beslut.

## Tidigare förstudie • Phrase Aging

[Studien och beslutsunderlaget](docs/AMBR_PHRASE_AGING.md) är klara. Utvärdera Preview 11 på telefon. Förslag för nästa lyssningsprov är Evolve med gradvis Velocity på valda källrader, separat aktiv tid per spår och fras samt återgång. Jämför med en fast Humanize-variation. Pröva Timing och Activity separat efter utvärdering. Ingen ny appfunktion är beslutad.

## Preview 11 • Age över tid

- Infört Time och längre Recovery per samplat instrument med minne per spår och chop. Hits är förvalt. Soft, Digital och Unstable är justerade.
- Nästa kontroll på telefon är långa loopar, hörbar balans mellan typerna och återgång efter Freeze. Se [Age-guiden](docs/AMBR_AGE.md).

## Preview 10a • Redigera efter steg 16

Rättat radval i långa Phrases. Prova först två olika chops på steg 16 och 17. Kontrollera sedan sista steget i en åtta takter lång Phrase, Undo och återöppning på telefon. Fortsätt med lyssningsprovet för Age när radvalet fungerar.

## Preview 10 • Fånga Age

[Freeze, Reset och Print](docs/AMBR_AGE.md) finns i instrumentets Age-vy. Prova att frysa flera chops, byta mål och använda en utskriven chop i Phrase. Kontrollera återöppning med både det frysta instrumentet och den nya WAV-filen. Prioritera lyssning och Androids filhantering på telefon före nästa beslut.

## Preview 9 • Kombinera fyra typer av Age

[Prova Soft, Warm, Digital och Unstable](docs/AMBR_AGE.md) var för sig och tillsammans på korta och långa ljud. Kontrollera hur tydligt styrkorna hörs, hur snabbt det går att blanda två typer och om samtliga åtta spår kan spelas stabilt. Utvärdera på telefon före nästa uppdatering.

## Preview 8 • Age i Instrument

Första versionen av [Age](docs/AMBR_AGE.md) ger varje kombination av instrument, spår och chop en egen historik. Utvärdera hörbarhet, återhämtning vid olika tempon och Bypass på telefon. Jämför belastning med och utan Age på åtta spår. Telefonprovet för Preview 7 kan göras samtidigt. Ta ställning till vidare arbete efter lyssningsprovet. Freeze, Print och permanent sparad historik ingår inte i Preview 8.

## Preview 7 • Rate och Full Cycle

Lyssna på hur två spår möts efter en hel förskjutning. Prova först en takt, sedan en hel Chain med olika fraslängder. Jämför Repeat med Bounce och kontrollera att följare på 100 % håller ihop. [Instruktioner för Drift](docs/AMBR_DRIFT.md). Nästa beslut gäller känslan vid liveändringar och begripligheten hos de två nya lägena. Utvärdera på telefon före nästa utvecklingssteg.

## Preview 6 • Drift Link

Riktad Drift godkändes i den första utvärderingen på telefon. Nu kan flera spår följa en gemensam rörelse med individuell styrka och riktning. [Prova Follow](docs/AMBR_DRIFT.md) med kick och bas. Utvärdera om det är lätt att välja källa, koppla loss och återfå den egna inställningen. Kontrollera även inspelad timing, Continue, direkta ändringar och CPU-belastning på telefon. Fortsatt utveckling av Interaction och Audio Aging väntar på beslut.

## Preview 5 • Riktad Drift

Preview 4 gav mätbara men subtila skillnader på virveln. I [Preview 5](docs/AMBR_DRIFT.md) kan ett spår gå före, släpa efter eller pendla. Prova först en halv beat över två takter och välj Hold. Jämför sedan Bounce och Continue med stadig kick, gärna över en Chain-gräns.

**Nästa beslut** gäller musikalisk kontroll, hörbarhet och hållbar ljudprestanda på telefon. Utvärdera även övergången tillbaka till grundpulsen efter lång Continue. Invänta återkoppling innan fler ljudfunktioner införs.

## Preview 4 • Drift

[Förstudien](docs/AMBR_DRIFT.md) ledde till en första version av Drift för anslag på varje spår. Fast puls är standard. Jämför samma korta sampling med och utan Drift i Phrase → Menu → Drift. Prova först 12 ms, 2 Beats och 35 % Return. Bedöm om små rörelser ger mer liv över flera takter utan att rubba grundpulsen.

**Nästa beslut** gäller lyssningsprovet, täta anslag och stabilitet med flera spår på telefon. Åtgärda eventuella problem innan funktionen breddas. Audio Aging, fri hastighet och andra mål för Drift väntar på separat beslut.

## Preview 3 • Bars och Beats

Utvärdera om tidsangivelserna och skillnaden mellan Continue och Restart är begripliga på telefon. I 4/4 motsvarar ett slag fyra steg, en takt sexton. Cycle hör fortfarande till en Phrase. Beslut om en separat funktion för hela spåret väntar på utvärderingen.

## Pågår • Loop Engine i Phrase

Första försöket heter Cycle. Låt fem steg gå runt över en fras på sexton steg. Välj mellan att börja om och att fortsätta när nästa fras tar vid. Lyssna mot ett vanligt trumspår. Bedöm om pulsen är lätt att följa, om det är tydligt vilka rader som spelas och om resultatet håller vid sparning och export.

Preview 1 med variabla längder och 7h finns kvar som referenser. Telefonproven är uppskjutna. Se [testlistan](TESTING.md). Utvärdera egna låtar innan nästa större steg. Fri hastighet, riktning, fler mål för Drift och Aging väntar.

## 1. Efter den samlade ljudkontrollen

- På användarens begäran genomfördes datorproven medan telefonprovet för 7c.1 väntar. Se [protokollet](TESTING.md) och [effektkatalogen](FX_CATALOG.md).
- 7d inför skydd mot oavsiktliga stopp i GRV och GGR, tecken för LST och nivåvarning för Compressor. Telefonprov av 7d återstår.
- Projektskydd enligt avsnitt 3 A är påbörjat i 7e. Fortsatt prov av övriga effekter prioriteras efter konkreta problem i användarens musik.

- I 7c verkade Rate fungera. Drive upplevdes som svag även vid hög inställning. I 7c.1 provas en ny nivåanpassad kurva på nya Saturation-platser. Lyssna på egna samplingar när telefonprov är möjligt.

- I 7b.2 upplevde användaren liten skillnad mellan resonanslägena och önskar återkomma senare. Behåll både AMBR och Legacy.
- Testa Mixer → Track FX enligt [telefonprotokollet](TESTING.md). Utvärdera reglage, förbikoppling och användbarhet med egna ljud.
- Variabel Phrase-längd provas på separat gren.

## 2. Slutför effektarbetet

**Utvärdera varje steg innan nästa startar.** Använd samma testljud och samma lyssningsnivå mellan versionerna så att det går att avgöra vad som blev bättre.

### Preview 7b–7b.2 · Resonans och nivåer · High · pausat efter telefonprov

- **061.** Undersök samspelet mellan Filter cutoff (SCF), Resonance (SRS) och samplets nivå (SVL). Kontrollera filtret både på och av. Gör det tydligt när ett avstängt filter förklarar utebliven effekt.
- **062.** Mät vid låg, mellanliggande och hög inställning med virvel, bas och ett uthållet ackord. Jämför klang vid liknande upplevd ljudstyrka. Kontrollera oavsiktliga nivåsprång, överstyrning och fördröjning medan reglaget dras.
- **063.** Anpassa reglagets känslighet där mätning och lyssning visar behov. Behåll sparade värden, exakt inmatning och äldre låtars klang. Ändringar i ljudmotorns beteende kräver eget beslut och jämförelseprov.

**Godkänn när** resonansen går att finjustera under pågående ljud, från subtil till tydlig verkan, utan oönskade extratoner. Clear FX, Undo, Preview och återöppning ska ge rätt resultat.

### Preview 7c–7c.1 · Saturation och Bitcrusher · High · nytt telefonprov av Drive återstår

- **064.** Granska befintlig Saturation. Jämför Drive, Tone, Level och Mix med trummor, bas och harmoniskt material. Separera önskad färgning från oavsiktlig höjning av utgångsnivån.
- **065.** Granska Bitcrusher. Kontrollera att bitdjup, hastighetsreduktion och ton ger begripliga, hörbart skilda resultat. Behåll finjustering även nära det rena ljudet.
- **066.** Prova båda effekterna individuellt och i kedja. Kontrollera Mix vid 0, 50 och 100 %, bypass, snabba drag och sparade projekt. Dokumentera avsiktlig distorsion och oönskad klippning separat.

**Godkänn när** ren signal och full effekt går att jämföra utan omstart, oanvända spår är oförändrade och båda effekterna har ett användbart reglerområde.

### Efter 7c.1 · Samlad ljudkontroll · High · datorprov genomfört

Gå igenom övriga effekter i katalogen. Markera vilka som mätts, lyssnats på eller behöver rättas. Spela en låt med åtta spår, korta chops och långa ljud. Ändra FX, EQ, tempo och instrument, spela in ett spår och öppna projektet igen. Prioritera tappade noter, avbrott och projektfel. Om allt håller räcker ett dokumenterat resultat.

## 3. Säkra vägen från ljud till låt

**Prioritera ett arbetsmoment i taget.** Kontrollera först vad som redan fungerar. Välj den första påvisade bristen som påverkar många låtar eller riskerar att förstöra användarens arbete.

### A · Skydda låtar vid uppdateringar

- **7e genomfört i kod.** Skydd vid saknade ljud, kontroll av arkivposter och säkrare filbyte i vald arbetsmapp. Telefonprov samlas för senare utvärdering.
- **Kvar i A.** Kontrollera överföring mellan separata Androidpaket, återställning på enhet och uppdatering med samma signeringsnyckel. Behåll tidigare versioner under övergången.

- Verifiera New, Save, Save As, autosparande, återställning efter avbrott och flytt av projekt med tillhörande samplingar. En saknad ljudfil får inte leda till tyst överskrivning.
- Planera permanent paketnamn, säker nyckelbackup och signerade uppdateringar redan under 0.2. Dagens separata testpaket kan ha egna lagringsplatser. Testa två byggen med samma paket och nyckel samt en säker väg från äldre testpaket.

### B · Spela in eller hämta ett ljud direkt i Phrase

- **7f genomfört i kod.** Långtryck på en tom Note eller Instr följt av Load sound eller Record använder nästa fria instrument. Även import via den vanliga Instr-vyn återgår till sitt steg. Bakgrundskopiering och kortare ljudpaus införda. Datorprov finns i TESTING.md.
- **Kvar i B.** Ta tid på telefon, prova ljudkällor och kabelbrott. Användaren har skjutit upp dessa prov.

- Kontrollera Line In med den faktiska USB-C-anslutningen, telefonmikrofon, signalstart och manuellt stopp. Vid kabelbrott ska tagningen bevaras och inspelningen stoppas utan tyst byte till mikrofon.
- Prova WAV, skärminspelning, andra ljud- och videoformat samt återgång till vald cell. Behåll snabb provlyssning och filhanteraren där den fungerar. Mät sökning och import av stora filer medan låten spelas.
- Målet efter beviljade behörigheter är högst två handlingar från instrumentcellen till att Line In är redo eller biblioteket är öppet. Mät även hela vägen till första spelbara noten. Redovisa Androids systemdialoger separat.

### C · Bygg en låt och få ut den

- **7g genomfört i kod.** Datorprovet från chops via en upprepad fyrtakters Chain till återöppnad låt och WAV hittade fel vid export av separata spår. Gemensam startrad, individuell fillängd och felhantering är rättade. Se TESTING.md.
- **7h genomfört i kod.** Förstudien visade att tomma startrader utelämnade spår och att en fast väntan på en takt gav för tidig insats efter ett fyrtakters intro. Rest infogar en uttrycklig paus i den valda cellen med bibehållna Song-regler. Efter återöppning verifierades en sen insats i Song, WAV och Stems.
- **Kvar i C.** Lyssna på egna låtar, prova Rest med olika långa Chains och kontrollera lagring på telefon. Telefonproven är uppskjutna.

- Trimma, zooma och flytta markörer. Prova Equal, Threshold, Lazy och Manual. Kontrollera att två angränsande chops samt nummer 64, 65 och 128 fungerar efter återöppning. Chops väljs med noter på samma instrument.
- Bygg fyra takter i Chain, arrangera i Song och gör en variation med Make unique. Kontrollera Repeat, Duplicate, Undo, spårnamn, mute och solo.
- Prova resampling av valt spår samt export av sampling, låt och separata spår där det stöds. Jämför längd, tonhöjd, svansar och nivå. Spårinspelning i 7a tar med spårets egna effekter. Gemensamt delay och reverb tillkommer senare i mixen.

**Beslut efter helhetsprovet.** Rätta blockerande fel först. Om kärnflödet håller väljs ett avgränsat nästa arbete utifrån telefonprov och lyssning. Variabel Phrase-längd ingår i sequencerarbetet för 0.3 tillsammans med Tables och instrument. Utvärderingen av 0.2 återstår före godkännande av 0.3.

## 4. Ge AMBR en egen musikalisk riktning

**AMBR · Adaptive Music Beyond Repetition.** Låt lyssningen avgöra om en idé hör hemma i appen. Allt i den här delen är valbart och föreslaget. Traditionell uppspelning ska fungera oförändrat när experimenten är avstängda.

### Första beslutet · Lyssna före integration

Öppna AMBR-Lab.html och välj X, Y eller Lika bra innan ordningen avslöjas. Jämför sedan fast klang, delat minne och eget minne per chop. Prova en egen trumma och en musikfras. Spela A tätt, låt B ta över och lyssna på A efter två takters vila.

**Välj Age om** pauserna och upprepningarna hjälper dig att forma låten och du vill spara resultatet. Om fast klang räcker prioriteras instrument, Tables och mixer. Förstudien kan utvärderas separat medan 7a provas.

### Förslag till små försök

1. **Age per chop · High.** Börja med ett instrument på ett spår. Upprepade anslag mjukar upp just den spelade regionen. Oanvända delar återhämtar sig. Provlyssning ska inte förbruka minne. Skydda originalsamplet.
2. **Freeze, Reset och Print · genomfört i Preview 10.** Lås ett användbart tillstånd, återställ med möjlighet att ångra och spara vald chop på en ledig plats. Prova att samma startbild ger samma förlopp efter sparning och öppning. Visa åtgärderna i den öppna effekten.
3. **Drift eller Loop · välj efter lyssning.** Prova först långsam nivåvariation på hi-hat mot en fast kick. Jämför med Humanize. Alternativt får en femstegsfigur fortsätta över sexton steg. Efter fem takter möts starterna. Prova omstart, fortsatt fas, Chain-byte och export före friare hastighet och riktning.
4. **Phrase Aging och musikaliskt minne.** Pröva skyddade noter, begränsad förändring av timing, nivå och sample start samt gradvis återgång. Spara användarvalda variationer i nya Phrases. Utvärdera History, Mutation och Healing före Interaction, Inheritance och Generations.

**Teknisk gräns.** Håll original, föränderligt minne och uppspelning åtskilda. Spara reproducerbara startvillkor. Testa 0 %, frysta lägen, kopiering, hopp och export. Mät CPU, minne och ljudavbrott. Välj Extra High om försöket kräver ett gemensamt ingrepp i schemaläggning och projektformat. En generell Evolution Engine övervägs först när flera prov har visat nytta.

## 5. Behåll hela grundplanen

**Versionerna nedan samlar kvarvarande krav.** Flera funktioner finns redan i 0.2.8. Verifiera dem i sitt sammanhang och komplettera där det behövs. Inga grundkrav stryks och inga datum utlovas.

### 0.3 · Variabel Phrase-längd · Preview 1

- **Phrase → Menu → Length.** Välj 1–128 steg per Phrase. Standard är 16. Snabbval för 4, 8, 16, 32, 64 och 128. Vid fyra steg per slag i 4/4 ger 64 steg fyra takter i en enda Phrase.
- Förläng med tomma steg eller upprepa befintligt mönster. Behåll noter och parametrar. Varna innan en förkortning tar bort data. Stöd avbryt, Undo, Redo och Make unique för delade fraser.
- Markera grupper om fyra och sexton steg. Anpassa rullning, flerval, kopiering, Autofill, Swing, Humanize och Microtiming till den valda längden.
- **Godkänn när** Chain och uppspelning följer frasens faktiska längd, spår med olika längder håller gemensam puls och sparning, återöppning och export bevarar resultatet. Äldre projekt ska fortsätta spela med 16 steg.

### 0.3 · Loop Engine · Preview 2

- **Phrase → Menu → Cycle** upprepar de första 1–128 stegen inom vald Length. Off är förvalt. Originalraderna finns kvar. Continue behåller fasen genom intilliggande fraser med samma cykel. Restart börjar från ettan.
- **Godkänn när** fem mot sexton sammanfaller igen efter 80 steg, Stop och Play börjar om, andra spår håller sin puls och ett sparat projekt och dess WAV låter som den spelade sekvensen. Kontrollera även delade fraser.
- Prova även tillfällig Timing under uppspelning och äldre HOP-kommandon. Kontrollera att normal uppspelning fortsätter på övriga spår.
- Behåll separat styrning av transportens Loop. Överväg valbar startpunkt först om stegen i början av frasen begränsar arbetet.

### 0.3 · Övrig sequencer, instrument och Tables

- Behåll Song, Chain och Phrase, sex textflikar, engelska reglagenamn, decimalvärden och Amber. Förbättra läsbarhet, radhöjd och valbara kolumner. Använd kort tryck, dubbeltryck, långtryck och direkt dragning. Undvik fler permanenta knappar.
- Kontrollera flermarkering, Autofill, Swing, Microtiming, Humanize och grafisk EQ på not, instrument och master. Testa ettan i en loop, gemensamma justeringar samt Apply och Cancel under uppspelning.
- Bevara Tables och befintliga FX-kommandon. Gör tabelleditorn och instrumentparametrarna direkt åtkomliga vid behov. Verifiera kopiering, duplicering, radering, provlyssning och äldre projekt utan att förlora avancerade funktioner.

### 0.4–0.6 · Sampling och produktion

- **0.4** Slutför format- och enhetsproven, mono och stereo, nivåer, tröskel, medhörning, filväljare och delning. Kontrollera särskilt vald fysisk ingång.
- **0.5** Verifiera vågformsredigering, historik, alla chopmetoder, notval, slice-tilldelning och automatisk Phrase. Behåll originalet och undvik onödiga ljudkopior.
- **0.6** Slutför instrument, mixer, EQ, sends, resampling, projektflytt och export. Utvärdera intern Android-inspelning där systemet och källappen tillåter det.
- **Split stems** är experimentell frekvens- och transientuppdelning. Jämför mot kända separata trummor, bas, sång och övrigt. Mät läckage och lyssna innan kvaliteten bedöms. En eventuell ny modell kräver licens-, minnes- och offlineprov.

### 0.7 och föreslaget 1.0-mål

Prova långa låtar, åtta samtidiga spår, tillgänglighet, skärmstorlekar, latens, batteri och minne på flera telefoner. Före bred distribution krävs fungerande uppdatering med bibehållna projekt, licensgranskning, installationsguide och separat godkännande.

## 6. Så väljer vi nästa uppdatering

**Utgå från vad som händer i en riktig låt.** Ta en sak i taget. Ett godkänt telefonprov avslutar ett provsteg. Inför varje ny uppdatering ska omfattningen sammanfattas, lägsta lämpliga resonemangsnivå motiveras och användaren tillfrågas om start. Vänta på ett uttryckligt startbesked.

### Prioritet när flera saker konkurrerar

1. **Risk för förlorat arbete eller hörbara fel.** Felaktig sparning, fel ingång, tappade noter och ljudavbrott går först.
2. **Återkommande hinder.** Åtgärda en uppgift som ofta kräver omvägar. Jämför antalet handlingar och risken för fel före och efter.
3. **Förbättra ett befintligt musikverktyg.** Utgå från ett ljud eller en musikalisk situation där verktyget är svårt att styra. Behåll fungerande genvägar.
4. **Pröva en ny idé.** Beskriv först vilken musikalisk handling den möjliggör. Jämför mot den enklaste befintliga lösningen och behåll försöket separat tills nyttan har visats.

### Välj nivå efter risk och omfattning

- **Low** för en liten textändring eller en uppdaterad testlista.
- **Medium** för en avgränsad ändring av en pekvy utan ändrad ljudbehandling.
- **High** för ljudbehandling, mätning, signalvägar eller flera samverkande gester. Rekommenderas för 7b eftersom filter och nivåer måste bedömas tillsammans.
- **Extra High** för förändringar som samtidigt berör tidsstyrning, delade referenser och kompatibilitet med sparade projekt.

### Varje kodleverans

- Läs projektreglerna och berörd kod. Bygg efter större ändringar. Kör riktade tester och regressionstester. Kontrollera Androidbygge, signatur, paket och installation där testmiljö finns.
- Leverera APK och en kort avprickningsbar testlista för användarens egna ljud. Behåll färdiga testlåtar internt. Redovisa automatiska resultat, emulator, fysisk telefon och extern ljudingång separat. Markera oprövade delar.
- Uppdatera dokumentation och kända begränsningar. Be om utvärdering innan nästa etapp. Behåll offlinefunktion, originalprojektens kompatibilitet och musikfunktionerna. Ett borttaget krav kräver godkännande.

### Underlag för 7b.1

[Specifikation](SPECIFICATION.md) · [Testprotokoll](TESTING.md) · [Kända begränsningar](KNOWN_ISSUES.md) · [Effektkatalog](FX_CATALOG.md) · [Arkitektur](ARCHITECTURE.md) · [Installation](BUILD.md) · [Licenser](LICENSE_NOTES.md) · [Ändringslogg](CHANGELOG.md)

## Historik och tidigare detaljkrav

Avsnitt 1–6 ovan anger dagens ordning. Här nedanför finns tidigare provsteg, krav och vägval. Äldre versionsförslag och teststatus beskriver läget när de skrevs. Vid motstridiga uppgifter gäller den aktuella planen och senaste dokumenterade test för respektive funktion.

<details>
<summary>Visa tidigare utvecklingsplan, inklusive punkterna 001–060</summary>

## Tidigare utvecklingsplan

Android · Arbetsversion 0.2.8 Preview 7a

Inför varje uppdatering ska ändringarna sammanfattas, en resonemangsnivå rekommenderas och användaren tillfrågas om start. Vänta på ett uttryckligt startbesked. Godkännande av ett förslag räcker inte.

### Preview 7a – Delay och Reverb i Phrase, telefonprov återstår

- 058. Ändra mängden eko och rum på en ljudande not under uppspelning eller separat provlyssning. Bevara effektens utklingning.
- 059. Låt reglaget följa signalnivån. Visa procent och behåll direktinmatning 0–255. Förklara skillnaden mellan note delay och echo.
- 060. Jämför projekt från 6p, kontrollera Clear FX, Undo, korta och långa ljud. Utvärdera 7a innan något nytt steg startas.

Förslag till senare beslut är resonans och nivåhantering i 7b, därefter Saturation och Bitcrusher i 7c. Variabel Phrase-längd ligger kvar för senare utvärdering.

### Preview 6p – orientering och läsbarhet, positivt telefonprov

- 055. Visa Chain-nummer vid spåret och markera delade Phrases i notvyn. Visa tillfälliga råd i rubriken när uppspelningen står still.
- 056. Skilj på lediga platser och laddade instrument, visa ingångsvalet och ange om radering gäller not, steg eller hel rad.
- 057. Anpassa rader och träffytor till tillgänglig höjd. Prova navigering, markering, menyer och egna projekt på telefon innan nästa steg.

### Preview 6o – hela Song-rader, positivt telefonprov

- 052. Långtryck på radnumret öppnar en egen meny för samtliga åtta spår. Cellmenyn och spårnamnen behåller sina gester.
- 053. Repeat återanvänder Chain-nummer. Duplicate och Paste ger egna Chains med delade Phrases. Copy behåller radens innehåll i ett eget urklipp.
- 054. Insert och Delete flyttar rader och markeringar tillsammans. Skydda sista raden, stoppa om lediga nummer saknas och samla varje ändring i ett ångringssteg.

### Preview 6n.2 – decimal numrering och spårnamn, positivt telefonprov

- 049. Tilldela lediga nummer per spår i Song, Chain och Phrase. Bevara befintliga nummer och möjligheten att dela material mellan spår.
- 050. Följ samma ordning för Duplicate, Paste och Make unique. Testa full serie och upptagna nummer i båda projektlägena.
- 051. Döp spår med långtryck på rubriken i Song. Visa namnet i bland annat Song och Phrase. Testa Undo, Redo och sparning.

### Preview 6n.1 – arrangera med provlyssning, telefonprov återstår

- 046. Välj Chains i Song och Phrases i Chain. Visa aktuellt spår först, följt av andra spår och material utan placering.
- 047. Prova ljudet med ett tryck, placera med dubbeltryck och öppna befintligt material med långtryck. Behåll sifferinmatning och åtgärdsmenyn på rutnätet.
- 048. Visa namn och längd. Spara egna namn med låten. Testa äldre projekt, delade referenser, Undo och Redo.

### Preview 6n – Make unique, positivt telefonprov

- 043. Markera delade Phrases med en stjärna i Chain och visa Make unique vid långtryck.
- 044. Frikoppla en vald Phrase på samma plats. Dela upp en återanvänd Chain endast för den aktuella Song-cellen. Bevara instrumentreferenser och längd.
- 045. Bekräfta att delningen kan återställas och göras om i ett steg samt att oberoendet består efter sparning och återöppning.

### Preview 6m – spårbyte i Phrase, positivt telefonprov

- 040. Tomma spår öppnas i Phrase utan att allokera innehåll. Minns markör, kolumn och rullning. Behåll valda instrument per spår.
- 041. Skapa Chain och Phrase vid första redigering och behåll pågående uppspelning. Prova ångra och gör om.
- 042. Direkt import eller inspelning från tom Note-cell med återgång till rätt steg. Skydda instrumenttilldelning från oavsiktliga noter.

### Preview 6k1 – telefonprov godkänt

- Genomfört i kod. Direktredigering av tomma spår, New, Deselect, Cancel, val av resamplingsspår, trimprecision, Threshold, Lazy, choploop, historik och samma volymskala.
- Användaren bekräftade att angränsande chops fungerar. Önskemålet om fortsatt förenkling av Song, Chain och Phrase ledde till 6l.

### Preview 6k – genomfört, telefonprov återstår

- 037. Spela hela samplet eller valt område med Play i Sample. Håll Loop oberoende av låt och instrument.
- 038. Låt uppspelningen följa start och slut redan under drag. Bevara positionen när den ryms. Hantera avbrott, bekräftelse och historik.
- 039. Behåll zoom, trimning och de fyra chopmetoderna. Kontrollera källhastighet, looplängd och markörens position.

### Preview 6j – genomfört, telefonprov återstår

- 034. Visa en gemensam EQ-kurva för tre band på en logaritmisk axel från 20 Hz till 20 kHz. Dra punkterna och justera Q för varje band.
- 035. Förhandslyssna på markerade noter, instrument eller master i realtid. Bypass, Reset, Apply och Cancel ingår. Behåll äldre projekt och spara Q även per not.
- 036. Visa den utgående stereomixens spektrum bakom kurvan. Jämför kurvan med uppmätt respons och testa pekning, byten mellan nivåer och pågående uppspelning. Kontrollera CPU-belastning och ljud på fysisk Android när telefonproven återupptas.

### Preview 6i – genomfört, telefonprov återstår

- 031. Förhandslyssna på Timing för en not eller flera steg och på Swing i Selection, Track och Global. Bekräfta eller avbryt utan att starta om låten.
- 032. Variera Timing, Velocity och befintliga OFF-tider per not. Behåll Feel för rytmiska betoningar med grundvärdet noll. Styr riktningen med Eager.
- 033. Dra direkt över värden och jämför tre stabila Humanize-förslag med originalet. Kontrollera ljudet för Apply, Done och Cancel med renderade samplingar.

### Preview 6h – genomfört, telefonprov uppskjutet

- 026. Centrera startskärmen och använd samma versionsnummer som Androidpaketet.
- 027. Behåll namn, ändringsmarkering och Save i Song. Visa tolv rader i Chain. Tryck på aktiv Chain-flik för direkt spårval.
- 028. Visa nio steg i Phrase även med piano eller chopval öppet. Enskild Timing nås via radnumret, gemensam Timing via markeringen.
- 029. Förenkla fotraden i Instr och behåll Pool i avancerade verktyg.
- 030. Provlyssna direkt på vågformen, undvik dubblerade kontroller och utöka vågformen i Manual och vid återgång till Phrase.

### Preview 6g – implementerat, telefonprov återstår

- 023. Separera tryck, långtryck och vertikal scrollning i Phrase, Song och Chain. Behåll sidbyte i Song och Chain.
- 024. Markera från radnumren i Phrase. Scrolla automatiskt vid båda kanterna och kombinera flera markeringar.
- 025. Provspela direkt och sätt C4, valt instrument och volym 100 på en tom notrad. Bevara befintliga fält och chopval.

### Föreslagen fortsättning efter utvärdering

1. **6p** – utvärdera navigation. Spårnamn är införda i 6n.2.
2. **7** – individuell Phrase-längd 1–128 med 16 som standard, snabbval, duplicering, förkortningsvarning och gruppering. Verifiera äldre projekt, markering, kopiering, timing och synk mellan kedjor innan leverans.
3. Därefter föreslås 8 effekter, 9 Tables och instrument, 10 mixer och export, 11 användbarhet, 12 prestanda och 13 Stem separation. Granska Split stems med kända separata källor före eventuell flytt till Edit audio. Dokumentera faktisk separation av drums, bass, vocals och other.

### Preview 6f – implementerat, telefonprov återstår

- 019. Identifiera USB-ljudingång och välj Line In eller Mic automatiskt. Behåll manuellt val och resampling. Stoppa och bevara inspelningen vid urkoppling.
- 020. Ta bort New slot och skydda tidigare samplingar vid inspelning och import.
- 021. Ge vågformens markörer inåtvända handtag, större greppytor och plats för Androids kantgester.
- 022. Samla trimning och chopping direkt i Sample. Behåll återställning, provlyssning, ljudbearbetning och export.

## Målet

Gå från Line In, ett ljud i telefonen eller en skärminspelning till en spelbar not utan att tappa platsen i låten. Song ordnar kedjor, Chain ordnar fraser och Phrase innehåller noter och instrument. Samplern och filväljaren ska kunna öppnas från den cell som ska få ljudet.

SPECIFICATION.md innehåller grundkraven. Den här planen ändrar ordningen och preciserar pekflödet. Inga grundkrav tas bort. Versionerna är etapper för provning, inte utlovade datum. Varje större fas kräver utvärdering innan nästa startar.

## Beslut för hela projektet

- Behåll originalets ljudmotor, effekter, instrument, låtformat och musikaliska beteende. Dokumentera och testa nödvändiga avvikelser. Kontrollera beroenden enligt LICENSE_NOTES.md före tillägg. Ableton Link förblir undantaget tills rättigheterna är klarlagda.
- Android i stående läge, offline, utan konton, annonser eller abonnemang. Amber Terminal med läsbar text, hög kontrast, få ramar, synlig markör och andra signaler än färg. Sikta på 48 dp och justerbar text och radhöjd.
- Sex textflikar i två rader. Tryck på texten eller cellen. Visa verktyg när de behövs. Ingen obligatorisk Edit, SHIFT, D-pad eller knappkombination. Bevara spår, rad, markering och scrollposition vid återgång.
- Endast kort tryck, långtryck och dubbeltryck som tryckgester. Aldrig trippeltryck. Två olika val, exempelvis öppna listan och välja en fil, är separata handlingar. Undvik även onödiga mellanvyer. Scrollning, dragning och nypzoom är komplement. Viktiga funktioner ska ha åtkomliga alternativ.
- Koala är referens för snabbt arbete med ljud. ChooChoo styr hur musiken lagras och spelas. Chops väljs med noter i Phrase på ett och samma instrument.
- Line In ansluts med användarens befintliga 3,5 mm till USB-C-kabel. Den fungerar enligt användaren i Koala. Androids identifiering, faktiskt kanalantal, nivåer och fördröjning måste mätas i Touch. Inget antagande om stereo eller viss enhetsmodell.
- Ingen automatisk övergång från kabel till mikrofon. Visa vald och verifierad källa. Vid frånkoppling ska appen stoppa och bevara användbar inspelning. Inspelningsbehörighet begärs när den behövs. T1–T8 är interna spår och hör hemma under resampling.

## Vad som finns

| Version | Genomfört | Kvar att bekräfta |
|---|---|---|
| 0.1 | Androidbas, separat paket, byggflöde, licensgenomgång, ljud och projekt. Användaren har provat start, syntljud, spara och öppna. | Permanent signering, uppdatering och kabelprov |
| 0.2.0–0.2.2 | Stående pekvyer, Amber, filimport, sampleförhandslyssning, mixer och stegverktyg. Användaren bekräftade WAV-import via Files. | Direktimport, telefonlayout och ljud under redigering |
| 0.2.3 | Song, Chain och Phrase separerade. Redigering i vald cell. | Delade fraser och återgång i riktiga låtar |
| 0.2.4–0.2.5 | Direktval på None, typ och namn. Kort tryck på Instr för nummer och långtryck för ljudlista. | Fysisk pekprecision och typbyten |
| 0.2.6 | Testkandidat för kabelinspelning, dubbeltryck för WAV och direkt tilldelning i Phrase. | Se TESTING.md. Varken kabeln eller inspelningskvaliteten är verifierad på telefon. |

## Så ska arbetet gå till

| Utgångspunkt | Kort tryck | Långtryck | Dubbeltryck |
|---|---|---|---|
| Instr i Phrase | Ändra nummer | Öppna instrumentlistan | Öppna valt instrument |
| Tom plats | WAV | Line In tills fingret släpps | Välj instrumenttyp |
| Befintligt instrument i Phrase-listan | Provlyssna | Redigera | Tilldela |
| Spårnamn | Byt spår | Solo | Mute |
| Record i tom sampler | Start och stopp | Håll för kabelinspelning | Behövs inte |
| Ljudfil i kommande bibliotek | Provlyssna | Öppna vågform | Ladda och återgå till cellen |
| Song och Chain | Ändra referens | Målbilden är att öppna vald nivå direkt | Ingen obligatorisk extra gest |

I 0.2.6 markerar långtryck i Song en cell. Innan långtryck får öppna Chain flyttas markeringen till radens sammanhangsmeny. Originalets avancerade tangentfunktioner ska inventeras och få egna pekvägar. En pågående scroll ska inte starta inspelning. Ett avbrott ska lämna det tidigare ljudet orört.

## Nästa etapper inom 0.2

### 0.2.6 – Line In till Phrase, äldre version

- Håll på None för kabelinspelning, släpp för stopp. Öppna en WAV med dubbeltryck. Från Phrase ska ljudet tilldelas den valda raden efter lyckad laddning. Instrumentval skapar inte en tonhöjd i en tom notcell.
- Prova även start och stopp via Record. Kontrollera behörighet, vald källa, återanslutning och oavsiktliga tryck. Spara, stäng och öppna projektet offline.
- **Godkänn när** samma tagning hörs efter återöppning, ingen mikrofon hörs vid kabelbortfall och intilliggande instrument och steg är oförändrade. Vid fel görs en rättning inom 0.2.6 före fortsatt utveckling.

### 0.2.7 – AMBR Pocket Tracker

- Nytt projekt öppnar Phrase. Två rader med fyra spår visas när ingen redigeringspanel är öppen. Tomma spår får egna referenser när de väljs. Spårminne för ljud och not. Namn från instrumentet i Song, Chain, Phrase och Mixer.
- Godkänn efter ett telefonprov med kick, snare, hi-hat, bas och ytterligare ett sample. Testa även snabba spårbyten, mute, solo och återöppning.
- Kvar att utvärdera är egna sparade spårnamn, aktivitetsindikatorer, spårinformation vid långtryck och att vänta med allokering tills första ändringen.

### 0.2.7.1 – redigering utan Tools

- Ny not får 100 om volym saknas. Prova snabba följder, bevarad manuell volym, provspelning vid stopp och dubbeltryck med ångring.
- Play startar arrangemanget från aktuell Song-rad. Kontrollera mute, solo, loop och ljud vid vybyte.
- Välj ett instrument under Instr. Delete kräver bekräftelse. Kontrollera varningen för referenser och att originalfilen finns kvar.

### 0.2.7.1a – läsbar rytm i Phrase

Fyra färggrupper följer stegen även vid rullning. Prova på telefon före nästa instrumentversion.

### 0.2.7.1b – snabb WAV-import

Ladda enstaka ljud direkt i Phrase eller Instr. Öppna Sample vid behov. Verifiera på telefon före nästa instrumentversion.

### 0.2.7.1c – sex huvudflikar

Song, Chain och Phrase på övre raden. Sample, Instr och Mixer under. Prova snabba byten under uppspelning.

### 0.2.7.1d – nya spår under uppspelning

Kontrollera att nya spår ansluter i takt till pågående Song utan omstart.

### 0.2.7.1f – tilldelning i vanliga Instr

Dubbeltryck på instrumentcellen öppnar Instr. Korttryck provspelar och dubbeltryck på ett inlagt ljud tilldelar till steget. Utvärdera före nästa version.

### 0.2.7.2 – WAV-lista för telefonprov

Instrumentflödet i 0.2.7.1f godkänt av användaren. Första delen av 0.2.8 tidigareläggs enligt användarens prioritering. Mappval, favoriter, senaste importer och provlyssning före direktimport. Sökning över flera mappar och sparad bläddringsposition återstår i 0.2.8.

### 0.2.7.3 – telefonprov

- 002. Sample och Instr använder projektets grundton för oskivade samplingar. Jämför mikrofon och WAV med Phrase på samma ton.
- 001. Långtryck på Chain-cellen i Song öppnar Copy, Paste, Duplicate, Mark, Undo och Done. Spela kopian, ändra dess transponering och kontrollera att originalet är oförändrat.

### 0.2.7.4 – etapp A, Phrase

Användaren bekräftar normal Preview-hastighet för mikrofon och WAV i 0.2.7.3 och är nöjd med filhanteraren. Chain-kopiering tycks fungera. Nu provas långtryck på Phrase-nummer i Chain med Copy, Paste, Duplicate, Delete och historik. Utvärdera på telefon före nästa etapp.

### 0.2.7.5 – etapp B, telefonprov

Användaren godkände Duplicate, Copy, Paste, Delete, Undo och arbetsflödet i 0.2.7.4. Nu tillkommer provlyssning av noter i Phrase. Dubbeltryck redigerar, långtryck raderar.

- B. Snabbinspelning med vald mikrofon eller Line In, nivåmätning, klippvarning och instrumentvolym 100. Normalisera inspelningar till −1 dBFS som standard med sparat val i Settings. Skydda tystnad och brus. Ändra inte importer.
- C. Spara WAV och projekt, återställningskopia och snabb åtkomst till egna inspelningar.

### 0.2.7.6 – upprepad snabbinspelning

Notgester i 0.2.7.5 godkända på telefon. Åtgärda blockerad tagning efter raderat instrument. Välj ingång i instrumentlistan utan att byta arbetsvy. Prova på telefon före etapp C.

### 0.2.7.7 – släpp efter vybyte

Telefonrapport från Phrase om fortsatt inspelning efter släpp. Behåll utlösande långtryck över vybytet. Prova på telefon innan nästa etapp.

### 0.2.7.8 – signalstart och manuellt stopp

Ersätter hållgesten som standard efter användarens val. Prova signaltröskel, förinspelning, manuell stoppning och valbar automatisk stoppning i både Phrase och Instr. Testa också Release för tidigare hållgest.

### 0.2.7.9 – signalstart

Telefonrapport om skenbar direktstart. Skilj väntan från inspelning och filtrera isolerade toppar. Kontrollera verklig startnivå för mikrofon och Line In innan nästa etapp.

### 0.2.7.10 – etapp C, positiv återkoppling om sparflödet

Tryck på projektnamnet i Song för att spara eller öppna senaste projekt. Testa återställning av föregående sparning. Tryck på namnet i Sample för WAV-kopia, export och namnbyte. Verifiera Recordings efter omstart och kontrollera tröskelmarkören med Mic och Line In. Behåll nuvarande gester tills flödet utvärderats.

### 0.2.7.11 – Sound, redo för telefonprov

Instr → Sound samlar parametrar för sampleinstrument och gemensamma inställningar för övriga ljud. Kontrollera direktval, WAV-byte, Envelope, Filter och genvägen till rätt Table. More behåller avancerade originalfunktioner. Utvärdera innan nästa etapp.

### 0.2.7.11a – uppdatera pågående Preview

Instrumentflödet fick positiv återkoppling, men reglagen krävde ny provlyssning. Instrumentlistan och Sound skickar nu ändringar till samma pågående röst. Kontrollera på telefon före nästa etapp.

### 0.2.7.11b – Time Stretch

Live Preview godkänd på telefon i 0.2.7.11a. Nästa telefonprov gäller fri hastighet, synk till BPM, kvalitetsval och Live Preview i Instr → Sound → Stretch. Utvärdera före FX i Phrase.

### 0.2.7.12 – FX i Phrase

Time Stretch fick positiv återkoppling på telefon. Nu finns 0–3 effektkolumner, effektval, decimalvärden och Table-kommandon. Testa tryck, läsbarhet, radering, ångring och uppspelning innan nästa etapp. Se [effektkatalogen](FX_CATALOG.md).

### 0.2.7.12a – Live FX

Direkt redigering utan OK, provlyssning på stoppad transport och en ångring per reglagegest. Utvärdera på telefon före Tables.

### 0.2.7.12b – Clear FX

Behåll värdevyn vid radering. Utvärdera tydligare visning av signerade värden och microtiming före vidare ändringar.

### 0.2.7.12c – Timing och FX-hjälp

Testa ±1 tick, signerade värden och engelsk hjälp vid behov. Utvärdera frasgränser, fler tidssteg och specialeffekternas tips före Tables.

### 0.2.7.12d – Hjälp i effektlistan

Utvärdera separata tryckytor för förklaring och direktval på telefon.

### 0.2.7.12e – Utökad Timing

Utvärdera ett halvt steg och hela området ±5 tick vid standardgroove.

### 0.2.8 Preview 1 – tillfälligt samplerprov

På användarens begäran provas trimning, fyra sätt att dela ljud, videoimport och Earlier på steg 1 före Tables. Utvärdera på telefon. Tables ligger kvar i planen. Zoom, detaljerad redigering och automatisk frasgenerering återstår i samplern.

### 0.2.8 Preview 4 – Humanize med Shuffle

Ersätter de fasta profilerna i Preview 3. Telefonlyssna på tre successiva förslag med Timing, Velocity, Feel, Eager och Length för OFF.

### 0.2.8 Preview 3 – automatisk Humanize

Jämför tre förslag och original under spelning. Kontrollera individuell timing och dynamik på telefon.

### 0.2.8 Preview 2 – verktyg i Phrase

Användarens nya trackeruppdrag går före nästa chopprov. Testa flermarkering, Humanize, Timing, Swing, Autofill och tre EQ-nivåer. Kontrollera filterkommandon, samplingsfrekvens och offlineexport av fyra uppskattade ljudkällor. Utvärdera med riktiga inspelningar innan effektkurvor ändras ytterligare. Jämför groove med referensljud och utred bättre källseparation för mono.

### 0.2.8 Preview 6c – färre tryck

008–015 är införda i testgrenen. Prova tio Song-rader och nio Chain-rader med pekscrollning, en gemensam ljudväljare, ångra vid behov, trim med förhandslyssning och 80 BPM för nya projekt. Kontrollera särskilt sista raden, att gamla projekt behåller sitt tempo och att ett ljud kan återställas efter sparad trimning. Invänta telefonprov före nästa etapp.

### 0.2.8 Preview 6b – direktredigering

Implementerat i testversionen. Följ ljudet i vågformen, nyp för zoom och dra för panorering, trim eller flytt av en skärpunkt. Lyssna, lägg till och ta bort punkter med kort, långt respektive dubbelt tryck. Historiken har Undo och Redo. BPM är åtkomligt från de sex huvudflikarna.

Nästa steg är att prova fingerprecision, synk och hörbar tempoändring på telefon. Utvärdera före nästa etapp.

### 0.2.8 Preview 6a – Vågformen i Sample

Felsökning av ljud som hörs utan synlig vågform. Korrigerad uppdatering efter tagning, visning av båda ljudkanalerna och direkt uppritning i pekvyn. Verifiera med den rapporterade filen på telefon innan nästa etapp.

### 0.2.8 Preview 6 – Arbetsflöde

Genomfört i testgrenen. Synligt Save, retur till steget från Sample, nummerordning och direktval av chop, gemensamt ingångsval med separat resampling, tydligare WAV-export, snabbare notlyssning, tre Humanize-förslag och visning av Swing i tick. Se TESTING.md.

Nästa beslut tas efter telefonprov av arbetsflödet. Utvärdera särskilt stora tryckytor och text på små skärmar, enhandsgrepp, faktisk mikrofon och Line In, videoimport och återöppning av sparade projekt. Separat arbete återstår med adaptiv radhöjd, säkerhetskopior med tillhörande ljud, navigering på tomma spår och genvägar till Instrument EQ och Master EQ.

### 0.2.8 Preview 5 – Chopping → Phrase

Telefonprov återstår för kopplingen till Phrase, zoom och vågformsbearbetning. Nästa steg är fintrimning per ljudram, hantering av fulla FX-rader och utvärdering av stemseparering. Behåll Song → Chain → Phrase. Ändra noten för att byta chop. Behåll instrumentnumret och samma ljuddata under hela arbetet.

**Återanvänd från Preview 1**

- Motorn använder notindex modulo antalet delar. I ett vanligt kromatiskt projekt ger C-0 del 1, C#0 del 2 och D-0 del 3. Efter sista delen börjar serien om. Behåll befintliga projekts beteende.
- Equal, Threshold, Lazy och Manual delar uppspelningskod. En och samma sampling används av samtliga delar. Vanliga instrument utan uppdelning spelar kromatiskt.
- Behåll regionlyssningen i vågformsöversikten. Behåll SPT för separat tonhöjd och SLI för att välja en annan del på ett steg. SLI 0 återgår till notval.

**Förbättra i den här ordningen**

1. Gör alla delar valbara direkt i Phrase. Visa notnamn och delnummer i den befintliga notväljaren, exempelvis C-0 · 1/16. Visa en markering när SLI styr valet. Provspela rätt del vid notval och tryck på en befintlig not, även med ärvt instrument. Jämför med faktisk uppspelning när SPT eller SLI används.
2. Verifiera 4, 8, 16, 32, 64 och 128 delar. Equal har dessa val. Övriga metoder lagrar högst 64 redigerbara delar i Preview 1. Utöka lagring och redigering till 128 med bakåtkompatibel läsning. Antalet i Threshold följer detekterade anslag. Lazy och Manual följer användarens markeringar.
3. Säkerställ en unik stigande not per del. Prova korta nottabeller, skalfilter och transponering. Om projektets notområde tar slut behöver notväljaren egna utökade notpositioner för de återstående delarna. Spara valet utan att skriva över befintliga effekter, kräva en ledig FX-kolumn eller ändra den globala stämningen.
4. Verifiera att instrumentfil och projekt var för sig återställer delning, markörer och notval. Säkerställ att ångra, kopiera och duplicera en Phrase bevarar kopplingen till instrumentet. Kontrollera även att avstängd chopping återger normal kromatisk uppspelning.

**Godkänn när** samma not ger samma del i vågformsöversikt, notväljare och Phrase efter sparning och återöppning. Testa första, sista och två angränsande delar, särskilt 64, 65 och 128. Kontrollera även ett projekt med kort nottabell och alla tre FX-kolumner upptagna. Ingen extra instrumentplats ska gå åt.

### Nästa etapper efter utvärdering

- 0.2.7.13. Pekanpassad tabelleditor med kopiering, duplicering och radering.
- 0.2.8. Sampler, vågform och chopping.
- 0.2.9. Mixer och resampling.
- 0.3. Helhetsgranskning av gester, stabilitet och återstående äldre vyer.

### Kvarvarande instrumentarbete

- Ersätt Parameters och Tools i vanliga flöden med direkttryck, läsbara enheter och expanderbara grupper för envelope, filter och effekter. Behåll åtkomst till musikegenskaper under flytten.
- Samla instrumentval, namnbyte, byte av ljudkälla, duplicering och radering. Kontrollera ångring, delade ljud och återgång till vald cell.
- Inventera kvarvarande vägar till äldre vyer. Godkänn när vardagsuppgifter kan utföras utan markörnavigering.

## Tidigare planerade delmål

Kraven nedan ligger kvar som arbetslista. Versionsnumren i denna äldre plan ersätts av prioriteringen ovan.

### 0.2.8 – samplebibliotek och provlyssning

- Egen lättläst lista med Sök, Favoriter, Senaste, Inspelat, Hämtade filer, Skärminspelningar och Mina mappar. Lägg till mappar genom Androids filväljare där Android tillåter det. Behåll läsrättigheter, sökväg och position mellan sessioner.
- Indexera metadata lokalt i bakgrunden. Sök i flera mappar och sortera efter namn, datum, längd och storlek. Visa saknade filer och låt användaren återansluta en mapp utan att radera projektdata.
- Läs från källan vid bläddring. Kopiera endast valt ljud när projektet behöver en egen fil. Undvik dubbletter och namnkonflikter.
- **Godkänn när** en favoritmapp öppnas med ett tryck, en sökning hittar ljud i flera mappar offline och ett stort bibliotek kan bläddras under uppspelning. Mät med 100, 1 000 och 10 000 filer.

### 0.2.9 – flerval och tilldelning

Välj mellan lediga instrument och fördelning på separata lediga spår.

- Direktvägar från Phrase till Browse samples, Record, Screen recordings, syntar och förinställningar. Visa nyligen använda ljud. Provlyssning avbryter föregående prov. Visa varaktighet och liten vågform.
- Prova en annan kick medan beatet spelar. Återställ det gamla ljudet vid avbrott. Bekräfta ersättning av delat instrument eller skapa en egen kopia.
- Flera filer ska kunna bli ett trumkit på lediga platser. Kontrollera kapacitet före ändring och redovisa eventuella fel per fil.
- **Godkänn när** en synlig fil kan höras med ett tryck, laddas med dubbeltryck och hamnar på rätt steg. Inga oavsiktliga ändringar i andra fraser. Mät fördröjning och ljudavbrott vid snabba byten.

### 0.2.10 – stabil inspelning

- Förbättra återanslutning och källval utifrån kabelprovet. Separata val för kabel, mikrofon och interna källor. Visa verifierad ingång, verkligt kanalantal, nivå före inspelning och klippning.
- Mono och stereo, gain där det stöds, tröskelstart, medhörning med återkopplingsskydd, avbryt, ny tagning och omedelbar provlyssning. Jämför SDL och Androids ljud-API:er först om mätningar visar behov.
- **Godkänn när** tystnad, svag och stark signal, bortkoppling, behörighetsavslag, lång tagning, upprepade tagningar och växling mellan appar testats på telefon utan fel källa eller förlorade tidigare tagningar.

### 0.2.11 – skärminspelningar och andra format

- Visa senaste videor med datum och längd. Använd Androids medieväljare, MediaExtractor och MediaCodec där de passar. Välj ljudspår, markera ett område och provlyssna innan import. Ingen extern konvertering eller uppladdning.
- Testmatris för WAV, MP3, FLAC, M4A, AAC, OGG, MP4 och WebM. Redovisa codec och Androidversion. Stöd delning till appen där det är möjligt.
- **Godkänn när** ljud från en riktig skärminspelning kan användas i Phrase. Video utan ljud, avbruten import, låg lagring och osupporterade format ska ge begripliga besked och lämna projektet intakt.

### 0.2.12 – sammanhängande trackerflöde

- Färre permanenta kontroller, fler läsbara rader där utrymme finns. Direkttryck på parametrar och text. Numerisk inmatning, pilar, dragning och tydlig ångring. Långtryck på referenser öppnar rätt nivå. Markera delat innehåll.
- Klaviatur med förhandslyssning, Note Off, senaste instrument och volym, stegförflyttning 0, 1, 2, 4 och 8. Markera via radnummer, kopiera, klistra in, radera, duplicera, transponera, flytta och vänd. Utvärdera slumpning och interpolering i den tillfälliga menyn.
- Gemensam meny för projekt, ljud, redigering och inställningar. Samtliga vanliga uppgifter ska fungera utan den äldre kontrollpanelen.
- **Godkänn när** användaren kan skapa en låt med Line In, importerade trummor och synt, återanvända fraser, ändra en kopia, spara och öppna igen. Utvärdera hela 0.2 innan 0.3.

### 0.5 – vågform och sampling till fraser

- Prioritera en kort väg från ny tagning till trim, markerad förhandslyssning och ångra. Inför zoom, scrollning, dragbara markörer, zero-crossing, start och slut, loopgränser, crop, normalize, reverse och fades.
- Fyra separata arbetsflöden. Equal med 2, 4, 8, 16, 32, 64, 128 eller eget antal och valfri nollgenomgång. Lazy med markering i realtid och ångra. Threshold (Auto) med känslighet. Manual med flyttbara punkter.
- **Godkänn när** ett beat kan delas, korrigeras, spelas per slice och kopplas till stigande noter i samma instrument. Skapa en ordnad eller tom fras. Bevara originalet och dela ljuddata.

## Återstående huvudversioner

Tidigarelagda funktioner provas igen i sin huvudversion. En prototyp räknas inte som ett färdigt grundkrav.

| Version | Omfattning | Villkor för godkännande |
|---|---|---|
| 0.3 Sequencer | Valbara kolumner, justerbar typografi, rytm, swing, tempo, velocity, pitch, begripliga effekter, blockredigering, Undo och Redo. Decimaler och korrekta musikaliska enheter. Utred tidigare och senare noter. | Rundresa utan precisionsförlust. Jämför originalprojekt och renderat ljud. Dokumentera och testa eventuell förschemaläggning för tidiga noter. |
| 0.4 Inspelning och import | Slutför källor, medieformat, filväljare, delning, monitor, tröskel och långa inspelningar enligt §§9–10. | Publicera testmatris med Androidversioner, telefoner, kabeltyper, kanaler och format. Fysisk USB och mikrofon måste fungera. |
| 0.5 Vågform och chopping | Fullständiga krav i §§11–12, icke-destruktiv redigering, slicehantering, tilldelning och arrangering. | Testa alla fyra metoderna mot kända positioner. Kontrollera loopar, ångra, minne och återöppning. |
| 0.6 Instrument och produktion | Instrumentparametrar, envelope, filter, mixer med nivåer, panorering, mute, solo, master, EQ och sends där motorn stöder dem. Resampling och tillåten intern Android-inspelning. | Mixa under uppspelning och spela in egen utgång. Respektera Androids och källappens inspelningsskydd. |
| 0.6 Projekt och export | New, Open, Save, Save As, autosparande, återställning, kompatibel import, skydd mot överskrivning, projektkopior med samples, export av låt, ljud och separata spår där det stöds. | Återställ efter avbrott, flytta projekt till annan telefon och jämför exporterade ljudfiler. |
| 0.7 Stabilisering | Latens, CPU, minne, batteri, långa samples, samtidiga spår, tillgänglighet, olika skärmstorlekar, dokumentation och kvarvarande fel. | Genomför hela regressionstestet i §19 samt anslutning, avbrott, uppdatering och återställning på flera fysiska enheter. |
| 1.0 Föreslaget distributionsmål | Licensnotiser, permanent signering, säker nyckelbackup, uppdateringsväg, versionsnummer och installationsguide. | Separat godkännande efter 0.7. Testa två signerade versioner med samma paket och bevarade projekt. |

## Mätning och leverans

- Mål efter beviljade behörigheter är högst två handlingar från en instrumentcell i Phrase till påbörjad kabeltagning, två till samplebiblioteket, en till synlig favorit eller förhandslyssning och en dubbeltrycksgest för att ladda en synlig fil. Mät även hela vägen från Phrase till spelbar not. Separera systemdialoger och filval från appens egna interaktioner.
- Bygg APK och kör automatiserade tester före varje leverans. Kontrollera signatur, paket, offlinefunktion, filer och regressioner. Dokumentera emulator och fysisk hårdvara var för sig i TESTING.md. Markera okända resultat som oprövade.
- Ljudtråden får inte blockeras av gränssnitt, sökning eller avkodning. Nuvarande importpaus och filkopiering på UI-tråden ska bort innan snabb provlyssning godkänns.
- Börja arbetet med stabil signering och uppdateringsprov redan under 0.2. Håll privata nycklar utanför källkoden. Tills dess kan parallella testpaket ha separata privata mappar. Säkerhetskopiera före avinstallation.
- Uppdatera ROADMAP, CHANGELOG, TESTING, BUILD, ARCHITECTURE, KNOWN_ISSUES och vid behov LICENSE_NOTES. Varje avvikelse eller borttaget grundkrav kräver dokumenterat beslut. Fortsätt inte automatiskt till nästa större fas.

## Detaljkrav för ett snabbt arbetsflöde

Dessa prov är del av godkännandet av respektive etapp. De beskriver mål, inte verifierad funktion på telefon. Vid konflikt gäller de senaste önskemålen om direkttryck, tre trackerflikar och inga trippeltryck.

### Från ljud till musik

| Prov med behörigheter redan klara | Mål från angiven startpunkt |
|---|---|
| Tom plats till startad kabelinspelning | Ett långtryck. Släpp för stopp. Alternativt tryck för start och stopp i samplern. |
| Instr i Phrase till kabelinspelning | Håll på Instr, håll på en tom plats. Förvald källa, inga T1–T8 på vägen. |
| Instr i Phrase till samplebibliotek | Håll på Instr, välj Browse samples. |
| Instr i Phrase till senast använda ljud | Håll på Instr, tryck på ett namn under Recent. |
| Instr i Phrase till senaste skärminspelning | Visa senaste klippet direkt i ljudlistan. Håll på Instr och tryck på klippet. Hela listan nås via Screen recordings. |
| Synlig favoritmapp till innehåll | Ett tryck. Långtryck på en mapp lägger till eller tar bort favorit. |
| Synlig fil till förhandslyssning | Ett tryck. Nästa ljud avbryter föregående omedelbart. |
| Synlig fil till instrument i aktuellt steg | Ett dubbeltryck eller tillgängligt direktval. Långtryck öppnar ljudet i vågformseditorn. |
| Ny tagning till redigering | Gör Preview, Trim, Normalize, Chop, Use as instrument och Record again tillgängliga på samma arbetsyta. Bevara föregående tagning. |

Mät tiden från tryck till hörbart ljud, antalet vybyten, väntetid och feltryck. Mät separat för första gången och upprepade val. Prova lokala filer, stora mappar och en frånkopplad lagringsenhet. Redovisa systemdialoger separat. Det ska gå att börja en ny uppgift med en hand och utan att läsa manualen.

### Bibliotek och återgång

- Instrumentlistan ska visa både använda platser och lediga platser. Direktvägar till fil, inspelning, senaste ljud, skärminspelning, ny synt och sparat instrument. Visa befintliga namn med nummer. Öppna befintligt ljud för redigering med långtryck. Tilldela ett nytt ljud till ursprungscellen först när det är användbart.
- Visa sparade mappar och genvägar till Hämtade filer, egna inspelningar och skärminspelningar. Kom ihåg senaste mapp, sökning, sortering och scrollposition. Favoriter för mappar och enskilda filer. Ingen obligatorisk kopiering av hela biblioteket. Visa filnamn, längd och vågform. För video även datum och klockslag.
- Låt ett beat fortsätta spela. Prova tre olika kickar på samma position utan att skriva över ljudet. Tillfällig lyssning i låten ska kunna skiljas från separat provlyssning. Avbryt återställer ursprungsljudet. Dubbeltryck behåller det valda ljudet. Informera om delning och erbjud egen kopia.
- Markera flera filer och välj Load as instruments. Bevara ordning och hoppa över upptagna platser. Visa platsbrist innan ändring. Testa med kick, snare, två hi-hats och clap.
- Efter val, avbrott, fel eller stängning ska samma Song-rad, spår, Chain-rad, Phrase, steg, kolumn och scrollposition finnas kvar. Ingen extra tilldelning i en annan vy. Om noten var tom får appen inte hitta på en ton.

### Redigera på själva cellen

- Normalvyn visar aktuell position, valt instrument, spelmarkör, not, instrument, volym och valbar effekt. Visa Play, Stop, tempo och meny diskret. Sikta på 12 läsbara rader när utrymmet räcker. Åtta är bättre om text eller pekytor annars blir för små. Ersätt permanenta sidval med scrollning och ett åtkomligt alternativ.
- Numeriska fält får en liten tillfällig redigerare nära cellen. Pil för ett steg, håll för upprepning, dra för snabb ändring och tryck på värdet för sifferinmatning. En giltig ändring ska kunna sparas när nästa cell väljs, med Undo. Tryck utanför stänger. Behåll explicit bekräftelse vid risk att skriva över ljud. Nuvarande OK och Cancel är en övergångslösning.
- I Song och Chain väljer kort tryck nummer. Målet för långtryck är att öppna befintligt innehåll eller skapa och öppna en ledig referens i ett steg. Visa delade referenser och alternativ för oberoende kopia. Bevara funktionen markering vid flytten.
- Kort tryck på not visar notval med provlyssning. Långtryck kan visa utökat piano. Prova fyra kickar på steg 1, 5, 9 och 13 med fyra tangenttryck och steglängd 4. Volym får direktvärde och reglage. Effekter väljs med läsbara namn och värden i korrekta enheter. Långtryck öppnar fördjupning.
- Kort tryck på radnummer väljer steg. Håll för sammanhangsmeny. Dra över radnummer för block, svep mellan spår och scrolla vertikalt utan oavsiktlig värdeändring. Visa bara relevanta kommandon efter markering. Blockmenyn omfattar Copy, Paste, Delete, Duplicate, Transpose, Randomize, Reverse, Interpolate och Shift up/down där de är musikaliskt relevanta.
- Instrumentredigeraren ska vara en parameterlista med direkttryck på namn, typ, sample, volym, pan, pitch, finstämning, start, slut, loop, ADSR, filter och effekter. Anpassa rader och enheter efter instrumenttyp. Visa avancerade parametrar vid behov. Provlyssna utan att lämna redigeringen.
- Samplern ska prioritera vågform, tidsvärden, källa och provlyssning. Mixern ska kunna användas medan musiken går. Den gemensamma menyn grupperar Project, Sound, Edit och Settings med direktval för projekt, ljud, Undo, Redo, Audio, MIDI och Appearance. Vanliga uppgifter får inte kräva gamla kontrollpanelen.

</details>
