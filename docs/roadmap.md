# Roadmap mínimo

A mídia e o ELF foram analisados, e uma função real foi executada isoladamente no Windows x64. A avaliação de cobertura do MVP continua em andamento. Cada marco tem aceite próprio.

| Marco | Resultado | Critério para avançar |
| --- | --- | --- |
| M0 — preparação | Prompt, SDD e repositório público | Arquivos revisados e publicação confirmada |
| M1 — viabilidade | Identidade da cópia, auditoria do candidato e matriz de lacunas | Revisão fixa, teste sintético separado e decisão fundamentada |
| M2 — função real | Pequeno trecho do jogo recompilado localmente | Entradas/saídas e efeitos verificados; nenhum fallback de CPU |
| M3 — inicialização | Percurso de boot real instrumentado | Imports necessários tratados; bloqueios explícitos |
| M4 — menu | Menu original renderizado e operável | Controle navega e alcança configuração da luta |
| M5 — luta mínima | Exibição offline contra CPU | Início, rounds, fim e retorno ao menu; imagem, áudio e input corretos |
| M6 — repetibilidade | Execução simples e documentada | Três lutas completas, versão/hardware/dependências e falhas registradas |

Resolução e velocidade originais são a referência inicial; devem ser medidas, não presumidas. Não se garante carreira, demais modos ou jogo completo a partir do MVP.

Se um bloqueio impedir avanço, registrar subsistema, evidência e menor experimento seguinte. Não rebatizar um teste sintético como port nem mudar para Xbox 360 silenciosamente.
