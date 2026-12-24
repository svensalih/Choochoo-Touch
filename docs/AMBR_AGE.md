# Age i AMBR 0.3.0 Preview 13a

Under **Instr → välj ett samplat instrument → Sound → + Age** finns fyra sätt att låta upprepningar förändra ljudet. Originalsamplet är orört. Du kan blanda typerna under uppspelning.

## När sjunker Wear?

| Du vill att ljudet ska … | Välj | Recovery 4 Bars betyder |
|---|---|---|
| Slitas av varje anslag och vila mellan slagen | **Hits** | Fyra takter utan nya anslag halverar slitaget. |
| Växla mellan slitet och rent under en tät loop | **Time** | När ljudet nått fullt slitage tar det fyra takter att nå noll igen. |

**Hits** visar med en decimal hur mycket slitage nästa slag skulle få. Det första slaget låter rent men tillför slitage direkt. Låt transporten gå. För att vila ljudet lämnar du steg tomma eller spelar en annan chop på samma spår. Mute låter anslagen fortsätta. Stop avslutar förloppet.

**Prova på telefonen.** Använd ett kort sample utan chops. Lägg ett enda anslag med Volume 100 på rad 01 i en 16-stegsfras vid 80 BPM. Välj Hits, Age 65 %, Soft 100 % och Recovery 1 Bar. Tryck Stop och Play. Efter första slaget ska Wear visa ungefär 27,6 %. Strax före nästa slag tre sekunder senare ska nivån vara nära 14 %. Varje nytt slag höjer värdet igen. Byt till Recovery Off under en paus. Nivån stannar där du är tills ett nytt slag höjer den.

Med Volume 100 på vartannat steg och Recovery 4 Bars pendlar Wear efter några varv omkring 93–95 %. Den korta tiden mellan slagen ger bara lite återhämtning. Välj Time om ljudet ska bli helt rent igen medan samma mönster fortsätter.

## Låt en fyrataktersloop förändras

1. Välj **Time**. Dra **Age** till 100 %, sätt **Soft** till 100 % och stäng av övriga typer. Använd ett ljust ljud. Dra på **Duration** för att välja hur lång tid det tar att nå fullt slitage. Välj först **4 Bars** och **Recovery Off**.
2. Tryck **Stop** och sedan **Play**. Från första anslaget når Wear 100 % på fyra takter, alltså 12 sekunder vid 80 BPM. Tryck på **Bypass** för att jämföra.
3. Prova **64 Bars** och starta om. Med första anslaget på första steget i en fyrataktersloop är Wear ungefär 6 % efter ett varv, 25 % efter fyra, 50 % efter åtta och 100 % efter sexton varv. Vid 80 BPM tar det 3 minuter och 12 sekunder.
4. **Recovery Off** håller kvar slutläget. Välj t.ex. **4 Bars** för att låta ljudet gå tillbaka till ursprunget på fyra takter och därefter börja åldras på nytt. Ändra båda tiderna i steg om 1, 2, 4, 8, 16, 32, 64, 128 eller 256 takter.

Time följer låtens tempo. En takt motsvarar fyra beats. Varje chop på varje spår startar sin egen klocka när den först spelas. Klockan fortsätter även under pauser i spåret och över loopgränser så länge uppspelningen går. Även en enda uthållen ton förändras. Att byta mellan Hits och Time börjar om med nytt rörligt slitage.

## Fånga en klang du vill behålla

1. Dra **Age** till 100 % och tryck **Play** i Age. Låt samma ljud återkomma flera gånger.
2. När det låter bra trycker du **Freeze**. Då stannar slitaget för hela instrumentet. Varje spår och chop behåller sitt eget värde. Även svajet i Unstable börjar på samma ställe för varje nytt anslag. Du kan fortsätta ändra blandningen.
3. **>** markerar vad Print kommer att spara. Tryck på den undre Wear-raden för att välja nästa spår. Tryck på den övre raden när instrumentet är fryst för att växla mellan chops med slitage på det spåret.
4. Tryck **Print**. Läs instrumentnumret i **Printed to Instr …**. Välj det numret i Phrase och lyssna på C4. Originalinstrumentet, dess chops och alla befintliga noter finns kvar. Du kan också använda Print direkt under spelning om du vill fånga aktuell klang utan att frysa. Print sparar nivån i ögonblicket du trycker. För att fånga ett helt tidsförlopp använder du resampling av spåret.
5. Tryck **Unfreeze** för att låta slitaget utvecklas vidare. **Reset** startar om slitaget från noll på alla spår för just detta instrument. Styrkor och Recovery behålls. **Undo** efter Reset tar tillbaka tidigare slitage i fryst läge.

Print sparar vald chop eller det trimmade samplet som en ny fil under `samples/Recordings/age_….wav`. Den har samma samplingsfrekvens och kanalantal som källan. Age ingår i filen och är avstängt på det nya instrumentet. För att få med tonhöjd, filter och övriga effekter kan du spela in hela spåret i stället. Print kräver slitage över noll, en aktiv typ, Bypass av och en ledig instrumentplats. Maximal regionstorlek är 8 MiB, cirka 44 sekunder stereo vid 48 kHz. Undo efter Print tar bort instrumentet ur projektet. WAV-filen finns kvar.

## Hör en typ i taget

1. Välj ett kort, tydligt ljud som redan återkommer tätt i låten. Använd samma chop för flera anslag. Stoppa och tryck **Play** i Age.
2. Välj **Hits**. Dra **Age** till 100 % och **Recovery** till 1 Bar. Aktivera bara Soft.
3. Tryck kort på **Soft** för att stänga av den. Tryck på **Warm** för att aktivera den. Den första gången är nivån 100 %. Dra i sidled på texten för att ändra nivån. Dra hela vägen åt vänster för att sätta nivån till noll.
4. Växla mellan typerna under uppspelning. Ett kort tryck stänger av typen och bevarar styrkan tills du slår på den igen. En typ som dragits till noll startar på 100 % nästa gång.
5. Aktivera flera samtidigt. Prova exempelvis Soft 60 %, Warm 40 % och Unstable 15 %. Tryck på **Bypass** för att jämföra. Tryck på samma rad för att återgå.

| Typ | Lyssna efter |
| --- | --- |
| Soft | Mindre diskant och mjukare anslag. Mörkare klang och tydligare dämpning än tidigare. |
| Warm | Mjuk mättnad och rundare toppar. Nivån anpassas efter ljudet. |
| Digital | Mildare vid halv styrka. Grövre upplösning och en allt mer kornig klang. Ljudets längd och sequencerns tempo är oförändrade. |
| Unstable | Mer långsamt svaj och snabbt fladder med mindre nivåvariationer. Kortare nivåfall kan höras vid stort slitage. Prova även med ett längre ljud. |

## Styrka och återhämtning

**Age** styr den sammanlagda styrkan. 0 % stänger av effekten och rensar minnet för instrumentet. Nivåerna för de fyra typerna finns kvar. Bypass och avstängning av enskilda typer låter historiken fortsätta medan Age är över noll.

I **Hits** väljer **Recovery** hur lång vila som halverar slitaget. Välj 1–256 takter eller Off för att behålla slitaget mellan anslagen. Täta och starka anslag sliter mer än glesa och svaga anslag. Ändrar du tiden fortsätter återhämtningen från aktuell nivå.

**Wear** visar aktuellt slitage i båda lägena. I Hits behåller en redan klingande ton sitt ljud. I Time kan klangen förändras medan tonen klingar. Freeze och Print utgår från det aktuella värdet. Det frysta värdet kan avrundas något. Två spår kan visas samtidigt. Välj ett spår i Phrase för att se det först.

## Vad sparas?

- Instrumentets inställningar gäller på alla spår. Varje kombination av instrument, spår och chop har eget minne. De fyra typerna läser samma slitage. En hel sampling utan chops delar minne mellan tonhöjderna på respektive spår.
- En ny Phrase eller Chain på samma spår fortsätter historiken. Mute låter sekvensen fortsätta. Fristående provlyssning bygger ingen historik.
- Stop följt av Play återställer rörliga minnen. Frysta värden finns kvar. Att byta sampling eller chopgränser återställer instrumentets minnen.
- Spara med **Save As** om du vill fortsätta använda äldre versioner. Reglagen och avstängda nivåer följer med instrumentet och projektet tillsammans med frysta värden. Rörligt slitage hör till uppspelningen. Exportera från samma startpunkt om du vill få med utvecklingen.
