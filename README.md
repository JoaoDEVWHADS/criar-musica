# Criar Música

Aplicativo acessível em C++ para criar música no Windows, pensado para uso com leitor de tela (NVDA): cada ação, campo e dado em sua própria linha, botões de verdade, caixas de seleção e caixas de combinação.

O repositório reúne dois aplicativos que compartilham a mesma biblioteca de instrumentos:

- **Beat** (`apps/beat/`) — o aplicativo atual. Cria o beat com instrumentos, notas e batidas controlados só por milissegundos, sem BPM.
- **Unificar vocais com BPM** (`apps/vocais-bpm/`) — segundo aplicativo, ainda não construído. Vai juntar o vocal com o beat alinhando pelo BPM.

## Como usar

Baixe o zip da versão mais recente na página de Releases, extraia a pasta e abra `CriarMusicaBeat.exe`. Não precisa instalar nada: o executável, a biblioteca de instrumentos e os arquivos necessários vão juntos no zip.

O aplicativo abre vazio, sem exemplo de batida: aperte **Adicionar instrumento**, escolha a categoria e o instrumento, e dentro dele adicione notas (instrumento melódico) ou batidas (kit de bateria/percussão). Cada nota ou batida tem começo em milissegundos, duração em milissegundos, quantas vezes repete e o intervalo entre repetições em milissegundos. A linha de duração total mostra onde o projeto termina, em segundos e em milissegundos, para encaixar o próximo instrumento sem pôr por cima.

- **Tocar continuamente**: marcando a caixa, o beat toca em loop e cada alteração entra no que você ouve, sem voltar no player.
- **Quais instrumentos tocar**: tocar tudo, somente os selecionados ou somente um instrumento.
- **Exportar**: exporta sempre o projeto inteiro, todos os instrumentos alinhados, em MP3 (WAV também disponível).
- **Salvar/abrir projeto** em JSON.
- **Adicionar instrumento do meu computador**: importa arquivos WAV de um pack seu como instrumento local, só na sua máquina (pasta `instrumentos-locais/`, fora do repositório e do zip).

Os controles numéricos aceitam valores negativos e não têm teto: intervalo negativo sobrepõe as repetições e prende a batida no ta-ta-ta; repetições 0 ou negativas repetem até preencher o ciclo. O deslizador de nota percorre a extensão do instrumento, do grave ao agudo, com prévia a cada passo e o nome da nota em português ao lado.

## Instrumentos

A biblioteca em `instrumentos/` tem 102 instrumentos melódicos e 12 kits de bateria/percussão (trap, funk, boom bap, eletrônica, acústico, forró, piseiro, arrocha, arrochadeira 1/2/3 e percussão brasileira), com pianos e teclados na extensão completa do teclado e baixos com notas graves amostradas de verdade. Só entram samples com licença livre verificável (CC0/domínio público ou CC-BY), porque o repositório é público. Fonte, licença e faixa de notas de cada instrumento estão em [INSTRUMENTOS.md](INSTRUMENTOS.md) e no `instrumento.json` de cada um. Instrumento novo é uma pasta com manifesto, sem recompilar.

## Compilação

O executável Windows é compilado no GitHub Actions (`.github/workflows/build.yml`), que também roda os testes do núcleo, valida a exportação MP3 e gera o zip da Release com executável e biblioteca de instrumentos. O núcleo de agendamento/renderização (`apps/beat/src/beat_core.*`) é separado da interface e testável no Linux com CMake e g++ (`beat_tests`).

A exportação MP3 usa o LAME (licença LGPL, texto incluído no zip em `licencas/`), compilado no CI a partir do fonte oficial com soma de verificação fixada.
