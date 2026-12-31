# Criar Música — Beat

Aplicativo de beat para Windows (C++ nativo/Win32, interface em
português brasileiro, navegável por TAB e legível pelo NVDA: cada
controle na sua própria linha, ações em botões de verdade, seleção em
caixas de seleção e escolha em caixas de combinação; os anúncios vão
para a linha de status acessível, lida na voz do NVDA — o aplicativo
não tem TTS próprio).

O aplicativo abre **vazio**, sem exemplo de batida: aperte
**Adicionar instrumento**, escolha categoria (Melódico ou Bateria) e o
instrumento ou variação, confirme e depois adicione notas (melódico)
ou batidas (bateria) dentro do instrumento. Dá para ter várias notas
no mesmo instrumento.

A abertura é **rápida mesmo com o catálogo grande** (mais de cem
instrumentos): na abertura o aplicativo lê só a lista
(`instrumento.json` de cada instrumento, de fábrica e do seu
computador) — nenhum WAV entra na memória. Os sons de um instrumento
carregam **quando ele é usado**: ao adicionar ao projeto, na prévia
da nota/peça, ao tocar (inclusive contínuo) e ao exportar, sempre
antes de soar, sem buraco no áudio. Adicionar e prévia carregam sem
travar a interface; se o primeiro carregamento demorar, o status
anuncia **"Carregando instrumento..."** e depois que ficou pronto
(voz do NVDA, sem TTS próprio). Depois de carregado, o instrumento
fica em cache na memória: prévia e o tocar continuamente não relêem
o disco. O cache tem teto e descarta o instrumento menos usado
recentemente **fora do projeto** — instrumento em uso no projeto
nunca é descartado durante reprodução/exportação. WAV ausente ou
corrompido avisa no status e aquela nota/peça toca com som de
reserva, sem travar os outros instrumentos.

Todos os tempos são **milissegundos puros**: começa em ms, duração em
ms, repetições (quantas vezes) e intervalo entre repetições em ms.
Não há BPM nem grade neste aplicativo (o segundo app, de vocais com
BPM, fica em `apps/vocais-bpm/` e ainda não foi construído).

## Duração total do projeto

Não há um campo pra definir o tamanho do beat: o tamanho é o
**último som que termina**. Logo abaixo do status, em linha própria,
o aplicativo mostra sempre a duração total e onde o projeto
termina, nos dois formatos, numa linha só: **"Duração total do
projeto: termina em 1,7 segundos, que é igual a 1700
milissegundos"** — assim dá pra identificar onde encaixar os outros
instrumentos sem encaixar por cima. Os segundos vão com vírgula
decimal e até 3 casas quando precisar, sem zero inútil no fim
(500 ms é "0,5 segundos", 12000 ms é "12 segundos", 1 ms é "0,001
segundos"). A linha atualiza a cada alteração (adicionar/remover
nota ou batida, mudar começo, duração, repetições ou intervalo,
negativos incluídos). Projeto vazio mostra a mesma linha com
"termina em 0 segundos, que é igual a 0 milissegundos" e a
explicação de que o tamanho é definido pelo último som que
termina.

Cada instrumento também tem, em linha própria logo no começo dele,
o seu próprio fim no mesmo formato — ex.: **"Piano 1: termina em
1,7 segundos, que é igual a 1700 milissegundos"** — atualizando a
cada alteração dele.
Instrumento ainda sem nota ou batida termina em 0 segundos, que é
igual a 0 milissegundos.

A conta é o maior fim entre todos os eventos: começo +
(repetições − 1) × intervalo + duração. Ex.: nota começando em
1000 ms, repetindo 4 vezes a cada 500 ms, com duração de 300 ms,
termina em 1000 + 3×500 + 300 = 2800 ms; se nenhum outro som passa
disso, a duração total é 2800 ms — e é o maior fim entre os
instrumentos.

Esse número é **onde a música termina**: o maior fim entre todos os
eventos. Ele não é um ciclo único mandando em todo mundo. No
**Tocar continuamente**, **cada nota e cada batida tem sua própria
volta, no seu próprio tempo** — uma nunca pausa, corta nem encolhe
a outra. Exemplo: uma batida de 10000 ms, outra de 8000 ms e outra
de 16000 ms. A de 8000 repete a cada 8000, a de 10000 repete a cada
10000 e a de 16000 repete a cada 16000, cada uma independente. A
duração total mostrada é 16000 ms, porque é onde a música termina
(o maior fim). **Exportar** grava o projeto inteiro alinhado até
esse fim, mais uma cauda de 250 ms depois pra cauda do som
respirar. Casos de borda:

- **Repetições 0 ou negativas** (sem parar): repete sem parar no
  tempo do próprio evento — a volta dele é o intervalo (intervalo
  zero ou negativo usa passo mínimo de 10 ms). Na duração total,
  ele conta pelo fim da primeira volta (começo + duração).
- **Começo negativo**: a volta dele continua sendo a dele; na
  duração total conta a própria duração, pra música não terminar
  antes do som dele acabar.
- **Intervalo negativo**: as repetições andam pra trás, então o fim
  é o da primeira; não alonga o total.
- **Duração negativa**: conta pelo valor absoluto.
- Valor absurdo que bate no teto interno (600000 ms): o exibido é o
  teto e o status avisa; o valor digitado continua intacto. O
  contínuo é gerado em pedaços de 250 ms, então valor enorme
  (90000 ms e além) nunca fecha nem trava o aplicativo.

Anúncio no NVDA: as linhas de duração e de fim de cada instrumento
mudam a cada alteração, mas o status **não tagarela a cada tecla**.
Ele anuncia a nova duração, no mesmo formato ("termina em X
segundos, que é igual a Y milissegundos"), quando você sai do campo
numérico que estava editando (se ela mudou
desde o último anúncio), ao terminar de arrastar um deslizador e nas
mudanças estruturais (adicionar/remover nota, batida ou instrumento,
abrir projeto, limpar, apertar Tocar). A qualquer momento dá pra
voltar na linha de duração e ler o número atual.

## Controles

Há dois tipos de deslizador, e eles não se misturam:

- **Valores numéricos sem limite** — **repetições** (número de
  vezes), **começa em ms**, **duração em ms**, **intervalo entre
  repetições em ms** e **volume**: o deslizador **não tem teto nem
  piso**, sobe e desce à vontade com as setas, inclusive pra
  negativos. Cada um tem, em linha própria ao lado, um **campo de
  edição com o valor exato**, sincronizado nos dois sentidos: mexer
  no deslizador atualiza o campo; digitar no campo move o
  deslizador. Digitar um valor além da faixa atual do deslizador
  **expande a faixa** em vez de cortar o número — nada é corrigido
  em silêncio, e o projeto salva o valor exato. Na primeira vez que
  a faixa de um deslizador expande, o status avisa.
- **Nota** (melódico) e peça com nota (**timbal e 808**): o
  deslizador de nota é a **escolha da nota, do grave ao agudo dentro
  da extensão do instrumento** — no melódico, da nota amostrada mais
  grave à mais aguda do manifesto; no timbal/808, da extensão da
  peça (declarada no manifesto ou a nota base ± duas oitavas). Não
  sobe infinitamente além do instrumento. Cada passo de um em um tem
  **prévia audível**, pra escolher pelo ouvido. O campo ao lado, em
  linha própria, mostra o **nome da nota em português com a oitava**
  (dó, dó sustenido, ré, ré sustenido, mi, fá, fá sustenido, sol,
  sol sustenido, lá, lá sustenido, si — ex.: `dó sustenido 4`) pro
  NVDA ler, sincronizado com o deslizador; também aceita digitar o
  nome (`sol 2`, `ré bemol 4`) ou o número MIDI (`61`), dentro da
  extensão — fora dela, o status explica qual é a extensão e mantém
  a nota atual. Peça sem nota (bumbo, caixa, hi-hat) não tem
  deslizador de nota.
- **Repetições** é quantas vezes a nota/batida toca, personalizável
  em cada nota e em cada batida, com deslizador sem limite e campo
  ao lado: **1 toca uma única vez**, 4 toca quatro vezes com o
  intervalo definido entre elas, 0 ou negativo repete sem parar no
  tempo da própria nota ou batida. Não há caixa separada pra isso —
  quem manda é o número.
- Cada instrumento tem caixa **Tocar este instrumento**, volume
  (deslizador sem limite + campo, acima de 100 vale e negativo
  inverte a fase) e botões de remover instrumento/nota/batida.
- Caixa de combinação **Quais instrumentos tocar**: tocar tudo,
  somente os selecionados ou somente um instrumento específico (as
  opções acompanham os instrumentos do projeto). Isso só vale para
  ouvir dentro do aplicativo.
- **Tocar** e **Parar**. Caixa **Tocar continuamente**: marcada,
  toca respeitando a seleção, com **cada nota e cada batida na sua
  volta independente** (uma nunca pausa a outra), e cada alteração
  (adicionar, remover, mudar nota, ms, duração, repetições,
  intervalo, volume ou peça) vale imediatamente, sem voltar no
  player. Desmarcar para; o botão Parar também para e desmarca a
  caixa. O status anuncia tocando continuamente/parado.
- **Exportar**: grava **sempre o projeto inteiro**, todos os
  instrumentos alinhados, em MP3 (padrão) ou WAV — a seleção de
  audição e as caixas "Tocar este instrumento" não limitam a
  exportação.
- **Salvar projeto** / **Abrir projeto** em JSON, incluindo valores
  negativos, repetições personalizadas, seleções e volumes. Projeto
  antigo que ainda tenha o campo da antiga caixa removida abre sem
  erro: se ela vinha marcada, as repetições efetivas viram 1 ao
  carregar.
- **Adicionar instrumento do meu computador**: importa um pack
  próprio (ex.: arrochadeira comprada) só pra esta máquina — ver a
  seção abaixo.
- **Abrir pasta de logs**: abre a pasta `log` ao lado do
  aplicativo, onde fica o arquivo de log (ver a seção Log abaixo).
- Um aperto de seta anda **exatamente um passo** em qualquer
  deslizador (um semitom no de nota), com uma prévia só — inclusive
  com o Tocar continuamente ligado. **Mudou a nota, a nota antiga
  para e só a nova toca**, independente da duração estar alta: a
  troca é troca, não camada — nada de nota antiga e nova soando
  juntas. O mesmo vale pra **qualquer valor**: alterar começo,
  duração ou intervalo em milissegundos, repetições ou volume com o
  contínuo ligado vale **imediatamente** no que você ouve — o som
  antigo é cortado e o novo entra na hora, sem ficar no tempo
  antigo e sem parar a reprodução. Mexer em qualquer controle com
  o contínuo marcado **nunca para a reprodução**: só desmarcar a
  caixa ou apertar Parar. Se um erro de som interromper a
  reprodução, o
  aplicativo tenta reiniciar sozinho, e desmarcar e marcar de novo
  (ou apertar Tocar) sempre consegue reiniciar sem reabrir o
  aplicativo.

## Log

Na pasta `log`, ao lado do executável, fica o arquivo `log.log`.
**A cada abertura do aplicativo, o `log.log` é limpo e regravado
do zero**: tudo que acontecer naquela abertura fica registrado,
numa linha por evento com data e hora — abertura e fechamento,
instrumento/nota/batida adicionados e removidos, mudanças de nota
e de valores, ligar/desligar o Tocar continuamente, a **volta
independente de cada nota e batida** ao ligar o contínuo e a cada
alteração aplicada, tocar/parar, exportação, salvar/abrir projeto,
importação de instrumento e qualquer erro ou parada de
reprodução. Na próxima abertura ele é apagado e começa de novo: o
arquivo guarda só a sessão atual. **Se a sessão anterior terminou
sem fechamento normal** (crash, travamento, fechamento brusco),
antes de limpar o aplicativo salva a cópia dela em
`log/crash-anterior.log`, pra evidência não se perder na
reabertura — o `log.log` novo continua só com a sessão atual. Se
algo der errado, é só mandar esses arquivos. Um teto de segurança
de 5 MB dentro da sessão evita o arquivo estourar num loop de erro
(ao bater no teto, ele recomeça com um aviso). O log não guarda
dados pessoais: caminho de arquivo entra só pelo nome, sem a pasta
do usuário. O botão **Abrir pasta de logs**, no fim da janela,
abre essa pasta direto.

É log de depuração de verdade: cada linha é gravada e descarregada
em disco na hora. **Antes** de qualquer operação pesada ou
arriscada (gerar o som do contínuo, tocar, exportar, carregar
instrumento, importar), o log registra o que vai acontecer **com
os números dela** — valores dos eventos, duração total,
ocorrências e tamanho estimado da renderização. Uma **vigia**
acompanha a operação: se ela passar de 3 segundos sem terminar, o
log registra que ela travou, com o que estava fazendo, e repete o
aviso a cada 5 segundos enquanto durar. Se o aplicativo crashar
em qualquer thread (não só a principal), o tratador de exceção
grava no fim do `log.log` o código da exceção, onde aconteceu, a
thread e a operação que estava em andamento, além de um minidump
em `log/crash.dmp` — o arquivo mostra exatamente onde foi, nunca
termina seco sem explicação.

## Valores negativos e zero (o limite é você)

Nenhum campo numérico é corrigido nem travado no zero; o valor
digitado fica como está. O comportamento audível é:

- **Começa em ms negativo**: a volta da nota/batida continua sendo
  a dela, independente; na duração total conta a própria duração.
- **Intervalo zero**: as repetições caem todas no mesmo ponto e
  somam.
- **Intervalo negativo**: cada repetição anda para trás a partir do
  começo, na volta da própria batida — é o ta-ta-ta preso (ex.: timbal de
  forró repetindo rápido com intervalo curto, devagar com intervalo
  longo; negativo prende andando para trás).
- **Repetições zero ou negativa**: repete sem parar no tempo da
  própria nota ou batida, com passo igual ao intervalo (intervalo
  zero ou negativo usa passo mínimo de 10 ms). Pra tocar uma única
  vez, põe repetições = 1.
- **Duração negativa**: toca o sample ao contrário pela duração
  absoluta. Duração zero toca o mínimo de 1 ms (clique curtíssimo).
- **Volume negativo**: ganho invertido em fase pelo valor absoluto;
  acima de 100 também vale (a mixagem é normalizada no fim para não
  estourar, sem mudar o valor digitado).
- A nota é a exceção: ela fica **dentro da extensão do
  instrumento** (ver Controles). Dentro dela, as notas entre as
  amostradas são geradas por pitch-shift a partir da amostrada mais
  próxima. Projeto antigo com nota fora da extensão abre com o valor
  exato preservado; dá pra voltar com as setas pra dentro dela.

Só existem tetos internos de engenharia na renderização (duração
total de 600000 ms, orçamento de trabalho por pedaço do contínuo e
200000 eventos expandidos) para um valor absurdo não
travar o aplicativo; quando um teto é atingido, o status avisa e o
valor digitado continua intacto.

## Instrumentos

Os instrumentos são lidos em tempo de execução da pasta
`instrumentos/` ao lado do executável (no zip) ou na raiz do
repositório (desenvolvimento). Instrumento novo é só uma pasta nova
com `instrumento.json` e os WAVs — sem recompilar. Formatos:

- Melódico: `categoria: "melodico"`, `sustenta` (piano decai sozinho;
  órgão, pad e cordas sustentam enquanto a nota dura, usando
  `loopInicioMs`/`loopFimMs` do manifesto) e
  `notas: [{midi, arquivo}]`.
- Bateria: `categoria: "bateria"` e
  `pecas: [{id, nome, arquivo, temNota, notaMidiPadrao}]`, com os
  arquivos em `pecas/*.wav` (`midiBase` também é aceito como apelido
  de `notaMidiPadrao`). Só peças com `temNota` (timbal-grave, timbal,
  timbal-agudo e 808) têm deslizador de nota, começando na nota
  padrão da peça. A extensão
  desse deslizador pode ser declarada na peça com
  `notaMinima`/`notaMaxima` (número MIDI); sem declaração, vale a
  nota base ± duas oitavas por pitch-shift. No melódico, a extensão
  é da nota amostrada mais grave à mais aguda da lista `notas`
  (instrumento de uma nota só: ± duas oitavas).

Se a pasta faltar ou um sample não carregar, entra uma síntese de
reserva para nunca ficar mudo, e o status mostra quantos instrumentos
foram encontrados (e quantos são do seu computador). Manifesto
apontando pra WAV inexistente lista o instrumento sem erro na
abertura; o aviso só aparece quando ele for usado.

Os créditos e licenças dos samples (inclusive os CC-BY obrigatórios:
pianos elétricos de **Greg Sullivan** — Wurlitzer/CP80/Pianet — e o
coro **epic-choir/VocalSet**) estão no `INSTRUMENTOS.md` da raiz do
repositório, que vai dentro do zip ao lado do executável, e a seção
de créditos do `LEIA-ME.txt` do zip aponta pra ele.

## Instrumento do meu computador (pack próprio)

Comprando um pack (por exemplo, de arrochadeira), dá pra colocar
dentro do aplicativo — **só no seu computador**. Pack comprado tem
licença de uso pessoal: ele **não pode** ir pro repositório público
nem pro zip distribuído, porque redistribuir os arquivos derruba o
repositório e viola a licença. Por isso a importação é local:

1. Aperte **Adicionar instrumento do meu computador** (botão de
   verdade, na sua própria linha, logo depois de Adicionar
   instrumento).
2. **Nome do instrumento do meu computador**: digite o nome, por
   exemplo `Arrochadeira`.
3. **Categoria do instrumento do meu computador**: Melódico ou
   Bateria (kit), na caixa de combinação.
4. **Nota base**, em número MIDI: no melódico, vale pros arquivos
   sem nota no nome (padrão 60, dó 4); na bateria, é a nota padrão
   das peças com nota, timbal e 808 (padrão 36, dó 2). Arquivo com
   nota no nome é detectado sozinho e vale mais que o campo:
   `Piano_C4.wav`, `F#3.wav`, `Db4.wav`, `Do5.wav`, `Dó5.wav`,
   `sol-sustenido2.wav`, `re-bemol3.wav`, `808_C2.wav`. Nome sem
   padrão (`kick2.wav`, `faixa1.wav`, `808.wav`) não vira nota.
5. **Escolher arquivos WAV do meu computador** (diálogo do Windows,
   pode selecionar vários) ou **Escolher uma pasta com arquivos
   WAV** (pega os WAV da pasta e das subpastas). O status anuncia
   quantos arquivos foram escolhidos/encontrados.
6. **Confirmar adicionar instrumento do meu computador**. Os WAVs
   são **copiados** pra `instrumentos-locais/<id>/` ao lado do
   executável (`notas/` no melódico, `pecas/` na bateria), com um
   `instrumento.json` gerado no mesmo formato dos de fábrica. O
   status anuncia o que foi registrado, quantas notas foram
   detectadas do nome (melódico) ou quantas peças com nota foram
   detectadas (bateria: timbal, 808 e tom pelo nome do arquivo; o
   nome de cada peça vem do nome do arquivo, ex.: `Timbal_Arrocha.wav`
   vira a peça "Timbal Arrocha"), além de avisos (arquivo que não é
   WAV legível é pulado).

Depois de confirmar, o foco volta pro botão **Adicionar
instrumento**, já com a categoria e o instrumento novo selecionados:
ele aparece na mesma caixa de combinação dos de fábrica, com o
sufixo **(meu computador)** no nome — por exemplo, `Arrochadeira
(meu computador)` — e funciona igual em tocar, Tocar continuamente,
exportar MP3/WAV e salvar/abrir projeto.

Onde ficam os arquivos e o formato gerado:

```text
CriarMusicaBeat/
  CriarMusicaBeat.exe
  lame.exe
  instrumentos/                 <- de fábrica, vai no zip
  instrumentos-locais/          <- só desta máquina, NUNCA no zip
    local-arrochadeira/
      instrumento.json
      pecas/Timbal_Arrocha.wav
      pecas/808_Arrocha.wav
```

```json
{
  "id": "local-arrochadeira",
  "nome": "Arrochadeira",
  "categoria": "bateria",
  "tipo": "local-bateria",
  "local": true,
  "origem": "meu computador",
  "pecas": [
    {"id": "timbal-arrocha", "nome": "Timbal Arrocha",
     "arquivo": "pecas/Timbal_Arrocha.wav",
     "temNota": true, "notaMidiPadrao": 36}
  ]
}
```

No melódico, o manifesto traz `"sustenta": false` e
`"notas": [{"midi": 60, "arquivo": "notas/Piano_C4.wav"}]`; as outras
notas são geradas por pitch-shift a partir da nota de cada arquivo.

Regras que protegem o pack e o repositório:

- A pasta `instrumentos-locais/` está no `.gitignore` (em qualquer
  nível da árvore) e o workflow do Actions **falha** se ela aparecer
  no zip: só `instrumentos/` de fábrica é distribuída.
- O aplicativo lê os manifestos de `instrumentos-locais/` na
  abertura junto com `instrumentos/` (instrumento local também é
  preguiçoso: os WAVs só carregam ao usar); se a pasta não existir,
  nada quebra.
- Nome repetido não sobrescreve: o segundo registro ganha id com
  sufixo `-2`, `-3`...
- Projeto salvo que usa instrumento do computador, aberto numa
  máquina sem ele: o status avisa quais estão ausentes, o projeto
  abre sem crashar e esses instrumentos tocam com som de reserva
  até o pack ser adicionado de novo **com o mesmo nome** (aí o id
  casa e o som de verdade volta).
- Apagar a pasta `instrumentos-locais/<id>/` remove o instrumento
  local na próxima abertura. Os arquivos originais do pack, de onde
  você escolheu, não são alterados: o aplicativo trabalha com a
  cópia.

## MP3 e licença

O MP3 é gerado pelo `lame.exe` que acompanha o zip, ao lado do
executável: é o codificador **LAME 3.100** oficial, compilado no CI a
partir do fonte com SHA-256 pinado e distribuído sob a licença
**LGPL** (texto em `licencas/LICENCA-LAME.txt` dentro do zip; fonte:
https://downloads.sourceforge.net/project/lame/lame/3.100/lame-3.100.tar.gz).
O aplicativo renderiza o projeto inteiro em WAV temporário e chama o
`lame.exe -b 192`. Sem o `lame.exe` ao lado, a exportação em MP3
avisa no status e o WAV continua funcionando.

## Build e CI

O workflow `.github/workflows/build.yml` compila no Windows com MSVC
(runtime estático), roda os testes do núcleo (`apps/beat/tests/`,
também compiláveis no Linux com g++/CMake), compila o LAME estático,
monta o zip com pasta única `CriarMusicaBeat/` na raiz contendo
executável + `lame.exe` + `LEIA-ME.txt` (com a seção de créditos dos
instrumentos) + `INSTRUMENTOS.md` + `licencas/` +
`instrumentos/` completa (o build falha se a pasta estiver ausente,
sem manifestos ou sem o `INSTRUMENTOS.md`; `instrumentos-locais/`
nunca entra — o build falha se ela aparecer no zip — e um passo
confere a listagem do zip e os créditos CC-BY no `LEIA-ME.txt`),
valida a
exportação MP3 pelo CLI do próprio executável
(`--listar-instrumentos` e `--exportar-teste-interno`, que usa um
projeto interno de teste que nunca aparece na interface) e sobe o
artifact; em tag `v*`, cria a Release com o zip.

O núcleo de agendamento/renderização (`src/beat_core.h/.cpp`) é
separado da interface Win32 (`src/main.cpp`) e testável no Linux:

```sh
cmake -S . -B build
cmake --build build
./build/beat_tests
```
