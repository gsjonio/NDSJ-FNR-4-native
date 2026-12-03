# Pesquisa de ports nativos

Consulta: **03/12/2026**. Fontes primárias abertas: repositórios e documentação dos próprios projetos. Não foram compilados nem executados nesta pesquisa. Alegações dos autores não são validação independente.

## O que os projetos fazem

| Referência | O que a fonte descreve | Aplicação ao nosso projeto |
| --- | --- | --- |
| [N64Recomp](https://github.com/N64Recomp/N64Recomp) | Tradução de binários e metadados em funções C, integrada a runtime | Referência do método; ferramenta de outra arquitetura |
| [Zelda64Recomp](https://github.com/Zelda64Recomp/Zelda64Recomp) | Port por recompilação estática; o usuário fornece uma versão específica do jogo | Identificar precisamente a versão e separar dados locais |
| [XenonRecomp](https://github.com/hedge-dev/XenonRecomp) | Converte código de Xbox 360 para C++; declara que não fornece runtime | Conversão de instruções é apenas parte do port |
| [UnleashedRecomp](https://github.com/hedge-dev/UnleashedRecomp) | Integra recompiladores de CPU e shaders; não inclui assets do jogo | Estudar a separação CPU, gráficos e dados; não aplicar ao PS3 |
| [ps3recomp](https://github.com/sp00nznet/ps3recomp) | Ferramentas PPU/SPU, runtime e serviços para PS3; distingue testes sintéticos de execução de jogos | Candidato prioritário a investigar, sem garantia para FNR4 |
| [Fight-Night-Round-3-Recomp](https://github.com/djultra64/Fight-Night-Round-3-Recomp) | O autor descreve um port de Round 3 do Xbox 360 com ReXGlue/Vulkan e limitações conhecidas | Caso próximo, mas jogo e plataforma diferentes; não foi testado aqui |
| [PORTHEON](https://github.com/XAndromedaXR/PORTHEON) | Aplicativo multijogo com launcher, configuração automática e diferentes rotas de execução | Referência fornecida pelo usuário; seu escopo é maior que o desejado |
| [sm64](https://github.com/n64decomp/sm64) | Decompilação que reconstrói ROMs e exige assets fornecidos pelo usuário | Exemplo de reconstrução de código; esse repositório não é, por si, um port PC |
| [GitHub Spec Kit](https://github.com/github/spec-kit) | Constituição, especificação, plano e tarefas para orientar implementação | Adotar o processo em versão leve, sem instalar CLI nesta etapa |

## Técnicas distintas

- **Port a partir de código-fonte:** adapta código disponível e suas dependências.
- **Decompilação/reconstrução:** recupera estruturas e comportamento para produzir código compreensível; ainda exige trabalho específico de port.
- **Recompilação estática:** traduz código de máquina antecipadamente; não recupera necessariamente o código-fonte original legível. Precisa de runtime e suporte aos serviços utilizados.
- **Runtime de outra plataforma:** a existência de um port de PS4/PS5 não demonstra uma solução para PPU/SPU do PS3.

A rota candidata é recompilação estática específica para o jogo, com implementações nativas dos serviços necessários. Esta é uma **decisão de investigação**, não uma conclusão de viabilidade.

## Limites e inconsistências importantes

O [guia de ports do ps3recomp](https://github.com/sp00nznet/ps3recomp/blob/master/docs/GAME_PORTING_GUIDE.md) organiza análise, tradução, integração e depuração por jogo. Há trechos sobre gráficos e alternativas SPU que não devem ser aceitos automaticamente: algumas alternativas não atendem à nossa exigência de execução sem interpretação.

O [status de módulos](https://github.com/sp00nznet/ps3recomp/blob/master/docs/MODULE_STATUS.md) ainda indica cobertura parcial de SPURS. Alguns itens classificados como completos descrevem comportamento limitado ou retornos de indisponibilidade. Contar APIs não comprova funcionamento do jogo.

O README principal descreve backends gráficos que páginas como a [FAQ](https://github.com/sp00nznet/ps3recomp/blob/master/docs/FAQ.md) e trechos do guia tratam como incompletos. **Inferência:** a documentação não está inteiramente sincronizada. Resolver pelo código e pelos testes de uma revisão fixa, não por escolha da promessa mais favorável.

PORTHEON apresenta um launcher para múltiplos jogos e sua tabela distingue ports e uma rota com emulador. Não se deve concluir que todo caminho do aplicativo corresponde à mesma técnica ou que sua arquitetura serve diretamente para FNR4 PS3.

A busca inicial por “Fight Night Round 4 recomp”, “native port” e referências no GitHub **não confirmou um port específico de Round 4 PS3**. É resultado limitado da pesquisa, não prova de inexistência.

## O que ainda falta verificar

Title ID, região, atualização, ELF utilizável, imports, imagens SPU, shaders/RSX usados, dependências e estratégia de comparação de comportamento. Nada disso foi inferido do simples fato de o usuário possuir uma ISO.

A primeira integração deverá registrar commit exato, licença, compilador e comandos. Nenhum repositório acima foi incorporado nesta etapa.
