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
// ------------------------------------------------------------------
struct NotaAmostrada {
    int midi = 60;
    std::string arquivo;
    Amostra amostra;
    bool carregada = false;
};

struct Peca {
    std::string id;
    std::string nome;
    std::string arquivo;
    bool temNota = false;
    int midiBase = 36;
    Amostra amostra;
    bool carregada = false;
};

struct InstrumentoDef {
    std::string id;
    std::string nome;
    std::string categoria; // "melodico" ou "bateria"
    std::string tipo;      // ex.: "piano", "orgao", "pad", "sino", "corda", "kit"
    bool sustenta = false;
    int loopInicioMs = 0;
    int loopFimMs = 0;
    std::string pasta; // pasta do manifesto (para resolver arquivos)
    std::vector<NotaAmostrada> notas;
    std::vector<Peca> pecas;

    const Peca* pecaPorId(const std::string& id) const;
};

struct Catalogo {
    std::vector<InstrumentoDef> instrumentos;
    const InstrumentoDef* porId(const std::string& id) const;
    std::vector<const InstrumentoDef*> daCategoria(const std::string& categoria) const;
};

// Varre a pasta recursivamente procurando instrumento.json e carrega
// os WAVs citados. Instrumento sem sample continua no catálogo: na
// renderização entra a síntese de reserva, pra nunca ficar mudo.
// Avisos (arquivo faltando etc.) vão para "avisos", sem falhar tudo.
bool carregarCatalogo(const std::string& pastaInstrumentos, Catalogo& saida,
                      std::vector<std::string>& avisos);

// ------------------------------------------------------------------
// Modelo do projeto.
// ------------------------------------------------------------------
struct Evento {
    std::string pecaId;   // só bateria; vazio em nota melódica
    int midi = 60;        // nota (melódico ou peça com nota)
    int inicioMs = 0;
    int duracaoMs = 500;
    int repeticoes = 1;
    int intervaloMs = 0;  // distância entre o início de cada repetição
    bool tocarSoUmaVez = false; // marcada: ignora repetições/intervalo
};

struct InstrumentoProjeto {
    std::string instrumentoId;
    std::string nome;
    std::string categoria; // "melodico" ou "bateria"
    bool tocar = true;     // caixa "Tocar este instrumento"
    int volume = 80;       // 0..100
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

// Tetos internos de engenharia (não são limite de controle: o valor
// digitado nunca é mudado; só a renderização para de expandir além
// disto pra um valor absurdo não travar o aplicativo).
constexpr int kMaxCicloMs = 600000;
constexpr int kMaxEventosExpandidos = 200000;

// Valores negativos são aceitos em todos os campos, sem clamp.
// Semântica audível provisória:
// - começa em ms negativo: enrola pro fim do ciclo (módulo do ciclo);
// - intervalo zero: repetições todas no mesmo ponto, somando;
// - intervalo negativo: cada repetição antes da anterior, enrolando
//   no ciclo (o ta-ta-ta preso);
// - repetições zero ou negativa: repete sem parar até preencher o
//   ciclo inteiro (passo = intervalo; intervalo zero/negativo usa
//   passo mínimo de 10 ms; sem outro evento definindo o ciclo, o
//   ciclo padrão é 8000 ms);
// - duração negativa: toca o sample ao contrário pela duração
//   absoluta;
// - volume negativo: ganho invertido em fase pelo valor absoluto.

// Inícios (ms) de cada repetição do evento, já expandidos (brutos,
// podem ser negativos).
std::vector<int> iniciosDoEvento(const Evento& evento);
// Duração do ciclo do projeto em ms (0 se vazio), já com o teto
// interno aplicado.
int duracaoProjetoMs(const Projeto& projeto);
// Posições (ms) do evento dentro do ciclo, já enroladas.
std::vector<int> iniciosNoCiclo(const Evento& evento, int cicloMs);
// Quantos eventos expandidos a renderização geraria (para no teto+1).
int contagemEventosExpandidos(const Projeto& projeto, bool exportacaoInteira);
// true se algum teto interno seria atingido (pra interface avisar
// no status em vez de travar ou mudar o valor digitado).
bool projetoExcedeTeto(const Projeto& projeto, bool exportacaoInteira);
// O instrumento entra na audição dentro do app, conforme a seleção?
bool instrumentoAudivel(const Projeto& projeto, std::size_t indice);

// Renderiza a mixagem estéreo intercalada a 44,1 kHz.
// exportacaoInteira = true: projeto inteiro, todos os instrumentos
// alinhados, ignorando a seleção de audição e as caixas "Tocar este
// instrumento" (respeita só o volume de cada um). É o caminho do
// botão Exportar.
// exportacaoInteira = false: respeita "Quais instrumentos tocar" e
// as caixas de seleção. É o caminho do botão Tocar.
std::vector<float> renderizar(const Projeto& projeto, const Catalogo& catalogo,
                              bool exportacaoInteira);

// Fator de reamostragem pra levar uma nota amostrada a outra nota.
double fatorPitch(int midiAmostrado, int midiAlvo);
// Nome da nota em pt-BR, ex.: 60 -> "Dó 4", 61 -> "Dó sustenido 4".
std::string nomeNota(int midi);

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
