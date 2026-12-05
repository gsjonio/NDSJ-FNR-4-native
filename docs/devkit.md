# Usar o DevKit PS3

Abra a raiz do checkout em uma sessão nova do Codex. O ponto de retomada é [PS3_PROJECT_STATE.md](../PS3_PROJECT_STATE.md). Ali ficam a última evidência, o critério aberto e o bloqueio do port. O cliente Windows usado no ensaio foi `codex-cli 0.173.0-alpha.4.1`.

## Verificar o checkout

Use um checkout confiável no cliente. A configuração em `.codex/config.toml` se aplica ao projeto. Se o cliente não carregar essa camada, examine a confiança atribuída a este diretório nas configurações do Codex. A política da organização e as escolhas explícitas de sessão podem ter precedência. [Configuração do Codex](https://developers.openai.com/codex/config-basic)

Em uma máquina nova, prepare primeiro o ambiente Poetry e o checkout fixado do ps3recomp. O conjunto de scripts de análise do port usa o grupo principal. [Ambiente Windows](development-environment.md) · [Revisão do candidato](ps3recomp-audit.md)

```powershell
# For the local Poetry installation described in the environment guide
$env:Path = (Resolve-Path 'local/poetry-env/Scripts').Path + ';' + $env:Path
codex --version
poetry env info --path
poetry run python tools/verify_devkit.py
```

O verificador abre o cliente instalado, pede validação estrita de configuração, consulta o catálogo distribuído e compara os perfis, as skills da raiz e a configuração MCP reconhecida pelo cliente. Essa verificação ocorre localmente, sem consumir uma resposta de modelo. O ensaio de delegação abaixo verifica também a disponibilidade da conta.

## Distribuir uma tarefa

A configuração do checkout usa Astra com esforço `xhigh` como padrão da sessão principal e Sol com esforço `high` para os oito especialistas. Os arquivos TOML são a fonte desses valores. O verificador mostra a configuração de cada perfil, inclusive após uma mudança de modelo.

| Trabalho | Perfil do projeto | Skill de entrada |
| --- | --- | --- |
| Coordenar e integrar | Sessão principal | sdd |
| Especificar contrato e aceite | architect | sdd |
| Identificar estruturas e chamadas | reverse_engineer | ps3-reverse-engineering |
| Traduzir PPU/SPU | recompiler | ps3-recompilation |
| Analisar RSX e apresentação | graphics | ps3-rsx |
| Implementar serviços nativos | runtime | ps3-runtime |
| Compilar e diagnosticar | build_debug | native-build |
| Conferir um critério | qa_testing | sdd e a skill do domínio |
| Consolidar referências e evidências | documentation | sdd |

Use uma sessão normal na raiz para testar uma delegação pequena. O comando abaixo cria uma conversa com histórico e restringe o ensaio à leitura.

```powershell
codex -a never exec --sandbox read-only 'Use o perfil de projeto qa_testing em um filho com fork_turns=none. Peça que leia PS3_PROJECT_STATE.md, a skill sdd e as tarefas do incremento 002. Aguarde o parecer sobre percentual aceito do jogo, primeiro critério pendente e motivo da última parada real. Confira os três campos nas fontes públicas do checkout. Informe qualquer falha de delegação.'
```

Confira o nome do perfil e a resposta na thread filha. O ensaio aceita o parecer quando ele coincide com os documentos lidos. A sessão pai limita a concorrência a três especialistas e a profundidade a um nível. As atribuições e a devolução de evidências seguem [AGENTS.md](../AGENTS.md). O template de incremento mantém o mesmo fluxo nos próximos ports. [Template SDD](../specs/TEMPLATE.md) · [Subagentes](https://developers.openai.com/codex/subagents) · [Skills de projeto](https://developers.openai.com/codex/skills)

## Analisar um programa com GhidraMCP

O Ghidra roda localmente em modo headless. O Codex lança a ponte por stdio quando a sessão habilita a integração. Sete consultas de leitura cobrem identidade, funções, imports, instruções, pseudocódigo e referências. O servidor fica desativado por padrão para evitar abrir ou analisar um ELF nas sessões de build e documentação. [Modelo de permissões MCP](https://developers.openai.com/codex/mcp)

No checkout usado para o M0, as três distribuições já estão em `local/devkit/`. Para preparar outro Windows x64, use Python 3.11–3.13, obtenha os três ZIPs abaixo e confira o SHA-256 de cada arquivo com `Get-FileHash -Algorithm SHA256` antes de extrair.

| Distribuição e origem | SHA-256 do ZIP verificado | Extração |
| --- | --- | --- |
| [Ghidra 12.1.4 PUBLIC](https://github.com/NationalSecurityAgency/ghidra/releases/tag/Ghidra_12.1.4_build) | `ddac49f903da9d5bac833e5cc79395098b9c33cfd3279be5f31bd00387d2d4db` | `local/devkit/ghidra/` |
| [Temurin JDK 21.0.13.1+2, HotSpot Windows x64](https://github.com/adoptium/temurin21-binaries/releases/tag/jdk-21.0.13.1%2B2) | `bbebea1469996b276683c9299c227b294f85c847039c82633218186a4ad4fbf2` | `local/devkit/jdk/` |
| [GhidraMCP-release-2-0.zip](https://github.com/LaurieWired/GhidraMCP/releases/tag/2.0) | `ebf904fd6782e429e95a60a24fe0724b20c0acb2dedb304135a5281f6b5f2e72` | `local/devkit/extension/` |

Dentro do pacote GhidraMCP extraia também `ghidra_12.1.4_PUBLIC_20261010_GhidraMCP.zip` em `local/devkit/extension/`. O JAR resultante é usado diretamente pela JVM. Na raiz do checkout, com o Poetry no PATH, execute:

```powershell
$env:JAVA_HOME = (Resolve-Path 'local/devkit/jdk/jdk-21.0.13.1+2').Path
$env:GHIDRA_INSTALL_DIR = (Resolve-Path 'local/devkit/ghidra/ghidra_12.1.4_PUBLIC').Path
$env:GHIDRA_MCP_EXTENSION_JAR = (Resolve-Path 'local/devkit/extension/GhidraMCP/lib/GhidraMCP.jar').Path
poetry install --with ghidra
poetry run python tools/verify_ghidra.py
```

O teste gera um ELF PowerPC64 big-endian sintético com a ferramenta da revisão auditada, inicia a ponte e compara o hash calculado localmente com o devolvido por `get_program_info`. A imagem é temporária. Para iniciar uma sessão de investigação com o ELF preparado deste jogo, use o mesmo terminal:

```powershell
codex -c 'mcp_servers.ghidra.enabled=true'
```

Peça ao perfil `reverse_engineer` que confirme a identidade do programa antes de consultar uma função. Para apontar para outro ELF, substitua o argumento `--binary` da sessão. Por exemplo, para repetir o ensaio pelo próprio Codex com um alvo sintético persistido em pasta ignorada:

```powershell
poetry run python local/ps3recomp/tools/make_smoke_elf.py --out local/devkit/probe.elf
codex -c 'mcp_servers.ghidra.enabled=true' -c "mcp_servers.ghidra.args=['run','ghidra-mcp','--headless','--binary','local/devkit/probe.elf']"
```

Na sessão, solicite `get_program_info` e compare arquitetura, tamanho de ponteiro e SHA-256 com `Get-FileHash local/devkit/probe.elf`. A JVM abre a análise por processo. Para conservar uma base entre investigações do mesmo binário, a ponte aceita `--project` com um diretório privado sob `local/`. [Interface da revisão fixada](https://github.com/LaurieWired/GhidraMCP/tree/1e980252087b2479a21b9ca6d82d5829538651a7)

## Escolhas de ferramentas

| Referência | Decisão para o DevKit |
| --- | --- |
| [PS3Recomp](https://github.com/sp00nznet/ps3recomp/tree/e85647a33ce5f9391788f0e3f52ab395a7fe6a89) | Candidato MIT fixado. Helpers PPU e geração antecipada já usados no host. Cobertura SPU e RSX do jogo ainda exigem evidência. [Auditoria por componente](ps3recomp-audit.md) |
| [PS3 Recomp Agent Skill](https://github.com/DohmBoy64Bit/ps3-recomp-Agent-SKILL) | A referência para Cursor usa estado persistente e fases de investigação. As seis skills deste projeto foram escritas para o Codex. Nenhuma licença de reutilização foi identificada na raiz consultada. |
| [GhidraMCP](https://github.com/LaurieWired/GhidraMCP/releases/tag/2.0) | A revisão Apache-2.0 expõe Ghidra via MCP. O teste local verificou o modo headless no Windows. O escopo da evidência é identificação do ELF sintético. |
| [RPCS3](https://github.com/RPCS3/rpcs3) | Referência C++ para contratos PPU/SPU/RSX, com licença principal GPL-2.0. A consulta é documental. Uma comparação que execute o emulador exige autorização específica. |
| [PORTHEON](https://github.com/XAndromedaXR/PORTHEON) | A tabela de jogos e versões exemplifica como declarar a mídia compatível. O projeto informa GPLv2 ou posterior e descreve rotas PS4, PS5 e Xbox 360 para os títulos de luta. O M0 aproveita essa distinção na documentação. |

O conector GitHub existente permitiu ler o `AGENTS.md` público. Para diagnóstico no Windows, o trace do host e as ferramentas LLVM já produzem evidência de startup, arquitetura PE e símbolos PDB. O LLDB deste pacote requer `python311.dll` e falhou ao iniciar nesta máquina. O diagnóstico interativo via LLDB continua pendente. [Resultados do M0](../specs/003-devkit-foundation/validation.md)
