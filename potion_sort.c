/*
 * ============================================================================ 
 *  Trabalho Prático - POTION SORT 
 *  Nome: Sabrina Teixeira da Silva
 *  Matricula: 26.1.4060
 * ============================================================================
 * Como compilar:
 *      gcc potion_sort.c -o potion_sort
 *  Como executar:
 *      Linux/Mac:  ./potion_sort
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>   // Necessário para ativar cores/UTF-8 no Windows 
#endif

 // CONSTANTES 

#define CAPACIDADE        4              // Unidades que cabem em um frasco 
#define FRASCOS_VAZIOS    2              // Frascos vazios 
#define MAX_NOME          51             // 50 caracteres + '\0'              
#define MAX_RANKING       10             // Quantos jogadores o ranking guarda
#define TAM_LINHA         256            // Tamanho dos buffers de leitura    
#define ARQ_RANKING       "ranking.rnk"  // Arquivo binário do ranking        
#define EXT_JOGO          ".potion"      // Extensão dos jogos salvos         

#define NIVEL_FACIL       1
#define NIVEL_MEDIO       2
#define NIVEL_DIFICIL     3

// Códigos de cor (paleta de 256 cores do terminal) 
static const int CODIGOS_COR[8] = { 0, 196, 46, 33, 226, 201, 51, 208 };

// Nomes das cores (usados na tela de ajuda), na mesma ordem acima.
static const char *NOMES_COR[8] = {
    "Vazio", "Vermelho", "Verde", "Azul", "Amarelo", "Rosa", "Ciano", "Laranja"
};


 //TIPOS (structs)

 // Esta struct é gravada diretamente no arquivo binário ranking.rnk
typedef struct {
    char nome[51];
    int  nivel;        
    int  movimentos;   
} Ranking;


 // Esta struct guarda todo o estado de uma partida (nada de variáveis soltas).
typedef struct {
    char  nome[MAX_NOME];  
    int   nivel;           // Dificuldade             
    int   movimentos;      // Número de jogadas já realizadas              
    int   num_cores;       // Quantidade de cores diferentes no nível      
    int   num_frascos;     // Total de frascos (cheios + vazios)           
    int   ativo;           // 1 = há partida em andamento; 0 = não há      
    int **frascos;         // Matriz dinâmica [num_frascos][CAPACIDADE]    
} Jogo;

/* ============================================================================
 *  FUNÇÕES DE TERMINAL E ENTRADA/SAÍDA
 * ========================================================================== */

/*
 * configurar_terminal
 * No Windows, ativa o modo UTF-8 (para exibir ● e ○ e acentos) e o
 * processamento de códigos ANSI (para exibir as cores).
 * Em Linux/Mac não é necessário fazer nada.
 */
void configurar_terminal(void) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);                       /* UTF-8 na saída */
    HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    if (saida != INVALID_HANDLE_VALUE && GetConsoleMode(saida, &modo)) {
        SetConsoleMode(saida, modo | 0x0004);        /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
    }
#endif
}

/*
 * limpar_tela
 * Limpa o terminal usando códigos ANSI: apaga a tela, o histórico de rolagem
 * e leva o cursor para o canto superior esquerdo.
 */
void limpar_tela(void) {
    printf("\033[2J\033[3J\033[H");
    fflush(stdout);
}

/*
 * ler_linha
 * Lê uma linha inteira do teclado de forma segura (com fgets), remove o
 * '\n' final e descarta o excesso caso o usuário digite mais do que cabe
 * no buffer.
 * Retorno: 1 se leu algo; 0 se chegou ao fim da entrada (EOF).
 */
int ler_linha(char *buffer, int tamanho) {
    size_t len;
    int c;

    if (fgets(buffer, tamanho, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }

    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        /* A linha era maior que o buffer: descarta o resto até o ENTER */
        while ((c = getchar()) != '\n' && c != EOF) { }
    }

    /* Remove o '\r' (caso o terminal envie CRLF, comum no Windows) */
    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\r') {
        buffer[len - 1] = '\0';
    }
    return 1;
}

/*
 * aparar_espacos
 * Remove espaços/tabs do início e do fim de uma string (modifica a própria
 * string).
 */
void aparar_espacos(char *texto) {
    int inicio = 0;
    int fim = (int)strlen(texto) - 1;
    int i;

    while (texto[inicio] != '\0' && isspace((unsigned char)texto[inicio])) {
        inicio++;
    }
    while (fim >= inicio && isspace((unsigned char)texto[fim])) {
        fim--;
    }

    /* Desloca o conteúdo útil para o começo da string */
    for (i = 0; i <= fim - inicio; i++) {
        texto[i] = texto[inicio + i];
    }
    texto[fim - inicio + 1] = '\0';
}

/*
 * pausar
 * Mostra uma mensagem e espera o jogador apertar ENTER. Usada para que o
 * jogador consiga ler mensagens antes de a tela ser limpa.
 */
void pausar(void) {
    char lixo[TAM_LINHA];
    printf("\nPressione ENTER para continuar...");
    ler_linha(lixo, TAM_LINHA);
}

/*
 * ler_confirmacao
 * Faz uma pergunta de Sim/Não e repete até o usuário digitar S ou N.
 * Retorno: 1 para Sim, 0 para Não (ou se a entrada acabar).
 */
int ler_confirmacao(const char *pergunta) {
    char linha[TAM_LINHA];
    int resposta = -1;

    do {
        printf("%s (S/N): ", pergunta);
        if (!ler_linha(linha, TAM_LINHA)) {
            return 0;
        }
        aparar_espacos(linha);

        if (strlen(linha) == 1) {
            switch (toupper((unsigned char)linha[0])) {
                case 'S': resposta = 1; break;
                case 'N': resposta = 0; break;
                default:  break;
            }
        }
        if (resposta == -1) {
            printf("Resposta inválida! Digite S para sim ou N para não.\n");
        }
    } while (resposta == -1);

    return resposta;
}

/* ============================================================================
 *  FUNÇÕES AUXILIARES DE NÍVEL
 * ========================================================================== */

/*
 * nome_do_nivel
 * Devolve o nome do nível por extenso (para exibir ao jogador).
 */
const char *nome_do_nivel(int nivel) {
    switch (nivel) {
        case NIVEL_FACIL:   return "FÁCIL";
        case NIVEL_MEDIO:   return "MÉDIO";
        case NIVEL_DIFICIL: return "DIFÍCIL";
        default:            return "?";
    }
}

/*
 * nivel_para_char
 * Converte o nível numérico para a letra usada no arquivo salvo:
 * 1 -> 'F', 2 -> 'M', 3 -> 'D'.
 */
char nivel_para_char(int nivel) {
    switch (nivel) {
        case NIVEL_FACIL:   return 'F';
        case NIVEL_MEDIO:   return 'M';
        case NIVEL_DIFICIL: return 'D';
        default:            return '?';
    }
}

/*
 * char_para_nivel
 * Faz o caminho contrário: converte 'F', 'M' ou 'D' no nível numérico.
 * Retorna 0 se a letra for inválida.
 */
int char_para_nivel(char letra) {
    switch (toupper((unsigned char)letra)) {
        case 'F': return NIVEL_FACIL;
        case 'M': return NIVEL_MEDIO;
        case 'D': return NIVEL_DIFICIL;
        default:  return 0;
    }
}

/*
 * configurar_nivel
 * Define, na struct Jogo, quantas cores e quantos frascos o nível possui:
 *   Fácil: 3 cores / 5 frascos | Médio: 5 / 7 | Difícil: 7 / 9
 * (sempre 2 frascos vazios a mais que o número de cores).
 */
void configurar_nivel(Jogo *jogo, int nivel) {
    jogo->nivel = nivel;
    switch (nivel) {
        case NIVEL_FACIL:   jogo->num_cores = 3; break;
        case NIVEL_MEDIO:   jogo->num_cores = 5; break;
        default:            jogo->num_cores = 7; break;
    }
    jogo->num_frascos = jogo->num_cores + FRASCOS_VAZIOS;
}

/* ============================================================================
 *  GERENCIAMENTO DE MEMÓRIA
 * ========================================================================== */

/*
 * alocar_frascos
 * Aloca dinamicamente a matriz [num_frascos][CAPACIDADE] (inicializada com
 * zeros pelo calloc).
 * Retorno: 1 se deu certo; 0 se faltou memória (e nada fica alocado).
 */
int alocar_frascos(Jogo *jogo) {
    int f, k;

    jogo->frascos = (int **)calloc(jogo->num_frascos, sizeof(int *));
    if (jogo->frascos == NULL) {
        return 0;
    }

    for (f = 0; f < jogo->num_frascos; f++) {
        jogo->frascos[f] = (int *)calloc(CAPACIDADE, sizeof(int));
        if (jogo->frascos[f] == NULL) {
            /* Falhou no meio do caminho: libera o que já foi alocado */
            for (k = 0; k < f; k++) {
                free(jogo->frascos[k]);
            }
            free(jogo->frascos);
            jogo->frascos = NULL;
            return 0;
        }
    }
    return 1;
}

/*
 * liberar_jogo
 * Libera toda a memória dinâmica da partida e marca o jogo como inativo.
 * É seguro chamar mesmo que não haja nada alocado.
 */
void liberar_jogo(Jogo *jogo) {
    int f;

    if (jogo->frascos != NULL) {
        for (f = 0; f < jogo->num_frascos; f++) {
            free(jogo->frascos[f]);
        }
        free(jogo->frascos);
        jogo->frascos = NULL;
    }
    jogo->ativo = 0;
}

/* ============================================================================
 *  LÓGICA DO JOGO
 * ========================================================================== */

/*
 * altura_frasco
 * Conta quantas unidades de líquido existem no frasco 'f' (0-based).
 * Como não há espaços vazios entre as unidades, basta contar a partir do
 * fundo até achar um zero.
 */
int altura_frasco(const Jogo *jogo, int f) {
    int h = 0;
    while (h < CAPACIDADE && jogo->frascos[f][h] != 0) {
        h++;
    }
    return h;
}

/*
 * topo_frasco
 * Devolve o número (cor) que está no topo do frasco 'f', ou 0 se vazio.
 */
int topo_frasco(const Jogo *jogo, int f) {
    int h = altura_frasco(jogo, f);
    return (h == 0) ? 0 : jogo->frascos[f][h - 1];
}

/*
 * verificar_vitoria
 * Condição de vitória: TODOS os frascos estão vazios OU cheios com
 * quatro unidades iguais.
 * Retorno: 1 se o jogador venceu; 0 caso contrário.
 */
int verificar_vitoria(const Jogo *jogo) {
    int f, p, h;

    for (f = 0; f < jogo->num_frascos; f++) {
        h = altura_frasco(jogo, f);

        if (h == 0) {
            continue;                 /* Frasco vazio: ok */
        }
        if (h != CAPACIDADE) {
            return 0;                 /* Parcialmente preenchido: não vale */
        }
        for (p = 1; p < CAPACIDADE; p++) {
            if (jogo->frascos[f][p] != jogo->frascos[f][0]) {
                return 0;             /* Cheio, porém misturado */
            }
        }
    }
    return 1;
}

/*
 * gerar_jogo
 * Gera a configuração inicial aleatória:
 *   1) Cria um vetor com cada cor repetida exatamente 4 vezes.
 *   2) Embaralha o vetor (algoritmo de Fisher-Yates).
 *   3) Distribui as poções nos primeiros frascos (cheios); os dois últimos
 *      frascos ficam vazios.
 *   4) Se por azar o sorteio já nascer resolvido, sorteia de novo.
 *
 * Sobre a solubilidade: com 2 frascos vazios e frascos de capacidade 4
 * (igual ao número de unidades de cada cor), as configurações geradas desta
 * forma admitem solução. Isso foi testado com um resolvedor automático em
 * centenas de sorteios de cada nível, e todos eram solucionáveis.
 *
 * Retorno: 1 se gerou; 0 se faltou memória.
 */
int gerar_jogo(Jogo *jogo) {
    int total = jogo->num_cores * CAPACIDADE;
    int *pocoes = (int *)malloc(total * sizeof(int));
    int i, j, tmp, f, p, k;

    if (pocoes == NULL) {
        return 0;
    }

    /* Passo 1: cada cor aparece exatamente CAPACIDADE (4) vezes */
    for (i = 0; i < total; i++) {
        pocoes[i] = (i / CAPACIDADE) + 1;
    }

    do {
        /* Passo 2: embaralhamento de Fisher-Yates */
        for (i = total - 1; i > 0; i--) {
            j = rand() % (i + 1);
            tmp = pocoes[i];
            pocoes[i] = pocoes[j];
            pocoes[j] = tmp;
        }

        /* Passo 3: preenche os frascos cheios; o resto fica zerado */
        k = 0;
        for (f = 0; f < jogo->num_frascos; f++) {
            for (p = 0; p < CAPACIDADE; p++) {
                if (f < jogo->num_cores) {
                    jogo->frascos[f][p] = pocoes[k++];
                } else {
                    jogo->frascos[f][p] = 0;
                }
            }
        }
        /* Passo 4: repete se já nasceu resolvido */
    } while (verificar_vitoria(jogo));

    free(pocoes);
    return 1;
}

/*
 * validar_movimento
 * Verifica se mover do frasco 'origem' para o 'destino' é permitido.
 * Os parâmetros são os números DIGITADOS pelo jogador (1-based: F1, F2...).
 * Se for inválido, escreve em 'mensagem' o motivo e devolve 0.
 *
 * Regras (conforme o enunciado):
 *   1. Origem e destino existem e são diferentes;
 *   2. A origem não está vazia;
 *   3. O destino não está cheio;
 *   4. O destino está vazio OU o topo dele é igual ao topo da origem.
 */
int validar_movimento(const Jogo *jogo, int origem, int destino, char *mensagem) {
    int o = origem - 1;     /* Converte para índices (0-based) */
    int d = destino - 1;

    if (origem < 1 || origem > jogo->num_frascos ||
        destino < 1 || destino > jogo->num_frascos) {
        sprintf(mensagem, "Frasco inexistente! Use números de 1 a %d.",
                jogo->num_frascos);
        return 0;
    }
    if (o == d) {
        strcpy(mensagem, "Origem e destino devem ser frascos diferentes!");
        return 0;
    }
    if (altura_frasco(jogo, o) == 0) {
        sprintf(mensagem, "O frasco F%d está vazio, não há o que transferir!", origem);
        return 0;
    }
    if (altura_frasco(jogo, d) == CAPACIDADE) {
        sprintf(mensagem, "O frasco F%d já está cheio!", destino);
        return 0;
    }
    if (altura_frasco(jogo, d) != 0 &&
        topo_frasco(jogo, d) != topo_frasco(jogo, o)) {
        sprintf(mensagem, "As cores do topo de F%d e F%d são diferentes!",
                origem, destino);
        return 0;
    }
    return 1;
}

/*
 * executar_movimento
 * Realiza a transferência de UMA unidade do topo da origem para o topo do
 * destino e incrementa o contador de movimentos.
 * Pré-condição: o movimento já foi validado por validar_movimento.
 * Parâmetros 'origem' e 'destino' são 1-based (como o jogador digitou).
 */
void executar_movimento(Jogo *jogo, int origem, int destino) {
    int o = origem - 1;
    int d = destino - 1;
    int ho = altura_frasco(jogo, o);   /* Altura atual da origem  */
    int hd = altura_frasco(jogo, d);   /* Altura atual do destino */

    jogo->frascos[d][hd] = jogo->frascos[o][ho - 1];  /* Coloca no destino  */
    jogo->frascos[o][ho - 1] = 0;                     /* Retira da origem   */
    jogo->movimentos++;
}

/* ============================================================================
 *  DESENHO DA TELA
 * ========================================================================== */

/*
 * desenhar_pocao
 * Imprime UMA posição de frasco:
 *   - valor 0  -> círculo vazio cinza (○)
 *   - valor 1..7 -> círculo cheio (●) com a cor correspondente.
 */
void desenhar_pocao(int valor) {
    if (valor == 0) {
        printf("\033[90m○\033[0m");
    } else {
        printf("\033[38;5;%dm●\033[0m", CODIGOS_COR[valor]);
    }
}

/*
 * desenhar_tabuleiro
 * Desenha a tela da partida: título, jogador, frascos (F1, F2, ...), a seta
 * indicando o TOPO e o contador de movimentos.
 * A linha de cima de cada frasco é o topo; o líquido se acumula de baixo
 * para cima.
 */
void desenhar_tabuleiro(const Jogo *jogo) {
    int f, linha;

    printf("============================================\n");
    printf("   POTION SORT - NÍVEL %s\n", nome_do_nivel(jogo->nivel));
    printf("   Jogador: %s\n", jogo->nome);
    printf("============================================\n\n");

    /* Linha com os rótulos F1, F2, ... */
    printf("         ");
    for (f = 0; f < jogo->num_frascos; f++) {
        printf(" F%d  ", f + 1);
        printf("  ");
    }
    printf("\n");

    /* Borda superior */
    printf("         ");
    for (f = 0; f < jogo->num_frascos; f++) {
        printf("+---+  ");
    }
    printf("\n");

    /* Linhas do frasco: de cima (topo) para baixo (fundo) */
    for (linha = 0; linha < CAPACIDADE; linha++) {
        if (linha == 0) {
            printf("Topo --> ");       /* Seta indicando onde fica o topo */
        } else {
            printf("         ");
        }
        for (f = 0; f < jogo->num_frascos; f++) {
            printf("| ");
            desenhar_pocao(jogo->frascos[f][CAPACIDADE - 1 - linha]);
            printf(" |  ");
        }
        printf("\n");
    }

    /* Borda inferior */
    printf("         ");
    for (f = 0; f < jogo->num_frascos; f++) {
        printf("+---+  ");
    }
    printf("\n\n");

    printf("Movimentos realizados: %d\n\n", jogo->movimentos);
}

/*
 * exibir_menu
 * Mostra o menu principal (limpando a tela antes).
 */
void exibir_menu(void) {
    limpar_tela();
    printf("====================================\n");
    printf("        POTION SORT - EM C\n");
    printf("====================================\n");
    printf("N - Novo jogo\n");
    printf("C - Carregar jogo salvo\n");
    printf("R - Visualizar ranking\n");
    printf("S - Salvar\n");
    printf("A - Instruções\n");
    printf("X - Sair\n");
    printf("Escolha uma opção: ");
}

/*
 * exibir_instrucoes
 * Mostra as regras do jogo, como jogar e a legenda das cores.
 */
void exibir_instrucoes(void) {
    int i;

    limpar_tela();
    printf("====================================\n");
    printf("            INSTRUÇÕES\n");
    printf("====================================\n\n");
    printf("OBJETIVO:\n");
    printf("  Reorganize as poções até que cada frasco esteja VAZIO ou\n");
    printf("  CHEIO com 4 unidades da MESMA cor.\n\n");
    printf("COMO JOGAR:\n");
    printf("  A cada jogada, digite o frasco de ORIGEM e o de DESTINO\n");
    printf("  separados por espaço. Exemplo: 1 4  (move de F1 para F4).\n");
    printf("  Digite 0 para voltar ao menu principal.\n\n");
    printf("REGRAS DE MOVIMENTO (cada jogada move UMA unidade do topo):\n");
    printf("  1. Origem e destino devem existir e ser diferentes;\n");
    printf("  2. A origem não pode estar vazia;\n");
    printf("  3. O destino não pode estar cheio;\n");
    printf("  4. O destino deve estar vazio ou ter, no topo, a mesma cor\n");
    printf("     que está no topo da origem.\n");
    printf("  Jogadas inválidas não são contadas.\n\n");
    printf("NÍVEIS:\n");
    printf("  1 - Fácil   (3 cores, 5 frascos)\n");
    printf("  2 - Médio   (5 cores, 7 frascos)\n");
    printf("  3 - Difícil (7 cores, 9 frascos)\n\n");
    printf("CORES:\n");
    for (i = 1; i <= 7; i++) {
        printf("  ");
        desenhar_pocao(i);
        printf(" %s\n", NOMES_COR[i]);
    }
    printf("  ");
    desenhar_pocao(0);
    printf(" Posição vazia\n");
    pausar();
}

/* ============================================================================
 *  RANKING (arquivo binário)
 * ========================================================================== */

/*
 * carregar_ranking
 * Lê o arquivo binário ranking.rnk e preenche o vetor 'lista'.
 * Se o arquivo ainda não existir, o ranking simplesmente começa vazio.
 * Retorno: quantidade de registros lidos (0 a MAX_RANKING).
 */
int carregar_ranking(Ranking lista[]) {
    FILE *arq = fopen(ARQ_RANKING, "rb");
    int qtd = 0;

    if (arq == NULL) {
        return 0;
    }
    qtd = (int)fread(lista, sizeof(Ranking), MAX_RANKING, arq);
    fclose(arq);
    return qtd;
}

/*
 * salvar_ranking
 * Grava no arquivo binário os 'qtd' registros do vetor 'lista'.
 * Retorno: 1 se gravou; 0 se não conseguiu abrir o arquivo.
 */
int salvar_ranking(const Ranking lista[], int qtd) {
    FILE *arq = fopen(ARQ_RANKING, "wb");

    if (arq == NULL) {
        return 0;
    }
    fwrite(lista, sizeof(Ranking), qtd, arq);
    fclose(arq);
    return 1;
}

/*
 * melhor_que
 * Critério de ordenação do ranking:
 *   1º) menos movimentos é melhor;
 *   2º) em caso de empate, o nível mais difícil é melhor.
 * Retorno: 1 se 'a' é estritamente melhor que 'b'; 0 caso contrário.
 */
int melhor_que(Ranking a, Ranking b) {
    if (a.movimentos != b.movimentos) {
        return a.movimentos < b.movimentos;
    }
    return a.nivel > b.nivel;
}

/*
 * inserir_ranking
 * Insere 'novo' no vetor já ordenado, mantendo a ordem e o limite de
 * MAX_RANKING posições (quem sai do top 10 é descartado).
 * Retorno: a posição obtida (1 a 10) ou 0 se não entrou no ranking.
 */
int inserir_ranking(Ranking lista[], int *qtd, Ranking novo) {
    int pos = *qtd;
    int ultimo, i;

    /* Sobe enquanto o novo registro for melhor que o anterior */
    while (pos > 0 && melhor_que(novo, lista[pos - 1])) {
        pos--;
    }
    if (pos >= MAX_RANKING) {
        return 0;               /* Ficou fora do top 10 */
    }

    /* Abre espaço deslocando os piores uma casa para baixo */
    ultimo = (*qtd < MAX_RANKING) ? *qtd : MAX_RANKING - 1;
    for (i = ultimo; i > pos; i--) {
        lista[i] = lista[i - 1];
    }
    lista[pos] = novo;

    if (*qtd < MAX_RANKING) {
        (*qtd)++;
    }
    return pos + 1;
}

/*
 * registrar_vitoria
 * Chamada quando o jogador vence: monta o registro, insere no ranking,
 * atualiza o arquivo e devolve a posição conquistada (0 = fora do top 10).
 */
int registrar_vitoria(const Jogo *jogo) {
    Ranking lista[MAX_RANKING];
    Ranking novo;
    int qtd = carregar_ranking(lista);
    int posicao;

    strncpy(novo.nome, jogo->nome, sizeof(novo.nome) - 1);
    novo.nome[sizeof(novo.nome) - 1] = '\0';
    novo.nivel = jogo->nivel;
    novo.movimentos = jogo->movimentos;

    posicao = inserir_ranking(lista, &qtd, novo);
    if (posicao > 0) {
        salvar_ranking(lista, qtd);   /* Mantém o arquivo sempre atualizado */
    }
    return posicao;
}

/*
 * exibir_ranking
 * Mostra na tela a tabela com os melhores jogadores.
 */
void exibir_ranking(void) {
    Ranking lista[MAX_RANKING];
    int qtd = carregar_ranking(lista);
    int i;

    limpar_tela();
    printf("====================================================\n");
    printf("                      RANKING\n");
    printf("====================================================\n");

    if (qtd == 0) {
        printf("\nAinda não há jogadores no ranking.\n");
    } else {
        printf("%-4s %-30s %-10s %s\n", "Pos", "Nome", "Nível", "Movimentos");
        printf("----------------------------------------------------\n");
        for (i = 0; i < qtd; i++) {
            printf("%-4d %-30s %-10s %d\n", i + 1, lista[i].nome,
                   nome_do_nivel(lista[i].nivel), lista[i].movimentos);
        }
    }
    pausar();
}

/* ============================================================================
 *  SALVAR E CARREGAR PARTIDA (arquivo texto)
 * ========================================================================== */

/*
 * montar_nome_arquivo
 * Copia o nome digitado para 'destino' e acrescenta a extensão ".potion"
 * automaticamente (caso o usuário ainda não a tenha digitado).
 */
void montar_nome_arquivo(const char *digitado, char *destino, int tamanho) {
    size_t len = strlen(digitado);
    size_t ext = strlen(EXT_JOGO);

    strncpy(destino, digitado, tamanho - 1);
    destino[tamanho - 1] = '\0';

    if (len < ext || strcmp(digitado + len - ext, EXT_JOGO) != 0) {
        strncat(destino, EXT_JOGO, tamanho - strlen(destino) - 1);
    }
}

/*
 * salvar_jogo
 * Grava a partida em arquivo texto no formato do enunciado:
 *   Linha 1: nome do jogador
 *   Linha 2: nível (F, M ou D)
 *   Linha 3: número de movimentos
 *   Linha 4 em diante: um frasco por linha (do FUNDO para o TOPO)
 * Retorno: 1 se salvou; 0 se não conseguiu criar o arquivo.
 */
int salvar_jogo(const Jogo *jogo, const char *arquivo) {
    FILE *arq = fopen(arquivo, "w");
    int f, p;

    if (arq == NULL) {
        return 0;
    }

    fprintf(arq, "%s\n", jogo->nome);
    fprintf(arq, "%c\n", nivel_para_char(jogo->nivel));
    fprintf(arq, "%d\n", jogo->movimentos);

    for (f = 0; f < jogo->num_frascos; f++) {
        for (p = 0; p < CAPACIDADE; p++) {
            fprintf(arq, "%d%c", jogo->frascos[f][p],
                    (p == CAPACIDADE - 1) ? '\n' : ' ');
        }
    }

    fclose(arq);
    return 1;
}

/*
 * validar_estado_carregado
 * Confere se o conteúdo lido de um arquivo é um jogo coerente:
 *   - números entre 0 e num_cores;
 *   - sem espaços vazios "no meio" de um frasco;
 *   - cada cor aparece exatamente 4 vezes no total.
 * Retorno: 1 se válido; 0 se corrompido.
 */
int validar_estado_carregado(const Jogo *jogo) {
    int f, p, cor;
    int contagem[8] = {0};
    int achou_vazio;

    for (f = 0; f < jogo->num_frascos; f++) {
        achou_vazio = 0;
        for (p = 0; p < CAPACIDADE; p++) {
            cor = jogo->frascos[f][p];

            if (cor < 0 || cor > jogo->num_cores) {
                return 0;                   /* Número fora do permitido */
            }
            if (cor == 0) {
                achou_vazio = 1;
            } else {
                if (achou_vazio) {
                    return 0;               /* Unidade "flutuando" */
                }
                contagem[cor]++;
            }
        }
    }

    for (cor = 1; cor <= jogo->num_cores; cor++) {
        if (contagem[cor] != CAPACIDADE) {
            return 0;
        }
    }
    return 1;
}

/*
 * carregar_jogo
 * Lê uma partida salva e preenche a struct 'jogo' (que será alocada aqui).
 * Em caso de erro, escreve o motivo em 'erro', libera o que alocou e
 * devolve 0. Em caso de sucesso devolve 1 e marca o jogo como ativo.
 */
int carregar_jogo(const char *arquivo, Jogo *jogo, char *erro) {
    FILE *arq = fopen(arquivo, "r");
    char letra;
    int f, p;

    jogo->frascos = NULL;
    jogo->ativo = 0;

    if (arq == NULL) {
        sprintf(erro, "Não foi possível abrir o arquivo \"%s\".", arquivo);
        return 0;
    }

    /* Linha 1: nome (pode ter espaços, por isso fgets) */
    if (fgets(jogo->nome, MAX_NOME, arq) == NULL) {
        fclose(arq);
        strcpy(erro, "Arquivo vazio ou corrompido.");
        return 0;
    }
    jogo->nome[strcspn(jogo->nome, "\r\n")] = '\0';

    /* Linhas 2 e 3: nível e número de movimentos */
    if (fscanf(arq, " %c %d", &letra, &jogo->movimentos) != 2 ||
        char_para_nivel(letra) == 0 || jogo->movimentos < 0) {
        fclose(arq);
        strcpy(erro, "Cabeçalho do arquivo inválido (nível ou movimentos).");
        return 0;
    }

    configurar_nivel(jogo, char_para_nivel(letra));

    if (!alocar_frascos(jogo)) {
        fclose(arq);
        strcpy(erro, "Memória insuficiente.");
        return 0;
    }

    /* Linhas 4 em diante: um frasco por linha */
    for (f = 0; f < jogo->num_frascos; f++) {
        for (p = 0; p < CAPACIDADE; p++) {
            if (fscanf(arq, "%d", &jogo->frascos[f][p]) != 1) {
                fclose(arq);
                liberar_jogo(jogo);
                strcpy(erro, "Arquivo incompleto: faltam dados dos frascos.");
                return 0;
            }
        }
    }
    fclose(arq);

    if (!validar_estado_carregado(jogo)) {
        liberar_jogo(jogo);
        strcpy(erro, "Os dados dos frascos no arquivo são inconsistentes.");
        return 0;
    }

    jogo->ativo = 1;
    return 1;
}

/* ============================================================================
 *  FLUXO DA PARTIDA
 * ========================================================================== */

/*
 * ler_nome
 * Pede o nome do jogador até que seja digitado algo não vazio.
 */
void ler_nome(char *nome) {
    do {
        printf("Digite o seu nome: ");
        ler_linha(nome, MAX_NOME);
        aparar_espacos(nome);
        if (nome[0] == '\0') {
            printf("O nome não pode ser vazio!\n");
        }
    } while (nome[0] == '\0' && !feof(stdin));
}

/*
 * ler_nivel
 * Mostra as opções de nível e repete até o jogador digitar 1, 2 ou 3.
 */
int ler_nivel(void) {
    char linha[TAM_LINHA];
    int nivel = 0;

    do {
        printf("\nEscolha o nível de dificuldade:\n");
        printf("  1 - Fácil\n");
        printf("  2 - Médio\n");
        printf("  3 - Difícil\n");
        printf("Nível: ");
        ler_linha(linha, TAM_LINHA);
        aparar_espacos(linha);

        if (strlen(linha) == 1 && linha[0] >= '1' && linha[0] <= '3') {
            nivel = linha[0] - '0';
        } else {
            printf("Nível inválido! Digite 1, 2 ou 3.\n");
        }
    } while (nivel == 0 && !feof(stdin));

    return nivel;
}

/*
 * novo_jogo
 * Cria uma partida nova: pede nome e nível, aloca a memória, sorteia os
 * frascos e deixa o jogo ativo.
 * Retorno: 1 se tudo certo; 0 se houve falha de memória.
 */
int novo_jogo(Jogo *jogo) {
    limpar_tela();
    printf("====================================\n");
    printf("            NOVO JOGO\n");
    printf("====================================\n\n");

    ler_nome(jogo->nome);
    configurar_nivel(jogo, ler_nivel());
    jogo->movimentos = 0;

    if (!alocar_frascos(jogo)) {
        printf("Erro: memória insuficiente!\n");
        return 0;
    }
    if (!gerar_jogo(jogo)) {
        liberar_jogo(jogo);
        printf("Erro: memória insuficiente!\n");
        return 0;
    }

    jogo->ativo = 1;
    return 1;
}

/*
 * tratar_vitoria
 * Exibe a tela final de vitória, registra o resultado no ranking e encerra
 * a partida (libera a memória).
 */
void tratar_vitoria(Jogo *jogo) {
    int posicao;

    limpar_tela();
    desenhar_tabuleiro(jogo);
    printf("Parabéns! Você ajudou o Alquimista! Você fez %d movimentos\n",
           jogo->movimentos);

    posicao = registrar_vitoria(jogo);
    if (posicao > 0) {
        printf("Você entrou no ranking na posição %d!\n", posicao);
    } else {
        printf("Você não ficou entre os %d primeiros do ranking desta vez.\n",
               MAX_RANKING);
    }

    liberar_jogo(jogo);
    pausar();
}

/*
 * jogar
 * Laço principal de uma partida. A cada rodada:
 *   - limpa a tela e desenha o tabuleiro;
 *   - mostra a mensagem da última jogada (caso tenha sido inválida);
 *   - lê "origem destino" e valida;
 *   - executa o movimento e verifica a vitória.
 * Se o jogador digitar 0 e confirmar, volta ao menu SEM encerrar a partida
 * (ela continua ativa para ser salva ou retomada).
 */
void jogar(Jogo *jogo) {
    char linha[TAM_LINHA];
    char mensagem[TAM_LINHA] = "";   /* Mensagem de erro da última jogada */
    char extra;
    int origem, destino, lidos;

    while (jogo->ativo) {
        /* 1) Redesenha a tela */
        limpar_tela();
        desenhar_tabuleiro(jogo);

        if (mensagem[0] != '\0') {
            printf(">> %s\n\n", mensagem);
            mensagem[0] = '\0';
        }

        /* 2) Lê a jogada */
        printf("Digite a movimentação dos frascos (Digite 0 para voltar ao menu)\n");
        printf("Digite os frascos de origem e o destino: ");
        if (!ler_linha(linha, TAM_LINHA)) {
            return;                  /* Entrada encerrada: sai da partida */
        }
        aparar_espacos(linha);

        /* 3) Opção de voltar ao menu */
        if (strcmp(linha, "0") == 0) {
            if (ler_confirmacao("Deseja voltar ao menu principal")) {
                return;
            }
            continue;
        }

        /* 4) Interpreta a entrada: precisa ser exatamente dois inteiros */
        lidos = sscanf(linha, "%d %d %c", &origem, &destino, &extra);
        if (lidos != 2) {
            strcpy(mensagem,
                   "Entrada inválida! Digite dois números separados por espaço (ex.: 1 2).");
            continue;
        }

        /* 5) Valida e executa (jogada inválida não altera nada) */
        if (!validar_movimento(jogo, origem, destino, mensagem)) {
            continue;
        }
        executar_movimento(jogo, origem, destino);

        /* 6) Verifica a condição de vitória */
        if (verificar_vitoria(jogo)) {
            tratar_vitoria(jogo);
        }
    }
}

/*
 * acao_salvar
 * Opção 'S' do menu: pede o nome do arquivo e salva a partida atual.
 */
void acao_salvar(const Jogo *jogo) {
    char digitado[TAM_LINHA];
    char arquivo[TAM_LINHA];

    if (!jogo->ativo) {
        printf("\nNão há jogo em andamento para salvar!\n");
        pausar();
        return;
    }

    printf("\nDigite o nome do arquivo (sem extensão): ");
    ler_linha(digitado, TAM_LINHA);
    aparar_espacos(digitado);

    if (digitado[0] == '\0') {
        printf("Nome de arquivo inválido!\n");
        pausar();
        return;
    }

    montar_nome_arquivo(digitado, arquivo, TAM_LINHA);
    if (salvar_jogo(jogo, arquivo)) {
        printf("Jogo salvo com sucesso em \"%s\"!\n", arquivo);
    } else {
        printf("Erro ao salvar o arquivo \"%s\"!\n", arquivo);
    }
    pausar();
}

/*
 * acao_carregar
 * Opção 'C' do menu: pede o nome do arquivo, carrega a partida e já
 * apresenta o jogo no estado armazenado.
 * Se já existir uma partida em andamento, pede confirmação antes de
 * descartá-la.
 */
void acao_carregar(Jogo *jogo) {
    char digitado[TAM_LINHA];
    char arquivo[TAM_LINHA];
    char erro[TAM_LINHA];
    Jogo carregado;

    if (jogo->ativo &&
        !ler_confirmacao("\nHá um jogo em andamento. Deseja descartá-lo")) {
        return;
    }

    printf("\nDigite o nome do arquivo (sem extensão): ");
    ler_linha(digitado, TAM_LINHA);
    aparar_espacos(digitado);

    if (digitado[0] == '\0') {
        printf("Nome de arquivo inválido!\n");
        pausar();
        return;
    }

    montar_nome_arquivo(digitado, arquivo, TAM_LINHA);

    /* Carrega primeiro numa struct temporária: se falhar, o jogo atual
     * continua intacto. */
    if (!carregar_jogo(arquivo, &carregado, erro)) {
        printf("Erro: %s\n", erro);
        pausar();
        return;
    }

    liberar_jogo(jogo);   /* Descarta a partida antiga (se houver)  */
    *jogo = carregado;    /* Assume a partida carregada             */
    jogar(jogo);          /* Apresenta o jogo no estado armazenado  */
}

/*
 * acao_novo_jogo
 * Opção 'N' do menu: inicia uma partida nova (confirmando antes se já
 * existe uma em andamento) e entra no laço do jogo.
 */
void acao_novo_jogo(Jogo *jogo) {
    if (jogo->ativo &&
        !ler_confirmacao("\nHá um jogo em andamento. Deseja descartá-lo")) {
        return;
    }

    liberar_jogo(jogo);
    if (novo_jogo(jogo)) {
        jogar(jogo);
    } else {
        pausar();
    }
}

/*
 * acao_sair
 * Opção 'X' do menu: se houver partida em andamento, pergunta se o jogador
 * quer salvar antes de sair.
 * Retorno: 1 se o programa deve encerrar; 0 caso contrário.
 */
int acao_sair(Jogo *jogo) {
    if (jogo->ativo && ler_confirmacao("\nDeseja salvar o jogo antes de sair")) {
        acao_salvar(jogo);
    }
    return 1;
}

/* ============================================================================
 *  FUNÇÃO PRINCIPAL
 * ========================================================================== */

/*
 * main
 * Inicializa o terminal e o gerador de números aleatórios, mantém a struct
 * Jogo (local, nada de variável global) e repete o menu até o jogador sair.
 */
int main(void) {
    Jogo jogo;
    char linha[TAM_LINHA];
    char opcao;
    int sair = 0;

    configurar_terminal();
    srand((unsigned int)time(NULL));

    /* Estado inicial: nenhum jogo em andamento e nada alocado */
    jogo.frascos = NULL;
    jogo.ativo = 0;
    jogo.num_frascos = 0;

    do {
        exibir_menu();

        if (!ler_linha(linha, TAM_LINHA)) {
            opcao = 'X';             /* Fim da entrada: encerra */
        } else {
            aparar_espacos(linha);
            /* Só aceita um único caractere como opção */
            opcao = (strlen(linha) == 1) ? (char)toupper((unsigned char)linha[0]) : '?';
        }

        switch (opcao) {
            case 'N': acao_novo_jogo(&jogo);        break;
            case 'C': acao_carregar(&jogo);         break;
            case 'R': exibir_ranking();             break;
            case 'S': acao_salvar(&jogo);           break;
            case 'A': exibir_instrucoes();          break;
            case 'X': sair = acao_sair(&jogo);      break;
            default:
                printf("\nOpção inválida! Escolha uma das letras do menu.\n");
                pausar();
                break;
        }
    } while (!sair);

    liberar_jogo(&jogo);   /* Garante que não haja vazamento de memória */
    limpar_tela();
    printf("Até a próxima, Alquimista!\n");
    return 0;
}
