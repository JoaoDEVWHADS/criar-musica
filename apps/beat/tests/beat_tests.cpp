// Testes do núcleo do Criar Música — Beat (rodam no Linux e no CI).
#include "beat_core.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

int falhas = 0;
int total = 0;

void verificar(bool condicao, const std::string& nome) {
    ++total;
    if (condicao) {
        std::printf("ok %d - %s\n", total, nome.c_str());
    } else {
        ++falhas;
        std::printf("FALHOU %d - %s\n", total, nome.c_str());
    }
}

bool perto(double a, double b, double tolerancia = 1e-6) {
    return std::fabs(a - b) <= tolerancia;
}

double energiaEntreMs(const std::vector<float>& estereo, int inicioMs,
                      int fimMs) {
    const std::size_t inicio =
        static_cast<std::size_t>(inicioMs) * beat::kSampleRate / 1000;
    const std::size_t fim =
        static_cast<std::size_t>(fimMs) * beat::kSampleRate / 1000;
    double soma = 0.0;
    for (std::size_t i = inicio; i < fim && i * 2 + 1 < estereo.size(); ++i) {
        soma += std::fabs(estereo[i * 2]) + std::fabs(estereo[i * 2 + 1]);
    }
    return soma;
}

float pico(const std::vector<float>& estereo) {
    float maior = 0.0f;
    for (const float valor : estereo) maior = std::max(maior, std::fabs(valor));
    return maior;
}

beat::InstrumentoProjeto instrumentoMelodico(const std::string& id, int midi,
                                             int inicioMs, int duracaoMs) {
    beat::InstrumentoProjeto instrumento;
    instrumento.instrumentoId = id;
    instrumento.nome = id;
    instrumento.categoria = "melodico";
    instrumento.volume = 100;
    beat::Evento evento;
    evento.midi = midi;
    evento.inicioMs = inicioMs;
    evento.duracaoMs = duracaoMs;
    instrumento.eventos.push_back(evento);
    return instrumento;
}

void testarAgendamento() {
    beat::Evento evento;
    evento.inicioMs = 100;
    evento.duracaoMs = 200;
    evento.repeticoes = 4;
    evento.intervaloMs = 250;
    const std::vector<int> inicios = beat::iniciosDoEvento(evento);
    verificar(inicios == std::vector<int>({100, 350, 600, 850}),
              "repetições expandem os inícios em ms");

    beat::Projeto projeto;
    beat::InstrumentoProjeto instrumento =
        instrumentoMelodico("piano", 60, 0, 500);
    instrumento.eventos[0].repeticoes = 3;
    instrumento.eventos[0].intervaloMs = 1000;
    projeto.instrumentos.push_back(instrumento);
    verificar(beat::duracaoProjetoMs(projeto) == 2500,
              "duração do projeto considera repetições e intervalo");
    verificar(beat::duracaoProjetoMs(beat::Projeto()) == 0,
              "projeto vazio tem duração zero");
}

void testarNotasEPitch() {
    verificar(beat::nomeNota(60) == "dó 4", "nome da nota 60 é dó 4");
    verificar(beat::nomeNota(61) == "dó sustenido 4",
              "nome da nota 61 é dó sustenido 4");
    verificar(beat::nomeNota(36) == "dó 2", "nome da nota 36 é dó 2");
    verificar(beat::nomeNota(84) == "dó 6", "nome da nota 84 é dó 6");
    // As doze notas de uma oitava, em português, pro campo ao lado
    // do deslizador de nota que o NVDA lê.
    const char* oitava4[12] = {"dó 4",          "dó sustenido 4",
                               "ré 4",          "ré sustenido 4",
                               "mi 4",          "fá 4",
                               "fá sustenido 4", "sol 4",
                               "sol sustenido 4", "lá 4",
                               "lá sustenido 4", "si 4"};
    bool nomesOk = true;
    for (int i = 0; i < 12; ++i) {
        nomesOk = nomesOk && beat::nomeNota(60 + i) == oitava4[i];
    }
    verificar(nomesOk, "as 12 notas da oitava 4 em português, com sustenidos");
    verificar(beat::nomeNota(0) == "dó -1" && beat::nomeNota(127) == "sol 9" &&
                  beat::nomeNota(59) == "si 3" && beat::nomeNota(72) == "dó 5",
              "oitavas nas pontas da faixa MIDI");
    // Digitar no campo da nota: nome em português ou número MIDI.
    int midi = -1;
    verificar(beat::analisarNotaDigitada("dó sustenido 4", midi) && midi == 61,
              "digitar dó sustenido 4 vira MIDI 61");
    verificar(beat::analisarNotaDigitada("do sustenido 4", midi) && midi == 61,
              "digitar sem acento também vale");
    verificar(beat::analisarNotaDigitada("ré bemol 4", midi) && midi == 61,
              "ré bemol 4 é a mesma nota que dó sustenido 4");
    verificar(beat::analisarNotaDigitada("sol 2", midi) && midi == 43,
              "digitar sol 2 vira MIDI 43");
    verificar(beat::analisarNotaDigitada("si 3", midi) && midi == 59,
              "digitar si 3 vira MIDI 59");
    verificar(beat::analisarNotaDigitada("60", midi) && midi == 60,
              "digitar o número MIDI puro também vale");
    verificar(beat::analisarNotaDigitada("C#4", midi) && midi == 61 &&
                  beat::analisarNotaDigitada("Db4", midi) && midi == 61,
              "nome curto C#4/Db4 também vale");
    verificar(!beat::analisarNotaDigitada("dó", midi) &&
                  !beat::analisarNotaDigitada("dó sustenido", midi) &&
                  !beat::analisarNotaDigitada("banana 4", midi) &&
                  !beat::analisarNotaDigitada("", midi),
              "nota sem oitava ou ilegível é recusada, sem adivinhar");
    verificar(perto(beat::fatorPitch(60, 72), 2.0),
              "uma oitava acima dobra o fator de pitch");
    verificar(perto(beat::fatorPitch(60, 48), 0.5),
              "uma oitava abaixo corta o fator de pitch pela metade");
    verificar(perto(beat::fatorPitch(60, 60), 1.0),
              "mesma nota mantém o fator de pitch");
}

void testarRenderComSample() {
    // Sample sintético constante de 100 ms gravado em Dó 4 (60).
    beat::Catalogo catalogo;
    beat::InstrumentoDef def;
    def.id = "piano";
    def.nome = "Piano";
    def.categoria = "melodico";
    def.tipo = "piano";
    beat::NotaAmostrada nota;
    nota.midi = 60;
    nota.carregada = true;
    nota.amostra.taxa = beat::kSampleRate;
    nota.amostra.canais = 1;
    nota.amostra.dados.assign(beat::kSampleRate / 10, 0.5f);
    def.notas.push_back(nota);
    catalogo.instrumentos.push_back(def);

    // Na mesma nota, o sample dura os 100 ms dele.
    beat::Projeto projeto;
    projeto.instrumentos.push_back(instrumentoMelodico("piano", 60, 0, 1000));
    std::vector<float> mix = beat::renderizar(projeto, catalogo, true);
    verificar(energiaEntreMs(mix, 10, 90) > 0.0,
              "render toca o sample na nota gravada");
    verificar(energiaEntreMs(mix, 200, 900) == 0.0,
              "sample sem sustentação acaba e fica silêncio");

    // Uma oitava acima, reamostrado ao dobro da velocidade: ~50 ms.
    projeto.instrumentos[0].eventos[0].midi = 72;
    mix = beat::renderizar(projeto, catalogo, true);
    verificar(energiaEntreMs(mix, 10, 40) > 0.0,
              "pitch-shift pra cima ainda toca no começo");
    verificar(energiaEntreMs(mix, 80, 900) == 0.0,
              "pitch-shift pra cima encurta o sample");

    // Uma oitava abaixo, metade da velocidade: ~200 ms.
    projeto.instrumentos[0].eventos[0].midi = 48;
    mix = beat::renderizar(projeto, catalogo, true);
    verificar(energiaEntreMs(mix, 120, 180) > 0.0,
              "pitch-shift pra baixo alonga o sample");

    // Duração curta corta com release, sem passar do fim.
    projeto.instrumentos[0].eventos[0].midi = 60;
    projeto.instrumentos[0].eventos[0].duracaoMs = 30;
    mix = beat::renderizar(projeto, catalogo, true);
    verificar(energiaEntreMs(mix, 60, 500) == 0.0,
              "duração do evento corta o som");

    // Repetição aparece nos intervalos certos.
    projeto.instrumentos[0].eventos[0].duracaoMs = 50;
    projeto.instrumentos[0].eventos[0].repeticoes = 3;
    projeto.instrumentos[0].eventos[0].intervaloMs = 300;
    mix = beat::renderizar(projeto, catalogo, true);
    verificar(energiaEntreMs(mix, 310, 340) > 0.0 &&
                  energiaEntreMs(mix, 610, 640) > 0.0 &&
                  energiaEntreMs(mix, 150, 250) == 0.0,
              "repetições soam nos intervalos em ms");

    // Sustentado com loop: sample curto segura a duração inteira.
    catalogo.instrumentos[0].sustenta = true;
    catalogo.instrumentos[0].loopInicioMs = 10;
    catalogo.instrumentos[0].loopFimMs = 90;
    projeto.instrumentos[0].eventos[0].duracaoMs = 1000;
    projeto.instrumentos[0].eventos[0].repeticoes = 1;
    mix = beat::renderizar(projeto, catalogo, true);
    verificar(energiaEntreMs(mix, 800, 950) > 0.0,
              "instrumento sustentado respeita o loop do manifesto");
}

void testarSelecaoEExportacao() {
    // Sem catálogo: entra a síntese de reserva.
    const beat::Catalogo vazio;
    beat::Projeto projeto;
    projeto.instrumentos.push_back(instrumentoMelodico("piano", 62, 0, 300));
    projeto.instrumentos.push_back(instrumentoMelodico("sino", 69, 1000, 300));

    // Audição "somente um": o segundo instrumento não soa.
    projeto.modo = beat::ModoSelecao::SomenteUm;
    projeto.indiceSomente = 0;
    std::vector<float> mix = beat::renderizar(projeto, vazio, false);
    verificar(energiaEntreMs(mix, 10, 200) > 0.0 &&
                  energiaEntreMs(mix, 1010, 1200) == 0.0,
              "audição somente um toca só o instrumento escolhido");

    // Exportação é o projeto inteiro, mesmo fora da seleção.
    mix = beat::renderizar(projeto, vazio, true);
    verificar(energiaEntreMs(mix, 1010, 1200) > 0.0,
              "exportação inclui instrumento fora da seleção");

    // Caixa "Tocar este instrumento" desmarcada: fora da audição
    // "somente selecionados", mas dentro da exportação.
    projeto.modo = beat::ModoSelecao::SomenteSelecionados;
    projeto.instrumentos[1].tocar = false;
    mix = beat::renderizar(projeto, vazio, false);
    verificar(energiaEntreMs(mix, 1010, 1200) == 0.0,
              "audição somente selecionados respeita a caixa desmarcada");
    mix = beat::renderizar(projeto, vazio, true);
    verificar(energiaEntreMs(mix, 1010, 1200) > 0.0,
              "exportação inclui instrumento desmarcado");

    // Volume zero continua zero até na exportação.
    projeto.instrumentos[1].volume = 0;
    mix = beat::renderizar(projeto, vazio, true);
    verificar(energiaEntreMs(mix, 1010, 1200) == 0.0,
              "exportação respeita o volume de cada instrumento");

    verificar(pico(mix) <= 0.98f, "mixagem não passa de 0,98 de pico");
    verificar(pico(mix) > 0.0f, "síntese de reserva nunca deixa mudo");
}

void testarWav() {
    namespace fs = std::filesystem;
    const fs::path caminho =
        fs::temp_directory_path() / "criar-musica-beat-teste.wav";
    std::vector<float> estereo;
    for (int i = 0; i < beat::kSampleRate / 10; ++i) {
        estereo.push_back(0.25f);
        estereo.push_back(-0.5f);
    }
    std::string erro;
    verificar(beat::escreverWav(caminho.string(), estereo, beat::kSampleRate,
                                erro),
              "escreve WAV 16 bits estéreo");
    beat::Amostra lida;
    verificar(beat::lerWav(caminho.string(), lida, erro),
              "lê o WAV escrito de volta");
    verificar(lida.canais == 2 && lida.taxa == beat::kSampleRate &&
                  lida.quadros() == estereo.size() / 2,
              "WAV round-trip mantém canais, taxa e quadros");
    verificar(!lida.dados.empty() && perto(lida.dados[0], 0.25, 0.001) &&
                  perto(lida.dados[1], -0.5, 0.001),
              "WAV round-trip mantém os valores das amostras");
    std::error_code ec;
    fs::remove(caminho, ec);
}

void testarJson() {
    beat::Json json;
    std::string erro;
    verificar(beat::analisarJson(
                  "{\"nome\":\"D\\u00f3\",\"lista\":[1,2.5,true,null]}", json,
                  erro),
              "parser JSON lê objeto, lista e escape unicode");
    verificar(json.textoDe("nome") == "Dó", "escape \\u vira UTF-8");

    beat::Projeto projeto = beat::criarProjetoTesteInterno();
    projeto.modo = beat::ModoSelecao::SomenteSelecionados;
    projeto.instrumentos[0].tocar = false;
    const std::string texto =
        beat::serializarJson(beat::projetoParaJson(projeto));
    beat::Json relido;
    verificar(beat::analisarJson(texto, relido, erro),
              "JSON do projeto serializado é relido");
    beat::Projeto volta;
    verificar(beat::projetoDeJson(relido, volta, erro),
              "projeto volta do JSON");
    verificar(volta.instrumentos.size() == 2 &&
                  volta.instrumentos[0].instrumentoId == "piano" &&
                  volta.instrumentos[1].instrumentoId == "kit-trap" &&
                  !volta.instrumentos[0].tocar &&
                  volta.modo == beat::ModoSelecao::SomenteSelecionados &&
                  volta.tocarContinuamente,
              "JSON round-trip mantém instrumentos, seleção e loop");
    verificar(volta.instrumentos[1].eventos.size() ==
                  projeto.instrumentos[1].eventos.size() &&
                  volta.instrumentos[1].eventos[8].pecaId == "caixa" &&
                  volta.instrumentos[1].eventos[8].repeticoes == 4,
              "JSON round-trip mantém peças e repetições");

    namespace fs = std::filesystem;
    const fs::path caminho =
        fs::temp_directory_path() / "criar-musica-beat-projeto.json";
    verificar(beat::salvarProjeto(caminho.string(), projeto, erro),
              "salva projeto em arquivo JSON");
    beat::Projeto aberto;
    verificar(beat::abrirProjeto(caminho.string(), aberto, erro) &&
                  aberto.instrumentos.size() == 2,
              "abre projeto do arquivo JSON");
    std::error_code ec;
    fs::remove(caminho, ec);
}

void testarCatalogo() {
    namespace fs = std::filesystem;
    const fs::path raiz =
        fs::temp_directory_path() / "criar-musica-beat-catalogo";
    std::error_code ec;
    fs::remove_all(raiz, ec);
    fs::create_directories(raiz / "piano" / "notas");
    fs::create_directories(raiz / "kit-trap" / "pecas");

    std::vector<float> tom(beat::kSampleRate / 10 * 2, 0.3f);
    std::string erro;
    beat::escreverWav((raiz / "piano" / "notas" / "do4.wav").string(), tom,
                      beat::kSampleRate, erro);
    beat::escreverWav((raiz / "kit-trap" / "pecas" / "808.wav").string(), tom,
                      beat::kSampleRate, erro);
    {
        std::ofstream manifesto(raiz / "piano" / "instrumento.json");
        manifesto << "{\"id\":\"piano\",\"nome\":\"Piano\",\"categoria\":"
                     "\"melodico\",\"tipo\":\"piano\",\"sustenta\":false,"
                     "\"notas\":[{\"midi\":60,\"arquivo\":\"notas/do4.wav\"}]}";
    }
    {
        std::ofstream manifesto(raiz / "kit-trap" / "instrumento.json");
        manifesto << "{\"id\":\"kit-trap\",\"nome\":\"Kit Trap\",\"categoria\":"
                     "\"bateria\",\"tipo\":\"kit\",\"pecas\":["
                     "{\"id\":\"bumbo\",\"nome\":\"Bumbo\",\"arquivo\":"
                     "\"pecas/bumbo.wav\",\"temNota\":false},"
                     "{\"id\":\"808\",\"nome\":\"808\",\"arquivo\":"
                     "\"pecas/808.wav\",\"temNota\":true,\"midiBase\":36}]}";
    }

    beat::Catalogo catalogo;
    std::vector<std::string> avisos;
    verificar(beat::carregarCatalogo(raiz.string(), catalogo, avisos),
              "catálogo varre a pasta de instrumentos");
    verificar(catalogo.instrumentos.size() == 2,
              "catálogo encontra os dois manifestos");
    const beat::InstrumentoDef* piano = catalogo.porId("piano");
    verificar(piano && piano->notas.size() == 1 &&
                  !piano->notas[0].carregada && !piano->samplesTentados,
              "abertura lê só o manifesto: sample do piano ainda não "
              "foi lido");
    const beat::InstrumentoDef* kit = catalogo.porId("kit-trap");
    verificar(kit && kit->pecas.size() == 2 &&
                  kit->pecaPorId("808") && kit->pecaPorId("808")->temNota &&
                  kit->pecaPorId("808")->midiBase == 36 &&
                  !kit->pecaPorId("808")->carregada,
              "peça 808 lista com temNota e midiBase, sem ler o WAV");
    verificar(kit && kit->pecaPorId("bumbo") &&
                  !kit->pecaPorId("bumbo")->carregada,
              "peça sem sample fica no catálogo pra síntese de reserva");
    verificar(avisos.empty() && catalogo.bytesEmCache() == 0 &&
                  catalogo.instrumentosCarregados() == 0,
              "listagem não lê WAV nenhum: sem aviso do bumbo faltando "
              "e cache vazio");
    // Ao usar, carrega sob demanda; o que falta avisa sem quebrar.
    const beat::ResultadoCargaInstrumento cargaPiano =
        beat::garantirInstrumentoCarregado(catalogo, "piano");
    verificar(cargaPiano.encontrado && !cargaPiano.jaEstavaCarregado &&
                  piano->notas[0].carregada,
              "usar o piano carrega o sample sob demanda");
    const beat::ResultadoCargaInstrumento cargaKit =
        beat::garantirInstrumentoCarregado(catalogo, "kit-trap");
    verificar(kit->pecaPorId("808")->carregada &&
                  !kit->pecaPorId("bumbo")->carregada &&
                  cargaKit.amostrasComErro == 1 &&
                  !cargaKit.avisos.empty(),
              "usar o kit carrega o 808 e avisa o bumbo faltando, sem "
              "quebrar");
    fs::remove_all(raiz, ec);
}

void testarCarregamentoPreguicoso() {
    // Abertura/listagem só com manifestos; WAV só ao usar; cache sem
    // reler disco; erro de WAV avisa e toca reserva; descarte LRU
    // nunca tira instrumento protegido/em uso.
    namespace fs = std::filesystem;
    const fs::path raiz =
        fs::temp_directory_path() / "criar-musica-beat-preguicoso";
    std::error_code ec;
    fs::remove_all(raiz, ec);
    fs::create_directories(raiz / "piano-x" / "notas");
    fs::create_directories(raiz / "fantasma" / "notas");
    fs::create_directories(raiz / "corrompido" / "notas");
    fs::create_directories(raiz / "kit-x" / "pecas");
    std::string erro;
    const std::vector<float> tom(beat::kSampleRate / 10 * 2, 0.3f);
    beat::escreverWav((raiz / "piano-x" / "notas" / "do4.wav").string(), tom,
                      beat::kSampleRate, erro);
    for (const char* peca :
         {"bumbo", "timbal-grave", "timbal", "timbal-agudo", "808"}) {
        beat::escreverWav(
            (raiz / "kit-x" / "pecas" / (std::string(peca) + ".wav")).string(),
            tom, beat::kSampleRate, erro);
    }
    {
        std::ofstream ruim(raiz / "corrompido" / "notas" / "ruim.wav",
                           std::ios::binary);
        ruim << "isto nao e um WAV de verdade";
    }
    auto manifesto = [&raiz](const char* pasta, const std::string& texto) {
        std::ofstream saida(raiz / pasta / "instrumento.json");
        saida << texto;
    };
    manifesto("piano-x",
              "{\"id\":\"piano-x\",\"nome\":\"Piano X\",\"categoria\":"
              "\"melodico\",\"tipo\":\"piano\",\"notas\":[{\"midi\":60,"
              "\"arquivo\":\"notas/do4.wav\"}]}");
    // Manifesto apontando pra WAV inexistente: lista sem erro; o
    // erro só aparece quando tentar usar.
    manifesto("fantasma",
              "{\"id\":\"fantasma\",\"nome\":\"Fantasma\",\"categoria\":"
              "\"melodico\",\"tipo\":\"piano\",\"notas\":[{\"midi\":60,"
              "\"arquivo\":\"notas/nao-existe.wav\"}]}");
    manifesto("corrompido",
              "{\"id\":\"corrompido\",\"nome\":\"Corrompido\",\"categoria\":"
              "\"melodico\",\"tipo\":\"piano\",\"notas\":[{\"midi\":60,"
              "\"arquivo\":\"notas/ruim.wav\"}]}");
    // midiBase e notaMidiPadrao são apelidos: cada peça usa um dos
    // dois (ou os dois) e o parser lê todos.
    manifesto("kit-x",
              "{\"id\":\"kit-x\",\"nome\":\"Kit X\",\"categoria\":"
              "\"bateria\",\"tipo\":\"kit\",\"pecas\":["
              "{\"id\":\"bumbo\",\"nome\":\"Bumbo\",\"arquivo\":"
              "\"pecas/bumbo.wav\",\"temNota\":false,\"midiBase\":36},"
              "{\"id\":\"timbal-grave\",\"nome\":\"Timbal grave\","
              "\"arquivo\":\"pecas/timbal-grave.wav\",\"temNota\":true,"
              "\"midiBase\":53},"
              "{\"id\":\"timbal\",\"nome\":\"Timbal\",\"arquivo\":"
              "\"pecas/timbal.wav\",\"temNota\":true,"
              "\"notaMidiPadrao\":56},"
              "{\"id\":\"timbal-agudo\",\"nome\":\"Timbal agudo\","
              "\"arquivo\":\"pecas/timbal-agudo.wav\",\"temNota\":true,"
              "\"midiBase\":61,\"notaMidiPadrao\":61},"
              "{\"id\":\"808\",\"nome\":\"808\",\"arquivo\":"
              "\"pecas/808.wav\",\"temNota\":true,\"midiBase\":36,"
              "\"notaMidiPadrao\":36}]}");

    beat::Catalogo catalogo;
    std::vector<std::string> avisos;
    verificar(beat::carregarCatalogo(raiz.string(), catalogo, avisos) &&
                  catalogo.instrumentos.size() == 4 && avisos.empty(),
              "listagem preguiçosa: 4 manifestos, nenhum aviso de WAV");
    verificar(catalogo.bytesEmCache() == 0 &&
                  catalogo.instrumentosCarregados() == 0 &&
                  catalogo.daCategoria("melodico").size() == 3 &&
                  catalogo.daCategoria("bateria").size() == 1,
              "categorias e contagem funcionam só com manifestos, "
              "cache vazio");
    const beat::InstrumentoDef* piano = catalogo.porId("piano-x");
    const beat::InstrumentoDef* fantasma = catalogo.porId("fantasma");
    const beat::InstrumentoDef* corrompido = catalogo.porId("corrompido");
    const beat::InstrumentoDef* kit = catalogo.porId("kit-x");
    verificar(piano && beat::extensaoNotas(*piano).minimo == 36 &&
                  beat::extensaoNotas(*piano).maximo == 84,
              "extensão do deslizador de nota vem do manifesto, sem WAV");
    verificar(kit && kit->pecaPorId("timbal-grave")->temNota &&
                  kit->pecaPorId("timbal-grave")->midiBase == 53 &&
                  kit->pecaPorId("timbal")->temNota &&
                  kit->pecaPorId("timbal")->midiBase == 56 &&
                  kit->pecaPorId("timbal-agudo")->temNota &&
                  kit->pecaPorId("timbal-agudo")->midiBase == 61 &&
                  kit->pecaPorId("808")->temNota &&
                  kit->pecaPorId("808")->midiBase == 36 &&
                  !kit->pecaPorId("bumbo")->temNota,
              "timbal-grave/timbal/timbal-agudo/808 têm nota; midiBase "
              "e notaMidiPadrao lidos");

    // Quem falta carregar, conforme audição x exportação.
    beat::Projeto projeto;
    projeto.instrumentos.push_back(
        instrumentoMelodico("piano-x", 60, 0, 300));
    projeto.instrumentos.push_back(
        instrumentoMelodico("fantasma", 60, 0, 300));
    verificar(beat::instrumentosDoProjetoNaoCarregados(catalogo, projeto,
                                                       true)
                      .size() == 2,
              "exportação enxerga os dois instrumentos não carregados");
    projeto.modo = beat::ModoSelecao::SomenteUm;
    projeto.indiceSomente = 0;
    const std::vector<std::string> faltando =
        beat::instrumentosDoProjetoNaoCarregados(catalogo, projeto, false);
    verificar(faltando.size() == 1 && faltando[0] == "piano-x",
              "audição só pede o instrumento audível na seleção");
    projeto.modo = beat::ModoSelecao::Tudo;

    // Renderizar (tocar/exportar) carrega o necessário antes, sem
    // buraco; o fantasma avisa e toca reserva; quem não está no
    // projeto continua sem ler WAV.
    std::vector<std::string> avisosCarga;
    const std::vector<float> mix =
        beat::renderizar(projeto, catalogo, true, &avisosCarga);
    verificar(energiaEntreMs(mix, 10, 90) > 0.0 && piano->samplesTentados &&
                  piano->notas[0].carregada,
              "renderizar carrega o piano sob demanda e soa");
    verificar(fantasma->samplesTentados &&
                  fantasma->amostrasEmCache() == 0 &&
                  avisosCarga.size() == 1,
              "WAV ausente avisa uma vez e entra o som de reserva");
    verificar(!kit->samplesTentados && !corrompido->samplesTentados,
              "instrumento fora do projeto não lê WAV nenhum");

    // Cache: apaga o WAV do disco e renderiza de novo — continua
    // soando do cache, sem reler nem repetir aviso.
    fs::remove(raiz / "piano-x" / "notas" / "do4.wav", ec);
    avisosCarga.clear();
    verificar(energiaEntreMs(
                  beat::renderizar(projeto, catalogo, true, &avisosCarga),
                  10, 90) > 0.0 &&
                  avisosCarga.empty(),
              "segundo ciclo usa o cache, sem reler disco nem repetir "
              "aviso");
    const beat::ResultadoCargaInstrumento deNovo =
        beat::garantirInstrumentoCarregado(catalogo, "piano-x");
    verificar(deNovo.jaEstavaCarregado && deNovo.avisos.empty(),
              "garantir de novo é cache, não leitura");

    // WAV corrompido: aviso, reserva, sem crashar nem travar os
    // outros.
    const beat::ResultadoCargaInstrumento cargaRuim =
        beat::garantirInstrumentoCarregado(catalogo, "corrompido");
    beat::Projeto projetoRuim;
    projetoRuim.instrumentos.push_back(
        instrumentoMelodico("corrompido", 60, 0, 300));
    projetoRuim.instrumentos.push_back(
        instrumentoMelodico("piano-x", 60, 0, 300));
    verificar(cargaRuim.amostrasComErro == 1 &&
                  !cargaRuim.avisos.empty() &&
                  energiaEntreMs(
                      beat::renderizar(projetoRuim, catalogo, true), 10,
                      90) > 0.0,
              "WAV corrompido avisa, toca reserva e não impede o outro");

    // Kit carrega inteiro ao usar.
    const beat::ResultadoCargaInstrumento cargaKit =
        beat::garantirInstrumentoCarregado(catalogo, "kit-x");
    verificar(cargaKit.amostrasCarregadas == 5 && kit->amostrasEmCache() == 5,
              "usar o kit carrega as 5 peças sob demanda");

    // Descarte LRU: protegido/em uso nunca sai, mesmo acima do teto.
    beat::escreverWav((raiz / "piano-x" / "notas" / "do4.wav").string(), tom,
                      beat::kSampleRate, erro);
    catalogo.limiteCacheBytes = 1;
    beat::limitarCacheInstrumentos(catalogo, {"piano-x", "kit-x"});
    verificar(piano->samplesTentados && kit->samplesTentados,
              "cache acima do teto não descarta instrumento protegido");
    beat::limitarCacheInstrumentos(catalogo, {"kit-x"});
    verificar(!piano->samplesTentados && piano->bytesEmCache == 0 &&
                  kit->samplesTentados,
              "desprotegido menos usado sai do cache");
    beat::garantirInstrumentoCarregado(catalogo, "piano-x", {"kit-x"});
    verificar(piano->notas[0].carregada && kit->samplesTentados,
              "descartado relê do disco ao usar de novo");
    beat::garantirInstrumentoCarregado(catalogo, "piano-x");
    verificar(piano->samplesTentados && !kit->samplesTentados,
              "sem proteção, o menos usado (kit) é descartado");

    // Exportação x seleção num catálogo recém-listado: só carrega o
    // que vai soar; exportar carrega todos do projeto.
    beat::Catalogo fresco;
    std::vector<std::string> avisosFresco;
    beat::carregarCatalogo(raiz.string(), fresco, avisosFresco);
    beat::Projeto selecao;
    selecao.instrumentos.push_back(
        instrumentoMelodico("piano-x", 60, 0, 300));
    beat::InstrumentoProjeto bateria;
    bateria.instrumentoId = "kit-x";
    bateria.nome = "Kit X";
    bateria.categoria = "bateria";
    bateria.volume = 100;
    beat::Evento batida;
    batida.pecaId = "bumbo";
    batida.duracaoMs = 300;
    bateria.eventos.push_back(batida);
    selecao.instrumentos.push_back(bateria);
    selecao.modo = beat::ModoSelecao::SomenteUm;
    selecao.indiceSomente = 0;
    beat::renderizar(selecao, fresco, false);
    verificar(fresco.porId("piano-x")->samplesTentados &&
                  !fresco.porId("kit-x")->samplesTentados,
              "tocar a seleção carrega só o audível");
    beat::renderizar(selecao, fresco, true);
    verificar(fresco.porId("kit-x")->samplesTentados &&
                  fresco.porId("kit-x")->pecaPorId("bumbo")->carregada,
              "exportar carrega também o fora da seleção, sem buraco");
    fs::remove_all(raiz, ec);
}

void testarProjetoTesteInternoEExportacaoWav() {
    const beat::Projeto projeto = beat::criarProjetoTesteInterno();
    verificar(beat::duracaoProjetoMs(projeto) == 8000,
              "projeto interno de teste dura 8000 ms");
    const beat::Catalogo vazio;
    const std::vector<float> mix = beat::renderizar(projeto, vazio, true);
    verificar(mix.size() ==
                  static_cast<std::size_t>((8000 + 250) * beat::kSampleRate /
                                           1000) *
                      2,
              "renderização tem a duração do projeto mais a cauda");
    verificar(pico(mix) > 0.1f && pico(mix) <= 0.98f,
              "projeto interno renderiza com som e sem estourar");

    namespace fs = std::filesystem;
    const fs::path caminho =
        fs::temp_directory_path() / "criar-musica-beat-exportacao.wav";
    std::string erro;
    verificar(beat::escreverWav(caminho.string(), mix, beat::kSampleRate, erro),
              "exportação WAV grava o arquivo");
    std::ifstream entrada(caminho, std::ios::binary);
    char cabecalho[4] = {0, 0, 0, 0};
    entrada.read(cabecalho, 4);
    verificar(std::string(cabecalho, 4) == "RIFF",
              "arquivo exportado começa com RIFF");
    entrada.seekg(0, std::ios::end);
    verificar(entrada.tellg() > 44, "arquivo exportado tem áudio dentro");
    std::error_code ec;
    fs::remove(caminho, ec);
}

} // namespace

void testarReRenderAposAlteracao() {
    // Base do "Tocar continuamente": alterar o projeto e renderizar
    // de novo reflete a alteração no próximo ciclo, inclusive com
    // mudança da duração total do ciclo.
    const beat::Catalogo vazio;
    beat::Projeto projeto;
    projeto.tocarContinuamente = true;
    projeto.instrumentos.push_back(instrumentoMelodico("piano", 62, 0, 300));
    std::vector<float> ciclo = beat::renderizar(projeto, vazio, false);
    verificar(energiaEntreMs(ciclo, 10, 200) > 0.0 &&
                  energiaEntreMs(ciclo, 1010, 1200) == 0.0,
              "ciclo inicial toca a nota onde ela está");

    projeto.instrumentos[0].eventos[0].inicioMs = 1000;
    ciclo = beat::renderizar(projeto, vazio, false);
    verificar(energiaEntreMs(ciclo, 10, 200) == 0.0 &&
                  energiaEntreMs(ciclo, 1010, 1200) > 0.0,
              "re-render após mover a nota toca no novo lugar");
    verificar(beat::duracaoProjetoMs(projeto) == 1300,
              "duração do ciclo acompanha a alteração");

    beat::Evento nova;
    nova.midi = 69;
    nova.inicioMs = 2000;
    nova.duracaoMs = 300;
    projeto.instrumentos[0].eventos.push_back(nova);
    ciclo = beat::renderizar(projeto, vazio, false);
    verificar(energiaEntreMs(ciclo, 2010, 2200) > 0.0 &&
                  beat::duracaoProjetoMs(projeto) == 2300,
              "re-render após adicionar nota inclui a nota e alonga o ciclo");
}

void testarNegativos() {
    const beat::Catalogo vazio;

    // Começo negativo enrola pro fim do ciclo definido pelos outros.
    {
        beat::Projeto projeto;
        projeto.instrumentos.push_back(
            instrumentoMelodico("piano", 62, -500, 300));
        beat::InstrumentoProjeto defineCiclo =
            instrumentoMelodico("sino", 69, 7500, 500);
        defineCiclo.volume = 0;
        projeto.instrumentos.push_back(defineCiclo);
        verificar(beat::duracaoProjetoMs(projeto) == 8000,
                  "ciclo definido pelo evento do fim");
        const std::vector<int> posicoes = beat::iniciosNoCiclo(
            projeto.instrumentos[0].eventos[0], 8000);
        verificar(posicoes == std::vector<int>({7500}),
                  "começo negativo enrola pro fim do ciclo");
        const std::vector<float> mix = beat::renderizar(projeto, vazio, true);
        verificar(energiaEntreMs(mix, 7510, 7700) > 0.0 &&
                      energiaEntreMs(mix, 100, 400) == 0.0,
                  "nota de começo negativo soa no fim do ciclo");
    }

    // Intervalo zero: repetições no mesmo ponto, somando.
    {
        beat::Projeto uma;
        uma.instrumentos.push_back(instrumentoMelodico("piano", 62, 0, 300));
        beat::Projeto quatro = uma;
        quatro.instrumentos[0].eventos[0].repeticoes = 4;
        quatro.instrumentos[0].eventos[0].intervaloMs = 0;
        const double energiaUma =
            energiaEntreMs(beat::renderizar(uma, vazio, true), 10, 200);
        const double energiaQuatro =
            energiaEntreMs(beat::renderizar(quatro, vazio, true), 10, 200);
        verificar(energiaQuatro > energiaUma,
                  "intervalo zero sobrepõe as repetições somando");
    }

    // Intervalo negativo: cada repetição antes da anterior.
    {
        beat::Evento evento;
        evento.inicioMs = 1000;
        evento.duracaoMs = 100;
        evento.repeticoes = 4;
        evento.intervaloMs = -250;
        verificar(beat::iniciosNoCiclo(evento, 2000) ==
                      std::vector<int>({1000, 750, 500, 250}),
                  "intervalo negativo anda pra trás a partir do começo");
        beat::Projeto projeto;
        beat::InstrumentoProjeto instrumento =
            instrumentoMelodico("piano", 62, 0, 100);
        instrumento.eventos[0] = evento;
        projeto.instrumentos.push_back(instrumento);
        const std::vector<float> mix = beat::renderizar(projeto, vazio, true);
        verificar(energiaEntreMs(mix, 260, 340) > 0.0 &&
                      energiaEntreMs(mix, 1010, 1090) > 0.0,
                  "intervalo negativo soa nas posições anteriores");
    }

    // Repetições zero: sem parar até preencher o ciclo.
    {
        beat::Projeto projeto;
        beat::InstrumentoProjeto instrumento =
            instrumentoMelodico("piano", 62, 0, 100);
        instrumento.eventos[0].repeticoes = 0;
        instrumento.eventos[0].intervaloMs = 250;
        projeto.instrumentos.push_back(instrumento);
        beat::InstrumentoProjeto defineCiclo =
            instrumentoMelodico("sino", 69, 1500, 500);
        defineCiclo.volume = 0;
        projeto.instrumentos.push_back(defineCiclo);
        const std::vector<float> mix = beat::renderizar(projeto, vazio, true);
        verificar(energiaEntreMs(mix, 10, 90) > 0.0 &&
                      energiaEntreMs(mix, 510, 590) > 0.0 &&
                      energiaEntreMs(mix, 1510, 1590) > 0.0,
                  "repetições zero preenchem o ciclo inteiro");
    }

    // Repetições negativa com intervalo zero: passo mínimo de 10 ms,
    // sem travar; sozinha, o ciclo padrão é 8000 ms.
    {
        beat::Projeto projeto;
        beat::InstrumentoProjeto instrumento =
            instrumentoMelodico("piano", 62, 0, 50);
        instrumento.eventos[0].repeticoes = -3;
        instrumento.eventos[0].intervaloMs = 0;
        projeto.instrumentos.push_back(instrumento);
        verificar(beat::duracaoProjetoMs(projeto) == 50,
                  "sem parar sozinho termina no fim da volta dele");
        verificar(beat::iniciosNoCiclo(instrumento.eventos[0], 8000).size() ==
                      800,
                  "passo mínimo de 10 ms preenche sem travar");
        const std::vector<float> mix = beat::renderizar(projeto, vazio, true);
        verificar(pico(mix) > 0.0f && pico(mix) <= 0.98f,
                  "repetição presa renderiza com som e sem estourar");
    }

    // Duração negativa: sample ao contrário.
    {
        beat::Catalogo catalogo;
        beat::InstrumentoDef def;
        def.id = "piano";
        def.nome = "Piano";
        def.categoria = "melodico";
        def.tipo = "piano";
        beat::NotaAmostrada nota;
        nota.midi = 60;
        nota.carregada = true;
        nota.amostra.taxa = beat::kSampleRate;
        nota.amostra.canais = 1;
        const int quadros = beat::kSampleRate / 10;
        nota.amostra.dados.resize(static_cast<std::size_t>(quadros));
        for (int i = 0; i < quadros; ++i) {
            nota.amostra.dados[static_cast<std::size_t>(i)] =
                static_cast<float>(i) / quadros; // rampa subindo
        }
        def.notas.push_back(nota);
        catalogo.instrumentos.push_back(def);

        beat::Projeto frente;
        frente.instrumentos.push_back(instrumentoMelodico("piano", 60, 0, 100));
        beat::Projeto reverso = frente;
        reverso.instrumentos[0].eventos[0].duracaoMs = -100;
        const double inicioFrente =
            energiaEntreMs(beat::renderizar(frente, catalogo, true), 2, 12);
        const double inicioReverso =
            energiaEntreMs(beat::renderizar(reverso, catalogo, true), 2, 12);
        verificar(inicioReverso > inicioFrente * 3,
                  "duração negativa toca o sample ao contrário");
    }

    // Volume negativo: fase invertida, sem ficar mudo.
    {
        beat::Projeto projeto;
        projeto.instrumentos.push_back(instrumentoMelodico("piano", 62, 0, 300));
        projeto.instrumentos[0].volume = -80;
        const std::vector<float> mix = beat::renderizar(projeto, vazio, true);
        verificar(pico(mix) > 0.0f, "volume negativo não fica mudo");
    }

    // JSON preserva negativos no salvar/abrir.
    {
        beat::Projeto projeto;
        beat::InstrumentoProjeto instrumento =
            instrumentoMelodico("kit-trap", 36, -250, -400);
        instrumento.categoria = "bateria";
        instrumento.volume = -50;
        instrumento.eventos[0].pecaId = "808";
        instrumento.eventos[0].repeticoes = 0;
        instrumento.eventos[0].intervaloMs = -125;
        projeto.instrumentos.push_back(instrumento);
        const std::string texto =
            beat::serializarJson(beat::projetoParaJson(projeto));
        beat::Json json;
        std::string erro;
        beat::Projeto volta;
        verificar(beat::analisarJson(texto, json, erro) &&
                      beat::projetoDeJson(json, volta, erro) &&
                      volta.instrumentos[0].volume == -50 &&
                      volta.instrumentos[0].eventos[0].inicioMs == -250 &&
                      volta.instrumentos[0].eventos[0].duracaoMs == -400 &&
                      volta.instrumentos[0].eventos[0].repeticoes == 0 &&
                      volta.instrumentos[0].eventos[0].intervaloMs == -125,
                  "JSON salvar/abrir preserva valores negativos");
    }

    // Teto de engenharia: valor absurdo não trava nem muda o campo.
    {
        beat::Projeto projeto;
        beat::InstrumentoProjeto instrumento =
            instrumentoMelodico("piano", 62, 0, 1);
        instrumento.eventos[0].repeticoes = 999999;
        instrumento.eventos[0].intervaloMs = 0;
        projeto.instrumentos.push_back(instrumento);
        verificar(beat::projetoExcedeTeto(projeto, true),
                  "repetições absurdas atingem o teto interno");
        const std::vector<float> mix = beat::renderizar(projeto, vazio, true);
        verificar(!mix.empty() &&
                      projeto.instrumentos[0].eventos[0].repeticoes == 999999,
                  "render com teto termina e preserva o valor digitado");
    }
}


void testarRepeticoesPersonalizaveis() {
    const beat::Catalogo vazio;
    beat::Projeto projeto;
    beat::InstrumentoProjeto instrumento =
        instrumentoMelodico("piano", 62, 0, 100);
    instrumento.eventos[0].repeticoes = 4;
    instrumento.eventos[0].intervaloMs = 500;
    projeto.instrumentos.push_back(instrumento);

    // O número de vezes é personalizável por nota/batida: quem manda
    // é só o campo de repetições, com o intervalo entre elas.
    std::vector<float> mix = beat::renderizar(projeto, vazio, true);
    verificar(energiaEntreMs(mix, 510, 590) > 0.0 &&
                  energiaEntreMs(mix, 1510, 1590) > 0.0,
              "repetições=4: toca nas repetições conforme o intervalo");

    // Repetições = 1 toca exatamente uma vez, mesmo com intervalo
    // definido (pra tocar uma única vez, põe 1).
    projeto.instrumentos[0].eventos[0].repeticoes = 1;
    mix = beat::renderizar(projeto, vazio, true);
    verificar(energiaEntreMs(mix, 10, 90) > 0.0 &&
                  energiaEntreMs(mix, 510, 590) == 0.0 &&
                  energiaEntreMs(mix, 1510, 1590) == 0.0,
              "repetições=1: nota toca exatamente uma vez");
    verificar(beat::iniciosNoCiclo(projeto.instrumentos[0].eventos[0],
                                   8000) == std::vector<int>({0}),
              "repetições=1: um único início no ciclo");

    // Batida também: repetições = 1 é um único início, e o número
    // personalizado vale igual (intervalo pequeno, tipo timbal de
    // forró prendendo no ta-ta-ta).
    beat::Evento timbal;
    timbal.pecaId = "timbal";
    timbal.inicioMs = 0;
    timbal.duracaoMs = 60;
    timbal.repeticoes = 1;
    timbal.intervaloMs = 30;
    verificar(beat::iniciosNoCiclo(timbal, 8000) ==
                  std::vector<int>({0}),
              "repetições=1: batida toca exatamente uma vez");
    timbal.repeticoes = 10;
    const std::vector<int> posicoes = beat::iniciosNoCiclo(timbal, 8000);
    verificar(posicoes.size() == 10 && posicoes[1] == 30 &&
                  posicoes[9] == 270,
              "intervalo pequeno de 30 ms repete rápido sem travar");

    // JSON novo não salva mais o campo antigo da caixa removida.
    const std::string texto =
        beat::serializarJson(beat::projetoParaJson(projeto));
    verificar(texto.find("tocarSoUmaVez") == std::string::npos,
              "JSON não salva mais o campo antigo removido");

    // Compatibilidade de leitura: projeto antigo com o campo marcado
    // abre sem erro e as repetições efetivas viram 1; desmarcado, o
    // número salvo vale como está.
    const std::string antigoMarcado =
        "{\"instrumentos\":[{\"instrumento\":\"piano\","
        "\"categoria\":\"melodico\",\"eventos\":[{\"midi\":62,"
        "\"inicioMs\":0,\"duracaoMs\":100,\"repeticoes\":0,"
        "\"intervaloMs\":500,\"tocarSoUmaVez\":true}]}]}";
    beat::Json json;
    std::string erro;
    beat::Projeto volta;
    verificar(beat::analisarJson(antigoMarcado, json, erro) &&
                  beat::projetoDeJson(json, volta, erro) &&
                  volta.instrumentos[0].eventos[0].repeticoes == 1 &&
                  beat::iniciosNoCiclo(
                      volta.instrumentos[0].eventos[0], 8000) ==
                      std::vector<int>({0}),
              "JSON antigo marcado abre com repetições efetivas = 1");
    const std::string antigoDesmarcado =
        "{\"instrumentos\":[{\"instrumento\":\"piano\","
        "\"categoria\":\"melodico\",\"eventos\":[{\"midi\":62,"
        "\"inicioMs\":0,\"duracaoMs\":100,\"repeticoes\":4,"
        "\"intervaloMs\":500,\"tocarSoUmaVez\":false}]}]}";
    verificar(beat::analisarJson(antigoDesmarcado, json, erro) &&
                  beat::projetoDeJson(json, volta, erro) &&
                  volta.instrumentos[0].eventos[0].repeticoes == 4,
              "JSON antigo desmarcado preserva o número de repetições");
}

void testarManifestoBateriaETimbal() {
    namespace fs = std::filesystem;
    const fs::path raiz = fs::temp_directory_path() / "criar-musica-teste-kit";
    std::error_code erroFs;
    fs::remove_all(raiz, erroFs);
    fs::create_directories(raiz / "baterias" / "kit-x" / "pecas");
    // WAV mínimo válido pra peça (silêncio curto basta pro catálogo).
    std::string erroWav;
    beat::escreverWav((raiz / "baterias" / "kit-x" / "pecas" / "timbal.wav")
                          .string(),
                      std::vector<float>(4410 * 2, 0.25f), beat::kSampleRate,
                      erroWav);
    {
        std::ofstream manifesto(raiz / "baterias" / "kit-x" /
                                "instrumento.json");
        manifesto << R"({
          "id": "kit-x", "nome": "Kit X", "categoria": "bateria",
          "pecas": [
            {"id": "bumbo", "nome": "Bumbo", "arquivo": "pecas/bumbo.wav",
             "temNota": false, "notaMidiPadrao": 36},
            {"id": "timbal", "nome": "Timbal", "arquivo": "pecas/timbal.wav",
             "temNota": true, "notaMidiPadrao": 45,
             "notaMinima": 33, "notaMaxima": 57},
            {"id": "808", "nome": "808", "arquivo": "pecas/808.wav",
             "temNota": true, "notaMidiPadrao": 38}
          ]})";
    }
    beat::Catalogo catalogo;
    std::vector<std::string> avisos;
    verificar(beat::carregarCatalogo(raiz.string(), catalogo, avisos) &&
                  catalogo.daCategoria("bateria").size() == 1,
              "manifesto de bateria entra na categoria bateria");
    const beat::InstrumentoDef* kit = catalogo.porId("kit-x");
    const beat::Peca* timbal = kit ? kit->pecaPorId("timbal") : nullptr;
    const beat::Peca* p808 = kit ? kit->pecaPorId("808") : nullptr;
    const beat::Peca* bumbo = kit ? kit->pecaPorId("bumbo") : nullptr;
    verificar(timbal && timbal->temNota && timbal->midiBase == 45 &&
                  !timbal->carregada,
              "timbal lê notaMidiPadrao 45 do manifesto, sem ler o WAV");
    beat::garantirInstrumentoCarregado(catalogo, "kit-x");
    verificar(timbal && timbal->carregada,
              "usar o kit carrega pecas/timbal.wav sob demanda");
    verificar(p808 && p808->temNota && p808->midiBase == 38,
              "808 lê notaMidiPadrao 38");
    verificar(bumbo && !bumbo->temNota,
              "bumbo sem nota não ganha deslizador de nota");
    verificar(timbal && timbal->temExtensaoNota &&
                  beat::extensaoNotaPeca(*timbal).minimo == 33 &&
                  beat::extensaoNotaPeca(*timbal).maximo == 57,
              "extensão do timbal vem de notaMinima/notaMaxima do manifesto");
    verificar(p808 && beat::extensaoNotaPeca(*p808).minimo == 38 - 24 &&
                  beat::extensaoNotaPeca(*p808).maximo == 38 + 24,
              "808 sem extensão declarada usa nota base ± duas oitavas");
    fs::remove_all(raiz, erroFs);

    // Timbal de forró: rápido pelo intervalo curto, devagar pelo longo.
    beat::Evento rapido;
    rapido.pecaId = "timbal";
    rapido.duracaoMs = 60;
    rapido.repeticoes = 20;
    rapido.intervaloMs = 40;
    beat::Evento devagar = rapido;
    devagar.intervaloMs = 400;
    const std::vector<int> posRapido = beat::iniciosNoCiclo(rapido, 8000);
    const std::vector<int> posDevagar = beat::iniciosNoCiclo(devagar, 8000);
    verificar(posRapido.size() == 20 && posRapido[19] == 760 &&
                  posDevagar.size() == 20 && posDevagar[19] == 7600,
              "timbal repete rápido ou devagar conforme o intervalo ms");

    // Seleção "tocar tudo" inclui até instrumento desmarcado.
    beat::Projeto projeto;
    projeto.modo = beat::ModoSelecao::Tudo;
    beat::InstrumentoProjeto instrumento =
        instrumentoMelodico("piano", 60, 0, 300);
    instrumento.tocar = false;
    projeto.instrumentos.push_back(instrumento);
    verificar(beat::instrumentoAudivel(projeto, 0),
              "tocar tudo inclui instrumento desmarcado na audição");
}

void testarDeteccaoNotaNomeArquivo() {
    int midi = -1;
    verificar(beat::detectarNotaNoNomeArquivo("Piano_C4.wav", midi) &&
                  midi == 60,
              "detecta C4 no nome do arquivo como MIDI 60");
    verificar(beat::detectarNotaNoNomeArquivo("F#3.wav", midi) && midi == 54,
              "detecta F#3 como MIDI 54");
    verificar(beat::detectarNotaNoNomeArquivo("Db4.wav", midi) && midi == 61,
              "detecta Db4 como MIDI 61");
    verificar(beat::detectarNotaNoNomeArquivo("Do4.wav", midi) && midi == 60,
              "detecta Do4 como MIDI 60");
    verificar(beat::detectarNotaNoNomeArquivo("Dó5.wav", midi) && midi == 72,
              "detecta Dó5 com acento como MIDI 72");
    verificar(beat::detectarNotaNoNomeArquivo("sol-sustenido2.wav", midi) &&
                  midi == 44,
              "detecta sol-sustenido2 como MIDI 44");
    verificar(beat::detectarNotaNoNomeArquivo("re-bemol3.wav", midi) &&
                  midi == 49,
              "detecta re-bemol3 como MIDI 49");
    verificar(beat::detectarNotaNoNomeArquivo("808_C2.wav", midi) &&
                  midi == 36,
              "detecta C2 no nome do 808 como MIDI 36");
    verificar(!beat::detectarNotaNoNomeArquivo("808.wav", midi),
              "808.wav sozinho não vira nota");
    verificar(!beat::detectarNotaNoNomeArquivo("kick2.wav", midi),
              "kick2.wav não vira nota");
    verificar(!beat::detectarNotaNoNomeArquivo("faixa1.wav", midi),
              "faixa1.wav não vira nota");
    verificar(!beat::detectarNotaNoNomeArquivo("timbal.wav", midi),
              "timbal.wav sem oitava não vira nota");
    verificar(!beat::detectarNotaNoNomeArquivo("bateria2.wav", midi),
              "bateria2.wav não vira nota");
}

void escreverWavTeste(const std::filesystem::path& caminho) {
    std::string erro;
    beat::escreverWav(caminho.string(),
                      std::vector<float>(beat::kSampleRate / 10 * 2, 0.3f),
                      beat::kSampleRate, erro);
}

void testarRegistroInstrumentoLocal() {
    namespace fs = std::filesystem;
    const fs::path raiz =
        fs::temp_directory_path() / "criar-musica-beat-local";
    std::error_code ec;
    fs::remove_all(raiz, ec);
    fs::create_directories(raiz / "pack" / "sub");
    fs::create_directories(raiz / "fabrica" / "piano" / "notas");
    escreverWavTeste(raiz / "pack" / "Piano_C4.wav");
    escreverWavTeste(raiz / "pack" / "Do5.wav");
    escreverWavTeste(raiz / "pack" / "sem-nota.wav");
    escreverWavTeste(raiz / "pack" / "sub" / "sem-nota.wav");
    escreverWavTeste(raiz / "fabrica" / "piano" / "notas" / "do4.wav");
    {
        std::ofstream manifesto(raiz / "fabrica" / "piano" /
                                "instrumento.json");
        manifesto << "{\"id\":\"piano\",\"nome\":\"Piano\",\"categoria\":"
                     "\"melodico\",\"tipo\":\"piano\",\"notas\":[{\"midi\":60,"
                     "\"arquivo\":\"notas/do4.wav\"}]}";
    }
    {
        std::ofstream texto(raiz / "pack" / "leia.txt");
        texto << "não é áudio";
    }

    const std::string pastaLocais = (raiz / "instrumentos-locais").string();
    beat::ResultadoRegistroLocal resultado;
    std::string erro;
    std::vector<std::string> avisos;
    const std::vector<std::string> arquivos = {
        (raiz / "pack" / "Piano_C4.wav").string(),
        (raiz / "pack" / "Do5.wav").string(),
        (raiz / "pack" / "sem-nota.wav").string(),
        (raiz / "pack" / "sub" / "sem-nota.wav").string(),
        (raiz / "pack" / "leia.txt").string(),
    };
    verificar(beat::registrarInstrumentoLocal(
                  pastaLocais, "Meu Piano Arrocha", "melodico", arquivos, 57,
                  resultado, erro, avisos),
              "registra instrumento melódico do computador");
    verificar(resultado.id == "local-meu-piano-arrocha" &&
                  resultado.totalArquivos == 4 &&
                  resultado.notasDetectadas == 2,
              "id local, 4 WAVs copiados e 2 notas detectadas do nome");
    verificar(fs::exists(fs::path(resultado.caminhoManifesto)) &&
                  fs::exists(fs::path(resultado.pasta) / "notas" /
                             "Piano_C4.wav") &&
                  fs::exists(fs::path(resultado.pasta) / "notas" /
                             "sem-nota-2.wav"),
              "manifesto e WAVs copiados, nome repetido ganha sufixo");
    verificar(!avisos.empty(), "arquivo que não é WAV gera aviso e é pulado");

    // Manifesto gerado no mesmo formato dos de fábrica, marcado local.
    {
        std::ifstream entrada(resultado.caminhoManifesto);
        const std::string texto((std::istreambuf_iterator<char>(entrada)),
                                std::istreambuf_iterator<char>());
        beat::Json json;
        std::string erroJson;
        verificar(beat::analisarJson(texto, json, erroJson) &&
                      json.textoDe("id") == resultado.id &&
                      json.boolDe("local", false) &&
                      json.textoDe("categoria") == "melodico",
                  "manifesto local tem id, categoria e local=true");
        const beat::Json* notas = json.campo("notas");
        verificar(notas && notas->lista.size() == 4 &&
                      notas->lista[0].inteiroDe("midi") == 57 &&
                      notas->lista[2].inteiroDe("midi") == 60 &&
                      notas->lista[3].inteiroDe("midi") == 72,
                  "notas do manifesto: base 57 sem padrão, 60 e 72 do nome");
    }

    // Catálogo da abertura: fábrica + locais juntos.
    beat::Catalogo catalogo;
    std::vector<std::string> avisosCatalogo;
    verificar(beat::carregarCatalogos((raiz / "fabrica").string(), pastaLocais,
                                      catalogo, avisosCatalogo) &&
                  catalogo.instrumentos.size() == 2,
              "catálogo junta instrumento de fábrica e do computador");
    const beat::InstrumentoDef* local = catalogo.porId(resultado.id);
    verificar(local && local->local && local->notas.size() == 4 &&
                  !local->notas[0].carregada && !local->samplesTentados,
              "instrumento local lista marcado como local, sem ler os "
              "WAVs na abertura");
    verificar(local && beat::nomeExibicaoInstrumento(*local) ==
                           "Meu Piano Arrocha (meu computador)",
              "nome exibido do local ganha o sufixo (meu computador)");
    const beat::InstrumentoDef* piano = catalogo.porId("piano");
    verificar(piano && !piano->local &&
                  beat::nomeExibicaoInstrumento(*piano) == "Piano",
              "instrumento de fábrica não ganha sufixo");

    // Toca/exporta igual aos de fábrica (render do projeto inteiro).
    beat::Projeto projeto;
    projeto.instrumentos.push_back(
        instrumentoMelodico(resultado.id, 60, 0, 300));
    verificar(energiaEntreMs(beat::renderizar(projeto, catalogo, true), 10,
                            90) > 0.0,
              "instrumento local soa na renderização do projeto inteiro");
    verificar(local && local->samplesTentados &&
                  local->amostrasEmCache() == 4,
              "renderizar carregou os WAVs do instrumento local sob "
              "demanda");

    // Mesmo nome de novo: id novo com sufixo, sem sobrescrever.
    beat::ResultadoRegistroLocal segundo;
    verificar(beat::registrarInstrumentoLocal(
                  pastaLocais, "Meu Piano Arrocha", "melodico",
                  {(raiz / "pack" / "Piano_C4.wav").string()}, 60, segundo,
                  erro, avisos) &&
                  segundo.id == "local-meu-piano-arrocha-2",
              "nome repetido registra com id -2, sem sobrescrever");

    // Sem nome ou sem WAV aproveitável: erro claro, sem pasta nova.
    beat::ResultadoRegistroLocal falhou;
    verificar(!beat::registrarInstrumentoLocal(
                  pastaLocais, "   ", "melodico", arquivos, 60, falhou, erro,
                  avisos) &&
                  !erro.empty(),
              "sem nome não registra e explica o motivo");
    verificar(!beat::registrarInstrumentoLocal(
                  pastaLocais, "Só Texto", "melodico",
                  {(raiz / "pack" / "leia.txt").string()}, 60, falhou, erro,
                  avisos) &&
                  !fs::exists(fs::path(pastaLocais) / "local-so-texto"),
              "sem WAV aproveitável não registra nem deixa pasta");

    // Pasta local ausente não quebra a abertura; as duas ausentes, sim.
    beat::Catalogo soFabrica;
    std::vector<std::string> avisos2;
    verificar(beat::carregarCatalogos(
                  (raiz / "fabrica").string(),
                  (raiz / "nao-existe").string(), soFabrica, avisos2) &&
                  soFabrica.instrumentos.size() == 1,
              "pasta instrumentos-locais ausente não quebra o catálogo");
    beat::Catalogo nenhum;
    verificar(!beat::carregarCatalogos((raiz / "nao-existe").string(),
                                       (raiz / "tambem-nao").string(), nenhum,
                                       avisos2) &&
                  nenhum.instrumentos.empty(),
              "sem nenhuma pasta, catálogo vazio sem crashar");
    fs::remove_all(raiz, ec);
}

void testarRegistroKitLocal() {
    namespace fs = std::filesystem;
    const fs::path raiz = fs::temp_directory_path() / "criar-musica-kit-local";
    std::error_code ec;
    fs::remove_all(raiz, ec);
    fs::create_directories(raiz / "pack-arrochadeira");
    escreverWavTeste(raiz / "pack-arrochadeira" / "Timbal_Arrocha.wav");
    escreverWavTeste(raiz / "pack-arrochadeira" / "808_Arrocha_C2.wav");
    escreverWavTeste(raiz / "pack-arrochadeira" / "Caixa.wav");
    escreverWavTeste(raiz / "pack-arrochadeira" / "Bumbo.wav");
    escreverWavTeste(raiz / "pack-arrochadeira" / "Custom_Loop.wav");

    const std::string pastaLocais = (raiz / "instrumentos-locais").string();
    beat::ResultadoRegistroLocal resultado;
    std::string erro;
    std::vector<std::string> avisos;
    const std::vector<std::string> arquivos = {
        (raiz / "pack-arrochadeira" / "Timbal_Arrocha.wav").string(),
        (raiz / "pack-arrochadeira" / "808_Arrocha_C2.wav").string(),
        (raiz / "pack-arrochadeira" / "Caixa.wav").string(),
        (raiz / "pack-arrochadeira" / "Bumbo.wav").string(),
        (raiz / "pack-arrochadeira" / "Custom_Loop.wav").string(),
    };
    verificar(beat::registrarInstrumentoLocal(pastaLocais, "Arrochadeira",
                                              "bateria", arquivos, 45,
                                              resultado, erro, avisos),
              "registra kit de bateria do computador");
    verificar(resultado.id == "local-arrochadeira" &&
                  resultado.totalArquivos == 5 &&
                  resultado.pecasComNota == 2,
              "kit local com 5 peças, 2 com nota (timbal e 808)");

    beat::Catalogo catalogo;
    std::vector<std::string> avisosCatalogo;
    verificar(beat::carregarCatalogos((raiz / "sem-fabrica").string(),
                                      pastaLocais, catalogo, avisosCatalogo),
              "catálogo só com locais também carrega");
    const beat::InstrumentoDef* kit = catalogo.porId("local-arrochadeira");
    verificar(kit && kit->local && kit->categoria == "bateria" &&
                  kit->pecas.size() == 5,
              "kit local entra na categoria bateria, marcado local");
    const beat::Peca* timbal =
        kit ? kit->pecaPorId("timbal-arrocha") : nullptr;
    const beat::Peca* p808 = kit ? kit->pecaPorId("808-arrocha-c2") : nullptr;
    const beat::Peca* caixa = kit ? kit->pecaPorId("caixa") : nullptr;
    const beat::Peca* custom = kit ? kit->pecaPorId("custom-loop") : nullptr;
    verificar(timbal && timbal->temNota && timbal->midiBase == 45 &&
                  timbal->nome == "Timbal Arrocha" && !timbal->carregada,
              "timbal ganha nota com a nota base informada e nome do "
              "arquivo, sem ler o WAV na listagem");
    verificar(p808 && p808->temNota && p808->midiBase == 36,
              "808 ganha nota com a nota detectada do nome (C2 = 36)");
    verificar(caixa && !caixa->temNota && custom && !custom->temNota,
              "caixa e custom não ganham nota (custom não é tom)");

    // Batida do kit local soa e o projeto salva/abre com o id local.
    beat::Projeto projeto;
    beat::InstrumentoProjeto instrumento;
    instrumento.instrumentoId = "local-arrochadeira";
    instrumento.nome = "Arrochadeira (meu computador)";
    instrumento.categoria = "bateria";
    instrumento.volume = 100;
    beat::Evento batida;
    batida.pecaId = "timbal-arrocha";
    batida.midi = 45;
    batida.duracaoMs = 300;
    instrumento.eventos.push_back(batida);
    projeto.instrumentos.push_back(instrumento);
    verificar(energiaEntreMs(beat::renderizar(projeto, catalogo, true), 10,
                            90) > 0.0,
              "batida do kit local soa na renderização");
    verificar(timbal && timbal->carregada,
              "renderizar carregou o kit local preguiçoso sob demanda");
    verificar(beat::instrumentosLocaisAusentes(projeto, catalogo).empty(),
              "com o kit presente, nenhum local ausente");
    fs::remove_all(raiz, ec);
}

void testarProjetoComLocalAusente() {
    // Projeto que usa instrumento do computador, aberto numa máquina
    // sem ele: avisa (lista de ausentes), não crasha e toca com a
    // síntese de reserva, inclusive na exportação do projeto inteiro.
    beat::Projeto projeto;
    projeto.instrumentos.push_back(
        instrumentoMelodico("local-arrochadeira", 60, 0, 300));
    projeto.instrumentos[0].nome = "Arrochadeira (meu computador)";
    beat::InstrumentoProjeto kit;
    kit.instrumentoId = "local-kit-x";
    kit.nome = "Kit X (meu computador)";
    kit.categoria = "bateria";
    kit.volume = 100;
    beat::Evento batida;
    batida.pecaId = "timbal-arrocha";
    batida.midi = 45;
    batida.duracaoMs = 300;
    kit.eventos.push_back(batida);
    projeto.instrumentos.push_back(kit);

    const beat::Catalogo vazio;
    const std::vector<std::string> ausentes =
        beat::instrumentosLocaisAusentes(projeto, vazio);
    verificar(ausentes.size() == 2 &&
                  ausentes[0] == "Arrochadeira (meu computador)" &&
                  ausentes[1] == "Kit X (meu computador)",
              "lista os instrumentos locais ausentes pra avisar no status");
    const std::vector<float> mix = beat::renderizar(projeto, vazio, true);
    verificar(energiaEntreMs(mix, 10, 200) > 0.0 && pico(mix) <= 0.98f,
              "sem o instrumento local, renderiza com reserva sem crashar");

    // Salvar/abrir preserva o id local (é ele que casa com a pasta
    // instrumentos-locais/ quando o pack volta pra máquina).
    const std::string texto =
        beat::serializarJson(beat::projetoParaJson(projeto));
    beat::Json json;
    std::string erro;
    beat::Projeto volta;
    verificar(beat::analisarJson(texto, json, erro) &&
                  beat::projetoDeJson(json, volta, erro) &&
                  volta.instrumentos[0].instrumentoId ==
                      "local-arrochadeira" &&
                  volta.instrumentos[1].eventos[0].pecaId ==
                      "timbal-arrocha",
              "salvar/abrir preserva id e peça do instrumento local");
}

void testarDuracaoTotal() {
    const beat::Catalogo vazio;
    verificar(beat::duracaoProjetoMs(beat::Projeto()) == 0 &&
                  !beat::duracaoEhCicloPadrao(beat::Projeto()),
              "projeto vazio tem duração total de 0 ms");

    // Vários eventos: manda o último som que termina.
    // Nota: 1000 + (4-1)*500 + 300 = 2800. Batida: 0 + 7*250 + 120
    // = 1870. Outra nota curta em 500+200 = 700. Total: 2800.
    beat::Projeto projeto;
    beat::InstrumentoProjeto piano =
        instrumentoMelodico("piano", 62, 1000, 300);
    piano.eventos[0].repeticoes = 4;
    piano.eventos[0].intervaloMs = 500;
    beat::Evento curta;
    curta.midi = 65;
    curta.inicioMs = 500;
    curta.duracaoMs = 200;
    piano.eventos.push_back(curta);
    projeto.instrumentos.push_back(piano);
    beat::InstrumentoProjeto kit;
    kit.instrumentoId = "kit-trap";
    kit.nome = "kit-trap";
    kit.categoria = "bateria";
    kit.volume = 100;
    beat::Evento hat;
    hat.pecaId = "hihat-fechado";
    hat.inicioMs = 0;
    hat.duracaoMs = 120;
    hat.repeticoes = 8;
    hat.intervaloMs = 250;
    kit.eventos.push_back(hat);
    projeto.instrumentos.push_back(kit);
    verificar(beat::duracaoProjetoMs(projeto) == 2800,
              "duração total é o maior fim (começo + repetições + duração)");
    // O ciclo renderizado bate com a duração exibida (+ cauda de 250).
    const std::vector<float> mix = beat::renderizar(projeto, vazio, true);
    verificar(mix.size() ==
                  static_cast<std::size_t>((2800 + 250) * beat::kSampleRate /
                                           1000) *
                      2,
              "ciclo renderizado tem a duração total exibida mais a cauda");
    verificar(!beat::duracaoEhCicloPadrao(projeto) &&
                  !beat::duracaoAtingiuTeto(projeto),
              "projeto comum não é ciclo padrão nem teto");

    // Intervalo negativo: as repetições andam pra trás, o fim é o da
    // primeira: 1000 + 100 = 1100.
    beat::Projeto negativo;
    beat::InstrumentoProjeto instNeg =
        instrumentoMelodico("piano", 62, 1000, 100);
    instNeg.eventos[0].repeticoes = 4;
    instNeg.eventos[0].intervaloMs = -250;
    negativo.instrumentos.push_back(instNeg);
    verificar(beat::duracaoProjetoMs(negativo) == 1100,
              "intervalo negativo não alonga a duração total");

    // Começo negativo enrola pro fim do ciclo definido pelos outros:
    // a duração continua sendo o ciclo real, 8000.
    beat::Projeto enrolado;
    enrolado.instrumentos.push_back(
        instrumentoMelodico("piano", 62, -500, 300));
    enrolado.instrumentos.push_back(
        instrumentoMelodico("sino", 69, 7500, 500));
    verificar(beat::duracaoProjetoMs(enrolado) == 8000,
              "começo negativo enrolando mantém a duração do ciclo");

    // Repetições sem parar sozinhas: a duração total é o fim da
    // volta dela (começo + duração), sem ciclo padrão.
    beat::Projeto semParar;
    beat::InstrumentoProjeto instSemParar =
        instrumentoMelodico("piano", 62, 0, 100);
    instSemParar.eventos[0].repeticoes = 0;
    instSemParar.eventos[0].intervaloMs = 250;
    semParar.instrumentos.push_back(instSemParar);
    verificar(beat::duracaoProjetoMs(semParar) == 100 &&
                  !beat::duracaoEhCicloPadrao(semParar),
              "repetição sem parar sozinha exibe o fim da volta dela");
    verificar(beat::renderizar(semParar, vazio, true).size() ==
                  static_cast<std::size_t>((100 + 250) * beat::kSampleRate /
                                           1000) *
                      2,
              "exportação grava até o fim da volta mais a cauda");
    // Com outro evento terminando depois, o maior fim manda.
    semParar.instrumentos.push_back(
        instrumentoMelodico("sino", 69, 1500, 500));
    verificar(beat::duracaoProjetoMs(semParar) == 2000 &&
                  !beat::duracaoEhCicloPadrao(semParar),
              "maior fim define a duração mesmo com repetição sem parar");

    // Duração negativa conta pelo valor absoluto no fim.
    beat::Projeto reverso;
    reverso.instrumentos.push_back(
        instrumentoMelodico("piano", 62, 1000, -400));
    verificar(beat::duracaoProjetoMs(reverso) == 1400,
              "duração negativa entra pelo valor absoluto no total");

    // Teto interno: o exibido é o ciclo real renderizado (600000),
    // e dá pra interface avisar que bateu no teto.
    beat::Projeto absurdo;
    absurdo.instrumentos.push_back(
        instrumentoMelodico("piano", 62, 0, 9999999));
    verificar(beat::duracaoProjetoMs(absurdo) == beat::kMaxCicloMs &&
                  beat::duracaoAtingiuTeto(absurdo),
              "valor absurdo exibe o teto do ciclo real e sinaliza o teto");
}

void testarFormatacaoEFimInstrumento() {
    // Segundos a partir de ms, vírgula decimal pt-BR, até 3 casas
    // sem zero inútil no fim: a casa que aparece é exata.
    verificar(beat::formatarSegundosMs(1700) == "1,7", "1700 ms vira 1,7");
    verificar(beat::formatarSegundosMs(500) == "0,5", "500 ms vira 0,5");
    verificar(beat::formatarSegundosMs(12000) == "12", "12000 ms vira 12");
    verificar(beat::formatarSegundosMs(1) == "0,001", "1 ms vira 0,001");
    verificar(beat::formatarSegundosMs(0) == "0", "0 ms vira 0");
    verificar(beat::formatarSegundosMs(1750) == "1,75" &&
                  beat::formatarSegundosMs(1705) == "1,705" &&
                  beat::formatarSegundosMs(1070) == "1,07" &&
                  beat::formatarSegundosMs(1007) == "1,007" &&
                  beat::formatarSegundosMs(1000) == "1",
              "casas decimais exatas, sem zero inútil no fim");
    verificar(beat::formatarSegundosMs(600000) == "600" &&
                  beat::formatarSegundosMs(123456789) == "123456,789" &&
                  beat::formatarSegundosMs(2147483647LL) == "2147483,647",
              "valores grandes formatam sem perder casa");
    verificar(beat::formatarSegundosMs(-1700) == "-1,7" &&
                  beat::formatarSegundosMs(-1) == "-0,001",
              "negativo mantém o sinal");

    // Frase do fim no formato pedido, com singular só no 1 exato.
    verificar(beat::fraseTerminaEmMs(1700) ==
                  "termina em 1,7 segundos, que é igual a 1700 milissegundos",
              "frase do fim em 1700 ms");
    verificar(beat::fraseTerminaEmMs(0) ==
                  "termina em 0 segundos, que é igual a 0 milissegundos",
              "frase do fim em 0");
    verificar(beat::fraseTerminaEmMs(1000) ==
                      "termina em 1 segundo, que é igual a 1000 "
                      "milissegundos" &&
                  beat::fraseTerminaEmMs(1) ==
                      "termina em 0,001 segundos, que é igual a 1 "
                      "milissegundo",
              "singular só no 1 exato");

    // Linha da duração total: projeto vazio, 1700 ms e ciclo padrão.
    verificar(beat::textoLinhaDuracaoProjeto(beat::Projeto()) ==
                  "Duração total do projeto: termina em 0 segundos, que é "
                  "igual a 0 milissegundos. Projeto vazio: o tamanho do "
                  "beat é definido pelo último som que termina. Adicione "
                  "um instrumento e uma nota ou batida.",
              "linha da duração total do projeto vazio");
    beat::Projeto projeto1700;
    projeto1700.instrumentos.push_back(
        instrumentoMelodico("piano", 62, 1200, 500));
    verificar(beat::fraseDuracaoTotalProjeto(projeto1700) ==
                  "Duração total do projeto: termina em 1,7 segundos, que "
                  "é igual a 1700 milissegundos.",
              "frase da duração total em 1700 ms");
    verificar(beat::textoLinhaDuracaoProjeto(projeto1700) ==
                  "Duração total do projeto: termina em 1,7 segundos, que "
                  "é igual a 1700 milissegundos. É onde a música "
                  "termina, definido pelo último som que termina "
                  "(começo, repetições, intervalo e duração de cada "
                  "nota ou batida). No Tocar continuamente, cada nota "
                  "ou batida tem sua volta independente, no seu "
                  "próprio tempo.",
              "linha da duração total em 1700 ms");
    beat::Projeto semParar;
    beat::InstrumentoProjeto instSemParar =
        instrumentoMelodico("piano", 62, 0, 100);
    instSemParar.eventos[0].repeticoes = 0;
    instSemParar.eventos[0].intervaloMs = 250;
    semParar.instrumentos.push_back(instSemParar);
    verificar(beat::fraseDuracaoTotalProjeto(semParar) ==
                  "Duração total do projeto: termina em 0,1 segundos, "
                  "que é igual a 100 milissegundos.",
              "frase da duração total com repetição sem parar");
    beat::Projeto absurdo;
    absurdo.instrumentos.push_back(
        instrumentoMelodico("piano", 62, 0, 9999999));
    verificar(beat::fraseDuracaoTotalProjeto(absurdo) ==
                  "Duração total do projeto: termina em 600 segundos, que "
                  "é igual a 600000 milissegundos. Um valor muito grande "
                  "bateu no teto interno de segurança; a duração "
                  "mostrada é o teto.",
              "frase da duração total no teto interno");

    // Fim por instrumento: o maior fim dele, e a duração total é o
    // maior fim entre os instrumentos.
    // Piano: 1000 + 3*500 + 300 = 2800 (e uma curta em 700).
    // Kit: 0 + 7*250 + 120 = 1870. Total: 2800.
    beat::Projeto projeto;
    beat::InstrumentoProjeto piano =
        instrumentoMelodico("piano", 62, 1000, 300);
    piano.eventos[0].repeticoes = 4;
    piano.eventos[0].intervaloMs = 500;
    beat::Evento curta;
    curta.midi = 65;
    curta.inicioMs = 500;
    curta.duracaoMs = 200;
    piano.eventos.push_back(curta);
    projeto.instrumentos.push_back(piano);
    beat::InstrumentoProjeto kit;
    kit.instrumentoId = "kit-trap";
    kit.nome = "kit-trap";
    kit.categoria = "bateria";
    kit.volume = 100;
    beat::Evento hat;
    hat.pecaId = "hihat-fechado";
    hat.inicioMs = 0;
    hat.duracaoMs = 120;
    hat.repeticoes = 8;
    hat.intervaloMs = 250;
    kit.eventos.push_back(hat);
    projeto.instrumentos.push_back(kit);
    beat::InstrumentoProjeto vazio;
    vazio.instrumentoId = "sino";
    vazio.nome = "sino";
    vazio.categoria = "melodico";
    projeto.instrumentos.push_back(vazio);
    verificar(beat::fimInstrumentoMs(projeto, 0) == 2800 &&
                  beat::fimInstrumentoMs(projeto, 1) == 1870 &&
                  beat::fimInstrumentoMs(projeto, 2) == 0 &&
                  beat::fimInstrumentoMs(projeto, 99) == 0,
              "fim de cada instrumento é o último som dele");
    verificar(beat::duracaoProjetoMs(projeto) ==
                  std::max({beat::fimInstrumentoMs(projeto, 0),
                            beat::fimInstrumentoMs(projeto, 1),
                            beat::fimInstrumentoMs(projeto, 2)}),
              "duração total é o maior fim entre os instrumentos");
    verificar(beat::fraseFimInstrumento(projeto, 1) ==
                  "termina em 1,87 segundos, que é igual a 1870 "
                  "milissegundos.",
              "frase do fim do instrumento");
    verificar(beat::fraseFimInstrumento(projeto, 2) ==
                  "termina em 0 segundos, que é igual a 0 milissegundos. "
                  "Ainda não tem nota ou batida neste instrumento.",
              "instrumento sem nota/batida termina em 0");

    // Repetição sem parar: o fim do instrumento é o da volta dele;
    // outro instrumento terminando depois não muda o fim dele.
    verificar(beat::fimInstrumentoMs(semParar, 0) == 100 &&
                  beat::fraseFimInstrumento(semParar, 0) ==
                      "termina em 0,1 segundos, que é igual a 100 "
                      "milissegundos. Tem repetição sem parar, na volta "
                      "independente dela; o fim mostrado é o da "
                      "primeira volta.",
              "sem parar sozinho termina no fim da volta dele");
    semParar.instrumentos.push_back(
        instrumentoMelodico("sino", 69, 1500, 500));
    verificar(beat::fimInstrumentoMs(semParar, 0) == 100 &&
                  beat::fimInstrumentoMs(semParar, 1) == 2000 &&
                  beat::duracaoProjetoMs(semParar) == 2000,
              "outro instrumento não muda o fim do sem parar");

    // Começo negativo enrola pro fim do ciclo: -500 + 300 num ciclo
    // de 8000 toca de 7500 a 7800, e é 7800 o fim dele.
    beat::Projeto enrolado;
    enrolado.instrumentos.push_back(
        instrumentoMelodico("piano", 62, -500, 300));
    enrolado.instrumentos.push_back(
        instrumentoMelodico("sino", 69, 7500, 500));
    verificar(beat::fimInstrumentoMs(enrolado, 0) == 300 &&
                  beat::fimInstrumentoMs(enrolado, 1) == 8000 &&
                  beat::duracaoProjetoMs(enrolado) == 8000,
              "começo negativo mostra o fim da volta dele");
    // Intervalo negativo: o fim é o da primeira repetição.
    beat::Projeto negativo;
    beat::InstrumentoProjeto instNeg =
        instrumentoMelodico("piano", 62, 1000, 100);
    instNeg.eventos[0].repeticoes = 4;
    instNeg.eventos[0].intervaloMs = -250;
    negativo.instrumentos.push_back(instNeg);
    verificar(beat::fimInstrumentoMs(negativo, 0) == 1100 &&
                  beat::duracaoProjetoMs(negativo) == 1100,
              "intervalo negativo não alonga o fim do instrumento");
    // Duração negativa conta pelo valor absoluto; duração zero
    // começando em 1700 termina em 1700, sem enrolar pra 0.
    beat::Projeto reverso;
    reverso.instrumentos.push_back(
        instrumentoMelodico("piano", 62, 1000, -400));
    verificar(beat::fimInstrumentoMs(reverso, 0) == 1400,
              "duração negativa entra pelo valor absoluto no fim");
    beat::Projeto clique;
    clique.instrumentos.push_back(
        instrumentoMelodico("piano", 62, 1700, 0));
    verificar(beat::fimInstrumentoMs(clique, 0) == 1700 &&
                  beat::duracaoProjetoMs(clique) == 1700,
              "duração zero no fim do ciclo termina ali, não em 0");
    // Teto interno: o fim mostrado é o teto, com aviso.
    verificar(beat::fimInstrumentoMs(absurdo, 0) == beat::kMaxCicloMs &&
                  beat::fraseFimInstrumento(absurdo, 0) ==
                      "termina em 600 segundos, que é igual a 600000 "
                      "milissegundos. Um valor muito grande bateu no teto "
                      "interno de segurança; o fim mostrado é o teto.",
              "valor absurdo mostra o fim do ciclo real e avisa o teto");
}

void testarDeslizantesSemLimiteEExtensaoNota() {
    // Valor dentro da faixa de referência: faixa não muda.
    beat::FaixaDeslizante volume =
        beat::faixaDeslizanteParaValor(-100, 100, 80, 10, 100);
    verificar(volume.minimo == -100 && volume.maximo == 100,
              "volume 80 nasce na faixa de referência -100..100");
    // Encostado na ponta: já nasce expandida, pra próxima seta andar.
    volume = beat::faixaDeslizanteParaValor(-100, 100, 100, 10, 100);
    verificar(volume.maximo > 100 && volume.minimo == -100,
              "volume 100 já nasce com a faixa expandida pra cima");
    // Digitar além: a faixa expande pra incluir o valor exato, sem
    // cortar nem corrigir o número.
    volume = beat::faixaDeslizanteParaValor(-100, 100, 5000, 10, 100);
    verificar(volume.minimo == -100 && volume.maximo >= 5000,
              "digitar volume 5000 expande a faixa, valor não é cortado");
    volume = beat::faixaDeslizanteParaValor(-100, 100, -5000, 10, 100);
    verificar(volume.maximo == 100 && volume.minimo <= -5000,
              "digitar volume -5000 expande a faixa pra baixo");
    // Andando com as setas de um em um, expandindo a cada passo
    // como a interface faz: nunca encosta na parede, pra cima nem
    // pra baixo, muito além da faixa de referência.
    beat::FaixaDeslizante repeticoes =
        beat::faixaDeslizanteParaValor(-64, 64, 1, 4, 64);
    bool nuncaParede = true;
    for (int valor = 1; valor <= 200000; ++valor) {
        beat::expandirFaixaDeslizante(repeticoes, valor, 4, 64);
        nuncaParede = nuncaParede && valor < repeticoes.maximo;
    }
    verificar(nuncaParede && repeticoes.maximo > 200000,
              "repetições sobem de um em um até 200000 sem bater em parede");
    beat::FaixaDeslizante intervalo =
        beat::faixaDeslizanteParaValor(-8000, 16000, 500, 500, 16000);
    nuncaParede = true;
    for (int valor = 500; valor >= -200000; --valor) {
        beat::expandirFaixaDeslizante(intervalo, valor, 500, 16000);
        nuncaParede = nuncaParede && valor > intervalo.minimo;
    }
    verificar(nuncaParede && intervalo.minimo < -200000,
              "intervalo desce de um em um até -200000 sem bater em parede");
    // Sincronização campo->deslizador: valor digitado além da faixa
    // atual entra nela com margem pra continuar andando.
    beat::FaixaDeslizante inicio =
        beat::faixaDeslizanteParaValor(-16000, 60000, 0, 500, 16000);
    const bool expandiu =
        beat::expandirFaixaDeslizante(inicio, 999999, 500, 16000);
    verificar(expandiu && inicio.maximo > 999999 && inicio.minimo == -16000,
              "digitar começo 999999 expande a faixa e sobra margem");

    // Um aperto de seta anda exatamente um passo: se a posição do
    // deslizador pular duas notas de uma vez (repetição enfileirada
    // durante a re-renderização do Tocar continuamente), só um
    // semitom é aceito, nas duas direções.
    verificar(beat::limitarPassoDeslizador(60, 61, 1) == 61 &&
                  beat::limitarPassoDeslizador(60, 62, 1) == 61 &&
                  beat::limitarPassoDeslizador(60, 59, 1) == 59 &&
                  beat::limitarPassoDeslizador(60, 58, 1) == 59 &&
                  beat::limitarPassoDeslizador(60, 60, 1) == 60,
              "seta no deslizador de nota anda um semitom, nunca dois");
    verificar(beat::limitarPassoDeslizador(500, 510, 10) == 510 &&
                  beat::limitarPassoDeslizador(500, 530, 10) == 510 &&
                  beat::limitarPassoDeslizador(500, 470, 10) == 490 &&
                  beat::limitarPassoDeslizador(-5, 100, 1) == -4,
              "PageUp/PageDown anda um passo de página, sem rajada");
    // Repetição automática de tecla de passo é descartável quando
    // enfileirada; o primeiro aperto nunca é.
    const long long repeticao = 1LL << 30;
    verificar(beat::ehRepeticaoDeTeclaDePasso(0x27, repeticao) &&
                  beat::ehRepeticaoDeTeclaDePasso(0x25, repeticao) &&
                  beat::ehRepeticaoDeTeclaDePasso(0x21, repeticao) &&
                  beat::ehRepeticaoDeTeclaDePasso(0x22, repeticao) &&
                  !beat::ehRepeticaoDeTeclaDePasso(0x27, 0) &&
                  !beat::ehRepeticaoDeTeclaDePasso(0x09, repeticao),
              "repetição de seta enfileirada é reconhecida, aperto não");

    // Extensão da nota melódica: da amostrada mais grave à aguda.
    beat::InstrumentoDef kalimba;
    kalimba.id = "kalimba";
    kalimba.categoria = "melodico";
    for (const int midi : {59, 63, 66, 71, 75, 78}) {
        beat::NotaAmostrada nota;
        nota.midi = midi;
        kalimba.notas.push_back(nota);
    }
    const beat::FaixaDeslizante extensao = beat::extensaoNotas(kalimba);
    verificar(extensao.minimo == 59 && extensao.maximo == 78,
              "extensão da kalimba é da nota amostrada grave à aguda");
    verificar(beat::notaInicialNaExtensao(extensao, 60) == 60 &&
                  beat::notaInicialNaExtensao({65, 84}, 60) == 65 &&
                  beat::notaInicialNaExtensao({36, 50}, 60) == 50,
              "nota nova nasce dentro da extensão, perto do dó 4");
    beat::InstrumentoDef semNotas;
    verificar(beat::extensaoNotas(semNotas).minimo == 36 &&
                  beat::extensaoNotas(semNotas).maximo == 84,
              "instrumento sem sample usa dó 2 até dó 6");
    beat::InstrumentoDef umaNota;
    beat::NotaAmostrada unica;
    unica.midi = 60;
    umaNota.notas.push_back(unica);
    verificar(beat::extensaoNotas(umaNota).minimo == 36 &&
                  beat::extensaoNotas(umaNota).maximo == 84,
              "instrumento de uma nota só usa ± duas oitavas");

    // JSON guarda os valores exatos fora de qualquer faixa de
    // referência, e reabre igual.
    beat::Projeto projeto;
    beat::InstrumentoProjeto instrumento =
        instrumentoMelodico("piano", 61, -987654, 876543);
    instrumento.volume = 123456;
    instrumento.eventos[0].repeticoes = 12345;
    instrumento.eventos[0].intervaloMs = -54321;
    projeto.instrumentos.push_back(instrumento);
    beat::InstrumentoProjeto outro =
        instrumentoMelodico("sino", 72, 0, 500);
    outro.volume = -250;
    outro.eventos[0].repeticoes = -7;
    projeto.instrumentos.push_back(outro);
    const std::string texto =
        beat::serializarJson(beat::projetoParaJson(projeto));
    beat::Json json;
    std::string erro;
    beat::Projeto volta;
    verificar(beat::analisarJson(texto, json, erro) &&
                  beat::projetoDeJson(json, volta, erro) &&
                  volta.instrumentos[0].volume == 123456 &&
                  volta.instrumentos[0].eventos[0].inicioMs == -987654 &&
                  volta.instrumentos[0].eventos[0].duracaoMs == 876543 &&
                  volta.instrumentos[0].eventos[0].repeticoes == 12345 &&
                  volta.instrumentos[0].eventos[0].intervaloMs == -54321 &&
                  volta.instrumentos[1].volume == -250 &&
                  volta.instrumentos[1].eventos[0].repeticoes == -7,
              "JSON guarda e reabre valores exatos sem limite");

    // Volume muito alto e muito negativo renderizam com
    // normalização, sem estourar nem ficar mudo.
    const beat::Catalogo vazio;
    for (const int volumeExtremo : {100000, -100000}) {
        beat::Projeto extremo;
        beat::InstrumentoProjeto inst =
            instrumentoMelodico("piano", 60, 0, 400);
        inst.volume = volumeExtremo;
        extremo.instrumentos.push_back(inst);
        const std::vector<float> mix = beat::renderizar(extremo, vazio, true);
        verificar(pico(mix) > 0.0f && pico(mix) <= 0.98f,
                  volumeExtremo > 0
                      ? "volume 100000 renderiza normalizado"
                      : "volume -100000 renderiza normalizado, fase invertida");
    }
    // Nota nas pontas da extensão renderiza (pitch-shift a partir
    // da amostrada mais próxima), sem crashar.
    beat::Catalogo catalogo;
    catalogo.instrumentos.push_back(kalimba);
    for (const int midi : {59, 78}) {
        beat::Projeto ponta;
        ponta.instrumentos.push_back(
            instrumentoMelodico("kalimba", midi, 0, 400));
        const std::vector<float> mix = beat::renderizar(ponta, catalogo, true);
        verificar(pico(mix) > 0.0f && pico(mix) <= 0.98f,
                  midi == 59 ? "nota grave da extensão renderiza"
                             : "nota aguda da extensão renderiza");
    }
}

void testarVoltasIndependentes() {
    const beat::Catalogo vazio;
    // Exemplo do João: batidas de 10000, 8000 e 16000 ms, cada uma
    // com sua volta independente; a música termina em 16000.
    beat::Projeto projeto;
    beat::InstrumentoProjeto kit;
    kit.instrumentoId = "kit-trap";
    kit.nome = "kit-trap";
    kit.categoria = "bateria";
    kit.volume = 100;
    for (const int duracao : {10000, 8000, 16000}) {
        beat::Evento batida;
        batida.pecaId = "bumbo";
        batida.inicioMs = 0;
        batida.duracaoMs = duracao;
        batida.repeticoes = 1;
        kit.eventos.push_back(batida);
    }
    projeto.instrumentos.push_back(kit);
    verificar(beat::duracaoProjetoMs(projeto) == 16000,
              "duração total é o maior fim: 16000 no exemplo dele");
    verificar(beat::voltaDoEvento(kit.eventos[0]).voltaMs == 10000 &&
                  beat::voltaDoEvento(kit.eventos[1]).voltaMs == 8000 &&
                  beat::voltaDoEvento(kit.eventos[2]).voltaMs == 16000,
              "cada batida tem sua volta: 10000, 8000 e 16000");

    // Duas batidas com voltas diferentes não se pausam: a de 400 ms
    // entra sem encolher a de 9000 (o caso do log dele).
    beat::Projeto log;
    beat::InstrumentoProjeto kitLog = kit;
    kitLog.eventos.clear();
    beat::Evento primeira;
    primeira.pecaId = "hihat-fechado";
    primeira.inicioMs = 0;
    primeira.duracaoMs = 9000;
    primeira.repeticoes = 0;
    primeira.intervaloMs = 100;
    beat::Evento segunda;
    segunda.pecaId = "bumbo";
    segunda.inicioMs = 0;
    segunda.duracaoMs = 400;
    segunda.repeticoes = 1;
    kitLog.eventos = {primeira, segunda};
    log.instrumentos.push_back(kitLog);
    verificar(beat::duracaoProjetoMs(log) == 9000,
              "batida curta não encolhe a duração da longa");
    const std::vector<long long> iniciosPrimeira =
        beat::iniciosEventoNaJanela(primeira, 400, 1400);
    verificar(iniciosPrimeira.size() >= 10 &&
                  iniciosPrimeira.front() <= 400,
              "batida sem parar continua depois do fim da curta");
    const std::vector<float> janela =
        beat::renderizarJanela(log, vazio, 5000, 1000);
    verificar(pico(janela) > 0.0f,
              "janela em 5000 ms ainda tem a batida longa tocando");

    // Volta finita repete a sequência no tempo dela: nota de 300 ms
    // em 0 repete em 300, 600... independente de outra de 1000 ms.
    beat::Evento curta;
    curta.midi = 62;
    curta.inicioMs = 0;
    curta.duracaoMs = 300;
    curta.repeticoes = 1;
    verificar(beat::iniciosEventoNaJanela(curta, 290, 950) ==
                  std::vector<long long>({0, 300, 600, 900}),
              "volta finita repete a cada 300 ms no tempo dela");

    // Valor enorme não quebra nem trava: duração de 90000 ms
    // repetindo a cada 1 ms, janela de 250 ms renderiza limitada.
    beat::Projeto enorme;
    beat::InstrumentoProjeto kitEnorme = kit;
    kitEnorme.eventos.clear();
    beat::Evento absurda;
    absurda.pecaId = "bumbo";
    absurda.inicioMs = 0;
    absurda.duracaoMs = 90000;
    absurda.repeticoes = 0;
    absurda.intervaloMs = 1;
    kitEnorme.eventos = {absurda};
    enorme.instrumentos.push_back(kitEnorme);
    const std::vector<float> janelaEnorme =
        beat::renderizarJanela(enorme, vazio, 0, 250);
    verificar(janelaEnorme.size() ==
                      static_cast<std::size_t>(250 * beat::kSampleRate /
                                               1000) *
                          2 &&
                  pico(janelaEnorme) > 0.0f,
              "valor enorme renderiza a janela sem travar");
    const beat::EstimativaRenderizacao estimativa =
        beat::estimarRenderizacao(enorme, 90000, false);
    verificar(estimativa.ocorrencias > 0 &&
                  estimativa.quadrosSomados > 0,
              "estimativa registra o tamanho da operação pesada");
    verificar(beat::renderizar(log, vazio, true).size() ==
                  static_cast<std::size_t>((9000 + 250) *
                                           beat::kSampleRate / 1000) *
                      2,
              "exportação grava até o maior fim mais a cauda");
}

int main() {
    testarAgendamento();
    testarNotasEPitch();
    testarRenderComSample();
    testarSelecaoEExportacao();
    testarWav();
    testarJson();
    testarCatalogo();
    testarCarregamentoPreguicoso();
    testarProjetoTesteInternoEExportacaoWav();
    testarReRenderAposAlteracao();
    testarNegativos();
    testarRepeticoesPersonalizaveis();
    testarManifestoBateriaETimbal();
    testarDeteccaoNotaNomeArquivo();
    testarRegistroInstrumentoLocal();
    testarRegistroKitLocal();
    testarProjetoComLocalAusente();
    testarDuracaoTotal();
    testarFormatacaoEFimInstrumento();
    testarVoltasIndependentes();
    testarDeslizantesSemLimiteEExtensaoNota();
    std::printf("%d testes, %d falhas\n", total, falhas);
    return falhas == 0 ? 0 : 1;
}
