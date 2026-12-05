/*
 * ============================================================
 *  DUNGEON EXPLORER  -  Trabalho Final de Algoritmos e Programacao
 *  Desafio C: Da logica a criatividade
 * ============================================================
 *  Contexto: um aventureiro entra em uma masmorra abandonada em
 *  busca de um tesouro lendario. Ele precisa atravessar 3 salas,
 *  enfrentar monstros, coletar itens e derrotar o Guardiao.
 *
 *  Compilar:  gcc dungeon_explorer.c -o dungeon_explorer
 *  Executar:  ./dungeon_explorer
 *
 *  Conteudos aplicados (resumo):
 *   - struct ......... Classe, Personagem, Inimigo, Resultado
 *   - vetores ........ classes[] (3 classes) e inventario[] (5 espacos)
 *   - matriz ......... mapa[LINHAS][COLUNAS] (a masmorra)
 *   - por valor ...... mostrarStatus(Personagem), calcularDano(int),
 *                      iniciarCombate(..., Inimigo), mostrarResultado(Resultado)
 *   - por endereco ... Personagem *p, Resultado *ultima, int *lin, int *col
 *   - condicionais e repeticoes em todo o programa
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* ---------- Constantes do jogo (enum, sem #define) ---------- */
/* Tamanhos: usados para declarar a matriz e os vetores. */
enum {
    LINHAS = 7,           /* tamanho do mapa (com paredes) */
    COLUNAS = 21,
    CAPACIDADE = 5,       /* espacos do inventario */
    NUM_CLASSES = 3,
    TOTAL_SALAS = 3
};

/* Tipos de item guardados no inventario */
enum { VAZIO = 0, POCAO = 1, ESPADA = 2 };

/* Efeitos e recompensas */
enum { CURA_POCAO = 30, BONUS_ESPADA = 16, OURO_MOEDA = 20, OURO_TESOURO = 100 };

/* Identificador de cada classe (posicao no vetor classes[]) */
enum { GUERREIRO = 0, MAGO = 1, LADINO = 2 };

/* Como termina a exploracao de uma sala */
enum { MORREU = -1, DESISTIU = 0, PROXIMA_SALA = 1, VENCEU = 2 };

/* Como termina um combate */
enum { COMBATE_DERROTA = -1, COMBATE_FUGA = 0, COMBATE_VITORIA = 1 };

/* ---------- Structs ---------- */

/* Modelo de uma classe jogavel (guardado no vetor classes[]) */
typedef struct {
    char nome[20];
    int vida;
    int ataque;
    char habilidade[70];
} Classe;

/* O aventureiro controlado pelo jogador */
typedef struct {
    char nome[30];
    char classe[20];
    int idClasse;
    int vida;
    int vidaMax;
    int ataque;
    int ouro;
    int derrotados;
} Personagem;

/* Um inimigo (esqueleto, goblin ou guardiao) */
typedef struct {
    char nome[20];
    int vida;
    int ataque;
    int chefe;            /* 1 = guardiao (nao da para fugir) */
} Inimigo;

/* Estatisticas da ultima partida */
typedef struct {
    int jogou;            /* 0 = ainda nao houve partida */
    int fim;              /* VENCEU, MORREU ou DESISTIU */
    char nome[30];
    int derrotados;
    int ouro;
    int vidaRestante;
} Resultado;

/* ============================================================
 *  LEITURA E VALIDACAO DE ENTRADAS
 * ============================================================ */

/* Le uma linha inteira com seguranca. Se a entrada acabar (EOF), encerra. */
void lerLinha(char destino[], int tam) {
    int c;
    size_t n;
    if (fgets(destino, tam, stdin) == NULL) {
        printf("\nEntrada encerrada.\n");
        exit(0);
    }
    n = strlen(destino);
    if (n > 0 && destino[n - 1] == '\n') {
        destino[n - 1] = '\0';
    } else {
        /* linha maior que o buffer: descarta o que sobrou */
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
}

/* Le um inteiro entre minimo e maximo; repete ate o usuario acertar. */
int lerInteiro(int minimo, int maximo) {
    char linha[100], extra;
    int numero;
    while (1) {
        lerLinha(linha, sizeof linha);
        /* sscanf devolve 1 somente se leu UM numero e nada depois dele */
        if (sscanf(linha, "%d %c", &numero, &extra) == 1 &&
            numero >= minimo && numero <= maximo) {
            return numero;
        }
        printf("Opcao invalida. Tente novamente: ");
    }
}

/* Le um comando de uma letra (aceita maiuscula ou minuscula). */
char lerComando(void) {
    char linha[100];
    lerLinha(linha, sizeof linha);
    if (strlen(linha) != 1) return '?';
    return (char)toupper((unsigned char)linha[0]);
}

/* Le o nome do aventureiro e nao aceita nome vazio. */
void lerNome(char nome[], int tam) {
    int i, valido;
    while (1) {
        printf("Nome do aventureiro: ");
        lerLinha(nome, tam);
        valido = 0;
        for (i = 0; nome[i] != '\0'; i++) {
            if (nome[i] != ' ') valido = 1;
        }
        if (valido) return;
        printf("O nome nao pode ficar vazio.\n");
    }
}

/* Limpa a tela do terminal.
 * "clear" funciona no Linux/Mac e "cls" no Windows: o comando que nao existe
 * falha e o outro executa. */
void limparTela(void) {
    fflush(stdout);
    if (system("clear || cls") != 0) {
        printf("\n\n\n");   /* se nada funcionou, so afasta o texto antigo */
    }
}

/* Espera o jogador apertar Enter, para dar tempo de ler a mensagem. */
void pausar(void) {
    char lixo[100];
    printf("\nPressione Enter para continuar...");
    lerLinha(lixo, sizeof lixo);
}

/* ============================================================
 *  TELAS INFORMATIVAS
 * ============================================================ */

void comoJogar(void) {
    printf("\n===== COMO JOGAR =====\n");
    printf("Objetivo: atravesse 3 salas e derrote o Guardiao para pegar o tesouro.\n\n");
    printf("Movimento: digite W (cima), A (esquerda), S (baixo) ou D (direita) e Enter.\n");
    printf("Mapa: @ voce | M monstro | G guardiao | H pocao | E espada\n");
    printf("      $ ouro | D porta | T tesouro | # parede | . caminho\n\n");
    printf("A porta (D) so abre depois que todos os monstros da sala forem derrotados.\n");
    printf("Ao tocar em um inimigo comeca uma batalha por turnos:\n");
    printf("  1 Atacar | 2 Habilidade (1 vez por batalha) | 3 Pocao | 4 Fugir\n");
    printf("O inventario guarda ate %d itens. Pocao cura %d de vida; espada da +%d de ataque.\n",
           CAPACIDADE, CURA_POCAO, BONUS_ESPADA);
    printf("Se a vida chegar a zero, e Game Over.\n");
}

/* Percorre o vetor de classes e mostra os atributos de cada uma. */
void verClasses(Classe classes[]) {
    int i;
    printf("\n===== CLASSES =====\n");
    for (i = 0; i < NUM_CLASSES; i++) {
        printf("%d - %-10s Vida: %3d | Ataque: %2d\n", i + 1,
               classes[i].nome, classes[i].vida, classes[i].ataque);
        printf("    Habilidade: %s\n", classes[i].habilidade);
    }
}

/* Recebe o Personagem POR VALOR: so le os dados, nao altera o original. */
void mostrarStatus(Personagem p) {
    printf("\n--- STATUS ---\n");
    printf("Nome: %s (%s)\n", p.nome, p.classe);
    printf("Vida: %d/%d | Ataque: %d\n", p.vida, p.vidaMax, p.ataque);
    printf("Ouro: %d | Inimigos derrotados: %d\n", p.ouro, p.derrotados);
}

/* Recebe o Resultado POR VALOR (copia) e exibe a tela final. */
void mostrarResultado(Resultado r) {
    if (!r.jogou) {
        printf("\nNenhuma partida foi jogada ainda.\n");
        return;
    }
    if (r.fim == VENCEU)
        printf("\n########## VITORIA! ##########\nO Guardiao caiu e o tesouro e seu!\n");
    else if (r.fim == MORREU)
        printf("\n########## GAME OVER ##########\nA masmorra venceu desta vez...\n");
    else
        printf("\n###### AVENTURA ABANDONADA ######\n");
    printf("Aventureiro: %s\n", r.nome);
    printf("Inimigos derrotados: %d\n", r.derrotados);
    printf("Ouro coletado: %d\n", r.ouro);
    printf("Vida restante: %d\n", r.vidaRestante);
}

/* ============================================================
 *  INVENTARIO (vetor de 5 posicoes)
 * ============================================================ */

const char *nomeItem(int item) {
    if (item == POCAO) return "Pocao de vida";
    if (item == ESPADA) return "Espada";
    return "(vazio)";
}

void abrirInventario(int inv[]) {
    int i, usados = 0;
    for (i = 0; i < CAPACIDADE; i++) {
        if (inv[i] != VAZIO) usados++;
    }
    printf("\n--- INVENTARIO (%d/%d) ---\n", usados, CAPACIDADE);
    for (i = 0; i < CAPACIDADE; i++) {
        printf("%d - %s\n", i + 1, nomeItem(inv[i]));
    }
}

/* Coloca o item no primeiro espaco livre. Devolve 1 se coube, 0 se esta cheio. */
int adicionarItem(int inv[], int item) {
    int i;
    for (i = 0; i < CAPACIDADE; i++) {
        if (inv[i] == VAZIO) {
            inv[i] = item;
            return 1;
        }
    }
    return 0;
}

/* Usa a primeira pocao do inventario. Devolve 1 se usou, 0 se nao foi possivel. */
int usarPocao(Personagem *p, int inv[]) {
    int i;
    if (p->vida >= p->vidaMax) {
        printf("Sua vida ja esta cheia.\n");
        return 0;
    }
    for (i = 0; i < CAPACIDADE; i++) {
        if (inv[i] == POCAO) {
            inv[i] = VAZIO;
            p->vida += CURA_POCAO;               /* altera o original */
            if (p->vida > p->vidaMax) p->vida = p->vidaMax;
            printf("Voce bebeu uma pocao! Vida: %d/%d\n", p->vida, p->vidaMax);
            return 1;
        }
    }
    printf("Voce nao tem pocoes!\n");
    return 0;
}

/* Menu de uso de itens fora de combate. */
void utilizarItem(Personagem *p, int inv[]) {
    int escolha;
    abrirInventario(inv);
    printf("Qual item usar (1 a %d, 0 para cancelar)? ", CAPACIDADE);
    escolha = lerInteiro(0, CAPACIDADE);
    if (escolha == 0) return;
    if (inv[escolha - 1] == VAZIO) {
        printf("Esse espaco esta vazio.\n");
    } else if (inv[escolha - 1] == POCAO) {
        usarPocao(p, inv);
    } else if (inv[escolha - 1] == ESPADA) {
        p->ataque += BONUS_ESPADA;
        inv[escolha - 1] = VAZIO;
        printf("Voce empunhou a espada! Ataque agora: %d\n", p->ataque);
    }
}

/* ============================================================
 *  INIMIGOS E COMBATE
 * ============================================================ */

/* Devolve um Inimigo (struct) pronto para a sala indicada. */
Inimigo gerarMonstro(int sala) {
    Inimigo e;
    if (sala == 1) {
        strcpy(e.nome, "Esqueleto");
        e.vida = 40;
        e.ataque = 17;
    } else {
        strcpy(e.nome, "Goblin");
        e.vida = 50;
        e.ataque = 25;
    }
    e.chefe = 0;
    return e;
}

Inimigo gerarChefe(void) {
    Inimigo e;
    strcpy(e.nome, "Guardiao");
    e.vida = 100;
    e.ataque = 36;
    e.chefe = 1;
    return e;
}

/* Dano com pequena variacao aleatoria: base-3 ate base+3. Recebe int POR VALOR. */
int calcularDano(int base) {
    return base - 3 + rand() % 7;
}

/*
 * Batalha por turnos.
 * O inimigo chega POR VALOR (uma copia): a vida dele diminui so na copia.
 * O personagem chega POR ENDERECO: vida, ouro e contador sao alterados de verdade.
 */
int iniciarCombate(Personagem *p, int inv[], Inimigo e) {
    int acao, dano, d1, d2;
    int habilidadeUsada = 0, escudo = 0;

    while (p->vida > 0 && e.vida > 0) {
        limparTela();                      /* so a rodada atual fica na tela */
        printf("*** BATALHA contra %s (ataque %d) ***\n", e.nome, e.ataque);
        printf("\n%s: %d/%d PV   |   %s: %d PV\n", p->nome, p->vida, p->vidaMax, e.nome, e.vida);
        printf("1 - Atacar\n");
        printf("2 - Habilidade especial%s\n", habilidadeUsada ? " (ja usada)" : "");
        printf("3 - Usar pocao\n");
        printf("4 - Fugir\n");
        printf("Escolha: ");
        acao = lerInteiro(1, 4);

        switch (acao) {
            case 1:
                dano = calcularDano(p->ataque);
                e.vida -= dano;
                printf("Voce ataca e causa %d de dano!\n", dano);
                break;
            case 2:
                if (habilidadeUsada) {
                    printf("Voce ja usou a habilidade nesta batalha.\n");
                    pausar();
                    continue;              /* nao gasta o turno */
                }
                habilidadeUsada = 1;
                if (p->idClasse == GUERREIRO) {
                    escudo = 1;
                    printf("Escudo de Ferro! Voce se prepara para bloquear o ataque.\n");
                } else if (p->idClasse == MAGO) {
                    dano = calcularDano(p->ataque) * 2;
                    e.vida -= dano;
                    printf("Bola de Fogo! Dano de %d!\n", dano);
                } else {
                    d1 = calcularDano(p->ataque);
                    d2 = calcularDano(p->ataque);
                    e.vida -= d1 + d2;
                    printf("Golpe Duplo! %d + %d de dano!\n", d1, d2);
                }
                break;
            case 3:
                if (!usarPocao(p, inv)) {           /* sem pocao: nao gasta o turno */
                    pausar();
                    continue;
                }
                break;
            case 4:
                if (e.chefe) {
                    printf("O Guardiao bloqueia sua fuga!\n");
                } else if (rand() % 100 < 50) {
                    printf("Voce conseguiu fugir!\n");
                    pausar();
                    return COMBATE_FUGA;
                } else {
                    printf("A fuga falhou!\n");
                }
                break;
        }

        /* Turno do inimigo (somente se ainda estiver vivo) */
        if (e.vida > 0) {
            if (escudo) {
                printf("O escudo bloqueou o ataque de %s!\n", e.nome);
                escudo = 0;
            } else {
                dano = calcularDano(e.ataque);
                p->vida -= dano;
                printf("%s ataca e causa %d de dano!\n", e.nome, dano);
            }
        }
        pausar();                          /* le o que aconteceu antes de limpar */
    }

    if (p->vida <= 0) {
        p->vida = 0;
        return COMBATE_DERROTA;
    }
    p->derrotados++;
    printf("\nVoce derrotou %s!\n", e.nome);
    pausar();
    return COMBATE_VITORIA;
}

/* ============================================================
 *  MAPA (matriz) E EXPLORACAO
 * ============================================================ */

/* Sorteia posicoes livres ('.') do mapa e coloca 'qtd' simbolos. */
void colocarAleatorio(char mapa[][COLUNAS], char simbolo, int qtd) {
    int i, l, c;
    for (i = 0; i < qtd; i++) {
        do {
            l = 1 + rand() % (LINHAS - 2);
            c = 3 + rand() % (COLUNAS - 6);   /* longe do inicio e da porta */
        } while (mapa[l][c] != '.');
        mapa[l][c] = simbolo;
    }
}

/* Conta quantas vezes um simbolo aparece na matriz. */
int contarSimbolo(char mapa[][COLUNAS], char simbolo) {
    int i, j, total = 0;
    for (i = 0; i < LINHAS; i++) {
        for (j = 0; j < COLUNAS; j++) {
            if (mapa[i][j] == simbolo) total++;
        }
    }
    return total;
}

/*
 * Monta a sala: paredes, caminho, jogador, porta/tesouro e elementos aleatorios.
 * lin e col chegam POR ENDERECO para devolver a posicao inicial do jogador.
 */
void gerarSala(char mapa[][COLUNAS], int sala, int *lin, int *col) {
    int i, j;
    for (i = 0; i < LINHAS; i++) {
        for (j = 0; j < COLUNAS; j++) {
            if (i == 0 || i == LINHAS - 1 || j == 0 || j == COLUNAS - 1)
                mapa[i][j] = '#';
            else
                mapa[i][j] = '.';
        }
    }
    *lin = 1 + rand() % (LINHAS - 2);
    *col = 1;
    mapa[*lin][*col] = '@';

    if (sala < TOTAL_SALAS)
        mapa[1 + rand() % (LINHAS - 2)][COLUNAS - 2] = 'D';   /* porta */
    else
        mapa[1 + rand() % (LINHAS - 2)][COLUNAS - 2] = 'T';   /* tesouro */

    switch (sala) {
        case 1:  /* Entrada: introducao as mecanicas */
            colocarAleatorio(mapa, 'M', 1);
            colocarAleatorio(mapa, 'H', 1);
            colocarAleatorio(mapa, '$', 1);
            break;
        case 2:  /* Sala do tesouro: mais inimigos e recompensas */
            colocarAleatorio(mapa, 'M', 2);
            colocarAleatorio(mapa, 'H', 2);
            colocarAleatorio(mapa, 'E', 1);
            colocarAleatorio(mapa, '$', 2);
            break;
        default: /* Sala do Guardiao */
            colocarAleatorio(mapa, 'G', 1);
            colocarAleatorio(mapa, 'H', 2);
            colocarAleatorio(mapa, '$', 2);
            break;
    }
}

void desenharMapa(char mapa[][COLUNAS]) {
    int i, j;
    printf("\n");
    for (i = 0; i < LINHAS; i++) {
        for (j = 0; j < COLUNAS; j++) {
            putchar(mapa[i][j]);
        }
        putchar('\n');
    }
    printf("@ voce | M monstro | G guardiao | H pocao | E espada | $ ouro | D porta | T tesouro\n");
}

/*
 * Loop de exploracao de uma sala.
 * Devolve: PROXIMA_SALA, VENCEU, MORREU ou DESISTIU.
 */
int explorarSala(char mapa[][COLUNAS], Personagem *p, int inv[], int sala) {
    int lin, col, nl, nc, dl, dc, resultado, item;
    char cmd, destino;
    Inimigo inimigo;

    gerarSala(mapa, sala, &lin, &col);

    while (1) {
        limparTela();                      /* so a acao atual fica na tela */
        printf(">>>>> SALA %d de %d <<<<<\n", sala, TOTAL_SALAS);
        desenharMapa(mapa);
        printf("Vida: %d/%d | Ataque: %d | Ouro: %d\n", p->vida, p->vidaMax, p->ataque, p->ouro);
        printf("[W/A/S/D] mover  [I] inventario  [U] usar item  [C] status  [Q] desistir\n");
        printf("Comando: ");
        cmd = lerComando();

        dl = 0;
        dc = 0;
        switch (cmd) {
            case 'W': dl = -1; break;
            case 'S': dl = 1;  break;
            case 'A': dc = -1; break;
            case 'D': dc = 1;  break;
            case 'I': abrirInventario(inv); pausar(); break;
            case 'U': utilizarItem(p, inv); pausar(); break;
            case 'C': mostrarStatus(*p); pausar(); break;   /* por valor: passa uma copia */
            case 'Q': return DESISTIU;
            default:  printf("Comando invalido.\n"); pausar(); break;
        }
        if (dl == 0 && dc == 0) continue;            /* nao foi um movimento */

        nl = lin + dl;
        nc = col + dc;
        destino = mapa[nl][nc];                      /* as bordas sao paredes: nunca sai da matriz */

        if (destino == '#') {
            printf("Parede! Voce nao pode passar.\n");
            pausar();
            continue;
        }
        if (destino == 'T') {
            printf("O Guardiao protege o tesouro! Derrote-o primeiro.\n");
            pausar();
            continue;
        }
        if (destino == 'D') {
            if (contarSimbolo(mapa, 'M') > 0) {
                printf("A porta esta trancada! Derrote todos os monstros da sala.\n");
                pausar();
                continue;
            }
            printf("A porta se abre e voce avanca...\n");
            pausar();
            return PROXIMA_SALA;
        }

        if (destino == 'M' || destino == 'G') {
            inimigo = (destino == 'G') ? gerarChefe() : gerarMonstro(sala);
            resultado = iniciarCombate(p, inv, inimigo);
            if (resultado == COMBATE_DERROTA) return MORREU;
            if (resultado == COMBATE_FUGA) continue;      /* fica onde estava */
            if (destino == 'G') return VENCEU;
        } else if (destino == 'H' || destino == 'E') {
            item = (destino == 'H') ? POCAO : ESPADA;
            if (adicionarItem(inv, item)) {
                printf("Voce pegou: %s.\n", nomeItem(item));
                pausar();
            } else {
                printf("Inventario cheio! Use ou guarde espaco antes de pegar.\n");
                pausar();
                continue;                                 /* nao anda: o item continua no chao */
            }
        } else if (destino == '$') {
            p->ouro += OURO_MOEDA;
            printf("Voce encontrou %d de ouro!\n", OURO_MOEDA);
            pausar();
        }

        /* Anda: apaga o jogador da posicao antiga e desenha na nova */
        mapa[lin][col] = '.';
        lin = nl;
        col = nc;
        mapa[lin][col] = '@';
    }
}

/* ============================================================
 *  CRIACAO DE PERSONAGEM E PARTIDA
 * ============================================================ */

Personagem criarPersonagem(Classe classes[]) {
    Personagem p;
    int escolha;
    limparTela();
    printf("===== CRIACAO DE PERSONAGEM =====\n");
    lerNome(p.nome, sizeof p.nome);
    verClasses(classes);
    printf("Escolha sua classe (1 a %d): ", NUM_CLASSES);
    escolha = lerInteiro(1, NUM_CLASSES);

    p.idClasse = escolha - 1;
    strcpy(p.classe, classes[p.idClasse].nome);
    p.vida = classes[p.idClasse].vida;
    p.vidaMax = p.vida;
    p.ataque = classes[p.idClasse].ataque;
    p.ouro = 0;
    p.derrotados = 0;
    return p;
}

/* Uma partida completa. 'ultima' chega POR ENDERECO para guardar as estatisticas. */
void novoJogo(Classe classes[], Resultado *ultima) {
    Personagem heroi;
    char mapa[LINHAS][COLUNAS];
    int inventario[CAPACIDADE] = {VAZIO, VAZIO, VAZIO, VAZIO, VAZIO};
    int sala, status = PROXIMA_SALA;

    heroi = criarPersonagem(classes);
    printf("\nBem-vindo, %s, o %s! A masmorra te espera...\n", heroi.nome, heroi.classe);
    pausar();

    for (sala = 1; sala <= TOTAL_SALAS && status == PROXIMA_SALA; sala++) {
        status = explorarSala(mapa, &heroi, inventario, sala);
    }

    limparTela();
    if (status == VENCEU) {
        heroi.ouro += OURO_TESOURO;
        printf("\nVoce abre o bau do tesouro e encontra %d de ouro!\n", OURO_TESOURO);
    }

    ultima->jogou = 1;
    ultima->fim = status;
    strcpy(ultima->nome, heroi.nome);
    ultima->derrotados = heroi.derrotados;
    ultima->ouro = heroi.ouro;
    ultima->vidaRestante = heroi.vida;
    mostrarResultado(*ultima);
    pausar();
}

/* ============================================================
 *  MAIN: menu principal
 * ============================================================ */
int main(void) {
    /* Vetor de structs: as tres classes jogaveis */
    Classe classes[NUM_CLASSES] = {
        {"Guerreiro", 120, 25, "Escudo de Ferro - bloqueia o proximo ataque do inimigo"},
        {"Mago",       80, 35, "Bola de Fogo - causa o dobro do dano de um ataque"},
        {"Ladino",    100, 29, "Golpe Duplo - ataca duas vezes no mesmo turno"}
    };
    Resultado ultima = {0, 0, "", 0, 0, 0};
    int opcao;

    srand((unsigned)time(NULL));

    do {
        limparTela();
        printf("=============================\n");
        printf("       DUNGEON EXPLORER\n");
        printf("=============================\n");
        printf("1 - Novo jogo\n");
        printf("2 - Como jogar\n");
        printf("3 - Ver classes\n");
        printf("4 - Resultado da ultima partida\n");
        printf("0 - Sair\n");
        printf("Escolha: ");
        opcao = lerInteiro(0, 4);

        switch (opcao) {
            case 1: novoJogo(classes, &ultima); break;
            case 2: comoJogar(); pausar(); break;
            case 3: verClasses(classes); pausar(); break;
            case 4: mostrarResultado(ultima); pausar(); break;
            case 0: printf("Ate a proxima aventura!\n"); break;
        }
    } while (opcao != 0);

    return 0;
}
