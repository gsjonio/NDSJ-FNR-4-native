# 003 — Fundação do DevKit PS3

**Objetivo do M0.** Abrir este checkout no Codex, distribuir uma tarefa delimitada entre especialistas e retomar a investigação a partir de evidências versionadas. O incremento 002 continua sendo a especificação do jogo. O trabalho deste marco termina na infraestrutura de desenvolvimento.

| ID | Requisito | Aceite observável |
| --- | --- | --- |
| D01 | Usar a configuração nativa do projeto e oito perfis com responsabilidades distintas | O cliente instalado carrega a configuração com o perfil do orquestrador, os nomes dos especialistas e limites de concorrência e profundidade. |
| D02 | Aplicar a seleção de modelos do usuário. Oito especialistas usam Sol com esforço alto. | Conferir os IDs e esforços da sessão principal e dos especialistas com o catálogo local e confrontar os perfis anunciados pelo cliente com o TOML. |
| D03 | Carregar instruções por tarefa | O Codex descobre as seis skills no checkout. Cada uma indica um fluxo executável, referências e como validar sua conclusão. |
| D04 | Delegar pelo mecanismo nativo | Uma tarefa de leitura atribuída a um especialista produz uma resposta que o orquestrador confronta com o estado versionado. Distinguir descoberta do perfil de execução do modelo. |
| D05 | Recuperar contexto sem a conversa anterior | Uma sessão nova encontra a orientação inicial, o estado, o bloqueio do port e o critério de aceite aplicável. |
| D06 | Integrar ferramentas necessárias com acesso mínimo | Verificar as cinco referências, configuração e operação das integrações disponíveis. Para dependências ausentes, identificar o pré-requisito, instalação e teste funcional pendente. |
| D07 | Tornar o fluxo reproduzível | README com ponto de entrada, template SDD, roadmap M0–M10 e relatório com comandos, resultados e limites. |

Reutilizar o cliente Codex, o Git, o ambiente externo Poetry e as ferramentas locais já verificadas. Reservar arquivos comerciais, bases de análise e logs brutos a `local/`. O M0 dispensa recompilar o jogo, alterar o runtime, distribuir bibliotecas de terceiros ou publicar no remoto.
