// Criar Música — Beat: interface Win32 nativa (controles padrão do
// Windows, navegável por TAB e legível pelo NVDA), no mesmo padrão
// do Som de Casa. Abre vazio: quem faz a batida é o João, começando
// pelo botão Adicionar instrumento. Todos os tempos são
// milissegundos diretos.
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <shobjidl.h> // IFileOpenDialog: escolher a pasta do pack
#include <dbghelp.h>  // minidump quando crashar (log/crash.dmp)

#pragma comment(lib, "dbghelp.lib")

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <atomic>
#include <exception>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "beat_core.h"

#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {

using namespace beat;

// ------------------------------------------------------------------
// Texto UTF-8 <-> UTF-16
// ------------------------------------------------------------------
std::wstring paraWide(const std::string& texto) {
    if (texto.empty()) return L"";
    const int tamanho = MultiByteToWideChar(
        CP_UTF8, 0, texto.c_str(), static_cast<int>(texto.size()), nullptr, 0);
    std::wstring resultado(static_cast<std::size_t>(tamanho), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, texto.c_str(),
                        static_cast<int>(texto.size()), resultado.data(),
                        tamanho);
    return resultado;
}

std::string paraUtf8(const std::wstring& texto) {
    if (texto.empty()) return "";
    const int tamanho = WideCharToMultiByte(
        CP_UTF8, 0, texto.c_str(), static_cast<int>(texto.size()), nullptr, 0,
        nullptr, nullptr);
    std::string resultado(static_cast<std::size_t>(tamanho), '\0');
    WideCharToMultiByte(CP_UTF8, 0, texto.c_str(),
                        static_cast<int>(texto.size()), resultado.data(),
                        tamanho, nullptr, nullptr);
    return resultado;
}

bool terminaCom(const std::wstring& texto, const std::wstring& fim) {
    if (texto.size() < fim.size()) return false;
    return _wcsicmp(texto.c_str() + texto.size() - fim.size(),
                    fim.c_str()) == 0;
}

std::wstring pastaDoExe() {
    wchar_t caminho[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, caminho, MAX_PATH);
    std::wstring resultado(caminho);
    const std::size_t barra = resultado.find_last_of(L"\\/");
    if (barra != std::wstring::npos) resultado.resize(barra);
    return resultado;
}

bool pastaExiste(const std::wstring& caminho) {
    const DWORD atributos = GetFileAttributesW(caminho.c_str());
    return atributos != INVALID_FILE_ATTRIBUTES &&
           (atributos & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool arquivoExiste(const std::wstring& caminho) {
    const DWORD atributos = GetFileAttributesW(caminho.c_str());
    return atributos != INVALID_FILE_ATTRIBUTES &&
           (atributos & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

// Instrumentos ao lado do exe (zip) ou na raiz do repo (desenvolvimento:
// build/Release/CriarMusicaBeat.exe -> ../../instrumentos).
std::wstring localizarInstrumentos() {
    const std::wstring exe = pastaDoExe();
    const std::wstring candidatas[] = {
        exe + L"\\instrumentos",
        exe + L"\\..\\..\\instrumentos",
        exe + L"\\..\\instrumentos",
        L"instrumentos",
    };
    for (const std::wstring& candidata : candidatas) {
        if (pastaExiste(candidata)) return candidata;
    }
    return candidatas[0];
}

// Instrumentos do computador do João (pack próprio importado):
// sempre ao lado do executável, fora do repositório e do zip.
std::wstring pastaInstrumentosLocais() {
    return pastaDoExe() + L"\\instrumentos-locais";
}

// ------------------------------------------------------------------
// Log em arquivo, do jeito que o João especificou: pasta "log" ao
// lado do executável, dentro dela o arquivo "log.log". A cada
// abertura do aplicativo o log.log é limpo e regravado do zero —
// só a sessão atual fica no arquivo, pra ele mandar o arquivo
// quando algo der errado. Uma linha por evento, com data e hora.
// Teto de segurança dentro da sessão (loop de erro não estoura o
// disco): ao passar de 5 MB o arquivo recomeça do zero com um
// aviso, mantendo os eventos mais recentes. Sem dados pessoais:
// caminhos de arquivo entram só pelo nome, nunca pela pasta do
// usuário.
// ------------------------------------------------------------------
std::wstring pastaLogs() { return pastaDoExe() + L"\\log"; }
std::wstring caminhoLog() { return pastaLogs() + L"\\log.log"; }

constexpr long long kLimiteLogBytes = 5 * 1024 * 1024; // teto da sessão
std::mutex g_logMutex;
std::FILE* g_logArquivo = nullptr;
long long g_logTamanho = 0;

// Chamado com o mutex do log já travado.
void aplicarTetoLogSePreciso() {
    if (!g_logArquivo || g_logTamanho < kLimiteLogBytes) return;
    std::fclose(g_logArquivo);
    g_logArquivo = nullptr;
    _wfopen_s(&g_logArquivo, caminhoLog().c_str(), L"wb");
    g_logTamanho = 0;
    if (g_logArquivo) {
        const char* aviso =
            "Log reiniciado pelo teto de seguranca da sessao "
            "(5 MB); os eventos anteriores desta abertura foram "
            "descartados.\r\n";
        std::fwrite(aviso, 1, std::strlen(aviso), g_logArquivo);
        std::fflush(g_logArquivo);
        g_logTamanho = static_cast<long long>(std::strlen(aviso));
    }
}

// A sessão anterior terminou sem fechamento normal (crash,
// travamento, fechamento brusco)? O log.log dela é a evidência:
// antes de limpar, copia pra log/crash-anterior.log. Fechamento
// normal grava "Aplicativo fechado" no fim; sem essa linha no
// fim do arquivo, a sessão anterior morreu no meio.
bool sessaoAnteriorSemFechamento() {
    std::FILE* arquivo = nullptr;
    _wfopen_s(&arquivo, caminhoLog().c_str(), L"rb");
    if (!arquivo) return false;
    std::fseek(arquivo, 0, SEEK_END);
    const long tamanho = std::ftell(arquivo);
    if (tamanho <= 0) {
        std::fclose(arquivo);
        return false;
    }
    const long ler = std::min<long>(tamanho, 65536);
    std::fseek(arquivo, tamanho - ler, SEEK_SET);
    std::string cauda(static_cast<std::size_t>(ler), '\0');
    const std::size_t lidos =
        std::fread(cauda.data(), 1, cauda.size(), arquivo);
    std::fclose(arquivo);
    cauda.resize(lidos);
    return cauda.find("Aplicativo fechado") == std::string::npos;
}

void abrirLog() {
    std::lock_guard<std::mutex> trava(g_logMutex);
    if (g_logArquivo) return;
    CreateDirectoryW(pastaLogs().c_str(), nullptr);
    if (sessaoAnteriorSemFechamento()) {
        CopyFileW(caminhoLog().c_str(),
                  (pastaLogs() + L"\\crash-anterior.log").c_str(), FALSE);
    }
    // Abriu, limpou: "wb" apaga o log da sessão anterior (a cópia
    // de evidência, quando houve morte sem fechamento, ficou em
    // crash-anterior.log).
    _wfopen_s(&g_logArquivo, caminhoLog().c_str(), L"wb");
    g_logTamanho = 0;
}

void registrarLog(const std::wstring& mensagem) {
    std::lock_guard<std::mutex> trava(g_logMutex);
    if (!g_logArquivo) return;
    SYSTEMTIME agora{};
    GetLocalTime(&agora);
    wchar_t carimbo[64] = {};
    swprintf_s(carimbo, L"[%04d-%02d-%02d %02d:%02d:%02d.%03d] ",
               agora.wYear, agora.wMonth, agora.wDay, agora.wHour,
               agora.wMinute, agora.wSecond, agora.wMilliseconds);
    const std::string linha = paraUtf8(std::wstring(carimbo) + mensagem) +
                              "\r\n";
    std::fwrite(linha.data(), 1, linha.size(), g_logArquivo);
    std::fflush(g_logArquivo); // sobrevive a travamento/fechamento brusco
    g_logTamanho += static_cast<long long>(linha.size());
    aplicarTetoLogSePreciso();
}

void fecharLog() {
    std::lock_guard<std::mutex> trava(g_logMutex);
    if (g_logArquivo) {
        std::fclose(g_logArquivo);
        g_logArquivo = nullptr;
    }
}

// ------------------------------------------------------------------
// Vigia de operação pesada: toda operação arriscada (renderizar,
// exportar, carregar instrumento, importar) é registrada ANTES de
// começar, com os números dela, e marcada aqui. Uma thread vigia
// olha a cada meio segundo: se a operação passar de 3 segundos sem
// terminar, grava no log que ela travou, com o que estava fazendo,
// e repete a cada 5 segundos enquanto durar. Assim, mesmo que o
// aplicativo feche no meio (como na renderização de 90000 ms que
// o João pegou), o log mostra onde foi — nunca termina seco.
// ------------------------------------------------------------------
std::mutex g_operacaoMutex;
std::wstring g_operacaoAtual;
ULONGLONG g_operacaoInicioTick = 0;
ULONGLONG g_operacaoUltimoAvisoTick = 0;
std::atomic<bool> g_vigiaRodando{false};
std::thread g_threadVigia;

bool iniciarOperacaoPesada(const std::wstring& descricao,
                           bool anunciar = true) {
    // Pedaço do contínuo (4 por segundo) não anuncia cada um, pra
    // não inundar o log: fica só marcado pra vigia, que registra
    // se travar. Operação pesada de verdade anuncia antes, com os
    // números dela. Pedaço silencioso não apaga a marca de uma
    // operação anunciada em andamento (ex.: carga de instrumento).
    if (anunciar) {
        registrarLog(L"Operacao pesada comecando: " + descricao);
    }
    std::lock_guard<std::mutex> trava(g_operacaoMutex);
    if (!anunciar && !g_operacaoAtual.empty()) return false;
    g_operacaoAtual = descricao;
    g_operacaoInicioTick = GetTickCount64();
    g_operacaoUltimoAvisoTick = 0;
    return true;
}

void encerrarOperacaoPesada() {
    std::wstring descricao;
    ULONGLONG duracaoMs = 0;
    {
        std::lock_guard<std::mutex> trava(g_operacaoMutex);
        descricao = g_operacaoAtual;
        if (!descricao.empty()) {
            duracaoMs = GetTickCount64() - g_operacaoInicioTick;
        }
        g_operacaoAtual.clear();
        g_operacaoInicioTick = 0;
    }
    if (!descricao.empty() && duracaoMs >= 1000) {
        registrarLog(L"Operacao pesada terminou em " +
                     std::to_wstring(duracaoMs) + L" ms: " + descricao);
    }
}

// RAII: marca no começo do escopo, desmarca em qualquer saída.
struct OperacaoPesada {
    explicit OperacaoPesada(const std::wstring& descricao,
                            bool anunciar = true)
        : marcou(iniciarOperacaoPesada(descricao, anunciar)) {}
    ~OperacaoPesada() {
        if (marcou) encerrarOperacaoPesada();
    }
    bool marcou;
    OperacaoPesada(const OperacaoPesada&) = delete;
    OperacaoPesada& operator=(const OperacaoPesada&) = delete;
};

std::wstring operacaoAtualTexto() {
    std::lock_guard<std::mutex> trava(g_operacaoMutex);
    return g_operacaoAtual;
}

void lacoVigia() {
    while (g_vigiaRodando.load()) {
        Sleep(500);
        std::wstring descricao;
        ULONGLONG decorridoMs = 0;
        bool avisar = false;
        {
            std::lock_guard<std::mutex> trava(g_operacaoMutex);
            if (g_operacaoAtual.empty()) continue;
            const ULONGLONG agora = GetTickCount64();
            decorridoMs = agora - g_operacaoInicioTick;
            if (decorridoMs >= 3000 &&
                (g_operacaoUltimoAvisoTick == 0 ||
                 agora - g_operacaoUltimoAvisoTick >= 5000)) {
                g_operacaoUltimoAvisoTick = agora;
                descricao = g_operacaoAtual;
                avisar = true;
            }
        }
        if (avisar) {
            registrarLog(
                L"VIGIA: operacao pesada travada ha " +
                std::to_wstring(decorridoMs / 1000) +
                L" segundos sem terminar: " + descricao +
                L" Se o aplicativo fechar agora, foi aqui.");
        }
    }
}

void iniciarVigia() {
    if (g_vigiaRodando.exchange(true)) return;
    g_threadVigia = std::thread(lacoVigia);
}

void pararVigia() {
    g_vigiaRodando.store(false);
    if (g_threadVigia.joinable()) g_threadVigia.join();
}

// Só o nome do arquivo, sem a pasta (que pode ter o nome do
// usuário): pro log não carregar dado pessoal.
std::wstring nomeArquivoSo(const std::wstring& caminho) {
    const std::size_t barra = caminho.find_last_of(L"\\/");
    return barra == std::wstring::npos ? caminho
                                       : caminho.substr(barra + 1);
}

// Se o aplicativo crashar, o log mostra onde foi: o tratador grava
// o código da exceção e o endereço (com o deslocamento dentro do
// executável) direto no log/log.log, sem mutex nem alocação — o
// processo pode estar no meio de qualquer operação —, descarrega
// em disco na hora e ainda grava um minidump em log/crash.dmp pra
// depurar depois. Cada linha normal do log também já é
// descarregada na hora (fflush), então a última operação antes do
// crash está no arquivo.
LONG WINAPI aoCrashar(EXCEPTION_POINTERS* excecao) {
    char linha[1024] = {};
    const DWORD codigo =
        excecao && excecao->ExceptionRecord
            ? excecao->ExceptionRecord->ExceptionCode
            : 0;
    const void* endereco =
        excecao && excecao->ExceptionRecord
            ? excecao->ExceptionRecord->ExceptionAddress
            : nullptr;
    const std::uintptr_t base =
        reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const std::uintptr_t deslocamento =
        reinterpret_cast<std::uintptr_t>(endereco) - base;
    SYSTEMTIME agora{};
    GetLocalTime(&agora);
    char operacao[256] = {};
    {
        // Sem mutex aqui (o processo pode ter morrido com ele
        // travado): lê a descrição da operação pesada em andamento
        // direto, do jeito que estiver.
        const std::wstring atual = g_operacaoAtual;
        WideCharToMultiByte(CP_UTF8, 0, atual.c_str(),
                            static_cast<int>(atual.size()), operacao,
                            sizeof(operacao) - 1, nullptr, nullptr);
    }
    const int tamanho = wsprintfA(
        linha,
        "[%04d-%02d-%02d %02d:%02d:%02d.%03d] CRASH: excecao nao "
        "tratada, codigo 0x%08lX, endereco %p (deslocamento "
        "%p dentro do executavel), thread %lu, operacao em "
        "andamento: %s. Minidump em log/crash.dmp.\r\n",
        agora.wYear, agora.wMonth, agora.wDay, agora.wHour,
        agora.wMinute, agora.wSecond, agora.wMilliseconds, codigo,
        endereco, reinterpret_cast<void*>(deslocamento),
        GetCurrentThreadId(),
        operacao[0] ? operacao : "(nenhuma registrada)");
    HANDLE arquivo = CreateFileW(caminhoLog().c_str(), FILE_APPEND_DATA,
                                 FILE_SHARE_READ, nullptr, OPEN_ALWAYS,
                                 FILE_ATTRIBUTE_NORMAL, nullptr);
    if (arquivo != INVALID_HANDLE_VALUE) {
        DWORD escritos = 0;
        WriteFile(arquivo, linha, static_cast<DWORD>(tamanho), &escritos,
                  nullptr);
        FlushFileBuffers(arquivo);
        CloseHandle(arquivo);
    }
    const std::wstring caminhoDump = pastaLogs() + L"\\crash.dmp";
    HANDLE dump = CreateFileW(caminhoDump.c_str(), GENERIC_WRITE, 0,
                              nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (dump != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION info{};
        info.ThreadId = GetCurrentThreadId();
        info.ExceptionPointers = excecao;
        info.ClientPointers = FALSE;
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(),
                          dump, MiniDumpNormal, &info, nullptr, nullptr);
        CloseHandle(dump);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

// Exceção C++ não tratada em qualquer thread (principal, carga,
// vigia) chama std::terminate, que NÃO passa pelo filtro de
// exceção do Windows: sem isto, o aplicativo fechava sem deixar
// nada no log. O tratador grava a operação em andamento e o
// minidump antes de abortar.
void aoTerminar() {
    registrarLog(
        L"CRASH: excecao C++ nao tratada (std::terminate) na thread " +
        std::to_wstring(GetCurrentThreadId()) +
        L". Operacao em andamento: " +
        (operacaoAtualTexto().empty() ? std::wstring(L"(nenhuma)")
                                      : operacaoAtualTexto()) +
        L". Minidump em log/crash.dmp.");
    const std::wstring caminhoDump = pastaLogs() + L"\\crash.dmp";
    HANDLE dump = CreateFileW(caminhoDump.c_str(), GENERIC_WRITE, 0,
                              nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (dump != INVALID_HANDLE_VALUE) {
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(),
                          dump, MiniDumpNormal, nullptr, nullptr,
                          nullptr);
        CloseHandle(dump);
    }
    std::abort();
}

// ------------------------------------------------------------------
// Reprodução com waveOut. Tocar uma vez/prévia: buffer inteiro.
// Tocar continuamente: fluxo em pedaços de 250 ms, cada nota ou
// batida na sua volta independente; alteração corta os buffers e
// entra na hora, na posição atual, sem voltar no player.
// ------------------------------------------------------------------
struct SlotReproducao {
    WAVEHDR cabecalho{};
    std::vector<std::int16_t> dados;
    bool naFila = false;
    long long inicioMs = 0; // posição deste pedaço na linha do tempo
    unsigned long geracao = 0; // geração em que foi enfileirado
};

struct Reproducao {
    HWAVEOUT saida = nullptr;
    SlotReproducao slots[4];
    bool tocando = false;
    bool continuo = false;
    // Geração da reprodução atual: cada início/parada avança. O
    // aviso de fim de buffer (MM_WOM_DONE) carrega a geração no
    // dwUser do cabeçalho; aviso velho, de uma reprodução já
    // parada, é ignorado em vez de fechar a reprodução nova que
    // reusou a mesma estrutura.
    unsigned long geracao = 0;
};

// Mensagens internas da janela (threads avisando a interface e
// reconstrução adiada).
constexpr UINT kMensagemCargaPronta = WM_APP + 1;
constexpr UINT kMensagemReconstruir = WM_APP + 3;

struct App {
    HWND window = nullptr;
    HWND statusLabel = nullptr;
    HWND duracaoLabel = nullptr;
    // Linha do fim de cada instrumento, na ordem do projeto, pra
    // atualizar junto com a linha da duração total a cada alteração
    // sem reconstruir a interface.
    std::vector<HWND> fimInstrumentoLabels;
    HFONT font = nullptr;

    Catalogo catalogo;
    std::vector<std::string> avisosCatalogo;
    Projeto projeto; // abre vazio, sem exemplo nenhum
    std::wstring statusTexto =
        L"Projeto vazio. Aperte Adicionar instrumento para começar.";

    bool painelAdicionarAberto = false;
    int categoriaAdicionar = 0; // 0 = melódico, 1 = bateria
    std::string instrumentoAdicionarId;
    int formatoExportacao = 0; // 0 = MP3, 1 = WAV

    // Painel "Adicionar instrumento do meu computador".
    bool painelLocalAberto = false;
    int categoriaLocal = 0; // 0 = melódico, 1 = bateria (kit)
    std::wstring nomeLocal;
    int notaBaseLocal = 60; // dó 4; na bateria vira 36 ao trocar
    std::vector<std::wstring> arquivosLocais; // WAVs escolhidos

    // Última duração total anunciada no status, pra anunciar de novo
    // só quando ela realmente mudar (sem tagarelar a cada tecla).
    int duracaoAnunciada = 0;
    bool duracaoAnunciadaValida = false;

    bool construindo = false;
    bool sincronizando = false;
    int scrollPos = 0;
    int contentHeight = 0;
    std::string chaveFoco;

    Reproducao reproducao;
    Reproducao previa;
    // Tocar continuamente em fluxo, com volta independente por
    // evento: não existe ciclo único do projeto. O som é gerado em
    // pedaços de 250 ms da linha do tempo (renderizarJanela), cada
    // nota/batida repetindo no seu próprio tempo — uma nunca pausa,
    // corta nem encolhe a outra, e valor enorme nunca materializa
    // um ciclo gigante de uma vez. projetoContinuo é a foto do
    // projeto que está soando; alterou qualquer valor, a foto troca
    // na hora (buffers cortados, posição mantida) e a nota antiga
    // para: troca, não camada.
    Projeto projetoContinuo;
    long long proximaPosicaoContinuoMs = 0; // próximo pedaço a gerar
    long long posicaoBaseContinuoMs = 0;    // posição no tick base
    ULONGLONG tickBaseContinuo = 0;

    // Carregamento preguiçoso: na abertura só os manifestos entram
    // (catálogo grande, abertura rápida). O WAV de um instrumento
    // carrega ao usar — adicionar ao projeto e prévia carregam numa
    // thread só, sem travar a interface, com "Carregando
    // instrumento..." no status (voz do NVDA) e "pronto" no fim.
    // Tocar/exportar esperam a carga antes de renderizar, sem
    // buraco; o contínuo adia o começo/re-render até ficar pronto.
    std::thread threadCarga;
    bool cargaEmAndamento = false;
    std::string cargaInstrumentoId;
    // Próxima carga esperando a atual terminar (adicionar um
    // segundo instrumento enquanto o primeiro ainda carrega não
    // pode travar a interface esperando na thread principal).
    std::string cargaPendenteId;
    std::wstring cargaInstrumentoNome;
    std::vector<std::string> cargaAvisos; // lido só depois do join
    std::wstring statusAposCarga;
    // Reconstrução da interface adiada pra depois da notificação
    // do controle que a pediu (ver reconstruir).
    bool reconstrucaoPendente = false;
    std::string reconstrucaoPendenteFoco;
    bool previaPendente = false;
    int previaPendenteInstrumento = -1;
    int previaPendenteEvento = -1;
    bool continuoAguardandoCarga = false;
};

App g_app;
// Serializa uso do catálogo: carga de WAVs numa thread e geração
// de pedaço do contínuo/renderização na interface nunca mexem no
// cache ao mesmo tempo.
std::mutex g_catalogoMutex;

void converterParaInt16(const std::vector<float>& estereo,
                        std::vector<std::int16_t>& dados) {
    dados.resize(estereo.size());
    for (std::size_t i = 0; i < estereo.size(); ++i) {
        const float limitado = std::max(-1.0f, std::min(1.0f, estereo[i]));
        dados[i] =
            static_cast<std::int16_t>(std::lround(limitado * 32767.0f));
    }
}

bool enfileirarSlot(Reproducao& reproducao, int indice) {
    SlotReproducao& slot = reproducao.slots[indice];
    slot.cabecalho = WAVEHDR{};
    slot.cabecalho.lpData = reinterpret_cast<LPSTR>(slot.dados.data());
    slot.cabecalho.dwBufferLength =
        static_cast<DWORD>(slot.dados.size() * sizeof(std::int16_t));
    slot.cabecalho.dwUser = reproducao.geracao;
    slot.geracao = reproducao.geracao;
    MMRESULT resultado = waveOutPrepareHeader(
        reproducao.saida, &slot.cabecalho, sizeof(slot.cabecalho));
    if (resultado != MMSYSERR_NOERROR) {
        registrarLog(L"ERRO ao preparar buffer de som (codigo " +
                     std::to_wstring(resultado) + L", " +
                     std::to_wstring(slot.dados.size()) +
                     L" amostras).");
        return false;
    }
    slot.naFila = true;
    resultado = waveOutWrite(reproducao.saida, &slot.cabecalho,
                             sizeof(slot.cabecalho));
    if (resultado != MMSYSERR_NOERROR) {
        registrarLog(L"ERRO ao enfileirar buffer de som (codigo " +
                     std::to_wstring(resultado) + L").");
        slot.naFila = false;
        waveOutUnprepareHeader(reproducao.saida, &slot.cabecalho,
                               sizeof(slot.cabecalho));
        return false;
    }
    return true;
}

void pararReproducao(Reproducao& reproducao) {
    // O estado SEMPRE volta ao zero, mesmo sem dispositivo aberto:
    // tocando=true com saida=nullptr era um estado morto do qual
    // nem desmarcar/marcar o contínuo nem o botão Tocar saíam — só
    // fechando e reabrindo o aplicativo.
    reproducao.tocando = false;
    reproducao.continuo = false;
    ++reproducao.geracao; // invalida avisos de fim já enfileirados
    if (!reproducao.saida) {
        for (SlotReproducao& slot : reproducao.slots) slot.naFila = false;
        return;
    }
    waveOutReset(reproducao.saida);
    for (SlotReproducao& slot : reproducao.slots) {
        slot.naFila = false;
        if (slot.cabecalho.dwFlags & WHDR_PREPARED) {
            waveOutUnprepareHeader(reproducao.saida, &slot.cabecalho,
                                   sizeof(slot.cabecalho));
        }
    }
    waveOutClose(reproducao.saida);
    reproducao.saida = nullptr;
    // Sem descartar mensagens MM_WOM_DONE da fila: o descarte
    // comia também o aviso da OUTRA reprodução (prévia x contínuo
    // compartilham a janela), e o slot dela nunca era reposto — o
    // contínuo parava sozinho mexendo nos controles. Aviso velho
    // agora é reconhecido pela geração no dwUser e ignorado.
}

bool iniciarReproducao(Reproducao& reproducao,
                       const std::vector<float>& estereo, bool continuo) {
    pararReproducao(reproducao);
    if (estereo.empty() || !g_app.window) return false;
    WAVEFORMATEX formato{};
    formato.wFormatTag = WAVE_FORMAT_PCM;
    formato.nChannels = 2;
    formato.nSamplesPerSec = kSampleRate;
    formato.wBitsPerSample = 16;
    formato.nBlockAlign = 4;
    formato.nAvgBytesPerSec = kSampleRate * 4;
    const MMRESULT abertura = waveOutOpen(
        &reproducao.saida, WAVE_MAPPER, &formato,
        reinterpret_cast<DWORD_PTR>(g_app.window), 0, CALLBACK_WINDOW);
    if (abertura != MMSYSERR_NOERROR) {
        registrarLog(L"ERRO ao abrir a saida de som (codigo " +
                     std::to_wstring(abertura) + L").");
        reproducao.saida = nullptr;
        reproducao.tocando = false;
        reproducao.continuo = false;
        return false;
    }
    ++reproducao.geracao;
    converterParaInt16(estereo, reproducao.slots[0].dados);
    reproducao.continuo = continuo;
    reproducao.tocando = true;
    if (!enfileirarSlot(reproducao, 0)) {
        pararReproducao(reproducao);
        return false;
    }
    (void)continuo; // contínuo é fluxo em pedaços, ver abaixo
    return true;
}

// ------------------------------------------------------------------
// Exportação: sempre o projeto inteiro, todos os instrumentos
// alinhados. MP3 pelo lame.exe ao lado do exe; WAV direto.
// ------------------------------------------------------------------
bool exportarArquivo(const Projeto& projeto, const Catalogo& catalogo,
                     const std::wstring& caminho, std::wstring& erro,
                     std::vector<std::string>* avisosCarga = nullptr) {
    // Renderizar carrega preguiçosamente o que falta antes, sem
    // buraco na exportação; em cache, não relê disco.
    std::vector<float> mixagem;
    {
        OperacaoPesada operacao(
            L"renderizar exportacao inteira, duracao total " +
            std::to_wstring(duracaoProjetoMs(projeto)) + L" ms para " +
            nomeArquivoSo(caminho));
        std::lock_guard<std::mutex> trava(g_catalogoMutex);
        mixagem = renderizar(projeto, catalogo, true, avisosCarga);
    }
    const bool mp3 = terminaCom(caminho, L".mp3");
    if (!mp3) {
        std::string erroWav;
        if (!escreverWav(paraUtf8(caminho), mixagem, kSampleRate, erroWav)) {
            erro = paraWide(erroWav);
            return false;
        }
        return true;
    }
    const std::wstring lame = pastaDoExe() + L"\\lame.exe";
    if (!arquivoExiste(lame)) {
        erro = L"Não encontrei o lame.exe ao lado do aplicativo, então não "
               L"consegui exportar em MP3. Você ainda pode exportar em WAV "
               L"escolhendo o formato WAV.";
        return false;
    }
    wchar_t pastaTemp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, pastaTemp);
    const std::wstring wavTemp =
        std::wstring(pastaTemp) + L"criar-musica-beat-" +
        std::to_wstring(GetCurrentProcessId()) + L"-" +
        std::to_wstring(GetTickCount64()) + L".wav";
    std::string erroWav;
    if (!escreverWav(paraUtf8(wavTemp), mixagem, kSampleRate, erroWav)) {
        erro = paraWide(erroWav);
        return false;
    }
    std::wstring comando = L"\"" + lame + L"\" -b 192 --quiet \"" + wavTemp +
                           L"\" \"" + caminho + L"\"";
    STARTUPINFOW inicio{};
    inicio.cb = sizeof(inicio);
    PROCESS_INFORMATION processo{};
    OperacaoPesada operacaoLame(L"converter para MP3 com o lame.exe (" +
                                nomeArquivoSo(caminho) + L")");
    const BOOL criou = CreateProcessW(
        nullptr, comando.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
        nullptr, nullptr, &inicio, &processo);
    if (!criou) {
        DeleteFileW(wavTemp.c_str());
        erro = L"Não consegui iniciar o lame.exe para gerar o MP3.";
        return false;
    }
    WaitForSingleObject(processo.hProcess, INFINITE);
    DWORD codigoSaida = 1;
    GetExitCodeProcess(processo.hProcess, &codigoSaida);
    CloseHandle(processo.hThread);
    CloseHandle(processo.hProcess);
    DeleteFileW(wavTemp.c_str());
    WIN32_FILE_ATTRIBUTE_DATA dados{};
    const bool gerou =
        GetFileAttributesExW(caminho.c_str(), GetFileExInfoStandard, &dados) &&
        (dados.nFileSizeHigh > 0 || dados.nFileSizeLow > 0);
    if (codigoSaida != 0 || !gerou) {
        erro = L"O lame.exe não conseguiu gerar o MP3.";
        return false;
    }
    return true;
}

// ------------------------------------------------------------------
// Catálogo e reservas de interface (quando a pasta falta ou está
// vazia, o app continua utilizável com síntese de reserva)
// ------------------------------------------------------------------
struct OpcaoInstrumento {
    std::string id;
    std::string nome;
};

std::vector<OpcaoInstrumento> opcoesInstrumento(const std::string& categoria) {
    std::vector<OpcaoInstrumento> opcoes;
    for (const InstrumentoDef* def : g_app.catalogo.daCategoria(categoria)) {
        // Local aparece com "(meu computador)" no nome, igual aos de
        // fábrica na mesma caixa de combinação.
        opcoes.push_back({def->id, nomeExibicaoInstrumento(*def)});
    }
    if (!opcoes.empty()) return opcoes;
    if (categoria == "bateria") {
        return {{"kit-trap", "Kit Trap"}};
    }
    return {{"piano", "Piano"},
            {"orgao", "Órgão"},
            {"pad", "Pad"},
            {"sino", "Sino"},
            {"corda", "Corda"}};
}

std::string nomeDoInstrumento(const std::string& id,
                              const std::string& categoria) {
    for (const OpcaoInstrumento& opcao : opcoesInstrumento(categoria)) {
        if (opcao.id == id) return opcao.nome;
    }
    const InstrumentoDef* def = g_app.catalogo.porId(id);
    return def ? nomeExibicaoInstrumento(*def) : id;
}

struct PecaUi {
    std::string id;
    std::string nome;
    bool temNota = false;
    int midiBase = 36; // notaMidiPadrao do manifesto
};

std::vector<PecaUi> pecasDoInstrumento(const InstrumentoProjeto& instrumento) {
    std::vector<PecaUi> pecas;
    const InstrumentoDef* def = g_app.catalogo.porId(instrumento.instrumentoId);
    if (def && !def->pecas.empty()) {
        for (const Peca& peca : def->pecas) {
            pecas.push_back({peca.id, peca.nome, peca.temNota, peca.midiBase});
        }
        return pecas;
    }
    if (!def && !instrumento.eventos.empty()) {
        // Instrumento do computador ausente nesta máquina: as peças
        // vêm das próprias batidas do projeto, pra caixa de
        // combinação não trocar a peça salva pela primeira da lista.
        for (const Evento& evento : instrumento.eventos) {
            if (evento.pecaId.empty()) continue;
            bool jaTem = false;
            for (const PecaUi& peca : pecas) {
                if (peca.id == evento.pecaId) jaTem = true;
            }
            if (jaTem) continue;
            const bool temNota =
                evento.pecaId.find("timbal") != std::string::npos ||
                evento.pecaId.find("808") != std::string::npos;
            pecas.push_back(
                {evento.pecaId, evento.pecaId, temNota, evento.midi});
        }
        if (!pecas.empty()) return pecas;
    }
    return {{"bumbo", "Bumbo", false, 36},
            {"caixa", "Caixa", false, 36},
            {"hihat-fechado", "Hi-hat fechado", false, 36},
            {"hihat-aberto", "Hi-hat aberto", false, 36},
            {"808", "808", true, 36},
            {"timbal", "Timbal", true, 45}};
}

bool pecaTemNota(const InstrumentoProjeto& instrumento,
                 const std::string& pecaId) {
    for (const PecaUi& peca : pecasDoInstrumento(instrumento)) {
        if (peca.id == pecaId) return peca.temNota;
    }
    return false;
}

std::wstring nomeExibicao(int indice) {
    return paraWide(g_app.projeto.instrumentos[static_cast<std::size_t>(indice)]
                        .nome) +
           L" " + std::to_wstring(indice + 1);
}

void SetStatus(const std::wstring& texto) {
    g_app.statusTexto = texto;
    if (g_app.statusLabel && IsWindow(g_app.statusLabel)) {
        SetWindowTextW(g_app.statusLabel, texto.c_str());
        NotifyWinEvent(EVENT_OBJECT_NAMECHANGE, g_app.statusLabel,
                       OBJID_CLIENT, CHILDID_SELF);
    }
}

const wchar_t* kStatusVazio =
    L"Projeto vazio. Aperte Adicionar instrumento para começar.";

// ------------------------------------------------------------------
// Duração total do projeto: linha própria, sempre atualizada, no
// formato "Duração total do projeto: termina em 1,7 segundos, que é
// igual a 1700 milissegundos" (frase do núcleo, testável). O número
// é onde a música termina (duracaoProjetoMs): o maior fim entre
// os eventos. No contínuo cada nota/batida tem sua volta
// independente; a duração total é só onde a música termina (e até
// onde a exportação grava). Cada instrumento também tem a sua linha de fim, no mesmo
// formato, pra encaixar os outros sem encaixar por cima. As linhas
// mudam a cada alteração, sem anunciar; o status anuncia só quando
// a duração muda de verdade e o João sai do campo (ou numa mudança
// estrutural: adicionar/remover/abrir), pra não tagarelar a cada
// tecla enquanto ele digita.
// ------------------------------------------------------------------
int duracaoTotalAtual() { return duracaoProjetoMs(g_app.projeto); }

std::wstring fraseDuracaoTotal() {
    return paraWide(fraseDuracaoTotalProjeto(g_app.projeto));
}

std::wstring textoLinhaDuracao() {
    return paraWide(textoLinhaDuracaoProjeto(g_app.projeto));
}

// Linha do fim dentro do instrumento, com o nome dele na frente pra
// leitura solta pelo NVDA não ficar sem dono: "Piano 1: termina em
// 1,7 segundos, que é igual a 1700 milissegundos."
std::wstring textoFimInstrumento(int instrumento) {
    return nomeExibicao(instrumento) + L": " +
           paraWide(fraseFimInstrumento(
               g_app.projeto, static_cast<std::size_t>(instrumento)));
}

void atualizarLinhaDuracao() {
    if (g_app.duracaoLabel && IsWindow(g_app.duracaoLabel)) {
        SetWindowTextW(g_app.duracaoLabel, textoLinhaDuracao().c_str());
    }
    const std::size_t total = std::min(
        g_app.fimInstrumentoLabels.size(), g_app.projeto.instrumentos.size());
    for (std::size_t i = 0; i < total; ++i) {
        HWND rotulo = g_app.fimInstrumentoLabels[i];
        if (rotulo && IsWindow(rotulo)) {
            SetWindowTextW(rotulo,
                           textoFimInstrumento(static_cast<int>(i)).c_str());
        }
    }
}

// Marca a duração atual como já anunciada (mudança estrutural já
// colocou a frase no status, ou a interface acabou de reconstruir).
void sincronizarDuracaoAnunciada() {
    g_app.duracaoAnunciada = duracaoTotalAtual();
    g_app.duracaoAnunciadaValida = true;
    atualizarLinhaDuracao();
}

void anunciarDuracaoSeMudou() {
    atualizarLinhaDuracao();
    const int atual = duracaoTotalAtual();
    if (g_app.duracaoAnunciadaValida && atual == g_app.duracaoAnunciada) {
        return;
    }
    g_app.duracaoAnunciada = atual;
    g_app.duracaoAnunciadaValida = true;
    SetStatus(fraseDuracaoTotal());
}

// Definida no fim do arquivo; a importação local recarrega o
// catálogo (fábrica + instrumentos-locais/) depois de registrar.
void carregarCatalogoApp();

// ------------------------------------------------------------------
// Controles: cada um na sua própria linha, rótulo antes, um por
// linha (regra do NVDA). A interface inteira é reconstruída a cada
// mudança de estrutura, preservando o foco pela chave do controle.
// ------------------------------------------------------------------
enum class TipoControle {
    Estatico,
    BotaoAdicionarInstrumento,
    ComboCategoria,
    ComboInstrumentoNovo,
    BotaoConfirmarAdicionar,
    BotaoCancelarAdicionar,
    BotaoAdicionarLocal,
    EditNomeLocal,
    ComboCategoriaLocal,
    EditNotaBaseLocal,
    BotaoEscolherArquivosLocais,
    BotaoEscolherPastaLocal,
    BotaoConfirmarLocal,
    BotaoCancelarLocal,
    CheckTocarInstrumento,
    TrackVolume,
    EditVolume,
    ComboPeca,
    TrackNota,
    EditNota,
    TrackCampo,
    EditCampo,
    BotaoRemoverEvento,
    BotaoAdicionarEvento,
    BotaoRemoverInstrumento,
    ComboQuais,
    CheckLoop,
    BotaoTocar,
    BotaoParar,
    ComboFormato,
    BotaoExportar,
    BotaoSalvar,
    BotaoAbrir,
    BotaoLimpar,
    BotaoAbrirLogs,
};

struct Controle {
    HWND hwnd = nullptr;
    int id = 0;
    TipoControle tipo = TipoControle::Estatico;
    std::string chave;
    int instrumento = -1;
    int evento = -1;
    std::string campo; // inicio, duracao, intervalo, repeticoes
    HWND rotulo = nullptr;
    HWND par = nullptr; // deslizador <-> campo numérico
    std::vector<std::string> opcoesIds;
    int ultimoValor = 0;
    // Deslizador numérico sem limite (repetições, ms, volume): a
    // faixa do controle expande conforme ele anda/digita, o valor
    // exato nunca é cortado. O de nota não: faixa é a extensão do
    // instrumento, fixa.
    bool semLimite = false;
    FaixaDeslizante faixa;
    int margemExpansao = 0;
    int passoExpansao = 1;
    int passoPagina = 1;
    // true entre o arrasto do mouse (TB_THUMBTRACK) e o soltar
    // (TB_ENDTRACK): só o fim do arrasto anuncia a duração nova no
    // status. Passo de teclado não anuncia, pra não interromper a
    // leitura do valor pelo NVDA a cada seta.
    bool arrastandoMouse = false;
    bool expansaoPendenteAnuncio = false;
    bool expansaoJaAnunciada = false;
};

std::vector<Controle> g_controles;
int g_proximoId = 1000;
int g_y = 0;

Controle* controlePorId(int id) {
    for (Controle& controle : g_controles) {
        if (controle.id == id) return &controle;
    }
    return nullptr;
}
Controle* controlePorHwnd(HWND hwnd) {
    for (Controle& controle : g_controles) {
        if (controle.hwnd == hwnd) return &controle;
    }
    return nullptr;
}
Controle* controlePorChave(const std::string& chave) {
    for (Controle& controle : g_controles) {
        if (controle.chave == chave) return &controle;
    }
    return nullptr;
}

int larguraConteudo() {
    RECT cliente{};
    GetClientRect(g_app.window, &cliente);
    return std::max(320, static_cast<int>(cliente.right) - 32);
}

int adicionarControle(const wchar_t* classe, const std::wstring& texto,
                      DWORD estilo, int altura, TipoControle tipo,
                      const std::string& chave, int instrumento = -1,
                      int evento = -1, const std::string& campo = "") {
    const int id = g_proximoId++;
    HWND hwnd = CreateWindowExW(
        0, classe, texto.c_str(), WS_CHILD | WS_VISIBLE | estilo, 16,
        g_y - g_app.scrollPos, larguraConteudo(), altura, g_app.window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    if (hwnd && g_app.font) {
        SendMessageW(hwnd, WM_SETFONT,
                     reinterpret_cast<WPARAM>(g_app.font), TRUE);
    }
    Controle controle;
    controle.hwnd = hwnd;
    controle.id = id;
    controle.tipo = tipo;
    controle.chave = chave;
    controle.instrumento = instrumento;
    controle.evento = evento;
    controle.campo = campo;
    g_controles.push_back(std::move(controle));
    g_y += altura + 8;
    return static_cast<int>(g_controles.size()) - 1;
}

int adicionarEstatico(const std::wstring& texto, int altura = 24) {
    return adicionarControle(L"STATIC", texto, SS_LEFT, altura,
                             TipoControle::Estatico, "");
}

int adicionarBotao(const std::wstring& texto, TipoControle tipo,
                   const std::string& chave, int instrumento = -1,
                   int evento = -1) {
    return adicionarControle(L"BUTTON", texto, BS_PUSHBUTTON | WS_TABSTOP, 36,
                             tipo, chave, instrumento, evento);
}

int adicionarCheck(const std::wstring& texto, bool marcado, TipoControle tipo,
                   const std::string& chave, int instrumento = -1,
                   int evento = -1) {
    const int indice = adicionarControle(
        L"BUTTON", texto, BS_AUTOCHECKBOX | WS_TABSTOP, 28, tipo, chave,
        instrumento, evento);
    SendMessageW(g_controles[static_cast<std::size_t>(indice)].hwnd,
                 BM_SETCHECK, marcado ? BST_CHECKED : BST_UNCHECKED, 0);
    return indice;
}

int adicionarCombo(const std::vector<std::wstring>& opcoes,
                   const std::vector<LPARAM>& dados, int selecionado,
                   TipoControle tipo, const std::string& chave,
                   int instrumento = -1, int evento = -1,
                   const std::vector<std::string>& opcoesIds = {}) {
    const int indice = adicionarControle(
        L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 200,
        tipo, chave, instrumento, evento);
    Controle& controle = g_controles[static_cast<std::size_t>(indice)];
    controle.opcoesIds = opcoesIds;
    // A altura da caixa fechada é a do controle; a lista abre pra baixo.
    SetWindowPos(controle.hwnd, nullptr, 16,
                 g_y - 8 - 200 - g_app.scrollPos, larguraConteudo(), 200,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    g_y -= 200 - 32; // na linha, a caixa fechada ocupa 32
    for (std::size_t i = 0; i < opcoes.size(); ++i) {
        SendMessageW(controle.hwnd, CB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(opcoes[i].c_str()));
        SendMessageW(controle.hwnd, CB_SETITEMDATA,
                     static_cast<WPARAM>(i),
                     i < dados.size() ? dados[i] : static_cast<LPARAM>(i));
    }
    if (!opcoes.empty()) {
        SendMessageW(controle.hwnd, CB_SETCURSEL,
                     static_cast<WPARAM>(std::max(
                         0, std::min(selecionado,
                                     static_cast<int>(opcoes.size()) - 1))),
                     0);
    }
    return indice;
}

// Deslizador em linha própria. semLimite = true pros valores
// numéricos (repetições, ms, volume): faixa de referência só é o
// ponto de partida, ela expande pra incluir o valor atual e continua
// expandindo conforme ele sobe/desce ou digita além — sem teto e
// sem piso. semLimite = false só pro de nota: faixa é a extensão do
// instrumento (grave até agudo), e valor salvo fora dela entra na
// faixa pra não ser mudado em silêncio ao abrir o projeto.
int adicionarTrack(const std::wstring& nome, int minimoReferencia,
                   int maximoReferencia, int valor, TipoControle tipo,
                   const std::string& chave, int instrumento, int evento,
                   const std::string& campo, bool semLimite,
                   int margemExpansao, int passoExpansao, int passoPagina) {
    const int indice = adicionarControle(
        TRACKBAR_CLASSW, nome, TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 32, tipo,
        chave, instrumento, evento, campo);
    Controle& controle = g_controles[static_cast<std::size_t>(indice)];
    controle.ultimoValor = valor;
    controle.semLimite = semLimite;
    controle.margemExpansao = margemExpansao;
    controle.passoExpansao = passoExpansao;
    controle.passoPagina = passoPagina;
    controle.faixa = semLimite
                         ? faixaDeslizanteParaValor(minimoReferencia,
                                                    maximoReferencia, valor,
                                                    margemExpansao,
                                                    passoExpansao)
                         : FaixaDeslizante{std::min(minimoReferencia, valor),
                                           std::max(maximoReferencia, valor)};
    SendMessageW(controle.hwnd, TBM_SETRANGEMIN, FALSE, controle.faixa.minimo);
    SendMessageW(controle.hwnd, TBM_SETRANGEMAX, TRUE, controle.faixa.maximo);
    SendMessageW(controle.hwnd, TBM_SETLINESIZE, 0, 1);
    SendMessageW(controle.hwnd, TBM_SETPAGESIZE, 0, passoPagina);
    SendMessageW(controle.hwnd, TBM_SETPOS, TRUE, valor);
    return indice;
}

int adicionarEdit(const std::wstring& texto, TipoControle tipo,
                  const std::string& chave, int instrumento, int evento,
                  const std::string& campo) {
    return adicionarControle(
        L"EDIT", texto, WS_BORDER | WS_TABSTOP | ES_LEFT | ES_AUTOHSCROLL, 30,
        tipo, chave, instrumento, evento, campo);
}

void ligarPar(int indiceTrack, int indiceEdit, int indiceRotulo) {
    Controle& track = g_controles[static_cast<std::size_t>(indiceTrack)];
    Controle& edit = g_controles[static_cast<std::size_t>(indiceEdit)];
    track.par = edit.hwnd;
    track.rotulo = g_controles[static_cast<std::size_t>(indiceRotulo)].hwnd;
    edit.par = track.hwnd;
    edit.rotulo = track.rotulo;
}

// Rótulos com o valor atual, pra leitura pelo NVDA.
std::wstring rotuloVolume(int instrumento) {
    const InstrumentoProjeto& inst =
        g_app.projeto.instrumentos[static_cast<std::size_t>(instrumento)];
    return L"Volume do " + nomeExibicao(instrumento) + L": " +
           std::to_wstring(inst.volume) + L" por cento";
}

std::wstring rotuloNota(int instrumento, int evento) {
    const Evento& ev = g_app.projeto
                           .instrumentos[static_cast<std::size_t>(instrumento)]
                           .eventos[static_cast<std::size_t>(evento)];
    const bool bateria = g_app.projeto
                             .instrumentos[static_cast<std::size_t>(instrumento)]
                             .categoria == "bateria";
    return std::wstring(bateria ? L"Batida " : L"Nota ") +
           std::to_wstring(evento + 1) + L" do " + nomeExibicao(instrumento) +
           L", nota: " + paraWide(nomeNota(ev.midi)) + L" (número MIDI " +
           std::to_wstring(ev.midi) + L")";
}

struct SpecCampo {
    const char* campo;
    const wchar_t* rotulo;
    const wchar_t* unidade;
    // Faixa de referência do deslizador: só o ponto de partida.
    // Todos estes valores são sem teto e sem piso — a faixa expande
    // conforme ele anda com as setas ou digita além, negativos
    // incluídos, e o campo ao lado guarda o valor exato.
    int minimoReferencia;
    int maximoReferencia;
    int margemExpansao;
    int passoExpansao;
    int passoPagina;
};

const SpecCampo kCampos[] = {
    {"inicio", L"Começa em", L"milissegundos", -16000, 60000, 500, 16000, 10},
    {"duracao", L"Duração", L"milissegundos", -16000, 16000, 500, 16000, 10},
    {"repeticoes", L"Repetições, quantas vezes toca (1 é uma única vez)",
     L"vezes", -64, 64, 4, 64, 10},
    {"intervalo", L"Intervalo entre repetições", L"milissegundos", -8000,
     16000, 500, 16000, 10},
};

int valorCampo(const Evento& evento, const std::string& campo) {
    if (campo == "inicio") return evento.inicioMs;
    if (campo == "duracao") return evento.duracaoMs;
    if (campo == "repeticoes") return evento.repeticoes;
    return evento.intervaloMs;
}

void definirCampo(Evento& evento, const std::string& campo, int valor) {
    // Sem clamp nenhum: negativo é aceito como foi digitado, o
    // limite é o João. Quem protege a renderização são os tetos
    // internos do núcleo, sem mudar o valor do campo.
    if (campo == "inicio") evento.inicioMs = valor;
    if (campo == "duracao") evento.duracaoMs = valor;
    if (campo == "repeticoes") evento.repeticoes = valor;
    if (campo == "intervalo") evento.intervaloMs = valor;
}

std::wstring rotuloCampo(int instrumento, int evento, const SpecCampo& spec) {
    const Evento& ev = g_app.projeto
                           .instrumentos[static_cast<std::size_t>(instrumento)]
                           .eventos[static_cast<std::size_t>(evento)];
    const bool bateria = g_app.projeto
                             .instrumentos[static_cast<std::size_t>(instrumento)]
                             .categoria == "bateria";
    return std::wstring(bateria ? L"Batida " : L"Nota ") +
           std::to_wstring(evento + 1) + L" do " + nomeExibicao(instrumento) +
           L", " + spec.rotulo + L": " +
           std::to_wstring(valorCampo(ev, spec.campo)) + L" " + spec.unidade;
}

std::string chaveInst(int instrumento, const std::string& sufixo) {
    return "inst" + std::to_string(instrumento) + "-" + sufixo;
}
std::string chaveEv(int instrumento, int evento, const std::string& sufixo) {
    return chaveInst(instrumento,
                     "ev" + std::to_string(evento) + "-" + sufixo);
}

// Extensão do deslizador de nota deste evento: melódico vai da nota
// amostrada mais grave à mais aguda do manifesto; timbal/808 vai da
// extensão declarada da peça ou da nota base ± duas oitavas. Sem
// manifesto (reserva ou pack ausente), dó 2 até dó 6 no melódico e
// nota base ± duas oitavas na peça.
FaixaDeslizante extensaoNotaEvento(int instrumento, int evento) {
    const InstrumentoProjeto& inst =
        g_app.projeto.instrumentos[static_cast<std::size_t>(instrumento)];
    const Evento& ev = inst.eventos[static_cast<std::size_t>(evento)];
    const InstrumentoDef* def = g_app.catalogo.porId(inst.instrumentoId);
    if (inst.categoria == "bateria") {
        if (def) {
            if (const Peca* peca = def->pecaPorId(ev.pecaId)) {
                return extensaoNotaPeca(*peca);
            }
        }
        for (const PecaUi& peca : pecasDoInstrumento(inst)) {
            if (peca.id == ev.pecaId) {
                return {peca.midiBase - 24, peca.midiBase + 24};
            }
        }
        return {ev.midi - 24, ev.midi + 24};
    }
    if (def) return extensaoNotas(*def);
    return {36, 84};
}

void construirInterface() {
    g_y = 12;
    g_app.fimInstrumentoLabels.clear();
    adicionarEstatico(L"Criar Música — Beat", 28);
    const int indiceStatus = adicionarEstatico(g_app.statusTexto, 72);
    g_app.statusLabel =
        g_controles[static_cast<std::size_t>(indiceStatus)].hwnd;
    const int indiceDuracao = adicionarEstatico(textoLinhaDuracao(), 88);
    g_app.duracaoLabel =
        g_controles[static_cast<std::size_t>(indiceDuracao)].hwnd;
    int totalLocais = 0;
    for (const InstrumentoDef& def : g_app.catalogo.instrumentos) {
        if (def.local) ++totalLocais;
    }
    adicionarEstatico(
        L"Instrumentos encontrados: " +
            std::to_wstring(g_app.catalogo.instrumentos.size()) +
            L", sendo " + std::to_wstring(totalLocais) +
            L" do seu computador" +
            (g_app.catalogo.instrumentos.empty()
                 ? L". Sem a pasta instrumentos, uso sons de reserva pra "
                   L"nunca ficar mudo."
                 : L". A abertura lê só esta lista, pra abrir rápido: "
                   L"cada instrumento carrega os sons dele quando você "
                   L"adiciona, ouve a prévia, toca ou exporta."),
        40);
    adicionarEstatico(
        L"Repetições, começo, duração, intervalo e volume são sem "
        L"limite: o deslizador sobe e desce à vontade, sem teto e sem "
        L"piso, e o campo de edição ao lado guarda o valor exato — "
        L"digitar além expande a faixa do deslizador, nada é cortado. "
        L"Valores negativos são aceitos: intervalo zero ou negativo "
        L"prende a repetição no ta-ta-ta, repetições zero ou negativa "
        L"repete sem parar no tempo da própria nota ou batida, "
        L"duração negativa toca ao contrário e "
        L"volume negativo inverte a fase. O deslizador de nota é "
        L"outra coisa: ele escolhe a nota do grave ao agudo dentro da "
        L"extensão do instrumento, com prévia a cada passo, e o campo "
        L"ao lado mostra o nome da nota em português.",
        112);
    adicionarBotao(L"Adicionar instrumento",
                   TipoControle::BotaoAdicionarInstrumento,
                   "adicionar-instrumento");
    adicionarBotao(L"Adicionar instrumento do meu computador",
                   TipoControle::BotaoAdicionarLocal, "adicionar-local");

    if (g_app.painelLocalAberto) {
        const bool bateriaLocal = g_app.categoriaLocal == 1;
        adicionarEstatico(
            L"Instrumento do seu computador: os arquivos WAV do seu pack "
            L"são copiados pra pasta instrumentos-locais ao lado do "
            L"aplicativo e ficam só neste computador. Eles não vão pro "
            L"repositório nem pro zip. Pack comprado é de uso pessoal: "
            L"não redistribua os arquivos.",
            88);
        adicionarEstatico(L"Nome do instrumento do meu computador:");
        adicionarEdit(g_app.nomeLocal, TipoControle::EditNomeLocal,
                      "nome-local", -1, -1, "");
        adicionarEstatico(L"Categoria do instrumento do meu computador:");
        adicionarCombo({L"Melódico", L"Bateria (kit)"}, {0, 1},
                       g_app.categoriaLocal,
                       TipoControle::ComboCategoriaLocal, "categoria-local");
        adicionarEstatico(
            bateriaLocal
                ? L"Nota base das peças com nota (timbal e 808), em "
                  L"número MIDI. Se o nome do arquivo já tiver a nota, "
                  L"como 808_C2, ela é detectada e vale mais que este "
                  L"campo:"
                : L"Nota base do instrumento, em número MIDI (60 é dó 4). "
                  L"Vale pros arquivos sem nota no nome; arquivo com "
                  L"nota no nome, como Piano_C4 ou Do5, é detectado "
                  L"sozinho. As outras notas são geradas a partir da "
                  L"nota de cada arquivo:",
            72);
        adicionarEdit(std::to_wstring(g_app.notaBaseLocal),
                      TipoControle::EditNotaBaseLocal, "nota-base-local", -1,
                      -1, "");
        adicionarEstatico(
            L"Nota base atual: " + paraWide(nomeNota(g_app.notaBaseLocal)) +
            L" (número MIDI " + std::to_wstring(g_app.notaBaseLocal) +
            L").");
        adicionarBotao(L"Escolher arquivos WAV do meu computador",
                       TipoControle::BotaoEscolherArquivosLocais,
                       "escolher-arquivos-locais");
        adicionarBotao(L"Escolher uma pasta com arquivos WAV",
                       TipoControle::BotaoEscolherPastaLocal,
                       "escolher-pasta-local");
        if (g_app.arquivosLocais.empty()) {
            adicionarEstatico(
                L"Nenhum arquivo WAV escolhido ainda. Aperte Escolher "
                L"arquivos WAV ou Escolher uma pasta com arquivos WAV.",
                48);
        } else {
            std::wstring resumo =
                std::to_wstring(g_app.arquivosLocais.size()) +
                L" arquivo(s) WAV escolhido(s): ";
            const std::size_t mostrar =
                std::min<std::size_t>(g_app.arquivosLocais.size(), 6);
            for (std::size_t i = 0; i < mostrar; ++i) {
                const std::wstring& caminho = g_app.arquivosLocais[i];
                const std::size_t barra = caminho.find_last_of(L"\\/");
                if (i > 0) resumo += L", ";
                resumo += barra == std::wstring::npos
                              ? caminho
                              : caminho.substr(barra + 1);
            }
            if (g_app.arquivosLocais.size() > mostrar) {
                resumo += L" e mais " +
                          std::to_wstring(g_app.arquivosLocais.size() -
                                          mostrar);
            }
            resumo += L".";
            adicionarEstatico(resumo, 72);
        }
        adicionarBotao(L"Confirmar adicionar instrumento do meu computador",
                       TipoControle::BotaoConfirmarLocal, "confirmar-local");
        adicionarBotao(L"Cancelar adicionar instrumento do meu computador",
                       TipoControle::BotaoCancelarLocal, "cancelar-local");
    }

    if (g_app.painelAdicionarAberto) {
        adicionarEstatico(L"Categoria do instrumento novo:");
        adicionarCombo({L"Melódico", L"Bateria"}, {0, 1},
                       g_app.categoriaAdicionar, TipoControle::ComboCategoria,
                       "categoria");
        adicionarEstatico(L"Instrumento ou variação:");
        const std::string categoria =
            g_app.categoriaAdicionar == 1 ? "bateria" : "melodico";
        const std::vector<OpcaoInstrumento> opcoes =
            opcoesInstrumento(categoria);
        std::vector<std::wstring> nomes;
        std::vector<LPARAM> dados;
        std::vector<std::string> ids;
        int selecionado = 0;
        for (std::size_t i = 0; i < opcoes.size(); ++i) {
            nomes.push_back(paraWide(opcoes[i].nome));
            dados.push_back(static_cast<LPARAM>(i));
            ids.push_back(opcoes[i].id);
            if (opcoes[i].id == g_app.instrumentoAdicionarId) {
                selecionado = static_cast<int>(i);
            }
        }
        if (!opcoes.empty() &&
            (g_app.instrumentoAdicionarId.empty() ||
             std::find(ids.begin(), ids.end(), g_app.instrumentoAdicionarId) ==
                 ids.end())) {
            g_app.instrumentoAdicionarId = opcoes[0].id;
            selecionado = 0;
        }
        adicionarCombo(nomes, dados, selecionado,
                       TipoControle::ComboInstrumentoNovo, "instrumento-novo",
                       -1, -1, ids);
        adicionarBotao(L"Confirmar adicionar instrumento",
                       TipoControle::BotaoConfirmarAdicionar,
                       "confirmar-adicionar");
        adicionarBotao(L"Cancelar adicionar instrumento",
                       TipoControle::BotaoCancelarAdicionar,
                       "cancelar-adicionar");
    }

    for (std::size_t i = 0; i < g_app.projeto.instrumentos.size(); ++i) {
        const InstrumentoProjeto& instrumento = g_app.projeto.instrumentos[i];
        const int inst = static_cast<int>(i);
        const bool bateria = instrumento.categoria == "bateria";
        adicionarEstatico(L"Instrumento " + std::to_wstring(i + 1) + L": " +
                              paraWide(instrumento.nome) +
                              (bateria ? L" (Bateria)" : L" (Melódico)"),
                          28);
        // Linha própria com o fim deste instrumento, logo no começo
        // dele: "Piano 1: termina em 1,7 segundos, que é igual a
        // 1700 milissegundos." Atualiza a cada alteração (ver
        // atualizarLinhaDuracao), sem anunciar no status.
        const int indiceFim =
            adicionarEstatico(textoFimInstrumento(inst), 64);
        g_app.fimInstrumentoLabels.push_back(
            g_controles[static_cast<std::size_t>(indiceFim)].hwnd);
        adicionarCheck(L"Tocar este instrumento", instrumento.tocar,
                       TipoControle::CheckTocarInstrumento,
                       chaveInst(inst, "tocar"), inst);
        const int rotuloVol = adicionarEstatico(rotuloVolume(inst));
        const int trackVol = adicionarTrack(
            rotuloVolume(inst), -100, 100, instrumento.volume,
            TipoControle::TrackVolume, chaveInst(inst, "volume-track"), inst,
            -1, "", true, 10, 100, 10);
        adicionarEstatico(L"Volume do " + nomeExibicao(inst) +
                          L" em porcentagem, campo para digitar o valor "
                          L"exato, sem limite (acima de 100 vale, "
                          L"negativo inverte a fase):");
        const int editVol = adicionarEdit(
            std::to_wstring(instrumento.volume), TipoControle::EditVolume,
            chaveInst(inst, "volume-edit"), inst, -1, "");
        ligarPar(trackVol, editVol, rotuloVol);

        for (std::size_t e = 0; e < instrumento.eventos.size(); ++e) {
            const Evento& evento = instrumento.eventos[e];
            const int ev = static_cast<int>(e);
            adicionarEstatico(
                std::wstring(bateria ? L"Batida " : L"Nota ") +
                    std::to_wstring(e + 1) + L" do " + nomeExibicao(inst) +
                    L":",
                28);
            if (bateria) {
                adicionarEstatico(L"Peça da batida " + std::to_wstring(e + 1) +
                                  L" do " + nomeExibicao(inst) + L":");
                const std::vector<PecaUi> pecas =
                    pecasDoInstrumento(instrumento);
                std::vector<std::wstring> nomes;
                std::vector<LPARAM> dados;
                std::vector<std::string> ids;
                int selecionado = 0;
                for (std::size_t p = 0; p < pecas.size(); ++p) {
                    nomes.push_back(paraWide(pecas[p].nome));
                    dados.push_back(static_cast<LPARAM>(p));
                    ids.push_back(pecas[p].id);
                    if (pecas[p].id == evento.pecaId) {
                        selecionado = static_cast<int>(p);
                    }
                }
                adicionarCombo(nomes, dados, selecionado,
                               TipoControle::ComboPeca,
                               chaveEv(inst, ev, "peca"), inst, ev, ids);
            }
            if (!bateria || pecaTemNota(instrumento, evento.pecaId)) {
                const FaixaDeslizante extensao = extensaoNotaEvento(inst, ev);
                const int rotulo = adicionarEstatico(rotuloNota(inst, ev));
                const int track = adicionarTrack(
                    rotuloNota(inst, ev), extensao.minimo, extensao.maximo,
                    evento.midi, TipoControle::TrackNota,
                    chaveEv(inst, ev, "nota-track"), inst, ev, "", false, 0,
                    1, 1);
                adicionarEstatico(
                    std::wstring(bateria ? L"Batida " : L"Nota ") +
                    std::to_wstring(e + 1) + L" do " + nomeExibicao(inst) +
                    L", nome da nota em português, campo para digitar o "
                    L"nome ou o número MIDI. Extensão deste instrumento: " +
                    paraWide(nomeNota(extensao.minimo)) + L" até " +
                    paraWide(nomeNota(extensao.maximo)) + L":",
                    48);
                const int edit = adicionarEdit(
                    paraWide(nomeNota(evento.midi)), TipoControle::EditNota,
                    chaveEv(inst, ev, "nota-edit"), inst, ev, "");
                ligarPar(track, edit, rotulo);
            } else {
                adicionarEstatico(
                    L"Esta peça não tem nota: o deslizador de nota só aparece "
                    L"nas peças com nota, como o 808 e o timbal.",
                    40);
            }
            for (const SpecCampo& spec : kCampos) {
                const int rotulo =
                    adicionarEstatico(rotuloCampo(inst, ev, spec));
                const int track = adicionarTrack(
                    rotuloCampo(inst, ev, spec), spec.minimoReferencia,
                    spec.maximoReferencia, valorCampo(evento, spec.campo),
                    TipoControle::TrackCampo,
                    chaveEv(inst, ev, std::string(spec.campo) + "-track"),
                    inst, ev, spec.campo, true, spec.margemExpansao,
                    spec.passoExpansao, spec.passoPagina);
                adicionarEstatico(rotuloCampo(inst, ev, spec) +
                                  L". Campo para digitar o valor exato em " +
                                  spec.unidade +
                                  L", sem limite (digitar além expande a "
                                  L"faixa do deslizador):",
                                  48);
                const int edit = adicionarEdit(
                    std::to_wstring(valorCampo(evento, spec.campo)),
                    TipoControle::EditCampo,
                    chaveEv(inst, ev, std::string(spec.campo) + "-edit"), inst,
                    ev, spec.campo);
                ligarPar(track, edit, rotulo);
            }
            adicionarBotao(bateria ? L"Remover batida" : L"Remover nota",
                           TipoControle::BotaoRemoverEvento,
                           chaveEv(inst, ev, "remover"), inst, ev);
        }
        adicionarBotao(bateria ? L"Adicionar batida" : L"Adicionar nota",
                       TipoControle::BotaoAdicionarEvento,
                       chaveInst(inst, "adicionar-evento"), inst);
        adicionarBotao(L"Remover instrumento",
                       TipoControle::BotaoRemoverInstrumento,
                       chaveInst(inst, "remover"), inst);
    }

    adicionarEstatico(
        L"Quais instrumentos tocar (só vale para ouvir aqui no aplicativo):");
    {
        std::vector<std::wstring> nomes = {L"Tocar tudo",
                                           L"Tocar somente os selecionados"};
        std::vector<LPARAM> dados = {0, 1};
        for (std::size_t i = 0; i < g_app.projeto.instrumentos.size(); ++i) {
            nomes.push_back(L"Tocar somente: " +
                            nomeExibicao(static_cast<int>(i)));
            dados.push_back(static_cast<LPARAM>(100 + i));
        }
        const int selecionado =
            g_app.projeto.modo == ModoSelecao::SomenteSelecionados
                ? 1
                : g_app.projeto.modo == ModoSelecao::SomenteUm
                      ? 2 + std::max(0, g_app.projeto.indiceSomente)
                      : 0;
        adicionarCombo(nomes, dados, selecionado, TipoControle::ComboQuais,
                       "quais");
    }
    adicionarCheck(L"Tocar continuamente", g_app.projeto.tocarContinuamente,
                   TipoControle::CheckLoop, "continuo");
    adicionarBotao(L"Tocar", TipoControle::BotaoTocar, "tocar");
    adicionarBotao(L"Parar", TipoControle::BotaoParar, "parar");
    adicionarEstatico(L"Formato de exportação:");
    adicionarCombo({L"MP3", L"WAV"}, {0, 1}, g_app.formatoExportacao,
                   TipoControle::ComboFormato, "formato");
    adicionarEstatico(
        L"Exportar grava o projeto inteiro, todos os instrumentos "
        L"alinhados, mesmo os desmarcados ou fora da seleção de audição.",
        44);
    adicionarBotao(L"Exportar o projeto inteiro, todos os instrumentos",
                   TipoControle::BotaoExportar, "exportar");
    adicionarBotao(L"Salvar projeto", TipoControle::BotaoSalvar, "salvar");
    adicionarBotao(L"Abrir projeto", TipoControle::BotaoAbrir, "abrir");
    adicionarBotao(L"Limpar tudo", TipoControle::BotaoLimpar, "limpar");
    adicionarBotao(L"Abrir pasta de logs", TipoControle::BotaoAbrirLogs,
                   "abrir-logs");
    g_app.contentHeight = g_y + 12;
}

void UpdateScrollRange() {
    RECT cliente{};
    GetClientRect(g_app.window, &cliente);
    SCROLLINFO info{};
    info.cbSize = sizeof(info);
    info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    info.nMin = 0;
    info.nMax = g_app.contentHeight;
    info.nPage = static_cast<UINT>(std::max(1L, cliente.bottom));
    info.nPos = g_app.scrollPos;
    SetScrollInfo(g_app.window, SB_VERT, &info, TRUE);
}

void ScrollTo(int novoPos) {
    RECT cliente{};
    GetClientRect(g_app.window, &cliente);
    const int maximo =
        std::max(0, g_app.contentHeight - static_cast<int>(cliente.bottom));
    novoPos = std::max(0, std::min(novoPos, maximo));
    const int delta = g_app.scrollPos - novoPos;
    if (delta != 0) {
        ScrollWindowEx(g_app.window, 0, delta, nullptr, nullptr, nullptr,
                       nullptr, SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
        g_app.scrollPos = novoPos;
    }
    UpdateScrollRange();
}

void EnsureVisible(HWND controle) {
    if (!controle) return;
    RECT rect{};
    GetWindowRect(controle, &rect);
    MapWindowPoints(HWND_DESKTOP, g_app.window,
                    reinterpret_cast<POINT*>(&rect), 2);
    RECT cliente{};
    GetClientRect(g_app.window, &cliente);
    if (rect.top < 0) {
        ScrollTo(g_app.scrollPos + rect.top - 8);
    } else if (rect.bottom > cliente.bottom) {
        ScrollTo(g_app.scrollPos + (rect.bottom - cliente.bottom) + 8);
    }
}

void focarChave(const std::string& chave) {
    Controle* controle = controlePorChave(chave);
    if (!controle || !controle->hwnd) return;
    EnsureVisible(controle->hwnd);
    SetFocus(controle->hwnd);
    g_app.chaveFoco = chave;
}

void reconstruirAgora(const std::string& focoChave = "") {
    registrarLog(L"Reconstruindo a interface (foco em " +
                 paraWide(focoChave.empty() ? std::string("-")
                                            : focoChave) +
                 L", " +
                 std::to_wstring(g_app.projeto.instrumentos.size()) +
                 L" instrumento(s)).");
    g_app.construindo = true;
    std::vector<HWND> filhos;
    EnumChildWindows(
        g_app.window,
        [](HWND filho, LPARAM parametro) -> BOOL {
            reinterpret_cast<std::vector<HWND>*>(parametro)->push_back(filho);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&filhos));
    for (HWND filho : filhos) DestroyWindow(filho);
    g_controles.clear();
    g_controles.reserve(8192);
    g_proximoId = 1000;
    g_app.statusLabel = nullptr;
    g_app.duracaoLabel = nullptr;
    g_app.fimInstrumentoLabels.clear();
    construirInterface();
    g_app.construindo = false;
    // A linha de duração já nasceu com o número novo; quem chamou
    // coloca a frase no status se for mudança estrutural.
    sincronizarDuracaoAnunciada();
    // Se o conteúdo encolheu, volta a rolagem pro limite válido.
    RECT cliente{};
    GetClientRect(g_app.window, &cliente);
    const int maximo =
        std::max(0, g_app.contentHeight - static_cast<int>(cliente.bottom));
    if (g_app.scrollPos > maximo) ScrollTo(maximo);
    UpdateScrollRange();
    InvalidateRect(g_app.window, nullptr, TRUE);
    if (!focoChave.empty()) focarChave(focoChave);
}

// Reconstruir destrói TODOS os controles filhos e cria de novo.
// Fazer isso dentro da notificação do próprio controle (ex.:
// CBN_SELCHANGE da caixa de peça ao navegar com setas) destrói a
// caixa de combinação no meio do tratamento da tecla dela — o
// aplicativo fechava ao descer/subir na lista de peças da
// bateria, em qualquer kit. Por isso reconstruir() só agenda: a
// reconstrução roda na próxima mensagem, com a notificação já
// terminada e o foco restaurado na chave pedida. Pedidos seguidos
// viram um só, com o foco do último.
void reconstruir(const std::string& focoChave = "") {
    g_app.reconstrucaoPendenteFoco = focoChave;
    if (g_app.reconstrucaoPendente) return;
    g_app.reconstrucaoPendente = true;
    if (!g_app.window ||
        !PostMessageW(g_app.window, kMensagemReconstruir, 0, 0)) {
        g_app.reconstrucaoPendente = false;
        reconstruirAgora(focoChave);
    }
}

// Lê o inteiro exato do campo, sem clamp nenhum: qualquer valor
// dentro do inteiro de 32 bits vale como foi digitado, negativo
// incluído. Texto incompleto ("-", ""), com letra no meio ou além
// da representação devolve false e não mexe no valor — quem chama
// mantém o valor atual e avisa no status ao sair do campo, em vez
// de corrigir em silêncio.
bool lerInteiroEdit(HWND edit, int& valor) {
    wchar_t texto[64] = {};
    GetWindowTextW(edit, texto, 64);
    const wchar_t* inicio = texto;
    while (*inicio == L' ' || *inicio == L'\t') ++inicio;
    wchar_t* fim = nullptr;
    errno = 0;
    const long long lido = wcstoll(inicio, &fim, 10);
    if (fim == inicio || errno == ERANGE) return false;
    while (*fim == L' ' || *fim == L'\t') ++fim;
    if (*fim != L'\0') return false;
    if (lido > 2147483647LL || lido < -2147483648LL) return false;
    valor = static_cast<int>(lido);
    return true;
}

// Lê todos os controles pro modelo antes de tocar, exportar, salvar
// ou reconstruir a interface.
void lerInterface() {
    for (Controle& controle : g_controles) {
        if (!controle.hwnd) continue;
        const int inst = controle.instrumento;
        const int ev = controle.evento;
        const bool instValido =
            inst >= 0 &&
            inst < static_cast<int>(g_app.projeto.instrumentos.size());
        const bool evValido =
            instValido && ev >= 0 &&
            ev < static_cast<int>(
                     g_app.projeto.instrumentos[static_cast<std::size_t>(inst)]
                         .eventos.size());
        switch (controle.tipo) {
            case TipoControle::CheckTocarInstrumento:
                if (instValido) {
                    g_app.projeto.instrumentos[static_cast<std::size_t>(inst)]
                        .tocar =
                        SendMessageW(controle.hwnd, BM_GETCHECK, 0, 0) ==
                        BST_CHECKED;
                }
                break;
            case TipoControle::EditVolume: {
                int valor = 0;
                if (instValido && lerInteiroEdit(controle.hwnd, valor)) {
                    g_app.projeto.instrumentos[static_cast<std::size_t>(inst)]
                        .volume = valor;
                }
                break;
            }
            case TipoControle::EditNota: {
                // O campo mostra o nome da nota em português; aceita
                // digitar o nome ou o número MIDI, dentro da
                // extensão do instrumento. Fora dela ou ilegível,
                // mantém a nota atual (o aviso vai no status ao
                // sair do campo).
                wchar_t texto[128] = {};
                GetWindowTextW(controle.hwnd, texto, 128);
                int valor = 0;
                if (evValido &&
                    analisarNotaDigitada(paraUtf8(texto), valor)) {
                    const FaixaDeslizante extensao =
                        extensaoNotaEvento(inst, ev);
                    if (valor >= extensao.minimo &&
                        valor <= extensao.maximo) {
                        g_app.projeto
                            .instrumentos[static_cast<std::size_t>(inst)]
                            .eventos[static_cast<std::size_t>(ev)]
                            .midi = valor;
                    }
                }
                break;
            }
            case TipoControle::EditCampo: {
                int valor = 0;
                if (evValido && lerInteiroEdit(controle.hwnd, valor)) {
                    definirCampo(
                        g_app.projeto
                            .instrumentos[static_cast<std::size_t>(inst)]
                            .eventos[static_cast<std::size_t>(ev)],
                        controle.campo, valor);
                }
                break;
            }
            case TipoControle::ComboPeca: {
                const LRESULT sel =
                    SendMessageW(controle.hwnd, CB_GETCURSEL, 0, 0);
                if (evValido && sel >= 0 &&
                    sel < static_cast<LRESULT>(controle.opcoesIds.size())) {
                    g_app.projeto.instrumentos[static_cast<std::size_t>(inst)]
                        .eventos[static_cast<std::size_t>(ev)]
                        .pecaId =
                        controle.opcoesIds[static_cast<std::size_t>(sel)];
                }
                break;
            }
            case TipoControle::ComboQuais: {
                const LRESULT sel =
                    SendMessageW(controle.hwnd, CB_GETCURSEL, 0, 0);
                if (sel != CB_ERR) {
                    const LRESULT dado = SendMessageW(
                        controle.hwnd, CB_GETITEMDATA,
                        static_cast<WPARAM>(sel), 0);
                    if (dado == 0) {
                        g_app.projeto.modo = ModoSelecao::Tudo;
                        g_app.projeto.indiceSomente = -1;
                    } else if (dado == 1) {
                        g_app.projeto.modo = ModoSelecao::SomenteSelecionados;
                        g_app.projeto.indiceSomente = -1;
                    } else if (dado >= 100) {
                        g_app.projeto.modo = ModoSelecao::SomenteUm;
                        g_app.projeto.indiceSomente =
                            static_cast<int>(dado - 100);
                    }
                }
                break;
            }
            case TipoControle::CheckLoop:
                g_app.projeto.tocarContinuamente =
                    SendMessageW(controle.hwnd, BM_GETCHECK, 0, 0) ==
                    BST_CHECKED;
                break;
            case TipoControle::ComboFormato: {
                const LRESULT sel =
                    SendMessageW(controle.hwnd, CB_GETCURSEL, 0, 0);
                if (sel != CB_ERR) {
                    g_app.formatoExportacao = static_cast<int>(SendMessageW(
                        controle.hwnd, CB_GETITEMDATA,
                        static_cast<WPARAM>(sel), 0));
                }
                break;
            }
            case TipoControle::EditNomeLocal: {
                wchar_t texto[512] = {};
                GetWindowTextW(controle.hwnd, texto, 512);
                g_app.nomeLocal = texto;
                break;
            }
            case TipoControle::EditNotaBaseLocal: {
                int valor = 0;
                if (lerInteiroEdit(controle.hwnd, valor)) {
                    g_app.notaBaseLocal = valor;
                }
                break;
            }
            case TipoControle::ComboCategoriaLocal: {
                const LRESULT sel =
                    SendMessageW(controle.hwnd, CB_GETCURSEL, 0, 0);
                if (sel != CB_ERR) {
                    g_app.categoriaLocal = static_cast<int>(SendMessageW(
                        controle.hwnd, CB_GETITEMDATA,
                        static_cast<WPARAM>(sel), 0));
                }
                break;
            }
            default:
                break;
        }
    }
}

// ------------------------------------------------------------------
// Carregamento preguiçoso na interface. Uma carga por vez: a thread
// lê os WAVs do instrumento (núcleo, cache em RAM) e avisa a janela
// quando termina; tocar/exportar/recarregar o catálogo esperam a
// thread antes de mexer no catálogo, e o contínuo adia até o
// "pronto". Prévia pedida durante a carga fica pendente (vale a
// última, com o valor atual da nota/peça) e toca ao ficar pronto.
// ------------------------------------------------------------------

void previaEvento(int instrumento, int evento);
bool tentarIniciarContinuo();

std::vector<std::string> idsInstrumentosProjeto() {
    std::vector<std::string> ids;
    for (const InstrumentoProjeto& instrumento : g_app.projeto.instrumentos) {
        ids.push_back(instrumento.instrumentoId);
    }
    return ids;
}

// " Aviso: ...; e mais N aviso(s)." pra colar no status final.
std::wstring textoAvisoCarga(const std::vector<std::string>& avisos) {
    if (avisos.empty()) return L"";
    std::wstring texto = L" Aviso: ";
    const std::size_t mostrar = std::min<std::size_t>(avisos.size(), 2);
    for (std::size_t i = 0; i < mostrar; ++i) {
        if (i > 0) texto += L"; ";
        texto += paraWide(avisos[i]);
    }
    if (avisos.size() > mostrar) {
        texto += L"; e mais " +
                 std::to_wstring(avisos.size() - mostrar) + L" aviso(s)";
    }
    texto += L".";
    return texto;
}

std::wstring consumirAvisoCarga() {
    const std::wstring texto = textoAvisoCarga(g_app.cargaAvisos);
    g_app.cargaAvisos.clear();
    return texto;
}

// Espera a carga assíncrona terminar (tocar/exportar/fechar/
// recarregar catálogo). Cancela prévia pendente e status adiado:
// quem chamou coloca o status final. Avisos ficam em cargaAvisos
// pra consumirAvisoCarga.
void aguardarCarga() {
    if (g_app.threadCarga.joinable()) g_app.threadCarga.join();
    g_app.cargaEmAndamento = false;
    g_app.cargaPendenteId.clear();
    g_app.previaPendente = false;
    g_app.continuoAguardandoCarga = false;
    g_app.statusAposCarga.clear();
}

// Começa a ler os WAVs do instrumento numa thread, anunciando
// "Carregando instrumento..." no status. Devolve false se já está
// em cache (ou não existe): aí é só usar. Se já está carregando
// este mesmo, devolve true sem repetir o anúncio; se é outro (ou
// o ciclo do contínuo está re-renderizando), entra na fila e
// começa sozinho quando a vez chegar — nunca espera na thread da
// interface, pra adicionar um segundo instrumento/batida não
// travar o aplicativo.
bool iniciarCargaAssincrona(const std::string& instrumentoId,
                            bool preservarStatus = false) {
    const InstrumentoDef* def = g_app.catalogo.porId(instrumentoId);
    if (!def || def->samplesTentados || !g_app.window) return false;
    if (g_app.cargaEmAndamento) {
        if (g_app.cargaEmAndamento &&
            g_app.cargaInstrumentoId == instrumentoId) {
            return true;
        }
        g_app.cargaPendenteId = instrumentoId;
        registrarLog(L"Carga do instrumento " + paraWide(instrumentoId) +
                     L" na fila (outra carga em andamento).");
        return true;
    }
    g_app.cargaInstrumentoId = instrumentoId;
    g_app.cargaInstrumentoNome = paraWide(nomeExibicaoInstrumento(*def));
    g_app.cargaAvisos.clear();
    g_app.statusAposCarga.clear();
    const std::wstring carregando = L"Carregando instrumento... " +
                                    g_app.cargaInstrumentoNome + L".";
    SetStatus(preservarStatus && !g_app.statusTexto.empty()
                  ? g_app.statusTexto + L" " + carregando
                  : carregando);
    if (g_app.window) UpdateWindow(g_app.window);
    const std::vector<std::string> protegidos = idsInstrumentosProjeto();
    registrarLog(L"Carregando instrumento " + g_app.cargaInstrumentoNome +
                 L" (id " + paraWide(instrumentoId) + L").");
    g_app.cargaEmAndamento = true;
    const std::wstring nomeCarga = g_app.cargaInstrumentoNome;
    g_app.threadCarga = std::thread([instrumentoId, protegidos, nomeCarga]() {
        OperacaoPesada operacao(L"carregar instrumento " + nomeCarga +
                                L" (id " + paraWide(instrumentoId) +
                                L")");
        try {
            ResultadoCargaInstrumento carga;
            {
                std::lock_guard<std::mutex> trava(g_catalogoMutex);
                carga = garantirInstrumentoCarregado(g_app.catalogo,
                                                     instrumentoId,
                                                     protegidos);
            }
            g_app.cargaAvisos = carga.avisos;
        } catch (const std::exception& erro) {
            registrarLog(L"ERRO ao carregar instrumento " + nomeCarga +
                         L": " + paraWide(erro.what()));
            g_app.cargaAvisos = {"erro ao carregar o instrumento; "
                                 "tocando com som de reserva"};
        } catch (...) {
            registrarLog(L"ERRO desconhecido ao carregar instrumento " +
                         nomeCarga + L".");
            g_app.cargaAvisos = {"erro ao carregar o instrumento; "
                                 "tocando com som de reserva"};
        }
        if (g_app.window) {
            PostMessageW(g_app.window, kMensagemCargaPronta, 0, 0);
        }
    });
    return true;
}

// Carga síncrona com anúncio, pros caminhos em que o João apertou
// o botão e espera o resultado (tocar, exportar): anuncia
// "Carregando instrumento..." pintando o status antes de ler, lê o
// que falta e devolve o aviso (se houve) pra colar no status final,
// que é o "pronto" desses caminhos (Tocando/Exportado).
std::wstring prepararComStatus(const Projeto& projeto,
                               bool exportacaoInteira) {
    aguardarCarga();
    std::wstring aviso = consumirAvisoCarga();
    const std::vector<std::string> faltando =
        instrumentosDoProjetoNaoCarregados(g_app.catalogo, projeto,
                                           exportacaoInteira);
    if (faltando.empty()) return aviso;
    std::wstring nomes;
    for (std::size_t i = 0; i < faltando.size(); ++i) {
        if (i > 0) nomes += L", ";
        const InstrumentoDef* def = g_app.catalogo.porId(faltando[i]);
        nomes += def ? paraWide(nomeExibicaoInstrumento(*def))
                     : paraWide(faltando[i]);
    }
    SetStatus(L"Carregando instrumento... " + nomes + L".");
    if (g_app.window) UpdateWindow(g_app.window);
    {
        OperacaoPesada operacao(L"carregar instrumentos do projeto (" +
                                nomes + L")");
        std::lock_guard<std::mutex> trava(g_catalogoMutex);
        aviso += textoAvisoCarga(prepararInstrumentosDoProjeto(
            g_app.catalogo, projeto, exportacaoInteira));
    }
    return aviso;
}

// A thread terminou: anuncia pronto (com aviso, se algum WAV
// faltou/corrompeu — som de reserva cobre), toca a prévia pendente
// e/ou começa o contínuo que estava esperando.
void aoCargaPronta() {
    if (!g_app.cargaEmAndamento) return; // já esperada por outro caminho
    if (g_app.threadCarga.joinable()) g_app.threadCarga.join();
    g_app.cargaEmAndamento = false;
    const std::wstring aviso = consumirAvisoCarga();
    const std::wstring nome = g_app.cargaInstrumentoNome;
    const std::wstring statusApos = g_app.statusAposCarga;
    g_app.statusAposCarga.clear();
    const bool previaPendente = g_app.previaPendente;
    const int previaInstrumento = g_app.previaPendenteInstrumento;
    const int previaEventoIndice = g_app.previaPendenteEvento;
    g_app.previaPendente = false;
    registrarLog(L"Instrumento pronto: " + nome + L"." +
                 (aviso.empty() ? L"" : L" Aviso:" + aviso));
    // Carga que estava na fila começa agora, sem travar nada.
    if (!g_app.cargaPendenteId.empty()) {
        const std::string pendente = g_app.cargaPendenteId;
        g_app.cargaPendenteId.clear();
        iniciarCargaAssincrona(pendente, true);
    }
    // Contínuo marcado esperando (ou que perdeu a espera porque
    // outra carga passou na frente): tenta começar agora que este
    // instrumento ficou pronto.
    if (g_app.continuoAguardandoCarga ||
        (g_app.projeto.tocarContinuamente && !g_app.reproducao.tocando)) {
        g_app.continuoAguardandoCarga = false;
        if (tentarIniciarContinuo()) {
            if (!aviso.empty()) SetStatus(g_app.statusTexto + aviso);
            return;
        }
        if (g_app.cargaEmAndamento) return; // próximo instrumento carregando
    }
    if (previaPendente) {
        SetStatus(L"Instrumento " + nome + L" pronto." + aviso);
        previaEvento(previaInstrumento, previaEventoIndice);
        return;
    }
    if (!statusApos.empty()) {
        SetStatus(statusApos + aviso);
        return;
    }
    SetStatus(L"Instrumento " + nome + L" pronto." + aviso);
}

void previaEvento(int instrumento, int evento) {
    if (g_app.projeto.tocarContinuamente && g_app.reproducao.tocando) return;
    if (instrumento < 0 ||
        instrumento >= static_cast<int>(g_app.projeto.instrumentos.size())) {
        return;
    }
    InstrumentoProjeto copia =
        g_app.projeto.instrumentos[static_cast<std::size_t>(instrumento)];
    if (evento < 0 || evento >= static_cast<int>(copia.eventos.size())) return;
    // Carga/renderização em andamento: a prévia fica pendente e
    // toca quando ficar pronto, sem esperar na thread da
    // interface (adicionar batida/instrumento não trava).
    if (g_app.cargaEmAndamento) {
        if (iniciarCargaAssincrona(copia.instrumentoId, true) ||
            g_app.cargaEmAndamento) {
            g_app.previaPendente = true;
            g_app.previaPendenteInstrumento = instrumento;
            g_app.previaPendenteEvento = evento;
            return;
        }
    }
    // Primeira prévia de instrumento ainda não lido: carrega numa
    // thread sem travar o deslizador, anuncia "Carregando
    // instrumento..." e toca esta prévia (com o valor mais recente)
    // quando ficar pronto. Em cache, prévia imediata como sempre.
    if (iniciarCargaAssincrona(copia.instrumentoId, true)) {
        g_app.previaPendente = true;
        g_app.previaPendenteInstrumento = instrumento;
        g_app.previaPendenteEvento = evento;
        return;
    }
    Evento unico = copia.eventos[static_cast<std::size_t>(evento)];
    unico.inicioMs = 0;
    unico.repeticoes = 1;
    unico.intervaloMs = 0;
    // Prévia curta, preservando o sinal: duração negativa prévia ao
    // contrário também.
    unico.duracaoMs = static_cast<int>(
        (unico.duracaoMs < 0 ? -1 : 1) *
        std::max<long long>(
            250, std::min<long long>(
                     900, std::llabs(static_cast<long long>(unico.duracaoMs)))));
    copia.eventos = {unico};
    Projeto projetoPrevia;
    projetoPrevia.instrumentos = {copia};
    std::vector<std::string> avisosCarga;
    std::vector<float> mixagemPrevia;
    {
        std::lock_guard<std::mutex> trava(g_catalogoMutex);
        mixagemPrevia =
            renderizar(projetoPrevia, g_app.catalogo, true, &avisosCarga);
    }
    iniciarReproducao(g_app.previa, mixagemPrevia, false);
    if (!avisosCarga.empty()) {
        SetStatus(L"Prévia com som de reserva." +
                  textoAvisoCarga(avisosCarga));
    }
}

int totalEventos() {
    int total = 0;
    for (const InstrumentoProjeto& instrumento : g_app.projeto.instrumentos) {
        total += static_cast<int>(instrumento.eventos.size());
    }
    return total;
}

constexpr UINT kTimerContinuo = 7001;

std::wstring descricaoSelecao() {
    if (g_app.projeto.modo == ModoSelecao::SomenteSelecionados) {
        return L"somente os instrumentos selecionados";
    }
    if (g_app.projeto.modo == ModoSelecao::SomenteUm &&
        g_app.projeto.indiceSomente >= 0 &&
        g_app.projeto.indiceSomente <
            static_cast<int>(g_app.projeto.instrumentos.size())) {
        return L"somente o " + nomeExibicao(g_app.projeto.indiceSomente);
    }
    return L"tudo";
}

std::wstring avisoTeto(bool exportacaoInteira) {
    if (!projetoExcedeTeto(g_app.projeto, exportacaoInteira)) return L"";
    return L" Aviso: um valor muito grande atingiu o teto interno de "
           L"segurança da renderização; o valor digitado continua como "
           L"está, só a expansão parou no teto.";
}

float picoMixagem(const std::vector<float>& mixagem) {
    float pico = 0.0f;
    for (const float valor : mixagem) pico = std::max(pico, std::fabs(valor));
    return pico;
}

// ------------------------------------------------------------------
// Tocar continuamente em fluxo, volta independente por evento.
// Cada nota/batida repete no seu próprio tempo (começo, duração,
// repetições e intervalo dela): uma nunca pausa, corta nem encolhe
// a outra — não existe ciclo único do projeto. O som sai em
// pedaços de 250 ms gerados na hora (renderizarJanela), então
// valor enorme nunca materializa um ciclo gigante nem trava.
// ------------------------------------------------------------------
constexpr long long kPedacoContinuoMs = 250;

// Registra no log a volta independente de cada evento, com os
// números dele, ao ligar o contínuo e a cada alteração aplicada.
void registrarVoltasContinuo(const Projeto& projeto,
                             const std::wstring& contexto) {
    registrarLog(L"Voltas independentes (" + contexto + L"):");
    for (std::size_t i = 0; i < projeto.instrumentos.size(); ++i) {
        const InstrumentoProjeto& instrumento = projeto.instrumentos[i];
        for (std::size_t e = 0; e < instrumento.eventos.size(); ++e) {
            const Evento& evento = instrumento.eventos[e];
            const VoltaEvento volta = voltaDoEvento(evento);
            std::wstring nomeEvento =
                paraWide(instrumento.nome) + L" " +
                std::to_wstring(i + 1) + L", " +
                (instrumento.categoria == "bateria"
                     ? L"batida " + std::to_wstring(e + 1) + L" (" +
                           paraWide(evento.pecaId) + L")"
                     : L"nota " + std::to_wstring(e + 1) + L" (" +
                           paraWide(nomeNota(evento.midi)) + L")");
            registrarLog(
                L"  " + nomeEvento + L": comeca em " +
                std::to_wstring(evento.inicioMs) + L" ms, duracao " +
                std::to_wstring(evento.duracaoMs) + L" ms, repeticoes " +
                std::to_wstring(evento.repeticoes) + L", intervalo " +
                std::to_wstring(evento.intervaloMs) + L" ms -> volta " +
                (volta.semParar
                     ? L"sem parar, a cada " +
                           std::to_wstring(volta.passoMs) + L" ms"
                     : L"de " + std::to_wstring(volta.voltaMs) + L" ms") +
                L", independente das outras.");
        }
    }
}

// Estimativa da operação pesada, registrada ANTES dela começar,
// com os números: se fechar no meio, o log mostra o tamanho.
std::wstring textoEstimativa(const Projeto& projeto, long long janelaMs,
                             bool exportacaoInteira) {
    const EstimativaRenderizacao estimativa =
        estimarRenderizacao(projeto, janelaMs, exportacaoInteira);
    return std::to_wstring(estimativa.ocorrencias) +
           L" ocorrencia(s), cerca de " +
           std::to_wstring(estimativa.quadrosSomados) +
           L" quadros de som somados" +
           (estimativa.atingiuTeto ? L" (teto interno atingido)" : L"");
}

// Gera e enfileira o próximo pedaço do fluxo neste slot.
bool enfileirarPedacoContinuo(int indiceSlot) {
    Reproducao& reproducao = g_app.reproducao;
    SlotReproducao& slot = reproducao.slots[indiceSlot];
    const long long inicioMs = g_app.proximaPosicaoContinuoMs;
    std::vector<float> mixagem;
    {
        OperacaoPesada operacao(
            L"gerar pedaco do continuo em " + std::to_wstring(inicioMs) +
            L" ms (" + textoEstimativa(g_app.projetoContinuo,
                                       kPedacoContinuoMs, false) +
            L")",
            false);
        std::lock_guard<std::mutex> trava(g_catalogoMutex);
        mixagem = renderizarJanela(g_app.projetoContinuo, g_app.catalogo,
                                   inicioMs, kPedacoContinuoMs);
    }
    converterParaInt16(mixagem, slot.dados);
    slot.inicioMs = inicioMs;
    g_app.proximaPosicaoContinuoMs = inicioMs + kPedacoContinuoMs;
    return enfileirarSlot(reproducao, indiceSlot);
}

bool abrirSaidaContinuo() {
    Reproducao& reproducao = g_app.reproducao;
    if (reproducao.saida) return true;
    WAVEFORMATEX formato{};
    formato.wFormatTag = WAVE_FORMAT_PCM;
    formato.nChannels = 2;
    formato.nSamplesPerSec = kSampleRate;
    formato.wBitsPerSample = 16;
    formato.nBlockAlign = 4;
    formato.nAvgBytesPerSec = kSampleRate * 4;
    const MMRESULT abertura = waveOutOpen(
        &reproducao.saida, WAVE_MAPPER, &formato,
        reinterpret_cast<DWORD_PTR>(g_app.window), 0, CALLBACK_WINDOW);
    if (abertura != MMSYSERR_NOERROR) {
        registrarLog(L"ERRO ao abrir a saida de som (codigo " +
                     std::to_wstring(abertura) + L").");
        reproducao.saida = nullptr;
        return false;
    }
    return true;
}

// (Re)começa o fluxo na posição dada, com a foto atual do projeto:
// corta os buffers enfileirados (a nota antiga para na hora) e
// enfileira pedaços novos. Só desmarcar o contínuo ou Parar para.
bool iniciarFluxoContinuo(long long posicaoMs) {
    Reproducao& reproducao = g_app.reproducao;
    ++reproducao.geracao; // avisos de fim velhos são ignorados
    if (reproducao.saida) {
        waveOutReset(reproducao.saida);
        for (SlotReproducao& slot : reproducao.slots) {
            slot.naFila = false;
            if (slot.cabecalho.dwFlags & WHDR_PREPARED) {
                waveOutUnprepareHeader(reproducao.saida, &slot.cabecalho,
                                       sizeof(slot.cabecalho));
            }
        }
    }
    if (!abrirSaidaContinuo()) {
        reproducao.tocando = false;
        reproducao.continuo = false;
        return false;
    }
    reproducao.continuo = true;
    reproducao.tocando = true;
    g_app.posicaoBaseContinuoMs = posicaoMs;
    g_app.tickBaseContinuo = GetTickCount64();
    g_app.proximaPosicaoContinuoMs = posicaoMs;
    for (int i = 0; i < 4; ++i) {
        if (!enfileirarPedacoContinuo(i)) {
            registrarLog(L"ERRO ao enfileirar pedaco do continuo; "
                         L"tentando reiniciar sozinho.");
            pararReproducao(reproducao);
            if (g_app.window) {
                SetTimer(g_app.window, kTimerContinuo, 250, nullptr);
            }
            return false;
        }
    }
    return true;
}

long long posicaoAtualContinuoMs() {
    if (!g_app.reproducao.tocando) return g_app.posicaoBaseContinuoMs;
    return g_app.posicaoBaseContinuoMs +
           static_cast<long long>(GetTickCount64() -
                                  g_app.tickBaseContinuo);
}

// Começa o contínuo se a caixa está marcada e já há o que ouvir.
// Com projeto vazio ou seleção sem som, a caixa fica marcada
// esperando: assim que houver nota audível, começa sozinho.
bool tentarIniciarContinuo() {
    if (!g_app.projeto.tocarContinuamente || g_app.reproducao.tocando) {
        return g_app.reproducao.tocando;
    }
    if (totalEventos() == 0) return false;
    const std::vector<std::string> faltando =
        instrumentosDoProjetoNaoCarregados(g_app.catalogo, g_app.projeto,
                                           false);
    if (g_app.cargaEmAndamento || !faltando.empty()) {
        if (!g_app.cargaEmAndamento) {
            iniciarCargaAssincrona(faltando[0], true);
        }
        g_app.continuoAguardandoCarga = true;
        return false;
    }
    pararReproducao(g_app.previa);
    g_app.projetoContinuo = g_app.projeto;
    registrarLog(L"Tocar continuamente comecou: " + descricaoSelecao() +
                 L", duracao total " +
                 std::to_wstring(duracaoTotalAtual()) +
                 L" ms, cada nota/batida na sua volta independente. "
                 L"Estimativa por pedaco de 250 ms: " +
                 textoEstimativa(g_app.projetoContinuo,
                                 kPedacoContinuoMs, false) +
                 L".");
    registrarVoltasContinuo(g_app.projetoContinuo, L"ligou o continuo");
    if (!iniciarFluxoContinuo(0)) {
        SetStatus(L"Não consegui abrir a saída de som do Windows.");
        return false;
    }
    SetStatus(L"Tocando continuamente " + descricaoSelecao() + L". " +
              fraseDuracaoTotal() +
              L" Cada nota ou batida tem sua volta independente, no "
              L"seu próprio tempo; cada alteração vale imediatamente, "
              L"sem precisar apertar Tocar de novo." +
              avisoTeto(false));
    return true;
}

// Toda alteração chama isto: com o contínuo marcado, agenda a troca
// da foto com debounce curto (50 ms) — vale imediatamente, a nota
// antiga para e só a nova toca, sem parar a reprodução.
void agendarAtualizacaoContinua(bool /*trocaImediata*/ = false) {
    if (!g_app.projeto.tocarContinuamente) return;
    if (g_app.window) {
        SetTimer(g_app.window, kTimerContinuo, 50, nullptr);
    }
}

void aoTimerContinuo() {
    KillTimer(g_app.window, kTimerContinuo);
    if (!g_app.projeto.tocarContinuamente) return;
    if (!g_app.reproducao.tocando) {
        tentarIniciarContinuo();
        return;
    }
    lerInterface();
    // Instrumento novo ainda carregando: o fluxo atual continua
    // tocando com a foto antiga e a troca espera ficar pronto, sem
    // travar nem entrar com reserva no lugar do som de verdade.
    const std::vector<std::string> faltando =
        instrumentosDoProjetoNaoCarregados(g_app.catalogo, g_app.projeto,
                                           false);
    if (g_app.cargaEmAndamento || !faltando.empty()) {
        if (!g_app.cargaEmAndamento) {
            iniciarCargaAssincrona(faltando[0], true);
        }
        if (g_app.window) SetTimer(g_app.window, kTimerContinuo, 250, nullptr);
        return;
    }
    // Alteração aplicada imediatamente: troca a foto, corta os
    // buffers (nota antiga para) e continua da posição atual com
    // os valores novos, cada evento na sua volta.
    const long long posicao = posicaoAtualContinuoMs();
    g_app.projetoContinuo = g_app.projeto;
    registrarLog(L"Alteracao aplicada imediatamente no continuo, na "
                 L"posicao " +
                 std::to_wstring(posicao) +
                 L" ms: som antigo cortado, so o novo toca. "
                 L"Estimativa por pedaco: " +
                 textoEstimativa(g_app.projetoContinuo,
                                 kPedacoContinuoMs, false) +
                 L".");
    registrarVoltasContinuo(g_app.projetoContinuo, L"alteracao");
    iniciarFluxoContinuo(posicao);
}

void aoParar() {
    registrarLog(L"Parar apertado.");
    pararReproducao(g_app.reproducao);
    pararReproducao(g_app.previa);
    if (g_app.window) KillTimer(g_app.window, kTimerContinuo);
    g_app.previaPendente = false;
    g_app.continuoAguardandoCarga = false;
    // Parar também desmarca o contínuo, pra caixa não mentir pro NVDA.
    g_app.projeto.tocarContinuamente = false;
    if (Controle* controle = controlePorChave("continuo")) {
        SendMessageW(controle->hwnd, BM_SETCHECK, BST_UNCHECKED, 0);
    }
    SetStatus(L"Parado.");
}

bool dialogoArquivo(bool salvar, const wchar_t* titulo,
                    const wchar_t* filtro, const wchar_t* extensaoPadrao,
                    std::wstring& caminho) {
    wchar_t buffer[4096] = {};
    if (!caminho.empty()) {
        wcsncpy_s(buffer, caminho.c_str(), _TRUNCATE);
    }
    OPENFILENAMEW dialogo{};
    dialogo.lStructSize = sizeof(dialogo);
    dialogo.hwndOwner = g_app.window;
    dialogo.lpstrFilter = filtro;
    dialogo.lpstrFile = buffer;
    dialogo.nMaxFile = 4096;
    dialogo.lpstrTitle = titulo;
    dialogo.lpstrDefExt = extensaoPadrao;
    dialogo.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR |
                    (salvar ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    const BOOL ok = salvar ? GetSaveFileNameW(&dialogo)
                           : GetOpenFileNameW(&dialogo);
    if (!ok) return false;
    caminho = buffer;
    return true;
}


// ------------------------------------------------------------------
// Adicionar instrumento do meu computador (pack próprio)
// ------------------------------------------------------------------
// Diálogo de arquivos do Windows com seleção múltipla (acessível,
// o mesmo que ele já usa pra abrir projeto). Devolve os caminhos.
bool dialogoArquivosWav(std::vector<std::wstring>& caminhos) {
    std::vector<wchar_t> buffer(65536, L'\0');
    OPENFILENAMEW dialogo{};
    dialogo.lStructSize = sizeof(dialogo);
    dialogo.hwndOwner = g_app.window;
    dialogo.lpstrFilter =
        L"Arquivos WAV do meu pack\0*.wav\0Todos os arquivos\0*.*\0";
    dialogo.lpstrFile = buffer.data();
    dialogo.nMaxFile = static_cast<DWORD>(buffer.size());
    dialogo.lpstrTitle =
        L"Escolher arquivos WAV do meu computador (pode selecionar vários)";
    dialogo.Flags = OFN_EXPLORER | OFN_ALLOWMULTISELECT |
                    OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&dialogo)) return false;
    // Um arquivo só: caminho completo. Vários: a primeira parte é a
    // pasta e as seguintes são os nomes, separados por zero.
    std::vector<std::wstring> partes;
    const wchar_t* atual = buffer.data();
    while (*atual != L'\0') {
        partes.emplace_back(atual);
        atual += partes.back().size() + 1;
    }
    caminhos.clear();
    if (partes.size() == 1) {
        caminhos.push_back(partes[0]);
    } else if (partes.size() > 1) {
        for (std::size_t i = 1; i < partes.size(); ++i) {
            caminhos.push_back(partes[0] + L"\\" + partes[i]);
        }
    }
    return !caminhos.empty();
}

// Seletor de pasta moderno do Windows (mesma janela do Explorer,
// navegável por teclado e NVDA).
bool dialogoPasta(std::wstring& pasta) {
    const HRESULT comInicializado =
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool ok = false;
    IFileOpenDialog* dialogo = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr,
                                   CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(&dialogo)))) {
        DWORD opcoes = 0;
        dialogo->GetOptions(&opcoes);
        dialogo->SetOptions(opcoes | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM |
                            FOS_PATHMUSTEXIST);
        dialogo->SetTitle(
            L"Escolher uma pasta com arquivos WAV do meu pack");
        dialogo->SetOkButtonLabel(L"Escolher esta pasta");
        if (SUCCEEDED(dialogo->Show(g_app.window))) {
            IShellItem* item = nullptr;
            if (SUCCEEDED(dialogo->GetResult(&item))) {
                PWSTR caminho = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,
                                                   &caminho))) {
                    pasta = caminho;
                    CoTaskMemFree(caminho);
                    ok = !pasta.empty();
                }
                item->Release();
            }
        }
        dialogo->Release();
    }
    if (SUCCEEDED(comInicializado)) CoUninitialize();
    return ok;
}

// Todos os WAV da pasta e das subpastas dela (pack costuma vir com
// subpasta por categoria).
void coletarWavsDaPasta(const std::wstring& pasta,
                        std::vector<std::wstring>& caminhos) {
    WIN32_FIND_DATAW dados{};
    HANDLE busca = FindFirstFileW((pasta + L"\\*").c_str(), &dados);
    if (busca == INVALID_HANDLE_VALUE) return;
    do {
        const std::wstring nome = dados.cFileName;
        if (nome == L"." || nome == L"..") continue;
        const std::wstring caminho = pasta + L"\\" + nome;
        if (dados.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            coletarWavsDaPasta(caminho, caminhos);
        } else if (terminaCom(nome, L".wav")) {
            caminhos.push_back(caminho);
        }
    } while (FindNextFileW(busca, &dados));
    FindClose(busca);
}

void aoEscolherArquivosLocais() {
    lerInterface();
    std::vector<std::wstring> escolhidos;
    if (!dialogoArquivosWav(escolhidos)) {
        focarChave("escolher-arquivos-locais");
        SetStatus(g_app.arquivosLocais.empty()
                      ? L"Escolha de arquivos cancelada. Nenhum arquivo "
                        L"WAV foi escolhido ainda."
                      : L"Escolha de arquivos cancelada. Continuam os " +
                            std::to_wstring(g_app.arquivosLocais.size()) +
                            L" arquivo(s) WAV escolhidos antes.");
        return;
    }
    g_app.arquivosLocais = std::move(escolhidos);
    reconstruir("confirmar-local");
    SetStatus(std::to_wstring(g_app.arquivosLocais.size()) +
              L" arquivo(s) WAV escolhido(s). Confira o nome, a "
              L"categoria e a nota base, depois aperte Confirmar "
              L"adicionar instrumento do meu computador.");
}

void aoEscolherPastaLocal() {
    lerInterface();
    std::wstring pasta;
    if (!dialogoPasta(pasta)) {
        focarChave("escolher-pasta-local");
        SetStatus(g_app.arquivosLocais.empty()
                      ? L"Escolha de pasta cancelada. Nenhum arquivo WAV "
                        L"foi escolhido ainda."
                      : L"Escolha de pasta cancelada. Continuam os " +
                            std::to_wstring(g_app.arquivosLocais.size()) +
                            L" arquivo(s) WAV escolhidos antes.");
        return;
    }
    std::vector<std::wstring> encontrados;
    coletarWavsDaPasta(pasta, encontrados);
    std::sort(encontrados.begin(), encontrados.end());
    if (encontrados.empty()) {
        focarChave("escolher-pasta-local");
        SetStatus(L"Não achei nenhum arquivo WAV na pasta " + pasta +
                  L" nem nas subpastas dela. Escolha outra pasta ou "
                  L"escolha os arquivos WAV direto.");
        return;
    }
    g_app.arquivosLocais = std::move(encontrados);
    reconstruir("confirmar-local");
    SetStatus(std::to_wstring(g_app.arquivosLocais.size()) +
              L" arquivo(s) WAV encontrado(s) na pasta " + pasta +
              L" e nas subpastas dela. Confira o nome, a categoria e a "
              L"nota base, depois aperte Confirmar adicionar "
              L"instrumento do meu computador.");
}

void aoConfirmarLocal() {
    lerInterface();
    // Nome vazio ou só espaços não registra.
    bool nomeVazio = true;
    for (const wchar_t c : g_app.nomeLocal) {
        if (c != L' ' && c != L'\t' && c != L'\r' && c != L'\n') {
            nomeVazio = false;
        }
    }
    if (nomeVazio) {
        focarChave("nome-local");
        SetStatus(L"Dê um nome ao instrumento do seu computador antes "
                  L"de confirmar, por exemplo Arrochadeira.");
        return;
    }
    if (g_app.arquivosLocais.empty()) {
        focarChave("escolher-arquivos-locais");
        SetStatus(L"Escolha os arquivos WAV do seu pack antes de "
                  L"confirmar: aperte Escolher arquivos WAV do meu "
                  L"computador ou Escolher uma pasta com arquivos WAV.");
        return;
    }
    const bool bateria = g_app.categoriaLocal == 1;
    registrarLog(L"Importando instrumento do computador: categoria " +
                 std::wstring(bateria ? L"bateria" : L"melodico") + L", " +
                 std::to_wstring(g_app.arquivosLocais.size()) +
                 L" arquivo(s) WAV, nota base " +
                 std::to_wstring(g_app.notaBaseLocal) + L"...");
    std::vector<std::string> arquivosUtf8;
    for (const std::wstring& caminho : g_app.arquivosLocais) {
        arquivosUtf8.push_back(paraUtf8(caminho));
    }
    ResultadoRegistroLocal resultado;
    std::string erro;
    std::vector<std::string> avisos;
    if (!registrarInstrumentoLocal(paraUtf8(pastaInstrumentosLocais()),
                                   paraUtf8(g_app.nomeLocal),
                                   bateria ? "bateria" : "melodico",
                                   arquivosUtf8, g_app.notaBaseLocal,
                                   resultado, erro, avisos)) {
        registrarLog(L"ERRO ao importar instrumento do computador: " +
                     paraWide(erro));
        focarChave("confirmar-local");
        SetStatus(paraWide(erro));
        return;
    }
    registrarLog(L"Instrumento do computador importado: categoria " +
                 std::wstring(bateria ? L"bateria" : L"melodico") + L", " +
                 std::to_wstring(resultado.totalArquivos) +
                 L" arquivo(s) WAV.");
    // Recarrega fábrica + locais: o instrumento novo já entra nas
    // caixas de combinação, marcado "(meu computador)".
    carregarCatalogoApp();
    g_app.painelLocalAberto = false;
    g_app.arquivosLocais.clear();
    g_app.nomeLocal.clear();
    // Deixa a categoria e o instrumento já selecionados no Adicionar
    // instrumento, pro próximo passo ser só confirmar lá.
    g_app.categoriaAdicionar = bateria ? 1 : 0;
    g_app.instrumentoAdicionarId = resultado.id;
    reconstruir("adicionar-instrumento");
    agendarAtualizacaoContinua();

    std::wstring status =
        L"Instrumento do seu computador adicionado: " +
        paraWide(resultado.nome) + L" (meu computador), categoria " +
        (bateria ? L"Bateria (kit)" : L"Melódico") + L", com " +
        std::to_wstring(resultado.totalArquivos) + L" arquivo(s) WAV";
    if (bateria) {
        status += L" virando " + std::to_wstring(resultado.totalArquivos) +
                  L" peça(s), " +
                  std::to_wstring(resultado.pecasComNota) +
                  L" com nota (timbal ou 808)";
    } else {
        status += L" virando " + std::to_wstring(resultado.totalArquivos) +
                  L" nota(s), " +
                  std::to_wstring(resultado.notasDetectadas) +
                  L" com a nota detectada do nome do arquivo";
    }
    status += L". Os arquivos foram copiados pra pasta "
              L"instrumentos-locais, ao lado do aplicativo, e ficam só "
              L"neste computador: não vão pro repositório nem pro zip.";
    if (!resultado.detalhes.empty()) {
        status += L" Detalhes: ";
        const std::size_t mostrar =
            std::min<std::size_t>(resultado.detalhes.size(), 8);
        for (std::size_t i = 0; i < mostrar; ++i) {
            if (i > 0) status += L"; ";
            status += paraWide(resultado.detalhes[i]);
        }
        if (resultado.detalhes.size() > mostrar) {
            status += L"; e mais " +
                      std::to_wstring(resultado.detalhes.size() - mostrar) +
                      L" detalhe(s)";
        }
        status += L".";
    }
    if (!avisos.empty()) {
        status += L" Avisos: ";
        const std::size_t mostrar = std::min<std::size_t>(avisos.size(), 4);
        for (std::size_t i = 0; i < mostrar; ++i) {
            if (i > 0) status += L"; ";
            status += paraWide(avisos[i]);
        }
        if (avisos.size() > mostrar) {
            status += L"; e mais " +
                      std::to_wstring(avisos.size() - mostrar) +
                      L" aviso(s)";
        }
        status += L".";
    }
    status += L" Pra usar, aperte Adicionar instrumento: a categoria e "
              L"o " +
              paraWide(resultado.nome) +
              L" (meu computador) já estão selecionados lá.";
    SetStatus(status);
}

void aoTocar() {
    lerInterface();
    if (totalEventos() == 0) {
        SetStatus(g_app.projeto.tocarContinuamente
                      ? L"Tocar continuamente está marcado, mas ainda não "
                        L"tem nenhuma nota ou batida. Adicione um "
                        L"instrumento e uma nota ou batida que eu começo "
                        L"a tocar sozinho."
                      : L"Ainda não tem nenhuma nota ou batida para tocar. "
                        L"Adicione um instrumento e depois uma nota ou "
                        L"batida dentro dele.");
        return;
    }
    if (g_app.projeto.tocarContinuamente) {
        pararReproducao(g_app.reproducao);
        if (!tentarIniciarContinuo()) {
            if (g_app.cargaEmAndamento) {
                SetStatus(L"Carregando instrumento... " +
                          g_app.cargaInstrumentoNome +
                          L". O contínuo começa sozinho quando ficar "
                          L"pronto.");
            } else {
                SetStatus(L"Com a seleção atual não sobrou nenhum "
                          L"instrumento audível. Mude a caixa Quais "
                          L"instrumentos tocar ou marque Tocar este "
                          L"instrumento. O contínuo continua marcado e "
                          L"começa quando houver som.");
            }
        }
        return;
    }
    // Tocar com instrumento ainda não lido: anuncia carregando,
    // lê antes de renderizar (sem buraco) e o status final avisa
    // se algum WAV faltou (som de reserva).
    const std::wstring avisoCarga = prepararComStatus(g_app.projeto, false);
    const std::vector<float> mixagem =
        renderizar(g_app.projeto, g_app.catalogo, false);
    if (picoMixagem(mixagem) <= 0.0f) {
        SetStatus(L"Com a seleção atual não sobrou nenhum instrumento "
                  L"audível. Mude a caixa Quais instrumentos tocar ou marque "
                  L"Tocar este instrumento." +
                  avisoCarga);
        return;
    }
    pararReproducao(g_app.previa);
    if (!iniciarReproducao(g_app.reproducao, mixagem, false)) {
        registrarLog(L"ERRO: nao consegui abrir a saida de som do "
                     L"Windows ao tocar.");
        SetStatus(L"Não consegui abrir a saída de som do Windows.");
        return;
    }
    registrarLog(L"Tocando (uma vez) " + descricaoSelecao() + L", duracao total " +
                 std::to_wstring(duracaoTotalAtual()) + L" ms.");
    SetStatus(L"Tocando " + descricaoSelecao() + L". " +
              fraseDuracaoTotal() +
              L" Aperte Parar para parar." + avisoTeto(false) + avisoCarga);
}

void aoExportar() {
    lerInterface();
    if (totalEventos() == 0) {
        SetStatus(L"Ainda não tem nenhuma nota ou batida para exportar. "
                  L"Adicione um instrumento e depois uma nota ou batida "
                  L"dentro dele.");
        return;
    }
    const bool mp3 = g_app.formatoExportacao == 0;
    if (mp3 && !arquivoExiste(pastaDoExe() + L"\\lame.exe")) {
        SetStatus(L"Não encontrei o lame.exe ao lado do aplicativo, então "
                  L"não consegui exportar em MP3. Você ainda pode exportar "
                  L"em WAV escolhendo o formato WAV.");
        return;
    }
    std::wstring caminho = mp3 ? L"meu-beat.mp3" : L"meu-beat.wav";
    if (!dialogoArquivo(true, L"Exportar o projeto inteiro",
                        mp3 ? L"Áudio MP3\0*.mp3\0Todos os arquivos\0*.*\0"
                            : L"Áudio WAV\0*.wav\0Todos os arquivos\0*.*\0",
                        mp3 ? L"mp3" : L"wav", caminho)) {
        SetStatus(L"Exportação cancelada. Nada foi gravado.");
        return;
    }
    if (mp3 && !terminaCom(caminho, L".mp3")) caminho += L".mp3";
    if (!mp3 && !terminaCom(caminho, L".wav")) caminho += L".wav";
    // Exportar carrega antes todos os instrumentos do projeto
    // ainda não lidos, anunciando; sem buraco no arquivo.
    registrarLog(L"Exportando o projeto inteiro em " +
                 std::wstring(mp3 ? L"MP3" : L"WAV") + L" para " +
                 nomeArquivoSo(caminho) + L", duracao total " +
                 std::to_wstring(duracaoTotalAtual()) + L" ms (" +
                 textoEstimativa(g_app.projeto, duracaoTotalAtual(),
                                 true) +
                 L")...");
    const std::wstring avisoCarga = prepararComStatus(g_app.projeto, true);
    std::wstring erro;
    if (!exportarArquivo(g_app.projeto, g_app.catalogo, caminho, erro)) {
        registrarLog(L"ERRO ao exportar: " + erro);
        SetStatus(erro + avisoCarga);
        return;
    }
    registrarLog(L"Exportado o projeto inteiro em " +
                 std::wstring(mp3 ? L"MP3" : L"WAV") + L" para o arquivo " +
                 nomeArquivoSo(caminho) + L" (" +
                 std::to_wstring(g_app.projeto.instrumentos.size()) +
                 L" instrumento(s), duracao total " +
                 std::to_wstring(duracaoTotalAtual()) + L" ms).");
    SetStatus(L"Exportado o projeto inteiro, todos os instrumentos "
              L"alinhados, em " +
              std::wstring(mp3 ? L"MP3" : L"WAV") + L" para " + caminho +
              L"." + avisoTeto(true) + avisoCarga);
}

void aoSalvar() {
    lerInterface();
    std::wstring caminho = L"meu-beat.json";
    if (!dialogoArquivo(true, L"Salvar projeto",
                        L"Projeto do Criar Música\0*.json\0Todos os "
                        L"arquivos\0*.*\0",
                        L"json", caminho)) {
        SetStatus(L"Salvar cancelado. Nada foi gravado.");
        return;
    }
    if (!terminaCom(caminho, L".json")) caminho += L".json";
    std::string erro;
    if (!salvarProjeto(paraUtf8(caminho), g_app.projeto, erro)) {
        registrarLog(L"ERRO ao salvar projeto: " + paraWide(erro));
        SetStatus(paraWide(erro));
        return;
    }
    registrarLog(L"Projeto salvo no arquivo " + nomeArquivoSo(caminho) +
                 L".");
    SetStatus(L"Projeto salvo em " + caminho + L".");
}

void aoAbrir() {
    std::wstring caminho;
    if (!dialogoArquivo(false, L"Abrir projeto",
                        L"Projeto do Criar Música\0*.json\0Todos os "
                        L"arquivos\0*.*\0",
                        L"json", caminho)) {
        SetStatus(L"Abrir cancelado. O projeto atual continua como está.");
        return;
    }
    Projeto aberto;
    std::string erro;
    if (!abrirProjeto(paraUtf8(caminho), aberto, erro)) {
        registrarLog(L"ERRO ao abrir projeto " + nomeArquivoSo(caminho) +
                     L": " + paraWide(erro));
        SetStatus(L"Não consegui abrir esse projeto: " + paraWide(erro));
        return;
    }
    registrarLog(L"Projeto aberto do arquivo " + nomeArquivoSo(caminho) +
                 L" (" +
                 std::to_wstring(aberto.instrumentos.size()) +
                 L" instrumento(s)).");
    pararReproducao(g_app.reproducao);
    pararReproducao(g_app.previa);
    g_app.previaPendente = false;
    g_app.continuoAguardandoCarga = false;
    g_app.statusAposCarga.clear();
    g_app.projeto = std::move(aberto);
    g_app.projetoContinuo = Projeto();
    g_app.painelAdicionarAberto = false;
    g_app.painelLocalAberto = false;
    g_app.scrollPos = 0;
    reconstruir("adicionar-instrumento");
    // Instrumento do computador que não está nesta máquina: avisa no
    // status, sem crashar; ele toca com som de reserva até o pack
    // ser adicionado de novo com o mesmo nome.
    std::wstring avisoLocal;
    const std::vector<std::string> ausentes =
        instrumentosLocaisAusentes(g_app.projeto, g_app.catalogo);
    if (!ausentes.empty()) {
        avisoLocal = L"Aviso: este projeto usa instrumento(s) do seu "
                     L"computador que não está(ão) nesta máquina: ";
        for (std::size_t i = 0; i < ausentes.size(); ++i) {
            if (i > 0) avisoLocal += L", ";
            avisoLocal += paraWide(ausentes[i]);
        }
        avisoLocal +=
            L". Ele(s) toca(m) com som de reserva até você adicionar o "
            L"pack de novo pelo botão Adicionar instrumento do meu "
            L"computador, com o mesmo nome. ";
    }
    if (g_app.projeto.instrumentos.empty()) {
        SetStatus(std::wstring(kStatusVazio) + L" " + fraseDuracaoTotal());
    } else if (g_app.projeto.tocarContinuamente &&
               tentarIniciarContinuo()) {
        if (!avisoLocal.empty()) {
            SetStatus(avisoLocal + L"Tocando continuamente " +
                      descricaoSelecao() + L". " + fraseDuracaoTotal());
        }
        // Sem aviso, o status já anunciou o contínuo com a duração.
    } else if (g_app.cargaEmAndamento) {
        // Contínuo do projeto aberto esperando o instrumento
        // carregar: começa sozinho quando ficar pronto.
        SetStatus(avisoLocal + L"Projeto aberto com " +
                  std::to_wstring(g_app.projeto.instrumentos.size()) +
                  L" instrumento(s). Carregando instrumento... " +
                  g_app.cargaInstrumentoNome +
                  L". O contínuo começa quando ficar pronto. " +
                  fraseDuracaoTotal());
    } else {
        SetStatus(avisoLocal + L"Projeto aberto com " +
                  std::to_wstring(g_app.projeto.instrumentos.size()) +
                  L" instrumento(s). " + fraseDuracaoTotal() +
                  L" Aperte Tocar para ouvir.");
    }
}

void aoConfirmarAdicionar() {
    lerInterface();
    const std::string categoria =
        g_app.categoriaAdicionar == 1 ? "bateria" : "melodico";
    if (g_app.instrumentoAdicionarId.empty()) {
        const std::vector<OpcaoInstrumento> opcoes =
            opcoesInstrumento(categoria);
        if (!opcoes.empty()) g_app.instrumentoAdicionarId = opcoes[0].id;
    }
    InstrumentoProjeto instrumento;
    instrumento.instrumentoId = g_app.instrumentoAdicionarId;
    instrumento.nome = nomeDoInstrumento(instrumento.instrumentoId, categoria);
    instrumento.categoria = categoria;
    instrumento.tocar = true;
    instrumento.volume = 80;
    g_app.projeto.instrumentos.push_back(instrumento);
    const int indice =
        static_cast<int>(g_app.projeto.instrumentos.size()) - 1;
    g_app.painelAdicionarAberto = false;
    registrarLog(L"Instrumento adicionado: " + nomeExibicao(indice) +
                 L" (id " + paraWide(instrumento.instrumentoId) +
                 L", categoria " + paraWide(categoria) + L"). Total: " +
                 std::to_wstring(g_app.projeto.instrumentos.size()) +
                 L" instrumento(s).");
    reconstruir(chaveInst(indice, "tocar"));
    agendarAtualizacaoContinua();
    SetStatus(nomeExibicao(indice) + L" adicionado. Aperte " +
              (categoria == "bateria"
                   ? L"Adicionar batida para colocar a primeira batida. "
                   : L"Adicionar nota para colocar a primeira nota. ") +
              fraseDuracaoTotal());
    // Adicionou ao projeto: já carrega os WAVs na thread, sem
    // travar, pra primeira nota/batida sair sem espera. Anuncia
    // carregando e, ao terminar, pronto.
    if (iniciarCargaAssincrona(instrumento.instrumentoId, true)) {
        g_app.statusAposCarga =
            L"Instrumento " + nomeExibicao(indice) + L" pronto. Aperte " +
            (categoria == "bateria"
                 ? L"Adicionar batida para colocar a primeira batida. "
                 : L"Adicionar nota para colocar a primeira nota. ") +
            fraseDuracaoTotal();
    }
}

void aoAdicionarEvento(int instrumento) {
    lerInterface();
    if (instrumento < 0 ||
        instrumento >= static_cast<int>(g_app.projeto.instrumentos.size())) {
        return;
    }
    InstrumentoProjeto& inst =
        g_app.projeto.instrumentos[static_cast<std::size_t>(instrumento)];
    const bool bateria = inst.categoria == "bateria";
    // A nota ou batida nova começa onde a última deste instrumento
    // termina, pra ir montando em sequência sem sobrepor sem querer.
    long long inicio = 0;
    for (const Evento& existente : inst.eventos) {
        // Conta em 64 bits: com valores sem limite, o fim pode
        // passar do inteiro de 32 bits sem transbordar a conta.
        const long long fim =
            static_cast<long long>(existente.inicioMs) +
            (std::max(1, existente.repeticoes) - 1LL) *
                existente.intervaloMs +
            existente.duracaoMs;
        inicio = std::max(inicio, fim);
    }
    inicio = std::min<long long>(inicio, 2147483647LL);
    Evento evento;
    evento.inicioMs = static_cast<int>(inicio);
    evento.duracaoMs = bateria ? 400 : 500;
    evento.repeticoes = 1;
    evento.intervaloMs = 500;
    if (bateria) {
        const std::vector<PecaUi> pecas = pecasDoInstrumento(inst);
        evento.pecaId = pecas.empty() ? "bumbo" : pecas[0].id;
        evento.midi = pecas.empty() ? 36 : pecas[0].midiBase;
    } else {
        // dó 4, ou a nota mais perto dele dentro da extensão deste
        // instrumento (kalimba, por exemplo, começa acima).
        const InstrumentoDef* def = g_app.catalogo.porId(inst.instrumentoId);
        evento.midi = def ? notaInicialNaExtensao(extensaoNotas(*def), 60)
                          : 60;
    }
    inst.eventos.push_back(evento);
    const int indice = static_cast<int>(inst.eventos.size()) - 1;
    registrarLog(std::wstring(bateria ? L"Batida adicionada ao "
                                      : L"Nota adicionada ao ") +
                 nomeExibicao(instrumento) + L": " +
                 (bateria ? paraWide(evento.pecaId)
                          : paraWide(nomeNota(evento.midi))) +
                 L", comeca em " + std::to_wstring(evento.inicioMs) +
                 L" ms, duracao " + std::to_wstring(evento.duracaoMs) +
                 L" ms.");
    reconstruir(bateria ? chaveEv(instrumento, indice, "peca")
                        : chaveEv(instrumento, indice, "nota-track"));
    SetStatus(std::wstring(bateria ? L"Batida " : L"Nota ") +
              std::to_wstring(indice + 1) + L" adicionada ao " +
              nomeExibicao(instrumento) + L", começando em " +
              std::to_wstring(inicio) +
              L" milissegundos. Já dá para apertar Tocar para ouvir. " +
              fraseDuracaoTotal());
    agendarAtualizacaoContinua();
    previaEvento(instrumento, indice);
}

void aoRemoverEvento(int instrumento, int evento) {
    lerInterface();
    if (instrumento < 0 ||
        instrumento >= static_cast<int>(g_app.projeto.instrumentos.size())) {
        return;
    }
    InstrumentoProjeto& inst =
        g_app.projeto.instrumentos[static_cast<std::size_t>(instrumento)];
    if (evento < 0 || evento >= static_cast<int>(inst.eventos.size())) return;
    const bool bateria = inst.categoria == "bateria";
    registrarLog(std::wstring(bateria ? L"Batida removida do "
                                      : L"Nota removida do ") +
                 nomeExibicao(instrumento) + L" (era a " +
                 std::to_wstring(evento + 1) + L").");
    g_app.previaPendente = false; // índices mudam com a remoção
    inst.eventos.erase(inst.eventos.begin() + evento);
    reconstruir(chaveInst(instrumento, "adicionar-evento"));
    agendarAtualizacaoContinua();
    SetStatus(std::wstring(bateria ? L"Batida removida do " : L"Nota removida do ") +
              nomeExibicao(instrumento) + L". " + fraseDuracaoTotal());
}

void aoRemoverInstrumento(int instrumento) {
    lerInterface();
    if (instrumento < 0 ||
        instrumento >= static_cast<int>(g_app.projeto.instrumentos.size())) {
        return;
    }
    const std::wstring nome = nomeExibicao(instrumento);
    registrarLog(L"Instrumento removido: " + nome + L".");
    g_app.previaPendente = false; // índices mudam com a remoção
    g_app.statusAposCarga.clear();
    g_app.projeto.instrumentos.erase(g_app.projeto.instrumentos.begin() +
                                     instrumento);
    if (g_app.projeto.modo == ModoSelecao::SomenteUm) {
        if (g_app.projeto.indiceSomente == instrumento) {
            g_app.projeto.modo = ModoSelecao::Tudo;
            g_app.projeto.indiceSomente = -1;
        } else if (g_app.projeto.indiceSomente > instrumento) {
            --g_app.projeto.indiceSomente;
        }
    }
    reconstruir("adicionar-instrumento");
    agendarAtualizacaoContinua();
    if (g_app.projeto.instrumentos.empty()) {
        SetStatus(std::wstring(kStatusVazio) + L" " + fraseDuracaoTotal());
    } else {
        SetStatus(nome + L" removido. " + fraseDuracaoTotal());
    }
}

// ------------------------------------------------------------------
// Sincronização deslizador <-> campo <-> rótulo
// ------------------------------------------------------------------
int valorModeloControle(const Controle& controle) {
    const InstrumentoProjeto& inst =
        g_app.projeto.instrumentos[static_cast<std::size_t>(controle.instrumento)];
    if (controle.tipo == TipoControle::TrackVolume ||
        controle.tipo == TipoControle::EditVolume) {
        return inst.volume;
    }
    const Evento& evento = inst.eventos[static_cast<std::size_t>(controle.evento)];
    if (controle.tipo == TipoControle::TrackNota ||
        controle.tipo == TipoControle::EditNota) {
        return evento.midi;
    }
    return valorCampo(evento, controle.campo);
}

void aplicarValorControle(const Controle& controle, int valor) {
    InstrumentoProjeto& inst =
        g_app.projeto.instrumentos[static_cast<std::size_t>(controle.instrumento)];
    if (controle.tipo == TipoControle::TrackVolume ||
        controle.tipo == TipoControle::EditVolume) {
        inst.volume = valor;
        return;
    }
    Evento& evento = inst.eventos[static_cast<std::size_t>(controle.evento)];
    if (controle.tipo == TipoControle::TrackNota ||
        controle.tipo == TipoControle::EditNota) {
        evento.midi = valor;
        return;
    }
    definirCampo(evento, controle.campo, valor);
}

std::wstring textoRotuloControle(const Controle& controle) {
    if (controle.tipo == TipoControle::TrackVolume ||
        controle.tipo == TipoControle::EditVolume) {
        return rotuloVolume(controle.instrumento);
    }
    if (controle.tipo == TipoControle::TrackNota ||
        controle.tipo == TipoControle::EditNota) {
        return rotuloNota(controle.instrumento, controle.evento);
    }
    for (const SpecCampo& spec : kCampos) {
        if (controle.campo == spec.campo) {
            return rotuloCampo(controle.instrumento, controle.evento, spec);
        }
    }
    return L"";
}

// Texto do campo de edição ao lado do deslizador: número exato nos
// valores numéricos; nome da nota em português no de nota.
std::wstring textoValorEdit(const Controle& controle) {
    const int valor = valorModeloControle(controle);
    if (controle.tipo == TipoControle::TrackNota ||
        controle.tipo == TipoControle::EditNota) {
        return paraWide(nomeNota(valor));
    }
    return std::to_wstring(valor);
}

bool ehDeslizador(const Controle& controle) {
    return controle.tipo == TipoControle::TrackVolume ||
           controle.tipo == TipoControle::TrackNota ||
           controle.tipo == TipoControle::TrackCampo;
}

// Aplica a faixa atual do controle no deslizador do Windows,
// mantendo a posição no valor exato do modelo.
void aplicarFaixaNoTrack(Controle& track) {
    const int valor = valorModeloControle(track);
    SendMessageW(track.hwnd, TBM_SETRANGEMIN, FALSE, track.faixa.minimo);
    SendMessageW(track.hwnd, TBM_SETRANGEMAX, TRUE, track.faixa.maximo);
    SendMessageW(track.hwnd, TBM_SETPOS, TRUE, valor);
}

// Deslizador sem limite: expande a faixa antes de o valor encostar
// na ponta (setas) ou pra incluir o valor digitado além dela. O
// valor nunca é cortado; quem anda é a faixa. A primeira expansão
// de cada controle fica pendente pra anunciar no status ao fim do
// arrasto ou ao sair do campo, sem tagarelar a cada passo.
void expandirFaixaSePreciso(Controle& track) {
    if (!track.semLimite) return;
    const int valor = valorModeloControle(track);
    if (expandirFaixaDeslizante(track.faixa, valor, track.margemExpansao,
                                track.passoExpansao)) {
        aplicarFaixaNoTrack(track);
        if (!track.expansaoJaAnunciada) {
            track.expansaoPendenteAnuncio = true;
        }
    }
}

// expandirFaixa=false só durante o arrasto do mouse: expandir no
// meio do arrasto mudaria o mapeamento posição->valor e o valor
// pularia; ao soltar (TB_ENDTRACK) a faixa expande.
void atualizarRotuloEPar(Controle& controle, bool veioDoEdit,
                         bool expandirFaixa = true) {
    const std::wstring rotulo = textoRotuloControle(controle);
    if (controle.rotulo) SetWindowTextW(controle.rotulo, rotulo.c_str());
    const int valor = valorModeloControle(controle);
    g_app.sincronizando = true;
    if (ehDeslizador(controle)) {
        SetWindowTextW(controle.hwnd, rotulo.c_str());
        if (expandirFaixa) expandirFaixaSePreciso(controle);
        // Valor aceito mais recente do deslizador: é a referência
        // do próximo passo de teclado (um aperto, um passo).
        controle.ultimoValor = valor;
        if (controle.par) {
            SetWindowTextW(controle.par, textoValorEdit(controle).c_str());
        }
    } else if (controle.par) {
        SetWindowTextW(controle.par, rotulo.c_str());
        if (Controle* track = controlePorHwnd(controle.par)) {
            // Digitou além da faixa: ela expande pra acompanhar,
            // nunca corta o valor digitado.
            expandirFaixaSePreciso(*track);
            SendMessageW(controle.par, TBM_SETPOS, TRUE, valor);
            track->ultimoValor = valor;
        }
        if (!veioDoEdit) {
            SetWindowTextW(controle.hwnd, textoValorEdit(controle).c_str());
        }
    } else if (!veioDoEdit) {
        SetWindowTextW(controle.hwnd, textoValorEdit(controle).c_str());
    }
    g_app.sincronizando = false;
}

// Ao fim do arrasto ou ao sair do campo: anuncia a duração nova se
// ela mudou e, na primeira vez que a faixa deste deslizador
// expandiu, avisa que ele não tem limite. Uma frase só, pra um
// anúncio não apagar o outro.
void anunciarExpansaoEDuracao(Controle& controle) {
    Controle* track = ehDeslizador(controle)
                          ? &controle
                          : (controle.par ? controlePorHwnd(controle.par)
                                          : nullptr);
    const bool anunciarExpansao =
        track && track->expansaoPendenteAnuncio &&
        !track->expansaoJaAnunciada;
    atualizarLinhaDuracao();
    const int atual = duracaoTotalAtual();
    const bool duracaoMudou =
        !g_app.duracaoAnunciadaValida || atual != g_app.duracaoAnunciada;
    if (!anunciarExpansao) {
        if (duracaoMudou) anunciarDuracaoSeMudou();
        return;
    }
    track->expansaoPendenteAnuncio = false;
    track->expansaoJaAnunciada = true;
    std::wstring frase =
        L"Esse deslizador não tem limite: a faixa expandiu pra "
        L"acompanhar o valor. " +
        textoRotuloControle(controle) +
        L". Pode continuar subindo ou descendo à vontade; o campo "
        L"ao lado guarda o valor exato.";
    if (duracaoMudou) {
        g_app.duracaoAnunciada = atual;
        g_app.duracaoAnunciadaValida = true;
        frase += L" " + fraseDuracaoTotal();
    }
    SetStatus(frase);
}

void aoMudarComboCategoria(Controle& controle) {
    const LRESULT sel = SendMessageW(controle.hwnd, CB_GETCURSEL, 0, 0);
    if (sel == CB_ERR) return;
    g_app.categoriaAdicionar = static_cast<int>(
        SendMessageW(controle.hwnd, CB_GETITEMDATA,
                     static_cast<WPARAM>(sel), 0));
    Controle* comboInstrumento = controlePorChave("instrumento-novo");
    if (!comboInstrumento) return;
    const std::string categoria =
        g_app.categoriaAdicionar == 1 ? "bateria" : "melodico";
    const std::vector<OpcaoInstrumento> opcoes = opcoesInstrumento(categoria);
    SendMessageW(comboInstrumento->hwnd, CB_RESETCONTENT, 0, 0);
    comboInstrumento->opcoesIds.clear();
    for (std::size_t i = 0; i < opcoes.size(); ++i) {
        const std::wstring nome = paraWide(opcoes[i].nome);
        SendMessageW(comboInstrumento->hwnd, CB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(nome.c_str()));
        SendMessageW(comboInstrumento->hwnd, CB_SETITEMDATA,
                     static_cast<WPARAM>(i), static_cast<LPARAM>(i));
        comboInstrumento->opcoesIds.push_back(opcoes[i].id);
    }
    if (!opcoes.empty()) {
        SendMessageW(comboInstrumento->hwnd, CB_SETCURSEL, 0, 0);
        g_app.instrumentoAdicionarId = opcoes[0].id;
    }
}

void aoComando(WPARAM wParam, LPARAM lParam) {
    const int id = LOWORD(wParam);
    const int notificacao = HIWORD(wParam);
    Controle* controle = controlePorId(id);
    if (!controle || g_app.construindo) return;
    HWND hwnd = reinterpret_cast<HWND>(lParam);

    if (notificacao == CBN_SETFOCUS || notificacao == BN_SETFOCUS ||
        notificacao == EN_SETFOCUS) {
        EnsureVisible(hwnd);
        return;
    }

    switch (controle->tipo) {
        case TipoControle::BotaoAdicionarInstrumento:
            if (notificacao != BN_CLICKED) return;
            lerInterface();
            g_app.painelAdicionarAberto = true;
            g_app.painelLocalAberto = false;
            reconstruir("categoria");
            SetStatus(L"Escolha a categoria e o instrumento ou variação, "
                      L"depois aperte Confirmar adicionar instrumento.");
            return;
        case TipoControle::BotaoCancelarAdicionar:
            if (notificacao != BN_CLICKED) return;
            lerInterface();
            g_app.painelAdicionarAberto = false;
            reconstruir("adicionar-instrumento");
            SetStatus(g_app.projeto.instrumentos.empty()
                          ? kStatusVazio
                          : L"Adicionar instrumento cancelado.");
            return;
        case TipoControle::BotaoConfirmarAdicionar:
            if (notificacao == BN_CLICKED) aoConfirmarAdicionar();
            return;
        case TipoControle::BotaoAdicionarLocal:
            if (notificacao != BN_CLICKED) return;
            lerInterface();
            g_app.painelLocalAberto = true;
            g_app.painelAdicionarAberto = false;
            reconstruir("nome-local");
            SetStatus(L"Adicionar instrumento do meu computador: dê um "
                      L"nome, escolha a categoria e a nota base, escolha "
                      L"os arquivos WAV do seu pack e aperte Confirmar "
                      L"adicionar instrumento do meu computador. Os "
                      L"arquivos ficam só neste computador.");
            return;
        case TipoControle::BotaoCancelarLocal:
            if (notificacao != BN_CLICKED) return;
            lerInterface();
            g_app.painelLocalAberto = false;
            reconstruir("adicionar-local");
            SetStatus(L"Adicionar instrumento do meu computador "
                      L"cancelado. Nada foi copiado.");
            return;
        case TipoControle::BotaoEscolherArquivosLocais:
            if (notificacao == BN_CLICKED) aoEscolherArquivosLocais();
            return;
        case TipoControle::BotaoEscolherPastaLocal:
            if (notificacao == BN_CLICKED) aoEscolherPastaLocal();
            return;
        case TipoControle::BotaoConfirmarLocal:
            if (notificacao == BN_CLICKED) aoConfirmarLocal();
            return;
        case TipoControle::ComboCategoriaLocal: {
            if (notificacao != CBN_SELCHANGE) return;
            registrarLog(L"Categoria do instrumento do computador "
                         L"mudando na lista.");
            const int categoriaAntes = g_app.categoriaLocal;
            lerInterface(); // guarda nome, nota base e a categoria nova
            if (g_app.categoriaLocal != categoriaAntes) {
                // Nota base padrão de cada categoria: dó 4 no
                // melódico, dó 2 (36) nas peças com nota da bateria.
                g_app.notaBaseLocal = g_app.categoriaLocal == 1 ? 36 : 60;
            }
            reconstruir("categoria-local");
            SetStatus(g_app.categoriaLocal == 1
                          ? L"Categoria Bateria (kit): cada arquivo WAV "
                            L"vira uma peça, com o nome vindo do "
                            L"arquivo. Timbal e 808 ganham nota, "
                            L"começando na nota base de 36 (dó 2), que "
                            L"você pode mudar no campo seguinte."
                          : L"Categoria Melódico: cada arquivo WAV vira "
                            L"uma nota. Nota no nome do arquivo é "
                            L"detectada sozinha; sem nota no nome, vale "
                            L"a nota base de 60 (dó 4), que você pode "
                            L"mudar no campo seguinte.");
            return;
        }
        case TipoControle::EditNomeLocal:
        case TipoControle::EditNotaBaseLocal:
            // Lidos ao confirmar ou reconstruir; nada a fazer por tecla.
            return;
        case TipoControle::BotaoAdicionarEvento:
            if (notificacao == BN_CLICKED) {
                aoAdicionarEvento(controle->instrumento);
            }
            return;
        case TipoControle::BotaoRemoverEvento:
            if (notificacao == BN_CLICKED) {
                aoRemoverEvento(controle->instrumento, controle->evento);
            }
            return;
        case TipoControle::BotaoRemoverInstrumento:
            if (notificacao == BN_CLICKED) {
                aoRemoverInstrumento(controle->instrumento);
            }
            return;
        case TipoControle::BotaoTocar:
            if (notificacao == BN_CLICKED) aoTocar();
            return;
        case TipoControle::BotaoParar:
            if (notificacao == BN_CLICKED) aoParar();
            return;
        case TipoControle::BotaoExportar:
            if (notificacao == BN_CLICKED) aoExportar();
            return;
        case TipoControle::BotaoSalvar:
            if (notificacao == BN_CLICKED) aoSalvar();
            return;
        case TipoControle::BotaoAbrir:
            if (notificacao == BN_CLICKED) aoAbrir();
            return;
        case TipoControle::BotaoAbrirLogs: {
            if (notificacao != BN_CLICKED) return;
            CreateDirectoryW(pastaLogs().c_str(), nullptr);
            registrarLog(L"Pasta de logs aberta pelo botao.");
            ShellExecuteW(g_app.window, L"open", pastaLogs().c_str(),
                          nullptr, nullptr, SW_SHOWNORMAL);
            SetStatus(L"Pasta de logs aberta. O arquivo log.log, "
                      L"dentro da pasta log ao lado do aplicativo, "
                      L"tem o registro desta abertura.");
            return;
        }
        case TipoControle::BotaoLimpar:
            if (notificacao != BN_CLICKED) return;
            pararReproducao(g_app.reproducao);
            pararReproducao(g_app.previa);
            KillTimer(g_app.window, kTimerContinuo);
            g_app.previaPendente = false;
            g_app.continuoAguardandoCarga = false;
            g_app.statusAposCarga.clear();
            {
                const bool continuo = g_app.projeto.tocarContinuamente;
                g_app.projeto = Projeto();
                g_app.projeto.tocarContinuamente = continuo;
                g_app.projetoContinuo = Projeto();
            }
            g_app.painelAdicionarAberto = false;
            g_app.painelLocalAberto = false;
            g_app.scrollPos = 0;
            registrarLog(L"Limpar tudo: projeto esvaziado.");
            reconstruir("adicionar-instrumento");
            SetStatus(std::wstring(kStatusVazio) + L" " +
                      fraseDuracaoTotal() +
                      (g_app.projeto.tocarContinuamente
                           ? L" Tocar continuamente continua marcado e "
                             L"começa sozinho quando houver uma nota ou "
                             L"batida."
                           : L""));
            return;
        case TipoControle::CheckTocarInstrumento:
            if (notificacao != BN_CLICKED) return;
            lerInterface();
            registrarLog(L"Caixa Tocar este instrumento mudou; vale "
                         L"imediatamente.");
            agendarAtualizacaoContinua(true);
            return;
        case TipoControle::CheckLoop: {
            if (notificacao != BN_CLICKED) return;
            const bool marcado =
                SendMessageW(controle->hwnd, BM_GETCHECK, 0, 0) ==
                BST_CHECKED;
            g_app.projeto.tocarContinuamente = marcado;
            registrarLog(marcado ? L"Tocar continuamente LIGADO."
                                 : L"Tocar continuamente DESLIGADO.");
            if (marcado) {
                lerInterface();
                g_app.projeto.tocarContinuamente = true;
                if (!tentarIniciarContinuo()) {
                    if (g_app.cargaEmAndamento) {
                        SetStatus(L"Tocar continuamente marcado. "
                                  L"Carregando instrumento... " +
                                  g_app.cargaInstrumentoNome +
                                  L". Começo a tocar sozinho quando "
                                  L"ficar pronto.");
                    } else {
                        SetStatus(
                            totalEventos() == 0
                                ? L"Tocar continuamente marcado. Adicione "
                                  L"um instrumento e uma nota ou batida "
                                  L"que eu começo a tocar sozinho."
                                : L"Tocar continuamente marcado, mas com "
                                  L"a seleção atual não há instrumento "
                                  L"audível. Ele começa sozinho quando "
                                  L"houver som.");
                    }
                }
            } else {
                pararReproducao(g_app.reproducao);
                KillTimer(g_app.window, kTimerContinuo);
                    g_app.continuoAguardandoCarga = false;
                SetStatus(L"Parou de tocar continuamente.");
            }
            return;
        }
        case TipoControle::ComboCategoria:
            if (notificacao == CBN_SELCHANGE) aoMudarComboCategoria(*controle);
            return;
        case TipoControle::ComboInstrumentoNovo: {
            if (notificacao != CBN_SELCHANGE) return;
            const LRESULT sel =
                SendMessageW(controle->hwnd, CB_GETCURSEL, 0, 0);
            if (sel >= 0 &&
                sel < static_cast<LRESULT>(controle->opcoesIds.size())) {
                g_app.instrumentoAdicionarId =
                    controle->opcoesIds[static_cast<std::size_t>(sel)];
            }
            return;
        }
        case TipoControle::ComboPeca: {
            if (notificacao != CBN_SELCHANGE) return;
            const int instrumento = controle->instrumento;
            const int evento = controle->evento;
            // Registra ANTES de processar: se algo fechar o
            // aplicativo navegando na lista, o log mostra a última
            // peça escolhida, com o kit.
            {
                const LRESULT sel =
                    SendMessageW(controle->hwnd, CB_GETCURSEL, 0, 0);
                const std::string pecaNova =
                    sel >= 0 &&
                            sel < static_cast<LRESULT>(
                                      controle->opcoesIds.size())
                        ? controle->opcoesIds[static_cast<std::size_t>(sel)]
                        : std::string("?");
                registrarLog(
                    L"Peca da batida " + std::to_wstring(evento + 1) +
                    L" do " +
                    (instrumento >= 0 &&
                             instrumento < static_cast<int>(
                                               g_app.projeto.instrumentos
                                                   .size())
                         ? nomeExibicao(instrumento)
                         : std::wstring(L"?")) +
                    L" mudando para " + paraWide(pecaNova) + L".");
            }
            const bool tinhaNota =
                instrumento >= 0 &&
                instrumento <
                    static_cast<int>(g_app.projeto.instrumentos.size()) &&
                evento >= 0 &&
                evento < static_cast<int>(
                             g_app.projeto
                                 .instrumentos[static_cast<std::size_t>(
                                     instrumento)]
                                 .eventos.size()) &&
                pecaTemNota(
                    g_app.projeto
                        .instrumentos[static_cast<std::size_t>(instrumento)],
                    g_app.projeto
                        .instrumentos[static_cast<std::size_t>(instrumento)]
                        .eventos[static_cast<std::size_t>(evento)]
                        .pecaId);
            lerInterface();
            // Vindo de peça sem nota pra peça com nota (808/timbal), a
            // nota começa na notaMidiPadrao do manifesto.
            if (!tinhaNota) {
                InstrumentoProjeto& inst =
                    g_app.projeto
                        .instrumentos[static_cast<std::size_t>(instrumento)];
                Evento& ev = inst.eventos[static_cast<std::size_t>(evento)];
                for (const PecaUi& peca : pecasDoInstrumento(inst)) {
                    if (peca.id == ev.pecaId && peca.temNota) {
                        ev.midi = peca.midiBase;
                    }
                }
            }
            // A peça nova pode ter ou não nota: reconstrói pra mostrar
            // ou esconder o deslizador de nota, foco de volta na peça.
            reconstruir(chaveEv(instrumento, evento, "peca"));
            // Trocou a peça: a antiga para, só a nova toca.
            agendarAtualizacaoContinua(true);
            previaEvento(instrumento, evento);
            return;
        }
        case TipoControle::ComboQuais:
            if (notificacao != CBN_SELCHANGE) return;
            lerInterface();
            registrarLog(L"Selecao de quais instrumentos tocar mudou "
                         L"para " +
                         descricaoSelecao() + L"; vale imediatamente.");
            agendarAtualizacaoContinua(true);
            if (!g_app.reproducao.tocando) {
                SetStatus(L"Para ouvir aqui: " + descricaoSelecao() +
                          L". Exportar continua gravando o projeto "
                          L"inteiro, todos os instrumentos.");
            }
            return;
        case TipoControle::ComboFormato:
            if (notificacao == CBN_SELCHANGE) lerInterface();
            return;
        case TipoControle::EditNota: {
            if (g_app.sincronizando) return;
            wchar_t texto[128] = {};
            GetWindowTextW(controle->hwnd, texto, 128);
            int valor = 0;
            const bool leu = analisarNotaDigitada(paraUtf8(texto), valor);
            const FaixaDeslizante extensao =
                extensaoNotaEvento(controle->instrumento, controle->evento);
            const bool dentro = leu && valor >= extensao.minimo &&
                                valor <= extensao.maximo;
            if (notificacao == EN_CHANGE) {
                // Digitando: só aplica nota legível dentro da
                // extensão; o campo continua com o texto dele até
                // sair, aí normaliza pro nome em português.
                if (dentro && valor != valorModeloControle(*controle)) {
                    registrarLog(L"Nota digitada mudando para " +
                                 paraWide(nomeNota(valor)) +
                                 L"; a nota antiga para, so a nova toca.");
                    aplicarValorControle(*controle, valor);
                    atualizarRotuloEPar(*controle, true);
                    atualizarLinhaDuracao();
                    agendarAtualizacaoContinua(true);
                    previaEvento(controle->instrumento, controle->evento);
                }
            } else if (notificacao == EN_KILLFOCUS) {
                if (dentro) {
                    registrarLog(L"Campo de nota digitado: " +
                                 textoRotuloControle(*controle) + L" -> " +
                                 paraWide(nomeNota(valor)) + L".");
                    aplicarValorControle(*controle, valor);
                }
                atualizarRotuloEPar(*controle, false);
                agendarAtualizacaoContinua(dentro);
                if (!leu) {
                    SetStatus(
                        L"Não entendi essa nota, então mantive " +
                        paraWide(nomeNota(valorModeloControle(*controle))) +
                        L". Digite o nome com a oitava, como dó "
                        L"sustenido 4, ou o número MIDI, como 61. A "
                        L"extensão deste instrumento vai de " +
                        paraWide(nomeNota(extensao.minimo)) + L" até " +
                        paraWide(nomeNota(extensao.maximo)) + L".");
                } else if (!dentro) {
                    SetStatus(
                        paraWide(nomeNota(valor)) +
                        L" está fora da extensão deste instrumento, que "
                        L"vai de " +
                        paraWide(nomeNota(extensao.minimo)) + L" até " +
                        paraWide(nomeNota(extensao.maximo)) +
                        L". Mantive " +
                        paraWide(nomeNota(valorModeloControle(*controle))) +
                        L"; o deslizador de nota escolhe dentro da "
                        L"extensão, do grave ao agudo.");
                } else {
                    anunciarDuracaoSeMudou();
                }
                previaEvento(controle->instrumento, controle->evento);
            }
            return;
        }
        case TipoControle::EditVolume:
        case TipoControle::EditCampo: {
            if (g_app.sincronizando) return;
            if (notificacao == EN_CHANGE) {
                int valor = 0;
                if (lerInteiroEdit(controle->hwnd, valor) &&
                    valor != valorModeloControle(*controle)) {
                    registrarLog(L"Valor digitado mudando: " +
                                 textoRotuloControle(*controle) + L" -> " +
                                 std::to_wstring(valor) +
                                 L" (vale imediatamente).");
                    aplicarValorControle(*controle, valor);
                    atualizarRotuloEPar(*controle, true);
                    atualizarLinhaDuracao();
                    agendarAtualizacaoContinua(true);
                }
            } else if (notificacao == EN_KILLFOCUS) {
                int valor = 0;
                const bool leu = lerInteiroEdit(controle->hwnd, valor);
                if (leu) {
                    registrarLog(L"Campo digitado: " +
                                 textoRotuloControle(*controle) + L" -> " +
                                 std::to_wstring(valor) + L".");
                    aplicarValorControle(*controle, valor);
                }
                atualizarRotuloEPar(*controle, false);
                agendarAtualizacaoContinua(leu);
                if (!leu) {
                    // Nada de corrigir em silêncio: avisa e mantém o
                    // valor que já estava.
                    SetStatus(
                        L"Não entendi esse valor, então mantive " +
                        textoRotuloControle(*controle) +
                        L". Digite um número inteiro, negativo também "
                        L"vale, sem limite: digitar além expande a "
                        L"faixa do deslizador.");
                    sincronizarDuracaoAnunciada();
                } else {
                    anunciarExpansaoEDuracao(*controle);
                }
            }
            return;
        }
        default:
            return;
    }
}

// Descarta repetições automáticas de seta/PageUp/PageDown que
// ficaram enfileiradas pra este deslizador enquanto a interface
// estava ocupada (prévia, carga, troca de ciclo). Sem isso, ao
// destravar elas aplicam em rajada e um aperto vira dois passos —
// duas notas de uma vez. O primeiro aperto nunca é descartado, e
// segurar a tecla com a interface respondendo continua andando:
// as repetições novas chegam depois e valem normalmente.
void descartarRepeticoesEnfileiradas(HWND hwnd) {
    MSG msg{};
    while (PeekMessageW(&msg, hwnd, WM_KEYDOWN, WM_KEYDOWN, PM_REMOVE)) {
        if (ehRepeticaoDeTeclaDePasso(
                static_cast<unsigned int>(msg.wParam),
                static_cast<long long>(msg.lParam))) {
            continue; // repetição enfileirada: descarta
        }
        // Tecla de verdade enfileirada (Tab, Enter...): devolve pra
        // fila e para de descartar.
        PostMessageW(msg.hwnd, msg.message, msg.wParam, msg.lParam);
        break;
    }
}

void aoDeslizador(HWND hwnd, int codigo) {
    Controle* controle = controlePorHwnd(hwnd);
    if (!controle || g_app.construindo || g_app.sincronizando) return;
    const bool linha = codigo == TB_LINEUP || codigo == TB_LINEDOWN;
    const bool pagina = codigo == TB_PAGEUP || codigo == TB_PAGEDOWN;
    const bool teclado = linha || pagina;
    int valor = static_cast<int>(SendMessageW(hwnd, TBM_GETPOS, 0, 0));
    if (teclado) {
        // Um aperto de seta anda exatamente um passo (um semitom
        // no deslizador de nota), nunca dois: se a posição pulou
        // mais que o passo da tecla, aceita só um passo a partir
        // do valor anterior e recoloca o deslizador nele.
        const int passo = linha ? 1 : controle->passoPagina;
        const int limitado =
            limitarPassoDeslizador(controle->ultimoValor, valor, passo);
        if (limitado != valor) {
            valor = limitado;
            SendMessageW(hwnd, TBM_SETPOS, TRUE, valor);
        }
    }
    if (codigo == TB_THUMBTRACK) controle->arrastandoMouse = true;
    const int valorAnterior = controle->ultimoValor;
    if (valor != valorAnterior) {
        std::wstring detalheNota;
        if (controle->tipo == TipoControle::TrackNota &&
            controle->instrumento >= 0 &&
            controle->instrumento <
                static_cast<int>(g_app.projeto.instrumentos.size()) &&
            controle->evento >= 0 &&
            controle->evento <
                static_cast<int>(
                    g_app.projeto
                        .instrumentos[static_cast<std::size_t>(
                            controle->instrumento)]
                        .eventos.size())) {
            detalheNota =
                L" (nota " + paraWide(nomeNota(valorAnterior)) + L" -> " +
                paraWide(nomeNota(valor)) + L", duracao do evento " +
                std::to_wstring(
                    g_app.projeto
                        .instrumentos[static_cast<std::size_t>(
                            controle->instrumento)]
                        .eventos[static_cast<std::size_t>(controle->evento)]
                        .duracaoMs) +
                L" ms; a nota antiga para, so a nova toca)";
        }
        registrarLog(L"Deslizador " + textoRotuloControle(*controle) +
                     L": " + std::to_wstring(valorAnterior) + L" -> " +
                     std::to_wstring(valor) + detalheNota +
                     (teclado ? L" (teclado)" : L" (mouse)") + L".");
    }
    aplicarValorControle(*controle, valor);
    // Sincroniza campo e rótulo e, nos sem limite, expande a faixa
    // antes de encostar na ponta: a próxima seta nunca bate em
    // parede. No de nota, a faixa é a extensão do instrumento.
    atualizarRotuloEPar(*controle, false, codigo != TB_THUMBTRACK);
    EnsureVisible(hwnd);
    atualizarLinhaDuracao();
    // Anúncio de duração/expansão no status: só no fim do arrasto
    // do mouse ou na primeira expansão por teclado (uma vez). Passo
    // de seta não anuncia a duração nova a cada aperto, pra não
    // interromper a leitura do valor pelo NVDA nem ficar "mudando
    // o tempo" na fala enquanto ele anda nas notas — a linha de
    // duração continua atualizada na tela, e o anúncio vem ao sair
    // do campo, terminar o arrasto ou mudar a estrutura.
    const bool fimDeArrasto =
        codigo == TB_ENDTRACK && controle->arrastandoMouse;
    if (codigo == TB_ENDTRACK) controle->arrastandoMouse = false;
    if (fimDeArrasto ||
        (teclado && controle->expansaoPendenteAnuncio)) {
        anunciarExpansaoEDuracao(*controle);
    }
    // Mudou qualquer valor (nota, milissegundos, repetições,
    // volume): vale imediatamente no contínuo — o som antigo é
    // cortado e o novo entra na hora, sem ficar no tempo antigo
    // nem com a nota antiga junto.
    agendarAtualizacaoContinua(valor != valorAnterior);
    // Prévia sonora de um em um ao mover o deslizador de nota.
    if (controle->tipo == TipoControle::TrackNota &&
        valor != valorAnterior) {
        previaEvento(controle->instrumento, controle->evento);
    }
    if (teclado) descartarRepeticoesEnfileiradas(hwnd);
}

void aoFimDeBuffer(LPARAM lParam) {
    auto* cabecalho = reinterpret_cast<WAVEHDR*>(lParam);
    Reproducao* reproducoes[] = {&g_app.reproducao, &g_app.previa};
    for (Reproducao* reproducao : reproducoes) {
        for (int i = 0; i < 4; ++i) {
            SlotReproducao& slot = reproducao->slots[i];
            if (&slot.cabecalho != cabecalho) continue;
            if (cabecalho->dwUser != reproducao->geracao ||
                cabecalho->dwUser != slot.geracao) {
                // Aviso velho, de reprodução já parada/trocada: o
                // slot já foi reusado com geração nova, então este
                // fim não é do buffer que está tocando agora.
                return;
            }
            slot.naFila = false;
            if (reproducao->saida &&
                (slot.cabecalho.dwFlags & WHDR_PREPARED)) {
                waveOutUnprepareHeader(reproducao->saida, &slot.cabecalho,
                                       sizeof(slot.cabecalho));
            }
            if (!reproducao->tocando || !reproducao->saida) return;
            if (reproducao->continuo && reproducao == &g_app.reproducao) {
                // Próximo pedaço do fluxo: cada evento na sua volta
                // independente, gerado na hora em 250 ms.
                if (!enfileirarPedacoContinuo(i)) {
                    registrarLog(L"ERRO: o continuo parou ao repor o "
                                 L"pedaco; tentando reiniciar sozinho.");
                    const long long posicao = posicaoAtualContinuoMs();
                    pararReproducao(*reproducao);
                    SetStatus(L"A reprodução parou por um erro de som. "
                              L"Vou tentar de novo sozinho; se não "
                              L"voltar, desmarque e marque Tocar "
                              L"continuamente.");
                    g_app.posicaoBaseContinuoMs = posicao;
                    agendarAtualizacaoContinua();
                }
                return;
            }
            reproducao->tocando = false;
            reproducao->continuo = false;
            ++reproducao->geracao;
            waveOutClose(reproducao->saida);
            reproducao->saida = nullptr;
            if (reproducao == &g_app.reproducao) {
                registrarLog(L"Terminou de tocar (fim natural).");
                SetStatus(L"Terminou de tocar.");
            }
            return;
        }
    }
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam,
                            LPARAM lParam) {
    switch (message) {
        case WM_CREATE:
            g_app.window = window;
            reconstruirAgora();
            return 0;
        case kMensagemReconstruir: {
            g_app.reconstrucaoPendente = false;
            const std::string foco = g_app.reconstrucaoPendenteFoco;
            g_app.reconstrucaoPendenteFoco.clear();
            reconstruirAgora(foco);
            return 0;
        }
        case WM_ACTIVATE:
            if (LOWORD(wParam) != WA_INACTIVE &&
                !g_app.chaveFoco.empty()) {
                focarChave(g_app.chaveFoco);
            }
            return 0;
        case WM_SIZE: {
            const int largura = std::max(320, LOWORD(lParam) - 32);
            for (Controle& controle : g_controles) {
                if (!controle.hwnd) continue;
                RECT rect{};
                GetWindowRect(controle.hwnd, &rect);
                MapWindowPoints(HWND_DESKTOP, window,
                                reinterpret_cast<POINT*>(&rect), 2);
                SetWindowPos(controle.hwnd, nullptr, rect.left, rect.top,
                             largura, rect.bottom - rect.top,
                             SWP_NOZORDER | SWP_NOACTIVATE);
            }
            UpdateScrollRange();
            return 0;
        }
        case WM_VSCROLL: {
            int novoPos = g_app.scrollPos;
            switch (LOWORD(wParam)) {
                case SB_LINEUP: novoPos -= 24; break;
                case SB_LINEDOWN: novoPos += 24; break;
                case SB_PAGEUP: novoPos -= 240; break;
                case SB_PAGEDOWN: novoPos += 240; break;
                case SB_THUMBTRACK:
                case SB_THUMBPOSITION: {
                    SCROLLINFO info{};
                    info.cbSize = sizeof(info);
                    info.fMask = SIF_TRACKPOS;
                    GetScrollInfo(window, SB_VERT, &info);
                    novoPos = info.nTrackPos;
                    break;
                }
                default: break;
            }
            ScrollTo(novoPos);
            return 0;
        }
        case WM_MOUSEWHEEL:
            ScrollTo(g_app.scrollPos -
                     GET_WHEEL_DELTA_WPARAM(wParam) / 2);
            return 0;
        case WM_HSCROLL:
            aoDeslizador(reinterpret_cast<HWND>(lParam), LOWORD(wParam));
            return 0;
        case WM_COMMAND:
            aoComando(wParam, lParam);
            return 0;
        case WM_TIMER:
            if (wParam == kTimerContinuo) aoTimerContinuo();
            return 0;
        case MM_WOM_DONE:
            aoFimDeBuffer(lParam);
            return 0;
        case kMensagemCargaPronta:
            aoCargaPronta();
            return 0;
        case kMensagemRenderContinuoPronto:
            aoRenderContinuoPronto();
            return 0;
        case WM_CLOSE:
            registrarLog(L"Janela fechando.");
            aguardarCarga();
            pararReproducao(g_app.reproducao);
            pararReproducao(g_app.previa);
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(window, message, wParam, lParam);
    }
}

void carregarCatalogoApp() {
    // Só manifestos (fábrica + locais): nenhum WAV na abertura nem
    // na recarga depois de importar pack local. Espera uma carga
    // em andamento antes de trocar o catálogo debaixo dela.
    aguardarCarga();
    g_app.avisosCatalogo.clear();
    carregarCatalogos(paraUtf8(localizarInstrumentos()),
                      paraUtf8(pastaInstrumentosLocais()), g_app.catalogo,
                      g_app.avisosCatalogo);
}

// CLI sem abrir janela, pro CI: lista o catálogo e exporta o projeto
// interno de teste (que nunca aparece na interface).
int executarCli(const std::vector<std::wstring>& argumentos) {
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        FILE* saida = nullptr;
        freopen_s(&saida, "CONOUT$", "w", stdout);
        freopen_s(&saida, "CONOUT$", "w", stderr);
        SetConsoleOutputCP(CP_UTF8);
    }
    carregarCatalogoApp();
    const std::wstring& comando = argumentos[1];
    if (comando == L"--listar-instrumentos") {
        std::printf("Instrumentos encontrados: %zu\n",
                    g_app.catalogo.instrumentos.size());
        for (const InstrumentoDef& def : g_app.catalogo.instrumentos) {
            std::printf("- %s | %s | %s | %s | %zu notas | %zu pecas\n",
                        def.id.c_str(), def.nome.c_str(),
                        def.categoria.c_str(),
                        def.local ? "meu computador" : "fabrica",
                        def.notas.size(), def.pecas.size());
        }
        for (const std::string& aviso : g_app.avisosCatalogo) {
            std::fprintf(stderr, "aviso: %s\n", aviso.c_str());
        }
        return 0;
    }
    if (comando == L"--exportar-teste-interno") {
        if (argumentos.size() < 3) {
            std::fprintf(stderr,
                         "uso: CriarMusicaBeat.exe "
                         "--exportar-teste-interno <arquivo.mp3|arquivo.wav>\n");
            return 2;
        }
        std::wstring erro;
        std::vector<std::string> avisosCarga;
        if (!exportarArquivo(criarProjetoTesteInterno(), g_app.catalogo,
                             argumentos[2], erro, &avisosCarga)) {
            std::fprintf(stderr, "%s\n", paraUtf8(erro).c_str());
            return 1;
        }
        for (const std::string& aviso : avisosCarga) {
            std::fprintf(stderr, "aviso: %s\n", aviso.c_str());
        }
        std::printf("Exportado: %s\n", paraUtf8(argumentos[2]).c_str());
        return 0;
    }
    if (comando == L"--ajuda" || comando == L"-h" || comando == L"--help") {
        std::printf(
            "CriarMusicaBeat.exe [--listar-instrumentos | "
            "--exportar-teste-interno <arquivo.mp3|arquivo.wav>]\n"
            "Sem argumentos, abre o aplicativo.\n");
        return 0;
    }
    std::fprintf(stderr, "argumento desconhecido: %s\n",
                 paraUtf8(comando).c_str());
    return 2;
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    int totalArgumentos = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &totalArgumentos);
    std::vector<std::wstring> argumentos;
    if (argv) {
        for (int i = 0; i < totalArgumentos; ++i) argumentos.push_back(argv[i]);
        LocalFree(argv);
    }
    const bool anteriorMorreu = sessaoAnteriorSemFechamento();
    abrirLog();
    SetUnhandledExceptionFilter(aoCrashar);
    std::set_terminate(aoTerminar);
    iniciarVigia();
    registrarLog(L"Aplicativo aberto (Criar Música — Beat).");
    if (anteriorMorreu) {
        registrarLog(
            L"A sessao anterior terminou sem fechamento normal; o "
            L"log dela foi preservado em log/crash-anterior.log "
            L"antes de limpar o log.log.");
    }
    if (argumentos.size() > 1) {
        registrarLog(L"Modo de linha de comando: " + argumentos[1]);
        const int resultadoCli = executarCli(argumentos);
        registrarLog(L"Aplicativo fechado (linha de comando, código " +
                     std::to_wstring(resultadoCli) + L").");
        pararVigia();
        fecharLog();
        return resultadoCli;
    }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX controles{};
    controles.dwSize = sizeof(controles);
    controles.dwICC = ICC_BAR_CLASSES;
    InitCommonControlsEx(&controles);

    g_app.font = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    carregarCatalogoApp();

    WNDCLASSW classe{};
    classe.lpfnWndProc = WindowProc;
    classe.hInstance = instance;
    classe.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    classe.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    classe.lpszClassName = L"CriarMusicaBeatWindow";
    RegisterClassW(&classe);

    RECT areaTrabalho{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &areaTrabalho, 0);
    const int altura = std::min(
        760, static_cast<int>(areaTrabalho.bottom - areaTrabalho.top));
    HWND window = CreateWindowExW(
        0, classe.lpszClassName, L"Criar Música — Beat",
        WS_OVERLAPPEDWINDOW | WS_VSCROLL, CW_USEDEFAULT, CW_USEDEFAULT, 860,
        altura, nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    ShowWindow(window, showCommand);
    UpdateWindow(window);
    focarChave("adicionar-instrumento");

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(window, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        // Lembra onde o foco estava, pra voltar ao mesmo controle
        // depois de Alt+Tab (mesmo padrão do Som de Casa).
        HWND focado = GetFocus();
        if (focado && IsChild(window, focado)) {
            if (Controle* controle = controlePorHwnd(focado)) {
                if (!controle->chave.empty()) {
                    g_app.chaveFoco = controle->chave;
                }
            }
        }
    }
    aguardarCarga();
    pararReproducao(g_app.reproducao);
    pararReproducao(g_app.previa);
    if (g_app.font) DeleteObject(g_app.font);
    registrarLog(L"Aplicativo fechado.");
    pararVigia();
    fecharLog();
    return static_cast<int>(msg.wParam);
}
