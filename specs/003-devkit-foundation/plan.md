# Plano do M0

O orquestrador usa a configuração de projeto do Codex. Cada especialidade ocupa um arquivo TOML e referencia as skills pertinentes. Os especialistas recebem um escopo de arquivos e devolvem evidências ao orquestrador, responsável por consolidar o estado. Usar as interfaces nativas evita manter um scheduler ou uma segunda cópia do contexto.

1. Inventariar checkout, evidência do incremento 002, cliente Windows e referências oficiais. Conferir a sintaxe e os modelos antes de gravar as configurações.
2. Configurar o orquestrador, os oito especialistas e seis skills na estrutura descoberta pelo cliente. Compatibilizar o uso de GhidraMCP com uma instalação local e permissões de leitura.
3. Ligar AGENTS.md, memória curta, template de SDD e roadmap. Manter os resultados detalhados no incremento que os produziu.
4. Iniciar o cliente com o checkout atual. Testar leitura de configuração, catálogo, descoberta, delegação e retomada. Exercitar integrações com dados públicos ou sintéticos.

Um cliente pode aceitar TOML sem aplicar a camada de projeto, e um modelo pode constar no catálogo sem ter cota para executar. Verificar essas condições separadamente. A disponibilidade de Ghidra/Java e da extensão no CodeBrowser condiciona a consulta ao programa aberto.
