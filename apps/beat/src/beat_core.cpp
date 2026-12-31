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

std::string lerArquivoTexto(const std::string& caminho, bool& ok) {
    std::ifstream entrada(caminho, std::ios::binary);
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
    std::ofstream saida(caminho, std::ios::binary | std::ios::trunc);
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
        return static_cast<int>(std::llround(valor->numero));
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
    std::ifstream entrada(caminho, std::ios::binary);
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
    std::ofstream saida(caminho, std::ios::binary | std::ios::trunc);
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

bool carregarCatalogo(const std::string& pastaInstrumentos, Catalogo& saida,
                      std::vector<std::string>& avisos) {
    saida.instrumentos.clear();
    namespace fs = std::filesystem;
    std::error_code erroFs;
    if (!fs::is_directory(pastaInstrumentos, erroFs)) {
        avisos.push_back("pasta de instrumentos não encontrada: " +
                         pastaInstrumentos);
        return false;
    }
    std::vector<fs::path> manifestos;
    for (const auto& item :
         fs::recursive_directory_iterator(pastaInstrumentos, erroFs)) {
        if (item.is_regular_file(erroFs) &&
            item.path().filename() == "instrumento.json") {
            manifestos.push_back(item.path());
        }
    }
    std::sort(manifestos.begin(), manifestos.end());
    for (const fs::path& manifesto : manifestos) {
        bool ok = false;
        const std::string texto = lerArquivoTexto(manifesto.string(), ok);
        Json json;
        std::string erro;
        if (!ok || !analisarJson(texto, json, erro)) {
            avisos.push_back("manifesto ilegível, ignorado: " +
                             manifesto.string() +
                             (erro.empty() ? "" : " (" + erro + ")"));
            continue;
        }
        InstrumentoDef def;
        def.id = json.textoDe("id");
        def.nome = json.textoDe("nome", def.id);
        def.categoria = json.textoDe("categoria", "melodico");
        def.tipo = json.textoDe("tipo", def.id);
        def.sustenta = json.boolDe("sustenta", false);
        def.loopInicioMs = json.inteiroDe("loopInicioMs", 0);
        def.loopFimMs = json.inteiroDe("loopFimMs", 0);
        def.pasta = manifesto.parent_path().string();
        if (def.id.empty()) {
            avisos.push_back("manifesto sem id, ignorado: " + manifesto.string());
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
                if (!nota.arquivo.empty()) {
                    const std::string caminho =
                        (fs::path(def.pasta) / nota.arquivo).string();
                    std::string erroWav;
                    nota.carregada = lerWav(caminho, nota.amostra, erroWav);
                    if (!nota.carregada) avisos.push_back(erroWav);
                }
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
                peca.temNota = pecaJson.boolDe("temNota", false);
                peca.midiBase = pecaJson.inteiroDe("midiBase", 36);
                if (!peca.arquivo.empty()) {
                    const std::string caminho =
                        (fs::path(def.pasta) / peca.arquivo).string();
                    std::string erroWav;
                    peca.carregada = lerWav(caminho, peca.amostra, erroWav);
                    if (!peca.carregada) avisos.push_back(erroWav);
                }
                def.pecas.push_back(std::move(peca));
            }
        }
        saida.instrumentos.push_back(std::move(def));
    }
    std::sort(saida.instrumentos.begin(), saida.instrumentos.end(),
              [](const InstrumentoDef& a, const InstrumentoDef& b) {
                  if (a.categoria != b.categoria) return a.categoria < b.categoria;
                  return a.nome < b.nome;
              });
    return true;
}

// ==================================================================
// Modelo
// ==================================================================
bool instrumentoAudivel(const Projeto& projeto, std::size_t indice);

std::vector<int> iniciosDoEvento(const Evento& evento) {
    if (evento.tocarSoUmaVez) return {evento.inicioMs};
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

// Duração do ciclo sem o teto interno. Evento com repetições
// zero/negativa (sem parar) não define o ciclo; se nenhum evento
// finito definir, o ciclo padrão é 8000 ms.
long long duracaoCicloBrutaMs(const Projeto& projeto) {
    long long fim = 0;
    bool temFinito = false;
    bool temSemParar = false;
    for (const InstrumentoProjeto& instrumento : projeto.instrumentos) {
        for (const Evento& evento : instrumento.eventos) {
            const long long duracao = std::llabs(
                static_cast<long long>(evento.duracaoMs));
            if (evento.repeticoes <= 0 && !evento.tocarSoUmaVez) {
                temSemParar = true;
                continue;
            }
            temFinito = true;
            long long maiorInicio = evento.inicioMs;
            const long long ultimoInicio =
                evento.tocarSoUmaVez
                    ? evento.inicioMs
                    : static_cast<long long>(evento.inicioMs) +
                          static_cast<long long>(evento.repeticoes - 1) *
                              evento.intervaloMs;
            maiorInicio = std::max(maiorInicio, ultimoInicio);
            // Começo negativo enrola pro fim: ele sozinho define um
            // ciclo do tamanho da própria duração.
            fim = std::max(fim, std::max(maiorInicio + duracao, duracao));
        }
    }
    if (!temFinito && temSemParar) return 8000;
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

std::vector<int> iniciosNoCiclo(const Evento& evento, int cicloMs) {
    std::vector<int> posicoes;
    if (cicloMs <= 0) return posicoes;
    if (evento.tocarSoUmaVez) {
        // Uma única vez no começo definido, ignorando repetições e
        // intervalo (os valores ficam preservados no projeto).
        return {enrolarNoCiclo(evento.inicioMs, cicloMs)};
    }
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
    // Repetições zero/negativa: sem parar até preencher o ciclo.
    // Passo mínimo audível de 10 ms quando o intervalo não ajuda.
    const int passo = evento.intervaloMs > 0 ? evento.intervaloMs : 10;
    const int primeiro = enrolarNoCiclo(evento.inicioMs, cicloMs) % passo;
    for (int pos = primeiro; pos < cicloMs; pos += passo) {
        posicoes.push_back(pos);
        if (static_cast<int>(posicoes.size()) > kMaxEventosExpandidos) break;
    }
    return posicoes;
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
        "Dó", "Dó sustenido", "Ré", "Ré sustenido", "Mi", "Fá",
        "Fá sustenido", "Sol", "Sol sustenido", "Lá", "Lá sustenido", "Si",
    };
    const int classe = ((midi % 12) + 12) % 12;
    const int oitava = (midi - classe) / 12 - 1;
    return std::string(nomes[classe]) + " " + std::to_string(oitava);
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
    const int quadros = std::max(1, duracaoMs) * kSampleRate / 1000;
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
    const int quadros = std::max(1, duracaoMs) * kSampleRate / 1000;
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
// Renderização
// ==================================================================
namespace {

// Escolhe a fonte sonora de um evento: sample do catálogo quando
// existe; senão, síntese de reserva. Devolve também a nota em que a
// fonte foi gravada/gerada e os pontos de loop (em quadros da fonte).
struct FonteEvento {
    Amostra amostra;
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
            fonte.amostra = peca->amostra;
            fonte.midiFonte = peca->temNota ? peca->midiBase : evento.midi;
            return fonte;
        }
        const int midi = peca && peca->temNota ? evento.midi : 36;
        fonte.amostra = sintetizarPeca(
            evento.pecaId, midi,
            std::min(60000, std::abs(evento.duracaoMs)));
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
            fonte.amostra = melhor->amostra;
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
    fonte.amostra = sintetizarMelodico(
        tipo, evento.midi, std::min(60000, std::abs(evento.duracaoMs)),
        sustenta);
    fonte.midiFonte = evento.midi;
    fonte.sustenta = sustenta;
    return fonte;
}

void somarEvento(std::vector<float>& mixagem, std::size_t quadrosCiclo,
                 int cicloMs,
                 const InstrumentoProjeto& instrumento, const Evento& evento,
                 const Catalogo& catalogo, int& orcamentoEventos) {
    if (orcamentoEventos <= 0 || quadrosCiclo == 0) return;
    const FonteEvento fonte = fonteDoEvento(instrumento, evento, catalogo);
    if (fonte.amostra.vazia()) return;
    // Volume negativo inverte a fase; acima de 100 também vale. A
    // normalização no fim segura o pico sem mudar o valor digitado.
    const double ganho = (instrumento.volume / 100.0) *
                         (instrumento.categoria == "bateria" ? 0.85 : 0.7);
    if (ganho == 0.0) return;
    const double passo = fatorPitch(fonte.midiFonte, evento.midi) *
                         static_cast<double>(fonte.amostra.taxa) / kSampleRate;
    if (!std::isfinite(passo) || passo <= 0.0) return;
    const std::size_t quadrosFonte = fonte.amostra.quadros();
    const int canaisFonte = fonte.amostra.canais;
    // Duração negativa toca ao contrário pela duração absoluta.
    const bool reverso = evento.duracaoMs < 0;
    const long long duracaoAbsMs =
        std::llabs(static_cast<long long>(evento.duracaoMs));
    std::size_t quadrosSaida = static_cast<std::size_t>(
        std::max<long long>(1, duracaoAbsMs) * kSampleRate / 1000);
    // Teto de engenharia: uma instância não passa de um ciclo.
    quadrosSaida = std::min(quadrosSaida, quadrosCiclo);
    const std::size_t quadrosAtaque =
        static_cast<std::size_t>(0.003 * kSampleRate);
    const std::size_t quadrosRelease =
        static_cast<std::size_t>(0.06 * kSampleRate);
    for (const int inicioMs : iniciosNoCiclo(evento, cicloMs)) {
        if (orcamentoEventos <= 0) return;
        --orcamentoEventos;
        const std::size_t inicioQuadro = static_cast<std::size_t>(
            inicioMs * kSampleRate / 1000);
        double posicao = reverso
                             ? static_cast<double>(quadrosFonte - 1)
                             : 0.0; // em quadros da fonte
        for (std::size_t i = 0; i < quadrosSaida; ++i) {
            if (!reverso && posicao >= static_cast<double>(quadrosFonte)) {
                if (fonte.loopFim > fonte.loopInicio) {
                    posicao = static_cast<double>(fonte.loopInicio) +
                              std::fmod(posicao - static_cast<double>(fonte.loopFim),
                                        static_cast<double>(fonte.loopFim -
                                                            fonte.loopInicio));
                } else {
                    break; // sample acabou antes da duração: silêncio
                }
            }
            if (!reverso && fonte.loopFim > fonte.loopInicio &&
                posicao >= static_cast<double>(fonte.loopFim)) {
                posicao = static_cast<double>(fonte.loopInicio) +
                          std::fmod(posicao - static_cast<double>(fonte.loopFim),
                                    static_cast<double>(fonte.loopFim -
                                                        fonte.loopInicio));
            }
            if (reverso && posicao < 0.0) break;
            const std::size_t indice = static_cast<std::size_t>(
                std::max(0.0, std::min(posicao,
                                       static_cast<double>(quadrosFonte - 1))));
            const double fracao =
                std::max(0.0, std::min(1.0, posicao - static_cast<double>(indice)));
            const std::size_t proximo =
                std::min(indice + 1, quadrosFonte - 1);
            // Envelope: ataque curto e release curto no fim da duração,
            // pra cortar sem clicar.
            double envelope = 1.0;
            if (i < quadrosAtaque) {
                envelope = static_cast<double>(i) /
                           static_cast<double>(quadrosAtaque);
            }
            const std::size_t restantes = quadrosSaida - i;
            if (restantes < quadrosRelease) {
                envelope *= static_cast<double>(restantes) /
                            static_cast<double>(quadrosRelease);
            }
            // O que passa do fim do ciclo enrola pro começo, pra
            // batida presa no fim continuar no loop sem corte.
            const std::size_t destinoQuadro =
                (inicioQuadro + i) % quadrosCiclo;
            const std::size_t destino = destinoQuadro * 2;
            for (int canal = 0; canal < 2; ++canal) {
                const int canalFonte = canaisFonte == 1 ? 0 : canal;
                const float a = fonte.amostra.dados[indice * canaisFonte +
                                                    canalFonte];
                const float b = fonte.amostra.dados[proximo * canaisFonte +
                                                    canalFonte];
                const double valor = a + (b - a) * fracao;
                mixagem[destino + canal] +=
                    static_cast<float>(valor * ganho * envelope);
            }
            posicao += reverso ? -passo : passo;
        }
    }
}

} // namespace

std::vector<float> renderizar(const Projeto& projeto, const Catalogo& catalogo,
                              bool exportacaoInteira) {
    const int cicloMs = duracaoProjetoMs(projeto);
    const std::size_t quadrosCiclo = static_cast<std::size_t>(
        cicloMs * kSampleRate / 1000);
    // Cauda de 250 ms depois do ciclo, pra cauda do som respirar.
    const std::size_t quadros = quadrosCiclo +
                                static_cast<std::size_t>(250 * kSampleRate /
                                                         1000);
    std::vector<float> mixagem(quadros * 2, 0.0f);
    int orcamentoEventos = kMaxEventosExpandidos;
    for (std::size_t i = 0; i < projeto.instrumentos.size(); ++i) {
        // Exportar é sempre o projeto inteiro: seleção de audição e
        // caixas "Tocar este instrumento" só valem pra ouvir no app.
        if (!exportacaoInteira && !instrumentoAudivel(projeto, i)) continue;
        const InstrumentoProjeto& instrumento = projeto.instrumentos[i];
        for (const Evento& evento : instrumento.eventos) {
            somarEvento(mixagem, quadrosCiclo, cicloMs, instrumento, evento,
                        catalogo,
                        orcamentoEventos);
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
            ev.definir("tocarSoUmaVez", Json::deBool(evento.tocarSoUmaVez));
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
                    evento.tocarSoUmaVez =
                        ev.boolDe("tocarSoUmaVez", false);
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
