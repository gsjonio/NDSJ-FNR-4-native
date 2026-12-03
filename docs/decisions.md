# Decisões arquiteturais

## D001 — PS3, Windows x64, execução nativa

Data: 2026-12-03. Estado: adotada para o início.
Origem PS3 confirmada pelo usuário; Windows x64 é o alvo inicial assumido com base no ambiente atual.
Não trocar plataforma de origem sem decisão explícita. Camadas nativas de compatibilidade são aceitáveis; emulador como produto e interpretação/JIT de CPU convidada não atendem ao objetivo.

## D002 — escopo mínimo de jogo

Data: 2026-12-03. Estado: adotada.
O usuário pediu um port simples após apontar PORTHEON. MVP: uma luta de exibição offline contra CPU, com menus originais e um controle. Excluir launcher e recursos acessórios.
Consequência: reduz escopo do produto, mas não elimina dificuldades de PPU, SPU e RSX.

## D003 — avaliar ps3recomp antes de integrar

Data: 2026-12-03. Estado: proposta de experimento.
Não há compromisso com a biblioteca. Requer revisão fixa, licença, teste sintético e análise da cópia.
Divergências na documentação impedem assumir suporte apenas pelo README.

## D004 — SDD em Markdown

Data: 2026-12-03. Estado: adotada.
Constituição e quatro arquivos por incremento, mais registro de decisões.
Sem CLI, frameworks de processo ou geração de documentos desnecessários. Spec Kit é referência de método, não dependência instalada.

## D005 — repositório público sem dados do jogo

Data: 2026-12-03. Estado: adotada.
Publicar apenas contribuições originais, documentação e metadados revisados. Dados originais, traduções automáticas do jogo e dumps ficam locais.
MIT para contribuições originais do scaffold; dependências futuras retêm suas licenças e exigem avaliação antes da incorporação.

## D006 — revisão fixa para ensaio PPU

Data: 2026-12-03. Estado: adotada para o experimento.
Fixar ps3recomp em `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`. O conjunto PPU passou após compilação e execução no Windows x64. Manter o checkout sob `local/` e avaliar a integração após identificar as dependências reais do jogo.

A auditoria localizou interpretação SPU em `spu_channels.c`, inclusive um desvio independente de `SPU_INTERP_UNLIFTED`. A escolha do runtime requer demonstrar execução antecipada ou substituições equivalentes para os percursos usados pelo FNR4. Evidências e licenças na [auditoria](ps3recomp-audit.md).
