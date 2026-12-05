# Relatório — Sistema de Análise e Exploração de Redes

**Grupo 05 — Estrutura de Dados**

## 1. Descrição do problema

O programa representa uma rede de cidades e estradas direcionadas. Além de manter o recurso original de encontrar uma rota de menor distância, ele permite comparar matriz e lista de adjacência, percorrer os vértices por BFS e DFS e inspecionar graus, alcance e ciclos.

## 2. Modelagem do grafo

- **Vértices:** cidades, armazenadas em vetor e identificadas também por números de 1 a V.
- **Arestas:** estradas direcionadas com distância positiva. Uma estrada de mão dupla corresponde a duas arestas, uma em cada direção.
- **Grau:** grau de saída é o número de estradas que partem da cidade; grau de entrada é o número de estradas que chegam a ela. Um vértice sem entrada e sem saída é isolado.
- **Caminho:** sequência de vértices em que cada par consecutivo está ligado por uma aresta no sentido indicado.
- **Ciclo:** caminho direcionado que retorna ao vértice de origem. Como a rede não permite auto-laços, um par A -> B e B -> A forma um ciclo de tamanho 2.
- **Conectividade:** as buscas consideram o sentido das estradas. O relatório agrupa vértices por cobertura alcançável com BFS repetida; em grafos direcionados esse agrupamento não representa componentes fortemente conexas.

## 3. Estruturas utilizadas

### Matriz de adjacência

A struct da rede mantém uma matriz `double[100][100]`. Distância positiva representa uma aresta; zero representa ausência. A matriz é zerada ao inicializar e limpar a rede, e atualizada junto à lista ao cadastrar, atualizar ou carregar uma estrada.

- Espaço para V vértices ativos: V² células, ou `V² * sizeof(double)` bytes.
- Consulta de existência/distância de uma aresta: O(1).
- Percorrer todos os possíveis vizinhos de um vértice: O(V).

### Lista de adjacência

Cada vértice possui uma lista encadeada de arestas de saída, cada nó contendo destino e distância. Os destinos são mantidos em ordem crescente do número da cidade, garantindo ordem de busca determinística e igual à varredura das colunas da matriz.

- Espaço: O(V+E), com V ponteiros e E nós.
- Consulta, inserção e atualização de aresta na lista: O(grau de saída), até O(V), pois a implementação procura duplicatas e mantém os destinos ordenados.
- Percorrer todos os vizinhos da rede: O(V+E).

Na execução registrada do teste com V=8, E=5 e GCC/MinGW de 64 bits, a parte ativa da matriz ocupou 64 x 8 = 512 bytes. A lista foi estimada como 8 x 8 + 5 x 24 = 184 bytes. A struct reserva 80.000 bytes para a matriz máxima de 100 x 100, independentemente do número de cidades em uso. O tamanho do nó e do ponteiro depende da plataforma; o programa calcula esses valores com `sizeof`.

## 4. BFS e DFS

### Busca em largura (BFS)

A BFS usa uma fila circular implementada com vetor, índices de início/fim e quantidade de itens, além de `visitado[]` e `nivel[]`. Ao visitar um vértice, enfileira seus vizinhos ainda não visitados. Assim, todos os vértices de nível k são visitados antes dos de nível k+1.

- Pela lista: O(V+E).
- Pela matriz: O(V²), pois cada vértice examina as colunas da sua linha.
- A fila é FIFO (First In, First Out).

Em grafos não ponderados, a BFS encontra o caminho com menor número de arestas porque a primeira descoberta de um vértice acontece no menor nível possível. Isso não minimiza necessariamente distância em quilômetros se as arestas tiverem pesos diferentes; para esse caso o projeto mantém Dijkstra.

### Busca em profundidade (DFS)

A DFS é recursiva. Marca o vértice na entrada, percorre cada vizinho ainda não visitado e registra a saída depois que os descendentes terminam. A pilha de chamadas representa o caminho de exploração.

- Complexidade com lista: O(V+E).
- Estrutura auxiliar: pilha de chamadas da recursão.
- Não garante caminho com menor número de arestas, pois pode aprofundar em um ramo antes de explorar os demais.

Em ambas as buscas, os vizinhos são percorridos pelo número crescente da cidade. Essa decisão foi adotada explicitamente para produzir sequências reproduzíveis e equivalentes nas implementações de BFS por lista e matriz.

### BFS x DFS: caminho com menos arestas

O arquivo `teste_caminho_minimo.txt` contém dois caminhos de Fortaleza até Russas. A opção 13 foi executada depois de carregar esse arquivo; a saída real da comparação foi:

```text
Caminho encontrado pela BFS: Fortaleza -> Aracati -> Russas (2 arestas)
Caminho encontrado pela DFS: Fortaleza -> Pacajus -> Canindé -> Quixadá -> Russas (4 arestas)
A BFS visita por níveis usando fila FIFO; por isso, em um grafo não ponderado, o primeiro caminho encontrado tem o menor número de arestas. A DFS segue um ramo até o fim usando a pilha de chamadas e não garante esse mínimo.
```

A BFS garante o menor número de arestas porque descobre cada vértice no menor nível possível: todos os vértices a uma aresta são processados antes dos que ficam a duas, e assim por diante. A DFS aprofunda no primeiro ramo disponível (pela ordem crescente do índice da cidade) antes de retroceder, portanto pode encontrar um caminho mais longo primeiro. Essa comparação minimiza arestas, não a distância ponderada em quilômetros; Dijkstra continua responsável pela menor distância.

## 5. Comparação e análise

A matriz é adequada quando o grafo é denso ou quando a operação frequente é consultar diretamente se existe uma aresta entre dois vértices. Sua consulta é O(1), mas o espaço O(V²) é desperdiçado em grafos esparsos. A lista armazena somente as arestas existentes e é preferível para redes esparsas, usando O(V+E), com buscas em O(V+E).

BFS e DFS podem apresentar ordens distintas mesmo com o mesmo vértice inicial e a mesma ordem de vizinhos. A BFS visita toda a fronteira de um nível antes de avançar; a DFS segue um vizinho até onde for possível e só depois retorna aos demais. A ordem é uma propriedade da estratégia de busca e da ordenação dos vizinhos, não uma mudança no grafo.

## 6. Testes executados e saídas observadas

### Compilação

Com GCC 16.2.0 (MinGW), foi executado:

```text
gcc -std=c11 -Wall -Wextra -pedantic main.c -o gps_grafo_test.exe
```

Resultado: código de saída 0 e nenhum warning.

### Arquivo `teste_grafo.txt`

Sequência reproduzida: carregar `teste_grafo.txt`; exibir matriz (opção 3), lista (opção 4), executar BFS (opção 5, início `1`) e DFS (opção 6, início `1`). O programa informou oito cidades carregadas. Estas são as saídas efetivamente produzidas:

```text
--- Matriz de adjacência (distâncias; 0 = sem aresta) ---
                 1         2         3         4         5         6         7         8
      1          0      52.0     147.0         0         0         0         0         0
      2          0         0         0     115.0         0         0         0         0
      3          0         0         0         0      63.0         0         0         0
      4          0         0         0         0         0         0         0         0
      5          0         0         0         0         0         0         0         0
      6          0         0         0         0         0         0         0         0
      7          0         0         0         0         0         0         0      45.0
      8          0         0         0         0         0         0         0         0
Legenda: número -> cidade
   1. Fortaleza
   2. Pacajus
   3. Aracati
   4. Sobral
   5. Canindé
   6. Quixadá
   7. Iguatu
   8. Juazeiro
```

```text
--- Lista de adjacência ---
Fortaleza -> Pacajus(52.0) -> Aracati(147.0)
Pacajus -> Sobral(115.0)
Aracati -> Canindé(63.0)
Sobral -> (sem conexões)
Canindé -> (sem conexões)
Quixadá -> (sem conexões)
Iguatu -> Juazeiro(45.0)
Juazeiro -> (sem conexões)
```

```text
--- BFS (lista; complexidade O(V+E)) ---
Ordem de visita e nível: Fortaleza (nível 0) -> Pacajus (nível 1) -> Aracati (nível 1) -> Sobral (nível 2) -> Canindé (nível 2)
Vértices não alcançados a partir do inicial: Quixadá, Iguatu, Juazeiro
Estrutura auxiliar: FILA (FIFO)
```

```text
--- DFS recursiva (lista; complexidade O(V+E)) ---
Ordem de entrada e saída:
  Entrada: Fortaleza
  Entrada: Pacajus
  Entrada: Sobral
  Saída:   Sobral
  Saída:   Pacajus
  Entrada: Aracati
  Entrada: Canindé
  Saída:   Canindé
  Saída:   Aracati
  Saída:   Fortaleza
Sequência de visita: Fortaleza -> Pacajus -> Sobral -> Aracati -> Canindé
Vértices não alcançados a partir do inicial: Quixadá, Iguatu, Juazeiro
Estrutura auxiliar: PILHA DE CHAMADAS (recursão)
```

As ordens diferem porque a BFS visita primeiro Pacajus e Aracati, ambos no nível 1, e só então alcança Sobral e Canindé no nível 2. A DFS segue Fortaleza -> Pacajus -> Sobral antes de voltar e percorrer Aracati -> Canindé. Quixadá não tem arestas; Iguatu -> Juazeiro forma outro componente direcionado, portanto ambos os grupos não são alcançados partindo de Fortaleza.

### Arquivo `teste_limites.txt` e situações especiais

O carregamento real de `teste_limites.txt` mostrou `4 cidades` e `3 linha(s) inválida(s) ignorada(s)`: aresta para Fantasma, distância zero e distância não numérica. A lista exibiu `Unica -> (sem conexões)` e `Isolada -> (sem conexões)`. A BFS iniciada em Unica visitou somente esse vértice, exibiu a mensagem de isolamento e listou Origem, Destino e Isolada como não alcançados. O relatório mostrou graus de entrada/saída, três buscas para cobrir os quatro vértices e nenhum ciclo.

Também foram carregados `teste_vazio.txt` e `teste_vertice_unico.txt`: o primeiro informou `0 cidades`; matriz, lista, BFS e relatório responderam com mensagens de grafo vazio, sem travar. O segundo carregou uma cidade, permitindo testar isoladamente o vértice sem conexões.

### Compatibilidade e consistência

- Ao atualizar Fortaleza -> Pacajus para 999 km, a matriz mostrou `999.0` na célula correspondente e a lista mostrou `Pacajus(999.0)`, confirmando sincronização.
- Dijkstra no teste, de Fortaleza até Sobral, produziu `Fortaleza -> Pacajus -> Sobral`, custo `167.0 km` e `2` estradas.
- O `rotas.txt` existente carregou normalmente. O relatório detectou ciclo no grafo, pois suas estradas bidirecionais correspondem a pares de arestas recíprocas.
- Na comparação do teste: V=8, E=5, densidade 8,9%; BFS por lista e por matriz produziram a mesma ordem. A estimativa foi matriz ativa 512 bytes e lista 184 bytes.

### Remoção de vértices e arestas

A opção 14 remove uma aresta em um sentido usando um ponteiro para o elo da lista encadeada, libera o nó e zera a célula correspondente da matriz. A remoção custa O(grau de saída da origem) na lista; a célula da matriz é atualizada em O(1). Quando se solicita remover os dois sentidos e a aresta inversa não existe, somente a aresta pedida é removida e o programa avisa.

A opção 15 conta as arestas incidentes, pede confirmação e remove o vértice. As listas de saída e entrada são liberadas/removidas, os vetores de nomes e cabeçalhos de listas são deslocados, e os destinos maiores que o índice removido são decrementados. O deslocamento é necessário porque a rede identifica vértices por índices contíguos; sem ele, arestas apontariam para cidades erradas após a renumeração. Como todos os índices maiores diminuem igualmente e o destino removido já foi retirado, a ordem crescente das listas permanece. A matriz é zerada e reconstruída das listas para manter as duas representações sincronizadas. O custo é O(V+E) para limpar e ajustar as listas, mais O(V²) para reconstruir a matriz.

Saída real do teste de remoção, carregando `teste_grafo.txt` e removendo Fortaleza -> Pacajus em um sentido:

```text
Cidade de origem (nome ou número): Cidade de destino (nome ou número): Remover também o sentido inverso? (s/n): Estrada removida: Fortaleza -> Pacajus
Cidade a remover (nome ou número): Serão apagadas 2 estrada(s) que saem da cidade ou chegam nela.
Confirma a remoção da cidade? (s/n): Cidade 'Aracati' removida junto com 2 estrada(s).
As cidades seguintes foram renumeradas, quando aplicável:
   1. Fortaleza
   2. Pacajus
   3. Sobral
   4. Canindé
   5. Quixadá
   6. Iguatu
   7. Juazeiro
```

## 7. Conclusão

O projeto mantém simultaneamente as duas representações, permitindo observar a troca entre acesso direto da matriz e economia de espaço da lista. As buscas mostram como a estrutura auxiliar e a estratégia de exploração influenciam ordem e níveis. A validação dos casos vazio, isolado, desconexo, inválidos e das arestas recíprocas reforça o comportamento do sistema, enquanto Dijkstra preserva o cálculo de rota ponderada existente.

## 8. Pontos para a defesa oral

1. Por que uma aresta de mão dupla é armazenada como duas arestas direcionadas.
2. Como a matriz guarda distâncias e usa zero para indicar ausência.
3. Como matriz e lista são sincronizadas em cadastro, atualização e carregamento.
4. Por que a fila da BFS produz níveis e caminho com menos arestas, mas não menor distância ponderada.
5. Como a recursão representa a pilha da DFS e por que DFS não garante caminho mínimo.
6. Como a ordenação dos vizinhos por número da cidade torna os resultados reproduzíveis.
7. Quando escolher matriz ou lista, relacionando densidade, memória e custo de consulta.
8. Por que um par de estradas recíprocas forma ciclo direcionado de comprimento 2.
9. O que o relatório chama de cobertura por alcance e por que não equivale a componentes fortemente conexas.

## 9. Autoria e uso de ferramentas

O grupo desenvolveu e compreende o código entregue. Trechos de terceiros ou produzidos com apoio de ferramentas foram revisados pelo grupo e serão explicados na defesa. **Complemento do grupo:** [descrever aqui as contribuições, fontes consultadas e revisões realizadas].
