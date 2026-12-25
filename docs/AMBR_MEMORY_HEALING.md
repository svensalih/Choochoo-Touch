# Från förstudie till Preview 25

Preview 25 genomför alternativ 3 för anslagsstyrka. Det finns ett sätt att räkna vila i appen. De andra två går att jämföra i modellen. Se [användningen](AMBR_EVOLVE.md), [motorn och filformatet](../ARCHITECTURE.md) samt [aktuella testresultat](../TESTING.md). Texten nedan avser förstudien mot Preview 24 och dess öppna frågor vid den tidpunkten.

# Memory och Healing i AMBR

**Teknisk förstudie · High · [Preview 24](https://github.com/svensalih/Choochoo-Touch/tree/18bf22cbf8a2aa19375503e98b77c3025d64cce0)**

**Rekommendation.** Prova om en not som fått vila kan komma tillbaka med mer kraft. Låt varje vald rad minnas sina egna anslag. Låt Healing ange hur många uteblivna återkomster som krävs för att helt återfå den ursprungliga styrkan. Börja med enbart anslagsnivå i en avgränsad prototyp. Vänta med en generell minnesmotor.

[Hämta den ljudlösa modellen](../tools/ambr_memory_healing/model.html) och öppna filen i en webbläsare. Tryck på **Spela alla**, låt sedan B vila på varv 5 och 6. Jämför varv 7. Valet under **Jämför tre sätt att återhämta sig** hör bara till studien.

## Två slag med samma sampling

En hi-hat på T2 spelar på rad 01 och 09 i Phrase 20. Båda använder samma instrument, samma ljud och Volume 100. T1 påverkar T2 genom Interaction Activity. När T1 börjar spela samtidigt med rad 09 på varv 5 och 6 får bara den raden vila. På varv 7 är källan tyst igen.

| Varv | Rad 01 | Rad 09 |
| --- | ---: | ---: |
| 1 | 100 % | 100 % |
| 2 | 85 % | 85 % |
| 3 | 70 % | 70 % |
| 4 | 55 % | 55 % |
| 5 | 40 % | Vila |
| 6 | 40 % | Vila |
| 7 | 40 % | **70 %** |
| 8 | 40 % | 55 % |

**Varför är det intressant?** En kick kan ge plats åt en hi-hat som då återvänder med en accent. Om kicken flyttas, ändras också var accenten kommer. Den återvändande tonen blir aldrig starkare än sin skrivna nivå. I exemplet är skillnaden 4,86 dB i beräknad förstärkning mellan 70 och 40 %. Det är ingen mätning av upplevd ljudstyrka.

**När ger det liten nytta?** Spelas båda varje gång följer båda samma kurva. Efter fyra anslag återstår en jämn sänkning. En fast fras med kända accenter är ofta lättare att redigera med Volume. Prova främst med Activity, pauser mellan fraser eller en markering där några viktiga slag lämnas orörda.

## Vilket minne saknas i dag?

Verifierat i källkoden för Preview 24.

| Funktion | Vad den minns | Vad som händer under en paus |
| --- | --- | --- |
| [Age · Hits](../chipnomad_lib/synth/sample_age.h) | Spår, instrument och ljudregion. Två rader med samma chop delar slitage. | Wear avtar med inställd halveringstid. Andra anslag på samma chop kan hålla slitaget uppe. |
| [Age · Time](AMBR_AGE.md) | Klocka från första användning av regionen. | Förloppet går vidare under uppspelning. |
| [Evolve](../chipnomad_lib/chipnomad_lib.cpp#L200-L266) | Aktiv tid per spår och fras. [Velocity](../chipnomad_lib/phrase_evolve.h) använder bland annat rad, ordning, frö och tid. | En vila i frasen låter klockan gå. Byte till en annan fras pausar den förra klockan. |
| [Interaction](../chipnomad_lib/interaction.h) | Varje mottagare följer täthet och styrka hos en källa. | Källans bidrag avtar över 0,25–4 beats. Mottagarens enskilda rad har ingen egen historik här. |

**Det nya förslaget** skiljer två förekomster av samma ljud åt genom nyckeln **spår + frasnummer + ursprunglig rad**. Samma Phrase 20 flera gånger på T2 behåller minnet. T3 med samma Phrase 20 har eget minne. En kopia med nytt frasnummer börjar utvilad. Två rader kan komma olika långt även när frastiden är identisk. Detta är en specifik möjlighet i AMBR. Studien gör inget anspråk på att idén saknar motsvarigheter i andra instrument.

**Kontroll mot dagens funktioner.** I provet gav den verkliga Interaction-koden vila på exakt de två avsedda platserna. På varv 7 före respektive anslag gav Age Hits cirka 64,2 och 67,9 % Wear för den gemensamma regionen. Evolve med Duration 4 Bars och Recovery Off stod på 100 % förlopp för båda. Dess vanliga Velocity gav just rad 09 full nivå i den valda tvåtonsgruppen. Wear, förloppsprocent och återstående nivå mäter olika saker. De räknades separat.

## Tre sätt att räkna vila

Alla tre modellerna byggde upp en fjärdedel av fullt minne per spelat anslag. Memory var 60 %. Efter fyra spelade och två uteblivna tillfällen blev nivån på sjunde tillfället följande.

| Avstånd mellan tillfällen | Direkt, 4 takter | Efter uteblivet slag, 4 takter | Efter uteblivet slag, 4 varv |
| --- | ---: | ---: | ---: |
| 5 steg, Continue | 68 % | 49 % | **70 %** |
| 16 steg | 100 % | 70 % | **70 %** |
| 64 steg | 100 % | 100 % | **70 %** |

1. **Direkt efter slaget.** Vid ett slag per takt försvinner precis lika mycket minne som varje träff tillför. En helt obruten loop kan därför låta oförändrad. Resultatet gäller den provade linjära modellen.
2. **Från nästa väntade slag, i takter.** Även långa fraser bygger minne. Samma antal vilor får olika betydelse beroende på hur ofta raden spelas.
3. **Från nästa väntade slag, i varv.** Samma antal missade tillfällen ger samma verkan vid regelbunden upprepning. Därför är det mitt förstaval. Nackdelen är väntetiden i långa fraser. Fyra missade varv i en fyrataktersfras tar 16 extra takter. Prova Healing 1 eller 2 där.

Ett varv betyder här tiden till nästa gång **samma rad** skulle spela. Vid 80 BPM i normal takt tar fem steg 0,9375 sekunder, 16 steg tre sekunder och 64 steg tolv sekunder. En regelbunden sextonstegsfras med samma rad i varje varv behöver inga unika fraskopior.

### Beräkning i försöket

- Läs minnet före anslaget. Med föregående värde `m`, antal missade tillfällen `v` och Healing `H` blir kvarvarande minne `r = max(0, m − v/H)`.
- Anslagets faktor är `1 − Memory/100 × r`. Endast när en start genomförs sparas `min(1, r + 0,25)` med dess position och tid. Ljudet som redan klingar behåller sin nivå. Modellens tak 75 % ger minst 25 % kvar från denna behandling ensam.
- När föregående träff var den första räcker en enda vila vid Healing 4 för att tömma minnet. Vid fullt minne krävs fyra. En rad som konsekvent spelar varannan gång kan därför förbli helt utvilad. Detta behöver lyssnas på.
- Under ett byte till en annan fras räknar förslaget tiden som om den första fortsatt upprepas. Ett byte från A till en lika lång B och tillbaka till A ger en missad återkomst per rad utan Cycle. En kortare paus kan ge en bråkdel av ett varv.

### Cycle vid frasgränser

[Phrase::sourceStep och nextPhase](../chipnomad_lib/project.h) avgör vilken rad som faktiskt används. Med Cycle 5 och omstart i en sextonstegsfras finns första källraden på steg 1, 6, 11 och 16. Om den spelar på 11, vilar på 16 och spelar på 1 i nästa fras har den missat **ett** tillfälle. En enkel division av den extra tiden med fem hade gett en femtedels vila.

[Kontrollprogrammet](../tools/ambr_memory_healing/probe.cpp) räknar hela fraser och positionen inom frasen. Vid omstart interpolerar det över det verkliga avståndet mellan sista och första förekomsten av raden. Vid Continue används den löpande perioden. Modellen räknar i nominella steg. Den behandlar inte en liten förskjutning från Drift eller Microtiming som en ny vila.

## Föreslaget arbetsflöde

1. Markera rader i Phrase. Öppna **Evolve → + Parameter → Memory**. En ny markering med enbart Memory ska kunna testas utan automatiskt påslagen Velocity. Låt befintliga projekt spela som tidigare.
2. Dra direkt på **Memory** för att styra maximal dämpning. Tryck på namnet för att visa **Healing 4 turns** och en enda hjälprad, exempelvis *Skipped hits regain strength*. Visa även aktuell motsvarighet i steg eller takter när det finns plats. Behåll de tre klockvalen i studien.
3. Jämför med Bypass och använd Apply eller Cancel som vanligt. Ingen ny flik, permanent mätare eller separat Healing-effekt. Prova 60 % som tydligt jämförelsevärde. Välj ett musikaliskt förval efter lyssning.

**Första provets gräns.** Bara anslagsnivå för valda, självständiga one-shots och chops. Behåll tonhöjd, timing, samplets data, volymceller och notaktivitet. Undvik att stapla flera dämpningar i första lyssningsprovet. Memory bör börja avstängt. Om Memory mest upplevs som lägre volym bör vi avstå eller prova ett annat mål separat.

## Tekniskt förslag inför ett motorprov

- **Original.** Frasens urval, djup och Healing är tänkta projektinställningar. Håll dem åtskilda från Evolve Duration och Recovery. [EvolveSettings::enabled](../chipnomad_lib/project.h), urvalet, kopiering, historik och filformat måste ses över tillsammans innan eventuell produktversion. Den här studien ändrar inga projektfiler.
- **Rörligt minne.** Låt ljudmotorn äga historiken. Slå upp en enda post per anslag. Beräkna förfluten tid först vid läsning. Håll klockan monoton per spår och använd den nominella positionen före tidig läsning, Swing och Drift. Skydda vid ändrad fraslängd, Cycle, ersatt rad eller ändrade samplingar. Rensa berörda poster vid nytt material. Stop → Play och nytt projekt börjar utvilade.
- **Startbeslut.** [playback.cpp](../chipnomad_lib/playback.cpp#L3016-L3043) avgör Interaction-vila innan mottagarens rad startar. Förbered en separat faktor först för en överlevande rad. Koppla ihop [fördröjd start](../chipnomad_lib/chipnomad_lib.cpp#L3448-L3458) och [vanlig start](../chipnomad_lib/chipnomad_lib.cpp#L4010-L4023) med samma engångsuppdatering. Förberedelse, förlyssning, avbruten start, sparad vila och Evolve-vila får aldrig lägga till en träff.
- **Signalordning.** Behåll Interaction-källans befintliga nivåberäkning. Applicera Memory på den egna väntande förstärkningen efter trim, Evolve och eventuell Interaction Velocity. [Interaction::finish](../chipnomad_lib/chipnomad_lib.cpp#L4569-L4574) kan ersätta en tidigare förberedd faktor. Prova därför den slutliga sammansättningen på båda startvägarna. Börja utan återkoppling till Age, Follow Velocity eller andra spår.
- **Mute och export.** Förslaget räknar sekvenserade starter på en tystad kanal när rösten faktiskt startar, som Age Hits. Interaction-källans Mute ska behålla nuvarande beteende. [Separat WAV](../chipnomad_lib/export/export_wav.cpp) måste ge samma mottagarhistorik som låten vid samma startpunkt. Kontrollera även spårinspelning.
- **Utkast.** Låt Bypass bibehålla historiken. Ett separat utkast ska kunna avbrytas utan att skriva över den sparade historiken. Ändrad Healing behöver ett nytt ankare så att gammalt slitage inte kommer tillbaka. Kontrollera Apply, Cancel, ångra och omstart.
- **Freeze är den största öppna frågan.** Dagens [frysta kopia](../chipnomad_lib/phrase_evolve.h) kan beräknas från en tidpunkt. Två olika vilomönster vid samma tidpunkt kan nu ge olika nivåer. En ensam frozenTick räcker därmed inte. Utred att fånga aktiva spårets radvärden som en explicit ögonblicksbild. Prova [Save as Phrase](../tracker/src/touch_evolve_save.h) på en unik kopia innan delade fraser kan frysas. Behåll äldre Freeze oförändrat. Vänta med sparad integration tills detta fungerar.
- **Minne på Android.** 8 spår × 1 024 fraser × 128 rader ger 1 048 576 möjliga poster. Mätningen på Linux gav 24 byte per modellpost. En full tabell skulle ta 24 MiB. En enbart skissad struktur om 8 byte skulle ta 8 MiB före kopior. Pröva ett förallokerat begränsat minne med säker återanvändning av helt återställda poster. Kräv samma resultat vid hopp, full kapacitet, räknaromslag och långa sessioner. Inga lås eller nya allokeringar i ljudtråden.

## Verifiering och beslut

**Verifierat på Linux.** Studien anropar verklig kod för Interaction Activity, Age Hits, Evolve-beräkningar och Cycle. Indata är syntetiska styrhändelser. Källan tillför Volume 100 på rad 09 i varv 5 och 6. Thinning är 80 %, Recovery 0,25 beat. Age Hits har fyra takters halveringstid. Memory och Healing körs separat utanför appen.

- 16 768 kombinationer av fraslängd 1–128, Cycle från av till full längd samt båda fortsättningslägena. 5 724 160 positioner kontrollerades mot frasens verkliga radval över fyra passager.
- Ett missat tillfälle räknades fel i 344 225 av 1 431 040 startpositioner med den enkla divisionen. Den korrigerade beräkningen gav noll avvikelser i dessa fall. Fördelningen är ett systematiskt stresstest och säger inget om hur ofta felet skulle höras i en låt.
- 6,4 miljoner obrutna anslag i långa modellprov kontrollerade gränsvärden, följt av full återhämtning och omstart. Separata poster för spår och kopior samt upprepade läsningar provades.
- [Webbmodellen](../tools/ambr_memory_healing/model.html) och C++ gav samma avrundade resultat i 23 040 scenarier med tre klockor och åtta tillfällen vardera. Chromium kontrollerade pekval, reglage, återställning och bredderna 320, 360, 412, 591 och 768 pixlar.
- 126 utvalda testfall för befintlig kod godkändes med 410 883 kontroller. 1 524 fall ingick inte i urvalet. [Körinstruktioner](../TESTING.md).

**Kvar att utvärdera.** Inget nytt ljud har renderats. Ingen ny APK, emulator, Androidmätning eller lyssning ingår. Fullt samspel med verkliga frasbyten, hopp, tempoändringar, Drift, Early, Mute, projektbyte, avbrutna anslag och export är förslag till tester.

**Beslutspunkt.** Lyssna först på Preview 24. Om återvändande slag skulle vinna på en accent, välj Extra High för ett isolerat motorprov. Jämför vid likvärdig upplevd nivå med vanlig Velocity, direkt programmerade accenter och Activity utan Memory. Använd en jämn loop, en källa som tystnar och en fyrataktersfras. Gå vidare endast om återkomsten blir tydlig och kontrollerbar med egna samplingar. Vänta med History, nya mål och generell minnesarkitektur.
