/*
 * Trabalho Final - Sistema de Gerenciamento de Rotas (GPS Simplificado)
 *
 * Versão de terminal (sem interface gráfica).
 *
 * Conceitos aplicados:
 *   - Grafo: cidades são vértices e estradas são arestas.
 *   - Lista de adjacência para armazenar as estradas de cada cidade.
 *   - Algoritmo de Dijkstra (com fila de prioridade) para o menor caminho.
 *   - Manipulação de arquivos para salvar e carregar a rede de cidades.
 *
 * Como compilar:  gcc main.c -o gps_terminal -Wall -Wextra
 * Como executar:  ./gps_terminal
 *
 * Formato do arquivo de dados (texto):
 *   C;NomeDaCidade
 *   E;CidadeDeOrigem;CidadeDeDestino;DistanciaEmQuilometros
 * (cada linha "E" representa uma estrada em um único sentido; uma estrada
 *  de mão dupla é gravada como duas linhas "E")
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <float.h>
#include <math.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MAXIMO_DE_CIDADES 100
#define TAMANHO_MAXIMO_DO_NOME 50
#define TAMANHO_MAXIMO_DA_LINHA 256
#define NOME_DO_ARQUIVO_PADRAO "rotas.txt"
#define DISTANCIA_INFINITA DBL_MAX
#define SEM_CIDADE_ANTERIOR (-1)
#define ESTRADA_INEXISTENTE (-1.0)

#define CIDADE_COM_NOME_INVALIDO (-1)
#define CIDADE_JA_CADASTRADA (-2)
#define LIMITE_DE_CIDADES_ATINGIDO (-3)

/* =====================================================================
 *  ESTRUTURAS DE DADOS
 * ===================================================================== */

/* Um nó da lista encadeada de estradas que saem de uma cidade */
typedef struct Estrada {
    int indice_da_cidade_de_destino;
    double distancia_em_quilometros;
    struct Estrada *proxima_estrada;
} Estrada;

/* O grafo: lista de adjacência indexada pelo número da cidade */
typedef struct {
    char nomes_das_cidades[MAXIMO_DE_CIDADES][TAMANHO_MAXIMO_DO_NOME];
    Estrada *lista_de_adjacencia[MAXIMO_DE_CIDADES];
    /* Guarda a distância; zero representa ausência de aresta (distâncias > 0). */
    double matriz_de_adjacencia[MAXIMO_DE_CIDADES][MAXIMO_DE_CIDADES];
    int quantidade_de_cidades;
} RedeDeCidades;

/* Item e fila de prioridade (heap mínima) usados pelo algoritmo de Dijkstra */
typedef struct {
    double distancia_acumulada;
    int indice_da_cidade;
} ItemDaFilaDePrioridade;

typedef struct {
    ItemDaFilaDePrioridade *itens;
    int quantidade_de_itens;
    int capacidade_total;
} FilaDePrioridade;

/* =====================================================================
 *  FUNÇÕES AUXILIARES DE TEXTO E ENTRADA
 * ===================================================================== */

/*
 * ler_texto_do_teclado
 * O que faz: Mostra uma mensagem e lê uma linha do teclado, removendo a quebra de linha.
 * Parâmetros: mensagem é o texto do prompt; texto_lido recebe a entrada; tamanho_do_texto é a capacidade do buffer.
 * Retorno: 1 se leu uma linha ou 0 se a entrada terminou.
 * Complexidade: O(n), em que n é o tamanho da linha lida.
 */
static int ler_texto_do_teclado(const char *mensagem, char *texto_lido, int tamanho_do_texto) {
    printf("%s", mensagem);
    if (fgets(texto_lido, tamanho_do_texto, stdin) == NULL) {
        texto_lido[0] = '\0';
        return 0;
    }
    texto_lido[strcspn(texto_lido, "\r\n")] = '\0';
    return 1;
}

/*
 * remover_espacos_das_pontas
 * O que faz: Remove espaços em branco do começo e do fim de um texto.
 * Parâmetros: texto é a string que será modificada no próprio buffer.
 * Retorno: nenhum.
 * Complexidade: O(n), em que n é o tamanho do texto.
 */
static void remover_espacos_das_pontas(char *texto) {
    char *inicio_do_texto = texto;
    while (*inicio_do_texto != '\0' && isspace((unsigned char)*inicio_do_texto)) {
        inicio_do_texto++;
    }
    memmove(texto, inicio_do_texto, strlen(inicio_do_texto) + 1);

    size_t comprimento_do_texto = strlen(texto);
    while (comprimento_do_texto > 0 && isspace((unsigned char)texto[comprimento_do_texto - 1])) {
        comprimento_do_texto--;
        texto[comprimento_do_texto] = '\0';
    }
}

/*
 * ler_numero_positivo_do_teclado
 * O que faz: Lê e valida um número real positivo, aceitando vírgula ou ponto decimal.
 * Parâmetros: mensagem é o prompt; numero_lido recebe o valor convertido quando válido.
 * Retorno: 1 se o número for válido, ou 0 caso contrário.
 * Complexidade: O(n), em que n é o tamanho da entrada.
 */
static int ler_numero_positivo_do_teclado(const char *mensagem, double *numero_lido) {
    char texto_digitado[64];
    ler_texto_do_teclado(mensagem, texto_digitado, sizeof texto_digitado);
    for (char *caractere = texto_digitado; *caractere != '\0'; caractere++) {
        if (*caractere == ',') {
            *caractere = '.';
        }
    }
    char *final_da_conversao;
    double valor_convertido = strtod(texto_digitado, &final_da_conversao);
    if (texto_digitado[0] == '\0' || *final_da_conversao != '\0' ||
        !isfinite(valor_convertido) || valor_convertido <= 0.0) {
        return 0;
    }
    *numero_lido = valor_convertido;
    return 1;
}

/*
 * textos_sao_iguais_ignorando_maiusculas
 * O que faz: Compara duas strings sem diferenciar letras maiúsculas de minúsculas.
 * Parâmetros: primeiro_texto e segundo_texto são as strings a comparar.
 * Retorno: 1 se forem iguais ignorando caixa, ou 0 caso contrário.
 * Complexidade: O(n), em que n é o tamanho das strings.
 */
static int textos_sao_iguais_ignorando_maiusculas(const char *primeiro_texto, const char *segundo_texto) {
    while (*primeiro_texto != '\0' && *segundo_texto != '\0') {
        if (tolower((unsigned char)*primeiro_texto) != tolower((unsigned char)*segundo_texto)) {
            return 0;
        }
        primeiro_texto++;
        segundo_texto++;
    }
    return *primeiro_texto == *segundo_texto;
}

/* =====================================================================
 *  OPERAÇÕES SOBRE O GRAFO
 * ===================================================================== */

/*
 * inicializar_rede_de_cidades
 * O que faz: Inicializa a quantidade de cidades, as listas e a matriz de adjacência.
 * Parâmetros: rede é a estrutura que será inicializada.
 * Retorno: nenhum.
 * Complexidade: O(MAXIMO_DE_CIDADES²), devido à limpeza da matriz.
 */
static void inicializar_rede_de_cidades(RedeDeCidades *rede) {
    rede->quantidade_de_cidades = 0;
    for (int indice_da_cidade = 0; indice_da_cidade < MAXIMO_DE_CIDADES; indice_da_cidade++) {
        rede->lista_de_adjacencia[indice_da_cidade] = NULL;
        for (int outra_cidade = 0; outra_cidade < MAXIMO_DE_CIDADES; outra_cidade++) {
            rede->matriz_de_adjacencia[indice_da_cidade][outra_cidade] = 0.0;
        }
    }
}

/*
 * liberar_estradas_e_esvaziar_rede
 * O que faz: Libera os nós das listas, zera a matriz e remove todas as cidades da rede.
 * Parâmetros: rede é a estrutura que será esvaziada.
 * Retorno: nenhum.
 * Complexidade: O(V²+E), incluindo a limpeza da matriz e a liberação das arestas.
 */
static void liberar_estradas_e_esvaziar_rede(RedeDeCidades *rede) {
    for (int indice_da_cidade = 0; indice_da_cidade < rede->quantidade_de_cidades; indice_da_cidade++) {
        Estrada *estrada_atual = rede->lista_de_adjacencia[indice_da_cidade];
        while (estrada_atual != NULL) {
            Estrada *estrada_a_liberar = estrada_atual;
            estrada_atual = estrada_atual->proxima_estrada;
            free(estrada_a_liberar);
        }
        rede->lista_de_adjacencia[indice_da_cidade] = NULL;
    }
    for (int indice_da_cidade = 0; indice_da_cidade < MAXIMO_DE_CIDADES; indice_da_cidade++) {
        for (int outra_cidade = 0; outra_cidade < MAXIMO_DE_CIDADES; outra_cidade++) {
            rede->matriz_de_adjacencia[indice_da_cidade][outra_cidade] = 0.0;
        }
    }
    rede->quantidade_de_cidades = 0;
}

/*
 * buscar_indice_da_cidade_pelo_nome
 * O que faz: Procura uma cidade pelo nome sem diferenciar maiúsculas de minúsculas.
 * Parâmetros: rede contém as cidades; nome_da_cidade é o nome procurado.
 * Retorno: índice da cidade, ou -1 se não existir.
 * Complexidade: O(V * N), onde N é o tamanho do nome.
 */
static int buscar_indice_da_cidade_pelo_nome(const RedeDeCidades *rede, const char *nome_da_cidade) {
    for (int indice_da_cidade = 0; indice_da_cidade < rede->quantidade_de_cidades; indice_da_cidade++) {
        if (textos_sao_iguais_ignorando_maiusculas(rede->nomes_das_cidades[indice_da_cidade], nome_da_cidade)) {
            return indice_da_cidade;
        }
    }
    return -1;
}

/*
 * localizar_cidade_digitada
 * O que faz: Localiza uma cidade usando seu nome ou o número mostrado no menu.
 * Parâmetros: rede contém as cidades; texto_digitado é o nome ou número informado.
 * Retorno: índice da cidade, ou -1 se a entrada não identificar uma cidade.
 * Complexidade: O(V * N), onde N é o tamanho máximo comparado dos nomes.
 */
static int localizar_cidade_digitada(const RedeDeCidades *rede, const char *texto_digitado) {
    int indice_encontrado = buscar_indice_da_cidade_pelo_nome(rede, texto_digitado);
    if (indice_encontrado != -1) {
        return indice_encontrado;
    }
    if (texto_digitado[0] == '\0') {
        return -1;
    }
    for (const char *caractere = texto_digitado; *caractere != '\0'; caractere++) {
        if (!isdigit((unsigned char)*caractere)) {
            return -1;
        }
    }
    int numero_da_cidade = atoi(texto_digitado);
    if (numero_da_cidade >= 1 && numero_da_cidade <= rede->quantidade_de_cidades) {
        return numero_da_cidade - 1;
    }
    return -1;
}

/*
 * cadastrar_cidade_na_rede
 * O que faz: Valida e adiciona uma cidade, inicializando sua linha e coluna na matriz.
 * Parâmetros: rede é a rede alterada; nome_da_cidade é o nome a cadastrar.
 * Retorno: índice da cidade criada ou um código negativo de erro.
 * Complexidade: O(V * N), devido à verificação de nome duplicado.
 */
static int cadastrar_cidade_na_rede(RedeDeCidades *rede, const char *nome_da_cidade) {
    if (nome_da_cidade[0] == '\0' || strchr(nome_da_cidade, ';') != NULL) {
        return CIDADE_COM_NOME_INVALIDO;
    }
    if (buscar_indice_da_cidade_pelo_nome(rede, nome_da_cidade) != -1) {
        return CIDADE_JA_CADASTRADA;
    }
    if (rede->quantidade_de_cidades >= MAXIMO_DE_CIDADES) {
        return LIMITE_DE_CIDADES_ATINGIDO;
    }
    int indice_da_nova_cidade = rede->quantidade_de_cidades;
    strncpy(rede->nomes_das_cidades[indice_da_nova_cidade], nome_da_cidade, TAMANHO_MAXIMO_DO_NOME - 1);
    rede->nomes_das_cidades[indice_da_nova_cidade][TAMANHO_MAXIMO_DO_NOME - 1] = '\0';
    rede->lista_de_adjacencia[indice_da_nova_cidade] = NULL;
    for (int outra_cidade = 0; outra_cidade < MAXIMO_DE_CIDADES; outra_cidade++) {
        rede->matriz_de_adjacencia[indice_da_nova_cidade][outra_cidade] = 0.0;
        rede->matriz_de_adjacencia[outra_cidade][indice_da_nova_cidade] = 0.0;
    }
    rede->quantidade_de_cidades++;
    return indice_da_nova_cidade;
}

/*
 * cadastrar_estrada_em_um_sentido
 * O que faz: Cria ou atualiza uma estrada direcionada e mantém a matriz sincronizada.
 * Parâmetros: rede é o grafo; os índices indicam origem e destino; distancia_em_quilometros é o peso positivo.
 * Retorno: nenhum.
 * Complexidade: O(grau de saída da origem), pela procura de duplicatas e posição ordenada.
 */
static void cadastrar_estrada_em_um_sentido(RedeDeCidades *rede, int indice_da_cidade_de_origem,
                                            int indice_da_cidade_de_destino, double distancia_em_quilometros) {
    /* Procura uma estrada existente para atualizar a distância sem duplicar o destino. */
    for (Estrada *estrada_atual = rede->lista_de_adjacencia[indice_da_cidade_de_origem];
         estrada_atual != NULL; estrada_atual = estrada_atual->proxima_estrada) {
        if (estrada_atual->indice_da_cidade_de_destino == indice_da_cidade_de_destino) {
            estrada_atual->distancia_em_quilometros = distancia_em_quilometros;
            rede->matriz_de_adjacencia[indice_da_cidade_de_origem][indice_da_cidade_de_destino] =
                distancia_em_quilometros;
            return;
        }
    }
    /* Encontra a posição ordenada pelo índice do destino antes de alocar o novo nó. */
    Estrada **posicao_de_insercao = &rede->lista_de_adjacencia[indice_da_cidade_de_origem];
    while (*posicao_de_insercao != NULL &&
           (*posicao_de_insercao)->indice_da_cidade_de_destino < indice_da_cidade_de_destino) {
        posicao_de_insercao = &(*posicao_de_insercao)->proxima_estrada;
    }

    Estrada *nova_estrada = malloc(sizeof(Estrada));
    if (nova_estrada == NULL) {
        fprintf(stderr, "Memória insuficiente!\n");
        exit(EXIT_FAILURE);
    }
    nova_estrada->indice_da_cidade_de_destino = indice_da_cidade_de_destino;
    nova_estrada->distancia_em_quilometros = distancia_em_quilometros;
    nova_estrada->proxima_estrada = *posicao_de_insercao;
    *posicao_de_insercao = nova_estrada;
    rede->matriz_de_adjacencia[indice_da_cidade_de_origem][indice_da_cidade_de_destino] =
        distancia_em_quilometros;
}

/*
 * obter_distancia_da_estrada
 * O que faz: Procura a distância de uma estrada na lista de saída da origem.
 * Parâmetros: rede contém o grafo; os dois índices indicam origem e destino.
 * Retorno: distância da aresta ou ESTRADA_INEXISTENTE se ela não existir.
 * Complexidade: O(grau de saída da origem).
 */
static double obter_distancia_da_estrada(const RedeDeCidades *rede, int indice_da_cidade_de_origem,
                                         int indice_da_cidade_de_destino) {
    for (const Estrada *estrada_atual = rede->lista_de_adjacencia[indice_da_cidade_de_origem];
         estrada_atual != NULL; estrada_atual = estrada_atual->proxima_estrada) {
        if (estrada_atual->indice_da_cidade_de_destino == indice_da_cidade_de_destino) {
            return estrada_atual->distancia_em_quilometros;
        }
    }
    return ESTRADA_INEXISTENTE;
}

/* =====================================================================
 *  EXIBIÇÃO DAS REPRESENTAÇÕES DO GRAFO
 * ===================================================================== */

/*
 * exibir_cidades_numeradas
 * O que faz: Declara a rotina que mostra as cidades com seus números.
 * Parâmetros: rede contém os vértices a exibir.
 * Retorno: nenhum.
 * Complexidade: O(V), pela passagem sobre as cidades.
 */
static void exibir_cidades_numeradas(const RedeDeCidades *rede);

/*
 * exibir_matriz_de_adjacencia
 * O que faz: Exibe as distâncias da matriz e a legenda dos índices das cidades.
 * Parâmetros: rede é o grafo consultado.
 * Retorno: nenhum.
 * Complexidade: O(V²), para percorrer as células exibidas.
 */
static void exibir_matriz_de_adjacencia(const RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades == 0) {
        printf("Grafo vazio: não há matriz para exibir.\n");
        return;
    }

    printf("\n--- Matriz de adjacência (distâncias; 0 = sem aresta) ---\n");
    printf("%8s", "");
    for (int cidade = 0; cidade < rede->quantidade_de_cidades; cidade++) {
        printf("%10d", cidade + 1);
    }
    printf("\n");
    for (int origem = 0; origem < rede->quantidade_de_cidades; origem++) {
        printf("%7d ", origem + 1);
        for (int destino = 0; destino < rede->quantidade_de_cidades; destino++) {
            double distancia = rede->matriz_de_adjacencia[origem][destino];
            if (distancia == 0.0) {
                printf("%10s", "0");
            } else {
                printf("%10.1f", distancia);
            }
        }
        printf("\n");
    }
    printf("Legenda: número -> cidade\n");
    exibir_cidades_numeradas(rede);
}

/*
 * exibir_lista_de_adjacencia
 * O que faz: Exibe cada cidade e suas estradas de saída, incluindo cidades sem conexões.
 * Parâmetros: rede é o grafo consultado.
 * Retorno: nenhum.
 * Complexidade: O(V+E).
 */
static void exibir_lista_de_adjacencia(const RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades == 0) {
        printf("Grafo vazio: não há lista para exibir.\n");
        return;
    }
    printf("\n--- Lista de adjacência ---\n");
    for (int origem = 0; origem < rede->quantidade_de_cidades; origem++) {
        printf("%s -> ", rede->nomes_das_cidades[origem]);
        const Estrada *estrada = rede->lista_de_adjacencia[origem];
        if (estrada == NULL) {
            printf("(sem conexões)");
        }
        while (estrada != NULL) {
            printf("%s(%.1f)", rede->nomes_das_cidades[estrada->indice_da_cidade_de_destino],
                   estrada->distancia_em_quilometros);
            estrada = estrada->proxima_estrada;
            if (estrada != NULL) {
                printf(" -> ");
            }
        }
        printf("\n");
    }
}

/* =====================================================================
 *  BUSCAS EM LARGURA E PROFUNDIDADE
 * ===================================================================== */

/*
 * solicitar_vertice_inicial
 * O que faz: Solicita um vértice inicial pelo nome ou número e valida a entrada.
 * Parâmetros: rede contém os vértices disponíveis.
 * Retorno: índice do vértice ou -1 se o grafo/entrada for inválido.
 * Complexidade: O(V * N), incluindo a exibição e a busca do vértice.
 */
static int solicitar_vertice_inicial(const RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades == 0) {
        printf("Grafo vazio: cadastre ou carregue cidades antes da busca.\n");
        return -1;
    }
    printf("\nVértices disponíveis:\n");
    exibir_cidades_numeradas(rede);
    char texto_do_vertice[TAMANHO_MAXIMO_DO_NOME];
    if (!ler_texto_do_teclado("Vértice inicial (nome ou número): ", texto_do_vertice,
                              sizeof texto_do_vertice)) {
        return -1;
    }
    remover_espacos_das_pontas(texto_do_vertice);
    int indice_do_vertice = localizar_cidade_digitada(rede, texto_do_vertice);
    if (indice_do_vertice < 0) {
        printf("Vértice inicial inexistente ou inválido.\n");
    }
    return indice_do_vertice;
}

/*
 * vertice_tem_conexoes
 * O que faz: Verifica se o vértice possui aresta de entrada ou de saída.
 * Parâmetros: rede é o grafo; vertice é o índice consultado.
 * Retorno: 1 se houver conexão, ou 0 se for isolado.
 * Complexidade: O(V).
 */
static int vertice_tem_conexoes(const RedeDeCidades *rede, int vertice) {
    if (rede->lista_de_adjacencia[vertice] != NULL) {
        return 1;
    }
    for (int origem = 0; origem < rede->quantidade_de_cidades; origem++) {
        if (rede->matriz_de_adjacencia[origem][vertice] > 0.0) {
            return 1;
        }
    }
    return 0;
}

/*
 * exibir_vertices_nao_alcancados
 * O que faz: Lista os vértices que a busca não alcançou, ou informa que alcançou todos.
 * Parâmetros: rede contém os nomes; visitado indica quais vértices foram alcançados.
 * Retorno: nenhum.
 * Complexidade: O(V).
 */
static void exibir_vertices_nao_alcancados(const RedeDeCidades *rede, const int *visitado) {
    int encontrou_nao_alcancados = 0;
    for (int vertice = 0; vertice < rede->quantidade_de_cidades; vertice++) {
        if (!visitado[vertice]) {
            if (!encontrou_nao_alcancados) {
                printf("Vértices não alcançados a partir do inicial: ");
            } else {
                printf(", ");
            }
            printf("%s", rede->nomes_das_cidades[vertice]);
            encontrou_nao_alcancados = 1;
        }
    }
    if (encontrou_nao_alcancados) {
        printf("\n");
    } else {
        printf("Todos os vértices são alcançáveis a partir do inicial.\n");
    }
}

/*
 * calcular_caminhos_bfs
 * O que faz: Percorre a rede em largura e registra visita, nível, pai e ordem.
 * Parâmetros: rede é o grafo; inicial é a origem; usar_matriz seleciona a representação; os vetores recebem os resultados.
 * Retorno: quantidade de vértices visitados.
 * Complexidade: O(V+E) com lista, O(V²) com matriz; usa fila circular FIFO manual.
 */
static int calcular_caminhos_bfs(const RedeDeCidades *rede, int inicial, int usar_matriz,
                                 int *visitado, int *nivel, int *pai, int *ordem_de_visita) {
    int inicio_da_fila = 0;
    int fim_da_fila = 0;
    int quantidade_na_fila = 0;
    int quantidade_visitada = 0;

    for (int vertice = 0; vertice < rede->quantidade_de_cidades; vertice++) {
        visitado[vertice] = 0;
        nivel[vertice] = -1;
        pai[vertice] = SEM_CIDADE_ANTERIOR;
    }

    int fila[MAXIMO_DE_CIDADES];
    visitado[inicial] = 1;
    nivel[inicial] = 0;
    fila[fim_da_fila] = inicial;
    fim_da_fila = (fim_da_fila + 1) % MAXIMO_DE_CIDADES;
    quantidade_na_fila++;

    while (quantidade_na_fila > 0) {
        int atual = fila[inicio_da_fila];
        inicio_da_fila = (inicio_da_fila + 1) % MAXIMO_DE_CIDADES;
        quantidade_na_fila--;
        ordem_de_visita[quantidade_visitada++] = atual;

        if (usar_matriz) {
            for (int vizinho = 0; vizinho < rede->quantidade_de_cidades; vizinho++) {
                if (rede->matriz_de_adjacencia[atual][vizinho] > 0.0 && !visitado[vizinho]) {
                    /* Marca ao enfileirar para que cada vértice entre na fila uma única vez. */
                    visitado[vizinho] = 1;
                    nivel[vizinho] = nivel[atual] + 1;
                    pai[vizinho] = atual;
                    fila[fim_da_fila] = vizinho;
                    fim_da_fila = (fim_da_fila + 1) % MAXIMO_DE_CIDADES;
                    quantidade_na_fila++;
                }
            }
        } else {
            for (const Estrada *estrada = rede->lista_de_adjacencia[atual];
                 estrada != NULL; estrada = estrada->proxima_estrada) {
                int vizinho = estrada->indice_da_cidade_de_destino;
                if (!visitado[vizinho]) {
                    /* Guarda o pai antes de enfileirar, formando a árvore da busca. */
                    visitado[vizinho] = 1;
                    nivel[vizinho] = nivel[atual] + 1;
                    pai[vizinho] = atual;
                    fila[fim_da_fila] = vizinho;
                    fim_da_fila = (fim_da_fila + 1) % MAXIMO_DE_CIDADES;
                    quantidade_na_fila++;
                }
            }
        }
    }
    return quantidade_visitada;
}

/*
 * executar_bfs
 * O que faz: Exibe a ordem e os níveis da BFS, além dos vértices não alcançados.
 * Parâmetros: rede é o grafo; inicial é o vértice de partida; usar_matriz escolhe a representação.
 * Retorno: nenhum.
 * Complexidade: O(V+E) com lista ou O(V²) com matriz; a busca usa fila circular FIFO manual.
 */
static void executar_bfs(const RedeDeCidades *rede, int inicial, int usar_matriz) {
    int visitado[MAXIMO_DE_CIDADES];
    int nivel[MAXIMO_DE_CIDADES];
    int pai[MAXIMO_DE_CIDADES];
    int ordem_de_visita[MAXIMO_DE_CIDADES];
    int quantidade_visitada =
        calcular_caminhos_bfs(rede, inicial, usar_matriz, visitado, nivel, pai, ordem_de_visita);

    printf("\n--- BFS (%s; complexidade %s) ---\n",
           usar_matriz ? "matriz" : "lista",
           usar_matriz ? "O(V²)" : "O(V+E)");
    printf("Ordem de visita e nível: ");
    for (int posicao = 0; posicao < quantidade_visitada; posicao++) {
        int vertice = ordem_de_visita[posicao];
        printf("%s (nível %d)%s", rede->nomes_das_cidades[vertice], nivel[vertice],
               posicao + 1 < quantidade_visitada ? " -> " : "\n");
    }
    if (!vertice_tem_conexoes(rede, inicial)) {
        printf("O vértice inicial é isolado e não possui conexões.\n");
    }
    exibir_vertices_nao_alcancados(rede, visitado);
    printf("Estrutura auxiliar: FILA (FIFO)\n");
}

/*
 * exibir_caminho_bfs
 * O que faz: Reconstrói pelos pais e exibe o caminho BFS da origem até o destino.
 * Parâmetros: rede contém os nomes; origem e destino são índices; pai contém a árvore BFS.
 * Retorno: quantidade de arestas do caminho, ou -1 se o destino não foi alcançado.
 * Complexidade: O(V), para reconstruir e imprimir o caminho.
 */
static int exibir_caminho_bfs(const RedeDeCidades *rede, int origem, int destino, const int *pai) {
    if (origem != destino && pai[destino] == SEM_CIDADE_ANTERIOR) {
        printf("Destino não alcançável a partir da origem.\n");
        return -1;
    }

    int caminho_invertido[MAXIMO_DE_CIDADES];
    int quantidade_de_vertices = 0;
    for (int vertice = destino; vertice != SEM_CIDADE_ANTERIOR; vertice = pai[vertice]) {
        caminho_invertido[quantidade_de_vertices++] = vertice;
        if (vertice == origem) {
            break;
        }
    }
    if (caminho_invertido[quantidade_de_vertices - 1] != origem) {
        printf("Destino não alcançável a partir da origem.\n");
        return -1;
    }

    for (int posicao = quantidade_de_vertices - 1; posicao >= 0; posicao--) {
        printf("%s%s", rede->nomes_das_cidades[caminho_invertido[posicao]],
               posicao > 0 ? " -> " : "");
    }
    int quantidade_de_arestas = quantidade_de_vertices - 1;
    printf(" (%d %s)\n", quantidade_de_arestas,
           quantidade_de_arestas == 1 ? "aresta" : "arestas");
    return quantidade_de_arestas;
}

typedef struct {
    const RedeDeCidades *rede;
    int *visitado;
    int *ordem_de_visita;
    int quantidade_visitada;
} ContextoDaBuscaEmProfundidade;

/*
 * visitar_em_profundidade
 * O que faz: Visita recursivamente os vizinhos e registra a entrada e saída de cada vértice.
 * Parâmetros: contexto mantém a rede, visitados e ordem; atual é o índice visitado agora.
 * Retorno: nenhum.
 * Complexidade: O(V+E) no total da busca; usa a pilha de chamadas da recursão.
 */
static void visitar_em_profundidade(ContextoDaBuscaEmProfundidade *contexto, int atual) {
    /* Marca a entrada antes de explorar os vizinhos para evitar revisitas e ciclos infinitos. */
    contexto->visitado[atual] = 1;
    contexto->ordem_de_visita[contexto->quantidade_visitada++] = atual;
    printf("  Entrada: %s\n", contexto->rede->nomes_das_cidades[atual]);
    for (const Estrada *estrada = contexto->rede->lista_de_adjacencia[atual];
         estrada != NULL; estrada = estrada->proxima_estrada) {
        int vizinho = estrada->indice_da_cidade_de_destino;
        if (!contexto->visitado[vizinho]) {
            visitar_em_profundidade(contexto, vizinho);
        }
    }
    /* A saída é registrada depois que todos os vizinhos foram examinados. */
    printf("  Saída:   %s\n", contexto->rede->nomes_das_cidades[atual]);
}

/*
 * executar_dfs
 * O que faz: Executa e exibe a DFS recursiva, níveis de entrada/saída e não alcançados.
 * Parâmetros: rede é o grafo; inicial é o índice de partida.
 * Retorno: nenhum.
 * Complexidade: O(V+E); usa a pilha de chamadas da recursão.
 */
static void executar_dfs(const RedeDeCidades *rede, int inicial) {
    int visitado[MAXIMO_DE_CIDADES] = {0};
    int ordem_de_visita[MAXIMO_DE_CIDADES];
    ContextoDaBuscaEmProfundidade contexto;
    contexto.rede = rede;
    contexto.visitado = visitado;
    contexto.ordem_de_visita = ordem_de_visita;
    contexto.quantidade_visitada = 0;

    printf("\n--- DFS recursiva (lista; complexidade O(V+E)) ---\n");
    printf("Ordem de entrada e saída:\n");
    visitar_em_profundidade(&contexto, inicial);
    printf("Sequência de visita: ");
    for (int posicao = 0; posicao < contexto.quantidade_visitada; posicao++) {
        printf("%s%s", rede->nomes_das_cidades[ordem_de_visita[posicao]],
               posicao + 1 < contexto.quantidade_visitada ? " -> " : "\n");
    }
    if (!vertice_tem_conexoes(rede, inicial)) {
        printf("O vértice inicial é isolado e não possui conexões.\n");
    }
    exibir_vertices_nao_alcancados(rede, visitado);
    printf("Estrutura auxiliar: PILHA DE CHAMADAS (recursão)\n");
}

/*
 * buscar_caminho_dfs_recursivo
 * O que faz: Procura o destino por DFS e guarda os vértices do ramo encontrado.
 * Parâmetros: rede é o grafo; atual e destino são índices; visitado marca os vértices; caminho e quantidade_de_vertices recebem o trajeto.
 * Retorno: 1 se encontrou destino, ou 0 se não existe caminho a partir do ramo.
 * Complexidade: O(V+E) no pior caso; usa a pilha de chamadas da recursão.
 */
static int buscar_caminho_dfs_recursivo(const RedeDeCidades *rede, int atual, int destino,
                                        int *visitado, int *caminho, int *quantidade_de_vertices) {
    visitado[atual] = 1;
    caminho[(*quantidade_de_vertices)++] = atual;
    if (atual == destino) {
        return 1;
    }

    for (const Estrada *estrada = rede->lista_de_adjacencia[atual];
         estrada != NULL; estrada = estrada->proxima_estrada) {
        int vizinho = estrada->indice_da_cidade_de_destino;
        if (!visitado[vizinho] &&
            buscar_caminho_dfs_recursivo(rede, vizinho, destino, visitado, caminho,
                                         quantidade_de_vertices)) {
            return 1;
        }
    }
    /* Remove da sequência o vértice atual ao retroceder de um ramo sem destino. */
    (*quantidade_de_vertices)--;
    return 0;
}

/*
 * executar_dfs_ate_destino
 * O que faz: Executa DFS da origem ao destino e imprime o primeiro caminho encontrado.
 * Parâmetros: rede é o grafo; origem e destino são índices de cidades.
 * Retorno: quantidade de arestas do caminho, ou -1 se o destino não for alcançável.
 * Complexidade: O(V+E) no pior caso; usa a pilha de chamadas da recursão.
 */
static int executar_dfs_ate_destino(const RedeDeCidades *rede, int origem, int destino) {
    int visitado[MAXIMO_DE_CIDADES] = {0};
    int caminho[MAXIMO_DE_CIDADES];
    int quantidade_de_vertices = 0;
    if (!buscar_caminho_dfs_recursivo(rede, origem, destino, visitado, caminho,
                                      &quantidade_de_vertices)) {
        printf("Destino não alcançável a partir da origem.\n");
        return -1;
    }

    for (int posicao = 0; posicao < quantidade_de_vertices; posicao++) {
        printf("%s%s", rede->nomes_das_cidades[caminho[posicao]],
               posicao + 1 < quantidade_de_vertices ? " -> " : "");
    }
    int quantidade_de_arestas = quantidade_de_vertices - 1;
    printf(" (%d %s)\n", quantidade_de_arestas,
           quantidade_de_arestas == 1 ? "aresta" : "arestas");
    return quantidade_de_arestas;
}

/*
 * executar_comparacao_de_caminhos
 * O que faz: Solicita origem/destino e compara os caminhos produzidos por BFS e DFS.
 * Parâmetros: rede é o grafo consultado.
 * Retorno: nenhum.
 * Complexidade: O(V+E) para cada busca pela lista.
 */
static void executar_comparacao_de_caminhos(const RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades == 0) {
        printf("Grafo vazio: não é possível comparar caminhos.\n");
        return;
    }
    printf("\nVértices disponíveis:\n");
    exibir_cidades_numeradas(rede);

    char texto_da_origem[TAMANHO_MAXIMO_DO_NOME];
    char texto_do_destino[TAMANHO_MAXIMO_DO_NOME];
    if (!ler_texto_do_teclado("Vértice de origem (nome ou número): ", texto_da_origem,
                              sizeof texto_da_origem) ||
        !ler_texto_do_teclado("Vértice de destino (nome ou número): ", texto_do_destino,
                              sizeof texto_do_destino)) {
        return;
    }
    remover_espacos_das_pontas(texto_da_origem);
    remover_espacos_das_pontas(texto_do_destino);
    int origem = localizar_cidade_digitada(rede, texto_da_origem);
    int destino = localizar_cidade_digitada(rede, texto_do_destino);
    if (origem < 0 || destino < 0) {
        printf("Origem ou destino inexistente ou inválido.\n");
        return;
    }
    if (origem == destino) {
        printf("A origem e o destino devem ser vértices diferentes.\n");
        return;
    }

    int visitado[MAXIMO_DE_CIDADES];
    int nivel[MAXIMO_DE_CIDADES];
    int pai[MAXIMO_DE_CIDADES];
    int ordem_de_visita[MAXIMO_DE_CIDADES];
    calcular_caminhos_bfs(rede, origem, 0, visitado, nivel, pai, ordem_de_visita);

    printf("\nCaminho encontrado pela BFS: ");
    int quantidade_de_arestas_bfs = exibir_caminho_bfs(rede, origem, destino, pai);
    printf("Caminho encontrado pela DFS: ");
    int quantidade_de_arestas_dfs = executar_dfs_ate_destino(rede, origem, destino);
    printf("A BFS visita por níveis usando fila FIFO; por isso, em um grafo não ponderado, o primeiro caminho encontrado tem o menor número de arestas. A DFS segue um ramo até o fim usando a pilha de chamadas e não garante esse mínimo.\n");
    if (quantidade_de_arestas_bfs >= 0 && quantidade_de_arestas_bfs == quantidade_de_arestas_dfs) {
        printf("Neste caso, os caminhos coincidiram em quantidade de arestas.\n");
    }
}

/*
 * executar_bfs_interativa
 * O que faz: Solicita um vértice inicial e executa a BFS pela lista de adjacência.
 * Parâmetros: rede é o grafo consultado.
 * Retorno: nenhum.
 * Complexidade: O(V+E), além da leitura e validação da entrada.
 */
static void executar_bfs_interativa(const RedeDeCidades *rede) {
    int inicial = solicitar_vertice_inicial(rede);
    if (inicial >= 0) {
        executar_bfs(rede, inicial, 0);
    }
}

/*
 * executar_dfs_interativa
 * O que faz: Solicita um vértice inicial e executa a DFS recursiva.
 * Parâmetros: rede é o grafo consultado.
 * Retorno: nenhum.
 * Complexidade: O(V+E), além da leitura e validação da entrada.
 */
static void executar_dfs_interativa(const RedeDeCidades *rede) {
    int inicial = solicitar_vertice_inicial(rede);
    if (inicial >= 0) {
        executar_dfs(rede, inicial);
    }
}

/* =====================================================================
 *  COMPARAÇÃO DE REPRESENTAÇÕES
 * ===================================================================== */

/*
 * contar_arestas_direcionadas
 * O que faz: Conta os nós de todas as listas de adjacência.
 * Parâmetros: rede é o grafo consultado.
 * Retorno: número total de arestas direcionadas.
 * Complexidade: O(V+E).
 */
static int contar_arestas_direcionadas(const RedeDeCidades *rede) {
    int quantidade_de_arestas = 0;
    for (int origem = 0; origem < rede->quantidade_de_cidades; origem++) {
        for (const Estrada *estrada = rede->lista_de_adjacencia[origem];
             estrada != NULL; estrada = estrada->proxima_estrada) {
            quantidade_de_arestas++;
        }
    }
    return quantidade_de_arestas;
}

/*
 * rede_tem_todas_as_arestas_reciprocas
 * O que faz: Verifica se toda aresta existente possui uma aresta no sentido inverso.
 * Parâmetros: rede é o grafo consultado.
 * Retorno: 1 se existe ao menos uma aresta e todas têm recíproca; 0 caso contrário.
 * Complexidade: O(V²), pela inspeção das células da matriz.
 */
static int rede_tem_todas_as_arestas_reciprocas(const RedeDeCidades *rede) {
    int encontrou_aresta = 0;
    for (int origem = 0; origem < rede->quantidade_de_cidades; origem++) {
        for (int destino = 0; destino < rede->quantidade_de_cidades; destino++) {
            if (rede->matriz_de_adjacencia[origem][destino] > 0.0) {
                encontrou_aresta = 1;
                if (rede->matriz_de_adjacencia[destino][origem] <= 0.0) {
                    return 0;
                }
            }
        }
    }
    return encontrou_aresta;
}

/*
 * executar_comparacao_de_representacoes
 * O que faz: Exibe matriz, lista, buscas e estimativas de espaço/densidade da rede.
 * Parâmetros: rede é o grafo comparado.
 * Retorno: nenhum.
 * Complexidade: O(V²+E) para exibição, contagem e buscas.
 */
static void executar_comparacao_de_representacoes(const RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades == 0) {
        printf("Grafo vazio: não há representações para comparar.\n");
        return;
    }
    int inicial = solicitar_vertice_inicial(rede);
    if (inicial < 0) {
        return;
    }

    exibir_matriz_de_adjacencia(rede);
    exibir_lista_de_adjacencia(rede);
    executar_bfs(rede, inicial, 0);
    executar_bfs(rede, inicial, 1);
    executar_dfs(rede, inicial);

    int vertices = rede->quantidade_de_cidades;
    int arestas = contar_arestas_direcionadas(rede);
    size_t celulas_da_matriz = (size_t)vertices * (size_t)vertices;
    size_t bytes_da_matriz = celulas_da_matriz * sizeof rede->matriz_de_adjacencia[0][0];
    size_t bytes_da_lista = (size_t)vertices * sizeof rede->lista_de_adjacencia[0] +
                            (size_t)arestas * sizeof(Estrada);
    double densidade = vertices > 1
                           ? (double)arestas / ((double)vertices * (double)(vertices - 1))
                           : 0.0;
    printf("\n--- Resumo de armazenamento ---\n");
    if (arestas == 0) {
        printf("Tipo da rede: direcionada (sem arestas)\n");
    } else if (rede_tem_todas_as_arestas_reciprocas(rede)) {
        printf("Tipo da rede: contém arestas nos dois sentidos (equivalente a não direcionado)\n");
    } else {
        printf("Tipo da rede: direcionada\n");
    }
    printf("V=%d, E=%d (arestas direcionadas), densidade=%.1f%%\n",
           vertices, arestas, densidade * 100.0);
    printf("Matriz ativa: %zu células x %zu bytes = %zu bytes.\n",
           celulas_da_matriz, sizeof rede->matriz_de_adjacencia[0][0], bytes_da_matriz);
    printf("Lista: %d ponteiros x %zu bytes + %d nós x %zu bytes = %zu bytes.\n",
           vertices, sizeof rede->lista_de_adjacencia[0], arestas, sizeof(Estrada), bytes_da_lista);
    printf("Nota: a matriz alocada dentro da struct reserva %zu bytes para até %d cidades.\n",
           sizeof rede->matriz_de_adjacencia, MAXIMO_DE_CIDADES);
    printf("\nAnálise:\n");
    printf("- A BFS explora por níveis; portanto, em grafo não ponderado encontra um caminho com o menor número de arestas. DFS segue um ramo e não garante esse mínimo.\n");
    printf("- BFS e DFS podem diferir porque a BFS termina um nível antes de aprofundar, enquanto a DFS segue recursivamente cada vizinho.\n");
    printf("- A matriz favorece grafos densos e consulta de aresta O(1), mas ocupa O(V²); sua BFS custa O(V²).\n");
    printf("- A lista favorece grafos esparsos, ocupa O(V+E) e permite BFS/DFS em O(V+E); vizinhos são visitados pelo número crescente da cidade.\n");
}

/* =====================================================================
 *  RELATÓRIO DE CONECTIVIDADE E CICLOS
 * ===================================================================== */

/*
 * percorrer_componente_de_alcance
 * O que faz: Percorre por BFS todos os vértices alcançáveis a partir do inicial.
 * Parâmetros: rede é o grafo; inicial é a origem; visitado marca o estado; ordem e quantidade recebem o resultado.
 * Retorno: nenhum.
 * Complexidade: O(V+E) no pior caso; usa uma fila circular FIFO manual.
 */
static void percorrer_componente_de_alcance(const RedeDeCidades *rede, int inicial,
                                            int *visitado, int *ordem, int *quantidade) {
    int fila[MAXIMO_DE_CIDADES];
    int inicio = 0;
    int fim = 0;
    int na_fila = 0;
    visitado[inicial] = 1;
    fila[fim] = inicial;
    fim = (fim + 1) % MAXIMO_DE_CIDADES;
    na_fila++;
    while (na_fila > 0) {
        int atual = fila[inicio];
        inicio = (inicio + 1) % MAXIMO_DE_CIDADES;
        na_fila--;
        ordem[(*quantidade)++] = atual;
        for (const Estrada *estrada = rede->lista_de_adjacencia[atual];
             estrada != NULL; estrada = estrada->proxima_estrada) {
            int vizinho = estrada->indice_da_cidade_de_destino;
            if (!visitado[vizinho]) {
                visitado[vizinho] = 1;
                fila[fim] = vizinho;
                fim = (fim + 1) % MAXIMO_DE_CIDADES;
                na_fila++;
            }
        }
    }
}

/*
 * detectar_ciclo_visitando
 * O que faz: Procura um ciclo direcionado usando DFS e as cores branco, cinza e preto.
 * Parâmetros: rede é o grafo; atual é o vértice explorado; cor guarda o estado de cada vértice.
 * Retorno: 1 se encontrar ciclo, ou 0 se o ramo não contiver ciclo.
 * Complexidade: O(V+E) no total; usa a pilha de chamadas da recursão.
 */
static int detectar_ciclo_visitando(const RedeDeCidades *rede, int atual, int *cor) {
    /* Cinza significa que este vértice ainda está ativo na pilha de chamadas. */
    cor[atual] = 1;
    for (const Estrada *estrada = rede->lista_de_adjacencia[atual];
         estrada != NULL; estrada = estrada->proxima_estrada) {
        int vizinho = estrada->indice_da_cidade_de_destino;
        if (cor[vizinho] == 1) {
            /* Uma aresta para vértice cinza fecha um ciclo direcionado. */
            return 1;
        }
        if (cor[vizinho] == 0 && detectar_ciclo_visitando(rede, vizinho, cor)) {
            return 1;
        }
    }
    /* Preto significa que o vértice e seus vizinhos terminaram de ser explorados. */
    cor[atual] = 2;
    return 0;
}

/*
 * executar_relatorio_de_conectividade
 * O que faz: Exibe graus, vértices isolados, coberturas de alcance e presença de ciclos.
 * Parâmetros: rede é o grafo analisado.
 * Retorno: nenhum.
 * Complexidade: O(V²+E), incluindo graus e buscas repetidas.
 */
static void executar_relatorio_de_conectividade(const RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades == 0) {
        printf("Grafo vazio: não há conectividade ou ciclos para analisar.\n");
        return;
    }
    int quantidade_de_arestas = contar_arestas_direcionadas(rede);
    printf("\n--- Graus dos vértices ---\n");
    for (int vertice = 0; vertice < rede->quantidade_de_cidades; vertice++) {
        int grau_de_saida = 0;
        int grau_de_entrada = 0;
        for (const Estrada *estrada = rede->lista_de_adjacencia[vertice];
             estrada != NULL; estrada = estrada->proxima_estrada) {
            grau_de_saida++;
        }
        for (int origem = 0; origem < rede->quantidade_de_cidades; origem++) {
            if (rede->matriz_de_adjacencia[origem][vertice] > 0.0) {
                grau_de_entrada++;
            }
        }
        printf("%s: saída=%d, entrada=%d%s\n", rede->nomes_das_cidades[vertice],
               grau_de_saida, grau_de_entrada,
               grau_de_saida + grau_de_entrada == 0 ? " (isolado)" : "");
    }

    int visitado[MAXIMO_DE_CIDADES] = {0};
    int ordem[MAXIMO_DE_CIDADES];
    int quantidade_de_componentes_de_busca = 0;
    printf("\n--- Componentes de alcance (BFS repetida nas arestas direcionadas) ---\n");
    for (int inicial = 0; inicial < rede->quantidade_de_cidades; inicial++) {
        if (!visitado[inicial]) {
            int quantidade = 0;
            quantidade_de_componentes_de_busca++;
            percorrer_componente_de_alcance(rede, inicial, visitado, ordem, &quantidade);
            printf("Busca %d: ", quantidade_de_componentes_de_busca);
            for (int posicao = 0; posicao < quantidade; posicao++) {
                printf("%s%s", rede->nomes_das_cidades[ordem[posicao]],
                       posicao + 1 < quantidade ? ", " : "\n");
            }
        }
    }
    printf("Buscas necessárias para cobrir todos os vértices: %d.\n",
           quantidade_de_componentes_de_busca);
    if (quantidade_de_arestas == 0) {
        printf("Não há arestas; cada vértice forma seu próprio grupo de alcance.\n");
    } else {
        printf("Em grafos direcionados, esses grupos são uma cobertura por alcance, não componentes fortemente conexas.\n");
    }

    int cores[MAXIMO_DE_CIDADES] = {0};
    int existe_ciclo = 0;
    for (int vertice = 0; vertice < rede->quantidade_de_cidades && !existe_ciclo; vertice++) {
        if (cores[vertice] == 0) {
            existe_ciclo = detectar_ciclo_visitando(rede, vertice, cores);
        }
    }
    printf("\nCiclo direcionado: %s (DFS com cores branco/cinza/preto).\n",
           existe_ciclo ? "SIM" : "NÃO");
    printf("Arestas recíprocas A -> B e B -> A contam como ciclo de tamanho 2; auto-laços são rejeitados no cadastro.\n");
    printf("Estrutura auxiliar: FILA (BFS) e PILHA DE CHAMADAS (DFS).\n");
}

/* =====================================================================
 *  FILA DE PRIORIDADE (HEAP MÍNIMA)
 * ===================================================================== */

/*
 * inicializar_fila_de_prioridade
 * O que faz: Aloca e inicializa uma heap mínima para a fila de prioridade.
 * Parâmetros: fila recebe a estrutura; capacidade_inicial define a capacidade inicial.
 * Retorno: nenhum.
 * Complexidade: O(capacidade_inicial) para alocar a memória.
 */
static void inicializar_fila_de_prioridade(FilaDePrioridade *fila, int capacidade_inicial) {
    fila->itens = malloc(sizeof(ItemDaFilaDePrioridade) * capacidade_inicial);
    if (fila->itens == NULL) {
        fprintf(stderr, "Memória insuficiente!\n");
        exit(EXIT_FAILURE);
    }
    fila->quantidade_de_itens = 0;
    fila->capacidade_total = capacidade_inicial;
}

/*
 * inserir_na_fila_de_prioridade
 * O que faz: Insere uma cidade na heap mínima, expandindo o vetor se necessário.
 * Parâmetros: fila é a heap; distancia_acumulada é a prioridade; indice_da_cidade identifica o vértice.
 * Retorno: nenhum.
 * Complexidade: O(log n) por inserção, amortizado quando o vetor precisa crescer.
 */
static void inserir_na_fila_de_prioridade(FilaDePrioridade *fila, double distancia_acumulada,
                                          int indice_da_cidade) {
    if (fila->quantidade_de_itens == fila->capacidade_total) {
        fila->capacidade_total *= 2;
        fila->itens = realloc(fila->itens, sizeof(ItemDaFilaDePrioridade) * fila->capacidade_total);
        if (fila->itens == NULL) {
            fprintf(stderr, "Memória insuficiente!\n");
            exit(EXIT_FAILURE);
        }
    }
    int posicao_atual = fila->quantidade_de_itens;
    fila->quantidade_de_itens++;
    while (posicao_atual > 0) {
        int posicao_do_pai = (posicao_atual - 1) / 2;
        if (fila->itens[posicao_do_pai].distancia_acumulada <= distancia_acumulada) {
            break;
        }
        fila->itens[posicao_atual] = fila->itens[posicao_do_pai];
        posicao_atual = posicao_do_pai;
    }
    fila->itens[posicao_atual].distancia_acumulada = distancia_acumulada;
    fila->itens[posicao_atual].indice_da_cidade = indice_da_cidade;
}

/*
 * remover_menor_item_da_fila
 * O que faz: Remove e devolve o item de menor distância da heap mínima.
 * Parâmetros: fila é a heap não vazia.
 * Retorno: item de menor distância acumulada.
 * Complexidade: O(log n).
 */
static ItemDaFilaDePrioridade remover_menor_item_da_fila(FilaDePrioridade *fila) {
    ItemDaFilaDePrioridade item_de_menor_distancia = fila->itens[0];
    fila->quantidade_de_itens--;
    ItemDaFilaDePrioridade ultimo_item = fila->itens[fila->quantidade_de_itens];

    int posicao_atual = 0;
    while (1) {
        int posicao_do_filho = 2 * posicao_atual + 1;
        if (posicao_do_filho >= fila->quantidade_de_itens) {
            break;
        }
        if (posicao_do_filho + 1 < fila->quantidade_de_itens &&
            fila->itens[posicao_do_filho + 1].distancia_acumulada < fila->itens[posicao_do_filho].distancia_acumulada) {
            posicao_do_filho++;
        }
        if (fila->itens[posicao_do_filho].distancia_acumulada >= ultimo_item.distancia_acumulada) {
            break;
        }
        fila->itens[posicao_atual] = fila->itens[posicao_do_filho];
        posicao_atual = posicao_do_filho;
    }
    if (fila->quantidade_de_itens > 0) {
        fila->itens[posicao_atual] = ultimo_item;
    }
    return item_de_menor_distancia;
}

/* =====================================================================
 *  ALGORITMO DE DIJKSTRA
 * ===================================================================== */

/*
 * calcular_menor_caminho
 * O que faz: Calcula as distâncias mínimas ponderadas desde a origem com Dijkstra.
 * Parâmetros: rede é o grafo; os índices indicam origem/destino; os vetores recebem distâncias e predecessores.
 * Retorno: 1 se o destino é alcançável, ou 0 caso contrário.
 * Complexidade: O((V+E) log E) com a heap mínima e as entradas atualizadas.
 */
static int calcular_menor_caminho(const RedeDeCidades *rede, int indice_da_cidade_de_origem,
                                  int indice_da_cidade_de_destino, double *distancias_minimas,
                                  int *cidade_anterior_no_caminho) {
    for (int indice_da_cidade = 0; indice_da_cidade < rede->quantidade_de_cidades; indice_da_cidade++) {
        distancias_minimas[indice_da_cidade] = DISTANCIA_INFINITA;
        cidade_anterior_no_caminho[indice_da_cidade] = SEM_CIDADE_ANTERIOR;
    }
    distancias_minimas[indice_da_cidade_de_origem] = 0.0;

    FilaDePrioridade fila_de_cidades_a_visitar;
    inicializar_fila_de_prioridade(&fila_de_cidades_a_visitar, 64);
    inserir_na_fila_de_prioridade(&fila_de_cidades_a_visitar, 0.0, indice_da_cidade_de_origem);

    while (fila_de_cidades_a_visitar.quantidade_de_itens > 0) {
        ItemDaFilaDePrioridade item_atual = remover_menor_item_da_fila(&fila_de_cidades_a_visitar);
        int indice_da_cidade_atual = item_atual.indice_da_cidade;

        /* Entrada desatualizada: já existe um caminho melhor para esta cidade */
        if (item_atual.distancia_acumulada > distancias_minimas[indice_da_cidade_atual]) {
            continue;
        }
        if (indice_da_cidade_atual == indice_da_cidade_de_destino) {
            break;
        }
        for (const Estrada *estrada_atual = rede->lista_de_adjacencia[indice_da_cidade_atual];
             estrada_atual != NULL; estrada_atual = estrada_atual->proxima_estrada) {
            int indice_do_vizinho = estrada_atual->indice_da_cidade_de_destino;
            double nova_distancia = distancias_minimas[indice_da_cidade_atual] + estrada_atual->distancia_em_quilometros;
            if (nova_distancia < distancias_minimas[indice_do_vizinho]) {
                distancias_minimas[indice_do_vizinho] = nova_distancia;
                cidade_anterior_no_caminho[indice_do_vizinho] = indice_da_cidade_atual;
                inserir_na_fila_de_prioridade(&fila_de_cidades_a_visitar, nova_distancia, indice_do_vizinho);
            }
        }
    }
    free(fila_de_cidades_a_visitar.itens);
    return distancias_minimas[indice_da_cidade_de_destino] != DISTANCIA_INFINITA;
}

/* =====================================================================
 *  ARQUIVOS: SALVAR E CARREGAR
 * ===================================================================== */

/*
 * salvar_rede_em_arquivo
 * O que faz: Salva cidades e arestas direcionadas no formato texto C;/E;.
 * Parâmetros: rede contém os dados; nome_do_arquivo indica o destino.
 * Retorno: 0 em caso de sucesso ou -1 se o arquivo não puder ser aberto.
 * Complexidade: O(V+E), sem contar o custo proporcional à escrita dos nomes.
 */
static int salvar_rede_em_arquivo(const RedeDeCidades *rede, const char *nome_do_arquivo) {
    FILE *arquivo = fopen(nome_do_arquivo, "w");
    if (arquivo == NULL) {
        return -1;
    }
    for (int indice_da_cidade = 0; indice_da_cidade < rede->quantidade_de_cidades; indice_da_cidade++) {
        fprintf(arquivo, "C;%s\n", rede->nomes_das_cidades[indice_da_cidade]);
    }
    for (int indice_da_cidade = 0; indice_da_cidade < rede->quantidade_de_cidades; indice_da_cidade++) {
        for (const Estrada *estrada_atual = rede->lista_de_adjacencia[indice_da_cidade];
             estrada_atual != NULL; estrada_atual = estrada_atual->proxima_estrada) {
            fprintf(arquivo, "E;%s;%s;%.3f\n", rede->nomes_das_cidades[indice_da_cidade],
                    rede->nomes_das_cidades[estrada_atual->indice_da_cidade_de_destino],
                    estrada_atual->distancia_em_quilometros);
        }
    }
    fclose(arquivo);
    return 0;
}

/*
 * carregar_rede_de_arquivo
 * O que faz: Substitui a rede pelo conteúdo válido do arquivo e conta registros inválidos.
 * Parâmetros: rede recebe os dados; nome_do_arquivo indica a origem; quantidade_de_linhas_ignoradas recebe o total ignorado.
 * Retorno: quantidade de cidades carregadas ou -1 se o arquivo não abrir.
 * Complexidade: O(L + V² + E), além das buscas por nomes e destinos durante o carregamento.
 */
static int carregar_rede_de_arquivo(RedeDeCidades *rede, const char *nome_do_arquivo,
                                    int *quantidade_de_linhas_ignoradas) {
    FILE *arquivo = fopen(nome_do_arquivo, "r");
    if (arquivo == NULL) {
        return -1;
    }
    /* A rede existente só é limpa depois de confirmar que o arquivo abriu. */
    liberar_estradas_e_esvaziar_rede(rede);
    *quantidade_de_linhas_ignoradas = 0;

    char linha_lida[TAMANHO_MAXIMO_DA_LINHA];
    while (fgets(linha_lida, sizeof linha_lida, arquivo) != NULL) {
        linha_lida[strcspn(linha_lida, "\r\n")] = '\0';
        if (linha_lida[0] == '\0' || linha_lida[0] == '#') {
            continue;
        }
        char *tipo_do_registro = strtok(linha_lida, ";");
        if (tipo_do_registro != NULL && strcmp(tipo_do_registro, "C") == 0) {
            char *nome_da_cidade = strtok(NULL, ";");
            if (nome_da_cidade == NULL || cadastrar_cidade_na_rede(rede, nome_da_cidade) < 0) {
                (*quantidade_de_linhas_ignoradas)++;
            }
        } else if (tipo_do_registro != NULL && strcmp(tipo_do_registro, "E") == 0) {
            char *nome_da_cidade_de_origem = strtok(NULL, ";");
            char *nome_da_cidade_de_destino = strtok(NULL, ";");
            char *texto_da_distancia = strtok(NULL, ";");
            int indice_da_cidade_de_origem =
                (nome_da_cidade_de_origem != NULL) ? buscar_indice_da_cidade_pelo_nome(rede, nome_da_cidade_de_origem) : -1;
            int indice_da_cidade_de_destino =
                (nome_da_cidade_de_destino != NULL) ? buscar_indice_da_cidade_pelo_nome(rede, nome_da_cidade_de_destino) : -1;
            if (indice_da_cidade_de_origem < 0 || indice_da_cidade_de_destino < 0 ||
                indice_da_cidade_de_origem == indice_da_cidade_de_destino || texto_da_distancia == NULL) {
                (*quantidade_de_linhas_ignoradas)++;
                continue;
            }
            /* Converte estritamente a distância e ignora valores inválidos ou não positivos. */
            char *final_da_conversao;
            double distancia_em_quilometros = strtod(texto_da_distancia, &final_da_conversao);
            while (*final_da_conversao != '\0' && isspace((unsigned char)*final_da_conversao)) {
                final_da_conversao++;
            }
            if (texto_da_distancia[0] == '\0' || *final_da_conversao != '\0' ||
                !isfinite(distancia_em_quilometros) || distancia_em_quilometros <= 0.0) {
                (*quantidade_de_linhas_ignoradas)++;
                continue;
            }
            cadastrar_estrada_em_um_sentido(rede, indice_da_cidade_de_origem, indice_da_cidade_de_destino,
                                            distancia_em_quilometros);
        } else {
            (*quantidade_de_linhas_ignoradas)++;
        }
    }
    fclose(arquivo);
    return rede->quantidade_de_cidades;
}

/* =====================================================================
 *  OPÇÕES DO MENU
 * ===================================================================== */

/*
 * exibir_menu_principal
 * O que faz: Mostra as opções disponíveis no menu do programa.
 * Parâmetros: nenhum.
 * Retorno: nenhum.
 * Complexidade: O(1), pois imprime um conjunto fixo de linhas.
 */
static void exibir_menu_principal(void) {
    printf("\n======= ANÁLISE E EXPLORAÇÃO DE GRAFOS =======\n");
    printf("1. Cadastrar vértice (cidade)\n");
    printf("2. Cadastrar aresta (estrada)\n");
    printf("3. Exibir matriz de adjacência\n");
    printf("4. Exibir lista de adjacência\n");
    printf("5. Busca em largura (BFS)\n");
    printf("6. Busca em profundidade (DFS)\n");
    printf("7. Comparar representações\n");
    printf("8. Relatório de conectividade e ciclos\n");
    printf("9. Calcular menor rota (Dijkstra)\n");
    printf("10. Salvar dados em arquivo\n");
    printf("11. Carregar dados de arquivo\n");
    printf("12. Listar cidades e estradas\n");
    printf("13. Comparar caminho BFS x DFS\n");
    printf("14. Remover aresta (estrada)\n");
    printf("15. Remover vértice (cidade)\n");
    printf("0. Sair\n");
    printf("==============================================\n");
}

/*
 * exibir_cidades_numeradas
 * O que faz: Mostra as cidades com seus números de identificação.
 * Parâmetros: rede contém os vértices a exibir.
 * Retorno: nenhum.
 * Complexidade: O(V).
 */
static void exibir_cidades_numeradas(const RedeDeCidades *rede) {
    for (int indice_da_cidade = 0; indice_da_cidade < rede->quantidade_de_cidades; indice_da_cidade++) {
        printf("  %2d. %s\n", indice_da_cidade + 1, rede->nomes_das_cidades[indice_da_cidade]);
    }
}

/*
 * executar_cadastro_de_cidade
 * O que faz: Lê, valida e cadastra uma nova cidade, exibindo o resultado.
 * Parâmetros: rede é a estrutura modificada.
 * Retorno: nenhum.
 * Complexidade: O(V * N) na validação do nome.
 */
static void executar_cadastro_de_cidade(RedeDeCidades *rede) {
    char nome_digitado[TAMANHO_MAXIMO_DO_NOME];
    ler_texto_do_teclado("Nome da cidade: ", nome_digitado, sizeof nome_digitado);
    remover_espacos_das_pontas(nome_digitado);

    int resultado_do_cadastro = cadastrar_cidade_na_rede(rede, nome_digitado);
    if (resultado_do_cadastro == CIDADE_COM_NOME_INVALIDO) {
        printf("Nome inválido (não pode ser vazio nem conter ponto e vírgula).\n");
    } else if (resultado_do_cadastro == CIDADE_JA_CADASTRADA) {
        printf("Essa cidade já está cadastrada.\n");
    } else if (resultado_do_cadastro == LIMITE_DE_CIDADES_ATINGIDO) {
        printf("Limite de %d cidades atingido.\n", MAXIMO_DE_CIDADES);
    } else {
        printf("Cidade '%s' cadastrada com sucesso.\n", rede->nomes_das_cidades[resultado_do_cadastro]);
    }
}

/*
 * executar_cadastro_de_estrada
 * O que faz: Solicita origem, destino, distância e tipo de sentido antes de cadastrar a estrada.
 * Parâmetros: rede é o grafo modificado.
 * Retorno: nenhum.
 * Complexidade: O(grau de saída) para cadastrar cada sentido, além da leitura e validação.
 */
static void executar_cadastro_de_estrada(RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades < 2) {
        printf("Cadastre pelo menos duas cidades antes de criar uma estrada.\n");
        return;
    }
    printf("\nCidades disponíveis:\n");
    exibir_cidades_numeradas(rede);

    char texto_da_cidade_de_origem[TAMANHO_MAXIMO_DO_NOME];
    char texto_da_cidade_de_destino[TAMANHO_MAXIMO_DO_NOME];
    char resposta_sobre_mao_dupla[16];
    ler_texto_do_teclado("Cidade de origem (nome ou número): ", texto_da_cidade_de_origem, sizeof texto_da_cidade_de_origem);
    ler_texto_do_teclado("Cidade de destino (nome ou número): ", texto_da_cidade_de_destino, sizeof texto_da_cidade_de_destino);
    remover_espacos_das_pontas(texto_da_cidade_de_origem);
    remover_espacos_das_pontas(texto_da_cidade_de_destino);

    int indice_da_cidade_de_origem = localizar_cidade_digitada(rede, texto_da_cidade_de_origem);
    int indice_da_cidade_de_destino = localizar_cidade_digitada(rede, texto_da_cidade_de_destino);
    if (indice_da_cidade_de_origem < 0 || indice_da_cidade_de_destino < 0) {
        printf("Cidade não encontrada. Cadastre-a primeiro.\n");
        return;
    }
    if (indice_da_cidade_de_origem == indice_da_cidade_de_destino) {
        printf("A origem e o destino devem ser cidades diferentes.\n");
        return;
    }

    double distancia_em_quilometros;
    if (!ler_numero_positivo_do_teclado("Distância em quilômetros: ", &distancia_em_quilometros)) {
        printf("Distância inválida: informe um número maior que zero.\n");
        return;
    }
    printf("Estrada direcionada (->) cria só o sentido origem->destino; mão dupla (<->) cria os dois sentidos (grafo não direcionado).\n");
    int estrada_de_mao_dupla;
    while (1) {
        if (!ler_texto_do_teclado("A estrada é de mão dupla? (s/n): ", resposta_sobre_mao_dupla,
                                  sizeof resposta_sobre_mao_dupla)) {
            return;
        }
        remover_espacos_das_pontas(resposta_sobre_mao_dupla);
        if (strlen(resposta_sobre_mao_dupla) == 1) {
            resposta_sobre_mao_dupla[0] = (char)tolower((unsigned char)resposta_sobre_mao_dupla[0]);
            if (resposta_sobre_mao_dupla[0] == 's' || resposta_sobre_mao_dupla[0] == 'n') {
                break;
            }
        }
        printf("Resposta inválida. Digite 's' para mão dupla ou 'n' para somente um sentido.\n");
    }
    estrada_de_mao_dupla = resposta_sobre_mao_dupla[0] == 's';

    cadastrar_estrada_em_um_sentido(rede, indice_da_cidade_de_origem, indice_da_cidade_de_destino, distancia_em_quilometros);
    if (estrada_de_mao_dupla) {
        cadastrar_estrada_em_um_sentido(rede, indice_da_cidade_de_destino, indice_da_cidade_de_origem, distancia_em_quilometros);
    }
    printf("Estrada cadastrada: %s %s %s (%.1f km)\n", rede->nomes_das_cidades[indice_da_cidade_de_origem],
           estrada_de_mao_dupla ? "<->" : "->", rede->nomes_das_cidades[indice_da_cidade_de_destino],
           distancia_em_quilometros);
}

/*
 * solicitar_confirmacao
 * O que faz: Solicita uma resposta s/n e repete a pergunta até receber uma resposta válida.
 * Parâmetros: mensagem é o texto exibido ao usuário.
 * Retorno: 1 para sim, 0 para não ou -1 se a entrada terminar.
 * Complexidade: depende do número de respostas inválidas digitadas.
 */
static int solicitar_confirmacao(const char *mensagem) {
    char resposta[16];
    while (1) {
        if (!ler_texto_do_teclado(mensagem, resposta, sizeof resposta)) {
            return -1;
        }
        remover_espacos_das_pontas(resposta);
        if (strlen(resposta) == 1) {
            resposta[0] = (char)tolower((unsigned char)resposta[0]);
            if (resposta[0] == 's') {
                return 1;
            }
            if (resposta[0] == 'n') {
                return 0;
            }
        }
        printf("Resposta inválida. Digite 's' para sim ou 'n' para não.\n");
    }
}

/*
 * remover_estrada_em_um_sentido
 * O que faz: Remove da lista uma estrada direcionada e zera sua célula da matriz.
 * Parâmetros: rede é o grafo; indice_da_cidade_de_origem e indice_da_cidade_de_destino identificam a aresta.
 * Retorno: 1 se a estrada foi removida, ou 0 se não existia.
 * Complexidade: O(grau de saída da origem) na lista e O(1) na matriz.
 */
static int remover_estrada_em_um_sentido(RedeDeCidades *rede, int indice_da_cidade_de_origem,
                                         int indice_da_cidade_de_destino) {
    Estrada **ponteiro_para_estrada = &rede->lista_de_adjacencia[indice_da_cidade_de_origem];
    while (*ponteiro_para_estrada != NULL &&
           (*ponteiro_para_estrada)->indice_da_cidade_de_destino != indice_da_cidade_de_destino) {
        ponteiro_para_estrada = &(*ponteiro_para_estrada)->proxima_estrada;
    }
    if (*ponteiro_para_estrada == NULL) {
        return 0;
    }

    Estrada *estrada_a_remover = *ponteiro_para_estrada;
    *ponteiro_para_estrada = estrada_a_remover->proxima_estrada;
    free(estrada_a_remover);
    rede->matriz_de_adjacencia[indice_da_cidade_de_origem][indice_da_cidade_de_destino] = 0.0;
    return 1;
}

/*
 * remover_cidade_da_rede
 * O que faz: Remove um vértice, libera suas arestas, ajusta índices e reconstrói a matriz.
 * Parâmetros: rede é o grafo modificado; indice_da_cidade é o vértice removido.
 * Retorno: nenhum.
 * Complexidade: O(V+E) para limpar e ajustar as listas, mais O(V²) para reconstruir a matriz.
 */
static void remover_cidade_da_rede(RedeDeCidades *rede, int indice_da_cidade) {
    int quantidade_de_cidades_original = rede->quantidade_de_cidades;

    /* 1. Libera todos os nós das estradas que saem do vértice removido. */
    Estrada *estrada_atual = rede->lista_de_adjacencia[indice_da_cidade];
    while (estrada_atual != NULL) {
        Estrada *proxima_estrada = estrada_atual->proxima_estrada;
        free(estrada_atual);
        estrada_atual = proxima_estrada;
    }
    rede->lista_de_adjacencia[indice_da_cidade] = NULL;

    /* 2. Remove das demais listas as estradas que chegam ao vértice. */
    for (int origem = 0; origem < quantidade_de_cidades_original; origem++) {
        if (origem != indice_da_cidade) {
            while (remover_estrada_em_um_sentido(rede, origem, indice_da_cidade)) {
                /* Continua até não haver outra aresta para o vértice removido. */
            }
        }
    }

    /* 3. Desloca os nomes e os cabeçalhos das listas para preencher a posição removida. */
    for (int cidade = indice_da_cidade; cidade < quantidade_de_cidades_original - 1; cidade++) {
        memmove(rede->nomes_das_cidades[cidade], rede->nomes_das_cidades[cidade + 1],
                TAMANHO_MAXIMO_DO_NOME);
        rede->lista_de_adjacencia[cidade] = rede->lista_de_adjacencia[cidade + 1];
    }

    /* 4. Ajusta destinos e preserva a ordem crescente, pois todos os índices maiores diminuem igualmente. */
    for (int origem = 0; origem < quantidade_de_cidades_original - 1; origem++) {
        for (Estrada *estrada = rede->lista_de_adjacencia[origem];
             estrada != NULL; estrada = estrada->proxima_estrada) {
            if (estrada->indice_da_cidade_de_destino > indice_da_cidade) {
                estrada->indice_da_cidade_de_destino--;
            }
        }
    }

    /* 5. Reconstrói toda a matriz a partir das listas já ajustadas. */
    for (int origem = 0; origem < MAXIMO_DE_CIDADES; origem++) {
        for (int destino = 0; destino < MAXIMO_DE_CIDADES; destino++) {
            rede->matriz_de_adjacencia[origem][destino] = 0.0;
        }
    }
    int quantidade_de_cidades_resultante = quantidade_de_cidades_original - 1;
    for (int origem = 0; origem < quantidade_de_cidades_resultante; origem++) {
        for (Estrada *estrada = rede->lista_de_adjacencia[origem];
             estrada != NULL; estrada = estrada->proxima_estrada) {
            rede->matriz_de_adjacencia[origem][estrada->indice_da_cidade_de_destino] =
                estrada->distancia_em_quilometros;
        }
    }

    /* 6. Atualiza o tamanho ativo e limpa a última posição agora fora da rede. */
    rede->quantidade_de_cidades = quantidade_de_cidades_resultante;
    rede->lista_de_adjacencia[rede->quantidade_de_cidades] = NULL;
    rede->nomes_das_cidades[rede->quantidade_de_cidades][0] = '\0';
}

/*
 * executar_remocao_de_estrada
 * O que faz: Valida origem/destino, pergunta sobre o sentido inverso e remove as arestas escolhidas.
 * Parâmetros: rede é o grafo modificado.
 * Retorno: nenhum.
 * Complexidade: O(grau de saída da origem) por sentido removido.
 */
static void executar_remocao_de_estrada(RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades < 2) {
        printf("Cadastre pelo menos duas cidades antes de remover uma estrada.\n");
        return;
    }
    printf("\nCidades disponíveis:\n");
    exibir_cidades_numeradas(rede);

    char texto_da_origem[TAMANHO_MAXIMO_DO_NOME];
    char texto_do_destino[TAMANHO_MAXIMO_DO_NOME];
    if (!ler_texto_do_teclado("Cidade de origem (nome ou número): ", texto_da_origem,
                              sizeof texto_da_origem) ||
        !ler_texto_do_teclado("Cidade de destino (nome ou número): ", texto_do_destino,
                              sizeof texto_do_destino)) {
        return;
    }
    remover_espacos_das_pontas(texto_da_origem);
    remover_espacos_das_pontas(texto_do_destino);
    int origem = localizar_cidade_digitada(rede, texto_da_origem);
    int destino = localizar_cidade_digitada(rede, texto_do_destino);
    if (origem < 0 || destino < 0) {
        printf("Cidade de origem ou destino inexistente.\n");
        return;
    }
    if (origem == destino) {
        printf("A origem e o destino devem ser cidades diferentes.\n");
        return;
    }
    if (rede->matriz_de_adjacencia[origem][destino] <= 0.0) {
        printf("Não existe estrada de %s para %s.\n",
               rede->nomes_das_cidades[origem], rede->nomes_das_cidades[destino]);
        return;
    }

    int remover_sentido_inverso = solicitar_confirmacao(
        "Remover também o sentido inverso? (s/n): ");
    if (remover_sentido_inverso < 0) {
        return;
    }
    int sentido_inverso_existia = rede->matriz_de_adjacencia[destino][origem] > 0.0;
    char nome_da_origem[TAMANHO_MAXIMO_DO_NOME];
    char nome_do_destino[TAMANHO_MAXIMO_DO_NOME];
    strcpy(nome_da_origem, rede->nomes_das_cidades[origem]);
    strcpy(nome_do_destino, rede->nomes_das_cidades[destino]);

    if (!remover_estrada_em_um_sentido(rede, origem, destino)) {
        printf("Não existe estrada de %s para %s.\n", nome_da_origem, nome_do_destino);
        return;
    }
    int removeu_os_dois_sentidos = 0;
    if (remover_sentido_inverso && sentido_inverso_existia) {
        removeu_os_dois_sentidos = remover_estrada_em_um_sentido(rede, destino, origem);
    } else if (remover_sentido_inverso) {
        printf("Aviso: não existia estrada no sentido inverso; somente o sentido solicitado foi removido.\n");
    }

    printf("Estrada removida: %s %s %s\n", nome_da_origem,
           removeu_os_dois_sentidos ? "<->" : "->", nome_do_destino);
}

/*
 * executar_remocao_de_cidade
 * O que faz: Confirma e remove uma cidade e suas estradas, informa a contagem e exibe a renumeração.
 * Parâmetros: rede é o grafo modificado.
 * Retorno: nenhum.
 * Complexidade: O(V+E) para contar estradas incidentes, além da remoção do vértice.
 */
static void executar_remocao_de_cidade(RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades == 0) {
        printf("Grafo vazio: não há cidades para remover.\n");
        return;
    }
    printf("\nCidades disponíveis:\n");
    exibir_cidades_numeradas(rede);

    char texto_da_cidade[TAMANHO_MAXIMO_DO_NOME];
    if (!ler_texto_do_teclado("Cidade a remover (nome ou número): ", texto_da_cidade,
                              sizeof texto_da_cidade)) {
        return;
    }
    remover_espacos_das_pontas(texto_da_cidade);
    int indice_da_cidade = localizar_cidade_digitada(rede, texto_da_cidade);
    if (indice_da_cidade < 0) {
        printf("Cidade inexistente ou inválida.\n");
        return;
    }

    int quantidade_de_estradas_removidas = 0;
    for (Estrada *estrada = rede->lista_de_adjacencia[indice_da_cidade];
         estrada != NULL; estrada = estrada->proxima_estrada) {
        quantidade_de_estradas_removidas++;
    }
    for (int origem = 0; origem < rede->quantidade_de_cidades; origem++) {
        if (origem != indice_da_cidade) {
            for (Estrada *estrada = rede->lista_de_adjacencia[origem];
                 estrada != NULL; estrada = estrada->proxima_estrada) {
                if (estrada->indice_da_cidade_de_destino == indice_da_cidade) {
                    quantidade_de_estradas_removidas++;
                }
            }
        }
    }

    printf("Serão apagadas %d estrada(s) que saem da cidade ou chegam nela.\n",
           quantidade_de_estradas_removidas);
    int confirmar_remocao = solicitar_confirmacao("Confirma a remoção da cidade? (s/n): ");
    if (confirmar_remocao <= 0) {
        if (confirmar_remocao == 0) {
            printf("Remoção cancelada; a rede não foi alterada.\n");
        }
        return;
    }

    char nome_da_cidade_removida[TAMANHO_MAXIMO_DO_NOME];
    strcpy(nome_da_cidade_removida, rede->nomes_das_cidades[indice_da_cidade]);
    remover_cidade_da_rede(rede, indice_da_cidade);
    printf("Cidade '%s' removida junto com %d estrada(s).\n",
           nome_da_cidade_removida, quantidade_de_estradas_removidas);
    printf("As cidades seguintes foram renumeradas, quando aplicável:\n");
    if (rede->quantidade_de_cidades == 0) {
        printf("Nenhuma cidade cadastrada.\n");
    } else {
        exibir_cidades_numeradas(rede);
    }
}

/*
 * executar_listagem_da_rede
 * O que faz: Exibe cidades e estradas cadastradas em formato resumido.
 * Parâmetros: rede é o grafo consultado.
 * Retorno: nenhum.
 * Complexidade: O(V² * grau de saída) devido à consulta de cada par de cidades na lista.
 */
static void executar_listagem_da_rede(const RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades == 0) {
        printf("Nenhuma cidade cadastrada.\n");
        return;
    }
    printf("\n--- Cidades (%d) ---\n", rede->quantidade_de_cidades);
    exibir_cidades_numeradas(rede);

    printf("\n--- Estradas ---\n");
    int quantidade_de_estradas_listadas = 0;
    for (int indice_da_primeira_cidade = 0; indice_da_primeira_cidade < rede->quantidade_de_cidades; indice_da_primeira_cidade++) {
        for (int indice_da_segunda_cidade = indice_da_primeira_cidade + 1;
             indice_da_segunda_cidade < rede->quantidade_de_cidades; indice_da_segunda_cidade++) {
            double distancia_de_ida = obter_distancia_da_estrada(rede, indice_da_primeira_cidade, indice_da_segunda_cidade);
            double distancia_de_volta = obter_distancia_da_estrada(rede, indice_da_segunda_cidade, indice_da_primeira_cidade);
            const char *nome_da_primeira_cidade = rede->nomes_das_cidades[indice_da_primeira_cidade];
            const char *nome_da_segunda_cidade = rede->nomes_das_cidades[indice_da_segunda_cidade];

            if (distancia_de_ida != ESTRADA_INEXISTENTE && distancia_de_volta == distancia_de_ida) {
                printf("  %s <-> %s : %.1f km\n", nome_da_primeira_cidade, nome_da_segunda_cidade, distancia_de_ida);
                quantidade_de_estradas_listadas++;
            } else {
                if (distancia_de_ida != ESTRADA_INEXISTENTE) {
                    printf("  %s -> %s : %.1f km\n", nome_da_primeira_cidade, nome_da_segunda_cidade, distancia_de_ida);
                    quantidade_de_estradas_listadas++;
                }
                if (distancia_de_volta != ESTRADA_INEXISTENTE) {
                    printf("  %s -> %s : %.1f km\n", nome_da_segunda_cidade, nome_da_primeira_cidade, distancia_de_volta);
                    quantidade_de_estradas_listadas++;
                }
            }
        }
    }
    if (quantidade_de_estradas_listadas == 0) {
        printf("  Nenhuma estrada cadastrada.\n");
    }
}

/*
 * exibir_caminho_encontrado
 * O que faz: Exibe a sequência de cidades, o custo e um desenho do caminho calculado.
 * Parâmetros: rede contém os nomes; cidades_do_caminho e sua quantidade descrevem o trajeto; distancias_minimas contém os custos acumulados.
 * Retorno: nenhum.
 * Complexidade: O(k), onde k é a quantidade de cidades no caminho.
 */
static void exibir_caminho_encontrado(const RedeDeCidades *rede, const int *cidades_do_caminho,
                                      int quantidade_de_cidades_no_caminho, const double *distancias_minimas) {
    int indice_da_cidade_de_destino = cidades_do_caminho[quantidade_de_cidades_no_caminho - 1];

    printf("\nTrajeto: ");
    for (int posicao_no_caminho = 0; posicao_no_caminho < quantidade_de_cidades_no_caminho; posicao_no_caminho++) {
        printf("%s", rede->nomes_das_cidades[cidades_do_caminho[posicao_no_caminho]]);
        if (posicao_no_caminho < quantidade_de_cidades_no_caminho - 1) {
            printf(" -> ");
        }
    }
    printf("\nCusto total: %.1f km\n", distancias_minimas[indice_da_cidade_de_destino]);
    printf("Estradas percorridas: %d\n", quantidade_de_cidades_no_caminho - 1);

    printf("\nVisualização do caminho:\n\n");
    for (int posicao_no_caminho = 0; posicao_no_caminho < quantidade_de_cidades_no_caminho; posicao_no_caminho++) {
        int indice_da_cidade_atual = cidades_do_caminho[posicao_no_caminho];
        const char *marcador_da_cidade = "( )";
        if (posicao_no_caminho == 0) {
            marcador_da_cidade = "(O)";
        } else if (posicao_no_caminho == quantidade_de_cidades_no_caminho - 1) {
            marcador_da_cidade = "(D)";
        }
        printf("  %s %s", marcador_da_cidade, rede->nomes_das_cidades[indice_da_cidade_atual]);
        if (posicao_no_caminho > 0) {
            printf("   [acumulado: %.1f km]", distancias_minimas[indice_da_cidade_atual]);
        }
        printf("\n");

        if (posicao_no_caminho < quantidade_de_cidades_no_caminho - 1) {
            int indice_da_proxima_cidade = cidades_do_caminho[posicao_no_caminho + 1];
            double distancia_do_trecho = distancias_minimas[indice_da_proxima_cidade] - distancias_minimas[indice_da_cidade_atual];
            printf("   |\n   |  %.1f km\n   v\n", distancia_do_trecho);
        }
    }
    printf("\n  Legenda: (O) origem   (D) destino\n");
}

/*
 * executar_calculo_de_rota
 * O que faz: Lê origem/destino e exibe a rota de menor distância calculada por Dijkstra.
 * Parâmetros: rede é o grafo consultado.
 * Retorno: nenhum.
 * Complexidade: O((V+E) log E) para o cálculo com heap mínima.
 */
static void executar_calculo_de_rota(const RedeDeCidades *rede) {
    if (rede->quantidade_de_cidades < 2) {
        printf("Cadastre pelo menos duas cidades antes de calcular uma rota.\n");
        return;
    }
    printf("\nCidades disponíveis:\n");
    exibir_cidades_numeradas(rede);

    char texto_da_cidade_de_origem[TAMANHO_MAXIMO_DO_NOME];
    char texto_da_cidade_de_destino[TAMANHO_MAXIMO_DO_NOME];
    ler_texto_do_teclado("Cidade de origem (nome ou número): ", texto_da_cidade_de_origem, sizeof texto_da_cidade_de_origem);
    ler_texto_do_teclado("Cidade de destino (nome ou número): ", texto_da_cidade_de_destino, sizeof texto_da_cidade_de_destino);
    remover_espacos_das_pontas(texto_da_cidade_de_origem);
    remover_espacos_das_pontas(texto_da_cidade_de_destino);

    int indice_da_cidade_de_origem = localizar_cidade_digitada(rede, texto_da_cidade_de_origem);
    int indice_da_cidade_de_destino = localizar_cidade_digitada(rede, texto_da_cidade_de_destino);
    if (indice_da_cidade_de_origem < 0 || indice_da_cidade_de_destino < 0) {
        printf("Cidade não encontrada.\n");
        return;
    }
    if (indice_da_cidade_de_origem == indice_da_cidade_de_destino) {
        printf("A origem e o destino são a mesma cidade (custo 0.0 km).\n");
        return;
    }

    double distancias_minimas[MAXIMO_DE_CIDADES];
    int cidade_anterior_no_caminho[MAXIMO_DE_CIDADES];
    int existe_caminho = calcular_menor_caminho(rede, indice_da_cidade_de_origem, indice_da_cidade_de_destino,
                                                distancias_minimas, cidade_anterior_no_caminho);
    if (!existe_caminho) {
        printf("Não existe rota entre %s e %s.\n", rede->nomes_das_cidades[indice_da_cidade_de_origem],
               rede->nomes_das_cidades[indice_da_cidade_de_destino]);
        return;
    }

    /* Reconstrói o caminho do destino até a origem e depois inverte a ordem */
    int caminho_do_destino_para_a_origem[MAXIMO_DE_CIDADES];
    int quantidade_de_cidades_no_caminho = 0;
    for (int indice_da_cidade_atual = indice_da_cidade_de_destino; indice_da_cidade_atual != SEM_CIDADE_ANTERIOR;
         indice_da_cidade_atual = cidade_anterior_no_caminho[indice_da_cidade_atual]) {
        caminho_do_destino_para_a_origem[quantidade_de_cidades_no_caminho] = indice_da_cidade_atual;
        quantidade_de_cidades_no_caminho++;
    }
    int cidades_do_caminho[MAXIMO_DE_CIDADES];
    for (int posicao_no_caminho = 0; posicao_no_caminho < quantidade_de_cidades_no_caminho; posicao_no_caminho++) {
        cidades_do_caminho[posicao_no_caminho] =
            caminho_do_destino_para_a_origem[quantidade_de_cidades_no_caminho - 1 - posicao_no_caminho];
    }
    exibir_caminho_encontrado(rede, cidades_do_caminho, quantidade_de_cidades_no_caminho, distancias_minimas);
}

/*
 * executar_salvamento_em_arquivo
 * O que faz: Solicita um nome de arquivo e salva nele a rede atual.
 * Parâmetros: rede contém os dados a salvar.
 * Retorno: nenhum.
 * Complexidade: O(V+E), além da escrita dos registros.
 */
static void executar_salvamento_em_arquivo(const RedeDeCidades *rede) {
    char nome_do_arquivo[128];
    ler_texto_do_teclado("Nome do arquivo (Enter para '" NOME_DO_ARQUIVO_PADRAO "'): ", nome_do_arquivo,
                         sizeof nome_do_arquivo);
    remover_espacos_das_pontas(nome_do_arquivo);
    const char *arquivo_escolhido = (nome_do_arquivo[0] != '\0') ? nome_do_arquivo : NOME_DO_ARQUIVO_PADRAO;

    if (salvar_rede_em_arquivo(rede, arquivo_escolhido) == 0) {
        printf("Dados salvos em '%s'.\n", arquivo_escolhido);
    } else {
        printf("Erro: não foi possível gravar o arquivo '%s'.\n", arquivo_escolhido);
    }
}

/*
 * executar_carregamento_de_arquivo
 * O que faz: Solicita um arquivo, substitui a rede pelo conteúdo carregado e informa erros.
 * Parâmetros: rede recebe os dados do arquivo.
 * Retorno: nenhum.
 * Complexidade: proporcional ao tamanho do arquivo e às buscas realizadas durante o carregamento.
 */
static void executar_carregamento_de_arquivo(RedeDeCidades *rede) {
    char nome_do_arquivo[128];
    ler_texto_do_teclado("Nome do arquivo (Enter para '" NOME_DO_ARQUIVO_PADRAO "'): ", nome_do_arquivo,
                         sizeof nome_do_arquivo);
    remover_espacos_das_pontas(nome_do_arquivo);
    const char *arquivo_escolhido = (nome_do_arquivo[0] != '\0') ? nome_do_arquivo : NOME_DO_ARQUIVO_PADRAO;

    int quantidade_de_linhas_ignoradas = 0;
    int quantidade_de_cidades_carregadas = carregar_rede_de_arquivo(rede, arquivo_escolhido, &quantidade_de_linhas_ignoradas);
    if (quantidade_de_cidades_carregadas < 0) {
        printf("Erro: o arquivo '%s' não foi encontrado.\n", arquivo_escolhido);
        return;
    }
    printf("Dados carregados de '%s': %d cidades.", arquivo_escolhido, quantidade_de_cidades_carregadas);
    if (quantidade_de_linhas_ignoradas > 0) {
        printf(" (%d linha(s) inválida(s) ignorada(s))", quantidade_de_linhas_ignoradas);
    }
    printf("\n");
}

/* =====================================================================
 *  PROGRAMA PRINCIPAL
 * ===================================================================== */

/*
 * main
 * O que faz: Inicializa a rede, processa as opções do menu e libera recursos ao encerrar.
 * Parâmetros: nenhum.
 * Retorno: código de saída zero ao terminar normalmente.
 * Complexidade: depende das operações escolhidas pelo usuário.
 */
int main(void) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   /* para exibir acentos corretamente no Windows */
#endif

    RedeDeCidades rede_de_cidades;
    inicializar_rede_de_cidades(&rede_de_cidades);

    /* Se existir o arquivo padrão, carrega os dados automaticamente ao iniciar */
    FILE *arquivo_padrao = fopen(NOME_DO_ARQUIVO_PADRAO, "r");
    if (arquivo_padrao != NULL) {
        fclose(arquivo_padrao);
        int quantidade_de_linhas_ignoradas = 0;
        int quantidade_de_cidades_carregadas =
            carregar_rede_de_arquivo(&rede_de_cidades, NOME_DO_ARQUIVO_PADRAO, &quantidade_de_linhas_ignoradas);
        printf("Dados carregados automaticamente de '%s' (%d cidades).\n", NOME_DO_ARQUIVO_PADRAO,
               quantidade_de_cidades_carregadas);
    }

    int opcao_escolhida = -1;
    do {
        exibir_menu_principal();
        char texto_da_opcao[16];
        if (!ler_texto_do_teclado("Escolha uma opção: ", texto_da_opcao, sizeof texto_da_opcao)) {
            break;   /* fim da entrada de dados */
        }
        char *final_da_conversao;
        opcao_escolhida = (int)strtol(texto_da_opcao, &final_da_conversao, 10);
        if (texto_da_opcao[0] == '\0' || *final_da_conversao != '\0') {
            opcao_escolhida = -1;
        }

        switch (opcao_escolhida) {
            case 1: executar_cadastro_de_cidade(&rede_de_cidades); break;
            case 2: executar_cadastro_de_estrada(&rede_de_cidades); break;
            case 3: exibir_matriz_de_adjacencia(&rede_de_cidades); break;
            case 4: exibir_lista_de_adjacencia(&rede_de_cidades); break;
            case 5: executar_bfs_interativa(&rede_de_cidades); break;
            case 6: executar_dfs_interativa(&rede_de_cidades); break;
            case 7: executar_comparacao_de_representacoes(&rede_de_cidades); break;
            case 8: executar_relatorio_de_conectividade(&rede_de_cidades); break;
            case 9: executar_calculo_de_rota(&rede_de_cidades); break;
            case 10: executar_salvamento_em_arquivo(&rede_de_cidades); break;
            case 11: executar_carregamento_de_arquivo(&rede_de_cidades); break;
            case 12: executar_listagem_da_rede(&rede_de_cidades); break;
            case 13: executar_comparacao_de_caminhos(&rede_de_cidades); break;
            case 14: executar_remocao_de_estrada(&rede_de_cidades); break;
            case 15: executar_remocao_de_cidade(&rede_de_cidades); break;
            case 0: printf("Encerrando o programa. Até logo!\n"); break;
            default: printf("Opção inválida. Tente novamente.\n");
        }
    } while (opcao_escolhida != 0);

    liberar_estradas_e_esvaziar_rede(&rede_de_cidades);
    return 0;
}
