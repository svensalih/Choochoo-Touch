# Age i AMBR 0.3.0 Preview 10

Under **Instr → välj ett samplat instrument → Sound → + Age** finns fyra sätt att låta upprepningar förändra ljudet. Originalsamplet är orört. Du kan blanda typerna under uppspelning.

## Fånga en klang du vill behålla

1. Tryck **Play** i Age. Dra **Age** till 100 % och låt samma ljud återkomma flera gånger. Första anslaget har 0 % Wear.
2. När det låter bra trycker du **Freeze**. Då stannar slitaget för hela instrumentet. Varje spår och chop behåller sitt eget värde. Även svajet i Unstable börjar på samma ställe för varje nytt anslag. Du kan fortsätta ändra blandningen.
3. **>** markerar vad Print kommer att spara. Tryck på den undre Wear-raden för att välja nästa spår. Tryck på den övre raden när instrumentet är fryst för att växla mellan chops med slitage på det spåret.
4. Tryck **Print**. Läs instrumentnumret i **Printed to Instr …**. Välj det numret i Phrase och lyssna på C4. Originalinstrumentet, dess chops och alla befintliga noter finns kvar. Du kan också använda Print direkt under spelning om du vill fånga det senaste anslaget utan att frysa.
5. Tryck **Unfreeze** för att låta slitaget utvecklas vidare. **Reset** startar om slitaget från noll på alla spår för just detta instrument. Styrkor och Recovery behålls. **Undo** efter Reset tar tillbaka tidigare slitage i fryst läge.

Print sparar vald chop eller det trimmade samplet som en ny fil under `samples/Recordings/age_….wav`. Den har samma samplingsfrekvens och kanalantal som källan. Age ingår i filen och är avstängt på det nya instrumentet. För att få med tonhöjd, filter och övriga effekter kan du spela in hela spåret i stället. Print kräver slitage över noll, en aktiv typ, Bypass av och en ledig instrumentplats. Maximal regionstorlek är 8 MiB, cirka 44 sekunder stereo vid 48 kHz. Undo efter Print tar bort instrumentet ur projektet. WAV-filen finns kvar.

## Hör en typ i taget

1. Välj ett kort, tydligt ljud som redan återkommer tätt i låten. Använd samma chop för flera anslag. Stoppa och tryck **Play** i Age.
2. Dra **Age** till 100 % och **Recovery** till 1 Bar. I ett äldre projekt är Soft förvald och övriga typer avstängda.
3. Tryck kort på **Soft** för att stänga av den. Tryck på **Warm** för att aktivera den. Den första gången är nivån 100 %. Dra i sidled på texten för att ändra nivån. Dra hela vägen åt vänster för att sätta nivån till noll.
4. Växla mellan typerna under uppspelning. Ett kort tryck stänger av typen och bevarar styrkan tills du slår på den igen. En typ som dragits till noll startar på 100 % nästa gång.
5. Aktivera flera samtidigt. Prova exempelvis Soft 60 %, Warm 40 % och Unstable 15 %. Tryck på **Bypass** för att jämföra. Tryck på samma rad för att återgå.

| Typ | Lyssna efter |
| --- | --- |
| Soft | Mindre diskant och mjukare anslag. Vid 100 % följer Soft samma kurva som i Preview 8. |
| Warm | Mjuk mättnad och rundare toppar. Nivån anpassas efter ljudet. |
| Digital | Grövre upplösning och en allt mer kornig klang. Ljudets längd och sequencerns tempo är oförändrade. |
| Unstable | Långsamt svaj, snabbare fladder och små nivåvariationer. Kortare nivåfall kan höras vid stort slitage. Prova även med ett längre ljud. |

## Styrka och återhämtning

**Age** styr den sammanlagda styrkan. 0 % stänger av effekten och rensar minnet för instrumentet. Nivåerna för de fyra typerna finns kvar. Bypass och avstängning av enskilda typer låter historiken fortsätta medan Age är över noll.

**Recovery** väljer hur lång vila som halverar slitaget. Välj 1, 2, 4 eller 8 takter om fyra beats. Täta och starka anslag sliter mer än glesa och svaga anslag.

**Wear** visar slitaget vid senaste anslaget. Under pauser står siffran kvar tills nästa anslag visar hur mycket ljudet hunnit återhämta sig. Två spår kan visas samtidigt. Välj ett spår i Phrase för att se det först.

## Vad sparas?

- Instrumentets inställningar gäller på alla spår. Varje kombination av instrument, spår och chop har eget minne. De fyra typerna läser samma slitage. En hel sampling utan chops delar minne mellan tonhöjderna på respektive spår.
- En ny Phrase eller Chain på samma spår fortsätter historiken. Mute låter sekvensen fortsätta. Fristående provlyssning bygger ingen historik.
- Stop följt av Play återställer rörliga minnen. Frysta värden finns kvar. Att byta sampling eller chopgränser återställer instrumentets minnen.
- Spara med **Save As** om du vill fortsätta använda äldre versioner. Reglagen och avstängda nivåer följer med instrumentet och projektet tillsammans med frysta värden. Rörligt slitage hör till uppspelningen. Exportera från samma startpunkt om du vill få med utvecklingen.
