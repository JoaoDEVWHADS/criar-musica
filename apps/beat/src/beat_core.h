// Criar Música — Beat: núcleo portátil (sem Win32).
// Modelo do projeto, catálogo de instrumentos, leitura/escrita de
// WAV e JSON próprios e renderização da mixagem em 44,1 kHz.
// Todos os tempos são milissegundos diretos: começa em ms,
// duração em ms, intervalo entre repetições em ms.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace beat {

constexpr int kSampleRate = 44100;

// ------------------------------------------------------------------
// JSON mínimo (parser e serializador próprios, sem dependência).
// ------------------------------------------------------------------
struct Json {
    enum class Tipo { Nulo, Booleano, Numero, Texto, Lista, Objeto };

    Tipo tipo = Tipo::Nulo;
    bool booleano = false;
    double numero = 0.0;
    std::string texto;
    std::vector<Json> lista;
    std::vector<std::pair<std::string, Json>> objeto;

    static Json deBool(bool valor);
    static Json deNumero(double valor);
    static Json deTexto(const std::string& valor);
    static Json deLista();
    static Json deObjeto();

    const Json* campo(const std::string& chave) const;
    std::string textoDe(const std::string& chave, const std::string& padrao = "") const;
    int inteiroDe(const std::string& chave, int padrao = 0) const;
    bool boolDe(const std::string& chave, bool padrao = false) const;
    void definir(const std::string& chave, Json valor);
};

// Analisa texto JSON (UTF-8). Em erro, devolve false e preenche erro.
bool analisarJson(const std::string& texto, Json& saida, std::string& erro);
// Serializa com indentação de dois espaços.
std::string serializarJson(const Json& valor);

// ------------------------------------------------------------------
// Áudio: amostras intercaladas em float (-1..1).
// ------------------------------------------------------------------
struct Amostra {
    int taxa = kSampleRate;
    int canais = 1;
    std::vector<float> dados; // intercalados por canal

    std::size_t quadros() const {
        return canais > 0 ? dados.size() / static_cast<std::size_t>(canais) : 0;
    }
    bool vazia() const { return dados.empty(); }
};

// Lê WAV PCM de 16 bits (mono ou estéreo; também aceita float32).
bool lerWav(const std::string& caminho, Amostra& saida, std::string& erro);
// Escreve WAV PCM de 16 bits estéreo a partir de quadros intercalados.
bool escreverWav(const std::string& caminho, const std::vector<float>& estereo,
                 int taxa, std::string& erro);

// ------------------------------------------------------------------
// Catálogo de instrumentos (manifesto instrumento.json).
//
// Carregamento preguiçoso: na abertura só os manifestos são lidos
// (nome, categoria, notas/peças e os caminhos dos WAVs) — nenhum
// WAV entra na memória. O catálogo de fábrica tem mais de cem
// instrumentos e centenas de MB de WAV; carregar tudo na abertura
// passaria de 1 GB de RAM. Os WAVs de um instrumento só são lidos
// quando ele é usado (adicionado ao projeto, prévia, tocar,
// contínuo, exportar), via garantirInstrumentoCarregado /
// prepararInstrumentosDoProjeto / renderizar, e ficam em cache.
// Por isso os campos de cache são "mutable": o catálogo é
// logicamente constante (manifestos), só o cache de samples muda.
// ------------------------------------------------------------------
struct NotaAmostrada {
    int midi = 60;
    std::string arquivo;
    mutable Amostra amostra;
    mutable bool carregada = false;
    // Já tentou ler o WAV (com sucesso ou erro): não tenta de novo
    // a cada prévia/ciclo, pra arquivo faltando não travar nem
    // repetir aviso. Descarte do cache limpa isto (relê ao usar).
    mutable bool tentouCarregar = false;
    mutable std::string erroCarregamento;
};

struct Peca {
    std::string id;
    std::string nome;
    std::string arquivo;
    bool temNota = false;
    int midiBase = 36;
    // Extensão da nota da peça (timbal/808), quando o manifesto a
    // declara com "notaMinima"/"notaMaxima". Sem declaração, a
    // extensão é a nota base mais/menos duas oitavas (ver
    // extensaoNotaPeca).
    bool temExtensaoNota = false;
    int notaMinima = 0;
    int notaMaxima = 0;
    mutable Amostra amostra;
    mutable bool carregada = false;
    mutable bool tentouCarregar = false;
    mutable std::string erroCarregamento;
};

struct InstrumentoDef {
    std::string id;
    std::string nome;
    std::string categoria; // "melodico" ou "bateria"
    std::string tipo;      // ex.: "piano", "orgao", "pad", "sino", "corda", "kit"
    // true = instrumento do computador do João (pasta
    // instrumentos-locais/ ao lado do executável, importado de um
    // pack dele). Nunca vai pro repositório público nem pro zip:
    // pack comprado é de uso pessoal, redistribuir derruba o repo.
    bool local = false;
    bool sustenta = false;
    int loopInicioMs = 0;
    int loopFimMs = 0;
    std::string pasta; // pasta do manifesto (para resolver arquivos)
    std::vector<NotaAmostrada> notas;
    std::vector<Peca> pecas;

    // Cache preguiçoso dos WAVs deste instrumento.
    mutable bool samplesTentados = false; // já leu (ou tentou) os WAVs
    mutable std::string erroSamples;      // resumo dos erros, se houve
    mutable unsigned long long ultimoUso = 0; // relógio do catálogo
    mutable std::size_t bytesEmCache = 0;     // float em RAM

    const Peca* pecaPorId(const std::string& id) const;
    // Quantas notas/peças têm arquivo no manifesto.
    int totalAmostras() const;
    // Quantas estão de fato em RAM agora.
    int amostrasEmCache() const;
};

// Teto do cache de samples em RAM (float). Instrumento em uso no
// projeto nunca é descartado, mesmo passando do teto; o teto só
// descarta o menos usado recentemente entre os fora do projeto.
constexpr std::size_t kLimiteCacheInstrumentosBytes =
    static_cast<std::size_t>(512) * 1024 * 1024;

struct Catalogo {
    std::vector<InstrumentoDef> instrumentos;
    std::size_t limiteCacheBytes = kLimiteCacheInstrumentosBytes;
    mutable unsigned long long relogioUso = 0;

    const InstrumentoDef* porId(const std::string& id) const;
    std::vector<const InstrumentoDef*> daCategoria(const std::string& categoria) const;
    std::size_t bytesEmCache() const;
    int instrumentosCarregados() const;
};

// Varre a pasta recursivamente procurando instrumento.json e lê SÓ
// os manifestos: nenhum WAV é aberto aqui, então a abertura é
// rápida e leve mesmo com o catálogo inteiro no disco. As caixas de
// categoria/instrumento e a contagem funcionam só com manifestos.
// Instrumento sem sample legível continua no catálogo: quando ele
// for usado, a leitura falha com aviso e entra a síntese de
// reserva, pra nunca ficar mudo. Avisos aqui são só de manifesto
// ilegível/sem id/repetido ou pasta ausente.
bool carregarCatalogo(const std::string& pastaInstrumentos, Catalogo& saida,
                      std::vector<std::string>& avisos);

// Catálogo completo da abertura: instrumentos de fábrica (pasta
// instrumentos/) mais os do computador do João (pasta
// instrumentos-locais/, ao lado do executável), só manifestos nos
// dois casos — instrumento local também é preguiçoso. Pasta local
// que não existe não é erro nem gera aviso: só não entra instrumento
// local. Os locais vêm marcados com local=true. Devolve false só se
// nenhuma das duas pastas existir.
bool carregarCatalogos(const std::string& pastaFabrica,
                       const std::string& pastaLocais, Catalogo& saida,
                       std::vector<std::string>& avisos);

// Nome como aparece nas caixas de combinação: instrumento local ganha
// o sufixo "(meu computador)", pra ficar claro no NVDA que ele é só
// desta máquina. De fábrica vai o nome puro.
std::string nomeExibicaoInstrumento(const InstrumentoDef& def);

// ------------------------------------------------------------------
// Carregamento preguiçoso dos WAVs (cache em RAM).
// Contrato de uso: uma carga/renderização por vez no mesmo
// catálogo — quem chama serializa (a interface carrega a prévia
// numa thread só e espera ela antes de tocar/exportar/recarregar
// o catálogo). Não rodar garantir/renderizar em paralelo.
// ------------------------------------------------------------------
struct ResultadoCargaInstrumento {
    bool encontrado = false;
    bool jaEstavaCarregado = false; // veio do cache, sem ler disco
    int amostrasCarregadas = 0;
    int amostrasComErro = 0;
    // Um aviso por WAV ausente/corrompido, pronto pro status. O
    // instrumento continua usável: o que faltou toca com a síntese
    // de reserva, sem impedir os outros instrumentos.
    std::vector<std::string> avisos;
};

// Lê os WAVs deste instrumento se ainda não foram lidos e deixa em
// cache; se já estavam, só marca o uso recente (não relê disco a
// cada prévia nem a cada ciclo do contínuo). Depois da carga,
// descarta do cache o instrumento menos usado recentemente que
// estiver fora de idsProtegidos (e fora deste), até caber no
// limite do catálogo. Instrumento com erro de leitura fica marcado
// como tentado: não relê nem repete aviso até ser descartado.
ResultadoCargaInstrumento garantirInstrumentoCarregado(
    const Catalogo& catalogo, const std::string& instrumentoId,
    const std::vector<std::string>& idsProtegidos = {});

// Descarta samples do cache (menos usado primeiro) até caber no
// limite, nunca descartando id protegido. Descartado relê do disco
// na próxima vez que for usado.
void limitarCacheInstrumentos(const Catalogo& catalogo,
                              const std::vector<std::string>& idsProtegidos);

// ------------------------------------------------------------------
// Instrumento do meu computador (pack próprio, ex.: arrochadeira
// comprada). Os WAVs escolhidos são COPIADOS pra
// instrumentos-locais/<id>/ (notas/ ou pecas/) ao lado do executável
// e ganha um instrumento.json no mesmo formato dos de fábrica, com
// "local": true e id começando com "local-". Essa pasta fica fora do
// git (.gitignore) e fora do zip do Actions: é só da máquina dele.
// ------------------------------------------------------------------
struct ResultadoRegistroLocal {
    std::string id;            // ex.: "local-arrochadeira"
    std::string nome;          // nome que ele deu
    std::string categoria;     // "melodico" ou "bateria"
    std::string pasta;         // instrumentos-locais/<id>
    std::string caminhoManifesto;
    int totalArquivos = 0;     // WAVs copiados
    int notasDetectadas = 0;   // melódico: nota lida do nome do arquivo
    int pecasComNota = 0;      // bateria: timbal/808/tom detectados
    // Frases prontas pra anunciar no status, ex.:
    // "Piano_C4.wav: nota dó 4 (número MIDI 60), detectada do nome".
    std::vector<std::string> detalhes;
};

// Detecta a nota no nome do arquivo, quando há padrão reconhecível:
// C4, F#3, Db4 (inglês) e Do4, Dó4, Sol sustenido 2,
// sol-sustenido2, re-bemol3 (português), além de midi60. dó 4 = 60.
// Sem padrão (808.wav, kick2.wav, faixa1.wav), devolve false.
bool detectarNotaNoNomeArquivo(const std::string& nomeArquivo, int& midi);

// Registra o instrumento local: copia os WAVs, gera o manifesto.
// Melódico: cada WAV vira uma nota; a nota vem do nome do arquivo
// quando detectável, senão vale notaBaseMidi pra todos (o
// pitch-shift parte dela). Bateria: cada WAV vira uma peça com nome
// vindo do arquivo; timbal, 808 e tom detectados pelo nome ganham
// temNota, com nota padrão detectada do nome ou notaBaseMidi.
// Arquivo que não é WAV legível é pulado com aviso; se nenhum
// aproveitar, devolve false sem deixar pasta pela metade. Nome
// repetido ganha id com sufixo -2, -3... (nunca sobrescreve).
bool registrarInstrumentoLocal(const std::string& pastaInstrumentosLocais,
                               const std::string& nome,
                               const std::string& categoria,
                               const std::vector<std::string>& arquivosWav,
                               int notaBaseMidi,
                               ResultadoRegistroLocal& resultado,
                               std::string& erro,
                               std::vector<std::string>& avisos);

// ------------------------------------------------------------------
// Modelo do projeto.
// ------------------------------------------------------------------
struct Evento {
    std::string pecaId;   // só bateria; vazio em nota melódica
    int midi = 60;        // nota (melódico ou peça com nota)
    int inicioMs = 0;
    int duracaoMs = 500;
    // Quantas vezes a nota/batida toca, personalizável por evento:
    // 1 toca uma única vez; 0 ou negativo repete sem parar no
    // tempo do próprio evento (ver semântica abaixo).
    int repeticoes = 1;
    int intervaloMs = 0;  // distância entre o início de cada repetição
};

struct InstrumentoProjeto {
    std::string instrumentoId;
    std::string nome;
    std::string categoria; // "melodico" ou "bateria"
    bool tocar = true;     // caixa "Tocar este instrumento"
    // Porcentagem sem teto e sem piso: acima de 100 vale, negativo
    // é ganho invertido em fase (a mixagem normaliza no fim).
    int volume = 80;
    std::vector<Evento> eventos;
};

enum class ModoSelecao {
    Tudo,               // tocar todos os instrumentos
    SomenteSelecionados,// só os com "Tocar este instrumento" marcado
    SomenteUm,          // só o instrumento de indiceSomente
};

struct Projeto {
    std::vector<InstrumentoProjeto> instrumentos;
    ModoSelecao modo = ModoSelecao::Tudo;
    int indiceSomente = -1;
    bool tocarContinuamente = false;
};

// ------------------------------------------------------------------
// Deslizador numérico sem limite (repetições, começo/duração/
// intervalo em ms, volume). O controle do Windows tem faixa finita,
// então a faixa é dinâmica: ela expande antes de o valor encostar
// na ponta, e expande pra incluir um valor digitado além dela — o
// valor exato nunca é cortado nem corrigido, quem anda é a faixa.
// O deslizador de NOTA não usa isto: nota é escolha dentro da
// extensão do instrumento (ver extensaoNotas/extensaoNotaPeca).
// ------------------------------------------------------------------
struct FaixaDeslizante {
    int minimo = 0;
    int maximo = 0;
};

// Faixa inicial a partir da faixa de referência do controle, já
// expandida se o valor atual (digitado ou vindo do JSON) estiver
// fora dela ou encostado numa ponta: o valor nasce dentro, com
// margem pra continuar subindo/descendo com as setas.
FaixaDeslizante faixaDeslizanteParaValor(int minimoReferencia,
                                        int maximoReferencia, int valor,
                                        int margem, int passoExpansao);

// Expande a faixa se o valor estiver fora dela ou a menos de
// "margem" de uma ponta: a ponta anda "passoExpansao" (ou até
// valor+margem, se o valor digitado foi mais longe). Devolve true
// se a faixa mudou. Chamando isto a cada passo do deslizador, ele
// nunca bate numa parede: a ponta sempre foge antes. Só para de
// expandir no limite de representação do inteiro de 32 bits, que é
// também o limite do valor guardado no projeto.
bool expandirFaixaDeslizante(FaixaDeslizante& faixa, int valor, int margem,
                             int passoExpansao);

// Um aperto de seta anda exatamente um passo. Se a posição nova do
// deslizador estiver mais longe que "passoMaximo" do valor anterior
// (repetição de tecla enfileirada enquanto a interface estava
// ocupada re-renderizando o ciclo do Tocar continuamente, por
// exemplo), o valor aceito é o anterior mais um passo na direção do
// movimento — nunca duas notas de uma vez. passoMaximo é o passo da
// tecla: 1 pras setas (um semitom no deslizador de nota), o passo de
// página pra PageUp/PageDown.
int limitarPassoDeslizador(int valorAnterior, int valorNovo,
                           int passoMaximo);

// true quando a mensagem de tecla é uma REPETIÇÃO automática (tecla
// segurada, bit 30 do lParam do WM_KEYDOWN ligado) de uma tecla de
// passo do deslizador: setas (VK_LEFT 0x25, VK_UP 0x26, VK_RIGHT
// 0x27, VK_DOWN 0x28) e PageUp/PageDown (VK_PRIOR 0x21, VK_NEXT
// 0x22). A interface descarta essas repetições quando elas ficaram
// enfileiradas durante uma travada, pra um aperto não virar dois
// passos quando a interface destrava. O primeiro aperto (bit 30
// desligado) nunca é descartado.
bool ehRepeticaoDeTeclaDePasso(unsigned int teclaVirtual,
                               long long lParamTecla);

// Tetos internos de engenharia (não são limite de controle: o valor
// digitado nunca é mudado; só a renderização para de expandir além
// disto pra um valor absurdo não travar o aplicativo).
constexpr int kMaxCicloMs = 600000;
constexpr int kMaxEventosExpandidos = 200000;

// Valores negativos são aceitos em todos os campos, sem clamp.
// Semântica audível (cada batida/nota tem sua volta independente):
// - no Tocar continuamente cada evento repete na SUA volta, no seu
//   próprio tempo: uma batida nunca pausa, corta nem encolhe a
//   outra. A volta de um evento finito é o fim da sequência dele
//   (começo + (repetições-1) × intervalo + duração); a de um evento
//   sem parar (repetições 0/negativas) é o passo dele (intervalo,
//   com passo mínimo de 10 ms se o intervalo for zero);
// - começa em ms negativo: na exportação/tocar uma vez enrola pro
//   fim do projeto; no contínuo, a fase da volta dele é essa;
// - intervalo zero: repetições todas no mesmo ponto, somando;
// - intervalo negativo: cada repetição antes da anterior (o
//   ta-ta-ta preso), na volta do próprio evento;
// - duração negativa: toca o sample ao contrário pela duração
//   absoluta;
// - volume negativo: ganho invertido em fase pelo valor absoluto.
// A duração total do projeto continua sendo onde a música termina:
// o maior fim entre os eventos. Exportar grava até esse fim.

// Inícios (ms) de cada repetição do evento, já expandidos (brutos,
// podem ser negativos).
std::vector<int> iniciosDoEvento(const Evento& evento);
// Duração total do projeto em ms (0 se vazio), já com o teto
// interno aplicado: onde a música termina, o maior fim entre os
// eventos (começo + (repetições-1) × intervalo + duração; evento
// sem parar conta o fim da primeira volta dele, começo + duração).
// É o número exibido na interface e até onde a exportação grava
// (mais uma cauda de 250 ms). NÃO é um ciclo único do contínuo:
// no Tocar continuamente cada evento tem sua volta independente.
int duracaoProjetoMs(const Projeto& projeto);
// Compatibilidade: não existe mais ciclo padrão de 8000 ms (cada
// evento tem sua volta); devolve sempre false.
bool duracaoEhCicloPadrao(const Projeto& projeto);
// true quando o fim calculado passou do teto interno e a duração
// exibida é o teto, não o valor bruto que os campos somariam.
bool duracaoAtingiuTeto(const Projeto& projeto);

// Segundos a partir de milissegundos, em pt-BR e sem mentir: vírgula
// decimal, até 3 casas quando precisar e sem zero inútil no fim.
// 1700 -> "1,7", 500 -> "0,5", 12000 -> "12", 1 -> "0,001",
// 0 -> "0". Negativo mantém o sinal (-1700 -> "-1,7").
std::string formatarSegundosMs(long long milissegundos);
// Frase do fim no formato pedido, sem ponto final:
// "termina em 1,7 segundos, que é igual a 1700 milissegundos".
// Só o 1 exato vai no singular ("1 segundo", "1 milissegundo").
std::string fraseTerminaEmMs(long long milissegundos);
// Fim do último som deste instrumento, em ms: o maior fim entre os
// eventos dele (evento sem parar conta começo + duração). É onde
// ele termina pra encaixar os outros sem encaixar por cima.
// Instrumento sem nota/batida (ou índice fora do projeto) termina
// em 0.
int fimInstrumentoMs(const Projeto& projeto, std::size_t indice);
// Frase do fim do instrumento, pronta pra linha própria dentro
// dele: fraseTerminaEmMs do fim, com a explicação curta quando não
// há nota/batida, quando há repetição sem parar ou quando um valor
// absurdo bateu no teto interno.
std::string fraseFimInstrumento(const Projeto& projeto, std::size_t indice);
// Frase curta da duração total, pro anúncio no status:
// "Duração total do projeto: termina em 1,7 segundos, que é igual
// a 1700 milissegundos."
std::string fraseDuracaoTotalProjeto(const Projeto& projeto);
// Linha própria da duração total na interface: a frase curta mais
// a explicação de que o tamanho é definido pelo último som que
// termina (projeto vazio mostra 0 segundos / 0 milissegundos com
// essa explicação).
std::string textoLinhaDuracaoProjeto(const Projeto& projeto);
// Posições (ms) do evento dentro do projeto (exportação/tocar uma
// vez): finitas enroladas no total, sem parar repetindo até o fim.
std::vector<int> iniciosNoCiclo(const Evento& evento, int cicloMs);
// Quantos eventos expandidos a renderização geraria (para no teto+1).
int contagemEventosExpandidos(const Projeto& projeto, bool exportacaoInteira);
// true se algum teto interno seria atingido (pra interface avisar
// no status em vez de travar ou mudar o valor digitado).
bool projetoExcedeTeto(const Projeto& projeto, bool exportacaoInteira);
// O instrumento entra na audição dentro do app, conforme a seleção?
bool instrumentoAudivel(const Projeto& projeto, std::size_t indice);
// Nomes dos instrumentos do computador (id "local-...") que o
// projeto usa mas não estão no catálogo desta máquina. Pra interface
// avisar no status ao abrir o projeto: sem o pack presente, eles
// tocam com a síntese de reserva, sem crashar.
std::vector<std::string> instrumentosLocaisAusentes(const Projeto& projeto,
                                                    const Catalogo& catalogo);

// Ids (únicos) dos instrumentos do projeto que ainda não tiveram
// os WAVs lidos e que esta audição/exportação vai usar: com pelo
// menos uma nota/batida e, fora da exportação, audíveis na seleção
// atual. Pra interface anunciar "Carregando instrumento..." só
// quando há carga de verdade pela frente.
std::vector<std::string> instrumentosDoProjetoNaoCarregados(
    const Catalogo& catalogo, const Projeto& projeto,
    bool exportacaoInteira);

// Carrega (preguiçoso) os WAVs de todos os instrumentos que esta
// audição/exportação vai usar, antes de renderizar — sem buraco no
// áudio. Todos os instrumentos do projeto ficam protegidos do
// descarte de cache, mesmo os fora da seleção atual. Devolve os
// avisos de WAV ausente/corrompido (o som de reserva cobre).
std::vector<std::string> prepararInstrumentosDoProjeto(
    const Catalogo& catalogo, const Projeto& projeto,
    bool exportacaoInteira);

// ------------------------------------------------------------------
// Volta independente de cada evento (Tocar continuamente).
// ------------------------------------------------------------------
struct VoltaEvento {
    long long voltaMs = 1; // tamanho da volta deste evento
    bool semParar = false; // repetições 0/negativas
    long long passoMs = 0; // sem parar: distância entre repetições
};

// A volta deste evento no contínuo: finito repete a sequência dele
// a cada voltaMs (o fim da sequência); sem parar repete a cada
// passoMs (intervalo em valor absoluto, mínimo de 10 ms se zero),
// com a fase do começo dele. Nenhuma volta depende de outro evento.
VoltaEvento voltaDoEvento(const Evento& evento);
// Inícios (ms absolutos na linha do tempo do contínuo) das
// ocorrências deste evento cujo som cruza a janela
// [inicioJanelaMs, fimJanelaMs). Limitado por dentro: valor enorme
// nunca gera lista infinita (no máximo kMaxEventosExpandidos+1).
std::vector<long long> iniciosEventoNaJanela(const Evento& evento,
                                             long long inicioJanelaMs,
                                             long long fimJanelaMs);
// Estimativa do trabalho de renderizar uma janela do contínuo (ou
// o projeto inteiro, com janelaMs = duração total): ocorrências e
// quadros de som somados, já com os tetos internos. Pra registrar
// no log ANTES da operação pesada, com os números dela.
struct EstimativaRenderizacao {
    long long ocorrencias = 0;
    long long quadrosSomados = 0;
    bool atingiuTeto = false;
};
EstimativaRenderizacao estimarRenderizacao(const Projeto& projeto,
                                           long long janelaMs,
                                           bool exportacaoInteira);
// Renderiza só uma janela [inicioMs, inicioMs+duracaoJanelaMs) da
// linha do tempo, em estéreo intercalado a 44,1 kHz, com cada
// evento na sua volta independente (é o caminho do Tocar
// continuamente em fluxo, em pedaços: valor enorme nunca
// materializa um ciclo gigante de uma vez). Respeita a seleção de
// audição. Sem normalização de pico (fluxo não pode bombear o
// volume a cada pedaço); a conversão pra int16 limita no fim.
std::vector<float> renderizarJanela(const Projeto& projeto,
                                    const Catalogo& catalogo,
                                    long long inicioMs,
                                    long long duracaoJanelaMs,
                                    std::vector<std::string>* avisosCarga = nullptr);

// Renderiza a mixagem estéreo intercalada a 44,1 kHz. Antes de
// renderizar, carrega preguiçosamente os instrumentos necessários
// (prepararInstrumentosDoProjeto); avisos dessa carga vão para
// avisosCarga, quando o ponteiro é passado.
// exportacaoInteira = true: projeto inteiro, todos os instrumentos
// alinhados, ignorando a seleção de audição e as caixas "Tocar este
// instrumento" (respeita só o volume de cada um). É o caminho do
// botão Exportar.
// exportacaoInteira = false: respeita "Quais instrumentos tocar" e
// as caixas de seleção. É o caminho do botão Tocar.
std::vector<float> renderizar(const Projeto& projeto, const Catalogo& catalogo,
                              bool exportacaoInteira,
                              std::vector<std::string>* avisosCarga = nullptr);

// Fator de reamostragem pra levar uma nota amostrada a outra nota.
double fatorPitch(int midiAmostrado, int midiAlvo);
// Nome da nota em português, com a oitava, do jeito que o campo ao
// lado do deslizador de nota mostra pro NVDA ler: 60 -> "dó 4",
// 61 -> "dó sustenido 4", 63 -> "ré sustenido 4".
std::string nomeNota(int midi);
// Lê uma nota digitada no campo ao lado do deslizador: nome em
// português ("dó sustenido 4", "sol 2", "ré bemol 4", com ou sem
// acento), nome curto ("dó#4", "C#4", "Db4") ou número MIDI puro
// ("60"). Sem oitava não vale (é ambíguo): devolve false e não
// mexe em midi.
bool analisarNotaDigitada(const std::string& texto, int& midi);

// Extensão do deslizador de nota de um instrumento melódico: da
// nota amostrada mais grave à mais aguda do manifesto. Instrumento
// sem nota amostrada (síntese de reserva) usa dó 2 até dó 6
// (36..84); instrumento de uma nota só (pack local de um arquivo)
// usa essa nota mais/menos duas oitavas, geradas por pitch-shift.
FaixaDeslizante extensaoNotas(const InstrumentoDef& def);
// Extensão da nota de uma peça com nota (timbal/808): a declarada
// no manifesto ("notaMinima"/"notaMaxima"), ou a nota base
// mais/menos duas oitavas por pitch-shift.
FaixaDeslizante extensaoNotaPeca(const Peca& peca);
// Nota inicial de uma nota nova: a mais perto de "preferida" que
// caiba na extensão (a nota nova já nasce dentro do instrumento).
int notaInicialNaExtensao(const FaixaDeslizante& extensao, int preferida);

// Síntese de reserva (quando falta instrumento ou sample).
Amostra sintetizarMelodico(const std::string& tipo, int midi, int duracaoMs,
                           bool sustenta);
Amostra sintetizarPeca(const std::string& pecaId, int midi, int duracaoMs);

// Projeto interno de teste (só pros testes e pro CLI do CI, nunca aparece na interface): melodia de piano em Ré menor com o kit-trap
// (bumbo, caixa, hi-hat fechado/aberto e 808), tocável de imediato.
Projeto criarProjetoTesteInterno();

// Projeto em JSON (salvar/abrir).
Json projetoParaJson(const Projeto& projeto);
bool projetoDeJson(const Json& json, Projeto& saida, std::string& erro);
bool salvarProjeto(const std::string& caminho, const Projeto& projeto,
                   std::string& erro);
bool abrirProjeto(const std::string& caminho, Projeto& saida, std::string& erro);

} // namespace beat
