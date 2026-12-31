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

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>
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

// ------------------------------------------------------------------
// Reprodução com waveOut (buffer renderizado inteiro). No modo
// contínuo são dois buffers enfileirados: enquanto um toca, o outro
// já está pronto com o próximo ciclo; quando um termina, ele é
// reabastecido com a mixagem mais recente (com as alterações que o
// João fez) e volta pra fila. Assim a alteração entra no próximo
// ciclo, sem cortar a posição atual e sem voltar no player.
// ------------------------------------------------------------------
struct SlotReproducao {
    WAVEHDR cabecalho{};
    std::vector<std::int16_t> dados;
    bool naFila = false;
};

struct Reproducao {
    HWAVEOUT saida = nullptr;
    SlotReproducao slots[2];
    bool tocando = false;
    bool continuo = false;
};

struct App {
    HWND window = nullptr;
    HWND statusLabel = nullptr;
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

    bool construindo = false;
    bool sincronizando = false;
    int scrollPos = 0;
    int contentHeight = 0;
    std::string chaveFoco;

    Reproducao reproducao;
    Reproducao previa;
    // Mixagem re-renderizada depois de uma alteração, esperando o
    // próximo ciclo do contínuo pra entrar.
    std::vector<float> mixagemPendente;
    bool mixagemPendentePronta = false;
};

App g_app;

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
    if (waveOutPrepareHeader(reproducao.saida, &slot.cabecalho,
                             sizeof(slot.cabecalho)) != MMSYSERR_NOERROR) {
        return false;
    }
    slot.naFila = true;
    if (waveOutWrite(reproducao.saida, &slot.cabecalho,
                     sizeof(slot.cabecalho)) != MMSYSERR_NOERROR) {
        slot.naFila = false;
        waveOutUnprepareHeader(reproducao.saida, &slot.cabecalho,
                               sizeof(slot.cabecalho));
        return false;
    }
    return true;
}

void pararReproducao(Reproducao& reproducao) {
    if (!reproducao.saida) return;
    reproducao.tocando = false;
    reproducao.continuo = false;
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
    // Descarta avisos de fim já enfileirados, pra um aviso velho não
    // fechar a próxima reprodução que usar a mesma estrutura.
    if (g_app.window) {
        MSG msg{};
        while (PeekMessageW(&msg, g_app.window, MM_WOM_DONE, MM_WOM_DONE,
                            PM_REMOVE)) {
        }
    }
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
    if (waveOutOpen(&reproducao.saida, WAVE_MAPPER, &formato,
                    reinterpret_cast<DWORD_PTR>(g_app.window), 0,
                    CALLBACK_WINDOW) != MMSYSERR_NOERROR) {
        reproducao.saida = nullptr;
        return false;
    }
    converterParaInt16(estereo, reproducao.slots[0].dados);
    reproducao.continuo = continuo;
    reproducao.tocando = true;
    if (!enfileirarSlot(reproducao, 0)) {
        pararReproducao(reproducao);
        return false;
    }
    if (continuo) {
        // Segundo ciclo já enfileirado: sem buraco entre um e outro.
        reproducao.slots[1].dados = reproducao.slots[0].dados;
        if (!enfileirarSlot(reproducao, 1)) {
            pararReproducao(reproducao);
            return false;
        }
    }
    return true;
}

// ------------------------------------------------------------------
// Exportação: sempre o projeto inteiro, todos os instrumentos
// alinhados. MP3 pelo lame.exe ao lado do exe; WAV direto.
// ------------------------------------------------------------------
bool exportarArquivo(const Projeto& projeto, const Catalogo& catalogo,
                     const std::wstring& caminho, std::wstring& erro) {
    const std::vector<float> mixagem = renderizar(projeto, catalogo, true);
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
        opcoes.push_back({def->id, def->nome});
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
    return def ? def->nome : id;
}

struct PecaUi {
    std::string id;
    std::string nome;
    bool temNota = false;
};

std::vector<PecaUi> pecasDoInstrumento(const InstrumentoProjeto& instrumento) {
    std::vector<PecaUi> pecas;
    const InstrumentoDef* def = g_app.catalogo.porId(instrumento.instrumentoId);
    if (def && !def->pecas.empty()) {
        for (const Peca& peca : def->pecas) {
            pecas.push_back({peca.id, peca.nome, peca.temNota});
        }
        return pecas;
    }
    return {{"bumbo", "Bumbo", false},
            {"caixa", "Caixa", false},
            {"hihat-fechado", "Hi-hat fechado", false},
            {"hihat-aberto", "Hi-hat aberto", false},
            {"808", "808", true},
            {"timbal", "Timbal", true}};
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
    CheckTocarInstrumento,
    CheckSoUmaVez,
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

int adicionarTrack(const std::wstring& nome, int minimo, int maximo,
                   int valor, TipoControle tipo, const std::string& chave,
                   int instrumento, int evento, const std::string& campo) {
    const int indice = adicionarControle(
        TRACKBAR_CLASSW, nome, TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 32, tipo,
        chave, instrumento, evento, campo);
    Controle& controle = g_controles[static_cast<std::size_t>(indice)];
    controle.ultimoValor = valor;
    SendMessageW(controle.hwnd, TBM_SETRANGEMIN, FALSE, minimo);
    SendMessageW(controle.hwnd, TBM_SETRANGEMAX, TRUE, maximo);
    SendMessageW(controle.hwnd, TBM_SETLINESIZE, 0, 1);
    SendMessageW(controle.hwnd, TBM_SETPAGESIZE, 0,
                 tipo == TipoControle::TrackNota ? 1 : 10);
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
    int minimo;
    int maximo;
    bool comDeslizador;
};

const SpecCampo kCampos[] = {
    {"inicio", L"Começa em", L"milissegundos", -16000, 60000, true},
    {"duracao", L"Duração", L"milissegundos", -16000, 16000, true},
    {"repeticoes", L"Repetições", L"vezes", -64, 64, false},
    {"intervalo", L"Intervalo entre repetições", L"milissegundos", -8000, 16000,
     true},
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

void construirInterface() {
    g_y = 12;
    adicionarEstatico(L"Criar Música — Beat", 28);
    const int indiceStatus = adicionarEstatico(g_app.statusTexto, 72);
    g_app.statusLabel =
        g_controles[static_cast<std::size_t>(indiceStatus)].hwnd;
    adicionarEstatico(
        L"Instrumentos encontrados na pasta instrumentos: " +
            std::to_wstring(g_app.catalogo.instrumentos.size()) +
            (g_app.catalogo.instrumentos.empty()
                 ? L". Sem a pasta, uso sons de reserva pra nunca ficar mudo."
                 : L"."),
        24);
    adicionarEstatico(
        L"Valores negativos são aceitos em todos os campos: começo "
        L"negativo enrola pro fim do ciclo, intervalo zero ou negativo "
        L"prende a repetição, repetições zero ou negativa repete até "
        L"preencher o ciclo, duração negativa toca ao contrário e "
        L"volume negativo inverte a fase.",
        64);
    adicionarBotao(L"Adicionar instrumento",
                   TipoControle::BotaoAdicionarInstrumento,
                   "adicionar-instrumento");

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
        adicionarCheck(L"Tocar este instrumento", instrumento.tocar,
                       TipoControle::CheckTocarInstrumento,
                       chaveInst(inst, "tocar"), inst);
        const int rotuloVol = adicionarEstatico(rotuloVolume(inst));
        const int trackVol = adicionarTrack(
            rotuloVolume(inst), -100, 100, instrumento.volume,
            TipoControle::TrackVolume, chaveInst(inst, "volume-track"), inst,
            -1, "");
        adicionarEstatico(L"Volume do " + nomeExibicao(inst) +
                          L" em porcentagem, campo para digitar:");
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
                const int rotulo = adicionarEstatico(rotuloNota(inst, ev));
                const int track = adicionarTrack(
                    rotuloNota(inst, ev), 36, 84, evento.midi,
                    TipoControle::TrackNota, chaveEv(inst, ev, "nota-track"),
                    inst, ev, "");
                adicionarEstatico(
                    std::wstring(bateria ? L"Batida " : L"Nota ") +
                    std::to_wstring(e + 1) + L" do " + nomeExibicao(inst) +
                    L" em número MIDI, campo para digitar:");
                const int edit = adicionarEdit(
                    std::to_wstring(evento.midi), TipoControle::EditNota,
                    chaveEv(inst, ev, "nota-edit"), inst, ev, "");
                ligarPar(track, edit, rotulo);
            } else {
                adicionarEstatico(
                    L"Esta peça não tem nota: o deslizador de nota só aparece "
                    L"nas peças com nota, como o 808 e o timbal.",
                    40);
            }
            for (const SpecCampo& spec : kCampos) {
                if (std::string(spec.campo) == "repeticoes") {
                    adicionarCheck(
                        std::wstring(bateria ? L"Batida " : L"Nota ") +
                            std::to_wstring(e + 1) + L" do " +
                            nomeExibicao(inst) + L": Tocar só uma vez",
                        evento.tocarSoUmaVez, TipoControle::CheckSoUmaVez,
                        chaveEv(inst, ev, "so-uma-vez"), inst, ev);
                }
                const bool campoDesabilitado =
                    evento.tocarSoUmaVez &&
                    (std::string(spec.campo) == "repeticoes" ||
                     std::string(spec.campo) == "intervalo");
                const int rotulo =
                    adicionarEstatico(rotuloCampo(inst, ev, spec));
                int track = -1;
                if (spec.comDeslizador) {
                    track = adicionarTrack(
                        rotuloCampo(inst, ev, spec), spec.minimo, spec.maximo,
                        std::max(spec.minimo,
                                 std::min(spec.maximo,
                                          valorCampo(evento, spec.campo))),
                        TipoControle::TrackCampo,
                        chaveEv(inst, ev, std::string(spec.campo) + "-track"),
                        inst, ev, spec.campo);
                }
                adicionarEstatico(
                    rotuloCampo(inst, ev, spec) +
                    L". Campo para digitar em " + spec.unidade + L":" +
                    (campoDesabilitado
                         ? L" (desabilitado porque Tocar só uma vez está "
                           L"marcado; o valor fica guardado)"
                         : L""));
                const int edit = adicionarEdit(
                    std::to_wstring(valorCampo(evento, spec.campo)),
                    TipoControle::EditCampo,
                    chaveEv(inst, ev, std::string(spec.campo) + "-edit"), inst,
                    ev, spec.campo);
                if (track >= 0) {
                    ligarPar(track, edit, rotulo);
                } else {
                    g_controles[static_cast<std::size_t>(edit)].rotulo =
                        g_controles[static_cast<std::size_t>(rotulo)].hwnd;
                }
                if (campoDesabilitado) {
                    if (track >= 0) {
                        EnableWindow(
                            g_controles[static_cast<std::size_t>(track)].hwnd,
                            FALSE);
                    }
                    EnableWindow(
                        g_controles[static_cast<std::size_t>(edit)].hwnd,
                        FALSE);
                }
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

void reconstruir(const std::string& focoChave = "") {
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
    construirInterface();
    g_app.construindo = false;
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

bool lerInteiroEdit(HWND edit, int& valor) {
    wchar_t texto[64] = {};
    GetWindowTextW(edit, texto, 64);
    wchar_t* fim = nullptr;
    const long lido = wcstol(texto, &fim, 10);
    if (fim == texto) return false;
    valor = static_cast<int>(std::max(-1000000L, std::min(1000000L, lido)));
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
            case TipoControle::CheckSoUmaVez:
                if (evValido) {
                    g_app.projeto.instrumentos[static_cast<std::size_t>(inst)]
                        .eventos[static_cast<std::size_t>(ev)]
                        .tocarSoUmaVez =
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
                int valor = 0;
                if (evValido && lerInteiroEdit(controle.hwnd, valor)) {
                    g_app.projeto.instrumentos[static_cast<std::size_t>(inst)]
                        .eventos[static_cast<std::size_t>(ev)]
                        .midi = valor;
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
            default:
                break;
        }
    }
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
    Evento unico = copia.eventos[static_cast<std::size_t>(evento)];
    unico.inicioMs = 0;
    unico.repeticoes = 1;
    unico.intervaloMs = 0;
    // Prévia curta, preservando o sinal: duração negativa prévia ao
    // contrário também.
    unico.duracaoMs =
        (unico.duracaoMs < 0 ? -1 : 1) *
        std::max(250, std::min(900, std::abs(unico.duracaoMs)));
    copia.eventos = {unico};
    Projeto projetoPrevia;
    projetoPrevia.instrumentos = {copia};
    iniciarReproducao(g_app.previa,
                      renderizar(projetoPrevia, g_app.catalogo, true), false);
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

// Começa o contínuo se a caixa está marcada e já há o que ouvir.
// Com projeto vazio ou seleção sem som, a caixa fica marcada
// esperando: assim que houver nota audível, começa sozinho.
bool tentarIniciarContinuo() {
    if (!g_app.projeto.tocarContinuamente || g_app.reproducao.tocando) {
        return g_app.reproducao.tocando;
    }
    if (totalEventos() == 0) return false;
    const std::vector<float> mixagem =
        renderizar(g_app.projeto, g_app.catalogo, false);
    if (picoMixagem(mixagem) <= 0.0f) return false;
    pararReproducao(g_app.previa);
    g_app.mixagemPendentePronta = false;
    if (!iniciarReproducao(g_app.reproducao, mixagem, true)) {
        SetStatus(L"Não consegui abrir a saída de som do Windows.");
        return false;
    }
    SetStatus(L"Tocando continuamente " + descricaoSelecao() +
              L". Cada alteração que você fizer entra no próximo ciclo, "
              L"sem precisar apertar Tocar de novo." + avisoTeto(false));
    return true;
}

// Toda alteração chama isto: se o contínuo está tocando, agenda um
// re-render com debounce curto pra entrar no próximo ciclo; se está
// marcado esperando, tenta começar.
void agendarAtualizacaoContinua() {
    if (!g_app.projeto.tocarContinuamente) return;
    if (!g_app.reproducao.tocando) {
        tentarIniciarContinuo();
        return;
    }
    if (g_app.window) SetTimer(g_app.window, kTimerContinuo, 250, nullptr);
}

void aoTimerContinuo() {
    KillTimer(g_app.window, kTimerContinuo);
    if (!g_app.projeto.tocarContinuamente || !g_app.reproducao.tocando) {
        return;
    }
    lerInterface();
    // Mesmo se a seleção ficar sem som, o ciclo continua (silêncio)
    // e volta a soar quando houver instrumento audível de novo.
    g_app.mixagemPendente =
        renderizar(g_app.projeto, g_app.catalogo, false);
    g_app.mixagemPendentePronta = true;
}

void aoParar() {
    pararReproducao(g_app.reproducao);
    pararReproducao(g_app.previa);
    if (g_app.window) KillTimer(g_app.window, kTimerContinuo);
    g_app.mixagemPendentePronta = false;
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
            SetStatus(L"Com a seleção atual não sobrou nenhum instrumento "
                      L"audível. Mude a caixa Quais instrumentos tocar ou "
                      L"marque Tocar este instrumento. O contínuo continua "
                      L"marcado e começa quando houver som.");
        }
        return;
    }
    const std::vector<float> mixagem =
        renderizar(g_app.projeto, g_app.catalogo, false);
    if (picoMixagem(mixagem) <= 0.0f) {
        SetStatus(L"Com a seleção atual não sobrou nenhum instrumento "
                  L"audível. Mude a caixa Quais instrumentos tocar ou marque "
                  L"Tocar este instrumento.");
        return;
    }
    pararReproducao(g_app.previa);
    if (!iniciarReproducao(g_app.reproducao, mixagem, false)) {
        SetStatus(L"Não consegui abrir a saída de som do Windows.");
        return;
    }
    SetStatus(L"Tocando " + descricaoSelecao() +
              L". Aperte Parar para parar." + avisoTeto(false));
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
    std::wstring erro;
    if (!exportarArquivo(g_app.projeto, g_app.catalogo, caminho, erro)) {
        SetStatus(erro);
        return;
    }
    SetStatus(L"Exportado o projeto inteiro, todos os instrumentos "
              L"alinhados, em " +
              std::wstring(mp3 ? L"MP3" : L"WAV") + L" para " + caminho +
              L"." + avisoTeto(true));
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
        SetStatus(paraWide(erro));
        return;
    }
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
        SetStatus(L"Não consegui abrir esse projeto: " + paraWide(erro));
        return;
    }
    pararReproducao(g_app.reproducao);
    pararReproducao(g_app.previa);
    g_app.projeto = std::move(aberto);
    g_app.painelAdicionarAberto = false;
    g_app.scrollPos = 0;
    reconstruir("adicionar-instrumento");
    if (g_app.projeto.instrumentos.empty()) {
        SetStatus(kStatusVazio);
    } else if (g_app.projeto.tocarContinuamente &&
               tentarIniciarContinuo()) {
        // O status já anunciou o contínuo.
    } else {
        SetStatus(L"Projeto aberto com " +
                  std::to_wstring(g_app.projeto.instrumentos.size()) +
                  L" instrumento(s). Aperte Tocar para ouvir.");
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
    reconstruir(chaveInst(indice, "tocar"));
    agendarAtualizacaoContinua();
    SetStatus(nomeExibicao(indice) + L" adicionado. Aperte " +
              (categoria == "bateria"
                   ? L"Adicionar batida para colocar a primeira batida."
                   : L"Adicionar nota para colocar a primeira nota."));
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
    int inicio = 0;
    for (const Evento& existente : inst.eventos) {
        const int fim = existente.inicioMs +
                        (std::max(1, existente.repeticoes) - 1) *
                            existente.intervaloMs +
                        existente.duracaoMs;
        inicio = std::max(inicio, fim);
    }
    Evento evento;
    evento.inicioMs = inicio;
    evento.duracaoMs = bateria ? 400 : 500;
    evento.repeticoes = 1;
    evento.intervaloMs = 500;
    if (bateria) {
        const std::vector<PecaUi> pecas = pecasDoInstrumento(inst);
        evento.pecaId = pecas.empty() ? "bumbo" : pecas[0].id;
        evento.midi = 36;
    } else {
        evento.midi = 60;
    }
    inst.eventos.push_back(evento);
    const int indice = static_cast<int>(inst.eventos.size()) - 1;
    reconstruir(bateria ? chaveEv(instrumento, indice, "peca")
                        : chaveEv(instrumento, indice, "nota-track"));
    SetStatus(std::wstring(bateria ? L"Batida " : L"Nota ") +
              std::to_wstring(indice + 1) + L" adicionada ao " +
              nomeExibicao(instrumento) + L", começando em " +
              std::to_wstring(inicio) +
              L" milissegundos. Já dá para apertar Tocar para ouvir.");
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
    inst.eventos.erase(inst.eventos.begin() + evento);
    reconstruir(chaveInst(instrumento, "adicionar-evento"));
    agendarAtualizacaoContinua();
    SetStatus(std::wstring(bateria ? L"Batida removida do " : L"Nota removida do ") +
              nomeExibicao(instrumento) + L".");
}

void aoRemoverInstrumento(int instrumento) {
    lerInterface();
    if (instrumento < 0 ||
        instrumento >= static_cast<int>(g_app.projeto.instrumentos.size())) {
        return;
    }
    const std::wstring nome = nomeExibicao(instrumento);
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
        SetStatus(kStatusVazio);
    } else {
        SetStatus(nome + L" removido.");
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

void atualizarRotuloEPar(Controle& controle, bool veioDoEdit) {
    const std::wstring rotulo = textoRotuloControle(controle);
    if (controle.rotulo) SetWindowTextW(controle.rotulo, rotulo.c_str());
    const int valor = valorModeloControle(controle);
    g_app.sincronizando = true;
    if (controle.tipo == TipoControle::TrackVolume ||
        controle.tipo == TipoControle::TrackNota ||
        controle.tipo == TipoControle::TrackCampo) {
        SetWindowTextW(controle.hwnd, rotulo.c_str());
        if (controle.par) {
            SetWindowTextW(controle.par, std::to_wstring(valor).c_str());
        }
    } else if (controle.par) {
        SetWindowTextW(controle.par, rotulo.c_str());
        SendMessageW(controle.par, TBM_SETPOS, TRUE, valor);
        if (!veioDoEdit) {
            SetWindowTextW(controle.hwnd, std::to_wstring(valor).c_str());
        }
    } else if (!veioDoEdit) {
        SetWindowTextW(controle.hwnd, std::to_wstring(valor).c_str());
    }
    g_app.sincronizando = false;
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
        case TipoControle::BotaoLimpar:
            if (notificacao != BN_CLICKED) return;
            pararReproducao(g_app.reproducao);
            pararReproducao(g_app.previa);
            KillTimer(g_app.window, kTimerContinuo);
            g_app.mixagemPendentePronta = false;
            {
                const bool continuo = g_app.projeto.tocarContinuamente;
                g_app.projeto = Projeto();
                g_app.projeto.tocarContinuamente = continuo;
            }
            g_app.painelAdicionarAberto = false;
            g_app.scrollPos = 0;
            reconstruir("adicionar-instrumento");
            SetStatus(std::wstring(kStatusVazio) +
                      (g_app.projeto.tocarContinuamente
                           ? L" Tocar continuamente continua marcado e "
                             L"começa sozinho quando houver uma nota ou "
                             L"batida."
                           : L""));
            return;
        case TipoControle::CheckTocarInstrumento:
            if (notificacao != BN_CLICKED) return;
            lerInterface();
            agendarAtualizacaoContinua();
            return;
        case TipoControle::CheckSoUmaVez: {
            if (notificacao != BN_CLICKED) return;
            const int instrumento = controle->instrumento;
            const int evento = controle->evento;
            lerInterface();
            reconstruir(chaveEv(instrumento, evento, "so-uma-vez"));
            agendarAtualizacaoContinua();
            return;
        }
        case TipoControle::CheckLoop: {
            if (notificacao != BN_CLICKED) return;
            const bool marcado =
                SendMessageW(controle->hwnd, BM_GETCHECK, 0, 0) ==
                BST_CHECKED;
            g_app.projeto.tocarContinuamente = marcado;
            if (marcado) {
                lerInterface();
                g_app.projeto.tocarContinuamente = true;
                if (!tentarIniciarContinuo()) {
                    SetStatus(
                        totalEventos() == 0
                            ? L"Tocar continuamente marcado. Adicione um "
                              L"instrumento e uma nota ou batida que eu "
                              L"começo a tocar sozinho."
                            : L"Tocar continuamente marcado, mas com a "
                              L"seleção atual não há instrumento audível. "
                              L"Ele começa sozinho quando houver som.");
                }
            } else {
                pararReproducao(g_app.reproducao);
                KillTimer(g_app.window, kTimerContinuo);
                g_app.mixagemPendentePronta = false;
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
            lerInterface();
            // A peça nova pode ter ou não nota: reconstrói pra mostrar
            // ou esconder o deslizador de nota, foco de volta na peça.
            reconstruir(chaveEv(instrumento, evento, "peca"));
            agendarAtualizacaoContinua();
            previaEvento(instrumento, evento);
            return;
        }
        case TipoControle::ComboQuais:
            if (notificacao != CBN_SELCHANGE) return;
            lerInterface();
            agendarAtualizacaoContinua();
            if (!g_app.reproducao.tocando) {
                SetStatus(L"Para ouvir aqui: " + descricaoSelecao() +
                          L". Exportar continua gravando o projeto "
                          L"inteiro, todos os instrumentos.");
            }
            return;
        case TipoControle::ComboFormato:
            if (notificacao == CBN_SELCHANGE) lerInterface();
            return;
        case TipoControle::EditVolume:
        case TipoControle::EditNota:
        case TipoControle::EditCampo: {
            if (g_app.sincronizando) return;
            if (notificacao == EN_CHANGE) {
                int valor = 0;
                if (lerInteiroEdit(controle->hwnd, valor)) {
                    aplicarValorControle(*controle, valor);
                    atualizarRotuloEPar(*controle, true);
                    agendarAtualizacaoContinua();
                }
            } else if (notificacao == EN_KILLFOCUS) {
                int valor = 0;
                if (lerInteiroEdit(controle->hwnd, valor)) {
                    aplicarValorControle(*controle, valor);
                }
                atualizarRotuloEPar(*controle, false);
                agendarAtualizacaoContinua();
                if (controle->tipo == TipoControle::EditNota) {
                    previaEvento(controle->instrumento, controle->evento);
                }
            }
            return;
        }
        default:
            return;
    }
}

void aoDeslizador(HWND hwnd) {
    Controle* controle = controlePorHwnd(hwnd);
    if (!controle || g_app.construindo || g_app.sincronizando) return;
    const int valor =
        static_cast<int>(SendMessageW(hwnd, TBM_GETPOS, 0, 0));
    aplicarValorControle(*controle, valor);
    atualizarRotuloEPar(*controle, false);
    EnsureVisible(hwnd);
    agendarAtualizacaoContinua();
    // Prévia sonora de um em um ao mover o deslizador de nota.
    if (controle->tipo == TipoControle::TrackNota &&
        valor != controle->ultimoValor) {
        controle->ultimoValor = valor;
        previaEvento(controle->instrumento, controle->evento);
    }
}

void aoFimDeBuffer(LPARAM lParam) {
    auto* cabecalho = reinterpret_cast<WAVEHDR*>(lParam);
    Reproducao* reproducoes[] = {&g_app.reproducao, &g_app.previa};
    for (Reproducao* reproducao : reproducoes) {
        for (int i = 0; i < 2; ++i) {
            SlotReproducao& slot = reproducao->slots[i];
            if (&slot.cabecalho != cabecalho) continue;
            slot.naFila = false;
            if (reproducao->saida &&
                (slot.cabecalho.dwFlags & WHDR_PREPARED)) {
                waveOutUnprepareHeader(reproducao->saida, &slot.cabecalho,
                                       sizeof(slot.cabecalho));
            }
            if (!reproducao->tocando || !reproducao->saida) return;
            if (reproducao->continuo) {
                // Próximo ciclo: entra a mixagem re-renderizada com as
                // alterações, se houver; senão repete a atual.
                if (reproducao == &g_app.reproducao &&
                    g_app.mixagemPendentePronta) {
                    converterParaInt16(g_app.mixagemPendente, slot.dados);
                    g_app.mixagemPendentePronta = false;
                }
                if (!enfileirarSlot(*reproducao, i)) {
                    pararReproducao(*reproducao);
                    SetStatus(L"A reprodução parou por um erro de som.");
                }
                return;
            }
            reproducao->tocando = false;
            waveOutClose(reproducao->saida);
            reproducao->saida = nullptr;
            if (reproducao == &g_app.reproducao) {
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
            reconstruir();
            return 0;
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
            aoDeslizador(reinterpret_cast<HWND>(lParam));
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
        case WM_CLOSE:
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
    const std::wstring pasta = localizarInstrumentos();
    carregarCatalogo(paraUtf8(pasta), g_app.catalogo,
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
            std::printf("- %s | %s | %s | %zu notas | %zu pecas\n",
                        def.id.c_str(), def.nome.c_str(),
                        def.categoria.c_str(), def.notas.size(),
                        def.pecas.size());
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
        if (!exportarArquivo(criarProjetoTesteInterno(), g_app.catalogo,
                             argumentos[2], erro)) {
            std::fprintf(stderr, "%s\n", paraUtf8(erro).c_str());
            return 1;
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
    if (argumentos.size() > 1) return executarCli(argumentos);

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
    pararReproducao(g_app.reproducao);
    pararReproducao(g_app.previa);
    if (g_app.font) DeleteObject(g_app.font);
    return static_cast<int>(msg.wParam);
}
