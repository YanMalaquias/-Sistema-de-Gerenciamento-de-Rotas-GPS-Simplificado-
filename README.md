# Sistema de Análise e Exploração de Redes (Grafos)

Aplicativo de terminal em C para estudar grafos direcionados usando matriz e lista de adjacência, percorrer vértices com BFS e DFS, analisar conectividade/ciclos e, como funcionalidade extra, calcular rotas de menor distância com Dijkstra.

## Requisitos

- GCC (Windows/Linux) ou Clang (macOS).
- Terminal com suporte a UTF-8.

### Preparar compilador

- **Windows:** instale o [MSYS2](https://www.msys2.org/), abra o terminal **UCRT64** e execute `pacman -S --needed mingw-w64-ucrt-x86_64-gcc`.
- **Ubuntu/Debian:** `sudo apt update && sudo apt install build-essential`.
- **macOS:** instale as ferramentas de linha de comando com `xcode-select --install`.

## Compilar e executar

Antes de compilar, abra o terminal **MSYS2 UCRT64** e entre na pasta onde o repositório foi clonado ou extraído. Se ele estiver em `Downloads`, use:

```bash
cd "$HOME/Downloads/-Sistema-de-Gerenciamento-de-Rotas-GPS-Simplificado-clone"
```

`$HOME` aponta para a pasta da sua conta do Windows no MSYS2. Se o projeto estiver em outro local, ajuste o caminho. Confirme que está na pasta certa:

```bash
ls main.c rotas.txt
```

Esse comando deve listar os dois arquivos. Se aparecer `No such file or directory`, corrija o caminho antes de compilar. O prompt do terminal não deve terminar em `~`; ele deve mostrar a pasta do projeto.

**Windows (MSYS2 UCRT64):**

```bash
gcc -std=c11 -Wall -Wextra main.c -o gps_terminal.exe
./gps_terminal.exe
```

**Linux:**

```bash
gcc -std=c11 -Wall -Wextra main.c -o gps_terminal
./gps_terminal
```

**macOS (Clang):**

```bash
clang -std=c11 -Wall -Wextra main.c -o gps_terminal
./gps_terminal
```

Na inicialização, o programa carrega `rotas.txt` automaticamente quando esse arquivo existe no diretório de execução. Os arquivos de teste também podem ser carregados pela opção 11. O carregamento substitui a rede atual.

## Opções do menu

| Opção | Ação |
| --- | --- |
| 1 | Cadastrar vértice/cidade. Nomes vazios, repetidos ou contendo `;` são recusados. |
| 2 | Cadastrar aresta/estrada direcionada. Escolha origem, destino, distância positiva e se o sentido inverso também deve ser criado (`<->`). Cidades não existentes, auto-laços e distâncias inválidas são conexões inválidas. |
| 3 | Exibir matriz com distância na célula e zero quando não há aresta, seguida da legenda dos números. |
| 4 | Exibir lista de adjacência por vértice; vértices sem saída mostram `(sem conexões)`. |
| 5 | Executar BFS pela lista, mostrando nível, não alcançados e uso da fila FIFO. |
| 6 | Executar DFS recursiva pela lista, mostrando entrada/saída, não alcançados e pilha de chamadas. |
| 7 | Comparar matriz/lista, BFS pela lista e pela matriz, DFS, memória estimada, densidade e análise das complexidades. |
| 8 | Exibir graus de entrada/saída, vértices isolados, grupos obtidos por BFS repetida e detecção de ciclo direcionado por cores. |
| 9 | Encontrar menor distância ponderada com Dijkstra e heap mínima. |
| 10 | Salvar a rede. Enter usa `rotas.txt`; outro nome grava em um arquivo escolhido. |
| 11 | Carregar um arquivo, substituindo a rede atual; linhas inválidas são ignoradas e contabilizadas. |
| 12 | Manter a listagem tradicional de cidades e estradas. |
| 13 | Comparar caminho BFS x DFS entre uma origem e um destino, mostrando o número de arestas e explicando a diferença. |
| 14 | Remover uma estrada direcionada. Escolha origem/destino por nome ou número; cidade inexistente, origem igual ao destino ou sentido sem estrada são recusados. Pode remover também a volta; se ela não existir, remove somente o sentido pedido e avisa. |
| 15 | Remover uma cidade existente e suas estradas incidentes após confirmação. Mostra quantas estradas serão apagadas, permite cancelar com `n` e informa a renumeração dos vértices seguintes. |
| 0 | Encerrar e liberar a memória das arestas. |

O limite é de 100 cidades. A ordem das vizinhas nas buscas é crescente pelo número da cidade (índice de cadastro), tanto na lista quanto na matriz. Uma estrada de mão dupla é armazenada como duas arestas direcionadas.

## Representações e algoritmos

- **Matriz:** `double[V][V]`; zero indica que não há estrada, e valores positivos guardam distâncias. Consulta de aresta O(1), armazenamento O(V²) e BFS pela matriz O(V²).
- **Lista:** uma lista encadeada de arestas de saída por cidade; armazenamento O(V+E), consulta e inserção/atualização O(grau de saída) devido à busca de duplicatas e à manutenção da ordem dos vizinhos, BFS/DFS O(V+E). A matriz permanece sincronizada com a lista no cadastro, atualização de distância e carregamento; ambas são limpas ao substituir a rede.
- **BFS:** usa fila circular manual e vetor de visitados; descobre os vértices por níveis e minimiza o número de arestas em grafos não ponderados.
- **DFS:** recursiva; a pilha de chamadas guarda a exploração em profundidade. Não garante caminho com menos arestas.

No relatório, componentes de alcance são apresentados como coberturas de BFS seguindo a direção das arestas; em grafo direcionado, esse número não é o número de componentes fortemente conexas. A detecção de ciclo usa DFS com cores branco/cinza/preto. Um par de arestas recíprocas é um ciclo direcionado de comprimento 2.

## Arquivos de dados

Formato texto separado por ponto e vírgula:

```text
C;NomeDaCidade
E;CidadeDeOrigem;CidadeDeDestino;Distancia
```

Cadastre as cidades antes das arestas que as usam. Cada linha `E` representa um único sentido; para mão dupla, grave uma linha em cada sentido. A distância deve ser numérica, finita e maior que zero. Linhas iniciadas por `#` são comentários ignorados. Linhas inválidas, cidades inexistentes, auto-laços e distâncias inválidas não são carregados. Campos extras em linhas `C` são aceitos para manter compatibilidade com o `rotas.txt` original (que inclui coordenadas); ao salvar, o programa grava somente o nome.

## Arquivos de teste

- `teste_grafo.txt`: oito vértices, um componente principal com ramos para diferenciar BFS/DFS, Quixadá isolada e um componente separado Iguatu -> Juazeiro.
- `teste_limites.txt`: contém uma cidade isolada, uma parte desconexa e arestas inválidas (cidade inexistente, distância zero e distância não numérica).
- `teste_vazio.txt`: contém somente um comentário, ignorado pelo carregador, e representa o grafo vazio.
- `teste_vertice_unico.txt`: contém apenas uma cidade isolada.
- `teste_caminho_minimo.txt`: demonstra caminhos de tamanhos diferentes entre Fortaleza e Russas; BFS encontra 2 arestas e DFS encontra 4.

O arquivo `RELATORIO.md` documenta as decisões, os resultados observados e os pontos de defesa oral.
