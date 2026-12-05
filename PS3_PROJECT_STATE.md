# Estado compartilhado do port PS3

**04/12/2026 · Windows x64 · Fight Night Round 4 BLUS30285, mídia 01.00**

| Frente | Estado verificável | Onde retomar |
| --- | --- | --- |
| DevKit | M0 aceito. Oito especialistas Sol/`high`, seis skills, GhidraMCP com ELF sintético e retomada verificada por delegação real. | [Validação do M0](specs/003-devkit-foundation/validation.md) |
| Protótipo jogável | **20%**, P01–P04 aceitos. O próximo critério é P05, serviços necessários à inicialização. | [Critérios do jogo](specs/002-playable-prototype/tasks.md) |
| PPU e serviços | O último prefixo nativo compilou 85 intervalos. Na execução real, atravessou TLS, lwmutex, consulta de identidade, memória, relógio e um par atômico. Ambos os presets pararam em `cellSysmoduleLoadModule` para NETCTL, saída 2. | [Validação do prefixo](specs/002-playable-prototype/validation.md) |
| SPU | 11 de 13 imagens únicas produziram objetos nativos. Uma falhou na montagem dos segmentos executáveis e outra tem 20 palavras ainda sem classificação segura. O registro e a execução dos workloads continuam pendentes. | [Auditoria do candidato](docs/ps3recomp-audit.md) |
| Apresentação | Boot completo, frame original, menus, áudio e luta aguardam evidência. O aceite final exige três lutas de exibição contra CPU, com XInput, resultado e retorno ao menu. | [Roadmap](docs/roadmap.md) |

**Último build do port.** O registro em `bfd797a` documenta 13 testes CTest em cada preset, preflight x64 com dados reais e 25 testes Python. A mídia preparada, os binários e os resultados de ambas as configurações ficam em `local/`. [Ambiente e comandos](docs/development-environment.md)

**Decisões em vigor.** C++20 no host, tradução PPU/SPU antecipada, Python via Poetry para automação e um backend gráfico inicial D3D12. O candidato está fixado em `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`. [Arquitetura](docs/architecture.md) · [Decisões](docs/decisions.md)

**Dependência aberta no port.** P05, contrato dos serviços NETCTL alcançados no trace inicial. A análise deve identificar os efeitos necessários antes de aceitar o carregamento do módulo. A validação dos serviços e o novo trace são evidências distintas.
