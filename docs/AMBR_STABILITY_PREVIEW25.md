# AMBR Preview 25 · Stabiliseringsanalys

**Åtgärda Unfreeze och kontrollera hur Save as Phrase påverkar länkade spår före nästa funktion.** Motorn från `440d7014` har körts på Linux. Appen, projektformatet och APK-filen är oförändrade. Resultaten nedan gäller reproducerbara motorprov med syntetiska insignaler. Lyssning och mätning på Android återstår.

## 1. Unfreeze kan ge en oväntad accent

Två rader i samma 16-stegsfras har samma instrument och Volume 100. Memory är 60 % och Healing 4 turns. Efter fem hela varv sparades båda på 40 % med Freeze. Båda radvärdena fanns i den öppnade CCT 30-filen.

| När frysningen släpps efter öppning | Nästa rad 09 | Nästa rad 01 därefter | Följande rad 09 |
| --- | ---: | ---: | ---: |
| När bara 01 har spelat | **100 %** | 40 % | 85 % |
| När både 01 och 09 har spelat | 40 % | 40 % | 40 % |

Utfallet var likadant vid tillfällig förhandslyssning, direkt projektändring och förhandslyssning följd av Apply. Cancel återgav båda frysta nivåerna. Den första avvikelsen motsvarar ungefär 8 dB högre förstärkning än väntat.

**Orsak i koden.** [PhraseMemory](../chipnomad_lib/phrase_memory.h) skapar en post först när raden spelar. Vid Unfreeze överför `Charge::edit` det frysta värdet enbart till redan skapade poster. Saknas en post på det aktuella spåret börjar nästa anslag med tomt minne. Samma problem kan därför beröra ett spår som precis börjat använda en delad fras.

**Förslag.** Låt första verkliga anslaget på varje berörd rad ärva det frysta värdet en gång per spår. Håll isär sparat läge och utkast. Ett uteblivet anslag ska inte förbruka värdet. Nollställ vid ny transport enligt dagens Stop → Play. Undvik att skapa röstposter för 1 024 fraser i ljudtråden. Kontrollera även delade fraser, Cycle, vila med Activity, Cancel och Undo. Mål för tabellen är 40 % i samtliga celler.

**Tills vidare.** Låt de frysta raderna spela en gång efter öppning innan du väljer Unfreeze. Med Activity kan någon rad behöva fler varv.

## 2. En kopierad fras kan ändra rytmen på ett annat spår

T1 styr T2 via Interaction. Båda har anslag på 01 och 09, Volume 100. För T1 jämfördes ett fryst Memory-läge med den fasta fras som [Save as Phrase](../tracker/src/touch_evolve_save.h) skapar via `renderFrozenPhrase`. T2 har 80 % påverkan och Recovery 0,25 beat. Testet håller T1:s anslagsfaktor vid 40 % i båda fallen.

| T2 vid rad 09 | Fryst T1 | Kopia på T1 |
| --- | ---: | ---: |
| Interaction Velocity, kvarvarande nivå | 68,5 % | 87,4 % |
| Interaction Activity | Vila | **Spelar** |

Samma utfall före och efter sparning och återöppning. Testet byter frasreferens direkt i en isolerad testkedja. Det prövar ljudberäkningen och filformatet. Pekflödet och tilldelningen av ledigt frasnummer prövas separat i befintliga tester.

**Orsak i koden.** [Motorn](../chipnomad_lib/chipnomad_lib.cpp) räknar Interaction före Memory. En levande eller fryst Memory-faktor påverkar därför bara den egna rösten. [Kopieringen](../chipnomad_lib/phrase_evolve.h) bakar in samma faktor i radens trim, som ingår i Interaction. Källans styrsignal har därmed förändrats.

**Förslag.** Prioritera att en kopia behåller både det egna ljudet och den rytm som andra spår reagerar på. Utred separat lagring av den fasta Memory-faktorn efter Interaction i kopian. Kontrollera formatkostnad och bakåtkompatibilitet innan beslut. Att låta hela Interaction reagera på levande Memory skulle kunna ändra redan sparade arrangemang. Testa även kedjor med Velocity, tidigare trim och flera mottagare.

**Tills vidare.** Behåll Freeze + Apply på källspåret om du vill låsa samspelet. Det gäller alla användningar av frasen. Jämför mottagaren före och efter en kopia.

## 3. Visningen kan ligga före ljudet

När Memory ändrades från 60 till 10 % mellan två anslag ändrades visningen från 40 till 90 % på samma steg. Rösten hade fortfarande 40 % och fick 90 % först vid nästa anslag. [Statuspubliceringen](../chipnomad_lib/phrase_memory.h) räknar om den gamla belastningen med det nya reglagevärdet.

Låt reglaget visa det nya värdet direkt. Visa den senast använda Memory-faktorn på statusraden tills nästa verkliga anslag. Då håller visningen vad användarguiden lovar. Det behövs ingen extra knapp. Låt även den befintliga hjälpraden för Healing säga att ett varv avser nästa gång samma rad skulle spelats. Recovery i Bars gäller de tidsstyrda Evolve-reglagen.

## 4. Samspel och belastning

I ett 40 sekunders motorprov kördes åtta spår med olika fraslängder, Cycle, Drift, Drift Link, Age, Evolve, Memory och båda Interaction-lägena. Både Activity-vila och spelade slag observerades. Samtliga 3 840 000 kanalvärden var identiska vid block om högst 256 respektive varierande block om 65–1 024 stereosampel. Alla 320 jämförelser av avläst spårstatus stämde, inklusive radminne, slitage och Interaction. Detta säger hur uppspelningen påverkas av blockindelningen. Det garanterar inte att varje musikaliskt beslut är önskvärt.

### Tidsmarginal vid uppspelning

Tre mätserier med fyra sekunders uppvärmning per pass. Samtliga kombinationer kördes sex gånger i två minuter vid Androidversionens förval, 48 kHz och 256 stereosampel per buffert. En buffert ger 5,33 ms för beräkningen. Varje sekund skickades en ändring till T2, var åttonde sekund en återgång till projektet. Drift Link var på i samtliga fall. Övriga Evolve-funktioner och Age förblev aktiva.

| Memory | Interaction | Över 5,33 ms av 135 000 | Medelbelastning |
| --- | --- | ---: | ---: |
| Av | Av | 36 | 5,33 % |
| På | Av | 41 | 5,32 % |
| Av | På | 44 | 5,33 % |
| På | På | 23 | 5,34 % |

Medelbelastningen är ljudtrådens beräkningstid i förhållande till ljudets längd. **144 av 540 000 buffertar (0,027 %) överskred tidsgränsen.** Den långsammaste tog 66,38 ms. Den 99:e percentilen låg mellan 0,55 och 1,39 ms per pass. Inom samma kombination inträffade inga överskridanden på samma buffertnummer i två pass.

- I 87 fall passerade inget sequencertick och i 57 fall passerade ett vanligt tick. Inga överskridanden sammanföll med de 2 520 tick som följde på ett utkast eller de 360 som följde på en återgång till projektet.
- Vid alla 144 överskridanden var även den uppmätta trådtiden över gränsen. I 29 av dessa registrerades trådbyten. Inga sidfel registrerades vid överskridandena. Inga anrop till de övervakade funktionerna för dynamisk minneshantering registrerades under renderingen.
- Med båda funktionerna på mättes också 126 överskridanden på 144 000 buffertar vid 128 stereosampel och 9 på 36 000 vid 512. Testlängden var 64 sekunder per pass. Större buffert innebär mer väntetid för användaren.

Variationerna ger inget säkert stöd för att Memory orsakar topparna eller att en större standardbuffert hjälper. Behåll standardvärdet tills mätning på telefon visar om ljudutgången faktiskt missar data. Jämför samma projekt med och utan redigering.

### Snabb redigering

Ett separat tvåminutersprov använde 128 steg på vart och ett av åtta spår. Memory ändrades omkring 60 gånger per sekund på T2 och Healing en gång per sekund. Motorn kan slå ihop flera ändringar innan nästa tick. Av 22 500 buffertar tog sex längre än 5,33 ms. Tre av dem sammanföll med ett tick med väntande ändring. Inga av de sex låg i följd. Inga anrop till de övervakade funktionerna för dynamisk minneshantering registrerades i renderingen.

### Så kan mätningen upprepas

Kör `bash tools/ambr_stability/run.sh` med ett av argumenten `review25`, `timing25` och `drag25` i taget på Linux. [Rådata](../tools/ambr_stability/preview25_analysis.txt) innehåller motorvärden och mättider. De rapporterade proven kördes med samma testprogram och återanvände kompilerade objekt i en temporär katalog. Det första försöket med snabba ändringar skickade ett utkast innan motorn läst in projektet. Kön avvisade det. Provet väntar nu med första ändringen tills uppspelningen börjat. De tolv föregående avslutade tidspassen finns med i sammanställningen.

Ingen Androidljudutgång, inspelning, trådlös överföring eller samtidig pekskärmstråd ingick. Belastningsprovet visar hur lång tid själva ljudberäkningen tog i en delad Linuxmiljö. Det går inte att avgöra om en telefon sprakar av dessa värden.

## 5. Telefonprov när du har tid

Börja med **Save As** och ett kort ljud du känner väl. Använd ett engångsljud med eget instrumentnummer och Volume 100 på rad 01 och 09 i en fras på 16 steg. Stäng av andra effekter på testspåren.

1. **Unfreeze.** Markera båda raderna på T1. Välj Evolve → + Parameter → Memory, 60 % och Healing 4 turns. Välj Apply och spela fem varv. Välj Freeze → Apply, spara och öppna igen. Släpp frysningen mellan 01 och 09. Jämför med en ny öppning där du väntar ett helt varv. Lyssna särskilt på 09.
2. **Kopiering.** Öppna den frysta versionen igen. Lägg ett annat ljud på T2 med samma rytm. Välj Mixer → Track FX → T2 → Interaction, källa T1, Activity, Thinning 80 %, Recovery 0.25 beat. Jämför rad 09 på T2 före och efter Save as Phrase på T1. Starta från samma plats båda gångerna.
3. **Visning.** Kör en ofryst fras. När det står 40 % kvar, dra Memory från 60 till 10 % mellan två anslag. Se när värdet på statusraden byts i förhållande till nästa ljud.
4. **Ljudstabilitet.** Spela ett eget åttaspårsprojekt i två minuter, först utan redigering och sedan medan du drar Memory. Anteckna om avbrott återkommer på samma rad, bara när du drar eller även vid vanlig uppspelning. Notera telefonmodell, ljudutgång och buffertstorlek.

## 6. Rekommenderad ordning

Börja med **Unfreeze i Preview 25a på Extra High**. Felet har en tydlig reproduktion, och en lösning måste fungera samtidigt för delade fraser, förhandslyssning, Apply och Cancel utan extra arbete vid varje anslag. Gör mätvärdena i avsnitt 1 till automatiska krav. Utred sedan hur Save as Phrase kan behålla styrsignalen till Interaction utan att gamla projekt ändrar rytm. Rätta visningen och följ upp belastningen på Android innan fler funktioner läggs till.
