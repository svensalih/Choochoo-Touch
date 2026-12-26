# Förstudie inför Preview 34 · Existing

> Förstudien nedan beskriver läget före implementation. För den färdiga funktionen i Preview 34, se [spelguiden](AMBR_EVOLVE.md#existing-34).

[PDF och mobilmodell i en ZIP-fil](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview34-study-zip/AMBR-Preview-34-Forstudie.zip) · [Provprotokoll](../TESTING.md#preview-34-study) · [Mätvärden](../tools/ambr_existing_study/results.txt)

**Rekommendation.** Behåll Repeat som förval. Ge Fill ytterligare ett val, **Existing**. Behåll placeringen av extraslagen och använd ljud som redan finns på de markerade stegen. Fördela extraslagen jämnt mellan ljuden. Låt valen ligga kvar när frasen upprepas. Prova detta med en egen sampling innan beslut om implementation.

**Omfattning.** Förstudie på High, med [Preview 33](https://github.com/svensalih/Choochoo-Touch/tree/06d48b29cdc07fc9e7aac7e12c4b17a751b5724d) som grund. Koden i [studien](../tools/ambr_existing_study/) används enbart i fristående försök. Androidappen, ljudmotorn, projekten och CCT 39 ligger kvar på Preview 33.

## Vad skulle det ge när man gör musik?

Anta att A, B och C är tre korta chops ur samma inspelning. I en 16-stegsfras har du lagt A, B, C och A på fjärdedelarna. Du vill att de tre ljuden ska turas om i luckorna. Här är utfallet i modellen för **+4 hits** med startvärde 1.

| Steg | 01 | 03 | 05 | 07 | 09 | 11 | 13 | 15 |
|---|---|---|---|---|---|---|---|---|
| Egna slag | A | – | B | – | C | – | A | – |
| Repeat | A | +A | B | +B | C | +C | A | +A |
| Existing | A | +B | B | +C | C | +A | A | +B |

På 03 får du höra B redan innan det egna B på 05. Med Ghost Notes kan det låta som ett svagt förslag till nästa slag. För en ensam hi-hat på samma ton och samma instrument ger båda lägena samma resultat. Där gör Ghost Notes och Velocity större nytta. Det finns heller ingen anledning att byta till Existing för att enbart ändra antalet slag.

### Prova med dina egna ljud

1. Packa upp ZIP-filen och öppna **AMBR-Preview-34-Existing.html** i en webbläsare med JavaScript. Den fungerar offline. I tyst läge kan du följa markören direkt.
2. Välj **Existing**. Tryck på + B på 03. Steg 05 markeras. Välj **Repeat** och tryck på + A på 03. Nu hämtas ljudet från 01. Jämför samma plats och samma antal i båda lägena.
3. Öppna **Prova med egna ljud** och välj tre egna, korta WAV-filer på högst 2 MB styck. Börja gärna med en stängd hi-hat, ett kantslag och en öppen hi-hat. Modellen använder filerna lokalt och innehåller ingen testlåt.
4. Slå av Ghost Notes och lyssna på en takt i respektive läge. Slå på igen och prova **Förlopp**. Med 80 BPM hinner du höra tre sekunders uppbyggnad och tre sekunders återgång.
5. Välj **Original**. Tryck på en ruta för att växla mellan A, B, C och tomt. Prova A, A, A, B i grundrytmen. Bedöm om det ovanliga ljudet B kommer in lagom ofta. Prova sedan en längre sampling och lyssna efter avbrutna utklingningar.

Modellen visar en hel markering med 16 steg, tre ljud som motsvarar chops i samma instrument och lika grundstyrka. Den låter dig inspektera källor och använder en förenklad webbläsarspelare med kort uttoning före nästa slag. Ändringar avbryter provlyssningen. Original och stegrutorna hör till förstudien. Appens förslag är mindre.

## En enda ny valmöjlighet i Fill

Gå som nu till **Phrase → Menu → Evolve → Activity → Fill**. När det finns fler än ett möjligt ljud visas **Repeat** och **Existing** bredvid varandra. Tryck en gång för att byta. Markera aktivt val med både understrykning och ljus bakgrund. Låt **Bypass** fortsätta sköta jämförelsen med originalet. Behåll **Remove**, **Apply**, **Cancel** och transporten.

- Föreslagen placering är på hjälpraden som idag visar *Repeat last hit*. Ge de två källorna egna tryckytor bredvid Remove och låt tryck på parameternamnet stänga detaljerna. Alternativt kan den befintliga informationsraden växla källa om hjälpraden blir för trång. Mät minsta text och tryckyta först. [EvolvePanel](../tracker/src/touch_panel.h) har plats för 15 rader. [layoutEvolve](../tracker/src/touch_batch.inc) kan redan använda hela ytan. En ny permanent rad riskerar att tränga undan räknaren.
- Visa *One sound · Repeat* när källorna är identiska och *No gaps* när luckor saknas. Om ett sparat Existing för tillfället saknar alternativ ska inställningen finnas kvar. Visa då exempelvis *Existing · 1 sound*. Det ska alltid gå att återgå till Repeat.
- Behåll det befintliga reglaget för antal. Förklara Low och High som svagaste och starkaste extraslag räknat från det **lånade ljudets** skrivna volym. Steg med samma volym kan låta olika starkt om inspelningarnas nivåer skiljer sig.
- Ingen extra slumpknapp i första versionen. Bekräfta först om samma ljud varje varv passar arbetssättet. En ny fördelning per komplett förlopp kan prövas senare. Lägg inte till nya toner, Mutation eller Scale i detta steg.

## Hur bör källan väljas?

Jämförelse med 4 096 olika startvärden per metod. Fyra extraslag i samma luckor i två enkla 16-stegsfraser. Alla källor hade samma instrument, egen volym 100 och olika skrivna noter där bokstäverna skiljer sig. A, A, A, B mäter hur stor plats ett sällsynt ljud tar. A, B, C, A mäter spridning och hur ofta extraslaget återanvänder föregående skrivna ljud.

| Metod | Andel B i A A A B | Antal olika ljud bland fyra extra i A B C A, medel | Samma som föregående skrivna i A B C A |
|---|---:|---:|---:|
| Slumpa bland skrivna rader | 24,83 % | 2,323 | 37,70 % |
| Slumpa bland unika ljud | 49,95 % | 2,405 | 33,24 % |
| Kräv annat ljud när möjligt | 75,00 % | 2,496 | 0,00 % |
| Fördela jämnt, undvik upprepning vid lika antal | 50,00 % | 3,000 | 6,41 % |

Den balanserade metoden gav störst spridning i dessa exempel. Att alltid kräva ett annat ljud gav det sällsynta B tre gånger så stort utrymme som i den skrivna rytmen. Om ett slag är tänkt som en sällsynt accent kan även två B vara för många. Begränsa markeringen eller välj Repeat. Protect styr vilka slag som får vila i Thin och Build. Vi föreslår att det skyddet behåller den betydelsen.

**Hur ofta ska det ändras?** Med samma startvärde får ett steg samma källa även efter en omstart. Med nya startvärden i följd byttes 50,70 % av de balanserade extraslagen i A, B, C, A och 0 % i A, A, A, B. När det finns få likvärdiga alternativ ger nya slumptal ofta samma svar. En fast fördelning gör att du kan lära dig rytmen. Duration och Recovery sköter rörelsen. Resultaten gäller de två provfraserna. Vilket som låter bäst är en lyssningsfråga.

## Teknik och avgränsning

1. **Placering.** Återanvänd [evolveFill::Plan](../chipnomad_lib/phrase_fill.inc) för luckor, rangordning, tidskurva och Ghost Notes. Källraderna finns i originalet. Låt antalet avgöra hur många redan planerade platser som hörs. Nya extraslag får aldrig bli källor i samma beräkning.
2. **Urval.** [Försökskoden](../tools/ambr_existing_study/model.h) samlar godkända one-shots inom varje sammanhängande del av markeringen och inom Cycle. En omarkerad rad, Note Off, Rest, olämplig not eller en rad med endast parameterdata skiljer grupperna åt. Inga lån från föregående eller nästa grupp. Tomma inledande rader behålls. En källa kan ligga senare i samma grupp.
3. **Ljudets identitet.** Räkna varje kombination av instrument och skriven not som ett eget ljud för vanliga samplingar. För chops räknas instrument och chop enligt [chopvalet i Phrase](../tracker/src/touch_note.h). Ett positivt giltigt Slice-kommando, SLI, har företräde. SLI 0 återgår till notval. Två skrivna rader kan vara samma ljud även om volymen skiljer sig. Behåll hela källans not, instrument, grundnivå och SLI tillsammans. En verklig transponering i Chain kan ändra vilken chop som slutligen hörs. Prova därför transponerade förekomster innan implementation godkänns.
4. **Fördelning.** Gå i den ordning Fill aktiverar luckor. Ta det ljud som hittills använts minst bland extraslagen i rätt grupp. Vid lika antal föredras ett annat ljud än det närmast föregående skrivna. Använd befintligt frö, målrad och ljudets första skrivna rad för reproducerbar utslagsgivning. För valt annat ljud hämtas närmaste användbara förekomst. Vid lika avstånd vinner den tidigare. Väljs samma ljud som Repeat används precis dess rad. Fröet för övriga Evolve-parametrar lämnas orört.
5. **Arv.** [Uppspelningen](../chipnomad_lib/playback.cpp) behåller instrument och volym mellan stegen. Vid en följande ofullständig rad eller okänd fortsättning får prototypen endast byta till källor med samma instrument, skrivna ingångsnivå och SLI-värde som Repeat. När inga andra säkra ljud finns används Repeat. Därför kan en sista lucka föreslå samma ljud även med Existing. Skyddet kan även påverka fördelningen på andra steg. Kontrollera ärvd ton, noter utan egen volym, FX, hopp och frasgränser innan skarp användning.
6. **Kostnad.** Förslaget tar högst kvadratisk tid för 128 steg vid redigering och linjärt tillfälligt utrymme. Förbered valt källindex i producentkön för både förhandslyssning och hela projekt, så som [Preview 33](../chipnomad_lib/chipnomad_lib.cpp) gör. Förslaget kan ersätta tabellen med källindex i den plan som ljudtråden redan får. Provet har två planer för att kunna jämföra. Inga nya PCM-kopior behövs för att peka på ett instrument. Inga slutsatser om Androidlatens från dessa prov.
7. **Frysning och lagring.** Använd samma plan i [renderFrozenPhrase](../chipnomad_lib/phrase_evolve.h) och vid export. Freeze låser tiden. Apply sparar inställningen. Save as Phrase ska ensam skriva nya redigerbara noter i en kopia. Planera ett versionsstyrt källfält i [projektformatet](../chipnomad_lib/project_io.cpp) först när Existing används. Äldre Fill tolkas alltid som Repeat. Återskapa källorna från den sparade markeringen och fröet. En ändrad källa kan förändra utfallet efter Freeze. Erbjud statisk kopia för exakt radval. Ingen ändring av formatet i förstudien.

## Vad som har verifierats

- [C++-provet](../tools/ambr_existing_study/probe.cpp) jämförde 65 536 par av åttastegsrytm och markering, 101 945 kombinationer med valbart antal, tio slags hinder och 16 768 konfigurationer av längd, Cycle och Continue. Det kontrollerar källraderna inom Cycle. En full transport över Chain-gränser med Continue återstår.
- I den riktiga motorn med statiska kopior vid 8 kHz sjönk en efterföljande ärvd not i ett oskyddat prov till 40 % av rätt nivå. Vid byte till ett instrument med omvänd signalpolaritet ärvdes även fel instrument. Skyddet gav ursprunglig nivå och polaritet i de båda proven. Ett separat prov bevarade nästa ärvda not vid frasbyte. Ett kort ljud kapade en längre utklingning i samma spår.
- När bara chop 128 innehöll signal gick det att låna den på 25 % nivå. Samma signal vid block om 64, 117, 250 och 512 ramar. 24 statiska kopior med varierande antal, Ghost och startvärde sparades och öppnades med rätt not, instrument, volym och dämpning. Två spår i det avgränsade Memory-provet höll isär sina tillstånd.
- [Mobilmodellen](../tools/ambr_existing_study/model.html) matchade rang, Repeat och Existing i 4 096 testmönster. Webbläsarprov utan nätverk vid fyra bredder. Filer valdes, felaktiga filer avvisades och rätt ljudbuffertar schemalades. Ingen mänsklig lyssning eller fysisk Androidverifiering har gjorts.

**Beslut före implementation.** Prova först modellen med egna ljud samt de återstående proven för Preview 32 och 33. Bedöm om den jämna fördelningen är användbar också för sällsynta accenter. Rekommenderad nivå för en godkänd implementation är Extra High för att samordna liveändringar, ärvda värden, Freeze, Undo, export, CCT och delade fraser. Samspel med Age, Drift, Interaction, Timing, FX och Healing i verklig transport behöver egna prov.
