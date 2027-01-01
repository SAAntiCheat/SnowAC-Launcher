# SnowAC · Launcher, cliente e anticheat

Resumo público da arquitetura de produto. A [documentação integral](https://github.com/SnowAnticheat/SnowAC-Project/blob/main/docs/Launcher-Client-e-Anticheat.md) está no repositório privado da equipe. O GitHub pode exibir 404 para contas sem permissão.

## Perfil disponível

O [perfil local Linux](perfil-local.md) executa Minecraft Java Edition 1.21.11 offline com Fabric, Temurin 21 e mods aprovados. Os pacotes de recursos e shaders adicionais ficam fora da sessão. A conferência da publicação cobre os componentes selecionados para o jogo. A integridade do sistema operacional e a admissão em partidas competitivas ficam fora desse escopo.

## Primeiro ciclo de abertura

1. Selecionar conta e instância. Mostrar versões, dependências e alterações previstas. Preservar mundos e preferências.
2. Verificar a composição da instância e explicar se uma versão exige revisão, bloqueio ou reparo.
3. Pedir ao supervisor local a preparação da instância. O Prism resolve a versão, o loader e o caminho do Java selecionado. O supervisor confere o Java contra a publicação assinada e volta a validar os componentes ao iniciar a sessão. O suporte ao supervisor Windows continua pendente.
4. Mostrar o progresso no console. Se a publicação for recusada, orientar o jogador a atualizar ou reparar a instalação. A recusa também pode ocorrer durante uma sessão.
5. Ao encerrar, limpar o estado temporário. Uma execução seguinte precisa de nova confirmação.

## Decisões em MVC

O **Controller** recebe a intenção de jogar e encaminha os resultados da preparação ao **Model**. O Model mantém a instância selecionada, o progresso e as transições válidas. A **View** lê essa projeção para mostrar o estado, o motivo e as opções de reparo.

Uma resposta atrasada da instância anterior não pode ativar o indicador atual. A perda de continuidade deve aparecer como falha de cobertura. A indisponibilidade de um serviço remoto, por si só, não prova falha local nem infração de jogo.

O estado inicial permanece em preparação até que a instância seja confirmada. Se a supervisão local parar de responder, a interface precisa invalidar o estado antigo mesmo sem receber outra mensagem. Não reaproveitar a confirmação ao reiniciar o serviço.

## Contribuição

A referência de versão do protocolo de estado está em [contracts.lock.json](contracts.lock.json). A compilação Linux deste perfil requer os checkouts correspondentes do Container e do Checker. A publicação local tem um ciclo de validação próprio. Para o planejamento interno, consulte o [mapa de integração](https://github.com/SnowAnticheat/SnowAC-Project/blob/main/docs/MVC.md).

[Voltar ao README](../../README.md)
