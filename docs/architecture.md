# Desenho técnico inicial

Status: hipótese de arquitetura, anterior à análise da cópia. Alvo inicial: Windows x64.

## Caminho mínimo

1. Dados fornecidos pelo usuário ficam locais, identificados por versão e hashes.
2. Ferramentas de análise identificam executáveis, funções, imports e programas auxiliares.
3. Código PPU/SPU necessário é traduzido antecipadamente e compilado para o host.
4. Um único executável integra runtime e serviços necessários, usando os assets locais.
5. Menus e lógica vêm do jogo original. A interface adicional limita-se à configuração mínima de caminho e mensagens de erro.

Não há pipeline implementado ainda. Não há comando de build do jogo disponível nesta versão.

## Fronteiras

| Parte | Responsabilidade | Verificação necessária |
| --- | --- | --- |
| Análise local | Metadados, hashes, inventário e descobertas | Confirmar formato real; preservar originais |
| Código recompilado | Executar lógica PPU/SPU de forma nativa | Funções indiretas, ABI/TOC, VMX, endianness, ponto flutuante |
| Memória e sistema | Alocações, threads, eventos, relógio e arquivos | Semântica observável, sincronização e erros reais |
| SPU | Código traduzido ou substituição nativa equivalente | Imagens, overlays, DMA, mailboxes, SPURS e invariantes |
| Gráficos | Consumir comandos/estado RSX e apresentar frames | Shaders, formatos, texturas e sincronização realmente usados |
| Áudio/input | Áudio do jogo e um controle | Latência, canais, sticks/gatilhos e velocidade correta |
| Dados locais | Assets e arquivos pessoais necessários | Sem uploads ou downloads automáticos |

Essas linhas são problemas a verificar, não provas de que todos esses recursos foram encontrados no jogo.

## Escolhas provisórias

- C/C++ como padrão dos componentes do port, conforme o runtime avaliado. Python para automações necessárias de desenvolvimento, executadas com Poetry em ambiente externo ao checkout. Fundamentação nas decisões D007 e D009.
- CMake/Ninja se confirmados no candidato; não criar camada própria de build.
- Avaliar ps3recomp antes de desenvolver componentes equivalentes.
- Um único backend gráfico escolhido por evidência no Windows. Não implementar Vulkan e D3D12 simultaneamente.
- Nenhuma decisão de dependência até registrar revisão, licença e teste reproduzível.

## Critério de execução nativa

Auditar os caminhos utilizados de PPU e SPU: não depender de interpretação ou recompilação dinâmica de CPU convidada. Seleção de funções previamente compiladas e implementações de APIs do console não são, por si, interpretação de instruções. Compilação de shaders para o driver deve ser documentada separadamente.

Não esconder lacunas com stubs que retornam sucesso. Um stub só pode permitir investigar outro subsistema se for explícito e não entrar na evidência de conclusão da funcionalidade substituída.

## Validação

Teste sintético valida ferramenta. Função real valida uma parte da tradução. Boot valida uma etapa de inicialização. Menu valida uma parte de apresentação/input. Só uma luta real concluída valida o percurso do MVP.

Comparar com comportamento original observado em hardware quando possível. Uso de emulador como instrumento exige decisão específica do usuário; nunca será dependência de execução do produto.
