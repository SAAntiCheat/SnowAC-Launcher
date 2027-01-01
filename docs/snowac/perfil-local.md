# Prism com SnowAC no Linux

## Usar o launcher

O perfil atual é **offline**, para Minecraft Java Edition 1.21.11 com Fabric e Temurin 21 em Linux x86_64. A JVM do jogo fica sem rede. O launcher pode usar a rede para preparar a instância.

Use uma instalação completa do SnowAC. O botão **Iniciar** precisa do supervisor e da publicação local correspondente. Uma recusa com código 78 impede a abertura ou encerra uma sessão em andamento, por exemplo quando o supervisor detecta uma revogação. Nesse caso, ou se o console informar arquivos ausentes ou redirecionados, atualize ou repare a instalação pelo distribuidor. Preserve os dados das instâncias e evite alterar o estado de confiança manualmente.

1. Abra o executável do fork em uma sessão Wayland. Use **Adicionar offline** no menu de contas, no assistente inicial ou em **Configurações → Contas**. Escolha a conta padrão no menu. Para uma conta diferente por instância, use **Editar → Configurações → Geral** e marque a substituição da conta padrão. Use sua própria licença do jogo. O perfil local não fornece uma licença ou autenticação em servidores.
2. Em **Adicionar instância**, escolha Minecraft **1.21.11** e **Fabric Loader 0.20.1**. Em **Configurações → Java**, selecione o `bin/java` do Temurin **21.0.13.1+2** para Linux x86_64. Confira também a seleção em **Editar → Configurações → Java** se a instância substituir a opção global. A abertura verificada usa a instalação selecionada, sem download automático de Java.
3. Em **Editar → Mods**, use **Baixar mods**. Instale apenas versões e dependências aprovadas na publicação. Os filtros dos catálogos mostram também arquivos que o supervisor pode recusar. Modrinth está disponível sem chave. CurseForge depende de uma chave autorizada do fork.
4. Use **Iniciar** para permitir atualizações pelo launcher. **Iniciar offline** exige que o cache já esteja completo. Ative o console nas configurações para ver o progresso antes da janela do jogo. O console exibe erros do supervisor e da JVM.
5. Para voltar ao jogo após uma pausa, feche o menu normalmente. O cursor fica visível nos menus e oculto enquanto o Minecraft pede movimento relativo. F11 atua dentro do Xwayland privado. A opção de iniciar maximizado abre esse display em tela cheia.

Os dados padrão ficam em `$XDG_DATA_HOME/SnowAC-Prism`, normalmente `~/.local/share/SnowAC-Prism`. A opção `-d` e a variável `SNOWAC_PRISM_DATA_DIR` permitem usar outra raiz. O Prism original e o antigo diretório SnowAC permanecem independentes. Não abra o mesmo mundo em duas instâncias ao mesmo tempo.

## Se a abertura parar na conferência do Java

- **Java da instância**. Abra **Editar → Configurações → Java**. Em **Instalação do Java**, selecione o executável `bin/java` do **Temurin 21.0.13.1+2 para Linux x86_64**. Essa seleção tem prioridade sobre a global. Se o Temurin correto já estiver definido globalmente, desmarque a substituição da instância para herdá-lo.
- **Java global**. Abra **Configurações → Java** e selecione o mesmo Temurin. Para mudar apenas uma instância, configure a substituição nela. Outra distribuição do Java 21 pode passar no teste comum do Prism e ser recusada pelo SnowAC, que confere os arquivos exatos da publicação.
- **Publicação ou permissões recusadas**. Use uma sessão normal de usuário e confira a instalação completa com o distribuidor. Preserve o histórico da instalação.
- **Falha ao preparar a verificação**. Confira o espaço livre e o acesso ao diretório temporário `/tmp`.

Salve as configurações e tente iniciar novamente. O launcher não troca de JDK após uma recusa. A opção de ignorar a compatibilidade do Java no Prism não desativa a conferência do SnowAC.

## Dados e encerramento da sessão

O jogo recebe uma raiz temporária em `tmpfs` a cada abertura. Das gravações feitas durante a sessão, só persistem `options.txt`, `config/`, `logs/`, `saves/`, `screenshots/` e a pasta `.snowac-home/` da instância. Arquivos que o jogo ou um mod criar em outros locais dessa raiz desaparecem ao encerrar. O launcher mantém os downloads e os metadados da instância separadamente.

Para salvar o mundo, saia pelo menu do jogo. Se precisar cancelar pelo launcher durante a conferência do Java ou durante o jogo, o launcher solicita o encerramento ao supervisor. Após cinco segundos, força a saída se o mesmo processo ainda estiver ativo. O cancelamento pode interromper gravações.

## Opções e som

- Em **Configurações → Java**, ajuste a memória inicial e máxima. Para valores exclusivos de uma instância, use **Editar → Configurações → Java**, marque **Memória** e informe os valores em MiB. Ao desmarcar, a instância volta a herdar as opções globais. Reinicie o jogo para aplicar mudanças de Java, argumentos, memória ou tamanho inicial da janela.
- O console mostra os valores de `-Xms` e `-Xmx` enviados à JVM. Esses valores controlam o heap do Java, limitado pelo perfil a 8192 MiB. A memória total do processo também inclui bibliotecas nativas e gráficos. O supervisor limita o espaço virtual do processo a 16 GiB. Deixe margem para a JVM e os drivers ao configurar o heap.
- Para som, inicie o launcher na mesma sessão de usuário do PulseAudio ou do PipeWire com `pipewire-pulse`. Confira a saída padrão em `pactl info` e no menu de som do jogo. Se o serviço estiver ausente ao iniciar, o supervisor avisa no console e o jogo abre sem som. Reinicie o jogo após ativar o serviço. A variável `PULSE_SINK` do Prism permite selecionar outra saída.

## Desempenho do container

Em **Configurações → Minecraft → Ajustes** (Tweaks), procure **SnowAC · Desempenho do container**. Para substituir essas opções apenas para uma instância, use **Editar → Configurações → Ajustes** e marque o grupo. Desmarque o grupo para voltar a herdar as opções globais.

- **Feral GameMode** é opcional. O Prism consulta o serviço da sessão Linux. Se estiver disponível e a opção estiver marcada, o launcher procura o processo JNI do jogo iniciado pelo Bubblewrap em `/lab/launcher` e solicita seu registro no GameMode. A confirmação com o PID aparece no console. O launcher solicita a liberação ao terminar e o serviço também remove clientes encerrados. A política de desempenho depende da instalação local do GameMode. A JVM continua sem acesso ao D-Bus da sessão.
- **Processadores disponíveis para o Java** configura `-XX:ActiveProcessorCount`. A opção limita a contagem usada pela JVM para dimensionar tarefas paralelas. Não reserva CPU nem impõe uma cota de tempo. **Automático** mantém a detecção do Java ou um argumento explícito aceito pelo supervisor.
- **GPU dedicada** solicita a seleção do driver pelo Prism. **Zink** usa OpenGL sobre Vulkan e requer um driver compatível. **MangoHud** depende da instalação do sistema em `/usr/lib/mangohud`. O supervisor aceita somente caminhos fixos para as bibliotecas do painel.

Para conferir o registro no Linux, use `gamemoded -s` e `gamemoded -s12345`, substituindo 12345 pelo PID Java informado no console. Outras aplicações podem manter o modo global ativo. Se a opção estiver indisponível, confira a instalação de GameMode, a sessão D-Bus e o suporte na compilação. O CMake detecta o pacote `gamemode` com pkg-config. Para exigi-lo explicitamente, configure com `-DLauncher_ENABLE_GAMEMODE=ON`.

## Compilar

Use os [requisitos do Prism](https://prismlauncher.org/wiki/development/build-instructions) e os checkouts correspondentes de `SnowAC-Launcher`, `SnowAC-Container` e `SnowAC-Checker` na mesma pasta. O ambiente testado usa Linux x86_64 com a estrutura de bibliotecas do Arch, Qt 6, CMake, Ninja, JDK 8 para compilar os auxiliares Java 7, Cargo, Xlib e Xfixes. A execução requer Wayland, Xwayland com suporte a janela própria, Python 3.9+, Bubblewrap com `--assert-userns-disabled`, util-linux com `unshare --keep-caps`, namespaces de usuário e acesso do supervisor ao procfs do jogo. A compilação precisa dos cabeçalhos JNI do JDK e dos cabeçalhos Linux. No repositório do launcher, execute os comandos abaixo.

```sh
git submodule update --init --recursive
cmake -S . -B build-prism -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DSNOWAC_CONTAINER="$PWD/../SnowAC-Container" -DLauncher_ENABLE_JAVA_DOWNLOADER=ON
cmake --build build-prism --target PrismLauncher LauncherTests
QT_QPA_PLATFORM=offscreen ctest --test-dir build-prism --output-on-failure
```

O build gera `build-prism/prismlauncher` e os auxiliares `JavaCheck.jar`, `NewLaunch.jar` e `NewLaunchLegacy.jar` em `build-prism/jars/`. Para abrir o jogo, o instalador também precisa provisionar a publicação assinada e o estado de confiança junto ao supervisor. Os testes Qt usam uma instalação temporária e um processo de teste, sem iniciar o jogo.

Se o javac padrão já não suporta `-source 7`, indique `Java_JAVAC_EXECUTABLE` e `Java_JAR_EXECUTABLE` do JDK 8 na configuração CMake. Use um diretório de build novo para evitar reaproveitar chaves e opções de outras distribuições. Para login Microsoft e CurseForge, configure credenciais próprias em **Configurações → APIs** ou nas opções `Launcher_MSA_CLIENT_ID` e `Launcher_CURSEFORGE_API_KEY`. Não publique chaves em código, logs ou relatórios.

## Caminho de abertura

O [Prism](../../launcher/minecraft/MinecraftInstance.cpp) verifica a presença do executável local `snowac-container` e dos arquivos da instalação antes de preparar a instância. [SnowSession](../../launcher/minecraft/launch/SnowSession.cpp) repete essa conferência ao montar a chamada. O launcher interrompe a abertura quando encontra um item ausente ou um link simbólico. A interface não escolhe chaves, não cria o estado de confiança e não decide se uma assinatura é válida.

Após ler os metadados da instância, o [passo de verificação do Java](../../launcher/snowac/JavaPreflight.cpp) chama `snowac-container --prism-preflight-v1 <caminho-do-java>`. O supervisor confere a publicação e os arquivos do runtime sem executar o Java selecionado. O Prism usa a versão e a arquitetura devolvidas na conferência de compatibilidade da instância. Uma recusa, resposta inválida, troca de caminho, interrupção ou espera superior a 90 segundos interrompe a abertura. O teste manual do Java nas preferências é uma operação separada.

Nessa etapa, a saída 65 indica um problema com o JDK selecionado, 78 indica recusa da publicação ou do ambiente, 1 indica falha operacional e 130 indica interrupção. O launcher só aceita metadados com saída normal e código 0. Ele usa mensagens locais e omite os detalhes enviados pelo processo em caso de falha.

[LauncherPartLaunch](../../launcher/minecraft/launch/LauncherPartLaunch.cpp) usa exclusivamente `snowac-container --prism-jni-verified-v1` no Linux. O supervisor valida a publicação, prepara o ambiente e libera a JVM do jogo. Uma recusa encerra a tentativa. O script de lançamento e os comandos de controle seguem pela entrada padrão. Tokens Microsoft ficam no launcher. A validação da publicação não concede acesso competitivo.

O [build integrado](../../cmake/SnowAC.cmake) compila o supervisor com `--features prism-only` para aceitar somente os protocolos de verificação e abertura do Prism. Ele gera `snowac-container`, `snowac-jni` e `snowac-window` ao lado do Prism. Atualize a publicação completa. O supervisor usa o Java da instância, com as bibliotecas em `/jdk/lib` e os nativos de jogo em `/natives` dentro do container. O auxiliar de janela atua apenas no display privado. Ele acompanha mudanças de janela, foco e cursor e solicita a captura depois de estabilizar o tamanho.

## Mods e limites

- O botão **Baixar mods** permite instalar mods do Modrinth e CurseForge. O índice de mods permanece ativo mesmo quando os metadados opcionais de outros recursos estão desativados. A instalação pelo catálogo registra o provedor, projeto, versão e hash em um comprovante local fora da instância. Na abertura, o launcher confere o índice Packwiz e o arquivo. O supervisor confere o SHA-256 da cópia de sessão e monta as pastas de mods em leitura. Arquivos desativados ficam fora da sessão.
- Pacotes Modrinth e CurseForge precisam fornecer downloads de mods verificáveis pelos catálogos. Arquivos locais, JARs alterados ou mods sem comprovante precisam ser desativados ou reinstalados pelo catálogo. Mods que proíbem download por launchers de terceiros não podem ser adicionados manualmente. Comandos externos, agentes JVM e alterações diretas no JAR do jogo são incompatíveis com este perfil.
- O supervisor exige que os componentes, os mods e as opções da JVM correspondam ao perfil aprovado. Um comprovante de download, por si só, não autoriza o uso de um mod. Desative arquivos ou opções incompatíveis e selecione uma combinação coberta pela publicação.
- **Pacotes adicionais de recursos e shaders ficam indisponíveis.** Durante a sessão, o jogo vê as pastas `resourcepacks/` e `shaderpacks/` vazias e em modo de leitura. Os arquivos existentes permanecem na instância. O cache de transformações do Fabric é temporário.
- O isolamento é parcial. O socket PulseAudio dá acesso ao servidor de som local, inclusive a funções de captura se a política do servidor permitir. O processo compartilha o UID do usuário. Os comprovantes e metadados locais são editáveis. A assinatura não atesta a integridade do computador nem autoriza partidas competitivas.
