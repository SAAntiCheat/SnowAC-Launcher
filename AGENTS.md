# Instruções para o fork SAAC

## Navegação entre repositórios

Com acesso ao SAAC-Project, execute `python3 ../SAAC-Project/tools/agent.py where` nesta raiz. Confira se o destino é `SAAC-Laucher`. Use `route "assunto"` para localizar áreas relacionadas. Siga o [guia de navegação](https://github.com/SAAntiCheat/SAAC-Project/blob/main/docs/AGENTES.md) para registrar o escopo com `start`, confirmar cada entrada com `where --task ID` antes de editar e concluir com `verify ID`. Leia as instruções do destino após cada troca. Sem o projeto central, use este guia local e indique os limites da verificação.

## Orientações da área

- Leia [README](README.md), [guia de arquitetura](docs/saac/README.md) e [avisos de licença](COPYING.md). O remoto de trabalho é `SAAntiCheat/SAAC-Laucher`, branch `develop`. Preserve a grafia da URL e o histórico do Prism.
- Para tarefas de instância, comece em `launcher/minecraft/`. Para abertura, leia `launcher/LaunchController.cpp` e `launcher/launch/`. Para a interface, use `launcher/ui/`. Catálogo em `launcher/modplatform/modrinth/`.
- Separe Model, View e Controller nas mudanças do SAAC. Evite decisões de integridade ou de admissão em widgets. Não marque uma execução protegida com base no clique em Jogar.
- Este repositório é público. Preserve dados privados, chaves e material interno fora de commits, logs e relatórios públicos. Para mudanças entre áreas, consulte o [guia interno](https://github.com/SAAntiCheat/SAAC-Project/blob/main/AGENTS.md) se tiver acesso.
- Para documentação, confira links e `git diff --check`. Para alterações de código, siga o [guia de build](https://prismlauncher.org/wiki/development/build-instructions), execute os testes afetados e documente a interação verificada. Preserve os submódulos existentes.
- A [contribuição upstream](CONTRIBUTING.md) tem regras próprias. Não encaminhe automaticamente mudanças do SAAC ao Prism. Antes de publicar binários, revise marca, credenciais, licença e workflows herdados.
