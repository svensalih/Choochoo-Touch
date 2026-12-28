# Var landar tredje slaget?

**AMBR Pocket Tracker · Förstudie inför Preview 46**

Utgångspunkt är [Preview 45](https://github.com/svensalih/Choochoo-Touch/tree/9fa5d84d0ad77024bb117ccb12ffe606378e42cd). Appen är oförändrad. [Öppna det fristående rytmprovet](../tools/ambr_groove/shift/try.html) i en webbläsare.

> **Rekommendation.** Låt Shift flytta förslaget en rad i Phrase åt gången. Behåll de fem rytmerna och ge Euclidean en plats i Pattern. Visa Hits och Grid när du väljer Euclidean.

## Samma ljud, olika tyngd

Tänk dig en kick på varje fjärdedel. På spåret bredvid vill du lägga ett kort chop tre gånger. Behåll tempot på 80 BPM. Byt enbart Grid och lyssna på det sista slaget.

| Spår eller val | Puls 1 | Puls 2 | Puls 3 | Puls 4 |
|---|---|---|---|---|
| Kick | 01 | 05 | 09 | 13 |
| 3 slag · 1/16 | 01 | 07 | **12** | – |
| 3 slag · 1/8 | 01 | 07 | – | **13** |
| 3 slag · 1/8 · Shift +1 | 02 | 08 | – | **14** |

Med **1/16** leder det sista chopet in i fjärde kicken. Med **1/8** landar de tillsammans. Vid 80 BPM skiljer det 187,5 ms. **Shift +1** ger hela förslaget en ny plats mot kicken. Avstånden mellan de tre slagen är kvar.

## Prova på en minut

1. Öppna **AMBR-Rytmprov-46.html**. Välj ett kort eget ljud och gärna en kick längre ned på sidan. Utan ljud kan du följa markören.
2. Tryck **Spela**. Växla mellan **1/16** och **1/8**. Rutorna visar ditt val direkt. I provet hörs bytet från nästa takt.
3. Välj **1/8** och dra **Shift** till **−1**. Du får 06, 12 och 16. Ettan flyttas till sista steget och fungerar som upptakt när loopen upprepas.

Du kan stanna här och avgöra om du skulle använda den nya placeringen. Provet är lokalt, saknar färdig låt och skriver ingenting till ditt projekt.

# Tre val med olika uppgifter

**Euclidean** sprider ett valt antal slag så jämnt som rutnätet tillåter. Om åtta platser ska delas mellan tre anslag blir avstånden 3, 3 och 2. Den kortaste vägen tillbaka till ettan är också en del av rytmen.

| Val | Vad du bestämmer | Första värde |
|---|---|---|
| Hits | Hur många mål du vill ha i hela takten | 3 |
| Grid | Vilka platser fördelningen börjar från | 1/16 |
| Shift | Hur många steg i Phrase mönstret flyttas | 0 |

## Grid ändrar fördelningen

I en takt med fyra pulsslag och fyra steg per puls ger 1/4 fyra möjliga platser, 1/8 åtta och 1/16 sexton. Tabellen visar hela takten före Shift. Mellanrummen delar upp pulsslagen.

```text
Steg     01    05    09    13
1/4      +...  ....  +...  +...   01 09 13
1/8      +...  ..+.  ....  +...   01 07 13
1/16     +...  ..+.  ...+  ....   01 07 12
```

**Fyra slag kan låta likadant.** Alla tre rutnäten ger 01, 05, 09 och 13 med fyra slag och Shift 0. Vid 1, 2, 4 och 8 slag ger 1/8 och 1/16 samma mål. Visa ett kort tips när bytet ger samma rytm. Dölj aldrig ett val som behövs för nästa justering.

**Tätare än rutnätet.** Vid nio slag går bara 1/16 att välja. Visa vad som krävs för det andra valet, exempelvis *Lower Hits to 8*. Bevara nio tills användaren själv ändrar.

## Shift flyttar hela förslaget

**+1 betyder ett steg senare, −1 ett steg tidigare.** Med 1/8 kan förslaget därför börja på 02. Avstånden förblir multiplar av två. Samma förskjutning gäller varje varv. Drift rör sig över tid och Microtiming finjusterar när en enskild not börjar.

# När passar vilket verktyg?

| Mål | Väg i AMBR | Vad som händer |
|---|---|---|
| Få plats med två nya slag | Suggest rhythm → Even | Söker lediga luckor och anpassar placeringen. |
| Börja med en känd figur | Pattern → Tresillo | Siktar på 01, 07, 13. Egna slag står kvar. |
| Hitta ett eget läge | Föreslaget Pattern → Euclidean | Bestäm antal, rutnät och hur figuren ligger mot pulsen. |
| Låta rytmen växa över tid | Evolve → Fill → Rhythm → Euclid | Ordnar tillfälliga extraslag med vald rotation och utveckling. |

## Varför behålla Even?

Prova ett eget slag på **01** och en skyddad paus på **07**. I Preview 45 ger **Even +2** stegen 01, 06, 12. Förslaget **Hits 3 · 1/8** lämnar 01, 13. Samma spärr får olika musikaliska följder beroende på om du prioriterar antal eller figur.

Med **Shift +1** ligger målen på 02, 08 och 14. Din egen 01 är kvar. Fyra slag hörs därför totalt. Visa *3 of 3 · 1 extra* och *Apply +3*. I provet kan du växla till **Original** och höra din egen etta igen.

## Varför flytta en rad i taget?

Vi prövade varje kombination av två egna slag och en annan plats med X på sexton steg. En exakt träff kräver att båda egna slagen ingår i figuren och att inget mål träffar X.

| Tre slag på åttondelar | Exakta träffar av 1 680 |
|---|---|
| Fast Tresillo | 39 |
| Flytta två rader åt gången | 216 |
| Flytta en rad åt gången | **432** |

Det är ett mått på möjliga placeringar. En flyttad rytm kan byta musikalisk funktion. Låt användaren välja med örat och behåll Shift 0 när en ny figur öppnas. Provet säger inget om hur vanliga dessa fall är i verkliga låtar.

# Så kan Pattern kännas i handen

**Phrase → markera radnummer → Autofill → Pattern** behåller samma väg. Den som vill höra Backbeat trycker på namnet som i Preview 45. Den som väljer **Euclidean** får tre värden på samma yta. Den här skissen gäller appförslaget. HTML-provet har en egen väljare för jämförelsen.

```text
  Välj en figur                Efter val av Euclidean
  Offbeat     Backbeat         < Patterns     Euclidean
  Tresillo    Cinquillo        Hits             3 of 8
  Double tresillo              Grid     1/4   1/8   1/16
  Shift        0 steps         Shift           +1 step
  Original   Euclidean >       Original          3 of 3
```

Ge Double tresillo hela raden. I väljarläget placeras **Euclidean** bredvid Original och antalet träffar i rubriken efter val. Behåll de sexton rutorna och knapparna för uppspelning på samma platser i båda lägena. Prova läsbarheten på en smal telefon.

- **Dra på värdet** för att höra läget under uppspelning. Ett kort tryck öppnar sifferinmatning med tecken för Shift. Håll reglagen innanför telefonens kant. Grid väljs direkt.
- **Egna slag och X** stannar på sina rader. Beräkna figuren från taktstart, förskjut och begränsa sedan till markeringen. Med 06–16 markerat ger tre slag på 1/8 vid Shift 0 bara 07 och 13. En spärr på 07 lämnar endast 13.
- **Original** växlar förhandslyssning. **Cancel** tar bort utkastet. **Apply +N** skriver hörda tillägg som redigerbara noter i ett enda ångrasteg. Ingen skrivning vid noll nya slag. Bevara varningen för delad fras.
- **En takt först.** Behåll 16 steg med Cycle av eller 16. Längre figurer, trioler och spårkopplingar behöver separata beslut. Ändra aldrig fraslängd, tempo eller projektets rutnät genom Grid.

> **Före införande.** Jämför samma korta chop i Preview 45 och i provet. Kontrollera om Shift räcker för att få den rytm du vill ha. Om det är svårt att hitta Pattern, förenkla ingången först.

# När nästa slag kapar ljudet

Vid 80 BPM varar ett normalt steg i det här provet 187,5 ms. En sampling på 800 ms visar en viktig skillnad mellan två figurer med samma antal slag. Det kortaste mellanrummet kan ligga över taktgränsen.

| Tre slag | Kortaste avstånd | Tid | Utrymme för 800 ms |
|---|---|---|---|
| 1/16 · 01, 07, 12 | 5 steg | 937,5 ms | 137,5 ms kvar |
| 1/8 · 01, 07, 13 | 4 steg | 750 ms | 50 ms saknas |

**Verifierat i koden.** På en tom takt med Tresillo som förslag är *Tail risk* av. Varningen i Preview 45 följer tidigare skrivna slag fram till nya slag. De nya slagen saknar egna beräknade ljudlängder. När 13 redan är skriven med längden 800 ms och 01 föreslås, tänds varningen i motsvarande modellprov.

**Det vi behöver lyssna efter.** Prova ett längre chop och växla mellan 1/16 och 1/8. Kontrollera särskilt 13 → 01. HTML-provet använder en röst per spår med kort uttoning före nästa slag. AMBR:s pitch, envelope, timing, effekter, uppspelningsfönster och nästa fras kan ge andra resultat.

## Rekommenderad ändring vid bekräftat problem

1. Beräkna avståndet till nästa anslag på samma spår för både skrivna och föreslagna noter. Använd valt chop, dess spelfönster och samplingsfrekvens. Räkna över taktgränsen när upprepningen är känd.
2. Visa exempelvis *13 → 01 · Tail risk* på befintlig statusrad. Bevara möjligheten att medvetet kapa ljudet. Flytta inga slag automatiskt.
3. Prova både korta ljud och långa svansar på en telefon. Jämför förhandslyssning med Apply och återöppnad projektkopia. Prioritera en missvisande varning före ytterligare rytmval.

**Begränsning.** Raka steg vid konstant tempo är en beräkningsmodell. Varken ljudkvalitet, hörbar kapning på telefon eller en förbättring av groove har verifierats.

# Teknisk bedömning och underlag

## En liten ändring på redigeringstråden

Återanvänd [Euclid::pulse](https://github.com/svensalih/Choochoo-Touch/blob/9fa5d84d0ad77024bb117ccb12ffe606378e42cd/chipnomad_lib/phrase_euclid.h) för 4, 8 eller 16 platser. Sätt rotationen till noll där. Översätt sedan varje träff till en frasrad. Förskjut även de fem fasta figurerna i [RhythmSuggestions](https://github.com/svensalih/Choochoo-Touch/blob/9fa5d84d0ad77024bb117ccb12ffe606378e42cd/tracker/src/touch_suggest.h) på samma sätt.

```text
För varje träff i, räknad från noll
rad = (i × (16 / Grid) + Shift + 16) mod 16
tillägg = mål ∩ markering ∩ lediga rader utan X
```

Grid är här nämnaren, exempelvis 8. Shift i provet går från −8 till +8. Ändlägena är samma rotation. Bevara en separat målmask för räkningen. Använd befintlig kontroll av instrument, ärvda värden, FX, EQ, Evolve-skydd och ändringshistorik. Återanvänd RhythmPreview och den gemensamma skrivningen. Inga nya projektfält eller beräkningar på ljudtråden behövs enligt förslaget.

## Vad mätningen visar

- 448 kombinationer av Grid, Hits och 16 lägen för Shift gav **243 olika figurer** före spärrar. 1/16 gav 171. 1/8 tillförde 56 och 1/4 ytterligare 16. Samma antal slag kan ge återkommande lägen. Offbeat har fyra distinkta lägen och Backbeat åtta.
- Fyra av fem fasta figurer gick att uttrycka med Euclidean och Shift. Double tresillo kräver sin egen figur. Behåll alla fem som snabbval.
- [Resultat och reproduktion](../TESTING.md#shift-46) omfattar 752 640 kombinationer med egna slag och X, 60 928 delmarkeringar och 8 400 jämförelser med Preview 45. Webbläsarprovet kontrollerade placering, tryckytor och ljudschemaläggning med tysta WAV-filer. Ingen Androidversion byggdes eller ändrades.

## Källor och avgränsning

[Toussaint, 2005](https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf) beskriver jämn fördelning. [monome norns](https://monome.org/docs/norns/reference/lib/er/) skiljer antal slag, platser och rotation. [Ableton Live 12, 12.3.5](https://www.ableton.com/en/live-manual/12/midi-tools/) skiljer steglängd och rotation. [Torso T‑1](https://docs.torsoelectronics.com/t1/core-concepts/custom-rhythms/) kombinerar generering med manuell redigering. Valet att alltid flytta ett Phrase-steg är vårt förslag för AMBR.
