# SnowAC Launcher

Fork público de [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) mantido pela [SnowAnticheat](https://github.com/SnowAnticheat). Este projeto é independente, sem afiliação ou endosso do Prism Launcher, Mojang ou Microsoft.

**Perfil local Linux e Wayland.** O [guia de execução](docs/snowac/perfil-local.md) explica como iniciar o Minecraft Java 1.21.11 para um jogador no SnowAC-Container, manter mundos por instância e instalar mods Fabric a partir dos catálogos. A interface [Qt 6](launcher/snowac) usa o laboratório do Container e indica proteção parcial. A integração competitiva continua pendente.

## Por onde começar

- [Guia do launcher e arquitetura MVC](docs/snowac/README.md)
- [Orientações para agentes e colaboradores](AGENTS.md)
- [Documentação integral do SnowAC](https://github.com/SnowAnticheat/SnowAC-Project/blob/main/docs/Launcher-Client-e-Anticheat.md) e [mapa dos projetos](https://github.com/SnowAnticheat/SnowAC-Project) · acesso da equipe
- [Build do projeto base](https://prismlauncher.org/wiki/development/build-instructions) e [README original](README.upstream.md)

## Fluxo previsto

O jogador escolhe uma instância e solicita a abertura. O launcher coordena a preparação e exibe o estado informado pela supervisão local. A proteção deve começar antes da JVM e funcionar em servidores sem plugin. A admissão em uma fila integrada cabe ao servidor.

| Camada | Pontos de leitura no fork |
| --- | --- |
| Model | [Instâncias](launcher/InstanceList.cpp) e [configuração de Minecraft](launcher/minecraft/MinecraftInstance.cpp) |
| View | [Janela principal](launcher/ui/MainWindow.cpp) e [interfaces Qt](launcher/ui/) |
| Controller | [Abertura](launcher/LaunchController.cpp) e [tarefa de execução](launcher/launch/LaunchTask.cpp) |

Esses caminhos orientam a leitura do código herdado. A separação MVC rege as próximas mudanças do SnowAC.

## Licença e distribuição

O código do launcher segue [GPL-3.0-only](LICENSE). Logo e recursos relacionados do Prism seguem CC BY-SA 4.0. Consulte [avisos de terceiros](COPYING.md) e a [política de forks](README.upstream.md#forkingredistributingcustom-builds-policy). Antes de distribuir uma build própria, revisar identidade visual, credenciais de serviços, avisos de alteração e disponibilização do código-fonte correspondente.
