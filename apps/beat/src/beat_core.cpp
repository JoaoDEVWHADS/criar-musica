// Criar Música — Beat: núcleo portátil. Ver beat_core.h.
#include "beat_core.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace beat {
namespace {

constexpr double kPi = 3.14159265358979323846;

// Todos os caminhos que circulam pelo núcleo são UTF-8. No Windows,
// std::filesystem::path a partir de std::string comum interpretaria
// na página de código ANSI e quebraria pasta com acento (pack em
// "Músicas", por exemplo); u8path interpreta como UTF-8 de verdade.
std::filesystem::path caminhoUtf8(const std::string& caminho) {
    return std::filesystem::u8path(caminho);
}

std::string lerArquivoTexto(const std::string& caminho, bool& ok) {
    std::ifstream entrada(caminhoUtf8(caminho), std::ios::binary);
    if (!entrada) {
        ok = false;
        return "";
    }
    std::ostringstream conteudo;
    conteudo << entrada.rdbuf();
    ok = entrada.good() || entrada.eof();
    return conteudo.str();
}

bool escreverArquivoTexto(const std::string& caminho, const std::string& texto) {
    std::ofstream saida(caminhoUtf8(caminho),
                        std::ios::binary | std::ios::trunc);
    if (!saida) return false;
    saida << texto;
    return saida.good();
}

} // namespace

// ==================================================================
// JSON
// ==================================================================
Json Json::deBool(bool valor) {
    Json j;
    j.tipo = Tipo::Booleano;
    j.booleano = valor;
    return j;
}
Json Json::deNumero(double valor) {
    Json j;
    j.tipo = Tipo::Numero;
    j.numero = valor;
    return j;
}
Json Json::deTexto(const std::string& valor) {
    Json j;
    j.tipo = Tipo::Texto;
    j.texto = valor;
    return j;
}
Json Json::deLista() {
    Json j;
    j.tipo = Tipo::Lista;
    return j;
}
Json Json::deObjeto() {
    Json j;
    j.tipo = Tipo::Objeto;
    return j;
}

const Json* Json::campo(const std::string& chave) const {
    if (tipo != Tipo::Objeto) return nullptr;
    for (const auto& par : objeto) {
        if (par.first == chave) return &par.second;
    }
    return nullptr;
}
std::string Json::textoDe(const std::string& chave, const std::string& padrao) const {
    const Json* valor = campo(chave);
    if (valor && valor->tipo == Tipo::Texto) return valor->texto;
    return padrao;
}
int Json::inteiroDe(const std::string& chave, int padrao) const {
    const Json* valor = campo(chave);
    if (valor && valor->tipo == Tipo::Numero) {
        // Guarda só contra overflow de representação (número fora
        // do inteiro de 32 bits num JSON editado à mão): dentro da
        // faixa, o valor volta exato, sem corte nenhum.
        const double arredondado = std::round(valor->numero);
        if (arredondado >= 2147483647.0) return 2147483647;
        if (arredondado <= -2147483648.0) return -2147483647 - 1;
        return static_cast<int>(arredondado);
    }
    return padrao;
}
bool Json::boolDe(const std::string& chave, bool padrao) const {
    const Json* valor = campo(chave);
    if (valor && valor->tipo == Tipo::Booleano) return valor->booleano;
    return padrao;
}
void Json::definir(const std::string& chave, Json valor) {
    if (tipo != Tipo::Objeto) {
        tipo = Tipo::Objeto;
        objeto.clear();
    }
    for (auto& par : objeto) {
        if (par.first == chave) {
            par.second = std::move(valor);
            return;
        }
    }
    objeto.emplace_back(chave, std::move(valor));
}

namespace {

struct AnalisadorJson {
    const char* p;
    const char* fim;
    std::string& erro;

    void espacos() {
        while (p < fim && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p;
    }
    bool falhar(const std::string& mensagem) {
        if (erro.empty()) erro = mensagem;
        return false;
    }
    bool consumir(char c) {
        espacos();
        if (p < fim && *p == c) {
            ++p;
            return true;
        }
        return false;
    }
    bool literal(const char* palavra) {
        const std::size_t n = std::strlen(palavra);
        if (static_cast<std::size_t>(fim - p) >= n &&
            std::strncmp(p, palavra, n) == 0) {
            p += n;
            return true;
        }
        return false;
    }
    static void juntarUtf8(std::string& saida, unsigned int cp) {
        if (cp < 0x80) {
            saida += static_cast<char>(cp);
        } else if (cp < 0x800) {
            saida += static_cast<char>(0xC0 | (cp >> 6));
            saida += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            saida += static_cast<char>(0xE0 | (cp >> 12));
            saida += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            saida += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            saida += static_cast<char>(0xF0 | (cp >> 18));
            saida += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            saida += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            saida += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }
    bool hex4(unsigned int& valor) {
        if (fim - p < 4) return falhar("escape \\u incompleto no JSON");
        valor = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = *p++;
            valor <<= 4;
            if (c >= '0' && c <= '9') valor |= static_cast<unsigned int>(c - '0');
            else if (c >= 'a' && c <= 'f') valor |= static_cast<unsigned int>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') valor |= static_cast<unsigned int>(c - 'A' + 10);
            else return falhar("escape \\u inválido no JSON");
        }
        return true;
    }
    bool textoJson(std::string& saida) {
        espacos();
        if (p >= fim || *p != '"') return falhar("esperava texto entre aspas no JSON");
        ++p;
        saida.clear();
        while (p < fim) {
            const char c = *p++;
            if (c == '"') return true;
            if (c == '\\') {
                if (p >= fim) break;
                const char e = *p++;
                switch (e) {
                    case '"': saida += '"'; break;
                    case '\\': saida += '\\'; break;
                    case '/': saida += '/'; break;
                    case 'b': saida += '\b'; break;
                    case 'f': saida += '\f'; break;
                    case 'n': saida += '\n'; break;
                    case 'r': saida += '\r'; break;
                    case 't': saida += '\t'; break;
                    case 'u': {
                        unsigned int cp = 0;
                        if (!hex4(cp)) return false;
                        if (cp >= 0xD800 && cp <= 0xDBFF && fim - p >= 6 &&
                            p[0] == '\\' && p[1] == 'u') {
                            p += 2;
                            unsigned int baixo = 0;
                            if (!hex4(baixo)) return false;
                            if (baixo >= 0xDC00 && baixo <= 0xDFFF) {
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (baixo - 0xDC00);
                            } else {
                                juntarUtf8(saida, cp);
                                cp = baixo;
                            }
                        }
                        juntarUtf8(saida, cp);
                        break;
                    }
                    default: return falhar("escape inválido no JSON");
                }
            } else {
                saida += c;
            }
        }
        return falhar("texto sem fechar aspas no JSON");
    }
    bool numeroJson(Json& saida) {
        espacos();
        const char* inicio = p;
        if (p < fim && *p == '-') ++p;
        bool digitos = false;
        while (p < fim && *p >= '0' && *p <= '9') {
            ++p;
            digitos = true;
        }
        if (p < fim && *p == '.') {
            ++p;
            while (p < fim && *p >= '0' && *p <= '9') ++p;
        }
        if (p < fim && (*p == 'e' || *p == 'E')) {
            ++p;
            if (p < fim && (*p == '+' || *p == '-')) ++p;
            while (p < fim && *p >= '0' && *p <= '9') ++p;
        }
        if (!digitos) return falhar("número inválido no JSON");
        saida = Json::deNumero(std::stod(std::string(inicio, p)));
        return true;
    }
    bool valorJson(Json& saida, int profundidade) {
        if (profundidade > 100) return falhar("JSON fundo demais");
        espacos();
        if (p >= fim) return falhar("JSON terminou no meio");
        const char c = *p;
        if (c == '{') {
            ++p;
            saida = Json::deObjeto();
            if (consumir('}')) return true;
            while (true) {
                std::string chave;
                if (!textoJson(chave)) return false;
                if (!consumir(':')) return falhar("esperava ':' no objeto JSON");
                Json valor;
                if (!valorJson(valor, profundidade + 1)) return false;
                saida.definir(chave, std::move(valor));
                if (consumir(',')) continue;
                if (consumir('}')) return true;
                return falhar("esperava ',' ou '}' no objeto JSON");
            }
        }
        if (c == '[') {
            ++p;
            saida = Json::deLista();
            if (consumir(']')) return true;
            while (true) {
                Json valor;
                if (!valorJson(valor, profundidade + 1)) return false;
                saida.lista.push_back(std::move(valor));
                if (consumir(',')) continue;
                if (consumir(']')) return true;
                return falhar("esperava ',' ou ']' na lista JSON");
            }
        }
        if (c == '"') {
            std::string texto;
            if (!textoJson(texto)) return false;
            saida = Json::deTexto(texto);
            return true;
        }
        if (literal("true")) {
            saida = Json::deBool(true);
            return true;
        }
        if (literal("false")) {
            saida = Json::deBool(false);
            return true;
        }
        if (literal("null")) {
            saida = Json();
            return true;
        }
        return numeroJson(saida);
    }
};

void escaparTextoJson(const std::string& texto, std::string& saida) {
    saida += '"';
    for (const unsigned char c : texto) {
        switch (c) {
            case '"': saida += "\\\""; break;
            case '\\': saida += "\\\\"; break;
            case '\b': saida += "\\b"; break;
            case '\f': saida += "\\f"; break;
            case '\n': saida += "\\n"; break;
            case '\r': saida += "\\r"; break;
            case '\t': saida += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    saida += buf;
                } else {
                    saida += static_cast<char>(c);
                }
        }
    }
    saida += '"';
}

void serializarRec(const Json& valor, std::string& saida, int nivel) {
    const std::string recuo(static_cast<std::size_t>(nivel) * 2, ' ');
    const std::string recuoFilho(static_cast<std::size_t>(nivel + 1) * 2, ' ');
    switch (valor.tipo) {
        case Json::Tipo::Nulo: saida += "null"; break;
        case Json::Tipo::Booleano: saida += valor.booleano ? "true" : "false"; break;
        case Json::Tipo::Numero: {
            if (valor.numero == std::floor(valor.numero) &&
                std::fabs(valor.numero) < 1e15) {
                char buf[32];
                std::snprintf(buf, sizeof(buf), "%lld",
                              static_cast<long long>(valor.numero));
                saida += buf;
            } else {
                char buf[40];
                std::snprintf(buf, sizeof(buf), "%.10g", valor.numero);
                saida += buf;
            }
            break;
        }
        case Json::Tipo::Texto: escaparTextoJson(valor.texto, saida); break;
        case Json::Tipo::Lista: {
            if (valor.lista.empty()) {
                saida += "[]";
                break;
            }
            saida += "[\n";
            for (std::size_t i = 0; i < valor.lista.size(); ++i) {
                saida += recuoFilho;
                serializarRec(valor.lista[i], saida, nivel + 1);
                if (i + 1 < valor.lista.size()) saida += ",";
                saida += "\n";
            }
            saida += recuo + "]";
            break;
        }
        case Json::Tipo::Objeto: {
            if (valor.objeto.empty()) {
                saida += "{}";
                break;
            }
            saida += "{\n";
            for (std::size_t i = 0; i < valor.objeto.size(); ++i) {
                saida += recuoFilho;
                escaparTextoJson(valor.objeto[i].first, saida);
                saida += ": ";
                serializarRec(valor.objeto[i].second, saida, nivel + 1);
                if (i + 1 < valor.objeto.size()) saida += ",";
                saida += "\n";
            }
            saida += recuo + "}";
            break;
        }
    }
}

} // namespace

bool analisarJson(const std::string& texto, Json& saida, std::string& erro) {
    erro.clear();
    // Pula BOM UTF-8, se houver.
    std::size_t inicio = 0;
    if (texto.size() >= 3 &&
        static_cast<unsigned char>(texto[0]) == 0xEF &&
        static_cast<unsigned char>(texto[1]) == 0xBB &&
        static_cast<unsigned char>(texto[2]) == 0xBF) {
        inicio = 3;
    }
    AnalisadorJson analisador{texto.data() + inicio,
                              texto.data() + texto.size(), erro};
    if (!analisador.valorJson(saida, 0)) return false;
    analisador.espacos();
    if (analisador.p != analisador.fim) {
        erro = "sobrou conteúdo depois do JSON";
        return false;
    }
    return true;
}

std::string serializarJson(const Json& valor) {
    std::string saida;
    serializarRec(valor, saida, 0);
    saida += "\n";
    return saida;
}

// ==================================================================
// WAV
// ==================================================================
namespace {

std::uint16_t lerU16(const unsigned char* p) {
    return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}
std::uint32_t lerU32(const unsigned char* p) {
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}
void juntarU16(std::vector<unsigned char>& saida, std::uint16_t valor) {
    saida.push_back(static_cast<unsigned char>(valor & 0xFF));
    saida.push_back(static_cast<unsigned char>((valor >> 8) & 0xFF));
}
void juntarU32(std::vector<unsigned char>& saida, std::uint32_t valor) {
    saida.push_back(static_cast<unsigned char>(valor & 0xFF));
    saida.push_back(static_cast<unsigned char>((valor >> 8) & 0xFF));
    saida.push_back(static_cast<unsigned char>((valor >> 16) & 0xFF));
    saida.push_back(static_cast<unsigned char>((valor >> 24) & 0xFF));
}
void juntarTexto(std::vector<unsigned char>& saida, const char* texto) {
    while (*texto) saida.push_back(static_cast<unsigned char>(*texto++));
}

} // namespace

bool lerWav(const std::string& caminho, Amostra& saida, std::string& erro) {
    std::ifstream entrada(caminhoUtf8(caminho), std::ios::binary);
    if (!entrada) {
        erro = "não consegui abrir o arquivo " + caminho;
        return false;
    }
    const std::vector<unsigned char> bytes(
        (std::istreambuf_iterator<char>(entrada)),
        std::istreambuf_iterator<char>());
    if (bytes.size() < 44 || std::memcmp(bytes.data(), "RIFF", 4) != 0 ||
        std::memcmp(bytes.data() + 8, "WAVE", 4) != 0) {
        erro = "arquivo WAV inválido: " + caminho;
        return false;
    }
    int formato = 0; // 1 = PCM, 3 = float
    int canais = 0;
    int taxa = 0;
    int bits = 0;
    const unsigned char* dados = nullptr;
    std::size_t tamanhoDados = 0;
    std::size_t pos = 12;
    while (pos + 8 <= bytes.size()) {
        const unsigned char* cabecalho = bytes.data() + pos;
        const std::uint32_t tamanho = lerU32(cabecalho + 4);
        const std::size_t corpo = pos + 8;
        if (corpo + tamanho > bytes.size() &&
            std::memcmp(cabecalho, "data", 4) != 0) {
            break;
        }
        if (std::memcmp(cabecalho, "fmt ", 4) == 0 && tamanho >= 16 &&
            corpo + 16 <= bytes.size()) {
            formato = lerU16(bytes.data() + corpo);
            canais = lerU16(bytes.data() + corpo + 2);
            taxa = static_cast<int>(lerU32(bytes.data() + corpo + 4));
            bits = lerU16(bytes.data() + corpo + 14);
            // WAVE_FORMAT_EXTENSIBLE: o formato real fica no SubFormat.
            if (formato == 0xFFFE && tamanho >= 40 &&
                corpo + 26 <= bytes.size()) {
                formato = lerU16(bytes.data() + corpo + 24);
            }
        } else if (std::memcmp(cabecalho, "data", 4) == 0) {
            dados = bytes.data() + corpo;
            tamanhoDados = std::min<std::size_t>(
                tamanho, bytes.size() - corpo);
        }
        pos = corpo + tamanho + (tamanho % 2);
    }
    if (!dados || canais < 1 || canais > 2 || taxa <= 0) {
        erro = "WAV sem dados de áudio aproveitáveis: " + caminho;
        return false;
    }
    saida.taxa = taxa;
    saida.canais = canais;
    saida.dados.clear();
    if (formato == 1 && bits == 16) {
        const std::size_t total = tamanhoDados / 2;
        saida.dados.reserve(total);
        for (std::size_t i = 0; i < total; ++i) {
            const auto valor = static_cast<std::int16_t>(lerU16(dados + i * 2));
            saida.dados.push_back(valor / 32768.0f);
        }
    } else if (formato == 1 && bits == 24) {
        const std::size_t total = tamanhoDados / 3;
        saida.dados.reserve(total);
        for (std::size_t i = 0; i < total; ++i) {
            const unsigned char* p = dados + i * 3;
            std::int32_t valor = p[0] | (p[1] << 8) | (p[2] << 16);
            if (valor & 0x800000) valor -= 0x1000000;
            saida.dados.push_back(valor / 8388608.0f);
        }
    } else if (formato == 3 && bits == 32) {
        const std::size_t total = tamanhoDados / 4;
        saida.dados.reserve(total);
        for (std::size_t i = 0; i < total; ++i) {
            float valor = 0.0f;
            std::memcpy(&valor, dados + i * 4, 4);
            saida.dados.push_back(std::max(-1.0f, std::min(1.0f, valor)));
        }
    } else {
        erro = "WAV em formato não suportado (esperado PCM 16 bits): " + caminho;
        return false;
    }
    // Corta sobra pra fechar quadros inteiros.
    const std::size_t quadros = saida.dados.size() / static_cast<std::size_t>(canais);
    saida.dados.resize(quadros * static_cast<std::size_t>(canais));
    return true;
}

bool escreverWav(const std::string& caminho, const std::vector<float>& estereo,
                 int taxa, std::string& erro) {
    const std::uint32_t tamanhoDados =
        static_cast<std::uint32_t>(estereo.size() * 2);
    std::vector<unsigned char> bytes;
    bytes.reserve(44 + tamanhoDados);
    juntarTexto(bytes, "RIFF");
    juntarU32(bytes, 36 + tamanhoDados);
    juntarTexto(bytes, "WAVE");
    juntarTexto(bytes, "fmt ");
    juntarU32(bytes, 16);
    juntarU16(bytes, 1); // PCM
    juntarU16(bytes, 2); // estéreo
    juntarU32(bytes, static_cast<std::uint32_t>(taxa));
    juntarU32(bytes, static_cast<std::uint32_t>(taxa * 4));
    juntarU16(bytes, 4);  // bytes por quadro
    juntarU16(bytes, 16); // bits
    juntarTexto(bytes, "data");
    juntarU32(bytes, tamanhoDados);
    for (const float valor : estereo) {
        const float limitado = std::max(-1.0f, std::min(1.0f, valor));
        const auto inteiro = static_cast<std::int16_t>(
            std::lround(limitado * 32767.0f));
        juntarU16(bytes, static_cast<std::uint16_t>(inteiro));
    }
    std::ofstream saida(caminhoUtf8(caminho),
                        std::ios::binary | std::ios::trunc);
    if (!saida) {
        erro = "não consegui criar o arquivo " + caminho;
        return false;
    }
    saida.write(reinterpret_cast<const char*>(bytes.data()),
                static_cast<std::streamsize>(bytes.size()));
    if (!saida.good()) {
        erro = "não consegui terminar de escrever o arquivo " + caminho;
        return false;
    }
    return true;
}

// ==================================================================
// Catálogo
// ==================================================================
const Peca* InstrumentoDef::pecaPorId(const std::string& id) const {
    for (const Peca& peca : pecas) {
        if (peca.id == id) return &peca;
    }
    return nullptr;
}

const InstrumentoDef* Catalogo::porId(const std::string& id) const {
    for (const InstrumentoDef& instrumento : instrumentos) {
        if (instrumento.id == id) return &instrumento;
    }
    return nullptr;
}

std::vector<const InstrumentoDef*> Catalogo::daCategoria(
    const std::string& categoria) const {
    std::vector<const InstrumentoDef*> resultado;
    for (const InstrumentoDef& instrumento : instrumentos) {
        if (instrumento.categoria == categoria) resultado.push_back(&instrumento);
    }
    return resultado;
}

int InstrumentoDef::totalAmostras() const {
    int total = 0;
    for (const NotaAmostrada& nota : notas) {
        if (!nota.arquivo.empty()) ++total;
    }
    for (const Peca& peca : pecas) {
        if (!peca.arquivo.empty()) ++total;
    }
    return total;
}

int InstrumentoDef::amostrasEmCache() const {
    int total = 0;
    for (const NotaAmostrada& nota : notas) {
        if (nota.carregada && !nota.amostra.vazia()) ++total;
    }
    for (const Peca& peca : pecas) {
        if (peca.carregada && !peca.amostra.vazia()) ++total;
    }
    return total;
}

std::size_t Catalogo::bytesEmCache() const {
    std::size_t total = 0;
    for (const InstrumentoDef& instrumento : instrumentos) {
        total += instrumento.bytesEmCache;
    }
    return total;
}

int Catalogo::instrumentosCarregados() const {
    int total = 0;
    for (const InstrumentoDef& instrumento : instrumentos) {
        if (instrumento.samplesTentados) ++total;
    }
    return total;
}

namespace {

// Acrescenta ao catálogo os instrumentos de uma pasta (sem limpar
// nem ordenar: quem chama decide), lendo SÓ os manifestos — nenhum
// WAV é aberto aqui (carregamento preguiçoso; ver
// garantirInstrumentoCarregado). marcarLocal = true pra pasta
// instrumentos-locais/: tudo que vem de lá é do computador do João.
bool carregarDePasta(const std::string& pastaInstrumentos, bool marcarLocal,
                     Catalogo& saida, std::vector<std::string>& avisos) {
    namespace fs = std::filesystem;
    std::error_code erroFs;
    if (!fs::is_directory(caminhoUtf8(pastaInstrumentos), erroFs)) {
        avisos.push_back("pasta de instrumentos não encontrada: " +
                         pastaInstrumentos);
        return false;
    }
    std::vector<fs::path> manifestos;
    for (const auto& item : fs::recursive_directory_iterator(
             caminhoUtf8(pastaInstrumentos), erroFs)) {
        if (item.is_regular_file(erroFs) &&
            item.path().filename() == "instrumento.json") {
            manifestos.push_back(item.path());
        }
    }
    std::sort(manifestos.begin(), manifestos.end());
    for (const fs::path& manifesto : manifestos) {
        bool ok = false;
        const std::string texto = lerArquivoTexto(manifesto.u8string(), ok);
        Json json;
        std::string erro;
        if (!ok || !analisarJson(texto, json, erro)) {
            avisos.push_back("manifesto ilegível, ignorado: " +
                             manifesto.u8string() +
                             (erro.empty() ? "" : " (" + erro + ")"));
            continue;
        }
        InstrumentoDef def;
        def.id = json.textoDe("id");
        def.nome = json.textoDe("nome", def.id);
        // Categoria tolerante: qualquer texto com "bater" é bateria;
        // o resto é melódico. Manifesto novo não precisa recompilar.
        def.categoria =
            json.textoDe("categoria", "melodico").find("bater") !=
                    std::string::npos
                ? "bateria"
                : "melodico";
        def.tipo = json.textoDe("tipo", def.id);
        def.local = marcarLocal || json.boolDe("local", false);
        def.sustenta = json.boolDe("sustenta", false);
        def.loopInicioMs = json.inteiroDe("loopInicioMs", 0);
        def.loopFimMs = json.inteiroDe("loopFimMs", 0);
        def.pasta = manifesto.parent_path().u8string();
        if (def.id.empty()) {
            avisos.push_back("manifesto sem id, ignorado: " + manifesto.u8string());
            continue;
        }
        if (saida.porId(def.id)) {
            avisos.push_back("instrumento repetido, ignorado: " + def.id);
            continue;
        }
        const Json* notas = json.campo("notas");
        if (notas && notas->tipo == Json::Tipo::Lista) {
            for (const Json& notaJson : notas->lista) {
                NotaAmostrada nota;
                nota.midi = notaJson.inteiroDe("midi", 60);
                nota.arquivo = notaJson.textoDe("arquivo");
                // WAV não é lido na abertura: só o caminho fica
                // guardado, pra ler quando o instrumento for usado.
                def.notas.push_back(std::move(nota));
            }
        }
        const Json* pecas = json.campo("pecas");
        if (pecas && pecas->tipo == Json::Tipo::Lista) {
            for (const Json& pecaJson : pecas->lista) {
                Peca peca;
                peca.id = pecaJson.textoDe("id");
                peca.nome = pecaJson.textoDe("nome", peca.id);
                peca.arquivo = pecaJson.textoDe("arquivo");
                // Nota padrão da peça: o manifesto das baterias usa
                // "notaMidiPadrao"; "midiBase"/"midi" também valem.
                peca.midiBase = pecaJson.inteiroDe(
                    "notaMidiPadrao",
                    pecaJson.inteiroDe("midiBase",
                                       pecaJson.inteiroDe("midi", 36)));
                // Extensão da nota declarada no manifesto (timbal/
                // 808): "notaMinima"/"notaMaxima" em número MIDI.
                if (pecaJson.campo("notaMinima") &&
                    pecaJson.campo("notaMaxima")) {
                    peca.temExtensaoNota = true;
                    peca.notaMinima = pecaJson.inteiroDe("notaMinima", 0);
                    peca.notaMaxima = pecaJson.inteiroDe("notaMaxima", 0);
                }
                if (pecaJson.campo("temNota")) {
                    peca.temNota = pecaJson.boolDe("temNota", false);
                } else {
                    // Sem o campo, só timbal/808/tom têm nota.
                    peca.temNota = peca.id.find("timbal") != std::string::npos ||
                                   peca.id.find("808") != std::string::npos ||
                                   peca.id.find("tom") != std::string::npos;
                }
                // Idem: o WAV da peça só é lido ao usar o kit.
                def.pecas.push_back(std::move(peca));
            }
        }
        if (!def.pecas.empty() && def.notas.empty()) {
            def.categoria = "bateria";
        }
        saida.instrumentos.push_back(std::move(def));
    }
    return true;
}

void ordenarCatalogo(Catalogo& catalogo) {
    std::sort(catalogo.instrumentos.begin(), catalogo.instrumentos.end(),
              [](const InstrumentoDef& a, const InstrumentoDef& b) {
                  if (a.categoria != b.categoria) return a.categoria < b.categoria;
                  // De fábrica antes dos do computador, dentro da
                  // categoria; depois por nome.
                  if (a.local != b.local) return !a.local;
                  return a.nome < b.nome;
              });
}

} // namespace

bool carregarCatalogo(const std::string& pastaInstrumentos, Catalogo& saida,
                      std::vector<std::string>& avisos) {
    saida.instrumentos.clear();
    const bool ok = carregarDePasta(pastaInstrumentos, false, saida, avisos);
    ordenarCatalogo(saida);
    return ok;
}

bool carregarCatalogos(const std::string& pastaFabrica,
                       const std::string& pastaLocais, Catalogo& saida,
                       std::vector<std::string>& avisos) {
    saida.instrumentos.clear();
    const bool fabricaOk = carregarDePasta(pastaFabrica, false, saida, avisos);
    // Pasta de instrumentos locais ausente é o normal pra quem nunca
    // importou pack: nada quebra e nenhum aviso é gerado por isso.
    bool locaisOk = false;
    std::error_code erroFs;
    if (std::filesystem::is_directory(caminhoUtf8(pastaLocais), erroFs)) {
        locaisOk = carregarDePasta(pastaLocais, true, saida, avisos);
    }
    ordenarCatalogo(saida);
    return fabricaOk || locaisOk;
}

std::string nomeExibicaoInstrumento(const InstrumentoDef& def) {
    const std::string sufixo = " (meu computador)";
    if (!def.local) return def.nome;
    if (def.nome.size() >= sufixo.size() &&
        def.nome.compare(def.nome.size() - sufixo.size(), sufixo.size(),
                         sufixo) == 0) {
        return def.nome;
    }
    return def.nome + sufixo;
}

// ==================================================================
// Carregamento preguiçoso dos WAVs (cache em RAM)
// ==================================================================
namespace {

bool idProtegido(const std::vector<std::string>& protegidos,
                 const std::string& id) {
    return std::find(protegidos.begin(), protegidos.end(), id) !=
           protegidos.end();
}

// Libera os samples de um instrumento do cache. Volta ao estado de
// recém-listado: na próxima vez que for usado, relê do disco.
void descartarSamples(const InstrumentoDef& def) {
    for (const NotaAmostrada& nota : def.notas) {
        nota.amostra = Amostra();
        nota.carregada = false;
        nota.tentouCarregar = false;
        nota.erroCarregamento.clear();
    }
    for (const Peca& peca : def.pecas) {
        peca.amostra = Amostra();
        peca.carregada = false;
        peca.tentouCarregar = false;
        peca.erroCarregamento.clear();
    }
    def.samplesTentados = false;
    def.erroSamples.clear();
    def.bytesEmCache = 0;
}

std::size_t bytesDaAmostra(const Amostra& amostra) {
    return amostra.dados.size() * sizeof(float);
}

} // namespace

void limitarCacheInstrumentos(const Catalogo& catalogo,
                              const std::vector<std::string>& idsProtegidos) {
    while (catalogo.bytesEmCache() > catalogo.limiteCacheBytes) {
        const InstrumentoDef* vitima = nullptr;
        for (const InstrumentoDef& def : catalogo.instrumentos) {
            if (!def.samplesTentados || def.bytesEmCache == 0) continue;
            if (idProtegido(idsProtegidos, def.id)) continue;
            if (!vitima || def.ultimoUso < vitima->ultimoUso) vitima = &def;
        }
        // Só sobrou instrumento protegido (em uso no projeto):
        // nunca descarta quem está tocando/exportando, mesmo acima
        // do teto — o teto é só pra cache fora de uso.
        if (!vitima) return;
        descartarSamples(*vitima);
    }
}

ResultadoCargaInstrumento garantirInstrumentoCarregado(
    const Catalogo& catalogo, const std::string& instrumentoId,
    const std::vector<std::string>& idsProtegidos) {
    ResultadoCargaInstrumento resultado;
    const InstrumentoDef* def = catalogo.porId(instrumentoId);
    if (!def) return resultado;
    resultado.encontrado = true;
    def->ultimoUso = ++catalogo.relogioUso;
    if (def->samplesTentados) {
        // Cache (inclusive cache de erro): não relê disco nem
        // repete aviso a cada prévia/ciclo do contínuo. O teto de
        // cache continua valendo pros outros instrumentos.
        resultado.jaEstavaCarregado = true;
        resultado.amostrasCarregadas = def->amostrasEmCache();
        resultado.amostrasComErro =
            def->totalAmostras() - resultado.amostrasCarregadas;
        std::vector<std::string> protegidos = idsProtegidos;
        protegidos.push_back(def->id);
        limitarCacheInstrumentos(catalogo, protegidos);
        return resultado;
    }
    std::size_t bytes = 0;
    for (const NotaAmostrada& nota : def->notas) {
        if (nota.arquivo.empty()) continue;
        const std::string caminho =
            (caminhoUtf8(def->pasta) / caminhoUtf8(nota.arquivo)).u8string();
        std::string erroWav;
        nota.tentouCarregar = true;
        nota.carregada = lerWav(caminho, nota.amostra, erroWav) &&
                         !nota.amostra.vazia();
        if (nota.carregada) {
            ++resultado.amostrasCarregadas;
            bytes += bytesDaAmostra(nota.amostra);
        } else {
            nota.amostra = Amostra();
            nota.erroCarregamento =
                erroWav.empty() ? "arquivo WAV vazio: " + caminho : erroWav;
            ++resultado.amostrasComErro;
            resultado.avisos.push_back(
                "não consegui carregar um som do instrumento " + def->nome +
                " (" + nota.erroCarregamento +
                "); essa nota toca com som de reserva");
        }
    }
    for (const Peca& peca : def->pecas) {
        if (peca.arquivo.empty()) continue;
        const std::string caminho =
            (caminhoUtf8(def->pasta) / caminhoUtf8(peca.arquivo)).u8string();
        std::string erroWav;
        peca.tentouCarregar = true;
        peca.carregada = lerWav(caminho, peca.amostra, erroWav) &&
                         !peca.amostra.vazia();
        if (peca.carregada) {
            ++resultado.amostrasCarregadas;
            bytes += bytesDaAmostra(peca.amostra);
        } else {
            peca.amostra = Amostra();
            peca.erroCarregamento =
                erroWav.empty() ? "arquivo WAV vazio: " + caminho : erroWav;
            ++resultado.amostrasComErro;
            resultado.avisos.push_back(
                "não consegui carregar a peça " + peca.nome +
                " do instrumento " + def->nome + " (" +
                peca.erroCarregamento +
                "); essa peça toca com som de reserva");
        }
    }
    def->samplesTentados = true;
    def->bytesEmCache = bytes;
    def->erroSamples = resultado.avisos.empty() ? "" : resultado.avisos[0];
    // Recém-carregado e protegidos nunca são a vítima do descarte.
    std::vector<std::string> protegidos = idsProtegidos;
    protegidos.push_back(def->id);
    limitarCacheInstrumentos(catalogo, protegidos);
    return resultado;
}

// ==================================================================
// Instrumento do meu computador (pack próprio)
// ==================================================================
namespace {

// Minúsculas sem acento, pra comparar nome de arquivo, gerar id e
// detectar nota: "Dó", "DO" e "do" viram todos "do". Caractere fora
// do latim comum vira espaço (separador).
std::string dobrarTexto(const std::string& texto) {
    std::string saida;
    for (std::size_t i = 0; i < texto.size();) {
        const unsigned char c = static_cast<unsigned char>(texto[i]);
        if (c < 0x80) {
            saida += static_cast<char>(
                (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
            ++i;
            continue;
        }
        // Decodifica o codepoint UTF-8 (2 a 4 bytes).
        unsigned int cp = 0;
        std::size_t bytes = 1;
        if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; bytes = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; bytes = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; bytes = 4; }
        bool valido = bytes > 1 && i + bytes <= texto.size();
        if (valido) {
            for (std::size_t j = 1; j < bytes; ++j) {
                const unsigned char cont =
                    static_cast<unsigned char>(texto[i + j]);
                if ((cont & 0xC0) != 0x80) { valido = false; break; }
                cp = (cp << 6) | (cont & 0x3F);
            }
        }
        if (!valido) {
            saida += ' ';
            ++i;
            continue;
        }
        i += bytes;
        char dobrado = ' ';
        if ((cp >= 0xC0 && cp <= 0xC5) || (cp >= 0xE0 && cp <= 0xE5) ||
            cp == 0xAA) dobrado = 'a';
        else if ((cp >= 0xC8 && cp <= 0xCB) || (cp >= 0xE8 && cp <= 0xEB)) dobrado = 'e';
        else if ((cp >= 0xCC && cp <= 0xCF) || (cp >= 0xEC && cp <= 0xEF)) dobrado = 'i';
        else if ((cp >= 0xD2 && cp <= 0xD6) || (cp >= 0xF2 && cp <= 0xF6) ||
                 cp == 0xBA) dobrado = 'o';
        else if ((cp >= 0xD9 && cp <= 0xDC) || (cp >= 0xF9 && cp <= 0xFC)) dobrado = 'u';
        else if (cp == 0xC7 || cp == 0xE7) dobrado = 'c';
        else if (cp == 0xD1 || cp == 0xF1) dobrado = 'n';
        else if (cp == 0xDD || cp == 0xFD || cp == 0xFF) dobrado = 'y';
        saida += dobrado;
    }
    return saida;
}

bool ehLetraOuDigito(char c) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

std::string aparar(const std::string& texto) {
    const std::size_t inicio = texto.find_first_not_of(" \t\r\n");
    if (inicio == std::string::npos) return "";
    const std::size_t fim = texto.find_last_not_of(" \t\r\n");
    return texto.substr(inicio, fim - inicio + 1);
}

// "Arrochadeira do João!" -> "arrochadeira-do-joao"
std::string slug(const std::string& texto) {
    const std::string dobrado = dobrarTexto(texto);
    std::string saida;
    for (const char c : dobrado) {
        if (ehLetraOuDigito(c)) {
            saida += c;
        } else if (!saida.empty() && saida.back() != '-') {
            saida += '-';
        }
    }
    while (!saida.empty() && saida.back() == '-') saida.pop_back();
    return saida;
}

std::string nomeArquivoDe(const std::string& caminho) {
    return caminhoUtf8(caminho).filename().u8string();
}

std::string semExtensao(const std::string& nomeArquivo) {
    const std::size_t ponto = nomeArquivo.find_last_of('.');
    if (ponto == std::string::npos || ponto == 0) return nomeArquivo;
    return nomeArquivo.substr(0, ponto);
}

std::string extensaoMinuscula(const std::string& nomeArquivo) {
    const std::size_t ponto = nomeArquivo.find_last_of('.');
    if (ponto == std::string::npos) return "";
    return dobrarTexto(nomeArquivo.substr(ponto));
}

// Nome de destino seguro no Windows, mantendo acentos: troca os
// caracteres proibidos em nome de arquivo por hífen.
std::string sanitizarNomeDestino(const std::string& nomeArquivo) {
    std::string saida;
    for (const char c : nomeArquivo) {
        if (c == '<' || c == '>' || c == ':' || c == '"' || c == '/' ||
            c == '\\' || c == '|' || c == '?' || c == '*' ||
            static_cast<unsigned char>(c) < 0x20) {
            saida += '-';
        } else {
            saida += c;
        }
    }
    saida = aparar(saida);
    if (saida.empty() || saida == "." || saida == "..") return "arquivo.wav";
    return saida;
}

// Nome da peça a partir do arquivo: "Timbal_Arrocha-01" vira
// "Timbal Arrocha 01".
std::string nomePecaDe(const std::string& nomeArquivo) {
    std::string nome = semExtensao(nomeArquivo);
    for (char& c : nome) {
        if (c == '_' || c == '-') c = ' ';
    }
    std::string saida;
    bool espacoAnterior = true;
    for (const char c : nome) {
        if (c == ' ' || c == '\t') {
            if (!espacoAnterior) saida += ' ';
            espacoAnterior = true;
        } else {
            saida += c;
            espacoAnterior = false;
        }
    }
    saida = aparar(saida);
    return saida.empty() ? nomeArquivo : saida;
}

// Timbal, 808 e tom são peças com nota. A comparação é por palavra
// do nome (separada por _, -, espaço...), pra "custom" não virar tom.
bool pecaComNotaPeloNome(const std::string& nomeArquivo) {
    const std::string dobrado = dobrarTexto(semExtensao(nomeArquivo));
    std::string palavra;
    auto conferir = [&palavra]() {
        const bool comNota =
            palavra.find("808") != std::string::npos ||
            palavra.rfind("timbal", 0) == 0 || palavra == "tom" ||
            palavra == "toms" ||
            (palavra.rfind("tom", 0) == 0 && palavra.size() > 3 &&
             palavra[3] >= '0' && palavra[3] <= '9');
        palavra.clear();
        return comNota;
    };
    for (const char c : dobrado) {
        if (ehLetraOuDigito(c)) {
            palavra += c;
        } else if (!palavra.empty() && conferir()) {
            return true;
        }
    }
    return !palavra.empty() && conferir();
}

} // namespace

bool detectarNotaNoNomeArquivo(const std::string& nomeArquivo, int& midi) {
    const std::string texto =
        dobrarTexto(semExtensao(nomeArquivoDe(nomeArquivo)));
    const std::size_t n = texto.size();
    auto ehDigito = [](char c) { return c >= '0' && c <= '9'; };
    auto ehSeparador = [](char c) {
        return c == '-' || c == '_' || c == ' ' || c == '.';
    };
    // Depois do nome da nota: acidente opcional (#, b, sustenido,
    // bemol, sharp, flat, com ou sem separador) e a oitava (um
    // dígito). Devolve a posição depois da oitava, ou npos.
    auto lerAcidenteEOitava = [&](std::size_t pos, int& acidente,
                                  int& oitava) -> bool {
        acidente = 0;
        std::size_t p = pos;
        std::size_t q = p;
        while (q < n && ehSeparador(texto[q])) ++q;
        const struct {
            const char* palavra;
            int valor;
        } acidentes[] = {{"sustenido", 1}, {"bemol", -1},
                         {"sharp", 1},     {"flat", -1}};
        bool achouPalavra = false;
        for (const auto& acidentePalavra : acidentes) {
            const std::size_t tamanho = std::strlen(acidentePalavra.palavra);
            if (texto.compare(q, tamanho, acidentePalavra.palavra) == 0) {
                acidente = acidentePalavra.valor;
                p = q + tamanho;
                achouPalavra = true;
                break;
            }
        }
        if (!achouPalavra) {
            if (p < n && texto[p] == '#') {
                acidente = 1;
                ++p;
            } else if (p < n && texto[p] == 'b' && p + 1 < n &&
                       (ehDigito(texto[p + 1]) ||
                        (ehSeparador(texto[p + 1]) && p + 2 < n &&
                         ehDigito(texto[p + 2])))) {
                acidente = -1;
                ++p;
            }
        }
        while (p < n && ehSeparador(texto[p])) ++p;
        if (p >= n || !ehDigito(texto[p])) return false;
        if (p + 1 < n && ehDigito(texto[p + 1])) return false; // oitava é 1 dígito
        oitava = texto[p] - '0';
        return true;
    };

    const struct {
        const char* nome;
        int semitom;
    } notasPortugues[] = {{"sol", 7}, {"do", 0}, {"re", 2}, {"mi", 4},
                          {"fa", 5},  {"la", 9}, {"si", 11}};
    for (std::size_t i = 0; i < n; ++i) {
        // A nota precisa começar numa fronteira: início do nome ou
        // depois de separador. "faixa1" e "bateria2" não detectam.
        if (i > 0 && (ehLetraOuDigito(texto[i - 1]) || texto[i - 1] == '#')) {
            continue;
        }
        // Padrão midi60 / midi-60.
        if (texto.compare(i, 4, "midi") == 0) {
            std::size_t p = i + 4;
            while (p < n && ehSeparador(texto[p])) ++p;
            int valor = 0;
            int digitos = 0;
            while (p < n && ehDigito(texto[p]) && digitos < 3) {
                valor = valor * 10 + (texto[p] - '0');
                ++p;
                ++digitos;
            }
            if (digitos > 0 && valor <= 127 &&
                (p >= n || !ehDigito(texto[p]))) {
                midi = valor;
                return true;
            }
            continue;
        }
        bool detectou = false;
        for (const auto& nota : notasPortugues) {
            const std::size_t tamanho = std::strlen(nota.nome);
            if (texto.compare(i, tamanho, nota.nome) != 0) continue;
            int acidente = 0;
            int oitava = 0;
            if (lerAcidenteEOitava(i + tamanho, acidente, oitava)) {
                const int valor = (oitava + 1) * 12 + nota.semitom + acidente;
                if (valor >= 0 && valor <= 127) {
                    midi = valor;
                    detectou = true;
                }
            }
            break;
        }
        if (detectou) return true;
        // Inglês: C4, F#3, Db4, A2...
        const char letra = texto[i];
        const int semitom = letra == 'c'   ? 0
                            : letra == 'd' ? 2
                            : letra == 'e' ? 4
                            : letra == 'f' ? 5
                            : letra == 'g' ? 7
                            : letra == 'a' ? 9
                            : letra == 'b' ? 11
                                           : -1;
        if (semitom >= 0) {
            int acidente = 0;
            int oitava = 0;
            if (lerAcidenteEOitava(i + 1, acidente, oitava)) {
                const int valor = (oitava + 1) * 12 + semitom + acidente;
                if (valor >= 0 && valor <= 127) {
                    midi = valor;
                    return true;
                }
            }
        }
    }
    return false;
}

bool registrarInstrumentoLocal(const std::string& pastaInstrumentosLocais,
                               const std::string& nome,
                               const std::string& categoria,
                               const std::vector<std::string>& arquivosWav,
                               int notaBaseMidi,
                               ResultadoRegistroLocal& resultado,
                               std::string& erro,
                               std::vector<std::string>& avisos) {
    namespace fs = std::filesystem;
    resultado = ResultadoRegistroLocal();
    erro.clear();
    const std::string nomeLimpo = aparar(nome);
    if (nomeLimpo.empty()) {
        erro = "Dê um nome ao instrumento antes de confirmar.";
        return false;
    }
    const std::string categoriaDobrada = dobrarTexto(categoria);
    std::string categoriaFinal;
    if (categoriaDobrada.find("bater") != std::string::npos) {
        categoriaFinal = "bateria";
    } else if (categoriaDobrada.find("melod") != std::string::npos) {
        categoriaFinal = "melodico";
    } else {
        erro = "Categoria desconhecida: " + categoria;
        return false;
    }
    const bool bateria = categoriaFinal == "bateria";

    // Confere os arquivos antes de criar qualquer pasta: só entra
    // WAV que o aplicativo consegue ler de verdade.
    struct ArquivoValido {
        std::string origem;
        std::string nomeArquivo;
    };
    std::vector<ArquivoValido> validos;
    for (const std::string& caminho : arquivosWav) {
        const std::string nomeArquivo = nomeArquivoDe(caminho);
        if (extensaoMinuscula(nomeArquivo) != ".wav") {
            avisos.push_back("pulei o arquivo " + nomeArquivo +
                             ", porque não é WAV");
            continue;
        }
        Amostra amostra;
        std::string erroWav;
        if (!lerWav(caminho, amostra, erroWav) || amostra.vazia()) {
            avisos.push_back("pulei o arquivo " + nomeArquivo +
                             ", porque não consegui ler o áudio dele");
            continue;
        }
        validos.push_back({caminho, nomeArquivo});
    }
    if (validos.empty()) {
        erro = "Nenhum arquivo WAV aproveitável foi escolhido. Escolha "
               "arquivos WAV do seu pack e tente de novo.";
        return false;
    }

    std::error_code erroFs;
    fs::create_directories(caminhoUtf8(pastaInstrumentosLocais), erroFs);
    if (erroFs) {
        erro = "Não consegui criar a pasta instrumentos-locais ao lado "
               "do aplicativo (" +
               pastaInstrumentosLocais +
               "). Confira se a pasta do aplicativo permite gravar.";
        return false;
    }
    // Id único, sem sobrescrever instrumento local que já exista:
    // local-arrochadeira, local-arrochadeira-2, ...
    std::string base = slug(nomeLimpo);
    if (base.empty()) base = "instrumento";
    std::string id = "local-" + base;
    fs::path pastaInstrumento = caminhoUtf8(pastaInstrumentosLocais) /
                                caminhoUtf8(id);
    for (int sufixo = 2; fs::exists(pastaInstrumento, erroFs); ++sufixo) {
        id = "local-" + base + "-" + std::to_string(sufixo);
        pastaInstrumento =
            caminhoUtf8(pastaInstrumentosLocais) / caminhoUtf8(id);
    }
    const std::string subpasta = bateria ? "pecas" : "notas";
    fs::create_directories(pastaInstrumento / caminhoUtf8(subpasta), erroFs);
    if (erroFs) {
        erro = "Não consegui criar a pasta do instrumento local em " +
               pastaInstrumento.u8string() + ".";
        return false;
    }
    auto desfazer = [&]() {
        std::error_code ignorado;
        fs::remove_all(pastaInstrumento, ignorado);
    };

    // Copia os WAVs (nome repetido de subpastas diferentes ganha
    // sufixo -2, -3... em vez de sobrescrever).
    struct Copiado {
        std::string nomeArquivo; // nome original, pra anunciar
        std::string arquivo;     // caminho no manifesto: notas/x.wav
    };
    std::vector<Copiado> copiados;
    std::vector<std::string> destinosUsados;
    for (const ArquivoValido& valido : validos) {
        std::string destino = sanitizarNomeDestino(valido.nomeArquivo);
        const std::string stem = semExtensao(destino);
        for (int sufixo = 2;
             std::find(destinosUsados.begin(), destinosUsados.end(),
                       dobrarTexto(destino)) != destinosUsados.end();
             ++sufixo) {
            destino = stem + "-" + std::to_string(sufixo) + ".wav";
        }
        destinosUsados.push_back(dobrarTexto(destino));
        const fs::path caminhoDestino =
            pastaInstrumento / caminhoUtf8(subpasta) / caminhoUtf8(destino);
        fs::copy_file(caminhoUtf8(valido.origem), caminhoDestino, erroFs);
        if (erroFs) {
            desfazer();
            erro = "Não consegui copiar o arquivo " + valido.nomeArquivo +
                   " pra pasta do instrumento local. Nada foi registrado.";
            return false;
        }
        copiados.push_back({valido.nomeArquivo, subpasta + "/" + destino});
    }

    Json manifesto = Json::deObjeto();
    manifesto.definir("id", Json::deTexto(id));
    manifesto.definir("nome", Json::deTexto(nomeLimpo));
    manifesto.definir("categoria", Json::deTexto(categoriaFinal));
    manifesto.definir("tipo",
                      Json::deTexto(bateria ? "local-bateria"
                                            : "local-melodico"));
    manifesto.definir("local", Json::deBool(true));
    manifesto.definir("origem", Json::deTexto("meu computador"));

    resultado.id = id;
    resultado.nome = nomeLimpo;
    resultado.categoria = categoriaFinal;
    resultado.pasta = pastaInstrumento.u8string();
    resultado.totalArquivos = static_cast<int>(copiados.size());

    if (!bateria) {
        manifesto.definir("sustenta", Json::deBool(false));
        struct NotaLocal {
            int midi;
            std::string nomeArquivo;
            std::string arquivo;
            bool detectada;
        };
        std::vector<NotaLocal> notas;
        for (const Copiado& copiado : copiados) {
            int midiDetectado = 0;
            const bool detectada =
                detectarNotaNoNomeArquivo(copiado.nomeArquivo, midiDetectado);
            notas.push_back({detectada ? midiDetectado : notaBaseMidi,
                             copiado.nomeArquivo, copiado.arquivo, detectada});
            if (detectada) ++resultado.notasDetectadas;
        }
        std::sort(notas.begin(), notas.end(),
                  [](const NotaLocal& a, const NotaLocal& b) {
                      if (a.midi != b.midi) return a.midi < b.midi;
                      return a.nomeArquivo < b.nomeArquivo;
                  });
        Json lista = Json::deLista();
        int midiAnterior = -1000000;
        for (const NotaLocal& nota : notas) {
            Json item = Json::deObjeto();
            item.definir("midi", Json::deNumero(nota.midi));
            item.definir("arquivo", Json::deTexto(nota.arquivo));
            lista.lista.push_back(std::move(item));
            resultado.detalhes.push_back(
                nota.nomeArquivo + ": nota " + nomeNota(nota.midi) +
                " (número MIDI " + std::to_string(nota.midi) + ")" +
                (nota.detectada
                     ? ", detectada do nome do arquivo"
                     : ", sem nota no nome do arquivo, usando a nota base "
                       "que você informou"));
            if (nota.midi == midiAnterior) {
                avisos.push_back(
                    "mais de um arquivo na nota " + nomeNota(nota.midi) +
                    " (número MIDI " + std::to_string(nota.midi) +
                    "); o aplicativo usa o primeiro deles");
            }
            midiAnterior = nota.midi;
        }
        manifesto.definir("notas", std::move(lista));
    } else {
        std::sort(copiados.begin(), copiados.end(),
                  [](const Copiado& a, const Copiado& b) {
                      return dobrarTexto(a.nomeArquivo) <
                             dobrarTexto(b.nomeArquivo);
                  });
        Json lista = Json::deLista();
        std::vector<std::string> idsUsados;
        for (const Copiado& copiado : copiados) {
            std::string pecaId = slug(semExtensao(copiado.nomeArquivo));
            if (pecaId.empty()) pecaId = "peca";
            const std::string pecaBase = pecaId;
            for (int sufixo = 2;
                 std::find(idsUsados.begin(), idsUsados.end(), pecaId) !=
                     idsUsados.end();
                 ++sufixo) {
                pecaId = pecaBase + "-" + std::to_string(sufixo);
            }
            idsUsados.push_back(pecaId);
            const bool temNota = pecaComNotaPeloNome(copiado.nomeArquivo);
            int midiDetectado = 0;
            const bool detectada =
                temNota && detectarNotaNoNomeArquivo(copiado.nomeArquivo,
                                                     midiDetectado);
            const int notaPadrao = detectada ? midiDetectado : notaBaseMidi;
            Json item = Json::deObjeto();
            item.definir("id", Json::deTexto(pecaId));
            item.definir("nome",
                         Json::deTexto(nomePecaDe(copiado.nomeArquivo)));
            item.definir("arquivo", Json::deTexto(copiado.arquivo));
            item.definir("temNota", Json::deBool(temNota));
            item.definir("notaMidiPadrao", Json::deNumero(notaPadrao));
            lista.lista.push_back(std::move(item));
            if (temNota) {
                ++resultado.pecasComNota;
                resultado.detalhes.push_back(
                    copiado.nomeArquivo +
                    ": peça com nota, nota padrão " + nomeNota(notaPadrao) +
                    " (número MIDI " + std::to_string(notaPadrao) + ")" +
                    (detectada
                         ? ", detectada do nome do arquivo"
                         : ", usando a nota base que você informou"));
            }
        }
        manifesto.definir("pecas", std::move(lista));
    }

    const fs::path caminhoManifesto =
        pastaInstrumento / caminhoUtf8("instrumento.json");
    resultado.caminhoManifesto = caminhoManifesto.u8string();
    if (!escreverArquivoTexto(resultado.caminhoManifesto,
                              serializarJson(manifesto))) {
        desfazer();
        erro = "Não consegui gravar o instrumento.json do instrumento "
               "local. Nada foi registrado.";
        return false;
    }
    return true;
}

std::vector<std::string> instrumentosLocaisAusentes(
    const Projeto& projeto, const Catalogo& catalogo) {
    std::vector<std::string> ausentes;
    for (const InstrumentoProjeto& instrumento : projeto.instrumentos) {
        if (instrumento.instrumentoId.rfind("local-", 0) != 0) continue;
        if (catalogo.porId(instrumento.instrumentoId)) continue;
        const std::string nome = instrumento.nome.empty()
                                     ? instrumento.instrumentoId
                                     : instrumento.nome;
        if (std::find(ausentes.begin(), ausentes.end(), nome) ==
            ausentes.end()) {
            ausentes.push_back(nome);
        }
    }
    return ausentes;
}

// ==================================================================
// Deslizador numérico sem limite: faixa dinâmica
// ==================================================================
bool expandirFaixaDeslizante(FaixaDeslizante& faixa, int valor, int margem,
                             int passoExpansao) {
    if (faixa.minimo > faixa.maximo) std::swap(faixa.minimo, faixa.maximo);
    const long long margemSegura = std::max(0, margem);
    const long long passoSeguro = std::max(1, passoExpansao);
    bool mudou = false;
    // Ponta de cima foge antes de o valor encostar nela; valor
    // digitado além da faixa empurra a ponta até valor+margem.
    if (static_cast<long long>(valor) >
        static_cast<long long>(faixa.maximo) - margemSegura) {
        const long long novoMaximo = std::min<long long>(
            2147483647LL,
            std::max(static_cast<long long>(faixa.maximo) + passoSeguro,
                     static_cast<long long>(valor) + margemSegura));
        if (novoMaximo != faixa.maximo) {
            faixa.maximo = static_cast<int>(novoMaximo);
            mudou = true;
        }
    }
    if (static_cast<long long>(valor) <
        static_cast<long long>(faixa.minimo) + margemSegura) {
        const long long novoMinimo = std::max<long long>(
            -2147483648LL,
            std::min(static_cast<long long>(faixa.minimo) - passoSeguro,
                     static_cast<long long>(valor) - margemSegura));
        if (novoMinimo != faixa.minimo) {
            faixa.minimo = static_cast<int>(novoMinimo);
            mudou = true;
        }
    }
    return mudou;
}

FaixaDeslizante faixaDeslizanteParaValor(int minimoReferencia,
                                        int maximoReferencia, int valor,
                                        int margem, int passoExpansao) {
    FaixaDeslizante faixa{minimoReferencia, maximoReferencia};
    expandirFaixaDeslizante(faixa, valor, margem, passoExpansao);
    return faixa;
}

int limitarPassoDeslizador(int valorAnterior, int valorNovo,
                           int passoMaximo) {
    const long long passo = std::max(1, passoMaximo);
    const long long delta = static_cast<long long>(valorNovo) -
                            static_cast<long long>(valorAnterior);
    if (delta > passo) {
        return static_cast<int>(static_cast<long long>(valorAnterior) +
                                passo);
    }
    if (delta < -passo) {
        return static_cast<int>(static_cast<long long>(valorAnterior) -
                                passo);
    }
    return valorNovo;
}

bool ehRepeticaoDeTeclaDePasso(unsigned int teclaVirtual,
                               long long lParamTecla) {
    const bool teclaDePasso = teclaVirtual == 0x25 || // VK_LEFT
                              teclaVirtual == 0x26 || // VK_UP
                              teclaVirtual == 0x27 || // VK_RIGHT
                              teclaVirtual == 0x28 || // VK_DOWN
                              teclaVirtual == 0x21 || // VK_PRIOR (PageUp)
                              teclaVirtual == 0x22;   // VK_NEXT (PageDown)
    const bool repeticao = (lParamTecla & (1LL << 30)) != 0;
    return teclaDePasso && repeticao;
}

// ==================================================================
// Modelo
// ==================================================================
bool instrumentoAudivel(const Projeto& projeto, std::size_t indice);

std::vector<int> iniciosDoEvento(const Evento& evento) {
    std::vector<int> inicios;
    const int repeticoes = std::max(1, evento.repeticoes);
    const int total = std::min(repeticoes, kMaxEventosExpandidos + 1);
    inicios.reserve(static_cast<std::size_t>(total));
    for (int i = 0; i < total; ++i) {
        inicios.push_back(static_cast<int>(
            static_cast<long long>(evento.inicioMs) +
            static_cast<long long>(i) * evento.intervaloMs));
    }
    return inicios;
}

namespace {

// Fim bruto de um instrumento, sem teto: o maior fim entre os
// eventos dele (começo + (repetições-1) × intervalo + duração,
// duração pelo valor absoluto). Evento sem parar (repetições
// zero/negativa) conta o fim da primeira volta dele (começo +
// duração): é onde a música dele termina pra duração total, e
// nenhum outro evento encolhe isso.
struct FimBrutoInstrumento {
    long long fim = 0;
    bool temFinito = false;
    bool temSemParar = false;
};

FimBrutoInstrumento fimBrutoInstrumento(const InstrumentoProjeto& instrumento) {
    FimBrutoInstrumento resultado;
    for (const Evento& evento : instrumento.eventos) {
        if (evento.repeticoes <= 0) resultado.temSemParar = true;
        resultado.temFinito = true;
        const long long duracao =
            std::llabs(static_cast<long long>(evento.duracaoMs));
        const long long ultimoInicio =
            evento.repeticoes <= 0
                ? static_cast<long long>(evento.inicioMs)
                : static_cast<long long>(evento.inicioMs) +
                      static_cast<long long>(evento.repeticoes - 1) *
                          evento.intervaloMs;
        const long long maiorInicio =
            std::max(static_cast<long long>(evento.inicioMs), ultimoInicio);
        // Começo negativo enrola pro fim: o fim dele é pelo menos
        // a própria duração.
        resultado.fim =
            std::max(resultado.fim, std::max(maiorInicio + duracao, duracao));
    }
    return resultado;
}

// Duração total sem o teto interno: o maior fim entre os eventos
// de todos os instrumentos. Sem ciclo padrão e sem ciclo único:
// cada evento tem sua volta no contínuo, e a duração total é só
// onde a música termina.
long long duracaoCicloBrutaMs(const Projeto& projeto) {
    long long fim = 0;
    for (const InstrumentoProjeto& instrumento : projeto.instrumentos) {
        fim = std::max(fim, fimBrutoInstrumento(instrumento).fim);
    }
    return fim;
}

int enrolarNoCiclo(long long posicaoMs, int cicloMs) {
    long long resto = posicaoMs % cicloMs;
    if (resto < 0) resto += cicloMs;
    return static_cast<int>(resto);
}

} // namespace

int duracaoProjetoMs(const Projeto& projeto) {
    const long long bruta = duracaoCicloBrutaMs(projeto);
    if (bruta <= 0) return 0;
    return static_cast<int>(std::min<long long>(bruta, kMaxCicloMs));
}

bool duracaoEhCicloPadrao(const Projeto&) {
    // Não existe mais ciclo padrão: cada evento tem sua volta.
    return false;
}

bool duracaoAtingiuTeto(const Projeto& projeto) {
    return duracaoCicloBrutaMs(projeto) > kMaxCicloMs;
}

std::string formatarSegundosMs(long long milissegundos) {
    // Magnitude em unsigned pra não transbordar no menor long long.
    const unsigned long long magnitude =
        milissegundos < 0
            ? 0ULL - static_cast<unsigned long long>(milissegundos)
            : static_cast<unsigned long long>(milissegundos);
    std::string texto = milissegundos < 0 ? "-" : "";
    texto += std::to_string(magnitude / 1000);
    unsigned long long resto = magnitude % 1000;
    if (resto == 0) return texto;
    // Três casas exatas (o resto em ms), sem zero inútil no fim:
    // 700 -> "7", 750 -> "75", 705 -> "705", 70 -> "07", 7 -> "007".
    char fracao[4] = {static_cast<char>('0' + resto / 100),
                      static_cast<char>('0' + (resto / 10) % 10),
                      static_cast<char>('0' + resto % 10), '\0'};
    std::string casas(fracao);
    while (!casas.empty() && casas.back() == '0') casas.pop_back();
    texto += ",";
    texto += casas;
    return texto;
}

std::string fraseTerminaEmMs(long long milissegundos) {
    return "termina em " + formatarSegundosMs(milissegundos) +
           (milissegundos == 1000 ? " segundo" : " segundos") +
           ", que é igual a " + std::to_string(milissegundos) +
           (milissegundos == 1 ? " milissegundo" : " milissegundos");
}

int fimInstrumentoMs(const Projeto& projeto, std::size_t indice) {
    if (indice >= projeto.instrumentos.size()) return 0;
    const InstrumentoProjeto& instrumento = projeto.instrumentos[indice];
    if (instrumento.eventos.empty()) return 0;
    const long long fim = fimBrutoInstrumento(instrumento).fim;
    if (fim <= 0) return 0;
    return static_cast<int>(std::min<long long>(fim, kMaxCicloMs));
}

std::string fraseFimInstrumento(const Projeto& projeto, std::size_t indice) {
    std::string frase =
        fraseTerminaEmMs(fimInstrumentoMs(projeto, indice)) + ".";
    if (indice >= projeto.instrumentos.size() ||
        projeto.instrumentos[indice].eventos.empty()) {
        frase += " Ainda não tem nota ou batida neste instrumento.";
        return frase;
    }
    const FimBrutoInstrumento bruto =
        fimBrutoInstrumento(projeto.instrumentos[indice]);
    if (bruto.temSemParar) {
        frase += " Tem repetição sem parar, na volta independente "
                 "dela; o fim mostrado é o da primeira volta.";
    }
    if (bruto.fim > kMaxCicloMs) {
        frase += " Um valor muito grande bateu no teto interno de "
                 "segurança; o fim mostrado é o teto.";
    }
    return frase;
}

std::string fraseDuracaoTotalProjeto(const Projeto& projeto) {
    std::string frase = "Duração total do projeto: " +
                        fraseTerminaEmMs(duracaoProjetoMs(projeto)) + ".";
    if (duracaoAtingiuTeto(projeto)) {
        frase += " Um valor muito grande bateu no teto interno de "
                 "segurança; a duração mostrada é o teto.";
    }
    return frase;
}

std::string textoLinhaDuracaoProjeto(const Projeto& projeto) {
    if (duracaoProjetoMs(projeto) == 0) {
        return fraseDuracaoTotalProjeto(projeto) +
               " Projeto vazio: o tamanho do beat é definido pelo "
               "último som que termina. Adicione um instrumento e uma "
               "nota ou batida.";
    }
    return fraseDuracaoTotalProjeto(projeto) +
           " É onde a música termina, definido pelo último som que "
           "termina (começo, repetições, intervalo e duração de cada "
           "nota ou batida). No Tocar continuamente, cada nota ou "
           "batida tem sua volta independente, no seu próprio tempo.";
}

std::vector<int> iniciosNoCiclo(const Evento& evento, int cicloMs) {
    std::vector<int> posicoes;
    if (cicloMs <= 0) return posicoes;
    if (evento.repeticoes > 0) {
        const int total =
            std::min(evento.repeticoes, kMaxEventosExpandidos + 1);
        posicoes.reserve(static_cast<std::size_t>(total));
        for (int i = 0; i < total; ++i) {
            const long long bruto =
                static_cast<long long>(evento.inicioMs) +
                static_cast<long long>(i) * evento.intervaloMs;
            posicoes.push_back(enrolarNoCiclo(bruto, cicloMs));
        }
        return posicoes;
    }
    // Repetições zero/negativa: sem parar até o fim do projeto
    // (exportação/tocar uma vez), no passo do próprio evento.
    // Passo mínimo audível de 10 ms quando o intervalo é zero;
    // intervalo negativo anda no mesmo passo, em valor absoluto.
    const long long passo = evento.intervaloMs != 0
                                ? std::llabs(static_cast<long long>(
                                      evento.intervaloMs))
                                : 10;
    long long primeiro = evento.inicioMs;
    if (primeiro < 0) primeiro = enrolarNoCiclo(primeiro, cicloMs);
    for (long long pos = primeiro; pos < cicloMs; pos += passo) {
        posicoes.push_back(static_cast<int>(pos));
        if (static_cast<int>(posicoes.size()) > kMaxEventosExpandidos) break;
    }
    return posicoes;
}

VoltaEvento voltaDoEvento(const Evento& evento) {
    VoltaEvento volta;
    const long long duracao =
        std::llabs(static_cast<long long>(evento.duracaoMs));
    if (evento.repeticoes <= 0) {
        volta.semParar = true;
        volta.passoMs = evento.intervaloMs != 0
                            ? std::llabs(static_cast<long long>(
                                  evento.intervaloMs))
                            : 10;
        volta.voltaMs = volta.passoMs;
        return volta;
    }
    const long long ultimoInicio =
        static_cast<long long>(evento.inicioMs) +
        static_cast<long long>(evento.repeticoes - 1) * evento.intervaloMs;
    const long long maiorInicio =
        std::max(static_cast<long long>(evento.inicioMs), ultimoInicio);
    volta.voltaMs = std::max<long long>(1, std::max(maiorInicio + duracao,
                                                    duracao));
    volta.passoMs = volta.voltaMs;
    return volta;
}

namespace {

// Menor k tal que base + k*passo >= limite (passo > 0), sem
// transbordar com valores enormes.
long long primeiroK(long long base, long long passo, long long limite) {
    if (base >= limite) {
        // Anda pra trás até passar do limite, se der.
        const long long atras = (base - limite) / passo;
        return -atras;
    }
    const long long falta = limite - base;
    return (falta + passo - 1) / passo;
}

} // namespace

std::vector<long long> iniciosEventoNaJanela(const Evento& evento,
                                             long long inicioJanelaMs,
                                             long long fimJanelaMs) {
    std::vector<long long> inicios;
    if (fimJanelaMs <= inicioJanelaMs) return inicios;
    const long long duracao =
        std::max<long long>(1, std::llabs(static_cast<long long>(
                                   evento.duracaoMs)));
    // Ocorrência cruza a janela se começa antes do fim dela e
    // termina depois do começo dela.
    const long long menorInicio = inicioJanelaMs - duracao;
    const VoltaEvento volta = voltaDoEvento(evento);
    if (volta.semParar) {
        const long long passo = std::max<long long>(1, volta.passoMs);
        long long k = primeiroK(evento.inicioMs, passo, menorInicio + 1);
        for (;; ++k) {
            // k foi calculado pra cair perto da janela: o produto
            // cabe em 64 bits.
            const long long inicio = evento.inicioMs + k * passo;
            if (inicio >= fimJanelaMs) break;
            if (inicio > menorInicio) {
                inicios.push_back(inicio);
                if (static_cast<int>(inicios.size()) >
                    kMaxEventosExpandidos) {
                    break;
                }
            }
        }
        return inicios;
    }
    // Finito: a sequência inteira repete a cada volta dele. As
    // posições dentro da volta são os inícios brutos enrolados na
    // volta (começo negativo/intervalo negativo enrolam nela).
    const long long voltaMs = std::max<long long>(1, volta.voltaMs);
    const int repeticoes =
        std::min(evento.repeticoes, kMaxEventosExpandidos + 1);
    std::vector<long long> posicoes;
    posicoes.reserve(static_cast<std::size_t>(repeticoes));
    for (int i = 0; i < repeticoes; ++i) {
        const long long bruto =
            static_cast<long long>(evento.inicioMs) +
            static_cast<long long>(i) * evento.intervaloMs;
        long long resto = bruto % voltaMs;
        if (resto < 0) resto += voltaMs;
        posicoes.push_back(resto);
    }
    // Voltas que cruzam a janela: da volta anterior ao começo até
    // a volta do fim, no máximo algumas (a janela do fluxo é
    // curta; janela enorme é limitada pelo teto de ocorrências).
    const long long primeiraVolta =
        (menorInicio - voltaMs) / voltaMs - 1;
    for (long long v = primeiraVolta;; ++v) {
        const long long base = v * voltaMs; // perto da janela: cabe
        if (base >= fimJanelaMs) break;
        for (const long long posicao : posicoes) {
            const long long inicio = base + posicao;
            if (inicio > menorInicio && inicio < fimJanelaMs) {
                inicios.push_back(inicio);
                if (static_cast<int>(inicios.size()) >
                    kMaxEventosExpandidos) {
                    return inicios;
                }
            }
        }
    }
    std::sort(inicios.begin(), inicios.end());
    return inicios;
}

EstimativaRenderizacao estimarRenderizacao(const Projeto& projeto,
                                           long long janelaMs,
                                           bool exportacaoInteira) {
    EstimativaRenderizacao estimativa;
    const long long janela = std::max<long long>(0, janelaMs);
    for (std::size_t i = 0; i < projeto.instrumentos.size(); ++i) {
        if (!exportacaoInteira && !instrumentoAudivel(projeto, i)) continue;
        for (const Evento& evento : projeto.instrumentos[i].eventos) {
            const std::vector<long long> inicios =
                iniciosEventoNaJanela(evento, 0, std::max<long long>(1, janela));
            estimativa.ocorrencias +=
                static_cast<long long>(inicios.size());
            const long long duracao =
                std::min<long long>(
                    std::llabs(static_cast<long long>(evento.duracaoMs)),
                    std::max<long long>(1, janela));
            const long long quadrosPorOcorrencia =
                std::min<long long>(duracao, kMaxCicloMs) * kSampleRate /
                1000;
            estimativa.quadrosSomados +=
                static_cast<long long>(inicios.size()) *
                quadrosPorOcorrencia;
            if (estimativa.ocorrencias > kMaxEventosExpandidos ||
                estimativa.quadrosSomados > 400000000LL) {
                estimativa.atingiuTeto = true;
            }
        }
    }
    if (duracaoAtingiuTeto(projeto)) estimativa.atingiuTeto = true;
    return estimativa;
}

int contagemEventosExpandidos(const Projeto& projeto,
                              bool exportacaoInteira) {
    const int cicloMs = duracaoProjetoMs(projeto);
    long long total = 0;
    for (std::size_t i = 0; i < projeto.instrumentos.size(); ++i) {
        if (!exportacaoInteira && !instrumentoAudivel(projeto, i)) continue;
        for (const Evento& evento : projeto.instrumentos[i].eventos) {
            total += static_cast<long long>(
                iniciosNoCiclo(evento, cicloMs).size());
            if (total > kMaxEventosExpandidos) {
                return kMaxEventosExpandidos + 1;
            }
        }
    }
    return static_cast<int>(total);
}

bool projetoExcedeTeto(const Projeto& projeto, bool exportacaoInteira) {
    return duracaoCicloBrutaMs(projeto) > kMaxCicloMs ||
           contagemEventosExpandidos(projeto, exportacaoInteira) >
               kMaxEventosExpandidos;
}

bool instrumentoAudivel(const Projeto& projeto, std::size_t indice) {
    if (indice >= projeto.instrumentos.size()) return false;
    switch (projeto.modo) {
        case ModoSelecao::Tudo: return true;
        case ModoSelecao::SomenteSelecionados:
            return projeto.instrumentos[indice].tocar;
        case ModoSelecao::SomenteUm:
            return static_cast<int>(indice) == projeto.indiceSomente;
    }
    return true;
}

double fatorPitch(int midiAmostrado, int midiAlvo) {
    return std::pow(2.0, (midiAlvo - midiAmostrado) / 12.0);
}

std::string nomeNota(int midi) {
    static const char* nomes[12] = {
        "dó", "dó sustenido", "ré", "ré sustenido", "mi", "fá",
        "fá sustenido", "sol", "sol sustenido", "lá", "lá sustenido", "si",
    };
    const int classe = ((midi % 12) + 12) % 12;
    const int oitava = (midi - classe) / 12 - 1;
    return std::string(nomes[classe]) + " " + std::to_string(oitava);
}

bool analisarNotaDigitada(const std::string& texto, int& midi) {
    // Dobra acento e caixa: "DÓ Sustenido 4", "do sustenido 4" e
    // "dó sustenido 4" são a mesma nota. Hífen e sublinhado viram
    // espaço ("sol-sustenido2" também vale).
    std::string dobrado = dobrarTexto(aparar(texto));
    for (std::size_t i = 0; i < dobrado.size(); ++i) {
        // Hífen/sublinhado depois de letra é separador
        // ("sol-sustenido2"); no começo ou depois de espaço é o
        // sinal do número ("-5", "dó -1") e fica.
        if ((dobrado[i] == '-' || dobrado[i] == '_') && i > 0 &&
            dobrado[i - 1] >= 'a' && dobrado[i - 1] <= 'z') {
            dobrado[i] = ' ';
        }
    }
    dobrado = aparar(dobrado);
    if (dobrado.empty()) return false;

    auto lerInteiroFinal = [](const std::string& trecho, std::size_t& pos,
                              long long& valor) -> bool {
        // Inteiro com sinal opcional a partir de pos; consome tudo.
        std::size_t p = pos;
        bool negativo = false;
        if (p < trecho.size() && (trecho[p] == '+' || trecho[p] == '-')) {
            negativo = trecho[p] == '-';
            ++p;
        }
        if (p >= trecho.size() || trecho[p] < '0' || trecho[p] > '9') {
            return false;
        }
        long long lido = 0;
        while (p < trecho.size() && trecho[p] >= '0' && trecho[p] <= '9') {
            lido = lido * 10 + (trecho[p] - '0');
            if (lido > 1000000) return false; // oitava/MIDI absurdo
            ++p;
        }
        if (p != trecho.size()) return false;
        valor = negativo ? -lido : lido;
        pos = p;
        return true;
    };

    // Número MIDI puro.
    {
        std::size_t pos = 0;
        long long valor = 0;
        if (lerInteiroFinal(dobrado, pos, valor)) {
            midi = static_cast<int>(valor);
            return true;
        }
    }

    // Nome da nota: português ou letra inglesa, acidente opcional
    // (sustenido/bemol/# /b) e a oitava no fim.
    const struct {
        const char* nome;
        int semitom;
    } nomes[] = {{"sol", 7}, {"do", 0}, {"re", 2}, {"mi", 4},
                 {"fa", 5},  {"la", 9}, {"si", 11}, {"c", 0},
                 {"d", 2},   {"e", 4},  {"f", 5},  {"g", 7},
                 {"a", 9},   {"b", 11}};
    for (const auto& candidato : nomes) {
        const std::size_t tamanho = std::strlen(candidato.nome);
        if (dobrado.compare(0, tamanho, candidato.nome) != 0) continue;
        std::size_t pos = tamanho;
        // Depois do nome tem que vir acidente, espaço ou a oitava:
        // "dorme 4" não é dó. Exceção: o "b" de bemol colado
        // ("db4", "réb4"), quando depois dele vem a oitava.
        if (pos < dobrado.size() && dobrado[pos] >= 'a' &&
            dobrado[pos] <= 'z' &&
            !(dobrado[pos] == 'b' && pos + 1 < dobrado.size() &&
              ((dobrado[pos + 1] >= '0' && dobrado[pos + 1] <= '9') ||
               dobrado[pos + 1] == ' '))) {
            continue;
        }
        while (pos < dobrado.size() && dobrado[pos] == ' ') ++pos;
        int acidente = 0;
        const struct {
            const char* palavra;
            int valor;
        } acidentes[] = {{"sustenido", 1}, {"bemol", -1}};
        bool achouPalavra = false;
        for (const auto& acidentePalavra : acidentes) {
            const std::size_t tam = std::strlen(acidentePalavra.palavra);
            if (dobrado.compare(pos, tam, acidentePalavra.palavra) == 0) {
                acidente = acidentePalavra.valor;
                pos += tam;
                achouPalavra = true;
                break;
            }
        }
        if (!achouPalavra && pos < dobrado.size() && dobrado[pos] == '#') {
            acidente = 1;
            ++pos;
        } else if (!achouPalavra && pos < dobrado.size() &&
                   dobrado[pos] == 'b' && pos + 1 < dobrado.size() &&
                   ((dobrado[pos + 1] >= '0' && dobrado[pos + 1] <= '9') ||
                    dobrado[pos + 1] == ' ' || dobrado[pos + 1] == '-')) {
            // "db4"/"ré b 4": bemol. O "b" solto sem oitava depois
            // não entra aqui e a leitura falha no fim.
            acidente = -1;
            ++pos;
        }
        while (pos < dobrado.size() && dobrado[pos] == ' ') ++pos;
        long long oitava = 0;
        if (!lerInteiroFinal(dobrado, pos, oitava)) continue;
        midi = static_cast<int>((oitava + 1) * 12 + candidato.semitom +
                                acidente);
        return true;
    }
    return false;
}

FaixaDeslizante extensaoNotas(const InstrumentoDef& def) {
    if (def.notas.empty()) return {36, 84}; // dó 2 até dó 6
    int minimo = def.notas[0].midi;
    int maximo = def.notas[0].midi;
    for (const NotaAmostrada& nota : def.notas) {
        minimo = std::min(minimo, nota.midi);
        maximo = std::max(maximo, nota.midi);
    }
    if (minimo == maximo) {
        // Uma nota amostrada só: duas oitavas pra cada lado por
        // pitch-shift, senão o deslizador não anda.
        return {minimo - 24, maximo + 24};
    }
    return {minimo, maximo};
}

FaixaDeslizante extensaoNotaPeca(const Peca& peca) {
    if (peca.temExtensaoNota) {
        return {std::min({peca.notaMinima, peca.notaMaxima, peca.midiBase}),
                std::max({peca.notaMinima, peca.notaMaxima, peca.midiBase})};
    }
    return {peca.midiBase - 24, peca.midiBase + 24};
}

int notaInicialNaExtensao(const FaixaDeslizante& extensao, int preferida) {
    return std::max(extensao.minimo, std::min(extensao.maximo, preferida));
}

// ==================================================================
// Síntese de reserva
// ==================================================================
namespace {

double frequenciaMidi(int midi) {
    // Teto de engenharia só pra nota digitada absurda não gerar
    // frequência infinita na síntese; o valor no campo fica intacto.
    const int seguro = std::max(-24, std::min(156, midi));
    return 440.0 * std::pow(2.0, (seguro - 69) / 12.0);
}

bool contem(const std::string& texto, const char* trecho) {
    return texto.find(trecho) != std::string::npos;
}

// Ruído determinístico simples (mesma sequência em toda renderização).
struct Ruido {
    std::uint32_t estado = 22222;
    float proximo() {
        estado = estado * 1664525u + 1013904223u;
        return static_cast<float>((estado >> 9) & 0x7FFFFF) / 4194304.0f - 1.0f;
    }
};

} // namespace

Amostra sintetizarMelodico(const std::string& tipo, int midi, int duracaoMs,
                           bool sustenta) {
    Amostra amostra;
    amostra.taxa = kSampleRate;
    amostra.canais = 1;
    const int quadros = static_cast<int>(
        std::min<long long>(60000, std::max(1, duracaoMs)) *
        kSampleRate / 1000);
    amostra.dados.assign(static_cast<std::size_t>(quadros), 0.0f);
    const double freq = frequenciaMidi(midi);
    const bool orgao = contem(tipo, "orgao") || contem(tipo, "organ");
    const bool pad = contem(tipo, "pad");
    const bool sino = contem(tipo, "sino") || contem(tipo, "bell");
    const bool corda = contem(tipo, "corda") || contem(tipo, "string") ||
                       contem(tipo, "violao") || contem(tipo, "guitarra");
    for (int i = 0; i < quadros; ++i) {
        const double t = static_cast<double>(i) / kSampleRate;
        double valor = 0.0;
        if (orgao || sustenta) {
            valor = std::sin(2 * kPi * freq * t) +
                    0.5 * std::sin(2 * kPi * freq * 2 * t) +
                    0.25 * std::sin(2 * kPi * freq * 3 * t) +
                    0.12 * std::sin(2 * kPi * freq * 4 * t);
            valor *= 0.45;
        } else if (pad) {
            const double ataque = std::min(1.0, t / 0.25);
            valor = ataque *
                    (std::sin(2 * kPi * freq * t) +
                     0.6 * std::sin(2 * kPi * freq * 1.003 * t) +
                     0.3 * std::sin(2 * kPi * freq * 2 * t)) *
                    0.35;
        } else if (sino) {
            const double decaimento = std::exp(-t * 2.2);
            valor = decaimento *
                    (std::sin(2 * kPi * freq * t) +
                     0.6 * std::sin(2 * kPi * freq * 2.76 * t) +
                     0.3 * std::sin(2 * kPi * freq * 5.4 * t)) *
                    0.4;
        } else if (corda) {
            const double decaimento = std::exp(-t * 1.4);
            double soma = 0.0;
            for (int harmonico = 1; harmonico <= 8; ++harmonico) {
                soma += std::sin(2 * kPi * freq * harmonico * t) / harmonico;
            }
            valor = decaimento * soma * 0.5;
        } else {
            // Piano: harmônicos com decaimento, mais rápido nos agudos.
            const double decaimento = std::exp(-t * 2.8);
            valor = decaimento *
                    (std::sin(2 * kPi * freq * t) +
                     0.55 * std::sin(2 * kPi * freq * 2 * t) *
                         std::exp(-t * 2.0) +
                     0.25 * std::sin(2 * kPi * freq * 3 * t) *
                         std::exp(-t * 3.0) +
                     0.1 * std::sin(2 * kPi * freq * 4 * t) *
                         std::exp(-t * 4.0)) *
                    0.55;
        }
        // Ataque curtíssimo pra não clicar no começo.
        const double ataque = std::min(1.0, i / (0.003 * kSampleRate));
        amostra.dados[static_cast<std::size_t>(i)] =
            static_cast<float>(valor * ataque);
    }
    return amostra;
}

Amostra sintetizarPeca(const std::string& pecaId, int midi, int duracaoMs) {
    Amostra amostra;
    amostra.taxa = kSampleRate;
    amostra.canais = 1;
    const int quadros = static_cast<int>(
        std::min<long long>(60000, std::max(1, duracaoMs)) *
        kSampleRate / 1000);
    amostra.dados.assign(static_cast<std::size_t>(quadros), 0.0f);
    Ruido ruido;
    float ruidoAnterior = 0.0f;
    double fase = 0.0;
    for (int i = 0; i < quadros; ++i) {
        const double t = static_cast<double>(i) / kSampleRate;
        double valor = 0.0;
        if (pecaId == "caixa" || contem(pecaId, "snare")) {
            valor = std::exp(-t * 28.0) * ruido.proximo() * 0.7 +
                    std::exp(-t * 45.0) *
                        std::sin(2 * kPi * 190.0 * t) * 0.5;
        } else if (contem(pecaId, "hihat") || contem(pecaId, "chimbal")) {
            const bool aberto = contem(pecaId, "aberto") || contem(pecaId, "open");
            const float atual = ruido.proximo();
            const float agudo = atual - ruidoAnterior; // passa-altas simples
            ruidoAnterior = atual;
            valor = std::exp(-t * (aberto ? 9.0 : 70.0)) * agudo * 0.45;
        } else if (pecaId == "808" || contem(pecaId, "808")) {
            const double freq = frequenciaMidi(midi);
            valor = std::exp(-t * 3.2) * std::sin(2 * kPi * freq * t) * 0.9 +
                    std::exp(-t * 60.0) * ruido.proximo() * 0.15;
        } else if (contem(pecaId, "timbal") || contem(pecaId, "tom")) {
            const double freqAlvo = frequenciaMidi(midi);
            const double freq = freqAlvo * (1.0 + 0.6 * std::exp(-t * 30.0));
            fase += 2 * kPi * freq / kSampleRate;
            valor = std::exp(-t * 9.0) * std::sin(fase) * 0.85;
        } else {
            // Bumbo (e qualquer peça desconhecida): seno que desce.
            const double freq = 45.0 + 95.0 * std::exp(-t * 55.0);
            fase += 2 * kPi * freq / kSampleRate;
            valor = std::exp(-t * 11.0) * std::sin(fase) * 0.95 +
                    std::exp(-t * 90.0) * ruido.proximo() * 0.2;
        }
        const double ataque = std::min(1.0, i / (0.001 * kSampleRate));
        amostra.dados[static_cast<std::size_t>(i)] =
            static_cast<float>(valor * ataque);
    }
    return amostra;
}

// ==================================================================
// Preparação preguiçosa do projeto + renderização
// ==================================================================
namespace {

bool instrumentoVaiSoar(const Projeto& projeto, std::size_t indice,
                        bool exportacaoInteira) {
    const InstrumentoProjeto& instrumento = projeto.instrumentos[indice];
    if (instrumento.eventos.empty()) return false;
    return exportacaoInteira || instrumentoAudivel(projeto, indice);
}

std::vector<std::string> idsDoProjeto(const Projeto& projeto) {
    std::vector<std::string> ids;
    for (const InstrumentoProjeto& instrumento : projeto.instrumentos) {
        if (std::find(ids.begin(), ids.end(), instrumento.instrumentoId) ==
            ids.end()) {
            ids.push_back(instrumento.instrumentoId);
        }
    }
    return ids;
}

} // namespace

std::vector<std::string> instrumentosDoProjetoNaoCarregados(
    const Catalogo& catalogo, const Projeto& projeto,
    bool exportacaoInteira) {
    std::vector<std::string> ids;
    for (std::size_t i = 0; i < projeto.instrumentos.size(); ++i) {
        if (!instrumentoVaiSoar(projeto, i, exportacaoInteira)) continue;
        const std::string& id = projeto.instrumentos[i].instrumentoId;
        const InstrumentoDef* def = catalogo.porId(id);
        if (!def || def->samplesTentados) continue;
        if (std::find(ids.begin(), ids.end(), id) == ids.end()) {
            ids.push_back(id);
        }
    }
    return ids;
}

std::vector<std::string> prepararInstrumentosDoProjeto(
    const Catalogo& catalogo, const Projeto& projeto,
    bool exportacaoInteira) {
    // Todos os instrumentos do projeto ficam protegidos do descarte
    // durante reprodução/exportação, mesmo os fora da seleção: eles
    // podem voltar a soar no próximo ciclo sem reler o disco.
    const std::vector<std::string> protegidos = idsDoProjeto(projeto);
    std::vector<std::string> avisos;
    for (std::size_t i = 0; i < projeto.instrumentos.size(); ++i) {
        if (!instrumentoVaiSoar(projeto, i, exportacaoInteira)) continue;
        const ResultadoCargaInstrumento carga = garantirInstrumentoCarregado(
            catalogo, projeto.instrumentos[i].instrumentoId, protegidos);
        avisos.insert(avisos.end(), carga.avisos.begin(), carga.avisos.end());
    }
    return avisos;
}

namespace {

// Escolhe a fonte sonora de um evento: sample do cache quando
// existe (sem copiar: aponta pra amostra em RAM); senão, síntese de
// reserva guardada na própria fonte. Devolve também a nota em que a
// fonte foi gravada/gerada e os pontos de loop (em quadros da fonte).
struct FonteEvento {
    const Amostra* amostra = nullptr;
    Amostra reserva;
    int midiFonte = 60;
    bool sustenta = false;
    std::size_t loopInicio = 0;
    std::size_t loopFim = 0; // 0 = sem loop
};

FonteEvento fonteDoEvento(const InstrumentoProjeto& instrumento,
                          const Evento& evento, const Catalogo& catalogo) {
    FonteEvento fonte;
    const InstrumentoDef* def = catalogo.porId(instrumento.instrumentoId);
    if (instrumento.categoria == "bateria") {
        const Peca* peca = def ? def->pecaPorId(evento.pecaId) : nullptr;
        if (peca && peca->carregada && !peca->amostra.vazia()) {
            fonte.amostra = &peca->amostra;
            fonte.midiFonte = peca->temNota ? peca->midiBase : evento.midi;
            return fonte;
        }
        const int midi = peca && peca->temNota ? evento.midi : 36;
        fonte.reserva = sintetizarPeca(
            evento.pecaId, midi,
            std::min(60000, std::abs(evento.duracaoMs)));
        fonte.amostra = &fonte.reserva;
        fonte.midiFonte = midi;
        return fonte;
    }
    // Melódico: nota amostrada mais próxima da nota pedida.
    if (def) {
        const NotaAmostrada* melhor = nullptr;
        int melhorDistancia = 1000;
        for (const NotaAmostrada& nota : def->notas) {
            if (!nota.carregada || nota.amostra.vazia()) continue;
            const int distancia = std::abs(nota.midi - evento.midi);
            if (distancia < melhorDistancia) {
                melhorDistancia = distancia;
                melhor = &nota;
            }
        }
        if (melhor) {
            fonte.amostra = &melhor->amostra;
            fonte.midiFonte = melhor->midi;
            fonte.sustenta = def->sustenta;
            if (def->sustenta && def->loopFimMs > def->loopInicioMs &&
                def->loopInicioMs >= 0) {
                fonte.loopInicio = static_cast<std::size_t>(
                    def->loopInicioMs * melhor->amostra.taxa / 1000);
                fonte.loopFim = static_cast<std::size_t>(
                    def->loopFimMs * melhor->amostra.taxa / 1000);
                if (fonte.loopFim > melhor->amostra.quadros()) {
                    fonte.loopFim = melhor->amostra.quadros();
                }
                if (fonte.loopFim <= fonte.loopInicio) fonte.loopFim = 0;
            }
            return fonte;
        }
    }
    const std::string tipo = def ? def->tipo : instrumento.instrumentoId;
    const bool sustenta = def ? def->sustenta : false;
    fonte.reserva = sintetizarMelodico(
        tipo, evento.midi, std::min(60000, std::abs(evento.duracaoMs)),
        sustenta);
    fonte.amostra = &fonte.reserva;
    fonte.midiFonte = evento.midi;
    fonte.sustenta = sustenta;
    return fonte;
}

// Soma as ocorrências de um evento numa janela da linha do tempo.
// ocorrencias são os inícios absolutos (ms) que cruzam a janela;
// cada instância é cortada na janela (instância que começou antes
// entra no meio, com o envelope dela). orcamentoQuadros é o teto de
// trabalho da renderização inteira: valor enorme (duração de
// 90000 ms repetindo a cada 1 ms, por exemplo) nunca trava nem
// fecha o aplicativo — quando o orçamento acaba, as instâncias
// mais antigas são as descartadas e o som continua.
void somarEventoJanela(std::vector<float>& mixagem,
                       long long janelaInicioMs,
                       std::size_t quadrosJanela,
                       const InstrumentoProjeto& instrumento,
                       const Evento& evento, const Catalogo& catalogo,
                       const std::vector<long long>& ocorrencias,
                       long long& orcamentoQuadros) {
    if (orcamentoQuadros <= 0 || quadrosJanela == 0 ||
        ocorrencias.empty()) {
        return;
    }
    const FonteEvento fonte = fonteDoEvento(instrumento, evento, catalogo);
    const Amostra& amostraFonte =
        fonte.reserva.vazia() ? *fonte.amostra : fonte.reserva;
    if (amostraFonte.vazia()) return;
    const double ganho = (instrumento.volume / 100.0) *
                         (instrumento.categoria == "bateria" ? 0.85 : 0.7);
    if (ganho == 0.0) return;
    const double passo = fatorPitch(fonte.midiFonte, evento.midi) *
                         static_cast<double>(amostraFonte.taxa) / kSampleRate;
    if (!std::isfinite(passo) || passo <= 0.0) return;
    const std::size_t quadrosFonte = amostraFonte.quadros();
    const int canaisFonte = amostraFonte.canais;
    const bool reverso = evento.duracaoMs < 0;
    const long long duracaoAbsMs =
        std::llabs(static_cast<long long>(evento.duracaoMs));
    const long long quadrosInstancia = std::max<long long>(
        1, duracaoAbsMs * kSampleRate / 1000);
    const std::size_t quadrosAtaque =
        static_cast<std::size_t>(0.003 * kSampleRate);
    const std::size_t quadrosRelease =
        static_cast<std::size_t>(0.06 * kSampleRate);
    // Teto de instâncias por evento e por janela: as mais recentes
    // mandam (ta-ta-ta denso continua soando, sem travar).
    const std::size_t kMaxInstanciasJanela = 8192;
    const std::size_t primeira =
        ocorrencias.size() > kMaxInstanciasJanela
            ? ocorrencias.size() - kMaxInstanciasJanela
            : 0;
    for (std::size_t indiceOcorrencia = primeira;
         indiceOcorrencia < ocorrencias.size(); ++indiceOcorrencia) {
        if (orcamentoQuadros <= 0) return;
        const long long inicioMs = ocorrencias[indiceOcorrencia];
        // Trecho da instância dentro da janela, em quadros dela.
        const long long deslocamentoMs = janelaInicioMs - inicioMs;
        long long iInicio = 0;
        if (deslocamentoMs > 0) {
            iInicio = deslocamentoMs * kSampleRate / 1000;
        }
        long long iFim = quadrosInstancia;
        const long long fimJanelaMs =
            janelaInicioMs +
            static_cast<long long>(quadrosJanela * 1000 / kSampleRate) + 1;
        const long long ateFimJanelaMs = fimJanelaMs - inicioMs;
        if (ateFimJanelaMs >= 0) {
            iFim = std::min(iFim, ateFimJanelaMs * kSampleRate / 1000 + 1);
        }
        if (iFim <= iInicio) continue;
        // Sem loop de sustentação, a instância acaba quando o
        // sample acaba: não anda quadro a quadro até a duração.
        if (!reverso && fonte.loopFim <= fonte.loopInicio) {
            const long long quadrosAteFimSample = static_cast<long long>(
                static_cast<double>(quadrosFonte) / passo) + 1;
            iFim = std::min(iFim, quadrosAteFimSample);
            if (iFim <= iInicio) continue;
        }
        if (reverso) {
            const long long quadrosAteFimSample = static_cast<long long>(
                static_cast<double>(quadrosFonte) / passo) + 1;
            iFim = std::min(iFim, quadrosAteFimSample);
            if (iFim <= iInicio) continue;
        }
        orcamentoQuadros -= (iFim - iInicio);
        const long long inicioQuadroJanela =
            (inicioMs - janelaInicioMs) * kSampleRate / 1000;
        for (long long i = iInicio; i < iFim; ++i) {
            const long long destinoQuadro = inicioQuadroJanela + i;
            if (destinoQuadro < 0 ||
                destinoQuadro >= static_cast<long long>(quadrosJanela)) {
                continue;
            }
            double posicao = reverso
                                 ? static_cast<double>(quadrosFonte - 1) -
                                       static_cast<double>(i) * passo
                                 : static_cast<double>(i) * passo;
            if (!reverso && fonte.loopFim > fonte.loopInicio &&
                posicao >= static_cast<double>(fonte.loopFim)) {
                const double tamanhoLoop = static_cast<double>(
                    fonte.loopFim - fonte.loopInicio);
                posicao = static_cast<double>(fonte.loopInicio) +
                          std::fmod(posicao -
                                        static_cast<double>(fonte.loopFim),
                                    tamanhoLoop);
            }
            if (posicao < 0.0 ||
                posicao >= static_cast<double>(quadrosFonte)) {
                continue;
            }
            const std::size_t indice = static_cast<std::size_t>(posicao);
            const double fracao = posicao - static_cast<double>(indice);
            const std::size_t proximo =
                std::min(indice + 1, quadrosFonte - 1);
            double envelope = 1.0;
            if (i < static_cast<long long>(quadrosAtaque)) {
                envelope = static_cast<double>(i) /
                           static_cast<double>(quadrosAtaque);
            }
            const long long restantes = quadrosInstancia - i;
            if (restantes < static_cast<long long>(quadrosRelease)) {
                envelope *= static_cast<double>(std::max<long long>(0, restantes)) /
                            static_cast<double>(quadrosRelease);
            }
            const std::size_t destino =
                static_cast<std::size_t>(destinoQuadro) * 2;
            for (int canal = 0; canal < 2; ++canal) {
                const int canalFonte = canaisFonte == 1 ? 0 : canal;
                const float a = amostraFonte.dados[indice * canaisFonte +
                                                    canalFonte];
                const float b = amostraFonte.dados[proximo * canaisFonte +
                                                    canalFonte];
                const double valor = a + (b - a) * fracao;
                mixagem[destino + canal] +=
                    static_cast<float>(valor * ganho * envelope);
            }
        }
    }
}

} // namespace

std::vector<float> renderizarJanela(const Projeto& projeto,
                                    const Catalogo& catalogo,
                                    long long inicioMs,
                                    long long duracaoJanelaMs,
                                    std::vector<std::string>* avisosCarga) {
    const std::vector<std::string> avisos =
        prepararInstrumentosDoProjeto(catalogo, projeto, false);
    if (avisosCarga) {
        avisosCarga->insert(avisosCarga->end(), avisos.begin(), avisos.end());
    }
    const long long janelaMs =
        std::max<long long>(0, std::min<long long>(duracaoJanelaMs, 60000));
    const std::size_t quadrosJanela =
        static_cast<std::size_t>(janelaMs * kSampleRate / 1000);
    std::vector<float> mixagem(quadrosJanela * 2, 0.0f);
    if (quadrosJanela == 0) return mixagem;
    // Orçamento de trabalho do pedaço: mesmo com valor absurdo, um
    // pedaço de 250 ms termina rápido e o fluxo nunca trava.
    long long orcamentoQuadros = 80000000LL;
    for (std::size_t i = 0; i < projeto.instrumentos.size(); ++i) {
        if (!instrumentoAudivel(projeto, i)) continue;
        const InstrumentoProjeto& instrumento = projeto.instrumentos[i];
        for (const Evento& evento : instrumento.eventos) {
            const std::vector<long long> ocorrencias =
                iniciosEventoNaJanela(evento, inicioMs,
                                      inicioMs + janelaMs);
            somarEventoJanela(mixagem, inicioMs, quadrosJanela, instrumento,
                              evento, catalogo, ocorrencias,
                              orcamentoQuadros);
        }
    }
    return mixagem;
}

std::vector<float> renderizar(const Projeto& projeto, const Catalogo& catalogo,
                              bool exportacaoInteira,
                              std::vector<std::string>* avisosCarga) {
    const std::vector<std::string> avisos = prepararInstrumentosDoProjeto(
        catalogo, projeto, exportacaoInteira);
    if (avisosCarga) {
        avisosCarga->insert(avisosCarga->end(), avisos.begin(), avisos.end());
    }
    const int totalMs = duracaoProjetoMs(projeto);
    // Cauda de 250 ms depois do fim, pra cauda do som respirar.
    const std::size_t quadros = static_cast<std::size_t>(
        (static_cast<long long>(totalMs) + 250) * kSampleRate / 1000);
    std::vector<float> mixagem(quadros * 2, 0.0f);
    long long orcamentoQuadros = 400000000LL;
    int orcamentoEventos = kMaxEventosExpandidos;
    for (std::size_t i = 0; i < projeto.instrumentos.size(); ++i) {
        if (!exportacaoInteira && !instrumentoAudivel(projeto, i)) continue;
        const InstrumentoProjeto& instrumento = projeto.instrumentos[i];
        for (const Evento& evento : instrumento.eventos) {
            if (orcamentoEventos <= 0) break;
            std::vector<long long> ocorrencias;
            for (const int posicao : iniciosNoCiclo(evento, totalMs)) {
                ocorrencias.push_back(posicao);
            }
            orcamentoEventos -= static_cast<int>(ocorrencias.size());
            somarEventoJanela(mixagem, 0, quadros, instrumento, evento,
                              catalogo, ocorrencias, orcamentoQuadros);
        }
    }
    float pico = 0.0f;
    for (const float valor : mixagem) pico = std::max(pico, std::fabs(valor));
    if (pico > 0.98f) {
        const float escala = 0.98f / pico;
        for (float& valor : mixagem) valor *= escala;
    }
    return mixagem;
}

// ==================================================================
// Exemplo
// ==================================================================
Projeto criarProjetoTesteInterno() {
    Projeto projeto;
    projeto.modo = ModoSelecao::Tudo;
    projeto.tocarContinuamente = true;

    InstrumentoProjeto piano;
    piano.instrumentoId = "piano";
    piano.nome = "Piano";
    piano.categoria = "melodico";
    piano.volume = 85;
    // Melodia em Ré menor, tempos diretos em milissegundos.
    const struct {
        int midi;
        int inicioMs;
        int duracaoMs;
    } melodia[] = {
        {62, 0, 480},    {65, 500, 480},  {69, 1000, 480}, {67, 1500, 480},
        {65, 2000, 480}, {62, 2500, 480}, {60, 3000, 480}, {62, 3500, 980},
        {62, 4500, 480}, {65, 5000, 480}, {69, 5500, 480}, {72, 6000, 480},
        {69, 6500, 480}, {67, 7000, 480}, {65, 7500, 480},
    };
    for (const auto& nota : melodia) {
        Evento evento;
        evento.midi = nota.midi;
        evento.inicioMs = nota.inicioMs;
        evento.duracaoMs = nota.duracaoMs;
        piano.eventos.push_back(evento);
    }
    projeto.instrumentos.push_back(piano);

    InstrumentoProjeto kit;
    kit.instrumentoId = "kit-trap";
    kit.nome = "Kit Trap";
    kit.categoria = "bateria";
    kit.volume = 90;
    auto batida = [&kit](const std::string& peca, int midi, int inicioMs,
                         int duracaoMs, int repeticoes, int intervaloMs) {
        Evento evento;
        evento.pecaId = peca;
        evento.midi = midi;
        evento.inicioMs = inicioMs;
        evento.duracaoMs = duracaoMs;
        evento.repeticoes = repeticoes;
        evento.intervaloMs = intervaloMs;
        kit.eventos.push_back(evento);
    };
    // Bumbo sincopado, caixa marcando, hi-hat fechado a cada 250 ms,
    // hi-hat aberto no fim de cada metade e 808 seguindo a melodia.
    batida("bumbo", 36, 0, 450, 1, 0);
    batida("bumbo", 36, 750, 450, 1, 0);
    batida("bumbo", 36, 2000, 450, 1, 0);
    batida("bumbo", 36, 2750, 450, 1, 0);
    batida("bumbo", 36, 4000, 450, 1, 0);
    batida("bumbo", 36, 4750, 450, 1, 0);
    batida("bumbo", 36, 6000, 450, 1, 0);
    batida("bumbo", 36, 6750, 450, 1, 0);
    batida("caixa", 36, 1000, 400, 4, 2000);
    batida("hihat-fechado", 36, 0, 120, 32, 250);
    batida("hihat-aberto", 36, 3750, 250, 2, 4000);
    batida("808", 38, 0, 950, 1, 0);
    batida("808", 41, 2000, 950, 1, 0);
    batida("808", 36, 4000, 950, 1, 0);
    batida("808", 38, 6000, 1950, 1, 0);
    projeto.instrumentos.push_back(kit);

    return projeto;
}

// ==================================================================
// Projeto em JSON
// ==================================================================
Json projetoParaJson(const Projeto& projeto) {
    Json raiz = Json::deObjeto();
    raiz.definir("versao", Json::deNumero(1));
    const char* modo = projeto.modo == ModoSelecao::SomenteSelecionados
                           ? "selecionados"
                           : projeto.modo == ModoSelecao::SomenteUm
                                 ? "somenteUm"
                                 : "tudo";
    raiz.definir("modoSelecao", Json::deTexto(modo));
    raiz.definir("indiceSomente", Json::deNumero(projeto.indiceSomente));
    raiz.definir("tocarContinuamente", Json::deBool(projeto.tocarContinuamente));
    Json instrumentos = Json::deLista();
    for (const InstrumentoProjeto& instrumento : projeto.instrumentos) {
        Json item = Json::deObjeto();
        item.definir("instrumento", Json::deTexto(instrumento.instrumentoId));
        item.definir("nome", Json::deTexto(instrumento.nome));
        item.definir("categoria", Json::deTexto(instrumento.categoria));
        item.definir("tocar", Json::deBool(instrumento.tocar));
        item.definir("volume", Json::deNumero(instrumento.volume));
        Json eventos = Json::deLista();
        for (const Evento& evento : instrumento.eventos) {
            Json ev = Json::deObjeto();
            if (!evento.pecaId.empty()) {
                ev.definir("peca", Json::deTexto(evento.pecaId));
            }
            ev.definir("midi", Json::deNumero(evento.midi));
            ev.definir("inicioMs", Json::deNumero(evento.inicioMs));
            ev.definir("duracaoMs", Json::deNumero(evento.duracaoMs));
            ev.definir("repeticoes", Json::deNumero(evento.repeticoes));
            ev.definir("intervaloMs", Json::deNumero(evento.intervaloMs));
            eventos.lista.push_back(std::move(ev));
        }
        item.definir("eventos", std::move(eventos));
        instrumentos.lista.push_back(std::move(item));
    }
    raiz.definir("instrumentos", std::move(instrumentos));
    return raiz;
}

bool projetoDeJson(const Json& json, Projeto& saida, std::string& erro) {
    if (json.tipo != Json::Tipo::Objeto) {
        erro = "o arquivo do projeto não é um objeto JSON";
        return false;
    }
    Projeto projeto;
    const std::string modo = json.textoDe("modoSelecao", "tudo");
    projeto.modo = modo == "selecionados" ? ModoSelecao::SomenteSelecionados
                   : modo == "somenteUm"  ? ModoSelecao::SomenteUm
                                          : ModoSelecao::Tudo;
    projeto.indiceSomente = json.inteiroDe("indiceSomente", -1);
    projeto.tocarContinuamente =
        json.boolDe("tocarContinuamente", json.boolDe("repetirLoop", false));
    const Json* instrumentos = json.campo("instrumentos");
    if (instrumentos && instrumentos->tipo == Json::Tipo::Lista) {
        for (const Json& item : instrumentos->lista) {
            InstrumentoProjeto instrumento;
            instrumento.instrumentoId = item.textoDe("instrumento");
            instrumento.nome = item.textoDe("nome", instrumento.instrumentoId);
            instrumento.categoria = item.textoDe("categoria", "melodico");
            instrumento.tocar = item.boolDe("tocar", true);
            instrumento.volume = item.inteiroDe("volume", 80);
            const Json* eventos = item.campo("eventos");
            if (eventos && eventos->tipo == Json::Tipo::Lista) {
                for (const Json& ev : eventos->lista) {
                    Evento evento;
                    evento.pecaId = ev.textoDe("peca");
                    // Negativos preservados como foram salvos.
                    evento.midi = ev.inteiroDe("midi", 60);
                    evento.inicioMs = ev.inteiroDe("inicioMs", 0);
                    evento.duracaoMs = ev.inteiroDe("duracaoMs", 500);
                    evento.repeticoes = ev.inteiroDe("repeticoes", 1);
                    evento.intervaloMs = ev.inteiroDe("intervaloMs", 0);
                    // Compatibilidade de leitura (JSON antigo): o
                    // campo "tocarSoUmaVez" não existe mais no modelo
                    // nem é salvo; se um projeto antigo o trazia
                    // marcado, as repetições efetivas viram 1 ao
                    // carregar. Desmarcado ou ausente: ignorado.
                    if (ev.boolDe("tocarSoUmaVez", false)) {
                        evento.repeticoes = 1;
                    }
                    instrumento.eventos.push_back(evento);
                }
            }
            projeto.instrumentos.push_back(std::move(instrumento));
        }
    }
    if (projeto.modo == ModoSelecao::SomenteUm &&
        (projeto.indiceSomente < 0 ||
         projeto.indiceSomente >=
             static_cast<int>(projeto.instrumentos.size()))) {
        projeto.modo = ModoSelecao::Tudo;
        projeto.indiceSomente = -1;
    }
    saida = std::move(projeto);
    return true;
}

bool salvarProjeto(const std::string& caminho, const Projeto& projeto,
                   std::string& erro) {
    if (!escreverArquivoTexto(caminho,
                              serializarJson(projetoParaJson(projeto)))) {
        erro = "não consegui salvar o projeto em " + caminho;
        return false;
    }
    return true;
}

bool abrirProjeto(const std::string& caminho, Projeto& saida,
                  std::string& erro) {
    bool ok = false;
    const std::string texto = lerArquivoTexto(caminho, ok);
    if (!ok) {
        erro = "não consegui abrir o projeto " + caminho;
        return false;
    }
    Json json;
    if (!analisarJson(texto, json, erro)) return false;
    return projetoDeJson(json, saida, erro);
}

} // namespace beat
