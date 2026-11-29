/*
 * ============================================================================ 
 *  Trabalho Prático - POTION SORT 
 *  Nome: Sabrina Teixeira da Silva
 *  Matricula: 26.1.4060
 * ============================================================================
 */
 

#define _DEFAULT_SOURCE   // Libera usleep() no Linux ao compilar com -std=c99 

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>      // Ativar cores/UTF-8, Sleep() e tamanho do console
#else
#include <unistd.h>       // usleep() 
#include <sys/ioctl.h>    // ioctl() para descobrir o tamanho do terminal 
#endif

/* CONSTANTES (podem ser globais, pois são constantes) */

#define CAPACIDADE        4              
#define FRASCOS_VAZIOS    2              
#define MAX_NOME          51             // 50 caracteres + '\0'              
#define MAX_RANKING       10             // Quant. maxima de jogadores no Ranking
#define TAM_LINHA         256            // Tamanho dos buffers de leitura 
#define ARQ_RANKING       "ranking.rnk"  // Arquivo binário do ranking        
#define EXT_JOGO          ".potion"      // Extensão dos jogos salvos         

// Layout da tela e formatação de texto 
#define LARGURA_TELA      72             // Largura (em colunas) das molduras 
#define NEGRITO           "\033[1m"      // Código ANSI: liga o negrito       
#define NORMAL            "\033[0m"      // Código ANSI: volta ao normal      

/* 
* Título "POTION SORT" desenhado com caracteres de bloco (2 linhas de altura, 40 colunas de largura). 
* Cada letra usa meios-blocos para ficar compacta. 
*/
#define TITULO_LINHA1     "█▀█ █▀█ ▀█▀ █ █▀█ █▄ █   █▀▀ █▀█ █▀█ ▀█▀"
#define TITULO_LINHA2     "█▀▀ █▄█  █  █ █▄█ █ ▀█   ▄▄█ █▄█ █▀▄  █ "
#define LARGURA_TITULO    40

#define NIVEL_FACIL       1
#define NIVEL_MEDIO       2
#define NIVEL_DIFICIL     3

/* 
 * Códigos de cor (paleta de 256 cores do terminal) para cada número de poção.
 * O índice 0 não é usado (0 significa "posição vazia").  
 */
static const int CODIGOS_COR[8] = { 0, 196, 46, 33, 226, 201, 51, 208 };

// Nomes das cores (usados na tela de ajuda), na mesma ordem acima.
static const char *NOMES_COR[8] = {
    "Vazio", "Vermelho", "Verde", "Azul", "Amarelo", "Rosa", "Ciano", "Laranja"
};

//TIPOS (structs) 

// Ranking é gravado diretamente no arquivo binário ranking.rnk 
typedef struct {
    char nome[51];
    int  nivel;        
    int  movimentos;  
} Ranking;

/*
 * Jogo: guarda todo estado de uma partida (nada de variáveis soltas).
 *
 * A matriz 'frascos' é alocada dinamicamente: frascos[f][p]
 *   f = índice do frasco (0 a num_frascos-1)  -> aparece como F1, F2, ...
 *   p = posição dentro do frasco, onde p = 0 é o FUNDO e
 *       p = CAPACIDADE-1 é o TOPO.
 * Valor 0 = posição vazia; 1..7 = tipo (cor) da poção.
 */
 
typedef struct {
    char  nome[MAX_NOME];  
    int   nivel;           
    int   movimentos;      // Número de jogadas já realizadas              
    int   num_cores;       // Quantidade de cores diferentes no nível
    int   num_frascos;     // Total de frascos (cheios + vazios)  
    int   ativo;           // 1 = há partida em andamento; 0 = não há    
    int **frascos;         // Matriz dinâmica [num_frascos][CAPACIDADE]  
} Jogo;

// FUNÇÕES DE TERMINAL E ENTRADA/SAÍDA 

/* Função q ativa o modo UTF-8 (para exibir ● e ○ e acentos) e o
 * processamento de códigos ANSI (para exibir as cores) no windows .
 */
 
void configurar_terminal(void) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);                       // UTF-8 na saída 
    HANDLE saida = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    if (saida != INVALID_HANDLE_VALUE && GetConsoleMode(saida, &modo)) {
        SetConsoleMode(saida, modo | 0x0004);        // ENABLE_VIRTUAL_TERMINAL_PROCESSING 
    }
#endif
}

/*Limpa o terminal usando códigos ANSI: apaga a tela, o histórico de rolagem
 * e leva o cursor para o canto esquerdo. */
void limpar_tela(void) {
    printf("\033[2J\033[3J\033[H");
    fflush(stdout);
}

// Pausa a execução por 'ms' milissegundos (funciona em Windows).
void esperar_ms(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep((useconds_t)ms * 1000);
#endif
}

/* Descobre quantas colunas e linhas o terminal possui no momento.
 * Se não for possível descobrir, assume o padrão 80x24. */
 
void obter_tamanho_terminal(int *colunas, int *linhas) {
    *colunas = 80;
    *linhas = 24;

#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        *colunas = info.srWindow.Right - info.srWindow.Left + 1;
        *linhas  = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
#else
    struct winsize tam;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &tam) == 0 && tam.ws_col > 0 && tam.ws_row > 0) {
        *colunas = tam.ws_col;
        *linhas = tam.ws_row;
    }
#endif
}

/* Conta quantos caracteres VISÍVEIS uma string UTF-8 possui. Letras com
 * acento ocupam 2 bytes, mas aparecem como 1 caractere na tela, então os
 * bytes de continuação (10xxxxxx) não entram na conta. */
 
int contar_caracteres(const char *texto) {
    int total = 0;
    int i;

    for (i = 0; texto[i] != '\0'; i++) {
        if (((unsigned char)texto[i] & 0xC0) != 0x80) {
            total++;
        }
    }
    return total;
}

/* Imprime o texto letra por letra, esperando 'atraso_ms' milissegundos
 * entre cada uma. .
 * Os bytes de um mesmo caractere acentuado são enviados juntos, para que
 * o acento não "quebre" no meio.
 */
void efeito_maquina_escrever(const char *texto, int atraso_ms) {
    int i;

    for (i = 0; texto[i] != '\0'; i++) {
        putchar(texto[i]);

        /* Só faz a pausa quando o próximo byte NÃO é continuação de UTF-8 */
        if (((unsigned char)texto[i + 1] & 0xC0) != 0x80) {
            fflush(stdout);
            if (texto[i] != ' ') {
                esperar_ms(atraso_ms);
            }
        }
    }
    fflush(stdout);
}

/* Imprime o texto 'simbolo' (um caractere ou símbolo UTF-8) 'vezes'.
 * Usada para fazer margens (espaços) e linhas (─, -).
 */
void imprimir_repetido(const char *simbolo, int vezes) {
    int i;
    for (i = 0; i < vezes; i++) {
        printf("%s", simbolo);
    }
}

/* Desenha o título "POTION SORT" em letras de bloco, em negrito, com uma
 * linha horizontal de cada lado (como na tela de jogo).
 *   recuo = espaços à esquerda (para centralizar no terminal)
 *   largura_linha = tamanho das linhas horizontais de cada lado do título.
 */
void imprimir_titulo(int recuo, int largura_linha) {
    // Linha de cima do título 
    imprimir_repetido(" ", recuo);
    printf(NEGRITO);
    imprimir_repetido(" ", largura_linha + 1);
    printf("%s\n", TITULO_LINHA1);
    printf(NORMAL);
    
    // Linha de baixo do título, com os traços dos dois lados 
    imprimir_repetido(" ", recuo);
    printf(NEGRITO);
    imprimir_repetido("─", largura_linha);
    printf(" %s ", TITULO_LINHA2);
    imprimir_repetido("─", largura_linha);
    printf(NORMAL "\n");
}

/* Tela de abertura: limpa o terminal, centraliza (na horizontal e na
 * vertical) a mensagem de boas-vindas em negrito, escrita com o efeito de
 * máquina de escrever, e logo abaixo mostra o título em letras de bloco.
 * Depois espera um instante antes de seguir para o menu.
 */
void exibir_boas_vindas(void) {
    const char *mensagem = "Seja bem-vindo ao jogo";
    const int largura_linha = 8;
    int colunas, linhas, i;
    int recuo_msg, recuo_titulo;

    obter_tamanho_terminal(&colunas, &linhas);

    recuo_msg = (colunas - contar_caracteres(mensagem)) / 2;
    recuo_titulo = (colunas - (2 * largura_linha + LARGURA_TITULO + 2)) / 2;
    if (recuo_msg < 0) {
        recuo_msg = 0;
    }
    if (recuo_titulo < 0) {
        recuo_titulo = 0;
    }

    limpar_tela();

    // Centralização vertical: o bloco todo tem 4 linhas de altura 
    for (i = 0; i < (linhas - 4) / 2; i++) {
        printf("\n");
    }

    // Mensagem de boas-vindas: centralizada, em negrito, "digitada" 
    imprimir_repetido(" ", recuo_msg);
    printf(NEGRITO);
    efeito_maquina_escrever(mensagem, 70);
    printf(NORMAL "\n\n");

    // Título em letras de bloco 
    imprimir_titulo(recuo_titulo, largura_linha);

    esperar_ms(1800);   
}

/* Lê uma linha inteira do teclado com fgets, remove o '\n' final e 
* descarta o excesso caso o usuário digite mais do que cabe no buffer.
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
        // A linha era maior que o buffer: descarta o resto até o ENTER 
        while ((c = getchar()) != '\n' && c != EOF) { }
    }

    // Remove o '\r' (caso o terminal envie CRLF, comum no Windows) 
    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\r') {
        buffer[len - 1] = '\0';
    }
    return 1;
}

// Remove espaços/tabs do início e do fim de uma string 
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

    // Desloca o conteúdo útil para o começo da string 
    for (i = 0; i <= fim - inicio; i++) {
        texto[i] = texto[inicio + i];
    }
    texto[fim - inicio + 1] = '\0';
}

/* Mostra "Pressione ENTER para voltar ao menu..." e espera o jogador
 * apertar ENTER. Usada ao fim das telas que retornam ao menu principal,
 * para que o jogador consiga ler as mensagens antes de a tela ser limpa.
 */
void pausar(void) {
    char lixo[TAM_LINHA];
    printf("\nPressione ENTER para voltar ao menu...");
    ler_linha(lixo, TAM_LINHA);
}

/* Faz uma pergunta de Sim/Não e repete até o usuário digitar S ou N.
 * Retorno: 1 para Sim, 0 para Não (ou se a entrada acabar). */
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

// FUNÇÕES AUXILIARES DE NÍVEL 

// Devolve o nome do nível por extenso (para exibir ao jogador).
const char *nome_do_nivel(int nivel) {
    switch (nivel) {
        case NIVEL_FACIL:   return "Fácil";
        case NIVEL_MEDIO:   return "Médio";
        case NIVEL_DIFICIL: return "Difícil";
        default:            return "?";
    }
}

/* Converte o nível numérico para a letra usada no arquivo salvo:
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

/* Faz o caminho contrário: converte 'F', 'M' ou 'D' no nível numérico.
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

// Define, na struct Jogo, quantas cores e quantos frascos o nível possui 

void configurar_nivel(Jogo *jogo, int nivel) {
    jogo->nivel = nivel;
    switch (nivel) {
        case NIVEL_FACIL:   jogo->num_cores = 3; break;
        case NIVEL_MEDIO:   jogo->num_cores = 5; break;
        default:            jogo->num_cores = 7; break;
    }
    jogo->num_frascos = jogo->num_cores + FRASCOS_VAZIOS;
}

// MEMÓRIA

/* Aloca dinamicamente a matriz [num_frascos][CAPACIDADE] (inicializada com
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
            // Se falhou no meio do caminho: libera o que já foi alocado 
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

/* Libera toda a memória dinâmica da partida e marca o jogo como inativo.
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

// LÓGICA DO JOGO 

/* Conta quantas unidades de líquido existem no frasco 'f' (0-based).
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

// Devolve a cor que está no topo do frasco 'f', ou 0 se vazio. 
int topo_frasco(const Jogo *jogo, int f) {
    int h = altura_frasco(jogo, f);
    return (h == 0) ? 0 : jogo->frascos[f][h - 1];
}

/* Condição de vitória: TODOS os frascos estão vazios OU cheios com quatro unidades iguais.
 * Retorno: 1 se o jogador venceu; 0 caso contrário. */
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

/* Gera a configuração inicial aleatória:
 *   1. Cria um vetor com cada cor repetida exatamente 4 vezes.
 *   2. Embaralha o vetor (algoritmo de Fisher-Yates).
 *   3. Distribui as poções nos primeiros frascos (cheios); os dois últimos
 *      frascos ficam vazios.
 *   4. Se por azar o sorteio já nascer resolvido, sorteia de novo.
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

    // Passo 1 
    for (i = 0; i < total; i++) {
        pocoes[i] = (i / CAPACIDADE) + 1;
    }

    do {
        // Passo 2
        for (i = total - 1; i > 0; i--) {
            j = rand() % (i + 1);
            tmp = pocoes[i];
            pocoes[i] = pocoes[j];
            pocoes[j] = tmp;
        }

        // Passo 3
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
        // Passo 4 
    } while (verificar_vitoria(jogo));

    free(pocoes);
    return 1;
}

/* Verifica se mover do frasco 'origem' para o 'destino' é permitido.
 * Se for inválido, escreve em 'mensagem' o motivo e devolve 0.
 */
int validar_movimento(const Jogo *jogo, int origem, int destino, char *mensagem) {
    int o = origem - 1;     // Converte para índices (0-based) 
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

/* Realiza a transferência de UMA unidade do topo da origem para o topo do
 * destino e incrementa o contador de movimentos.
 * Pré-condição: o movimento já foi validado por validar_movimento.
 * Parâmetros 'origem' e 'destino' são 1-based (como o jogador digitou).
 */
void executar_movimento(Jogo *jogo, int origem, int destino) {
    int o = origem - 1;
    int d = destino - 1;
    int ho = altura_frasco(jogo, o);   // Altura atual da origem  
    int hd = altura_frasco(jogo, d);   // Altura atual do destino

    jogo->frascos[d][hd] = jogo->frascos[o][ho - 1];  // Coloca no destino
    jogo->frascos[o][ho - 1] = 0;                     // Retira da origem  
    jogo->movimentos++;
}

// DESENHO DA TELA

/* Imprime UMA posição de frasco:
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

/* Desenha a linha de cima ou de baixo de uma moldura com a largura da tela.
 * Exemplo: desenhar_borda("┌", "┐") ou desenhar_borda("└", "┘").
 */
void desenhar_borda(const char *canto_esq, const char *canto_dir) {
    printf("%s", canto_esq);
    imprimir_repetido("─", LARGURA_TELA - 2);
    printf("%s\n", canto_dir);
}

/* Imprime uma linha de texto dentro de uma moldura, completando com espaços
 * até a borda direita. Se 'negrito' for 1, o texto sai em negrito.
 */
void linha_caixa(const char *texto, int negrito) {
    int espacos = (LARGURA_TELA - 4) - contar_caracteres(texto);

    printf("│ ");
    if (negrito) {
        printf(NEGRITO);
    }
    printf("%s", texto);
    if (negrito) {
        printf(NORMAL);
    }
    imprimir_repetido(" ", espacos > 0 ? espacos : 0);
    printf(" │\n");
}

/* Copia no máximo 'max' caracteres VISÍVEIS de 'origem' para 'destino' (sem cortar letras acentuadas ao meio). 
 * Usada para nomes muito longos não estragarem a moldura.
 */
void copiar_visiveis(char *destino, const char *origem, int max) {
    int visiveis = 0, i = 0, j = 0;

    while (origem[i] != '\0') {
        if (((unsigned char)origem[i] & 0xC0) != 0x80) {  /* Início de caractere */
            if (visiveis == max) {
                break;
            }
            visiveis++;
        }
        destino[j++] = origem[i++];
    }
    destino[j] = '\0';
}

// Imprime, centralizada dentro da moldura, a linha 
void linha_info(const Jogo *jogo) {
    char nome[MAX_NOME];
    const char *nivel = nome_do_nivel(jogo->nivel);
    int interno = LARGURA_TELA - 2;
    int visiveis, esq, dir;

    copiar_visiveis(nome, jogo->nome, 30);

    visiveis = contar_caracteres("Nível: ") + contar_caracteres(nivel) +
               contar_caracteres("   |   ") + contar_caracteres("Jogador: ") +
               contar_caracteres(nome);
    esq = (interno - visiveis) / 2;
    dir = interno - visiveis - esq;

    printf("│");
    imprimir_repetido(" ", esq);
    printf("Nível: " NEGRITO "%s" NORMAL "   |   Jogador: " NEGRITO "%s" NORMAL,
           nivel, nome);
    imprimir_repetido(" ", dir);
    printf("│\n");
}

/* Desenha a tela da partida:
 *   - título "POTION SORT" em letras de bloco;
 *   - moldura com o nível e o jogador (valores em negrito);
 *   - moldura com o lembrete de como jogar (título em negrito);
 *   - os frascos F1, F2, ... com as poções em círculos coloridos
 *     (a posição mais alta de cada frasco é o TOPO);
 *   - linha tracejada e o contador de movimentos.
 */
void desenhar_tabuleiro(const Jogo *jogo) {
    int f, linha, total, margem;

    // Título 
    imprimir_titulo(0, (LARGURA_TELA - LARGURA_TITULO - 2) / 2);

    // Moldura: nível e jogador 
    desenhar_borda("┌", "┐");
    linha_info(jogo);
    desenhar_borda("└", "┘");

    // Moldura: lembrete 
    desenhar_borda("┌", "┐");
    linha_caixa("Lembrete:", 1);
    linha_caixa("-> Digite 0 para voltar ao menu.", 0);
    linha_caixa("-> Separe origem e destino com espaço. Exemplo: 1 2.", 0);
    linha_caixa("-> O topo de cada frasco é a sua posição mais alta.", 0);
    desenhar_borda("└", "┘");
    printf("\n");

    // Frascos centralizados: cada um tem 5 colunas, com 3 de espaço entre eles 
    total = jogo->num_frascos * 5 + (jogo->num_frascos - 1) * 3;
    margem = (LARGURA_TELA - total) / 2;

    // Rótulos F1, F2, ... 
    imprimir_repetido(" ", margem);
    for (f = 0; f < jogo->num_frascos; f++) {
        printf(" F%d  ", f + 1);
        if (f < jogo->num_frascos - 1) {
            printf("   ");
        }
    }
    printf("\n");

    // Borda superior dos frascos 
    imprimir_repetido(" ", margem);
    for (f = 0; f < jogo->num_frascos; f++) {
        printf("┌───┐");
        if (f < jogo->num_frascos - 1) {
            printf("   ");
        }
    }
    printf("\n");

    // Conteúdo: de cima (topo) para baixo (fundo) 
    for (linha = 0; linha < CAPACIDADE; linha++) {
        imprimir_repetido(" ", margem);
        for (f = 0; f < jogo->num_frascos; f++) {
            printf("│ ");
            desenhar_pocao(jogo->frascos[f][CAPACIDADE - 1 - linha]);
            printf(" │");
            if (f < jogo->num_frascos - 1) {
                printf("   ");
            }
        }
        printf("\n");
    }

    // Borda inferior dos frascos 
    imprimir_repetido(" ", margem);
    for (f = 0; f < jogo->num_frascos; f++) {
        printf("└───┘");
        if (f < jogo->num_frascos - 1) {
            printf("   ");
        }
    }
    printf("\n");

    // Linha tracejada e contador de movimentos 
    imprimir_repetido("-", LARGURA_TELA);
    printf("\n");
    printf("Movimentos realizados: %d\n", jogo->movimentos);
}

/* Imprime um texto centralizado dentro de uma moldura (com as bordas │ │).
 * Se 'negrito' for 1, o texto sai em negrito.
 */
void linha_centralizada(const char *texto, int negrito) {
    int interno = LARGURA_TELA - 2;
    int visiveis = contar_caracteres(texto);
    int esq = (interno - visiveis) / 2;
    int dir = interno - visiveis - esq;

    if (esq < 0) {
        esq = 0;
    }
    if (dir < 0) {
        dir = 0;
    }

    printf("│");
    imprimir_repetido(" ", esq);
    if (negrito) {
        printf(NEGRITO);
    }
    printf("%s", texto);
    if (negrito) {
        printf(NORMAL);
    }
    imprimir_repetido(" ", dir);
    printf("│\n");
}

// Linha centralizada "Jogador: nome", com o nome em negrito.
void linha_jogador(const char *nome) {
    char curto[MAX_NOME];
    int interno = LARGURA_TELA - 2;
    int visiveis, esq, dir;

    copiar_visiveis(curto, nome, 30);
    visiveis = contar_caracteres("Jogador: ") + contar_caracteres(curto);
    esq = (interno - visiveis) / 2;
    dir = interno - visiveis - esq;

    printf("│");
    imprimir_repetido(" ", esq);
    printf("Jogador: " NEGRITO "%s" NORMAL, curto);
    imprimir_repetido(" ", dir);
    printf("│\n");
}

/* Linha de menu dentro da moldura, no formato "N - Descrição", com a letra
 * (ou número) da opção em negrito.
 */
void linha_opcao(char tecla, const char *descricao) {
    int visiveis = 1 + contar_caracteres(" - ") + contar_caracteres(descricao);
    int espacos = (LARGURA_TELA - 4) - visiveis;

    printf("│ " NEGRITO "%c" NORMAL " - %s", tecla, descricao);
    imprimir_repetido(" ", espacos > 0 ? espacos : 0);
    printf(" │\n");
}

/* Linha dentro da moldura no formato "Rótulo: texto", com o rótulo em
 * negrito e o texto em fonte normal.
 */
void linha_rotulo(const char *rotulo, const char *texto) {
    int visiveis = contar_caracteres(rotulo) + 1 + contar_caracteres(texto);
    int espacos = (LARGURA_TELA - 4) - visiveis;

    printf("│ " NEGRITO "%s" NORMAL " %s", rotulo, texto);
    imprimir_repetido(" ", espacos > 0 ? espacos : 0);
    printf(" │\n");
}

/* Linha de legenda de cores dentro da moldura: para cada número de 'itens'
 * mostra o círculo colorido seguido do nome da cor. */
void linha_cores(const int *itens, int qtd) {
    int i, visiveis = 0, espacos;

    for (i = 0; i < qtd; i++) {
        visiveis += 2 + contar_caracteres(NOMES_COR[itens[i]]);
        if (i < qtd - 1) {
            visiveis += 3;
        }
    }

    printf("│ ");
    for (i = 0; i < qtd; i++) {
        desenhar_pocao(itens[i]);
        printf(" %s", NOMES_COR[itens[i]]);
        if (i < qtd - 1) {
            printf("   ");
        }
    }
    espacos = (LARGURA_TELA - 4) - visiveis;
    imprimir_repetido(" ", espacos > 0 ? espacos : 0);
    printf(" │\n");
}

/* Cabeçalho padrão de TODAS as telas: limpa o terminal, desenha o título
 * "POTION SORT" em letras de bloco e uma moldura com o nome da tela
 * (em negrito).
 */
void exibir_cabecalho(const char *subtitulo) {
    limpar_tela();
    imprimir_titulo(0, (LARGURA_TELA - LARGURA_TITULO - 2) / 2);
    desenhar_borda("┌", "┐");
    linha_centralizada(subtitulo, 1);
    desenhar_borda("└", "┘");
}

/* Mostra o menu principal. Se 'mensagem' não for vazia (por exemplo, após
 * uma opção inválida), ela aparece logo acima do pedido de opção. */
void exibir_menu(const char *mensagem) {
    exibir_cabecalho("MENU PRINCIPAL");

    desenhar_borda("┌", "┐");
    linha_caixa("Comandos do jogo:", 1);
    linha_opcao('N', "Novo jogo");
    linha_opcao('C', "Carregar jogo salvo");
    linha_opcao('R', "Visualizar ranking");
    linha_opcao('S', "Salvar");
    linha_opcao('A', "Instruções");
    linha_opcao('X', "Sair");
    desenhar_borda("└", "┘");

    if (mensagem[0] != '\0') {
        printf(">> %s\n", mensagem);
    }
    printf("Escolha uma opção: ");
}

/* Mostra todas as instruções em UMA única tela: objetivo, como jogar,
 * regras de movimento, níveis de dificuldade e legenda das cores.
 */
void exibir_instrucoes(void) {
    const int cores_linha1[4] = { 1, 2, 3, 4 };
    const int cores_linha2[4] = { 5, 6, 7, 0 };

    exibir_cabecalho("INSTRUÇÕES");

    // Objetivo e como jogar 
    desenhar_borda("┌", "┐");
    linha_rotulo("Objetivo:", "deixe cada frasco vazio ou cheio com 4 unidades iguais.");
    linha_rotulo("Como jogar:", "digite origem e destino separados por espaço. Ex.: 1 4");
    linha_rotulo("Menu:", "digite 0 durante a partida para voltar ao menu principal.");
    desenhar_borda("└", "┘");

    // Regras de movimento 
    desenhar_borda("┌", "┐");
    linha_caixa("Regras (cada jogada move UMA unidade do topo):", 1);
    linha_caixa("1. Origem e destino devem existir e ser diferentes;", 0);
    linha_caixa("2. A origem não pode estar vazia;", 0);
    linha_caixa("3. O destino não pode estar cheio;", 0);
    linha_caixa("4. O destino deve estar vazio ou ter a mesma cor no topo.", 0);
    linha_caixa("Jogadas inválidas não são contadas.", 0);
    desenhar_borda("└", "┘");

    // Níveis e cores 
    desenhar_borda("┌", "┐");
    linha_caixa("Níveis de dificuldade:", 1);
    linha_opcao('1', "Fácil (3 cores, 5 frascos)");
    linha_opcao('2', "Médio (5 cores, 7 frascos)");
    linha_opcao('3', "Difícil (7 cores, 9 frascos)");
    linha_caixa("Cores:", 1);
    linha_cores(cores_linha1, 4);
    linha_cores(cores_linha2, 4);
    desenhar_borda("└", "┘");

    pausar();
}

// RANKING (arquivo binário)

/* Lê o arquivo binário ranking.rnk e preenche o vetor 'lista'.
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

/* Grava no arquivo binário os 'qtd' registros do vetor 'lista'.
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

/* Critério de ordenação do ranking:
 *   1º) menos movimentos é melhor;
 *   2º) em caso de empate, o nível mais difícil é melhor.
 * Retorno: 1 se 'a' é estritamente melhor que 'b'; 0 caso contrário. */
int melhor_que(Ranking a, Ranking b) {
    if (a.movimentos != b.movimentos) {
        return a.movimentos < b.movimentos;
    }
    return a.nivel > b.nivel;
}

/* Insere 'novo' no vetor já ordenado, mantendo a ordem e o limite de
 * MAX_RANKING posições (quem sai do top 10 é descartado).
 * Retorno: a posição obtida (1 a 10) ou 0 se não entrou no ranking.
 */
int inserir_ranking(Ranking lista[], int *qtd, Ranking novo) {
    int pos = *qtd;
    int ultimo, i;

    // Sobe enquanto o novo registro for melhor que o anterior 
    while (pos > 0 && melhor_que(novo, lista[pos - 1])) {
        pos--;
    }
    if (pos >= MAX_RANKING) {
        return 0;               // Ficou fora do top 10 
    }

    // Abre espaço deslocando os piores uma casa para baixo 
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

/* Chamada quando o jogador vence: monta o registro, insere no ranking,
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
        salvar_ranking(lista, qtd);   // Mantém o arquivo sempre atualizado 
    }
    return posicao;
}

/* Imprime 'texto' ocupando exatamente 'largura' caracteres visíveis
 * (corta se for maior, completa com espaços se for menor). 
 * Serve para alinhar colunas mesmo com letras acentuadas.
 */
void imprimir_campo(const char *texto, int largura) {
    char corte[MAX_NOME];

    copiar_visiveis(corte, texto, largura);
    printf("%s", corte);
    imprimir_repetido(" ", largura - contar_caracteres(corte));
}

/* Imprime uma linha da tabela do ranking, com as quatro colunas
 * (posição, nome, nível e movimentos) alinhadas dentro da moldura.
 */
void linha_ranking(const char *pos, const char *nome, const char *nivel,
                   const char *mov, int negrito) {
    printf("│ ");
    if (negrito) {
        printf(NEGRITO);
    }
    imprimir_campo(pos, 5);
    printf(" ");
    imprimir_campo(nome, 34);
    printf(" ");
    imprimir_campo(nivel, 10);
    printf(" ");
    imprimir_campo(mov, 14);
    if (negrito) {
        printf(NORMAL);
    }
    printf("   │\n");
}

// Mostra na tela a tabela com os melhores jogadores.
void exibir_ranking(void) {
    Ranking lista[MAX_RANKING];
    int qtd = carregar_ranking(lista);
    char pos[16], mov[16];
    int i;

    exibir_cabecalho("RANKING");

    desenhar_borda("┌", "┐");
    if (qtd == 0) {
        linha_centralizada("Ainda não há jogadores no ranking.", 0);
    } else {
        linha_ranking("Pos", "Nome", "Nível", "Movimentos", 1);
        desenhar_borda("├", "┤");
        for (i = 0; i < qtd; i++) {
            sprintf(pos, "%d", i + 1);
            sprintf(mov, "%d", lista[i].movimentos);
            linha_ranking(pos, lista[i].nome, nome_do_nivel(lista[i].nivel), mov, 0);
        }
    }
    desenhar_borda("└", "┘");
    pausar();
}

// SALVAR E CARREGAR PARTIDA (arquivo texto)

// Copia o nome digitado para 'destino' e acrescenta a extensão ".potion" automaticamente (caso o usuário ainda não a tenha digitado).

void montar_nome_arquivo(const char *digitado, char *destino, int tamanho) {
    size_t len = strlen(digitado);
    size_t ext = strlen(EXT_JOGO);

    strncpy(destino, digitado, tamanho - 1);
    destino[tamanho - 1] = '\0';

    if (len < ext || strcmp(digitado + len - ext, EXT_JOGO) != 0) {
        strncat(destino, EXT_JOGO, tamanho - strlen(destino) - 1);
    }
}

/* Grava a partida em arquivo texto no formato:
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

/* Confere se o conteúdo lido de um arquivo é um jogo coerente:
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
                return 0;                   // Número fora do permitido 
            }
            if (cor == 0) {
                achou_vazio = 1;
            } else {
                if (achou_vazio) {
                    return 0;               // Unidade "flutuando" 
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

/* Carrega uma partida salva e preenche a struct 'jogo' (que será alocada aqui).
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

    // Linhas 4 em diante: um frasco por linha 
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

// FLUXO DA PARTIDA

// Pede o nome do jogador (tela "NOVO JOGO") até que seja digitado algo não vazio.
void ler_nome(char *nome) {
    char mensagem[TAM_LINHA] = "";

    do {
        exibir_cabecalho("NOVO JOGO");
        printf("\n");
        if (mensagem[0] != '\0') {
            printf(">> %s\n", mensagem);
        }
        printf("Digite o seu nome: ");
        ler_linha(nome, MAX_NOME);
        aparar_espacos(nome);
        if (nome[0] == '\0') {
            strcpy(mensagem, "O nome não pode ser vazio!");
        }
    } while (nome[0] == '\0' && !feof(stdin));
}

// Mostra o jogador e as opções de nível e repete até o jogador digitar 1, 2 ou 3. Devolve o nível escolhido.
int ler_nivel(const char *nome) {
    char linha[TAM_LINHA];
    char mensagem[TAM_LINHA] = "";
    int nivel = 0;

    do {
        exibir_cabecalho("NOVO JOGO");

        desenhar_borda("┌", "┐");
        linha_jogador(nome);
        desenhar_borda("└", "┘");

        desenhar_borda("┌", "┐");
        linha_caixa("Escolha o nível de dificuldade:", 1);
        linha_opcao('1', "Fácil (3 cores, 5 frascos)");
        linha_opcao('2', "Médio (5 cores, 7 frascos)");
        linha_opcao('3', "Difícil (7 cores, 9 frascos)");
        desenhar_borda("└", "┘");

        if (mensagem[0] != '\0') {
            printf(">> %s\n", mensagem);
        }
        printf("Nível: ");
        ler_linha(linha, TAM_LINHA);
        aparar_espacos(linha);

        if (strlen(linha) == 1 && linha[0] >= '1' && linha[0] <= '3') {
            nivel = linha[0] - '0';
        } else {
            strcpy(mensagem, "Nível inválido! Digite 1, 2 ou 3.");
        }
    } while (nivel == 0 && !feof(stdin));

    return nivel;
}

/* Cria uma partida nova: pede nome e nível, aloca a memória, sorteia os
 * frascos e deixa o jogo ativo.
 * Retorno: 1 se tudo certo; 0 se houve falha de memória.
 */
int novo_jogo(Jogo *jogo) {
    ler_nome(jogo->nome);
    configurar_nivel(jogo, ler_nivel(jogo->nome));
    jogo->movimentos = 0;

    if (!alocar_frascos(jogo)) {
        printf(">> Erro: memória insuficiente!\n");
        return 0;
    }
    if (!gerar_jogo(jogo)) {
        liberar_jogo(jogo);
        printf(">> Erro: memória insuficiente!\n");
        return 0;
    }

    jogo->ativo = 1;
    return 1;
}

// Exibe a tela final de vitória, registra o resultado no ranking e encerra a partida (libera a memória).
void tratar_vitoria(Jogo *jogo) {
    char texto[TAM_LINHA];
    int posicao;

    limpar_tela();
    desenhar_tabuleiro(jogo);
    sprintf(texto, "Parabéns! Você ajudou o Alquimista! Você fez %d movimentos",
            jogo->movimentos);
    efeito_maquina_escrever(texto, 50);   /* Efeito de máquina de escrever */
    printf("\n");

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

/* Laço principal de uma partida. A cada rodada:
 *   - limpa a tela e desenha o tabuleiro;
 *   - mostra a mensagem da última jogada (caso tenha sido inválida);
 *   - lê "origem destino" e valida;
 *   - executa o movimento e verifica a vitória.
 * Se o jogador digitar 0 e confirmar, volta ao menu SEM encerrar a partida
 * (ela continua ativa para ser salva ou retomada).
 */
void jogar(Jogo *jogo) {
    char linha[TAM_LINHA];
    char mensagem[TAM_LINHA] = "";   // Mensagem de erro da última jogada 
    char extra;
    int origem, destino, lidos;

    while (jogo->ativo) {
        //1. Redesenha a tela 
        limpar_tela();
        desenhar_tabuleiro(jogo);

        if (mensagem[0] != '\0') {
            printf(">> %s\n", mensagem);
            mensagem[0] = '\0';
        }

        // 2. Lê a jogada 
        printf("Digite o próximo movimento: ");
        if (!ler_linha(linha, TAM_LINHA)) {
            return;                  //Entrada encerrada: sai da partida 
        }
        aparar_espacos(linha);

        // 3. Opção de voltar ao menu 
        if (strcmp(linha, "0") == 0) {
            if (ler_confirmacao("Deseja voltar ao menu principal")) {
                return;
            }
            continue;
        }

        // 4. Interpreta a entrada: precisa ser exatamente dois inteiros 
        lidos = sscanf(linha, "%d %d %c", &origem, &destino, &extra);
        if (lidos != 2) {
            strcpy(mensagem,
                   "Entrada inválida! Digite dois números separados por espaço (ex.: 1 2).");
            continue;
        }

        // 5. Valida e executa (jogada inválida não altera nada) 
        if (!validar_movimento(jogo, origem, destino, mensagem)) {
            continue;
        }
        executar_movimento(jogo, origem, destino);

        // 6. Verifica a condição de vitória 
        if (verificar_vitoria(jogo)) {
            tratar_vitoria(jogo);
        }
    }
}

// Opção 'S' do menu: pede o nome do arquivo e salva a partida atual.
void acao_salvar(const Jogo *jogo) {
    char digitado[TAM_LINHA];
    char arquivo[TAM_LINHA];

    exibir_cabecalho("SALVAR JOGO");
    printf("\n");

    if (!jogo->ativo) {
        printf(">> Não há jogo em andamento para salvar!\n");
        pausar();
        return;
    }

    printf("Digite o nome do arquivo (sem extensão): ");
    ler_linha(digitado, TAM_LINHA);
    aparar_espacos(digitado);

    if (digitado[0] == '\0') {
        printf(">> Nome de arquivo inválido!\n");
        pausar();
        return;
    }

    montar_nome_arquivo(digitado, arquivo, TAM_LINHA);
    if (salvar_jogo(jogo, arquivo)) {
        printf(">> Jogo salvo com sucesso em \"%s\"!\n", arquivo);
    } else {
        printf(">> Erro ao salvar o arquivo \"%s\"!\n", arquivo);
    }
    pausar();
}

/* Opção 'C' do menu: pede o nome do arquivo, carrega a partida e já
 * apresenta o jogo no estado armazenado.
 * Se já existir uma partida em andamento, pede confirmação antes de
 * descartá-la.
 */
void acao_carregar(Jogo *jogo) {
    char digitado[TAM_LINHA];
    char arquivo[TAM_LINHA];
    char erro[TAM_LINHA];
    Jogo carregado;

    exibir_cabecalho("CARREGAR JOGO");
    printf("\n");

    if (jogo->ativo &&
        !ler_confirmacao("Há um jogo em andamento. Deseja descartá-lo")) {
        return;
    }

    printf("Digite o nome do arquivo (sem extensão): ");
    ler_linha(digitado, TAM_LINHA);
    aparar_espacos(digitado);

    if (digitado[0] == '\0') {
        printf(">> Nome de arquivo inválido!\n");
        pausar();
        return;
    }

    montar_nome_arquivo(digitado, arquivo, TAM_LINHA);

    // Carrega primeiro numa struct temporária: se falhar, o jogo atual continua intacto. 
    if (!carregar_jogo(arquivo, &carregado, erro)) {
        printf(">> Erro: %s\n", erro);
        pausar();
        return;
    }

    liberar_jogo(jogo);   // Descarta a partida antiga (se houver)  
    *jogo = carregado;    // Assume a partida carregada             
    jogar(jogo);          // Apresenta o jogo no estado armazenado 
}

/* Opção 'N' do menu: inicia uma partida nova (confirmando antes se já
 * existe uma em andamento) e entra no laço do jogo. */
void acao_novo_jogo(Jogo *jogo) {
    if (jogo->ativo) {
        exibir_cabecalho("NOVO JOGO");
        printf("\n");
        if (!ler_confirmacao("Há um jogo em andamento. Deseja descartá-lo")) {
            return;
        }
    }

    liberar_jogo(jogo);
    if (novo_jogo(jogo)) {
        jogar(jogo);
    } else {
        pausar();
    }
}

/* Opção 'X' do menu: se houver partida em andamento, pergunta se o jogador
 * quer salvar antes de sair.
 * Retorno: 1 se o programa deve encerrar; 0 caso contrário. */
int acao_sair(Jogo *jogo) {
    if (jogo->ativo) {
        exibir_cabecalho("SAIR");
        printf("\n");
        if (ler_confirmacao("Deseja salvar o jogo antes de sair")) {
            acao_salvar(jogo);
        }
    }
    return 1;
}

// FUNÇÃO PRINCIPAL 
 
int main(void) {
    Jogo jogo;
    char linha[TAM_LINHA];
    char mensagem[TAM_LINHA] = "";   // Aviso mostrado no menu (ex.: opção inválida) 
    char opcao;
    int sair = 0;

    configurar_terminal();
    srand((unsigned int)time(NULL));

    // Estado inicial: nenhum jogo em andamento e nada alocado
    jogo.frascos = NULL;
    jogo.ativo = 0;
    jogo.num_frascos = 0;

    exibir_boas_vindas();   // Abertura com efeito de máquina de escrever 

    do {
        exibir_menu(mensagem);
        mensagem[0] = '\0';

        if (!ler_linha(linha, TAM_LINHA)) {
            opcao = 'X';             // Fim da entrada: encerra 
        } else {
            aparar_espacos(linha);
            // Só aceita um único caractere como opção 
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
                strcpy(mensagem, "Opção inválida! Escolha uma das letras do menu.");
                break;
        }
    } while (!sair);

    liberar_jogo(&jogo);   /* Garante que não haja vazamento de memória */
    exibir_cabecalho("Até a próxima, Alquimista!");
    printf("\n");
    return 0;
}