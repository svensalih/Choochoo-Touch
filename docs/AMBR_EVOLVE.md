# Evolve i AMBR 0.3.0 Preview 12a

**Evolve** ändrar hur hårt de enskilda slagen hörs när samma Phrase återkommer. Några tonar ned, andra behåller sin kraft. Positionerna och siffrorna i Volume ligger kvar. Age i Instr styr klangen och Drift styr tidsförskjutningen.

## Hör skillnaden efter en takt

1. Välj en återkommande Phrase med minst två korta anslag på olika rader. Använd gärna samma sampling, instrument och Volume 100 på båda. Lyssna på spåret i Solo om övriga ljud täcker skillnaden.
2. Öppna **Phrase → Menu → Evolve** uppe till höger vid frasnumret. Första gången väljs alla lämpliga noter. Vid nästa besök visas det sparade urvalet.
3. Dra **Velocity** till **75 %**, **Duration** till **1 Bar** och **Recovery** till **Off**. Tryck Stop och Play för att börja vid noll. Lyssna under uppspelning i Evolve. Du kan vänta med Apply.
4. Vid 80 BPM når förloppet 100 % efter tre sekunder. När de valda raderna spelas igen har den första 10 % av sin ursprungliga amplitud och den andra 100 %. De stannar där med Recovery Off. I en längre fras kan du behöva vänta ett helt varv för att höra båda igen.
5. Tryck **Bypass** för att höra de kommande anslagen med ursprunglig styrka. Tiden fortsätter att gå. Tryck igen för att jämföra. **Apply** sparar inställningarna i frasen. Bypass är tillfälligt. **Cancel** tar tillbaka tidigare inställningar.

## Välj vilka noter som får förändras

Dra över radnumren i Phrase. Tryck på rader för att lägga till eller ta bort enskilda steg i markeringen. Tryck **Evolve** bredvid **All**. En ny markering ersätter tidigare urval för frasen när du trycker Apply. Alla andra rader behåller sin styrka. **Shared** betyder att samma fras används flera gånger. Använd **Make unique** i Chain först om du vill ändra inställningarna för en enda förekomst.

## Velocity och Softest

Velocity styr hur stor skillnaden kan bli. **Softest** visar lägsta mål avrundat till hela procent när alla valda noter kan påverkas. Nivåerna avser varje anslags egen amplitud före spår- och mastereffekter. Hur starkt de upplevs beror även på ljudet och mixen.

| Velocity | Svagaste mål | Starkaste mål vid flera anslag |
| --- | --- | --- |
| 0 % | 100 % | 100 % |
| 25 % | 70 % | 100 % |
| 50 % | 35 % | 100 % |
| 75 % | 10 % | 100 % |
| 100 % | 1 % | 100 % |

Dra Velocity till 0 och tryck **Apply off** för att ta bort Evolve. En ny inställning börjar på 50 %, 4 Bars och 4 Bars. Projekt från Preview 12 behåller sina sparade inställningar och använder den nya dynamikkurvan i Preview 12a.

## Hur förändringen rör sig

- **Duration** väljer 1, 2, 4, 8, 16, 32, 64, 128 eller 256 aktiva takter. En takt motsvarar fyra beats. Med en fyrataktersloop och Duration 16 Bars tar det fyra varv att nå målet. Välj 64 Bars för sexton varv.
- **Recovery** väljer samma tider för återgången. **Off** håller kvar slutläget. Nya tider tillämpas på den tid som redan gått, så procenttalet kan ändras direkt. **Progress** visar hur långt förloppet har kommit.

Anslagen rör sig i olika takt mot sina mål. Efter en hel återgång får de nya mål. Den svagaste platsen flyttas till nästa spelbara rad i urvalet. Har du valt exakt två anslag växlar de roller. En ensam vald rad når alltid den lägsta nivån och får ny hastighetskurva. Med **Recovery Off** behåller anslagen sina mål tills du startar om eller ändrar inställningarna.

## När en fras återkommer

Inställningarna hör till frasen. Tiden är separat på varje spår för varje fras. Vid följden 20, 20, 21, 20 fortsätter 20 där den stannade före 21. Tomma rader och Mute räknas medan frasen är aktiv. Cycle upprepar samma urval av källrader. Med Stop följt av Play börjar förloppet om. Spara med **Save As** för att behålla det äldre projektet.

## Om du inte hör någon skillnad

Kontrollera antalet träffar i panelen. Prova korta engångsljud eller chops med egna instrumentnummer och angiven volym över noll. Låt en vald not återkomma flera gånger innan du bedömer effekten. En ensam not på frasens första steg med en återgång lika lång som halva frasen kan alltid träffa precis när förloppet är tillbaka på noll. Öka i så fall Duration eller välj Recovery Off.

Rader med egna FX, aktiva Tables, modulation, loopade eller stretchade samplingar samt ärvda instrument eller volymer lämnas utanför. Även en Table som är aktiv på spåret kan undanta enskilda anslag. Evolve styr nya anslag under sequenceruppspelning. Provlyssning av en enskild cell använder ursprunglig styrka. En redan klingande ton behåller sin styrka tills nästa anslag.
