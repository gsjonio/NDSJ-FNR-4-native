# NNN — Título do incremento

Use os quatro arquivos do incremento. Para uma alteração pequena, acrescente o contrato, o teste e o resultado ao incremento ativo.

## spec.md

- **Estado e objetivo** — identifique o marco e a mudança que o usuário poderá observar.
- **Contexto e escopo** — descreva a evidência de partida, a versão alvo e os limites.
- **Requisitos funcionais e técnicos** — atribua IDs estáveis. Para cada requisito, descreva entradas, efeitos, erros e o critério que permitirá aceitá-lo.

## plan.md

Descreva a interface afetada, dependências, riscos, estratégia de implementação e o menor experimento que resolve a dúvida principal. Indique como testar o percurso normal, uma falha relevante e o comportamento com dados reais quando aplicável.

## tasks.md

Ordene tarefas por dependência. Identifique requisito, responsável, arquivos atribuídos e resultado esperado. Separe verificações que podem ocorrer em paralelo.

## validation.md

Registre data, revisão, ambiente, comando reproduzível, resultado observado e limite da evidência. Marque cada critério como aceito, pendente ou bloqueado e explique a decisão. Guarde logs privados em `local/`. O orquestrador atualiza o estado compartilhado após a revisão.
