# Plano de implementação

## Dependências e organização

Reutilizar ferramentas e bibliotecas auditadas. Fixar manifesto de ferramentas, checkout externo e avisos. CMake recebe o diretório do candidato; saídas geradas e jogo ficam sob `local/`. Código original do host e correções pequenas têm responsabilidades explícitas. Reaproveitar formatos, módulos e helpers cujo comportamento seja verificado.

Preparar dados com 7-Zip em automação Python pelo Poetry externo. Validar identidade e paths, não sobrescrever originais nem dados de outra versão, escrever manifesto após extração válida e manter logs locais. O executável nativo valida diretório, SFO e ELF, incluindo arquitetura, segmentos e limites. Testar entradas sintéticas malformadas e repetir a validação nos arquivos reais.

Criar build integrado C/C++ e presets. Primeiro executar somente validação; depois adicionar o caminho PPU mínimo traduzido. Não copiar o template inteiro com stubs, clock e opções sem necessidade. Aproveitar o scaffold em partes verificadas. Auditar qualquer função que devolva sucesso sem fornecer efeitos obrigatórios.

## Ordem e resolução de bloqueios

Executar P03 antes da entrada real PPU. Traduzir inicialmente a fronteira necessária, compilar em unidades limitadas e ampliar a partir de chamadas observadas/demonstradas. Conferir PT_LOAD/BSS, OPD/TOC, stack, TLS, ABI e memória antes de entrar no código. Implementar serviços na ordem efetivamente observada no trace; `sys_prx_register_library` permanece uma lacuna estática a investigar quando alcançada. Usar trace, timeout e falha explícita em lacunas.

Impedir execução dos intérpretes e microinterpretador antes de qualquer execução real dependente deles. Quando necessário, preparar cópia de build da revisão fixa com patches revisados; conservar checkout de referência. Validar parada no caminho proibido e execução do caminho antecipado.

Resolver os segmentos da imagem SPU rejeitada e classificar as 20 palavras sem decodificação antes de alterar o tradutor. Compilar/registrar imagens pelo conteúdo correto. Validar DMA, mailboxes, canais, SPURS, destinos indiretos e overlays necessários. Novos programas em arquivos/módulos entram no manifesto e pipeline antecipado.

Integrar D3D12 e clock quando o percurso real alcançar esses mecanismos. Validar primeiro frame, recursos e menu, depois XInput/WASAPI e luta. Se houver dependência anterior de outro subsistema, resolver essa parte dentro do mesmo ciclo de integração e preservar o aceite de cada marco.

## Qualidade, evidência e distribuição

SDD antes de comportamento novo, microcommits após verificação. DRY/SOLID/Clean Code proporcionais, nomes e exceções em inglês. Testes semânticos/ABI e limites binários; integração para serviços; execução real para boot/menu/luta. Registrar entrada, revisão, comando, resultado, falha e limite da evidência. Atualizar roadmap/critérios somente após aceite observado.

Confirmar seleção local do par/arena, completar rounds, resultado e retorno. Medir após aquecimento. Executar três ciclos e reconstruir em diretório limpo. Documentar dependências de execução e obrigações de licença. Nenhum arquivo ou código traduzido do jogo entra no Git. Revisar staged diff e arquivos rastreados antes dos commits.
