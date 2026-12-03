# 001 — Viabilidade do port mínimo de PS3

Status: em preparação. Não há análise binária realizada.

## Problema

Determinar se há um caminho verificável de uma cópia específica de Fight Night Round 4 PS3 para execução nativa mínima em Windows x64.

## Escopo

Identidade da cópia, pré-requisitos locais, avaliação de uma ferramenta candidata, inventário de dependências e plano do menor experimento real.

Não objetivos: implementar o jogo completo, oferecer launcher, prometer FPS, criar suporte genérico a PS3 ou trocar para Xbox 360.

## Requisitos e aceite

| ID | Requisito | Aceite observável |
| --- | --- | --- |
| F001 | Identificar a cópia | Title ID, região, atualização, formatos e SHA-256 registrados localmente; desconhecidos explícitos |
| F002 | Preservar material local | Originais intactos; staged tree sem dados ou derivados do jogo |
| F003 | Verificar ferramentas | Revisão e licença registradas; teste sintético reproduzível com saída real |
| F004 | Inventariar dependências | Imports e programas observados classificados por evidência e criticidade |
| F005 | Investigar execução nativa | Caminhos PPU/SPU avaliados para ausência de interpretação/JIT necessária ao MVP |
| F006 | Decidir o próximo passo | Matriz de lacunas e decisão prosseguir/condicionado/bloqueado com justificativa |
| F007 | Manter escopo pequeno | Experimento seguinte contribui para boot/menu/luta e não introduz recursos acessórios |

## Cenários

- Dada somente uma ISO não examinada, o relatório mantém identidade e viabilidade como desconhecidas.
- Dado um executável ainda não utilizável, a análise dependente fica bloqueada com pré-requisito claro.
- Dado um teste sintético passando, F003 pode avançar; F004 e a compatibilidade do jogo continuam pendentes.
- Dada uma dependência obrigatória de interpretação/JIT de PPU/SPU, F005 falha até existir alternativa nativa verificada.
- Dado o inventário, lacunas críticas devem ter experimento e impacto antes de declarar avanço.

## Entrada necessária

Caminho local da cópia fornecida pelo usuário. Não enviar ISO para o GitHub ou para a conversa.
