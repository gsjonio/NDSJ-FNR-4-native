# Estado compartilhado do port PS3

**05/12/2026 · Windows x64 · Fight Night Round 4 BLUS30285, mídia 01.00**

| Frente | Estado verificável | Onde retomar |
| --- | --- | --- |
| DevKit | M0 aceito. Oito especialistas Sol/`high`, seis skills, GhidraMCP com ELF sintético e retomada verificada por delegação real. | [Validação do M0](specs/003-devkit-foundation/validation.md) |
| Protótipo jogável | **20%**, P01–P04 aceitos. O próximo critério é P05, serviços necessários à inicialização. | [Fila de execução](specs/002-playable-prototype/plan.md) · [Critérios do jogo](specs/002-playable-prototype/tasks.md) |
| PPU e serviços | **256 intervalos** na série principal. Os dois presets retornaram de `sys_semaphore_create` (90) e pararam na mesma entrada PPU ausente, saída 2. A tentativa isolada de acrescentar o 257º preservou os artefatos. | [Comparação dos presets](local/startup-trace/history/p05-final-256-comparison.json) |
| Ensaio OPD | O lote isolado de **481 intervalos** ultrapassou a parada principal nos dois presets, executou 20 alvos estáticos adicionais e parou em um novo destino PPU sem tradução. O ensaio de 474 reproduziu a parada sequencial de 229. | [Tabela de inicializadores PPU](specs/002-playable-prototype/validation.md#tabela-de-inicializadores-ppu) |
| SPU | 12 de 13 imagens únicas já produziram objetos x64 em ensaios locais. O patch multi-segmento passou em 19 testes sintéticos. Uma imagem ainda tem 20 palavras sem classificação segura. Vínculo e execução dos workloads reais seguem pendentes. | [Patch e reprodução](docs/ps3recomp-audit.md#segmentos-executáveis-spu-não-contíguos) |
| Apresentação | Boot completo, frame original, menus, áudio e luta aguardam evidência. O aceite final exige três lutas de exibição contra CPU, com XInput, resultado e retorno ao menu. | [Roadmap](docs/roadmap.md) |

**Último build do port.** 16 testes CTest em cada preset, preflight x64 com dados reais e 25 testes Python. A mídia preparada, os binários e os resultados de ambas as configurações ficam em `local/`. [Ambiente e comandos](docs/development-environment.md)

**Decisões em vigor.** C++20 no host, tradução PPU/SPU antecipada, Python via Poetry para automação e um backend gráfico inicial D3D12. O candidato está fixado em `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`. [Arquitetura](docs/architecture.md) · [Decisões](docs/decisions.md)

**Dependência aberta no port.** A série principal chegou ao teto de 256. A próxima ampliação isolada parte do [trace de 481 intervalos](local/p05-opd-experiment/hybrid-256/startup/build/diagnostic/result.json): uma chamada interna do 73º inicializador ainda não foi traduzida. P05 continua aberta; nem boot completo nem jogo foram demonstrados.
