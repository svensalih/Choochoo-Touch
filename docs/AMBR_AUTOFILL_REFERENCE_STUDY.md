# Preview 44 · Hur en hi-hat kan svara på en kick

Förstudie på Preview 43, `df6aca94`. [Rytmförslagen i dagens app](AMBR_AUTOFILL.md) · [Tidigare försök med groove och källor](AMBR_GROOVE_STUDY.md) · [Kod och testresultat](../tools/ambr_groove/reference/)

## Rekommendation

Låt en musiker på T2 välja ett annat spår i **Phrase → Autofill → Suggest rhythm**. Ett tryck på **Use track** ska visa de spelbara spåren med nummer och kort namn, exempelvis **T1 Kick**. Visa **Between T1** och **With T1** först när ett spår har valts. Behåll Even, Push, Answer och Original. Spårvalet gäller medan förslagen jämförs.

- **Between** får lägga nya slag i referensens luckor. Prova detta med en hi-hat som ska ge rörelse mellan kickarna.
- **With** får lägga nya slag på referensens slag. Prova detta med en kort bas eller ett andra lager till kicken.
- **Original** spelar dina befintliga noter. **Apply** skriver nya vanliga noter på målspåret. **Cancel** lämnar allt orört. En enda Undo ska ta bort samtliga tillägg. Efter Apply redigeras spåren var för sig.

I det fristående försöket har T2 egna slag på 03 och 11. Referensen är T1. Prova att ta bort 01 på T1 medan With spelar. T2:s föreslagna slag på 01 ska försvinna och de två egna slagen ska ligga kvar.

| T1 | Önskat antal | Between lägger till | With lägger till |
| --- | --- | --- | --- |
| 01, 07, 09, 12 | 4 | 05, 08, 13, 15 | 01, 07, 09, 12 |
| 07, 09, 12 | 4 | 01, 05, 08, 15 | 07, 09, 12 |

En skyddad paus på 07 begränsar den sista With-raden till 09 och 12. Visa **2 of 4**. Om användaren byter tillbaka till Between ska önskemålet om fyra tillägg finnas kvar. Om inga steg passar ska Apply vara inaktivt och en kort text förklara varför. Återanvänd aldrig en upptagen rad för att nå önskat antal.

## Vad reglerna kostar

Förra [studien](AMBR_GROOVE_STUDY.md) gav varje förslag en poäng. Sammanfallande anslag vägde in tillsammans med rytmisk spridning, motiv och upptakter. Nu prövade vi ett strikt urval. Först begränsas de lediga stegen utifrån T1. Sedan väljs den plats som har störst avstånd runt takten till det närmaste redan placerade slaget på T2. Vid lika avstånd gynnas upprepning efter en halv takt, följt av åttondelen mellan pulsslagen för Between och ett fjärdedelsslag för With. Därefter väljs det tidigaste steget. Regeln är en hypotes för en rak takt i 4/4.

I bägge försöken har T1 fyra slag på sexton steg. Samtliga 1 820 möjliga placeringar testades. T2 har två fasta slag på 03 och 11 och önskar fyra nya.

| Regler | Nya Between-slag på samma steg som T1 | Nya With-slag på samma steg som T1 |
| --- | --- | --- |
| Tidigare poängmodell | 239 av 7 280 | 4 333 av 7 280 |
| Strikt urval | 0 av 7 280 | 6 370 av 6 370 |

Med den strikta regeln rymdes fyra nya With-slag i 1 001 fall, tre i 728 och två i 91. Orsaken var att T2 redan hade ett eller två slag på samma steg som T1. Ett reglage som alltid lovar fyra nya slag skulle vilseleda i 819 av 1 820 fall. Regeln ger ett tydligare samband till priset av färre tillägg. Skillnader i antal kan påverka vad man tycker låter bäst. Jämför därför gärna samma antal när du lyssnar.

## När två spår har olika längd

[Play i pekvyn](../tracker/src/touch_surface.inc) startar Song på vald rad från början av varje Chain. [Spelaren](../chipnomad_lib/playback.cpp) flyttar varje spår efter dess egna fraslängder. När första frasen är åtta steg på T2 och sexton på T1, sammanfaller början av T2:s andra fras med steg 09 på T1. I ett prov med en loopande referensfras och målspårets andra fras hade T1 fel startposition i 15 739 av 16 384 längdpar om läsningen började om på 01. Vi testade varje kombination från 1 till 128 steg med samma vikt. Detta är ett konstruerat gränsprov.

Med Cycle 5 och Continue på T2 möter samma källrad olika slag på T1. Över fem fraser på vardera 16 steg spelar varje sådan rad 16 gånger. När T1 spelar på fjärdedelarna sammanfaller varje rad med T1 fyra gånger, medan den ligger i en lucka tolv gånger. Ingen fast källrad kan uppfylla samma regel vid varje varv.

### Konsekvenser för en appversion

1. Börja från samma Song-rad som Play och räkna fram till den valda frasens start. Läs varje spår via dess faktiska Chain eller Pattern. Använd [sourceStep och nextPhase](../chipnomad_lib/project.h) och samla alla tillfällen då en markerad källrad spelar under den valda frasen. Skilj på slag, lucka, blandat och okänt. Ett avslutat spår får inte förvandlas till ett fält av lediga platser.
2. Ange tydligt att relationen avser **skrivna steg i den valda frasens första genomspelning**. Uteslut källrader med motstridiga träffar. Ett nytt loopvarv kan få en annan fas. Fast ifyllnad kan inte lova ständig följsamhet vid Drift, Evolve eller olika looplängder. Vid hopp eller oförutsägbar steglängd, behåll de oberoende alternativen.
3. Erbjud bara ett spår med användbara skrivna slag och förklara om en delad målfras också ingår i referensen. I det fallet ska användaren först välja **Make unique**. Kontrollera även att ett nytt slag inte ändrar en efterföljande ärvd nivå eller ett ärvt instrument över frasgränsen. Behåll spärrar, Tail risk och Shared från Preview 43.
4. Beräkna förslaget utanför ljudtråden på ett stabilt underlag. Använd samma mask i förhandslyssning och Apply. Kontrollera spår, position och ändringshistorik före bekräftelse. Undvik kopierad timing, dubblerad Swing och nya projektfält.
5. Behåll **Add** som önskemål. Ett byte av referens, mängd eller skyddad paus ska omedelbart visa nya tillägg och faktiskt antal. Övrig uppspelning ska fortsätta. Håll originalet och de oberoende alternativen tillgängliga.

## Avgränsning och beslut

HTML-provet har två lokala ljud och en enda 16-stegstakt. Det läser inga AMBR-projekt. C++-provet gör en separat kontroll med befintliga funktioner för att hitta nästa steg, inklusive övergång över Song-rad, loop av, två vyer och Cycle. Det simulerar vanlig stegordning. Det varken renderar ljud eller beräknar slutlig tid i millisekunder efter effekter.

Före integration behöver vi avgöra om den tydliga relationen är värd att ett förslag ibland innehåller färre nya slag. Bedöm också om de korta ljuden låter avklippta och om ett spårval går att förstå direkt. Varken Androidappen, dess ljudmotor eller projektformatet har ändrats under förstudien.
