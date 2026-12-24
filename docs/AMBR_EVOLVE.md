# Evolve i AMBR 0.3.0 Preview 12

**Evolve** låter enskilda anslag i en Phrase bli svagare eller starkare för varje varv tills de når sina mål. Noternas positioner och siffrorna i Volume ligger kvar. Vill du förändra klangen finns Age kvar under Instr. Drift styr spårets förskjutning.

## Hör skillnaden på 12 sekunder

1. Använd en egen Phrase med flera korta samplingar eller chops som återkommer. Låt samma Phrase gå i en loop. Välj gärna ett instrument med volym runt 80–100 och utan effekter på raderna.
2. Öppna **Phrase → Menu** och tryck på **Evolve** uppe till höger vid frasnumret. Första gången väljs alla lämpliga noter i frasen. Vid nästa besök visas det sparade urvalet.
3. Dra **Velocity** till ±60 %, **Duration** till **4 Bars** och **Recovery** till **4 Bars**. Dra direkt över respektive värde. Tryck Stop och Play för att börja vid noll.
4. Vid 80 BPM når förloppet 100 % på 12 sekunder från frasens start. Den första valda noten blir svagare. Nästa blir normalt starkare. När det står **Returning** rör sig styrkorna tillbaka under 12 sekunder. Förloppet börjar sedan om.
5. Tryck **Bypass** för att höra de kommande anslagen med ursprunglig styrka. Tiden fortsätter att gå. Tryck igen för att jämföra. **Apply** sparar inställningarna i frasen. Bypass är tillfälligt. **Cancel** tar tillbaka tidigare inställningar.

## Välj vilka noter som får förändras

Dra över radnumren i Phrase. Tryck på rader för att lägga till eller ta bort enskilda steg i markeringen. Tryck **Evolve** bredvid **All**. En ny markering ersätter tidigare urval för frasen när du trycker Apply. Alla andra rader behåller sin styrka. **Shared** betyder att samma fras används flera gånger. Använd **Make unique** i Chain först om du vill ändra inställningarna för en enda förekomst.

- **Velocity** anger det största tillåtna utslaget i procent av värdet i Volume. Börja gärna med 20 % efter snabbtestet. Varje markerad källrad får ett stabilt mål inom gränsen. Nivån stannar inom 1–127. En not på 127 kan enbart bli svagare. Sätt Velocity till 0 och tryck **Apply off** för att ta bort Evolve.
- **Duration** väljer 1, 2, 4, 8, 16, 32, 64, 128 eller 256 aktiva takter. En takt motsvarar fyra beats. Med en fyrataktersloop och Duration 16 Bars tar det fyra varv att nå målet. Välj 64 Bars för sexton varv.
- **Recovery** väljer samma tider för återgången. **Off** håller kvar slutläget. Nya tider tillämpas på den tid som redan gått, så procenttalet kan ändras direkt. Progress anger förloppet, inte volymen.

## När en fras återkommer

Inställningarna hör till frasen. Tiden är separat på varje spår för varje fras. Vid följden 20, 20, 21, 20 fortsätter 20 där den stannade före 21. Tomma rader och Mute räknas medan frasen är aktiv. Cycle upprepar samma urval av källrader. Med Stop följt av Play börjar förloppet om. Spara med **Save As** för att behålla det äldre projektet.

## Om du inte hör någon skillnad

Kontrollera antalet träffar i panelen. Prova korta engångsljud eller chops med egna instrumentnummer och angiven volym över noll. Låt en vald not återkomma flera gånger innan du bedömer effekten. En ensam not på frasens första steg med en återgång lika lång som halva frasen kan alltid träffa precis när förloppet är tillbaka på noll. Öka i så fall Duration eller välj Recovery Off.

Rader med egna FX, aktiva Tables, modulation, loopade eller stretchade samplingar samt ärvda instrument eller volymer lämnas utanför. Även en Table som är aktiv på spåret kan undanta enskilda anslag. Evolve styr nya anslag under sequenceruppspelning. Provlyssning av en enskild cell använder ursprunglig styrka. En redan klingande ton behåller sin styrka tills nästa anslag.
