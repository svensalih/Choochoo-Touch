# CHOOCHOO TOUCH – MASTER SPECIFICATION

## 1. Projektbeskrivning

Vidareutveckla ChooChoo Tracker till en renodlad Android-tracker med arbetsnamnet ChooChoo Touch.

Projektet ska utgå från originalets källkod och återanvända befintlig ljudmotor, sequencer, instrumentstruktur, effekter och musikfunktionalitet så långt det är tekniskt möjligt.

Målet är ett snabbt, lättanvänt och komplett portabelt musikinstrument för samplebaserad musikproduktion.

Det ska inte vara en emulering av en fysisk tracker med virtuella spelkontroller. Hela användargränssnittet ska vara utvecklat för direkt pekskärmsinteraktion.

## 2. Överordnade prioriteringar

Följande prioriteringsordning gäller för hela projektet:

1. Läsbarhet.
2. Användarvänlighet.
3. Snabbt arbetsflöde.
4. Stabilitet och ljudprestanda.
5. Musikfunktionalitet.
6. Visuell estetik.

Vid konflikt mellan retrodesign och användarvänlighet ska användarvänlighet alltid vinna.

Appen ska kännas som ett musikinstrument, inte ett programmeringsverktyg.

## 3. Plattform

- Android.
- Stående skärmläge som primärt användningsläge.
- Anpassning till olika skärmstorlekar och upplösningar.
- Full funktionalitet offline, förutom funktioner som uttryckligen kräver externa tjänster.
- Inga konton.
- Inga annonser.
- Inga abonnemang.
- Ingen obligatorisk internetanslutning.
- Installerbar APK.
- Automatiserad byggning genom GitHub Actions.
- Eget Android-paketnamn så att appen kan installeras parallellt med originalet.
- Stabil signering av APK-filer så att framtida versioner kan installeras som uppdateringar.

## 4. Användargränssnitt

Bygg om gränssnittet för direkt pekskärmsinteraktion.

### Grundprinciper

- Inga virtuella spelkontroller.
- Ingen virtuell D-pad.
- Inga virtuella A- och B-knappar.
- Inga obligatoriska SHIFT-kombinationer.
- Inga obligatoriska knappkombinationer.
- Direkttryck på celler och parametrar.
- Stora och tydliga tryckytor.
- Minst 48 dp stora interaktionsytor där det är praktiskt möjligt.
- Justerbar textstorlek och radhöjd.
- Tydlig visuell återkoppling.
- Hög kontrast.
- Så få popupfönster som möjligt.
- Undvik djupa menyer.
- Vanliga funktioner ska kunna nås med ett eller två tryck.
- Optimera för enhandsanvändning där det är praktiskt möjligt.
- Visa avancerade parametrar först när de behövs.
- Undvik att skapa nya vyer för funktioner som kan integreras i befintliga vyer.

### Pekgester

Implementera följande där det förbättrar arbetsflödet:

- Tryck: välj och redigera cell.
- Dubbeltryck: fördjupad redigering där det behövs.
- Långtryck: kontextmeny med relevanta funktioner.
- Vertikal dragning på parameter: öka eller minska värde.
- Dragning över radnummer: markera flera steg.
- Horisontell svepning: byt spår där det inte stör redigeringen.
- Vertikal scrollning: navigera i sequencern.
- Nypgest: zooma vågform.

Undvik konflikter mellan scrollning och parameterredigering. Alla viktiga funktioner ska även kunna nås utan avancerade pekgester.

## 5. Visuell design – Amber Terminal

Använd en avskalad design inspirerad av klassiska bärnstensfärgade datorterminaler från 1980-talet.

Retroestetiken ska huvudsakligen förmedlas genom färgpaletten och det visuella uttrycket, inte genom begränsningar från gamla datorsystem.

### Färgpalett

- Bakgrund: #15110B
- Paneler: #30251A
- Linjer: #91632D
- Primär text: #FFB54D
- Aktiva detaljer: #FFD28B

Färgerna får justeras för bättre kontrast och läsbarhet.

### Designregler

- Tydlig och lättläst typografi.
- Monospaced siffror och noter där det förbättrar läsbarheten.
- Pixelinspirerad typografi endast om den är lättläst.
- Textstorlek omkring 16–18 sp som utgångspunkt.
- Viktiga numeriska värden omkring 20–24 sp där utrymmet tillåter.
- Tydliga ikoner med text.
- Sparsam användning av ramar.
- Enkla, huvudsakligen kantiga komponenter.
- Ingen dekorativ grafik.
- Inga onödiga animationer.
- Inga gradienter.
- Inga dekorativa skuggor.
- Inga CRT-filter.
- Inga scanlines.
- Inget flimmer.
- Tydlig markering av aktiv cell, aktivt spår och uppspelningsposition.
- Tillstånd får inte kommuniceras enbart genom färg.

Skapa ett centralt temasystem. Amber Terminal ska vara standardtemat. Ytterligare teman är inte prioriterade.

## 6. Navigation

Eftersträva maximalt fem huvudflikar:

- Song
- Phrase
- Sample
- Instrument
- Mixer

Integrera Chain i Song-vyn om det kan göras utan att försämra originalets arbetsflöde.

Behåll originalets trackerhierarki och interna datastruktur så långt det är möjligt.

Transportkontroller ska alltid vara lättillgängliga:

- Play
- Stop
- Record
- Loop
- BPM

Navigeringen ska vara konsekvent genom hela appen.

## 7. Sequencer

Behåll originalets musikaliska funktionalitet.

Sequencern ska anpassas för stående mobilskärm med tydliga och tillräckligt stora celler.

### Funktioner

- Direktredigering av noter.
- Direktredigering av instrument.
- Velocity och volume.
- Pitch.
- Effekter.
- Effektvärden.
- Microtiming.
- Swing.
- Tempo.
- Kopiera.
- Klistra in.
- Radera.
- Undo.
- Redo.
- Markera flera steg.
- Redigera flera steg samtidigt där det är lämpligt.
- Byta spår.
- Navigera mellan phrases och chains.
- Redigera under pågående uppspelning.
- Tydlig uppspelningsmarkör.
- Valbara kolumner.
- Justerbar radhöjd.
- Vertikal scrollning.

Visa inte fler rader eller kolumner än vad som kan läsas och redigeras bekvämt.

Prioritera exempelvis åtta tydliga rader framför sexton svårlästa rader, men gör visningen anpassningsbar.

Noter ska kunna anges genom ett lättanvänt notval eller ett tillfälligt pianoklaviaturgränssnitt.

## 8. Decimaler och parameterenheter

Ta bort hexadecimal notation från det vanliga användargränssnittet.

Behåll originalets interna numeriska representation där detta krävs för kompatibilitet.

Konvertera värden mellan intern representation och användargränssnitt utan att förlora precision.

Använd begripliga effektnamn istället för kryptiska effektkommandon.

Exempel på användarvänliga enheter:

- Volume: procent eller dB.
- Velocity: decimalvärde.
- Pan: vänster, center och höger, med numeriskt värde.
- Pitch: halvtoner.
- Fine Tune: cent.
- Attack: millisekunder eller sekunder.
- Decay: millisekunder eller sekunder.
- Sustain: procent.
- Release: millisekunder eller sekunder.
- Filter Frequency: Hz där det är möjligt.
- Resonance: begripligt numeriskt värde.
- Reverb: procent.
- Delay: millisekunder eller musikaliska tidsdivisioner.
- Microtiming: tidigare eller senare, med begriplig tidsenhet.
- Swing: procent eller annan tydlig musikalisk representation.
- Sample Start och End: tid eller procent.
- Tempo: BPM.

Använd endast enheter som kan mappas korrekt mot ljudmotorns faktiska parametrar.

Microtiming ska kunna tidigarelägga och senarelägga enskilda noter om ljudmotorn stödjer detta. Om stöd saknas ska en teknisk lösning utredas och dokumenteras.

Numeriska värden ska kunna redigeras genom direktinmatning, dragning och lämpliga reglage.

## 9. Sampler

Samplern är en central del av appen och ska vara tillgänglig med ett tryck från huvudnavigationen.

### Ljudkällor

Följande är grundkrav:

- Direkt sampling via externa USB-ljudkort.
- Inspelning via telefonens mikrofon.
- Import av ljudfiler.
- Import av ljud från befintliga skärminspelningar.
- Extrahering av ljud från videofiler.
- Resampling av trackerns egen ljudutgång.
- Direkt inspelning av internt Android-ljud där operativsystemet och källappen tillåter det.

USB Audio Input är ett kritiskt grundkrav och ska utredas och testas tidigt.

Använd Androids lämpliga ljud- och media-API:er. Utred behovet av exempelvis AudioRecord, AAudio, Oboe, MediaExtractor, MediaCodec och AudioPlaybackCapture utifrån originalets arkitektur.

Hantera nödvändiga Android-behörigheter korrekt.

Visa tydligt vilken ljudingång som faktiskt används.

Undvik att automatiskt byta till mikrofonen om användaren har valt USB Audio.

Dokumentera begränsningar för ljudkort, Androidversioner, inspelningsformat och ljudkällor.

Försök inte kringgå Androids eller andra appars skydd mot ljudinspelning.

### Importformat

Eftersträva stöd för:

- WAV
- MP3
- FLAC
- M4A
- AAC
- OGG
- MP4
- WebM
- Övriga vanliga Android-kompatibla ljud- och videoformat.

Vid import av video ska ljudspåret kunna extraheras utan att användaren behöver konvertera filen i en annan app.

Stöd Androids filväljare och delningsfunktion där det är lämpligt.

## 10. Inspelningsfunktioner

- Record.
- Stop.
- Preview.
- Val av ljudkälla.
- Val av mono eller stereo.
- Input Gain där det stöds.
- Tydlig nivåmätare.
- Clipping-indikator.
- Threshold Recording.
- Monitoring med skydd mot återkoppling.
- Möjlighet att avbryta inspelning.
- Möjlighet att spela in ett nytt sample utan att förlora tidigare samples.
- Resampling.

Prioritera låg ljudlatens och stabil inspelning.

## 11. Vågformsredigering

Implementera en tydlig och pekskärmsanpassad vågformseditor.

### Funktioner:

- Zoom.
- Scrollning.
- Trim.
- Crop.
- Start Point.
- End Point.
- Loop Start.
- Loop End.
- Normalize.
- Reverse.
- Fade In.
- Fade Out.
- Preview.
- Zero-crossing.
- Ångra redigeringar.
- Direkt justering av markörer genom dragning.
- Tydlig tidsvisning.
- Provlyssning av markerat område.

Använd icke-destruktiv redigering där det är praktiskt möjligt.

## 12. Chopping och slicing

Följande fyra chopping-metoder ska vara separata och lättillgängliga funktioner.

### Equal Chop

- Dela upp samplet i lika stora delar.
- Snabbval för 2, 4, 8, 16 och 32 slices.
- Möjlighet att välja valfritt antal slices inom rimliga tekniska gränser.
- Dela upp hela samplet eller markerat område.
- Provlyssna genom att trycka på en slice.
- Justera slice-punkter efter uppdelningen.
- Valbar zero-crossing-justering.
- Möjlighet att behålla exakt jämna intervall utan zero-crossing-justering.

### Lazy Chop

- Spela upp samplet.
- Placera slice-punkter i realtid genom att trycka på en tydlig knapp.
- Möjlighet att korrigera slice-punkterna efteråt.
- Möjlighet att ångra senaste markeringen.

### Auto Chop

- Identifiera transienter automatiskt.
- Justerbar känslighet.
- Möjlighet att förhandsgranska resultatet.
- Möjlighet att lägga till, flytta och ta bort slice-punkter.

### Manual Chop

- Placera slice-punkter direkt på vågformen.
- Flytta och radera slice-punkter.
- Zooma för exakt redigering.
- Provlyssna på enskilda slices.

### Gemensamma funktioner

- Reviderat enligt användarens tillägg efter 0.2.8 Preview 1. Alla chops hör till ett instrument och använder samma originalsampling. Det ersätter det tidigare kravet på separata instrument per slice. Inga pads eller padbanker.
- Tilldela varje chop en egen stigande not. Samma ordning gäller Equal, Threshold (Auto), Lazy och Manual. Stöd 4, 8, 16, 32, 64 och 128 delar. Alla ska gå att välja även vid kortare notområde.
- Ändrad not i Phrase väljer motsvarande chop. Provlyssna vid notval och genom att trycka på regionen i vågformen. Visa gärna chopnummer med notnamnet.
- Återanvänd befintlig slice-motor. Behåll separat Pitch FX, alternativt val via Slice FX och kromatisk uppspelning för odelade instrument.
- Spara tilldelningen i både instrument och projekt.
- Spela upp enskilda slices direkt.
- Automatiskt skapa en phrase som spelar upp slices i ordning.
- Möjlighet att arrangera om slices i sequencern.
- Behåll originalsamplet där det är möjligt.
- Undvik onödig duplicering av ljuddata.

## 13. Instrument

Behåll originalets instrumentfunktioner.

Gör instrumentredigeringen tydlig och lättillgänglig.

Prioritera:

- Sampleval.
- Volume.
- Pan.
- Pitch.
- Fine Tune.
- Start och End.
- Loop.
- Envelope.
- Filter.
- Effekter.
- Provlyssning.

Visa grundläggande parametrar först och avancerade parametrar vid behov.

## 14. Mixer

Skapa en tydlig och pekskärmsanpassad mixer.

Funktioner ska baseras på ljudmotorns möjligheter och inkludera:

- Volume per spår.
- Pan.
- Mute.
- Solo.
- Master Volume.
- Nivåmätare.
- Effektparametrar.
- EQ där det stöds.
- Effekt-sends där det stöds.

Mixern ska kunna användas under pågående uppspelning.

## 15. Projekt- och filhantering

- Skapa nytt projekt.
- Öppna projekt.
- Spara projekt.
- Save As.
- Automatisk sparning.
- Återställning efter oväntad avslutning där det är möjligt.
- Undo och Redo.
- Import av befintliga ChooChoo-projekt där kompatibilitet kan bibehållas.
- Export av musik till ljudfil.
- Export av samples.
- Export av separata spår där ljudmotorn tillåter det.
- Hantera samples och projekt på telefonen.
- Undvik onödigt komplicerade mappstrukturer.
- Skydda användaren mot oavsiktlig överskrivning eller förlust av projekt.

Använd Androids moderna filhanteringsprinciper och Storage Access Framework där det är lämpligt.

## 16. Ljudmotor och prestanda

- Återanvänd originalets ljudmotor så långt det är möjligt.
- Undvik onödiga omskrivningar.
- Prioritera stabil ljuduppspelning.
- Prioritera låg ljudlatens.
- Undvik klick, avbrott och ljudglapp.
- Uppspelningen ska fortsätta under normal redigering.
- Blockera inte ljudtråden med gränssnittsoperationer.
- Optimera minnesanvändning.
- Optimera batteriförbrukning.
- Undvik onödiga beroenden.
- Testa hantering av längre samples och flera samtidiga spår.

Ändra inte musikaliska beteenden utan att dokumentera och testa förändringen.

## 17. Licenser och originalprojekt

Innan utvecklingen påbörjas:

- Kontrollera originalprojektets licens.
- Kontrollera licenser för externa beroenden.
- Kontrollera eventuella separata licenser för exempelvis Ableton Link.
- Behåll obligatoriska licenstexter och upphovsrättsmeddelanden.
- Dokumentera vilka komponenter som kan återanvändas.
- Ersätt eller undanta komponenter endast när det är juridiskt eller tekniskt nödvändigt.
- Undvik onödiga förändringar som försvårar framtida uppdateringar från originalprojektet.

Gör inga antaganden om licenser utan att verifiera dem i källkoden och tillhörande dokumentation.

## 18. Utvecklingsplan

### Version 0.1 – Teknisk grundversion

- Analysera originalets källkod.
- Kartlägg projektarkitekturen.
- Kontrollera licenser.
- Kartlägg ljudmotor och sequencer.
- Kartlägg Android-stöd.
- Kartlägg befintlig sampler.
- Kartlägg befintlig pekskärmshantering.
- Undersök USB Audio Input.
- Undersök import av ljud från videofiler.
- Konfigurera GitHub Actions.
- Konfigurera paketnamn och APK-signering.
- Bygg en installerbar grundversion.
- Skapa testprotokoll för Android.
- Dokumentera tekniska begränsningar.

USB Audio Input ska utredas redan i denna version. Skapa vid behov en begränsad teknisk prototyp för att verifiera USB-inspelning.

Ändra inte hela gränssnittet i denna version.

### Version 0.2 – Touch Interface

- Anpassa appen till stående skärmläge.
- Implementera direkttryck på celler.
- Ta bort beroendet av virtuella spelkontroller.
- Implementera huvudnavigation.
- Implementera grundläggande pekgester.
- Implementera Amber-tematet.
- Prioritera stora och tydliga tryckytor.

### Version 0.3 – Sequencer och parametrar

- Decimaler istället för hexadecimaler.
- Begripliga effektnamn.
- Relevanta parameterenheter.
- Direktredigering.
- Numerisk inmatning.
- Valbara kolumner.
- Justerbar textstorlek.
- Justerbar radhöjd.
- Förbättrad notinmatning.
- Microtiming.
- Kopiera, klistra in, Undo och Redo.

### Version 0.4 – Sampling och import

- USB-sampling.
- Mikrofoninspelning.
- Ljudimport.
- Import från skärminspelningar.
- Extrahering av ljud från videofiler.
- Nivåmätning.
- Threshold Recording.
- Monitoring.
- Mono och stereo.

### Version 0.5 – Vågform och chopping

- Vågformseditor.
- Trim och Crop.
- Normalize.
- Reverse.
- Fade.
- Equal Chop.
- Lazy Chop.
- Auto Chop.
- Manual Chop.
- Slice-tilldelning.
- Automatisk phrase-generering.

### Version 0.6 – Instrument, mixer och resampling

- Förbättrad instrumentredigering.
- Pekskärmsanpassad mixer.
- Resampling.
- Intern ljudinspelning där Android tillåter det.
- Förbättrad projekt- och filhantering.
- Ljudexport.

### Version 0.7 – Optimering

- Förbättrad användarvänlighet.
- Stabilitet.
- Ljudlatens.
- Batteriförbrukning.
- Minnesanvändning.
- Testning på olika Androidtelefoner.
- Förbättrad tillgänglighet.
- Åtgärda identifierade fel.
- Dokumentera användarflöden.

Versionsplanen får justeras om tekniska beroenden kräver det, men grundkraven får inte tas bort utan att förändringen dokumenteras och godkänns.

## 19. Testkrav

Varje version ska byggas och testas innan nästa större utvecklingsfas påbörjas.

### Grundläggande tester

- APK kan installeras.
- APK kan uppdatera tidigare versioner.
- Appen startar.
- Appen kan spela upp ljud.
- Appen kan skapa och spara projekt.
- Appen kan öppna sparade projekt.
- Appen fungerar offline.
- Appen hanterar Androids behörigheter korrekt.
- Appen kraschar inte vid normal användning.

### Ljudtester

- USB-ljudkort identifieras.
- Vald USB-ingång används.
- USB-ljud kan spelas in.
- Mikrofoninspelning fungerar.
- Ljudimport fungerar.
- Ljud från skärminspelningar kan importeras.
- Uppspelning fortsätter under normal redigering.
- Samples spelas upp korrekt.
- Chopping fungerar.
- Export fungerar.

### Användbarhetstester

- Texten är lätt att läsa.
- Siffrorna är tydliga.
- Cellerna är lätta att trycka på.
- Gränssnittet fungerar i stående läge.
- Vanliga funktioner kräver få interaktioner.
- Pekgester orsakar inte oavsiktliga ändringar.
- Navigeringen är konsekvent.
- Samplern är lättillgänglig.
- Undo och Redo fungerar.
- Retrodesignen försämrar inte läsbarheten.

Skilj mellan automatiserade tester, emulatorbaserade tester och tester som kräver en fysisk Androidtelefon eller ett externt USB-ljudkort.

Påstå inte att funktioner har verifierats på fysisk hårdvara om detta inte faktiskt har genomförts.

## 20. Projektfiler och utvecklingsregler

Skapa och underhåll följande filer:

- AGENTS.md – överordnade utvecklingsregler.
- SPECIFICATION.md – denna fullständiga kravspecifikation.
- ROADMAP.md – utvecklingsplan och versionsstatus.
- ARCHITECTURE.md – teknisk arkitektur.
- CHANGELOG.md – ändringar mellan versioner.
- TESTING.md – testprotokoll och verifierade funktioner.
- BUILD.md – bygginstruktioner och APK-hantering.
- LICENSE_NOTES.md – licenser och externa beroenden.
- KNOWN_ISSUES.md – kända problem och begränsningar.

### Arbetsregler

- Läs AGENTS.md före varje utvecklingsuppdrag.
- Läs relevant originalkod innan förändringar genomförs.
- Gör små och avgränsade förändringar.
- Undvik onödiga omskrivningar.
- Behåll fungerande funktionalitet.
- Dokumentera arkitekturbeslut.
- Dokumentera avvikelser från kravspecifikationen.
- Testa förändringar.
- Kompilera efter varje större förändring.
- Åtgärda byggfel innan nästa utvecklingsfas.
- Uppdatera ROADMAP.md och CHANGELOG.md.
- Använd tydliga Git-commits.
- Håll hemligheter och signeringsnycklar utanför källkoden.
- Rapportera vad som är implementerat, testat och ännu inte verifierat.
- Ta inte bort befintliga musikfunktioner utan teknisk motivering och godkännande.
- Lägg inte till funktioner som komplicerar gränssnittet utan tydlig nytta.

## 21. Första uppdraget till Codex

Påbörja version 0.1.

Utför följande:

1. Läs och analysera hela repositoryts relevanta källkod och dokumentation.
2. Kontrollera licenser och externa beroenden.
3. Kartlägg ljudmotor, sequencer, sampler och användargränssnitt.
4. Kartlägg befintligt Android-stöd.
5. Identifiera hur pekskärmsinteraktion kan implementeras direkt.
6. Undersök hur hexadecimal visning kan ersättas med decimaler utan att påverka intern kompatibilitet.
7. Undersök USB Audio Input och skapa vid behov en teknisk prototyp.
8. Undersök ljudimport från skärminspelningar och videofiler.
9. Skapa samtliga specificerade dokumentationsfiler.
10. Spara denna kravspecifikation i SPECIFICATION.md.
11. Konfigurera GitHub Actions för automatisk byggning av Android APK.
12. Säkerställ ett separat paketnamn och en plan för stabil APK-signering.
13. Bygg grundversionen.
14. Kör tillgängliga automatiserade tester.
15. Dokumentera byggresultat och tekniska begränsningar.
16. Skapa instruktioner för installation och manuell testning på fysisk Androidtelefon.

Börja inte med att skriva om hela användargränssnittet eller ljudmotorn.

Första målet är en stabil, installerbar och tekniskt verifierbar grundversion.

Avsluta version 0.1 med en tydlig rapport över:

- Vad som har implementerats.
- Vad som har testats.
- Vilka tester som har godkänts.
- Vad som återstår.
- Eventuella blockerande problem.
- Licensbegränsningar.
- USB Audio-status.
- Vilka tester användaren behöver utföra på sin telefon.
- Var den byggda APK-filen finns.
- Rekommenderat nästa utvecklingssteg.

Fortsätt inte automatiskt till nästa större utvecklingsfas innan grundversionen har utvärderats.

## Tillägg efter telefonprov – 14 december 2026

Den ursprungliga specifikationen ovan bevaras. ROADMAP.md beskriver den reviderade ordningen och hur kraven ska godkännas.

- Tre synliga nivåer i trackern, Song, Chain och Phrase. Tryck direkt på text, siffror och celler. Instrumenttyp väljs direkt på tom plats med dubbeltryck.
- Kort tryck, långtryck och dubbeltryck är de enda tryckgesterna. Ingen funktion får kräva trippeltryck. Viktiga arbetsflöden ska ha så få moment som möjligt även mellan vyer.
- Prioritera Line In via befintlig 3,5 mm till USB-C-kabel, snabb filhantering, skärminspelningar och direkt tilldelning i Phrase. Koala Sampler är arbetsflödesreferens för sampling.
- På en tom instrumentplats ska det gå att öppna ljudimport med kort tryck, spela in med långtryck och välja typ med dubbeltryck. Skydda befintliga ljud. Vid val av kabel ska mikrofonen aldrig användas som reserv.
- Behåll tidigare musikfunktioner och krav. En prototyp måste utvärderas på avsedd utrustning.

## AMBR 0.2.7

Appnamnet är AMBR. Visa POCKET TRACKER vid uppstart. Ikonen har endast AMBR.
Visa åtta namngivna spår i två rader med direktval i Chain och Phrase. Kom ihåg ljud och not per spår. Instrument får återanvändas på flera spår. Bevara manuella namn när stöd för dem införs. Nytt projekt ska vara redo för noter. ROADMAP.md beskriver införandeordning och kvarstående prov.

## Sammanhängande pekgränssnitt

Alla användarvyer ska följa AMBR:s designsystem. Normala arbetsuppgifter ska kunna göras direkt utan originalets gränssnitt. Bevara avancerade musikfunktioner och ge dem en pekanpassad presentation.
Play startar alla spår från vald Song-rad med hänsyn till mute och solo. Förhandslyssning är separat. Vid ny not fylls saknad volym med 100. Dubbeltryck på noten rensar not, instrument och volym. Effekter ska finnas kvar. Instrumentradering kräver bekräftelse och varning vid användning.

I Phrase grupperas de 16 stegen visuellt i fyra grupper om fyra. Använd separata bakgrundsfärger och linjer på steg 01, 05, 09 och 13 oavsett rullposition. Grupperingen påverkar inte uppspelning eller timing.

WAV-import från en tom instrumentplats ska behålla ursprungsvyn. Sample öppnas vid behov med ett tryck. Uttrycklig import från samplern stannar i samplern.

## Huvudnavigation från 0.2.7.1c

Det senaste önskemålet ersätter målet om högst fem flikar. Visa Song, Chain, Phrase över Sample, Instr, Mixer med direktåtkomst och synlig aktiv flik. Skydda pågående inspelning från oavsiktliga vybyten.

Dubbeltryck på instrumentcellen i Phrase öppnar vanliga Instr. Ett tryck på ett inlagt ljud provspelar. Dubbeltryck på ljudet tilldelar till ursprungssteget och återgår till Phrase. Ingen separat snabbvalslista. Instr via huvudfliken behåller sin funktion.

## 0.2.7.5 – reviderade notgester och inspelning

Ersätter tidigare dubbeltryck för radering. Korttryck på en befintlig not i Phrase provspelar stegets ljud, dubbeltryck öppnar notvalet och långtryck rensar not, instrument och volym men behåller effekterna. Tom notcell behåller snabb inmatning.

Håll inne en tom instrumentplats för att spela in med vald mikrofon eller Line In. Släpp för att avsluta. Visa nivå och överstyrning. Återgå till ursprungsraden när inspelningen påbörjats via Phrase-listan. Sätt instrumentvolym till 100. Normalisera externa inspelningar till −1 dBFS som standard med skydd för tystnad och brus. Settings ska spara valet. Låt importerade ljud och intern spårinspelning vara oförändrade.

## 0.2.7.8 – signalstyrd snabbinspelning

Långtryck på en tom plats gör inspelaren redo. Släpp fingret och spela ljudet. Starta vid ljudsignal med upp till 100 ms förinspelning. Manuellt Stop är standard. Inställningar ger val mellan manuell stoppning, automatiskt stopp efter tystnad och tidigare hållgest. Stop före signal ska avbryta väntan utan att ersätta notens instrument.

## Tillägg för trackerredigering

Markera flera steg på pekskärm. Kombinera tidigare och senare noter, separat Humanize för timing och velocity samt procentuell Swing med MPC60- och SP-1200-inspirerade profiler per markering, spår eller låt. Autofill ska kunna upprepa rytmer, noter och parametervärden. Note EQ följs av Instrument EQ och Master EQ med Low, Mid, High, frekvens, gain, återställning och bypass. Granska effekternas hörbarhet och Wet/Dry individuellt med olika ljud. Kontrollera Chain-kopiering och korrekt tid och tonhöjd i hela samplingsflödet. Separera ljud lokalt till återanvändbara trummor, bas, sång och övrigt. Behåll stående Amber, decimala värden och direktredigering.

## 0.2.8 Preview 6b – direktredigering i Sample

1. Visa en markör som följer provlyssning i vågformen, även vid zoom.
2. Tillåt efterredigering av Equal, Threshold, Lazy och Manual. Behåll källjudet, undvik korsande markörer, ge möjlighet att välja nollgenomgång och behåll Undo och Redo.
3. Nyp kring punkten mellan fingrarna för zoom. Dra i vågformen för att panorera. Ett andra finger ska kunna ta över från en påbörjad dragning utan att flytta en markör.
4. Dra inre skärpunkter och yttre trimhandtag med ett finger. Ta bort flyttpilarna.
5. Dubbeltryck på en inre skärpunkt för att slå ihop delarna på var sida. Originalfilen ska finnas kvar.
6. Tryck kort för provlyssning, håll på vågformen för ny skärpunkt och dubbeltryck mellan markörer för hela vyn. Prioritera direktkontakt och ge vågformen utrymme. Bevara tidsstyrd Lazy Chop via Cut.
7. Visa BPM i huvudvyerna. Kort tryck för sifferinmatning, vertikal dragning för att justera låtens tempo i realtid och långtryck för Tap Tempo. Ingen obligatorisk bekräftelse.

## 0.2.8 Preview 6c – enklare huvudvyer

- 008. Ta bort Erase från BPM. Skriv ett nytt tempo, dra direkt eller håll för Tap tempo.
- 009. Ersätt vertikala bläddringsknappar i Song och Chain med pekscrollning som stannar på hela rader. Behåll val av spår.
- 010. Dölj permanent Undo i Song, Chain och Phrase. Visa ångra och gör om när historiken medger det.
- 011. Samla WAV, andra ljudfiler och ljud ur video i Load sample. Behåll provlyssning i filväljaren.
- 012. Ta bort More från Sample och bevara åtkomst till musikinnehållet.
- 013. Låt användaren provlyssna på trimningen före bekräftelse. Dölj bortvalda delar efter Apply trim. Visa Reset trim först när en begränsad region används. Ändra aldrig källfilen genom att dra ett handtag.
- 014. Ta bort nedre menyraden i Sample. Använd vågformen för provlyssning och namnet för WAV-menyn. Behåll Record, Load sample, New slot och Trim / Chop samt en villkorad genväg till ursprungssteget i Phrase.
- 015. Börja varje nytt Androidprojekt i 80 BPM. Behåll sparat tempo vid öppning.

## 0.2.8 Preview 6e – navigering i trackern

- 016. Nio synliga steg i Phrase. Scrolla över not, instrument, volym eller FX. Dra över radnumren för att markera flera steg. Ta bort 1–8 och 9–16. Behåll färggrupperna per fyra steg och T1–T8 med mute och solo.
- 017. Elva rader i Song. Svep mellan T1–T4 och T5–T8. Håll radnumren på plats vid sidbyte, behåll vertikal scrollning och synkronisera spårmarkeringen med rubriken. Tryck på ett spårnamn för direktval.
- 018. Behåll Chain från 6d med elva rader, horisontella svep och direktval via Track. Horisontell navigering ska aldrig skapa nytt innehåll på tomma spår.

## 0.2.8 Preview 6f – ingång och vågform

- 019. Auto ska inför en tagning prioritera en ansluten Line In framför Mic. Androids ljudingångar avgör valet, oberoende av laddning. Behåll manuellt val, snabbinspelning i Phrase och Instr samt resampling i Sample. Avsluta och bevara inspelat ljud om den aktiva ingången försvinner. Byt aldrig källa mitt i en tagning.
- 020. Ersätter New slot i punkt 014. Record och Load sample ska använda en ledig instrumentplats när den aktuella redan innehåller ljud. Skydda befintliga samplingar.
- 021. Lämna utrymme för Androids kantgester. Ge trimstart och slut inåtvända handtag. Visa position i tid under dragning. Behåll zoom, panorering, provlyssning, flytt och borttagning av snitt samt åtkomst till loopstart.
- 022. Samla vågform, trim och snitt i Sample. Visa metodvalet Equal, Threshold, Lazy och Manual tillfälligt via Chop. Ljudnamnet öppnar bearbetning och vägen till WAV-menyn. Behåll villkorad återgång till Phrase, ångra och återställning.

## 0.2.8 Preview 6g – direkt notinmatning och markering

- 023. Scrolla genom värdekolumnerna i Phrase och genom rutnätet i Song och Chain. Tillåt omedelbar vändning vid kanten. Ett svep, avbrott eller försök att markera ska aldrig skriva en not eller utlösa ett långtryck.
- 024. Dra över radnumren i Phrase och håll kvar nära övre eller nedre kanten för att fortsätta utanför synfältet. Öka hastigheten närmare kanten och behåll tidigare markerade steg under samma markering.
- 025. Kort tryck på en tom notcell provspelar och lägger in C4 med senast valt instrument och volym 100. Behåll instrument och volym som redan är satta. Använd samplerns grundton för vanliga samplingar och befintlig notmappning för chops. Dubbeltryck ska öppna väljaren utan att först skriva en not.

## 0.2.8 Preview 6h – mer plats för musik

- 026. Anpassa logotyp, undertitel, versionsnummer och menyalternativ till skärmens storlek. Visa Resume endast när det går att fortsätta. Skydda meddelanden om skadad autosparning.
- 027. Ta bort Track, Row och Chain från informationsraden i Chain. Behåll direktval av spår. Förenkla Song till projektnamn, ändringsindikator och Save ovanför spåren.
- 028. Ta bort Earlier, ticks och Later från not- och chopväljaren. Behåll justering för enskilt markerat steg och flera markerade steg samt tecknen + och − vid radnummer.
- 029. Ta bort Pool från huvudsidan i Instr och behåll funktionen i de avancerade verktygen.
- 030. Ta bort Hear region och extra Stop från redigeringsmenyerna i Sample. Utnyttja frigjord plats för vågformen. Behåll trim, samtliga chopmetoder, provlyssning, övergripande Stop och separat avslutning av inspelning.

## 0.2.8 Preview 6i – justera rytm under uppspelning

- 031. Microtiming, Swing och Humanize ska kunna förhandslyssnas på kommande noter under uppspelning. Stöd dragning på värden, markering av flera steg, Cancel samt Apply eller Done. Behåll den kompakta vyn för enskild Timing.
- 032. Timing ±4 ska kunna ge alla heltal −4 till +4 inklusive noll för en not som utgår från noll. Velocity och Length varierar individuellt i procent från ursprunglig volym respektive befintlig OFF-tid. Respektera motorns intervall. Eager styr tendensen mot tidigare eller senare spel. Behåll Feel om det fyller en egen musikalisk funktion.
- 033. Varje förslag ska vara stabilt mellan varven. Jämför Original och tre förslag, skapa ett nytt med Shuffle. En ändring av en parameter ska inte slumpa om övriga dimensioner. Bekräfta en gång eller förkasta hela utkastet.

## 0.2.8 Preview 6j – visuell parametrisk EQ

- 034. Ersätt textreglagen med en grafisk EQ i Amber. Visa hela kurvan och alla tre band på en logaritmisk frekvensaxel från 20 Hz till 20 kHz. Dra i sidled för frekvens och vertikalt för gain. Justera Q per band. Utgå från low shelf, parametriskt mellanregister och high shelf.
- 035. Stöd Note EQ på en eller flera markerade noter, Instrument EQ och Master EQ. Alla ändringar ska höras under pågående uppspelning. Erbjud Bypass, Reset, Apply och Cancel. Bevara befintliga projekt.
- 036. Visa ett levande frekvensspektrum bakom kurvan. Kontrollera överensstämmelse mellan visad respons och motorns filtrerade ljud. Håll spektrumberäkningen borta från ljudtråden.

## 0.2.8 Preview 6k – Sample

- 037. Spela hela samplet eller valt område med Play i Sample. Håll Loop oberoende av låt och instrument.
- 038. Låt uppspelningen följa start och slut redan under drag. Bevara positionen när den ryms. Hantera avbrott, bekräftelse och historik.
- 039. Behåll zoom, trimning och de fyra chopmetoderna. Kontrollera källhastighet, looplängd och markörens position.

## Tillägg efter telefonprov av 6e och 6f – Preview 6k1

Spårval ska visa korrekt Chain utan att skapa data. Tomma celler ska kunna fyllas med direkttryck. Det ska gå att tömma en markering, avbryta och starta ett nytt projekt utan risk för oavsiktlig överskrivning. Resampling ska kunna väljas från respektive spår. Instr och Phrase ska dela volymskala med vertikal dragning och numerisk inmatning.

Kräv att varje intilliggande chop startar på rätt steg. Yttre trim- och chopgränser ska kunna finjusteras. Threshold ska visa resultatet under drag, Lazy ska kunna starta på Cut och Loop ska kunna upprepa en enskild chop. Flera ändringar ska kunna ångras i följd i ljudredigeraren.

## 0.2.8 Preview 6m – direkt arbete i Phrase

Spårval i Phrase ska behålla vyn även för ett oanvänt spår. Visa ett tomt rutnät utan att skriva till projektet. Skapa saknade referenser vid första redigeringen. Minns steg, kolumn, rullning och instrument per spår under arbetet. Normal redigering ska kunna göras medan låten spelar. Hämta eller spela in ljud direkt till ursprungssteget. En import påbörjad från den tomma notcellen ska kunna ge ljud och not i samma flöde. Behåll möjligheten att tilldela bara instrumentet.

## 0.2.8 Preview 6n – Make unique

Visa en diskret symbol för delade Phrases i Chain. Långtryck på en delad Phrase ska erbjuda Make unique på samma rad. Kopiera samtliga steg med noter, instrumentnummer, volym, timing, swing, EQ och effekter. Om flera Song-celler använder samma Chain ska bara den valda Song-cellen få en egen Chain. Bevara transponering, övriga referenser och låtens längd. Undo och Redo ska omfatta hela åtgärden. Behåll Copy, Paste och Duplicate. Inga nya permanenta knappar.

## 0.2.8 Preview 6n.1 – arrangera i Song och Chain

Ett tryck i en Song-cell ska visa tillgängliga Chains. Motsvarande tryck i kolumnen Phrase i Chain ska visa tillgängliga Phrases. Visa nummer, namn, ursprungsspår och längd. Prioritera det egna spåret och visa varje nummer en gång. I listan ska kort tryck provspela, dubbeltryck placera och långt tryck öppna för redigering. Kräv bekräftelse före placering om materialet saknar en plats att öppna. Behåll möjligheten att skapa nytt, skriva in nummer, tömma en cell, ångra och göra om. Placering ska återanvända befintliga referenser. Namn ska kunna sparas utan att bryta läsning av äldre projekt.

## 0.2.8 Preview 6n.2 – nummer efter spår

I AMBR ska nya Chains och Phrases få första lediga nummer i spårets tiotal, från 10–19 för T1 till 80–89 för T8. Använd lediga nummer utanför serien när den är full. Samma princip ska gälla vid kopiering och när delat material görs unikt. Behåll valfria nummer, befintliga projekt och delning mellan spår. Låt användaren döpa spåren och se spår, Chain och Phrase tillsammans utan nya permanenta reglage.

## 0.2.8 Preview 6o – hela Song-rader

Långtryck på ett radnummer i Song ska ge åtkomst till Repeat, Duplicate, Copy, Paste, Insert och Delete för samtliga åtta spår. Repeat ska återanvända alla Chain-nummer. Duplicate ska göra egna Chains för alla fyllda spår med bibehållna Phrase-nummer och inställningar. Efterföljande rader flyttas utan överskrivning. Behåll spårens nummerserier, befintliga cellgester, projektkompatibilitet samt Undo och Redo för hela åtgärden.

## 0.2.8 Preview 6p – orientering och läsbarhet

Visa aktiv Chain och en diskret markering vid delade Phrases. Förklara delningen kort på engelska utan att täcka rutnätet. Skilj på ljud som kan provspelas och lediga instrumentplatser. Förtydliga var ljudingången väljs och vad som påverkas av radering. Anpassa antalet synliga sequencerrader till skärmhöjden. Behåll de sex flikarna, befintliga gester, musikfunktioner och projektformat. Inga nya permanenta knappar.

## 0.2.8 Preview 7a – sändningar i Phrase

Redigera Delay och Reverb under uppspelning och vid provlyssning. Gör reglagens arbetsområde mer användbart och visa tydliga nivåer utan nya permanenta knappar. Bevara projektens ljud och direkta sifferinmatning. Verifiera korta och långa samplingar, utklingning, ångring och äldre projekt. Utvärdera på telefon före nästa uppdatering.

## 0.2.8 Preview 7b – resonans och nivå i Phrase

Redigera SCF, SRS och SVL på en klingande sampling med direkt återkoppling i låt och Preview. Behåll 0–255, visa filtrets frekvensinställning och en jämförbar volymskala, gör märkbar resonans lättare att finjustera. Prova snabba drag, filter av och på, rensning, Undo och äldre projekt utan att ändra befintliga låtars uppspelning. Utvärdera 7b på telefon före nästa uppdatering.

## 0.2.8 Preview 7b.1 – manuell filterredigering

Minska sprak vid reglageändringar och gör skillnaden mellan SCF och SRS tydlig i befintliga vyer. Behåll filterkurvor och klang i sparade låtar. Telefonprov använder egna ljud. Färdiga testlåtar används enbart internt.

## 0.2.8 Preview 7b.2 – resonans för samplingar

Behåll mer av grundljudet vid hög resonans, ge en tydligare resonanstopp, jämnare reglering och mjuk mättnad. Bevara ljudet i äldre projekt och gör det möjligt att jämföra klangerna på samma instrument. Testa med användarens egna ljud på telefon före nästa uppdatering.

## 0.2.8 Preview 7c – Saturation och Bitcrusher

Gör båda effekterna åtkomliga per spår i Mixer. Jämför rent ljud och effekt under pågående uppspelning. Testa de två effektplatserna separat och i följd, kontrollera ljudnivå, bypass, Mix och äldre projekt. Fortsatt arbete med resonans är uppskjutet på användarens begäran.

## 0.2.8 Preview 7c.1 – tydligare Drive

Ge nya Saturation i Track FX ett större hörbart spann från mild färgning till kraftig distorsion även på svaga samplingar. Håll nivån jämnare och begränsa höga toppar på effektljudet. Behåll gränssnittet och klangen hos befintliga projekt. Lämna Bitcrusher och resonans oförändrade.

## 0.2.8 Preview 7d – tydligare Phrase FX

Visa spelbara grooveplatser och skilj avsiktliga stopp från oavsiktliga val i GRV och GGR. Behåll tidigare projekt och möjligheten att stoppa ett eller alla spår. Visa Loop Start med tecken och uppmärksamma risken för överstyrning vid Compressor Makeup.

## 0.2.8 Preview 7e – projektskydd

Skydda tidigare sparningar och autosparning vid saknat ljud eller avbrutet filbyte. Tillåt en separat kopia med saknade referenser efter uttryckligt val. Behåll befintlig CCT-struktur och inbäddade samplingar. Samla manuella kontroller för ett senare tillfälle.

## 0.2.8 Preview 7f – direkt sampling i Phrase

Nå ljudbibliotek eller inspelning från instrumentcellen med högst två gester efter beviljad behörighet. Bevara numrerade instrumentval, provlyssning och skillnaden mellan notinmatning och instrumentbyte. Skydda befintliga ljud och avvisa inaktuella destinationer. Minimera tiden då uppspelning behöver pausas under import.

## 0.2.8 Preview 7g – WAV-export

Vid export av separata spår ska samtliga utgå från vald Song-rad. Start row i Android följer Songs decimalnumrering. Varje WAV ska ange sin verkliga datalängd. Misslyckad lokal rendering eller skrivning ska ge fel och ingen efterföljande delning av den ofullständiga mixen. Inga ändringar av projektformat eller musikalisk tajmning.

## 0.2.8 Preview 7h – Rest i Song

En tom Song-cell ska erbjuda Rest i den befintliga Chain-väljaren. Visa förslag om övriga ifyllda spår har samma spelbara längd. Erbjud manuellt val av 1–16 takter om förslag saknas eller användaren håller på förslaget. Visa pausen i Song, bevara den genom sparning och låt ett Undo ångra hela infogningen. Behåll befintliga regler för tomma celler och använd samma musikdata för uppspelning och export.
