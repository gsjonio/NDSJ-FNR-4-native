# Critérios de entrega

Cada item vale cinco pontos percentuais e exige evidência em `validation.md`. Progresso atual de 20%, quatro critérios concluídos. Respeitar dependências técnicas e permitir integração entre subsistemas, sem antecipar aceite.

## E0 — base, 10%

- [x] P01 — identidade de mídia/ELF, revisão do candidato e licenças conferidas. Evidência em 001.
- [x] P02 — ambiente externo Poetry, toolchain nativa, runtime e ensaios PPU verificados. Evidência em 001.

## E1 — pipeline, 5%

- [x] P03 — preparação dos dados, manifesto e build integrado reproduzíveis; executável valida entradas reais e sintéticas sem executar o jogo. Oito testes CTest e 23 testes Python passaram; dados reais validados. Modo separado de trace executou prefixo PPU e parou no primeiro import.

## E2 — PPU, 15%

- [x] P04 — loader, memória/BSS, stack, TLS, TOC e ABI conferidos no percurso real. Contexto do prefixo de entrada validado com argumentos e TLS, nove testes CTest aprovados. Outras chamadas/threads seguem pendentes.
- [ ] P05 — serviços de sistema/arquivos necessários à inicialização funcionam com efeitos e erros verificados.
- [ ] P06 — entrada PPU executa até entrega aos subsistemas gráficos/SPU, com trace e sem sucesso fictício ou interpretação.

## E3 — SPU, 20%

- [ ] P07 — duas rejeições atuais resolvidas por evidência, com segmentos e código/dados conferidos.
- [ ] P08 — programas antecipados compilados, vinculados e registrados por identidade correta.
- [ ] P09 — DMA, canais e sincronização SPURS necessários passam nos testes sem interpretação.
- [ ] P10 — workloads da inicialização executam antecipadamente e produzem efeitos necessários.

## E4 — apresentação, 15%

- [ ] P11 — primeiro frame real apresentado pelo D3D12.
- [ ] P12 — shaders, texturas, formatos, render targets e sincronização necessários verificados.
- [ ] P13 — menu original estável com recursos carregados.

## E5 — entrada e áudio, 10%

- [ ] P14 — XInput navega nos menus, com sticks/gatilhos/botões e reconexão verificados.
- [ ] P15 — áudio real por WASAPI, com cadência e sincronização verificadas.

## E6 — luta, 15%

- [ ] P16 — arena, dois boxeadores e HUD carregam e iniciam a luta.
- [ ] P17 — jogador enfrenta CPU durante os rounds, com movimento, golpes, defesa, animações e regras preservados.
- [ ] P18 — luta termina, resultado é apresentado e há retorno ao menu.

## E7 — validação, 10%

- [ ] P19 — desempenho/estabilidade atendem ao orçamento da cadência original, com medições registradas.
- [ ] P20 — três ciclos completos e reconstrução limpa passam; execução/dependências documentadas, sem Python necessário para jogar.
