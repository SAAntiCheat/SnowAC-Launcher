# SnowAC Launcher no Linux

O [alvo Qt 6 deste fork](../../launcher/snowac) inicia o executável Rust `snowac-container` ao lado de `snowac`. O perfil gerenciado abre o Minecraft Java 1.21.11 para um jogador, com mundos persistentes e sem limite de demonstração. Use uma instalação própria do jogo. O launcher não fornece o cliente, uma licença ou acesso a servidores.

## Primeira partida

1. Clique na conta no rodapé da barra lateral e selecione **+ Offline**. Use de 3 a 16 letras ASCII, números ou sublinhados. Em **Escolher skin**, selecione uma skin PNG com proporção 64 × 64 ou 64 × 32 para exibir o rosto no launcher. A troca do avatar afeta a interface local.
2. Use o **+** da barra lateral ou Ctrl+N para criar uma instância. Escolha nome, ícone, Fabric Loader 0.20.1 ou 0.19.5, memória entre 1 e 8 GiB, renderização e tela cheia. A versão de Minecraft é a mesma nos dois perfis Fabric. O ícone de lápis edita a instância.
3. Em **Opções**, escolha a aparência global. Há uma paisagem em blocos, montanhas, azul escuro, imagem local e transparência. No último modo aparece o que estiver atrás da janela, inclusive outras janelas. O desfoque do desktop depende do compositor. O launcher pode rodar em Wayland nativo com `QT_QPA_PLATFORM=wayland`. O jogo usa um Xwayland próprio.
4. Clique em **Verificar ambiente**. A JVM confere namespaces, permissões e recursos. É preciso iniciar o jogo para testar a parte gráfica.
5. Clique em **Jogar**. A janela de logs aparece antes da JVM. Acesse **Logs** para reabri-la e **Salvar log** para exportar as últimas 2.500 linhas. O console é limpo a cada abertura. Erros de Realms e autenticação são esperados com a rede isolada.
6. Crie ou abra um mundo no jogo. Use o menu do Minecraft para sair ou **Encerrar** no launcher e aguarde o salvamento. A aba **Mundos** lista os diretórios com `level.dat` e permite abrir a pasta. Cada instância tem seus mundos e mods. As contas que usam a mesma instância compartilham esses dados.

### Câmera e ponteiro no Wayland

A opção **Iniciar em tela cheia** controla a janela externa do Xwayland. F11 alterna o modo do Minecraft dentro dela. Ao redimensionar, restaurar a janela ou voltar do inventário, o módulo de janela do Container recupera a captura solicitada pelo jogo. Durante a partida o cursor fica oculto e o mouse gira a câmera. O inventário e o menu de pausa liberam a seta. Se houver uma partida pausada após perder o foco, volte ao jogo pelo menu.

Após atualizar o código do Container, recompile o alvo `snowac` e inicie outra partida. A janela **Logs** mostra as dimensões do jogo e o pedido de retomada da captura. Para a validação manual, alterne janela e tela cheia e confira a rotação da câmera nas duas direções, inclusive depois de fechar o inventário.

O diretório de dados padrão é `$XDG_DATA_HOME/SnowAC` ou `~/.local/share/SnowAC`. O arquivo `launcher.ini` guarda as contas, a aparência e as instâncias. Cada pasta de instância contém `saves/`, `mods/` e `downloads.ini`. Excluir uma instância arquiva a pasta com sufixo `.archived-…`. Mantenha cópias dos mundos importantes antes de trocar os mods. O jogo pode escrever nos mundos. Configurações internas, dados temporários do Fabric e logs internos do jogo são descartados ao sair.

## Mods e versões

Abra **Mods** ou Ctrl+F. A lista inicial vem do catálogo. Pesquise um nome ou cole a URL de um projeto, por exemplo `https://modrinth.com/mod/lithium`. Selecione a versão estável e clique em **Instalar**. O launcher baixa as dependências obrigatórias declaradas e disponíveis na mesma fonte. Use **Mais resultados** para paginar, dê dois cliques em um instalado para procurar outras versões ou use **Atualizar instalados** para consultar o catálogo de origem. **Exportar lista** salva um inventário JSON sem distribuir os arquivos.

A busca utiliza [Modrinth](https://docs.modrinth.com/api/) e [CurseForge](https://docs.curseforge.com/rest-api/). Para CurseForge, defina `CURSEFORGE_API_KEY` no ambiente do launcher com uma chave autorizada. Projetos sem download liberado ou sem arquivo estável compatível ficam indisponíveis. O filtro é Fabric para Minecraft 1.21.11. Mods que exigem Forge, outra versão ou acesso à rede podem não funcionar. O resolvedor usa os metadados do catálogo e não testa combinações de mods nem resolve todos os conflitos entre versões. Uma falha pode deixar dependências já instaladas.

A instalação confere o hash do provedor, calcula SHA-256 e grava o comprovante por origem em `$XDG_CONFIG_HOME/SnowAC/catalog.ini` ou `~/.config/SnowAC/catalog.ini`. A migração aceita os quatro arquivos originais com referências fixadas na build anterior. O launcher recusa downloads sem comprovante, links simbólicos, arquivos extras, alterações de conteúdo e dependências ausentes. Remova arquivos estranhos de `mods/` e reinstale pelo catálogo se necessário. O Rust mede novamente o conjunto transmitido pelo launcher antes de montar as cópias privadas em leitura.

A proteção é parcial. A verificação local presume confiança no próprio launcher, no host e na configuração do usuário. Ela não certifica a segurança do código de terceiros. Não há supervisão competitiva, Checker ou confirmação da Bridge nesta execução.

## Vincular perfis de provedores

| Provedor | Configuração do aplicativo |
| --- | --- |
| Microsoft | `SNOWAC_MS_CLIENT_ID` autorizado para Minecraft e fluxo por dispositivo. Autorize o código no navegador. O fluxo consulta Xbox, XSTS e o perfil Minecraft. |
| Ely.by | `SNOWAC_ELY_CLIENT_ID` e `SNOWAC_ELY_SECRET` com retorno registrado em `http://127.0.0.1:42786/ely` e escopo `account_info`. |

O launcher conserva o nome, UUID do provedor e avatar disponível após a vinculação. Os tokens ficam apenas em memória durante a consulta. O jogo recebe o nome e um UUID offline derivado desse nome. A sessão continua local, sem áudio ou rede. Não inclua chaves na distribuição. As duas vinculações precisam de validação com aplicativos cadastrados.

## Compilar o perfil

Requer Linux x86_64 com layout de bibliotecas do Arch, Qt 6.5+ com Widgets, Network e Test, CMake 3.25+, Ninja, C++20, Cargo, JDK 21, unshare, Bubblewrap, namespaces de usuário, Wayland e Xwayland. Mantenha o fork junto do SnowAC-Container com as mudanças de perfil local sobre a revisão `3ae55ee`. O arquivo `../SnowAC-Project/logo.png` fornece a identidade do projeto. O laboratório compila o módulo de janela a partir da árvore de fontes. Mantenha os clones disponíveis.

Execute no SnowAC-Launcher com o cache e o JDK configurados.

```sh
cmake -S . -B build-snow -G Ninja -DSNOWAC_PROFILE=ON -DCMAKE_BUILD_TYPE=Release \
    -DSNOWAC_JDK21="$SNOWAC_JAVA_HOME" -DSNOWAC_CACHE="$SNOWAC_CACHE"
cmake --build build-snow -j 3
ctest --test-dir build-snow --output-on-failure
./build-snow/snowac
```

As variáveis de ambiente `SNOWAC_JAVA_HOME` e `SNOWAC_CACHE` prevalecem em execução. Sem configuração, a busca usa `/usr/lib/jvm/java-21-openjdk` e o cache Prism nativo ou Flatpak. O cache precisa conter os 70 JARs do perfil escolhido, índice 29 e respectivos objetos. É possível preparar uma cópia a partir de um cache completo do Fabric Loom. O utilitário busca bibliotecas Fabric ausentes no Maven oficial e valida os arquivos antes de concluir.

```sh
python3 launcher/snowac/prepare_loom.py "${GRADLE_USER_HOME:-$HOME/.gradle}/caches" "$HOME/.cache/snowac-1.21.11"
SNOWAC_CACHE="$HOME/.cache/snowac-1.21.11" ./build-snow/snowac
```

A opção `-DSNOWAC_PROFILE=OFF` mantém disponível a build herdada do Prism. O alvo SnowAC tem um fluxo próprio de perfis e não importa comandos de instâncias Prism.

## Reproduzir os testes de integração

O CTest padrão usa Qt sem tela. Para incluir rede e uma partida real, execute numa sessão Wayland como usuário comum.

```sh
SNOW_LIVE=1 SNOW_GAME=1 SNOW_DEPS=1 ./build-snow/snow_tests -platform wayland
```

`SNOW_LIVE` ativa o diagnóstico, a pesquisa, o download, a exportação e a verificação de atualizações. `SNOW_GAME` abre o jogo com três mods e solicita o encerramento. `SNOW_DEPS` testa o Mod Menu. Para verificar uma migração antiga, passe em `SNOW_LEGACY_COPY` o caminho da instância com os quatro mods originais. O teste trabalha em uma cópia temporária.
