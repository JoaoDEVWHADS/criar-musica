# Catálogo de instrumentos

Biblioteca de instrumentos do aplicativo de beat. A pasta `instrumentos/` vai inteira no zip da Release, junto do executável, e o aplicativo lê os manifestos `instrumento.json` em tempo de execução (varredura recursiva da pasta de instrumentos). Todos os áudios são WAV 44,1 kHz, 16 bits, mono ou estéreo, aparados.

Total atual: **102 instrumentos melódicos** e **12 kits de bateria/percussão**.

Regra de licenças: só entram samples com licença livre verificável (CC0/domínio público, CC-BY ou permissiva equivalente), porque o repositório é público. Nada comercial, vazado, ripado de música ou sem licença clara. A fonte, a licença e a URL de cada instrumento estão no seu `instrumento.json` e nas tabelas abaixo; nos kits, cada peça registra a própria fonte/licença/URL.

## Créditos obrigatórios (CC-BY)

- Piano elétrico Wurlitzer EP200, Yamaha CP80 e Hohner Pianet T: gravados por **Greg Sullivan** (Greg Sullivan E-Pianos), CC BY 3.0 — https://github.com/sfzinstruments/GregSullivan.E-Pianos

- Coro soprano/contralto/tenor/baixo (vozes reais): **epic-choir**, de thepok, obra derivada do **VocalSet** (Wilkins, Seetharaman, Wahl e Pardo, 2018), CC BY 4.0 — https://github.com/thepok/epic-choir e https://doi.org/10.5281/zenodo.1442513

Todo o restante do catálogo é CC0 1.0 (domínio público) ou sintetizado por nós para este projeto e liberado em CC0, conforme registrado em cada manifesto.

## Instrumentos melódicos

| Instrumento | id | Faixa amostrada | Sustenta | Fonte | Licença | URL |
|---|---|---|---|---|---|---|
| Baixo elétrico (dedilhado) | `baixo-eletrico` | MIDI 28–39 (12 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Finger Bass YR, Yamaha RBX gravado por Andrea Biasior | CC0 1.0 | https://freepats.zenvoid.org/ElectricGuitar/clean-electric-bass.html |
| Baixo elétrico (palheta) | `baixo-palheta` | MIDI 28–40 (13 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Picked Bass YR, Yamaha RBX gravado por Andrea Biasior | CC0 1.0 | https://freepats.zenvoid.org/ElectricGuitar/clean-electric-bass.html |
| Baixo elétrico Fashionbass | `baixo-eletrico-fashion` | MIDI 21–69 (18 notas amostradas) | não | Karoryfer Samples — Fashionbass, baixo tipo Jazz | CC0 1.0 | https://github.com/sfzinstruments/karoryfer.fashionbass |
| Baixo elétrico Jazz (dedilhado) | `baixo-eletrico-jazz` | MIDI 25–72 (18 notas amostradas) | não | Karoryfer Samples — Growlybass, Squier Jazz Bass dedilhado | CC0 1.0 | https://github.com/sfzinstruments/karoryfer.growlybass |
| Baixo fretless (sem trastes) | `baixo-fretless` | MIDI 21–69 (17 notas amostradas) | não | Karoryfer Samples — Swagbass, baixo com cordas lisas gastas, captador do braço | CC0 1.0 | https://github.com/sfzinstruments/karoryfer.swagbass |
| Baixo palheta Bass VI | `baixo-palheta-vi` | MIDI 25–70 (16 notas amostradas) | não | Karoryfer Samples — Pastabass (linguine), Squier Bass VI com palheta, cordas lisas | CC0 1.0 | https://github.com/sfzinstruments/karoryfer.pastabass |
| Baixo synth (Lately Bass) | `baixo-synth` | MIDI 12–72 (11 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Lately Bass (sintetizado) | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-bass.html |
| Baixo synth 1 | `baixo-synth-1` | MIDI 28–84 (15 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Bass #1 | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-bass.html |
| Baixo synth 2 | `baixo-synth-2` | MIDI 24–72 (9 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Bass #2 | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-bass.html |
| Balafon (xilofone africano) | `balafon` | MIDI 61–89 (6 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Balafon | CC0 1.0 | https://github.com/sgossner/VCSL |
| Clarinete | `clarinete` | MIDI 50–82 (9 notas amostradas) | sim | VSCO 2 Community Edition, de Versilian Studios | CC0 1.0 | https://github.com/sgossner/VSCO-2-CE |
| Clavisynth (Yamaha TX81Z) | `clavisynth` | MIDI 36–96 (16 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — TX81Z Clavisynth | CC0 1.0 | https://github.com/sgossner/VCSL |
| Contrabaixo acústico (arco) | `contrabaixo-arco` | MIDI 24–59 (14 notas amostradas) | sim | D. Smolken — contrabaixo Otto Rubner 1958, tocado e mapeado por D. Smolken (arco) | CC0 1.0 | https://github.com/sfzinstruments/dsmolken.double-bass |
| Contrabaixo acústico (pizzicato) | `contrabaixo-pizzicato` | MIDI 24–57 (11 notas amostradas) | não | D. Smolken — contrabaixo Otto Rubner 1958, tocado e mapeado por D. Smolken (pizzicato) | CC0 1.0 | https://github.com/sfzinstruments/dsmolken.double-bass |
| Copos de vinho (taças cantantes) | `copos-de-vinho` | MIDI 75–86 (4 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Wine Glasses | CC0 1.0 | https://github.com/sgossner/VCSL |
| Copos de água | `copos-de-agua` | MIDI 70–89 (20 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Glasses of Water | CC0 1.0 | https://freepats.zenvoid.org/ChromaticPercussion/glass.html |
| Cordas (naipe de violinos) | `cordas` | MIDI 55–83 (6 notas amostradas) | sim | VSCO 2 Community Edition, de Versilian Studios | CC0 1.0 | https://github.com/sgossner/VSCO-2-CE |
| Cordas synth (teclado) | `cordas-synth` | MIDI 30–96 (12 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Strings #1 | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-strings.html |
| Cordas synth 2 (teclado) | `cordas-synth-2` | MIDI 28–96 (18 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Strings #2 | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-strings.html |
| Coro baixo (vozes reais, "ah") | `coro-baixo` | MIDI 46–64 (10 notas amostradas) | sim | epic-choir de thepok — coro real derivado do VocalSet (Wilkins, Seetharaman, Wahl e Pardo, 2018), vogal "ah" | CC BY 4.0 | https://github.com/thepok/epic-choir |
| Coro contralto (vozes reais, "ah") | `coro-contralto` | MIDI 58–76 (10 notas amostradas) | sim | epic-choir de thepok — coro real derivado do VocalSet (Wilkins, Seetharaman, Wahl e Pardo, 2018), vogal "ah" | CC BY 4.0 | https://github.com/thepok/epic-choir |
| Coro sintetizado (pad de coro) | `coro-sintetizado` | MIDI 36–102 (12 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Pad Choir, com ZynAddSubFX | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-pad.html |
| Coro soprano (vozes reais, "ah") | `coro-soprano` | MIDI 60–78 (10 notas amostradas) | sim | epic-choir de thepok — coro real derivado do VocalSet (Wilkins, Seetharaman, Wahl e Pardo, 2018), vogal "ah" | CC BY 4.0 | https://github.com/thepok/epic-choir |
| Coro tenor (vozes reais, "ah") | `coro-tenor` | MIDI 48–66 (10 notas amostradas) | sim | epic-choir de thepok — coro real derivado do VocalSet (Wilkins, Seetharaman, Wahl e Pardo, 2018), vogal "ah" | CC BY 4.0 | https://github.com/thepok/epic-choir |
| Cravo | `cravo` | MIDI 36–84 (13 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores | CC0 1.0 | https://github.com/sgossner/VCSL |
| Cravo flamengo | `cravo-flamengo` | MIDI 30–84 (15 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Harpsichord Flemish (registro grave) | CC0 1.0 | https://github.com/sgossner/VCSL |
| Cravo francês | `cravo-frances` | MIDI 26–84 (15 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Harpsichord French | CC0 1.0 | https://github.com/sgossner/VCSL |
| Cravo inglês | `cravo-ingles` | MIDI 34–88 (15 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Harpsichord English | CC0 1.0 | https://github.com/sgossner/VCSL |
| Cravo italiano | `cravo-italiano` | MIDI 30–82 (16 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Harpsichord Italian | CC0 1.0 | https://github.com/sgossner/VCSL |
| Dan tranh (cítara vietnamita) | `dan-tranh` | MIDI 47–83 (16 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Dan Tranh | CC0 1.0 | https://github.com/sgossner/VCSL |
| Fagote | `fagote` | MIDI 34–69 (10 notas amostradas) | sim | VSCO 2 Community Edition, de Versilian Studios | CC0 1.0 | https://github.com/sgossner/VSCO-2-CE |
| Flauta | `flauta` | MIDI 60–88 (8 notas amostradas) | sim | VSCO 2 Community Edition, de Versilian Studios | CC0 1.0 | https://github.com/sgossner/VSCO-2-CE |
| Flauta doce | `flauta-doce` | MIDI 72–93 (17 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Wooden Recorder | CC0 1.0 | https://freepats.zenvoid.org/Wind/recorder.html |
| Flauta doce baixo barroca | `flauta-doce-baixo` | MIDI 54–76 (12 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Baroque Bass Recorder | CC0 1.0 | https://github.com/sgossner/VCSL |
| Flauta doce contralto barroca | `flauta-doce-contralto` | MIDI 65–88 (12 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Baroque Alto Recorder | CC0 1.0 | https://github.com/sgossner/VCSL |
| Flauta doce soprano barroca | `flauta-doce-soprano` | MIDI 72–96 (13 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Baroque Soprano Recorder | CC0 1.0 | https://github.com/sgossner/VCSL |
| Flauta doce tenor barroca | `flauta-doce-tenor` | MIDI 60–84 (13 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Baroque Tenor Recorder | CC0 1.0 | https://github.com/sgossner/VCSL |
| Gaita (harmônica) | `gaita` | MIDI 48–84 (7 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores | CC0 1.0 | https://github.com/sgossner/VCSL |
| Gaita cromática Hohner Super 64 | `gaita-cromatica` | MIDI 48–96 (13 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Harmonica Hohner Super 64 | CC0 1.0 | https://github.com/sgossner/VCSL |
| Gaita de fole | `gaita-de-fole` | MIDI 43–79 (15 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Bagpipe | CC0 1.0 | https://freepats.zenvoid.org/Ethnic/bagpipe.html |
| Glockenspiel (sinos orquestrais) | `glockenspiel` | MIDI 79–108 (7 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Glockenspiel | CC0 1.0 | https://github.com/sgossner/VCSL |
| Guitarra distorcida | `guitarra-distorcida` | MIDI 36–85 (19 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — FSBS Electric Guitar Distorted #2 | CC0 1.0 | https://freepats.zenvoid.org/ElectricGuitar/distorted-electric-guitar.html |
| Guitarra distorcida 1 | `guitarra-distorcida-1` | MIDI 36–85 (19 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — FSBS Electric Guitar Distorted #1 | CC0 1.0 | https://freepats.zenvoid.org/ElectricGuitar/distorted-electric-guitar.html |
| Guitarra jazz limpa | `guitarra-jazz` | MIDI 36–85 (19 notas amostradas) | não | FreePats (freepats.zenvoid.org) — FSBS Electric Guitar Jazz | CC0 1.0 | https://freepats.zenvoid.org/ElectricGuitar/clean-electric-guitar.html |
| Guitarra limpa | `guitarra` | MIDI 36–85 (13 notas amostradas) | não | FreePats (freepats.zenvoid.org) — FSBS Electric Guitar Clean (Fender, captador da ponte) | CC0 1.0 | https://freepats.zenvoid.org/ElectricGuitar/clean-electric-guitar.html |
| Guitarra limpa (captadores completos) | `guitarra-limpa-completa` | MIDI 36–85 (19 notas amostradas) | não | FreePats (freepats.zenvoid.org) — FSBS Electric Guitar Clean #1 | CC0 1.0 | https://freepats.zenvoid.org/ElectricGuitar/clean-electric-guitar.html |
| Hang (ré menor) | `hang` | MIDI 57–74 (9 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Hang tuned in D minor | CC0 1.0 | https://freepats.zenvoid.org/ChromaticPercussion/hang.html |
| Harpa | `harpa` | MIDI 35–83 (9 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores | CC0 1.0 | https://github.com/sgossner/VCSL |
| Harpa de concerto | `harpa-concerto` | MIDI 28–101 (22 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Concert Harp (amostras VCSL) | CC0 1.0 | https://freepats.zenvoid.org/OrchestralStrings/harp.html |
| Harpa folk | `harpa-folk` | MIDI 36–92 (15 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Folk Harp | CC0 1.0 | https://github.com/sgossner/VCSL |
| Kalimba | `kalimba` | MIDI 59–78 (6 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores | CC0 1.0 | https://github.com/sgossner/VCSL |
| Marimba | `marimba` | MIDI 41–83 (8 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores | CC0 1.0 | https://github.com/sgossner/VCSL |
| Metais synth | `metais-synth` | MIDI 30–96 (12 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Brass #1 | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-brass.html |
| Metais synth 2 | `metais-synth-2` | MIDI 42–96 (10 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Brass #2 | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-brass.html |
| Oboé | `oboe` | MIDI 58–82 (7 notas amostradas) | sim | VSCO 2 Community Edition, de Versilian Studios | CC0 1.0 | https://github.com/sgossner/VSCO-2-CE |
| Ocarina | `ocarina` | MIDI 66–88 (12 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Ocarina | CC0 1.0 | https://freepats.zenvoid.org/Wind/ocarina.html |
| Pad (New Age) | `pad` | MIDI 36–96 (16 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — New Age, de Roberto com ZynAddSubFX/Yoshimi | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-pad.html |
| Pad arco (Synth Pad Bowed) | `pad-arco` | MIDI 36–96 (16 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Pad Bowed | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-pad.html |
| Pad varredura (Sweep Pad) | `pad-varredura` | MIDI 36–84 (13 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Sweep Pad | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-pad.html |
| Piano de cauda Kawai | `piano-cauda-kawai` | MIDI 22–108 (26 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Grand Piano Kawai | CC0 1.0 | https://github.com/sgossner/VCSL |
| Piano de cauda Steinway B | `piano` | MIDI 22–104 (42 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Grand Piano Steinway B | CC0 1.0 | https://github.com/sgossner/VCSL |
| Piano elétrico FM | `piano-eletrico-fm` | MIDI 30–96 (12 notas amostradas) | não | FreePats (freepats.zenvoid.org) — FM Synthesized Piano #1 (emulação DX7 E.Piano 1, Hexter) | CC0 1.0 | https://freepats.zenvoid.org/ElectricPiano/synthesized-piano.html |
| Piano elétrico FM 2 | `piano-eletrico-fm-2` | MIDI 30–96 (12 notas amostradas) | não | FreePats (freepats.zenvoid.org) — FM Synthesized Piano #2 | CC0 1.0 | https://freepats.zenvoid.org/ElectricPiano/synthesized-piano.html |
| Piano elétrico Hohner Pianet T | `piano-eletrico-pianet` | MIDI 29–88 (16 notas amostradas) | não | Greg Sullivan E-Pianos — Hohner Pianet T, gravado por Greg Sullivan; mapeamento SFZ de kinwie | CC BY 3.0 | https://github.com/sfzinstruments/GregSullivan.E-Pianos |
| Piano elétrico Wurlitzer EP200 | `piano-eletrico-wurlitzer` | MIDI 33–92 (20 notas amostradas) | não | Greg Sullivan E-Pianos — Wurlitzer EP200, gravado por Greg Sullivan; mapeamento SFZ de kinwie | CC BY 3.0 | https://github.com/sfzinstruments/GregSullivan.E-Pianos |
| Piano elétrico Yamaha CP80 | `piano-eletrico-cp80` | MIDI 27–107 (19 notas amostradas) | não | Greg Sullivan E-Pianos — Yamaha CP80 Electric Grand, gravado por Greg Sullivan; mapeamento SFZ de kinwie | CC BY 3.0 | https://github.com/sfzinstruments/GregSullivan.E-Pianos |
| Piano FM (sintetizador) | `piano-fm` | MIDI 36–84 (13 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores | CC0 1.0 | https://github.com/sgossner/VCSL |
| Piano honky-tonk (velho) | `piano-honky-tonk` | MIDI 20–107 (29 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Old Piano FB, gravado por Piotr Barcz | CC0 1.0 | https://freepats.zenvoid.org/Piano/honky-tonk-piano.html |
| Piano TX81Z (Yamaha) | `piano-tx81z` | MIDI 36–96 (16 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — TX81Z Piano 1 | CC0 1.0 | https://github.com/sgossner/VCSL |
| Piano vertical Knight | `piano-vertical-knight` | MIDI 21–108 (23 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Upright Piano Knight, amostrado por Simon Dalzell (Ivy Audio) | CC0 1.0 | https://github.com/sgossner/VCSL |
| Piano vertical KW | `piano-vertical-kw` | MIDI 21–108 (30 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Upright Piano KW, de Gonzalo e Roberto | CC0 1.0 | https://freepats.zenvoid.org/Piano/acoustic-grand-piano.html |
| Piano vertical Yamaha | `piano-vertical` | MIDI 24–96 (13 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Upright Piano Yamaha | CC0 1.0 | https://github.com/sgossner/VCSL |
| Sanfona (acordeão de botão) | `sanfona` | MIDI 47–79 (17 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Button Accordion HN, acordeão Hohner gravado por Jeff Stauffer | CC0 1.0 | https://freepats.zenvoid.org/Organ/accordion.html |
| Saxello (saxofone soprano curvo) | `saxello` | MIDI 58–87 (8 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Saxello | CC0 1.0 | https://github.com/sgossner/VCSL |
| Saxofone tenor | `saxofone` | MIDI 44–80 (10 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores | CC0 1.0 | https://github.com/sgossner/VCSL |
| Saxofone tenor (FreePats) | `saxofone-tenor-freepats` | MIDI 44–88 (12 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Tenor Saxophone (amostras VCSL) | CC0 1.0 | https://freepats.zenvoid.org/Reed/saxophone.html |
| Sino tubular | `sino` | MIDI 48–64 (5 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores | CC0 1.0 | https://github.com/sgossner/VCSL |
| Sinos de mão (hand chimes) | `sinos-de-mao` | MIDI 60–96 (19 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Hand Chimes | CC0 1.0 | https://github.com/sgossner/VCSL |
| Sinos tubulares | `sinos-tubulares` | MIDI 60–82 (10 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Tubular Bells | CC0 1.0 | https://freepats.zenvoid.org/ChromaticPercussion/tubular-bells.html |
| Sintetizador calíope | `sintetizador-caliope` | MIDI 36–96 (16 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Lead Calliope | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-lead.html |
| Sintetizador cristal | `sintetizador-cristal` | MIDI 36–96 (11 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Crystal | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-effects.html |
| Sintetizador quadrado | `sintetizador-quadrado` | MIDI 28–100 (19 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Lead Square | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-lead.html |
| Sintetizador quintas | `sintetizador-quintas` | MIDI 40–96 (15 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Fifths | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-lead.html |
| Sintetizador solo (baixo e lead) | `sintetizador-solo` | MIDI 29–104 (18 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Synth Bass & Lead | CC0 1.0 | https://freepats.zenvoid.org/Synthesizer/synth-lead.html |
| Strumstick (dedilhado) | `strumstick` | MIDI 50–81 (19 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Strumstick | CC0 1.0 | https://github.com/sgossner/VCSL |
| Trombone | `trombone` | MIDI 39–63 (5 notas amostradas) | sim | VSCO 2 Community Edition, de Versilian Studios | CC0 1.0 | https://github.com/sgossner/VSCO-2-CE |
| Trompa | `trompa` | MIDI 39–77 (8 notas amostradas) | sim | VSCO 2 Community Edition, de Versilian Studios | CC0 1.0 | https://github.com/sgossner/VSCO-2-CE |
| Trompete | `trompete` | MIDI 53–81 (8 notas amostradas) | sim | VSCO 2 Community Edition, de Versilian Studios | CC0 1.0 | https://github.com/sgossner/VSCO-2-CE |
| Tuba | `tuba` | MIDI 29–62 (9 notas amostradas) | sim | VSCO 2 Community Edition, de Versilian Studios | CC0 1.0 | https://github.com/sgossner/VSCO-2-CE |
| Tímpanos | `timpanos` | MIDI 38–57 (11 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Timpani | CC0 1.0 | https://freepats.zenvoid.org/Percussion/orchestral-percussion.html |
| Ukulele | `ukulele` | MIDI 60–84 (13 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Ukulele | CC0 1.0 | https://freepats.zenvoid.org/Guitar/ukulele.html |
| Vibrafone | `vibrafone` | MIDI 53–84 (9 notas amostradas) | não | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores | CC0 1.0 | https://github.com/sgossner/VCSL |
| Violino solo | `violino` | MIDI 55–88 (9 notas amostradas) | sim | VSCO 2 Community Edition, de Versilian Studios | CC0 1.0 | https://github.com/sgossner/VSCO-2-CE |
| Violão (clássico, nylon) | `violao` | MIDI 36–84 (16 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Spanish Classical Guitar, de Roberto | CC0 1.0 | https://freepats.zenvoid.org/Guitar/acoustic-guitar.html |
| Xilofone | `xilofone` | MIDI 60–108 (9 notas amostradas) | não | FreePats (freepats.zenvoid.org) — Xylophone (baquetas médias) | CC0 1.0 | https://freepats.zenvoid.org/ChromaticPercussion/xylophone.html |
| Órgão de igreja (pedal grave) | `orgao-pedal` | MIDI 24–54 (11 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Pipe Organ (pedal) | CC0 1.0 | https://github.com/sgossner/VCSL |
| Órgão de igreja (tubos) | `orgao-igreja` | MIDI 24–84 (21 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Pipe Organ (manual, registro aberto) | CC0 1.0 | https://github.com/sgossner/VCSL |
| Órgão de igreja sintetizado | `orgao-igreja-sintetizado` | MIDI 36–96 (11 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Church Organ Emulation | CC0 1.0 | https://freepats.zenvoid.org/Organ/pipe-organ.html |
| Órgão Hammond (teclado) | `orgao-hammond` | MIDI 36–96 (16 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Drawbar Organ Emulation, de Roberto (emulação de órgão eletromecânico) | CC0 1.0 | https://freepats.zenvoid.org/Organ/electric-organ.html |
| Órgão percussivo (teclado) | `orgao-percussivo` | MIDI 36–96 (16 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Percussive Organ Emulation, Strix SoundFont Team | CC0 1.0 | https://freepats.zenvoid.org/Organ/electric-organ.html |
| Órgão renascentista | `orgao-renascentista` | MIDI 36–88 (14 notas amostradas) | sim | Versilian Community Sample Library (VCSL), de Sam Gossner/Versilian Studios e contribuidores — Renaissance Organ (full) | CC0 1.0 | https://github.com/sgossner/VCSL |
| Órgão rock (teclado) | `orgao-rock` | MIDI 36–96 (16 notas amostradas) | sim | FreePats (freepats.zenvoid.org) — Rock Organ Emulation, Strix SoundFont Team | CC0 1.0 | https://freepats.zenvoid.org/Organ/electric-organ.html |

## Kits de bateria e percussão

### Kit Acústico (bateria real) (`kit-acustico`)

Bateria acústica real (Virtuosity, overhead) com timbal, congas, bongôs e agogô.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Bumbo acústico | `bumbo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bumbo de bateria acústica (overhead, esteira ligada) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Caixa acústica | `caixa` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa acústica, centro (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Hi-hat fechado acústico | `hihat-fechado` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — hi-hat fechado acústico (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Hi-hat aberto acústico | `hihat-aberto` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — hi-hat aberto acústico (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Prato crash acústico | `prato` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — crash acústico (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Prato de condução (ride) | `conducao` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — ride acústico (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tom agudo | `tom-agudo` | sim | 54 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tom agudo, altura aprox. MIDI 54 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tom grave | `tom-grave` | sim | 46 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tom grave, altura aprox. MIDI 46 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 53 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 14 polegadas (microfone overhead), altura medida aprox. MIDI 53 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal | `timbal` | sim | 56 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas (microfone overhead), altura medida aprox. MIDI 56 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 61 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas deslocado +5 semitons por reamostragem, altura aprox. MIDI 61 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Conga | `conga` | sim | 52 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — conga, altura medida aprox. MIDI 52 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tumba (conga grave) | `tumba` | sim | 49 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tumba, altura medida aprox. MIDI 49 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô agudo | `bongo-agudo` | sim | 63 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo, altura medida aprox. MIDI 63 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô grave | `bongo-grave` | sim | 60 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô grave, altura medida aprox. MIDI 60 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô grave | `agogo-grave` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca grave (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô agudo | `agogo-agudo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca aguda (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |

### Kit Arrocha (`kit-arrocha`)

Arrocha: bateria eletrônica de teclado, timbal, agogô, congas e sub.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Bumbo eletrônico 808 | `bumbo` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — bass drum da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Caixa eletrônica 808 | `caixa` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — snare da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat fechado 808 | `hihat-fechado` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — closed hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat aberto 808 | `hihat-aberto` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — open hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Palmas 808 (clap) | `palmas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — hand clap da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Prato 808 (crash) | `prato` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cymbal da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Cowbell eletrônico 808 | `cowbell-eletronico` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cowbell da TR-808 (Fischer), altura aprox. MIDI 80 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Claves eletrônicas 808 | `claves-eletronicas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — claves da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Maracas 808 | `maracas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — maracas da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Rimshot 808 | `rimshot` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — rim shot da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 53 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 14 polegadas (microfone overhead), altura medida aprox. MIDI 53 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal | `timbal` | sim | 56 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas (microfone overhead), altura medida aprox. MIDI 56 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 61 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas deslocado +5 semitons por reamostragem, altura aprox. MIDI 61 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô grave | `agogo-grave` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca grave (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô agudo | `agogo-agudo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca aguda (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Conga | `conga` | sim | 52 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — conga, altura medida aprox. MIDI 52 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tumba (conga grave) | `tumba` | sim | 49 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tumba, altura medida aprox. MIDI 49 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô agudo | `bongo-agudo` | sim | 63 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo, altura medida aprox. MIDI 63 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô grave | `bongo-grave` | sim | 60 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô grave, altura medida aprox. MIDI 60 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Caixa acústica seca | `caixa-acustica` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa acústica (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Pandeiro (tambourine) | `pandeiro` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tambourine — aproximação livre do pandeiro (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo | `triangulo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo aberto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| 808 grave | `808-grave` | sim | 31 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |

### Kit Arrochadeira 1 (eletrônica / paredão) (`kit-arrochadeira-1`)

Arrochadeira eletrônica/paredão montada por nós no estilo do gênero: bumbo eletrônico, sub 808, caixa eletrônica, hi-hat, timbal, repique, surdo, congas, agogô, cowbell eletrônico, pandeiro, cuíca, reco-reco, ganzá, palmas e prato. Peças livres; não é kit oficial de nenhuma banda.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Bumbo eletrônico 808 | `bumbo` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — bass drum da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Caixa eletrônica 808 | `caixa` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — snare da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat fechado 808 | `hihat-fechado` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — closed hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat aberto 808 | `hihat-aberto` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — open hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Palmas 808 (clap) | `palmas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — hand clap da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Prato 808 (crash) | `prato` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cymbal da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Cowbell eletrônico 808 | `cowbell-eletronico` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cowbell da TR-808 (Fischer), altura aprox. MIDI 80 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Claves eletrônicas 808 | `claves-eletronicas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — claves da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Maracas 808 | `maracas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — maracas da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Rimshot 808 | `rimshot` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — rim shot da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 53 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 14 polegadas (microfone overhead), altura medida aprox. MIDI 53 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal | `timbal` | sim | 56 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas (microfone overhead), altura medida aprox. MIDI 56 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 61 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas deslocado +5 semitons por reamostragem, altura aprox. MIDI 61 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô grave | `agogo-grave` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca grave (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô agudo | `agogo-agudo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca aguda (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Conga | `conga` | sim | 52 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — conga, altura medida aprox. MIDI 52 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tumba (conga grave) | `tumba` | sim | 49 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tumba, altura medida aprox. MIDI 49 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô agudo | `bongo-agudo` | sim | 63 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo, altura medida aprox. MIDI 63 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô grave | `bongo-grave` | sim | 60 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô grave, altura medida aprox. MIDI 60 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Pandeiro (tambourine) | `pandeiro` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tambourine (pandeiro de platinelas sem pele) — aproximação livre do pandeiro brasileiro (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cuíca | `cuica` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cuíca real (microfone overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Reco-reco (güiro) | `reco-reco` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — güiro rápido — aproximação livre do reco-reco (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Ganzá / chocalho (shaker) | `ganza` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — shaker — aproximação livre do ganzá/chocalho (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cabasa | `cabasa` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cabasa (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo | `triangulo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo aberto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo abafado | `triangulo-abafado` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo abafado (muted) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Claves | `claves` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — claves (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cowbell (sino) | `cowbell` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cowbell acústico (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Apito | `apito` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — apito de bola curto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tamborim (aproximação) | `tamborim` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo deslocado +7 semitons — aproximação livre do tamborim (não achamos tamborim real em fonte livre redistribuível) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Repique (aproximação) | `repique` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa sem esteira (snareoff, overhead) — aproximação livre do repique (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Surdo (aproximação) | `surdo` | sim | 46 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tom grave de bateria (overhead), altura aprox. MIDI 46 — aproximação livre do surdo (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Zabumba (aproximação) | `zabumba` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — cajón grave (LMMS) — aproximação livre da zabumba (https://github.com/LMMS/assets) | CC0 1.0 |
| 808 grave | `808-grave` | sim | 31 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 agudo | `808-agudo` | sim | 41 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |

### Kit Arrochadeira 2 (pagodão acústico) (`kit-arrochadeira-2`)

Arrochadeira com percussão acústica de pagodão montada por nós: bateria real, timbal, repique, surdo, congas, bongôs, agogô, cuíca, pandeiro, tamborim aproximado, ganzá e sub. Peças livres; não é kit oficial de nenhuma banda.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Bumbo acústico | `bumbo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bumbo de bateria acústica (overhead, esteira ligada) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Caixa acústica | `caixa` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa acústica, centro (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Hi-hat fechado acústico | `hihat-fechado` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — hi-hat fechado acústico (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Hi-hat aberto acústico | `hihat-aberto` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — hi-hat aberto acústico (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Prato crash acústico | `prato` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — crash acústico (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Prato de condução (ride) | `conducao` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — ride acústico (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tom agudo | `tom-agudo` | sim | 54 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tom agudo, altura aprox. MIDI 54 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tom grave | `tom-grave` | sim | 46 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tom grave, altura aprox. MIDI 46 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 53 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 14 polegadas (microfone overhead), altura medida aprox. MIDI 53 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal | `timbal` | sim | 56 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas (microfone overhead), altura medida aprox. MIDI 56 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 61 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas deslocado +5 semitons por reamostragem, altura aprox. MIDI 61 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô grave | `agogo-grave` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca grave (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô agudo | `agogo-agudo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca aguda (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Conga | `conga` | sim | 52 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — conga, altura medida aprox. MIDI 52 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tumba (conga grave) | `tumba` | sim | 49 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tumba, altura medida aprox. MIDI 49 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô agudo | `bongo-agudo` | sim | 63 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo, altura medida aprox. MIDI 63 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô grave | `bongo-grave` | sim | 60 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô grave, altura medida aprox. MIDI 60 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Pandeiro (tambourine) | `pandeiro` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tambourine (pandeiro de platinelas sem pele) — aproximação livre do pandeiro brasileiro (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cuíca | `cuica` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cuíca real (microfone overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Reco-reco (güiro) | `reco-reco` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — güiro rápido — aproximação livre do reco-reco (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Ganzá / chocalho (shaker) | `ganza` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — shaker — aproximação livre do ganzá/chocalho (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cabasa | `cabasa` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cabasa (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo | `triangulo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo aberto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo abafado | `triangulo-abafado` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo abafado (muted) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Claves | `claves` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — claves (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cowbell (sino) | `cowbell` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cowbell acústico (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Apito | `apito` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — apito de bola curto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tamborim (aproximação) | `tamborim` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo deslocado +7 semitons — aproximação livre do tamborim (não achamos tamborim real em fonte livre redistribuível) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Repique (aproximação) | `repique` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa sem esteira (snareoff, overhead) — aproximação livre do repique (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Surdo (aproximação) | `surdo` | sim | 46 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tom grave de bateria (overhead), altura aprox. MIDI 46 — aproximação livre do surdo (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Zabumba (aproximação) | `zabumba` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — cajón grave (LMMS) — aproximação livre da zabumba (https://github.com/LMMS/assets) | CC0 1.0 |
| 808 grave | `808-grave` | sim | 31 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |

### Kit Arrochadeira 3 (forró eletrônico) (`kit-arrochadeira-3`)

Arrochadeira misturada com forró eletrônico/piseiro montada por nós: zabumba aproximada, triângulo, timbal, agogô, cowbell eletrônico, caixa eletrônica, hi-hat e sub. Peças livres; não é kit oficial de nenhuma banda.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Bumbo eletrônico 808 | `bumbo` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — bass drum da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Caixa eletrônica 808 | `caixa` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — snare da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat fechado 808 | `hihat-fechado` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — closed hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat aberto 808 | `hihat-aberto` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — open hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Palmas 808 (clap) | `palmas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — hand clap da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Prato 808 (crash) | `prato` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cymbal da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Cowbell eletrônico 808 | `cowbell-eletronico` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cowbell da TR-808 (Fischer), altura aprox. MIDI 80 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Claves eletrônicas 808 | `claves-eletronicas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — claves da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Maracas 808 | `maracas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — maracas da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Rimshot 808 | `rimshot` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — rim shot da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 53 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 14 polegadas (microfone overhead), altura medida aprox. MIDI 53 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal | `timbal` | sim | 56 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas (microfone overhead), altura medida aprox. MIDI 56 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 61 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas deslocado +5 semitons por reamostragem, altura aprox. MIDI 61 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô grave | `agogo-grave` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca grave (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô agudo | `agogo-agudo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca aguda (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Conga | `conga` | sim | 52 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — conga, altura medida aprox. MIDI 52 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tumba (conga grave) | `tumba` | sim | 49 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tumba, altura medida aprox. MIDI 49 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô agudo | `bongo-agudo` | sim | 63 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo, altura medida aprox. MIDI 63 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô grave | `bongo-grave` | sim | 60 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô grave, altura medida aprox. MIDI 60 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo | `triangulo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo aberto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo abafado | `triangulo-abafado` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo abafado (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Zabumba (aproximação) | `zabumba` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — cajón grave (LMMS) — aproximação livre da zabumba (https://github.com/LMMS/assets) | CC0 1.0 |
| Pandeiro (tambourine) | `pandeiro` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tambourine — aproximação livre do pandeiro (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cuíca | `cuica` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cuíca real (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Reco-reco (güiro) | `reco-reco` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — güiro rápido — aproximação livre do reco-reco (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Ganzá / chocalho (shaker) | `ganza` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — shaker — aproximação livre do ganzá (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Repique (aproximação) | `repique` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa sem esteira — aproximação livre do repique (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Surdo (aproximação) | `surdo` | sim | 46 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tom grave — aproximação livre do surdo (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Apito | `apito` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — apito de bola curto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| 808 grave | `808-grave` | sim | 31 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 agudo | `808-agudo` | sim | 41 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |

### Kit Boom Bap / Hip-Hop (`kit-boom-bap`)

Boom bap: bateria acústica seca do LMMS, timbal real (timbale) e sub 808 afinável.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Bumbo hip-hop (LMMS) | `bumbo` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — Acoustic Kick 1 (LMMS) (https://github.com/LMMS/assets) | CC0 1.0 |
| Caixa hip-hop (LMMS) | `caixa` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — Hiphop Snare 1 (LMMS) (https://github.com/LMMS/assets) | CC0 1.0 |
| Hi-hat fechado (LMMS) | `hihat-fechado` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — CHH 1 (LMMS) (https://github.com/LMMS/assets) | CC0 1.0 |
| Hi-hat aberto (LMMS) | `hihat-aberto` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — OHH 1 (LMMS) (https://github.com/LMMS/assets) | CC0 1.0 |
| Prato crash (LMMS) | `prato` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — Crash 1 (LMMS) (https://github.com/LMMS/assets) | CC0 1.0 |
| Condução ride (LMMS) | `conducao` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — Cymbal Ride 1 (LMMS) (https://github.com/LMMS/assets) | CC0 1.0 |
| Tom agudo (LMMS) | `tom-agudo` | sim | 49 | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — High Tom 1 (LMMS), altura medida aprox. MIDI 49 (https://github.com/LMMS/assets) | CC0 1.0 |
| Tom grave (LMMS) | `tom-grave` | sim | 46 | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — Low Tom 1 (LMMS), altura medida aprox. MIDI 46 (https://github.com/LMMS/assets) | CC0 1.0 |
| Palmas (LMMS) | `palmas` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — Layered Clap 1 (LMMS) (https://github.com/LMMS/assets) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 53 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 14 polegadas (microfone overhead), altura medida aprox. MIDI 53 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal | `timbal` | sim | 56 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas (microfone overhead), altura medida aprox. MIDI 56 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 61 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas deslocado +5 semitons por reamostragem, altura aprox. MIDI 61 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| 808 grave | `808-grave` | sim | 31 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |

### Kit Eletrônica (TR-808) (`kit-eletronica`)

Eletrônica: TR-808 real completa (Fischer) com tons/congas afináveis, timbal sintetizado e 808 afinável.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Bumbo eletrônico 808 | `bumbo` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — bass drum da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Caixa eletrônica 808 | `caixa` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — snare da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat fechado 808 | `hihat-fechado` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — closed hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat aberto 808 | `hihat-aberto` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — open hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Palmas 808 (clap) | `palmas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — hand clap da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Prato 808 (crash) | `prato` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cymbal da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Cowbell eletrônico 808 | `cowbell-eletronico` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cowbell da TR-808 (Fischer), altura aprox. MIDI 80 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Claves eletrônicas 808 | `claves-eletronicas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — claves da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Maracas 808 | `maracas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — maracas da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Rimshot 808 | `rimshot` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — rim shot da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Tom grave 808 | `tom-grave-808` | sim | 41 | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — low tom da TR-808, altura aprox. MIDI 41 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Tom médio 808 | `tom-medio-808` | sim | 49 | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — mid tom da TR-808, altura aprox. MIDI 49 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Tom agudo 808 | `tom-agudo-808` | sim | 54 | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — high tom da TR-808, altura aprox. MIDI 54 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Conga grave 808 | `conga-grave-808` | sim | 55 | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — low conga da TR-808, altura aprox. MIDI 55 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Conga média 808 | `conga-media-808` | sim | 61 | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — mid conga da TR-808, altura aprox. MIDI 61 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Conga aguda 808 | `conga-aguda-808` | sim | 68 | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — high conga da TR-808, altura aprox. MIDI 68 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 50 | Sintetizado por nós para este projeto (sem sample de terceiros) — timbal sintetizado por nós (membrana afinada), nota MIDI 50 (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| Timbal | `timbal` | sim | 55 | Sintetizado por nós para este projeto (sem sample de terceiros) — timbal sintetizado por nós (membrana afinada), nota MIDI 55 (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 60 | Sintetizado por nós para este projeto (sem sample de terceiros) — timbal sintetizado por nós (membrana afinada), nota MIDI 60 (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 grave | `808-grave` | sim | 31 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 agudo | `808-agudo` | sim | 41 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |

### Kit Forró (`kit-forro`)

Forró: zabumba aproximada, triângulo real, timbal afinável (timbale real), agogô, congas e percussão brasileira livre.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Zabumba (aproximação) | `zabumba` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — cajón grave (LMMS) — aproximação livre da zabumba (https://github.com/LMMS/assets) | CC0 1.0 |
| Bumbo eletrônico | `bumbo` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — bass drum da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Caixa acústica | `caixa` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa acústica (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Hi-hat fechado | `hihat-fechado` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — hi-hat fechado acústico (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Hi-hat aberto | `hihat-aberto` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — hi-hat aberto acústico (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 53 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 14 polegadas (microfone overhead), altura medida aprox. MIDI 53 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal | `timbal` | sim | 56 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas (microfone overhead), altura medida aprox. MIDI 56 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 61 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas deslocado +5 semitons por reamostragem, altura aprox. MIDI 61 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô grave | `agogo-grave` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca grave (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô agudo | `agogo-agudo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca aguda (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Conga | `conga` | sim | 52 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — conga, altura medida aprox. MIDI 52 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tumba (conga grave) | `tumba` | sim | 49 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tumba, altura medida aprox. MIDI 49 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô agudo | `bongo-agudo` | sim | 63 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo, altura medida aprox. MIDI 63 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô grave | `bongo-grave` | sim | 60 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô grave, altura medida aprox. MIDI 60 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Pandeiro (tambourine) | `pandeiro` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tambourine (pandeiro de platinelas sem pele) — aproximação livre do pandeiro brasileiro (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cuíca | `cuica` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cuíca real (microfone overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Reco-reco (güiro) | `reco-reco` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — güiro rápido — aproximação livre do reco-reco (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Ganzá / chocalho (shaker) | `ganza` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — shaker — aproximação livre do ganzá/chocalho (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cabasa | `cabasa` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cabasa (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo | `triangulo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo aberto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo abafado | `triangulo-abafado` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo abafado (muted) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Claves | `claves` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — claves (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cowbell (sino) | `cowbell` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cowbell acústico (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Apito | `apito` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — apito de bola curto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tamborim (aproximação) | `tamborim` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo deslocado +7 semitons — aproximação livre do tamborim (não achamos tamborim real em fonte livre redistribuível) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Repique (aproximação) | `repique` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa sem esteira (snareoff, overhead) — aproximação livre do repique (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Surdo (aproximação) | `surdo` | sim | 46 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tom grave de bateria (overhead), altura aprox. MIDI 46 — aproximação livre do surdo (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| 808 grave | `808-grave` | sim | 31 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |

### Kit Funk (`kit-funk`)

Funk: base TR-808, 808 afinável, timbal (timbale real), agogô e percussão brasileira livre (cuíca real; pandeiro/tamborim/repique/surdo/zabumba aproximados e documentados).

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Bumbo eletrônico 808 | `bumbo` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — bass drum da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Caixa eletrônica 808 | `caixa` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — snare da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat fechado 808 | `hihat-fechado` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — closed hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat aberto 808 | `hihat-aberto` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — open hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Palmas 808 (clap) | `palmas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — hand clap da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Prato 808 (crash) | `prato` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cymbal da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Cowbell eletrônico 808 | `cowbell-eletronico` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cowbell da TR-808 (Fischer), altura aprox. MIDI 80 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Claves eletrônicas 808 | `claves-eletronicas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — claves da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Maracas 808 | `maracas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — maracas da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Rimshot 808 | `rimshot` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — rim shot da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 53 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 14 polegadas (microfone overhead), altura medida aprox. MIDI 53 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal | `timbal` | sim | 56 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas (microfone overhead), altura medida aprox. MIDI 56 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 61 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas deslocado +5 semitons por reamostragem, altura aprox. MIDI 61 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| 808 grave | `808-grave` | sim | 31 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 agudo | `808-agudo` | sim | 41 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| Agogô grave | `agogo-grave` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca grave (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô agudo | `agogo-agudo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca aguda (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Pandeiro (tambourine) | `pandeiro` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tambourine (pandeiro de platinelas sem pele) — aproximação livre do pandeiro brasileiro (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cuíca | `cuica` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cuíca real (microfone overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Reco-reco (güiro) | `reco-reco` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — güiro rápido — aproximação livre do reco-reco (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Ganzá / chocalho (shaker) | `ganza` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — shaker — aproximação livre do ganzá/chocalho (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cabasa | `cabasa` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cabasa (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo | `triangulo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo aberto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo abafado | `triangulo-abafado` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo abafado (muted) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Claves | `claves` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — claves (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cowbell (sino) | `cowbell` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cowbell acústico (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Apito | `apito` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — apito de bola curto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tamborim (aproximação) | `tamborim` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo deslocado +7 semitons — aproximação livre do tamborim (não achamos tamborim real em fonte livre redistribuível) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Repique (aproximação) | `repique` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa sem esteira (snareoff, overhead) — aproximação livre do repique (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Surdo (aproximação) | `surdo` | sim | 46 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tom grave de bateria (overhead), altura aprox. MIDI 46 — aproximação livre do surdo (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Zabumba (aproximação) | `zabumba` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — cajón grave (LMMS) — aproximação livre da zabumba (https://github.com/LMMS/assets) | CC0 1.0 |

### Kit Percussão Brasileira e Latina (`kit-percussao-brasileira`)

Acervo de percussão brasileira/latina livre: timbal, agogô, congas, bongôs, cuíca, triângulo, claves, cowbell, apito e aproximações documentadas de pandeiro, tamborim, repique, surdo e zabumba.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Timbal grave | `timbal-grave` | sim | 53 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 14 polegadas (microfone overhead), altura medida aprox. MIDI 53 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal | `timbal` | sim | 56 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas (microfone overhead), altura medida aprox. MIDI 56 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 61 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas deslocado +5 semitons por reamostragem, altura aprox. MIDI 61 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô grave | `agogo-grave` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca grave (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô agudo | `agogo-agudo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca aguda (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Conga | `conga` | sim | 52 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — conga, altura medida aprox. MIDI 52 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tumba (conga grave) | `tumba` | sim | 49 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tumba, altura medida aprox. MIDI 49 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô agudo | `bongo-agudo` | sim | 63 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo, altura medida aprox. MIDI 63 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Bongô grave | `bongo-grave` | sim | 60 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô grave, altura medida aprox. MIDI 60 (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Pandeiro (tambourine) | `pandeiro` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tambourine (pandeiro de platinelas sem pele) — aproximação livre do pandeiro brasileiro (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cuíca | `cuica` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cuíca real (microfone overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Reco-reco (güiro) | `reco-reco` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — güiro rápido — aproximação livre do reco-reco (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Ganzá / chocalho (shaker) | `ganza` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — shaker — aproximação livre do ganzá/chocalho (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cabasa | `cabasa` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cabasa (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo | `triangulo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo aberto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo abafado | `triangulo-abafado` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo abafado (muted) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Claves | `claves` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — claves (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Cowbell (sino) | `cowbell` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — cowbell acústico (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Apito | `apito` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — apito de bola curto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Tamborim (aproximação) | `tamborim` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bongô agudo deslocado +7 semitons — aproximação livre do tamborim (não achamos tamborim real em fonte livre redistribuível) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Repique (aproximação) | `repique` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa sem esteira (snareoff, overhead) — aproximação livre do repique (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Surdo (aproximação) | `surdo` | sim | 46 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tom grave de bateria (overhead), altura aprox. MIDI 46 — aproximação livre do surdo (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Zabumba (aproximação) | `zabumba` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — cajón grave (LMMS) — aproximação livre da zabumba (https://github.com/LMMS/assets) | CC0 1.0 |
| Bumbo acústico | `bumbo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — bumbo acústico (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Caixa acústica | `caixa` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — caixa acústica (overhead) (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Hi-hat fechado | `hihat-fechado` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — hi-hat fechado acústico (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Hi-hat aberto | `hihat-aberto` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — hi-hat aberto acústico (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Prato crash | `prato` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — crash acústico (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Castanholas | `castanholas` | não | — | FreePats World Percussion — castanholas (FreePats World Percussion) (https://freepats.zenvoid.org/Percussion/world-percussion.html) | CC0 1.0 |
| Darbuka | `darbuka` | não | — | FreePats World Percussion — darbuka (FreePats World Percussion) (https://freepats.zenvoid.org/Percussion/world-percussion.html) | CC0 1.0 |
| Cajón flamenco | `cajon` | não | — | FreePats World Percussion — cajón flamenco (FreePats World Percussion) (https://freepats.zenvoid.org/Percussion/world-percussion.html) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |

### Kit Piseiro (`kit-piseiro`)

Piseiro: bumbo/zabumba eletrônica, triângulo, timbal, agogô, caixa e hi-hat eletrônicos e sub 808.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Bumbo eletrônico 808 | `bumbo` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — bass drum da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Caixa eletrônica 808 | `caixa` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — snare da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat fechado 808 | `hihat-fechado` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — closed hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat aberto 808 | `hihat-aberto` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — open hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Palmas 808 (clap) | `palmas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — hand clap da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Prato 808 (crash) | `prato` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cymbal da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Cowbell eletrônico 808 | `cowbell-eletronico` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cowbell da TR-808 (Fischer), altura aprox. MIDI 80 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Claves eletrônicas 808 | `claves-eletronicas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — claves da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Maracas 808 | `maracas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — maracas da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Rimshot 808 | `rimshot` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — rim shot da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 53 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 14 polegadas (microfone overhead), altura medida aprox. MIDI 53 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal | `timbal` | sim | 56 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas (microfone overhead), altura medida aprox. MIDI 56 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 61 | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — timbale de 13 polegadas deslocado +5 semitons por reamostragem, altura aprox. MIDI 61 — aproximação livre do timbal (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô grave | `agogo-grave` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca grave (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô agudo | `agogo-agudo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca aguda (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Triângulo | `triangulo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — triângulo aberto (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Zabumba eletrônica (bumbo) | `zabumba-eletronica` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — bass drum da TR-808 com decay longo (Fischer) — zabumba eletrônica do piseiro (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Pandeiro (tambourine) | `pandeiro` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — tambourine — aproximação livre do pandeiro (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Ganzá / chocalho (shaker) | `ganza` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — shaker — aproximação livre do ganzá (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| 808 grave | `808-grave` | sim | 31 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 agudo | `808-agudo` | sim | 41 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |

### Kit Trap (`kit-trap`)

Trap: 808 afinável em 3 alturas, timbal sintetizado afinável, bateria eletrônica TR-808 real (Fischer), caixa/palmas trap do LMMS e agogô.

| Peça | id | Tem nota | Nota base (MIDI) | Fonte da peça | Licença |
|---|---|---|---|---|---|
| Bumbo eletrônico 808 | `bumbo` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — bass drum da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Caixa eletrônica 808 | `caixa` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — snare da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat fechado 808 | `hihat-fechado` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — closed hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Hi-hat aberto 808 | `hihat-aberto` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — open hat da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Palmas 808 (clap) | `palmas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — hand clap da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Prato 808 (crash) | `prato` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cymbal da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Cowbell eletrônico 808 | `cowbell-eletronico` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — cowbell da TR-808 (Fischer), altura aprox. MIDI 80 (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Claves eletrônicas 808 | `claves-eletronicas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — claves da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Maracas 808 | `maracas` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — maracas da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Rimshot 808 | `rimshot` | não | — | TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles sounds-tr808-fischer — rim shot da TR-808 (Fischer) (https://github.com/tidalcycles/sounds-tr808-fischer) | CC0 1.0 |
| Timbal grave | `timbal-grave` | sim | 50 | Sintetizado por nós para este projeto (sem sample de terceiros) — timbal sintetizado por nós (membrana afinada), nota MIDI 50 (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| Timbal | `timbal` | sim | 55 | Sintetizado por nós para este projeto (sem sample de terceiros) — timbal sintetizado por nós (membrana afinada), nota MIDI 55 (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| Timbal agudo | `timbal-agudo` | sim | 60 | Sintetizado por nós para este projeto (sem sample de terceiros) — timbal sintetizado por nós (membrana afinada), nota MIDI 60 (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 grave | `808-grave` | sim | 31 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 | `808` | sim | 36 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| 808 agudo | `808-agudo` | sim | 41 | Sintetizado por nós para este projeto (sem sample de terceiros) — 808 sintetizado por nós (seno com envelope de altura e saturação suave), afinado na nota indicada (https://github.com/JoaoDEVWHADS/criar-musica) | CC0 1.0 |
| Caixa trap (LMMS) | `caixa-trap` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — Trap Snare 1 (LMMS) (https://github.com/LMMS/assets) | CC0 1.0 |
| Palmas trap (LMMS) | `palmas-trap` | não | — | LMMS assets — biblioteca de samples do LMMS (autores em Samples/AUTHORS) — Trap Clap (LMMS) (https://github.com/LMMS/assets) | CC0 1.0 |
| Agogô grave | `agogo-grave` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca grave (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |
| Agogô agudo | `agogo-agudo` | não | — | Virtuosity Drums/Percussion, Versilian Studios/Karoryfer, bateria de Austin McMahon — agogô, boca aguda (https://github.com/sfzinstruments/virtuosity_drums) | CC0 1.0 |

## Arrochadeira: pesquisa de formação e como os kits foram montados

Não compramos kit nenhum e não usamos sample tirado de música de banda nem pack comercial vazado. Pesquisamos a instrumentação típica do gênero e montamos três kits **no estilo**, com peças livres verificáveis, nomeados pelo estilo (Arrochadeira 1, 2 e 3) — não são kits oficiais de nenhuma banda e não levam nome de banda.

O que a pesquisa mostrou, em resumo:

- A arrochadeira (também chamada bregadeira) é uma fusão baiana do arrocha com o pagodão baiano/swingueira, com influência do forró eletrônico. Instrumentos típicos citados: sintetizador, teclado, caixa de ritmos, sampler, percussão e guitarra elétrica.
- No arrocha clássico, a base é teclado, saxofone e bateria eletrônica; o teclado carrega a batida, o baixo e os colchões (pads), e a guitarra “chorona” virou marca importante do gênero.
- Na arrochadeira moderna/de paredão entram percussão eletrônica programada e percussão afro-baiana, sub grave, synths de technobrega/brega-funk, harmonias simples e refrões de chamada e resposta. Bandas de referência do gênero, como o Bonde do Gato Preto, aparecem associadas a esse som de paredão, médios graves, teclado, guitarra e produção eletrônica; não encontramos uma formação oficial detalhada peça a peça, então não inventamos um lineup oficial.
- Do pagodão/swingueira vêm surdo, caixa, repique/repinique, timbal, tamborim, pandeiro, congas, timbales, agogô, ganzá/chocalho e atabaque; em bandas completas, também bateria, teclado, baixo elétrico, guitarra e metais.
- Do forró pé-de-serra vêm sanfona, zabumba e triângulo (e pandeiro); do forró eletrônico, guitarra, baixo, bateria, teclados e metais. No piseiro/pisadinha, o teclado é o instrumento-base, com zabumba/bumbo eletrônico, triângulo, baixo, percussão seca/programada e timbres de sanfona no teclado.

Fontes da pesquisa:

- https://pt.wikipedia.org/wiki/Arrochadeira
- https://pt.wikipedia.org/wiki/Arrocha
- http://bailaweb.com/styles/pt/arrocha/
- https://cantivy.com/generos/arrocha/
- https://cantivy.com/generos/piseiro/
- https://www.letras.mus.br/blog/musica-nordestina/
- https://muglobe.com/wiki/Pagode_baiano
- https://opanije.com/drums-of-bahia/
- https://academiadobaterista.com/blog/como-tocar-pagode-baiano-na-bateria

Como isso virou kit aqui:

- **Arrochadeira 1 (eletrônica/paredão):** bumbo e caixa eletrônicos de TR-808 real, sub/808 afinável em três alturas, hi-hat fechado/aberto, timbal afinável, repique, surdo, congas, bongôs, agogô grave/agudo, cowbell eletrônico, pandeiro, cuíca, reco-reco, ganzá, cabasa, triângulo, claves, apito, tamborim aproximado, palmas e prato.
- **Arrochadeira 2 (pagodão acústico):** bateria acústica real, timbal, repique, surdo, congas, bongôs, agogô, cuíca, pandeiro, tamborim aproximado, ganzá, hi-hat acústico e sub.
- **Arrochadeira 3 (forró eletrônico):** zabumba aproximada, triângulo aberto/abafado, timbal, agogô, cowbell eletrônico, caixa eletrônica, hi-hat, congas, cuíca, reco-reco, pandeiro, apito e sub.

Os instrumentos melódicos típicos do gênero também estão no catálogo: teclados e órgãos (Hammond, percussivo, rock, igreja, renascentista), pads e cordas de teclado, pianos elétricos (Wurlitzer, CP80, Pianet, FM, TX81Z), guitarra limpa/jazz e distorcida, baixo elétrico (dedilhado, palheta, fretless), baixo synth/sub, sanfona, saxofone/saxello, metais synth e coro.

### Peças brasileiras: o que é real e o que é aproximação

Com fonte livre redistribuível, conseguimos peças reais de: agogô (grave e agudo), cuíca, congas, tumba, bongôs, timbales, triângulo (aberto e abafado), claves, cowbell, cabasa, güiro, shaker, apito, castanholas, darbuka e cajón.

Não achamos gravação real redistribuível em fonte livre de tamborim, pandeiro brasileiro com pele, repique, surdo e zabumba. Essas peças entram como **aproximações documentadas** no manifesto de cada kit: tamborim = bongô agudo deslocado +7 semitons; pandeiro = tambourine (platinelas sem pele); repique = caixa sem esteira; surdo = tom grave de bateria; zabumba = cajón grave. O timbal é um timbale real de 13/14 polegadas (altura medida e registrada), com uma terceira altura deslocada por reamostragem; nos kits trap e eletrônica há também um timbal sintetizado por nós. O 808 afinável é sintetizado por nós (seno com envelope de altura e saturação suave), afinado exatamente na nota indicada, em três alturas (MIDI 31, 36 e 41) como peças separadas.

## Formato dos manifestos

### Instrumento melódico

Pasta `instrumentos/melodicos/<id>/`, com `instrumento.json` e os áudios em `notas/`:

```json
{
  "id": "piano",
  "nome": "Piano de cauda Steinway B",
  "categoria": "melodico",
  "tipo": "piano",
  "sustenta": false,
  "notas": [
    {"midi": 36, "arquivo": "notas/do2.wav"}
  ],
  "fonte": "...",
  "licenca": "CC0 1.0",
  "urlFonte": "https://..."
}
```

Se `sustenta` for `true`, o manifesto traz também `loopInicioMs` e `loopFimMs`: ao segurar a nota, o aplicativo repete o trecho entre esses dois pontos (em milissegundos). As notas amostradas definem a faixa do slider; entre uma amostra e outra, o aplicativo desloca a altura da amostra mais próxima.

### Kit de bateria/percussão

Pasta `instrumentos/baterias/<id>/`, com `instrumento.json` e os áudios em `pecas/`:

```json
{
  "id": "kit-trap",
  "nome": "Kit Trap",
  "categoria": "bateria",
  "tipo": "kit",
  "pecas": [
    {"id": "bumbo", "nome": "Bumbo eletrônico 808", "arquivo": "pecas/bumbo.wav",
     "temNota": false, "midiBase": 36, "notaMidiPadrao": 36,
     "fonte": "...", "licenca": "CC0 1.0", "urlFonte": "https://..."},
    {"id": "808", "nome": "808", "arquivo": "pecas/808.wav",
     "temNota": true, "midiBase": 36, "notaMidiPadrao": 36,
     "fonte": "...", "licenca": "CC0 1.0", "urlFonte": "https://..."}
  ],
  "fonte": "...",
  "licenca": "CC0 1.0 (peças; ver cada peça)",
  "urlFonte": "https://..."
}
```

- `temNota: true` significa que a peça tem altura definida e o slider de nota desloca o som; `midiBase` é a altura real da amostra (o campo que o aplicativo lê). `notaMidiPadrao` é um apelido com o mesmo valor, mantido para leitura humana.
- Como cada peça tem um único arquivo, alturas diferentes da mesma peça são peças separadas: por exemplo `808-grave` (MIDI 31), `808` (36) e `808-agudo` (41); `timbal-grave`, `timbal` e `timbal-agudo`.
- Peças sem nota (`temNota: false`) tocam sempre na altura original.

## Como adicionar um instrumento novo

1. Crie a pasta `instrumentos/melodicos/<id>/` (ou `instrumentos/baterias/<id>/` para kit), com um `id` único, em minúsculas e com hífens.
2. Coloque os áudios em `notas/` (melódico) ou `pecas/` (kit), em WAV 44,1 kHz, 16 bits, aparados, sem silêncio longo no começo.
3. Escreva o `instrumento.json` no formato acima, registrando fonte, licença e URL — só licença livre verificável, porque o repositório é público.
4. No melódico, amostre a cada 2–4 semitons quando a fonte permitir, incluindo os graves e agudos reais do instrumento; se ele sustenta, defina `sustenta: true` e os pontos de loop dentro da duração de todas as notas.
5. No kit, marque `temNota` e `midiBase` nas peças afináveis (808, timbal, tons, congas) com a altura real medida da amostra.
6. Reabra o aplicativo: ele varre a pasta de instrumentos e carrega o catálogo novo sem precisar recompilar.

## Fontes principais

- VCSL — Versilian Community Sample Library (Sam Gossner/Versilian Studios e contribuidores), CC0 1.0: https://github.com/sgossner/VCSL e https://versilian-studios.com/vcsl/
- VSCO 2 Community Edition, CC0 1.0: https://github.com/sgossner/VSCO-2-CE
- FreePats, bancos CC0 1.0 (verificado banco a banco): https://freepats.zenvoid.org/
- TR-808 de Michael Fischer (Technopolis, 1994), via TidalCycles, CC0 1.0: https://github.com/tidalcycles/sounds-tr808-fischer
- Virtuosity Drums/Percussion (Versilian Studios/Karoryfer; bateria de Austin McMahon), CC0 1.0: https://github.com/sfzinstruments/virtuosity_drums
- LMMS assets, CC0 1.0: https://github.com/LMMS/assets
- Karoryfer Samples (Growlybass, Pastabass, Swagbass, Fashionbass), CC0 1.0: https://github.com/sfzinstruments
- D. Smolken, contrabaixo Otto Rubner 1958 (arco e pizzicato), CC0 1.0: https://github.com/sfzinstruments/dsmolken.double-bass
- Greg Sullivan E-Pianos, CC BY 3.0: https://github.com/sfzinstruments/GregSullivan.E-Pianos
- epic-choir/VocalSet, CC BY 4.0: https://github.com/thepok/epic-choir

