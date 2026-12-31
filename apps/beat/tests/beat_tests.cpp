// Testes do núcleo do Criar Música — Beat (rodam no Linux e no CI).
#include "beat_core.h"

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
    verificar(beat::nomeNota(60) == "Dó 4", "nome da nota 60 é Dó 4");
    verificar(beat::nomeNota(61) == "Dó sustenido 4",
              "nome da nota 61 é Dó sustenido 4");
    verificar(beat::nomeNota(36) == "Dó 2", "nome da nota 36 é Dó 2");
    verificar(beat::nomeNota(84) == "Dó 6", "nome da nota 84 é Dó 6");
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
    verificar(piano && piano->notas.size() == 1 && piano->notas[0].carregada,
              "sample do piano é carregado do manifesto");
    const beat::InstrumentoDef* kit = catalogo.porId("kit-trap");
    verificar(kit && kit->pecas.size() == 2 &&
                  kit->pecaPorId("808") && kit->pecaPorId("808")->temNota &&
                  kit->pecaPorId("808")->midiBase == 36 &&
                  kit->pecaPorId("808")->carregada,
              "peça 808 carrega com temNota e midiBase");
    verificar(kit && kit->pecaPorId("bumbo") &&
                  !kit->pecaPorId("bumbo")->carregada,
              "peça sem sample fica no catálogo pra síntese de reserva");
    verificar(!avisos.empty(), "sample faltando gera aviso, sem quebrar");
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
        verificar(beat::duracaoProjetoMs(projeto) == 8000,
                  "sem parar sozinho usa o ciclo padrão de 8000 ms");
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


void testarTocarSoUmaVez() {
    const beat::Catalogo vazio;
    beat::Projeto projeto;
    beat::InstrumentoProjeto instrumento =
        instrumentoMelodico("piano", 62, 0, 100);
    instrumento.eventos[0].repeticoes = 4;
    instrumento.eventos[0].intervaloMs = 500;
    projeto.instrumentos.push_back(instrumento);

    std::vector<float> mix = beat::renderizar(projeto, vazio, true);
    verificar(energiaEntreMs(mix, 510, 590) > 0.0 &&
                  energiaEntreMs(mix, 1510, 1590) > 0.0,
              "desmarcado: repetições e intervalo valem normalmente");

    projeto.instrumentos[0].eventos[0].tocarSoUmaVez = true;
    mix = beat::renderizar(projeto, vazio, true);
    verificar(energiaEntreMs(mix, 10, 90) > 0.0 &&
                  energiaEntreMs(mix, 510, 590) == 0.0 &&
                  energiaEntreMs(mix, 1510, 1590) == 0.0,
              "marcado: toca só uma vez, ignorando repetições e intervalo");
    verificar(projeto.instrumentos[0].eventos[0].repeticoes == 4 &&
                  projeto.instrumentos[0].eventos[0].intervaloMs == 500,
              "marcado: valores de repetições e intervalo ficam preservados");

    // Nem repetições zero (sem parar) vence o "só uma vez".
    projeto.instrumentos[0].eventos[0].repeticoes = 0;
    verificar(beat::iniciosNoCiclo(projeto.instrumentos[0].eventos[0],
                                   8000) == std::vector<int>({0}),
              "marcado vence até repetições zero");

    // Intervalo pequeno, tipo timbal de forró prendendo no ta-ta-ta.
    beat::Evento timbal;
    timbal.pecaId = "timbal";
    timbal.inicioMs = 0;
    timbal.duracaoMs = 60;
    timbal.repeticoes = 10;
    timbal.intervaloMs = 30;
    const std::vector<int> posicoes = beat::iniciosNoCiclo(timbal, 8000);
    verificar(posicoes.size() == 10 && posicoes[1] == 30 &&
                  posicoes[9] == 270,
              "intervalo pequeno de 30 ms repete rápido sem travar");

    // JSON guarda o campo.
    const std::string texto =
        beat::serializarJson(beat::projetoParaJson(projeto));
    beat::Json json;
    std::string erro;
    beat::Projeto volta;
    verificar(texto.find("\"tocarSoUmaVez\": true") != std::string::npos &&
                  beat::analisarJson(texto, json, erro) &&
                  beat::projetoDeJson(json, volta, erro) &&
                  volta.instrumentos[0].eventos[0].tocarSoUmaVez,
              "JSON guarda tocarSoUmaVez");
}


int main() {
    testarAgendamento();
    testarNotasEPitch();
    testarRenderComSample();
    testarSelecaoEExportacao();
    testarWav();
    testarJson();
    testarCatalogo();
    testarProjetoTesteInternoEExportacaoWav();
    testarReRenderAposAlteracao();
    testarNegativos();
    testarTocarSoUmaVez();
    std::printf("%d testes, %d falhas\n", total, falhas);
    return falhas == 0 ? 0 : 1;
}
