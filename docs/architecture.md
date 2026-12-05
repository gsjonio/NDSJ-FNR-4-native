# Arquitetura do port

Estado em 04/12/2026: pipeline e prefixo PPU nativo implementados. Boot completo, SPU integrado, apresentação, áudio, entrada e luta pendentes. Alvo inicial: Windows x64, BLUS30285/01.00.

## Caminho mínimo

1. Dados fornecidos pelo usuário ficam locais, identificados por versão e hashes.
2. Ferramentas de análise identificam executáveis, funções, imports e programas auxiliares.
3. Código PPU/SPU necessário é traduzido antecipadamente e compilado para o host.
4. Um único executável integra runtime e serviços necessários, usando os assets locais.
5. Menus e lógica vêm do jogo original. A interface adicional limita-se à configuração mínima de caminho e mensagens de erro.

O pipeline atual possui `prepare_game.py` (dados/manifesto), `generate_startup.py` (tradução delimitada) e `build_port.py` (CMake/Ninja, testes e validação real). Os modos de `fnr4.exe` são `--validate-only` e `--trace-startup`; ainda não há execução jogável. Fontes geradas e resultados ficam em `local/`. [Comandos do host](development-environment.md#compilar-e-executar-o-prefixo-nativo).

## Componentes implementados

| Componente | Responsabilidade e limite |
| --- | --- |
| `game_inputs` | Parsing SFO/ELF, segmentos, entrada e TLS; entradas reais e malformações sintéticas verificadas |
| `guest_memory` | Reserva do espaço, carga, BSS, TLS/stack e regiões dinâmicas; não garante vida de spans durante liberação concorrente |
| `process_context` | Argumentos big-endian, stack/TOC, TLS e consulta de ID de 64 bits; ABI verificada somente no percurso inicial |
| `lightweight_mutex` | Criação, lock/trylock/unlock/destroy, recursão e espera FIFO com timeout; contenção por prioridade para explicitamente |
| `user_memory` | Páginas host reais, lacunas reutilizáveis e decommit; consulta/alocação alcançadas no prefixo, liberação testada sinteticamente |
| `ppu_memory` | Acessos serializados e reservas por contexto, com invalidação por escrita na linha; SPU/DMA/threads convidados ainda ausentes |
| `monotonic_time` | Microsegundos e ticks PPU da mesma origem; conversão conferida contra oráculo de 128 bits, pacing do jogo ainda sem validação |
| `offline_network_control` | Carga e inicialização de NETCTL por processo. Consulta do estado desconectado em memória convidada. |
| `offline_network` | Carga de NET, referência a NETCTL, validação do pool convidado e posse de Winsock 2.2. Operações de socket, DNS e rotas permanecem pendentes. |
| `startup` | Identidade ELF, ponte de serviços e dispatch de funções já compiladas; falha explícita nas lacunas |

O orçamento inicial de memória é uma política de compatibilidade do candidato, sem afirmar medição equivalente neste jogo no console. A coerência serializada favorece correção do diagnóstico; otimizações exigem medição e preservação dos testes. Imports/syscalls invalidam reservas antes de seus efeitos diretos.

## Fronteiras

| Parte | Responsabilidade | Verificação necessária |
| --- | --- | --- |
| Análise local | Metadados, hashes, inventário e descobertas | Confirmar formato real; preservar originais |
| Código recompilado | Executar lógica PPU/SPU de forma nativa | Funções indiretas, ABI/TOC, VMX, endianness, ponto flutuante |
| Memória e sistema | Alocações, threads, eventos, relógio, arquivos e serviços de módulos | Semântica observável, sincronização e erros reais |
| SPU | Código traduzido ou substituição nativa equivalente | Imagens, overlays, DMA, mailboxes, SPURS e invariantes |
| Gráficos | Consumir comandos/estado RSX e apresentar frames | Shaders, formatos, texturas e sincronização realmente usados |
| Áudio/input | Áudio do jogo e um controle | Latência, canais, sticks/gatilhos e velocidade correta |
| Dados locais | Assets e arquivos pessoais necessários | Sem uploads ou downloads automáticos |

Essas linhas são problemas a verificar, não provas de que todos esses recursos foram encontrados no jogo.

## Escolhas provisórias

- C/C++ como padrão dos componentes do port, conforme o runtime avaliado. Python para automações necessárias de desenvolvimento, executadas com Poetry em ambiente externo ao checkout. Fundamentação nas decisões D007 e D009.
- CMake/Ninja, C17/C++20 e clang-cl 22.1.8 integrados ao host.
- Reutilizar componentes verificados do ps3recomp na revisão auditada. A biblioteca completa experimental contém interpretação SPU e não é vinculada ao host atual.
- D3D12, WASAPI e XInput definidos no incremento ativo, ainda pendentes de integração/validação.
- Nenhuma decisão de dependência até registrar revisão, licença e teste reproduzível.

## Critério de execução nativa

Auditar os caminhos utilizados de PPU e SPU: não depender de interpretação ou recompilação dinâmica de CPU convidada. Seleção de funções previamente compiladas e implementações de APIs do console não são, por si, interpretação de instruções. Compilação de shaders para o driver deve ser documentada separadamente.

Não esconder lacunas com stubs que retornam sucesso. Um stub só pode permitir investigar outro subsistema se for explícito e não entrar na evidência de conclusão da funcionalidade substituída.

## Validação

Teste sintético valida ferramenta. Função real valida uma parte da tradução. Boot valida uma etapa de inicialização. Menu valida uma parte de apresentação/input. Só uma luta real concluída valida o percurso do MVP.

Comparar com comportamento original observado em hardware quando possível. Uso de emulador como instrumento exige decisão específica do usuário; nunca será dependência de execução do produto.
