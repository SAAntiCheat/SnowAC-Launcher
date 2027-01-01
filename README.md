# SnowAC Launcher

Fork público de [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) mantido pela [SnowAnticheat](https://github.com/SnowAnticheat). Este projeto é independente, sem afiliação ou endosso do Prism Launcher, Mojang ou Microsoft.

**Perfil offline para Linux x86_64 e Wayland.** Esta revisão usa Minecraft Java Edition 1.21.11, Fabric e Temurin 21. A sessão aceita apenas mods aprovados pela publicação assinada. Pacotes de recursos e shaders adicionais ficam indisponíveis. O [guia de execução](docs/snowac/perfil-local.md) explica a instalação, a configuração e os limites do isolamento.

## Por onde começar

- [Guia do launcher e arquitetura MVC](docs/snowac/README.md)
- [Orientações para agentes e colaboradores](AGENTS.md)
- [Documentação integral do SnowAC](https://github.com/SnowAnticheat/SnowAC-Project/blob/main/docs/Launcher-Client-e-Anticheat.md) e [mapa dos projetos](https://github.com/SnowAnticheat/SnowAC-Project) · acesso da equipe
- [Build do projeto base](https://prismlauncher.org/wiki/development/build-instructions) e [README original](README.upstream.md)

## Como funciona

O Prism gerencia a instância e pode baixar os arquivos do jogo. O supervisor local confere a publicação e o Java antes de iniciar a JVM sem rede. Uma recusa impede a abertura ou encerra a sessão em andamento. O isolamento é parcial e se limita à sessão do jogo. A verificação não atesta a integridade do computador nem concede acesso competitivo.

| Camada | Pontos de leitura no fork |
| --- | --- |
| Model | [Instâncias](launcher/InstanceList.cpp) e [configuração de Minecraft](launcher/minecraft/MinecraftInstance.cpp) |
| View | [Janela principal](launcher/ui/MainWindow.cpp) e [interfaces Qt](launcher/ui/) |
| Controller | [Abertura](launcher/LaunchController.cpp) e [tarefa de execução](launcher/launch/LaunchTask.cpp) |

Esses caminhos orientam a leitura do código herdado. A separação MVC rege as próximas mudanças do SnowAC.

## Licença e distribuição

O código do launcher segue [GPL-3.0-only](LICENSE). Logo e recursos relacionados do Prism seguem CC BY-SA 4.0. Consulte [avisos de terceiros](COPYING.md) e a [política de forks](README.upstream.md#forkingredistributingcustom-builds-policy). Antes de distribuir uma build própria, revisar identidade visual, credenciais de serviços, avisos de alteração e disponibilização do código-fonte correspondente.
