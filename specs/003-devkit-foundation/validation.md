# Validação do M0

**Aceito em 04/12/2026.** Windows x64, Codex CLI `0.173.0-alpha.4.1`, CPython 3.13.17 e Poetry 2.2.1 em ambiente dedicado fora do checkout. Os 25 testes Python passaram e `poetry check --lock` confirmou a resolução. O build do port continua registrado no [incremento 002](../002-playable-prototype/validation.md).

| Critério | Evidência |
| --- | --- |
| D01 | `codex app-server --strict-config --print-startup-config` aceitou a configuração. Uma consulta `config/read` no app-server confirmou três especialistas simultâneos, profundidade 1 e Fast Mode desabilitado. |
| D02 | O catálogo distribuído reconheceu `gpt-6.2-astra`/`xhigh` e `gpt-6.2-sol`/`high`. A sessão local nova confirmou Astra/`xhigh` no orquestrador. Após a mudança do usuário, `poetry run python tools/verify_devkit.py` confirmou os oito especialistas Sol/`high` anunciados pelo cliente. Um ensaio com anúncio alterado para `xhigh` confirmou que o verificador rejeita a divergência. |
| D03 | O mesmo comando encontrou as seis skills no caminho de projeto. O filho de QA leu a skill `sdd` no ensaio de retomada. |
| D04 | Uma sessão nova com histórico, em sandbox somente leitura, criou um filho `qa_testing` de profundidade 1. A consulta ao histórico da thread filha confirmou o perfil, a resposta e o término do turno. A revisão independente pelo perfil `qa_testing` nesta sessão também devolveu evidências e apontou a divergência de modelos no guia. |
| D05 | Sem herdar a conversa do orquestrador, o filho recuperou dos arquivos 20%, P05 pendente e a parada em `cellSysmoduleLoadModule` para NETCTL. Os três campos coincidiram com o estado e o incremento 002. |
| D06 | `poetry run python tools/verify_ghidra.py` abriu um ELF sintético em Ghidra e confirmou identidade por SHA-256, PowerPC big-endian e ponteiro de 64 bits. No app-server, `mcpServerStatus/list` expôs exatamente as sete consultas permitidas e `mcpServer/tool/call` executou `get_program_info` com a mesma imagem. O conector GitHub leu um arquivo público do projeto. O LLVM identificou o PE como AMD64 e encontrou informações de depuração e símbolos no PDB do build existente. |
| D07 | [Guia do DevKit](../../docs/devkit.md), [estado compartilhado](../../PS3_PROJECT_STATE.md), [template SDD](../TEMPLATE.md) e [roadmap](../../docs/roadmap.md) estão ligados pelo README. Os comandos de descoberta, delegação e validação MCP são reproduzíveis pelo guia. |

As primeiras tentativas de delegação do M0 encontraram limite de uso. O ensaio de CLI com `--ephemeral` também falhou ao localizar o registro pai para iniciar o filho. O teste aceito foi repetido em sessão com histórico e conferido pela resposta armazenada na thread filha. A validação de modelos dos outros perfis foi feita no catálogo e no anúncio do cliente.

GhidraMCP foi testado com Ghidra 12.1.4, Temurin JDK 21.0.13.1+2, PyGhidra 3.1.0 e JPype 1.5.2. O par Python acompanha a distribuição Ghidra e resolveu os erros de inicialização de propriedades observados com PyGhidra 3.2.0 e JPype 1.8.1. A análise MCP do ELF comercial e o debug interativo via LLDB permanecem pendentes. O LLDB local falha por falta de `python311.dll`. [Instalação, revisões e referências](../../docs/devkit.md)

Os logs dos ensaios ficam em `local/devkit/`. O resultado do DevKit se aplica à infraestrutura. O protótipo jogável segue em **20%**, com P05 em aberto.
