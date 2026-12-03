#include <stdio.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>

// CONFIGURACOES
#define LARGURA_TELA 1024
#define ALTURA_TELA 800
#define DISTANCIA_PERTO 15
#define NUM_LOCAIS 3

// SPRITE SHEET
#define TAM_SPRITE 200
#define ESCALA_SPRITE 0.5f
#define TICKS_POR_PASSO 8

#define COL_ESQUERDA 0
#define COL_DIREITA 1
#define COL_FRENTE 2
#define COL_COSTAS 3

#define LIN_PARADO 0

// TELA INICIAL
#define TITULO_LARGURA 1920
#define TITULO_ALTURA 1080

// FAZENDA DE ERVILHAS
#define NUM_ERVILHAS 8
#define FAZ_X 256
#define FAZ_Y 140
#define ERVILHA_TAM 100

// CASA: TABELAS DE ERVILHAS E VAGENS
#define TAB_CAB 32      // TAMANHO DO CABECALHO (LETRAS)
#define TAB_CEL 100     // TAMANHO DE CADA CELULA
#define TAB_Y 260       // TOPO DAS TABELAS
#define TAB_X1 200      // TABELA DAS ERVILHAS
#define TAB_X2 592      // TABELA DAS VAGENS

// LABORATORIO: ESCOLHA DAS ERVILHAS
#define LAB_TAM 60
#define LAB_PASSO 70
#define LAB_X 237
#define LAB_Y 235

// FASE 2
#define NUM_CASAS 5
#define SETA_FASE2_TAM 64
#define SETA_FASE2_X (LARGURA_TELA - SETA_FASE2_TAM - 8)
#define SETA_FASE2_Y ((ALTURA_TELA - SETA_FASE2_TAM) / 2)

// ESTADOS DO JOGO
typedef enum {
    ESTADO_TELA_INICIAL,
    ESTADO_FASE_1,
    ESTADO_FASE_2
} Estado;

// LOCAIS DO MAPA
typedef struct {
    float x1, y1, x2, y2;
    const char* nome;
    const char* descricao;
} Local;

// AREAS CLICAVEIS
typedef struct {
    float x1, y1, x2, y2;
} Area;

// ERVILHAS
typedef struct {
    ALLEGRO_BITMAP* imagem;
    float x, y;
    int dominante;
    int coletada;
} Ervilha;

// VERIFICA SE O CLIQUE ESTA DENTRO DE UMA AREA
static int dentro(Area a, float px, float py) {
    return px >= a.x1 && px <= a.x2 &&
        py >= a.y1 && py <= a.y2;
}

// VERIFICA COLISÃO ENTRE DOIS RETANGULOS
static int colidiu(Area jogador, Area obstaculo) {
    return jogador.x1 < obstaculo.x2 &&
        jogador.x2 > obstaculo.x1 &&
        jogador.y1 < obstaculo.y2 &&
        jogador.y2 > obstaculo.y1;
}

// VERIFICA SE O JOGADOR POSE SE MOVIMENTAR
static int pode_mover(
    float novo_x,
    float novo_y,
    float largura,
    float altura,
    Area obstaculos[],
    int quantidade
) {

    //HITBOX DO PERSONAGEM
    Area jogador = {
        novo_x + 41,
        novo_y + 70,
        novo_x + largura - 41,
        novo_y + altura - 5
    };

    // VERIFICA TODOS OS OBSTACULOS
    for (int i = 0; i < quantidade; i++) {
        if (colidiu(jogador, obstaculos[i])) {
            return 0;
        }
    }
    return 1;
}

// DEFINE UMA MENSAGEM COM SEGURANCA
static void definir_mensagem(char destino[], int tamanho,
    const char* mensagem) {
    snprintf(destino, tamanho, "%s", mensagem);
}
// LE A TECLA 1, 2, 3 OU 4 (0 = OUTRA TECLA)
static int tecla_resposta(int tecla) {
    if (tecla == ALLEGRO_KEY_1 || tecla == ALLEGRO_KEY_PAD_1) return 1;
    if (tecla == ALLEGRO_KEY_2 || tecla == ALLEGRO_KEY_PAD_2) return 2;
    if (tecla == ALLEGRO_KEY_3 || tecla == ALLEGRO_KEY_PAD_3) return 3;
    if (tecla == ALLEGRO_KEY_4 || tecla == ALLEGRO_KEY_PAD_4) return 4;
    return 0;
}

// CONTA QUANTAS ERVILHAS JA FORAM COLETADAS
static int contar_coletadas(Ervilha e[], int quantidade) {
    int total = 0;
    for (int i = 0; i < quantidade; i++) {
        if (e[i].coletada) {
            total++;
        }
    }
    return total;
}

// COR DE CADA ESTADO DA CELULA: 0 = CINZA | 1 = AMARELO | 2 = VERDE
static ALLEGRO_COLOR cor_estado(int estado) {
    if (estado == 1) return al_map_rgb(245, 225, 60);
    if (estado == 2) return al_map_rgb(110, 185, 70);
    return al_map_rgb(160, 160, 160);
}

// COMPARA A TABELA DO JOGADOR COM A TABELA CORRETA
static int tabela_certa(int celulas[4], int gabarito[4]) {
    for (int i = 0; i < 4; i++) {
        if (celulas[i] != gabarito[i]) {
            return 0;
        }
    }
    return 1;
}

// DESCOBRE EM QUAL CELULA DA TABELA O CLIQUE CAIU (-1 = NENHUMA)
static int celula_clicada(float tx, float ty, float mx, float my) {
    for (int k = 0; k < 4; k++) {
        float x1 = tx + TAB_CAB + (k % 2) * TAB_CEL;
        float y1 = ty + TAB_CAB + (k / 2) * TAB_CEL;

        if (mx >= x1 && mx <= x1 + TAB_CEL &&
            my >= y1 && my <= y1 + TAB_CEL) {
            return k;
        }
    }
    return -1;
}

// DESENHA UMA TABELA 2x2 (vagem = 0 DESENHA ERVILHAS, vagem = 1 DESENHA VAGENS)
static void desenhar_tabela(ALLEGRO_FONT* font, float tx, float ty,
    const char* titulo, const char* letra_dom, const char* letra_rec,
    int vagem, int celulas[4], int certa,
    ALLEGRO_BITMAP* img_vagem[3]) {

    ALLEGRO_COLOR texto = al_map_rgb(35, 65, 43);
    ALLEGRO_COLOR borda = al_map_rgb(60, 60, 60);
    float largura_tab = TAB_CAB + 2 * TAB_CEL;

    al_draw_text(font, texto, tx + largura_tab / 2, ty - 25,
        ALLEGRO_ALIGN_CENTRE, titulo);

    // LETRAS DAS COLUNAS E DAS LINHAS
    for (int i = 0; i < 2; i++) {
        const char* letra = (i == 0) ? letra_dom : letra_rec;

        al_draw_text(font, texto,
            tx + TAB_CAB + i * TAB_CEL + TAB_CEL / 2,
            ty + 10, ALLEGRO_ALIGN_CENTRE, letra);

        al_draw_text(font, texto,
            tx + TAB_CAB / 2,
            ty + TAB_CAB + i * TAB_CEL + TAB_CEL / 2 - 4,
            ALLEGRO_ALIGN_CENTRE, letra);
    }

    // CELULAS
    for (int k = 0; k < 4; k++) {
        float x1 = tx + TAB_CAB + (k % 2) * TAB_CEL;
        float y1 = ty + TAB_CAB + (k / 2) * TAB_CEL;
        float cx = x1 + TAB_CEL / 2;
        float cy = y1 + TAB_CEL / 2;

        al_draw_filled_rectangle(x1, y1, x1 + TAB_CEL, y1 + TAB_CEL,
            al_map_rgb(255, 255, 255));
        al_draw_rectangle(x1, y1, x1 + TAB_CEL, y1 + TAB_CEL, borda, 2);

        if (vagem) {
            // IMAGEM DA VAGEM: [0] = CINZA | [1] = AMARELA | [2] = VERDE
            ALLEGRO_BITMAP* img = img_vagem[celulas[k]];

            al_draw_scaled_bitmap(
                img,
                0, 0,
                al_get_bitmap_width(img),
                al_get_bitmap_height(img),
                x1 + 8, y1 + 8,
                TAB_CEL - 16, TAB_CEL - 16,
                0
            );
        }
        else {
            al_draw_filled_circle(cx, cy, 35, cor_estado(celulas[k]));
            al_draw_circle(cx, cy, 35, borda, 2);
        }
    }

    // PARABENS SIMPLES EMBAIXO DA TABELA
    if (certa) {
        al_draw_text(font, al_map_rgb(40, 120, 55),
            tx + largura_tab / 2, ty + largura_tab + 15,
            ALLEGRO_ALIGN_CENTRE, "Parabens!");
    }
}

// MOVIMENTA O PERSONAGEM (USADO NAS DUAS FASES)
static void mover_personagem(
    float* x,
    float* y,
    int* direcao,
    int* andando,
    float velocidade,
    float largura,
    float altura,
    Area obstaculos[],
    int quantidade
) {

    ALLEGRO_KEYBOARD_STATE teclado;
    al_get_keyboard_state(&teclado);

    if (al_key_down(&teclado, ALLEGRO_KEY_W) ||
        al_key_down(&teclado, ALLEGRO_KEY_UP)) {

        *direcao = COL_COSTAS;

        if (pode_mover(
            *x, *y - velocidade,
            largura, altura,
            obstaculos, quantidade
        )) {
            *y -= velocidade;
            *andando = 1;
        }
    }

    if (al_key_down(&teclado, ALLEGRO_KEY_S) ||
        al_key_down(&teclado, ALLEGRO_KEY_DOWN)) {

        *direcao = COL_FRENTE;

        if (pode_mover(
            *x, *y + velocidade,
            largura, altura,
            obstaculos, quantidade
        )) {
            *y += velocidade;
            *andando = 1;
        }
    }

    if (al_key_down(&teclado, ALLEGRO_KEY_A) ||
        al_key_down(&teclado, ALLEGRO_KEY_LEFT)) {

        *direcao = COL_ESQUERDA;

        if (pode_mover(
            *x - velocidade, *y,
            largura, altura,
            obstaculos, quantidade
        )) {
            *x -= velocidade;
            *andando = 1;
        }
    }

    if (al_key_down(&teclado, ALLEGRO_KEY_D) ||
        al_key_down(&teclado, ALLEGRO_KEY_RIGHT)) {

        *direcao = COL_DIREITA;

        if (pode_mover(
            *x + velocidade, *y,
            largura, altura,
            obstaculos, quantidade
        )) {
            *x += velocidade;
            *andando = 1;
        }
    }

    // LIMITES DA TELA
    if (*x < 0) *x = 0;
    if (*y < 0) *y = 0;
    if (*x > LARGURA_TELA - largura) *x = LARGURA_TELA - largura;
    if (*y > ALTURA_TELA - altura) *y = ALTURA_TELA - altura;
}

// ANIMACAO DOS PASSOS (USADA NAS DUAS FASES)
static void animar(int andando, int* contador, int* passo) {

    if (andando) {
        (*contador)++;

        if (*contador >= TICKS_POR_PASSO) {
            *contador = 0;
            *passo = (*passo + 1) % 4;
        }
    }
    else {
        *contador = 0;
        *passo = 0;
    }
}

// DESENHA O PERSONAGEM
static void desenhar_personagem(ALLEGRO_BITMAP* sheet, int direcao,
    int andando, int frame_andando, float x, float y,
    float largura, float altura) {

    int linha = andando ? frame_andando : LIN_PARADO;

    al_draw_scaled_bitmap(
        sheet,
        direcao * TAM_SPRITE, linha * TAM_SPRITE,
        TAM_SPRITE, TAM_SPRITE,
        x, y, largura, altura,
        0
    );
}

int main() {

    // INICIALIZACAO DO ALLEGRO
    if (!al_init()) {
        printf("Erro ao inicializar Allegro.\n");
        return 1;
    }

    al_init_font_addon();
    al_init_image_addon();
    al_init_primitives_addon();

    if (!al_install_keyboard()) {
        printf("Erro ao inicializar teclado.\n");
        return 1;
    }

    al_install_mouse();

    ALLEGRO_DISPLAY* display =
        al_create_display(LARGURA_TELA, ALTURA_TELA);

    if (!display) {
        printf("Erro ao criar a tela.\n");
        return 1;
    }

    al_set_window_title(display, "PixelGENETICS");

    ALLEGRO_FONT* font = al_create_builtin_font();
    ALLEGRO_TIMER* timer = al_create_timer(1.0 / 60.0);

    if (!font || !timer) {
        printf("Erro ao criar fonte ou temporizador.\n");
        return 1;
    }

    // IMAGENS
    ALLEGRO_BITMAP* titulo = al_load_bitmap("tela_inicial.png");
    if (!titulo) {
        printf("Erro: nao encontrei tela_inicial.png\n");
        return 1;
    }

    ALLEGRO_BITMAP* sheet_pedro =
        al_load_bitmap("pedro_spritesheet.png");

    if (!sheet_pedro) {
        printf("Erro: nao encontrei pedro_spritesheet.png\n");
        return 1;
    }

    ALLEGRO_BITMAP* sheet_amanda =
        al_load_bitmap("amanda_spritesheet.png");

    if (!sheet_amanda) {
        printf("Erro: nao encontrei amanda_spritesheet.png\n");
        return 1;
    }

    ALLEGRO_BITMAP* fundo = al_load_bitmap("tela_fundo.png");
    if (!fundo) {
        printf("Erro: nao encontrei tela_fundo.png\n");
        return 1;
    }

    ALLEGRO_BITMAP* seta = al_load_bitmap("seta.png");
    if (!seta) {
        printf("Erro: nao encontrei seta.png\n");
        return 1;
    }
    ALLEGRO_BITMAP* fundo_fase2 = al_load_bitmap("fundo_fase_2.png");
    if (!fundo_fase2) {
        printf("Erro: nao encontrei fundo_fase_2.png\n");
        return 1;
    }

    ALLEGRO_BITMAP* fundo_fazenda =
        al_load_bitmap("fundo_fazenda.png");

    if (!fundo_fazenda) {
        printf("Erro: nao encontrei fundo_fazenda.png\n");
        return 1;
    }

    // (livro_mendel.png NAO E MAIS USADO: PODE APAGAR O ARQUIVO)

    // ESTADO DO JOGO
    Estado estado = ESTADO_TELA_INICIAL;

    // AJUSTE DA IMAGEM DA TELA INICIAL
    float esc_titulo = (float)ALTURA_TELA / TITULO_ALTURA;
    float recorte_w = LARGURA_TELA / esc_titulo;
    float recorte_x = (TITULO_LARGURA - recorte_w) / 2;

    // OPCOES DE PERSONAGEM
    Area opcoes[2] = {
        {640, 300, 950, 745},
        {950, 300, 1260, 745}
    };

    int selecao = -1;

    float seta_x[2] = { 806, 1094 };
    float seta_y = 748;
    float seta_tam = 48;

    // LOCAIS DO MAPA
    // 0 = LABORATORIO | 1 = FAZENDA | 2 = CASA
    Local locais[NUM_LOCAIS] = {
        {242, 232, 505, 394, "Laboratorio", "Cruzamento de ervilhas"},
        {693, 265, 889, 361, "Fazenda", "Ervilhas"},
        {607, 467, 845, 693, "Casa", "Jogo das ervilhas"}
    };

    // HITBOX DA FASE 1
    Area obstaculos_fase1[5] = {
        //LABORATORIO
        { 242, 263, 505, 425 },
        //CASA
        { 608, 498, 846, 719 },
        //LAGO
        { 31, 212, 178, 305 },
        //VAQUINHA
        { 130, 640, 245, 705 },
        //FAZENDA
        { 694, 296, 890, 393 }
    };

    // PERSONAGEM
    ALLEGRO_BITMAP* sheet = NULL;

    float largura = TAM_SPRITE * ESCALA_SPRITE;
    float altura = TAM_SPRITE * ESCALA_SPRITE;

    float x = 480;
    float y = 380;
    float velocidade = 4;

    // ANIMACAO
    int direcao = COL_FRENTE;
    int andando = 0;
    int contador = 0;
    int passo = 0;

    int ciclo[4] = { 1, 0, 2, 0 };

    // INTERACAO COM LOCAIS
    int local_perto = -1;
    int popup_aberto = -1;

    // =====================================
    // CASA: JOGO DAS ERVILHAS E VAGENS
    // =====================================
    // CADA CELULA: 0 = CINZA | 1 = AMARELO | 2 = VERDE
    // ORDEM DAS CELULAS: [0]=(linha 1, coluna 1) [1]=(linha 1, coluna 2)
    //                    [2]=(linha 2, coluna 1) [3]=(linha 2, coluna 2)
    int celulas_ervilha[4] = { 0, 0, 0, 0 };
    int celulas_vagem[4] = { 0, 0, 0, 0 };

    // ERVILHA: AMARELA (E) DOMINANTE | VERDE (e) RECESSIVA
    // EE = amarela | Ee = amarela | eE = amarela | ee = verde
    int gabarito_ervilha[4] = { 1, 1, 1, 2 };

    // VAGEM: VERDE (V) DOMINANTE | AMARELA (v) RECESSIVA
    // VV = verde | Vv = verde | vV = verde | vv = amarela
    int gabarito_vagem[4] = { 2, 2, 2, 1 };

    // ERVILHAS DA FAZENDA
    const char* arq_ervilha[NUM_ERVILHAS] = {
        "ervilha_1.png", "ervilha_3.png",
        "ervilha_2.png", "ervilha_6.png",
        "ervilha_5.png", "ervilha_7.png",
        "ervilha_4.png", "ervilha_8.png"
    };

    // 1 = DOMINANTE (VAGEM VERDE, VV) | 0 = RECESSIVA (VAGEM AMARELA, vv)
    int dom_ervilha[NUM_ERVILHAS] = {
        1, 0, 0, 1, 0, 1, 1, 0
    };

    Ervilha ervilhas[NUM_ERVILHAS];

    for (int i = 0; i < NUM_ERVILHAS; i++) {

        ervilhas[i].imagem = al_load_bitmap(arq_ervilha[i]);

        if (!ervilhas[i].imagem) {
            printf("Erro: nao encontrei %s\n", arq_ervilha[i]);
            return 1;
        }

        int coluna = i % 4;
        int faixa = i / 4;

        ervilhas[i].x = FAZ_X + 21 + coluna * 123;
        ervilhas[i].y = FAZ_Y + (faixa == 0 ? 88 : 224);

        ervilhas[i].dominante = dom_ervilha[i];
        ervilhas[i].coletada = 0;
    }

    int ervilha_selecionada = -1;

    // IMAGENS DAS VAGENS PARA A TABELA DA CASA
    // [0] = CINZA | [1] = AMARELA (vv) | [2] = VERDE (VV)
    ALLEGRO_BITMAP* img_vagem[3] = { NULL, NULL, NULL };

    for (int i = 0; i < NUM_ERVILHAS; i++) {
        if (ervilhas[i].dominante && !img_vagem[2]) {
            img_vagem[2] = ervilhas[i].imagem;
        }
        if (!ervilhas[i].dominante && !img_vagem[1]) {
            img_vagem[1] = ervilhas[i].imagem;
        }
    }

    // VERSAO CINZA: COPIA DA VAGEM AMARELA SEM COR (MANTEM A TRANSPARENCIA)
    img_vagem[0] = al_clone_bitmap(img_vagem[1]);

    if (!img_vagem[0]) {
        printf("Erro ao criar a vagem cinza.\n");
        return 1;
    }

    {
        int larg = al_get_bitmap_width(img_vagem[0]);
        int alt = al_get_bitmap_height(img_vagem[0]);

        al_set_target_bitmap(img_vagem[0]);
        al_lock_bitmap(img_vagem[0], ALLEGRO_PIXEL_FORMAT_ANY,
            ALLEGRO_LOCK_READWRITE);

        for (int py = 0; py < alt; py++) {
            for (int px = 0; px < larg; px++) {
                unsigned char r, g, b, a;
                al_unmap_rgba(al_get_pixel(img_vagem[0], px, py),
                    &r, &g, &b, &a);

                unsigned char cinza = (r + g + b) / 3;

                // ESCURECE UM POUCO PARA FICAR CLARAMENTE CINZA
                cinza = (unsigned char)(cinza * 0.7f + 40);

                al_put_pixel(px, py, al_map_rgba(cinza, cinza, cinza, a));
            }
        }

        al_unlock_bitmap(img_vagem[0]);
        al_set_target_backbuffer(display);
    }

    // =====================================
    // LABORATORIO: CRUZAMENTO DE VAGENS (LINHAGENS PURAS)
    // VERDE PURA = VV | AMARELA PURA = vv
    // =====================================
    int lab_sel[2] = { -1, -1 };
    int lab_num = 0;
    int lab_caso = -1;                  // 0 = VV x VV | 1 = VV x vv | 2 = vv x vv
    int caso_visto[3] = { 0, 0, 0 };

    // FASE 2 (LIBERADA QUANDO A JOGADORA DESCOBRE OS 3 CRUZAMENTOS)
    int fase2_liberada = 0;

    // CASAS DA FASE 2
    // 0 = AMARELA | 1 = ROSA | 2 = VERDE | 3 = AZUL | 4 = VERMELHA
    Local casas[NUM_CASAS] = {
        {719, 50, 958, 275, "CASA AMARELA", "Daltonismo"},
        {29, 154, 268, 379, "CASA ROSA", "Tipo sanguineo ABO"},
        {377, 294, 616, 520, "CASA VERDE", "Fator Rh"},
        {639, 543, 878, 768, "CASA AZUL", "Albinismo"},
        {58, 564, 297, 789, "CASA VERMELHA", "Sexo do bebe"}
    };

    // HITBOX DAS CASAS - FASE 2
    Area obstaculos_fase2[NUM_CASAS] = {
        // CASA AMARELA
        { 719, 81, 958, 305 },
        // CASA ROSA
        { 29, 185, 268, 408 },
        // CASA VERDE
        { 377, 325, 616, 550 },
        // CASA AZUL
        { 639, 574, 878, 800 },
        // CASA VERMELHA
        { 58, 595, 297, 800 },
    };

    int popup_casa = -1;
    int casa_perto = -1;
    int casa_ok[NUM_CASAS] = { 0, 0, 0, 0, 0 };


    char mensagem_casa[80] = "";

    int arrastando_cromossomo = 0;
    int cromossomo_selecionado = 0;

    float mouse_x = 0;
    float mouse_y = 0;

    const char* perguntas_casas[NUM_CASAS] = {

        "Um menino nasceu daltonico. O gene do daltonismo esta no "
        "cromossomo X. De quem ele herdou esse gene?",

        "Um pai de sangue tipo O e uma mae de sangue tipo AB "
        "tem um filho. Quais tipos sanguineos o filho pode ter?",

        "O pai e Rh positivo (Rr) e a mae e Rh negativo (rr). "
        "Qual a chance de o filho ser Rh negativo?",

        "Pai e mae tem pele normal (Aa), mas os dois carregam "
        "o gene do albinismo (a). Qual a chance de terem um filho albino?",

        "Quem determina o sexo biologico do bebe?"
    };

    const char* alternativas_casas[NUM_CASAS][4] = {
        { "1 - Do pai", "2 - Da mae",
          "3 - Do pai e da mae igualmente", "4 - Nao e herdado" },

        { "1 - Apenas O", "2 - Apenas AB",
          "3 - A ou B", "4 - AB ou O" },

        { "1 - 50%", "2 - 0%", "3 - 25%", "4 - 100%" },

        { "1 - 0%", "2 - 50%", "3 - 75%", "4 - 25%" },

        { "1 - O espermatozoide do pai (X ou Y)",
          "2 - O ovulo da mae (sempre X)",
          "3 - Os dois decidem igualmente",
          "4 - Depende so do ambiente" }
    };

    const char* explicacoes_casas[NUM_CASAS] = {
        "O gene do daltonismo fica no cromossomo X. O menino recebe "
        "o X da mae e o Y do pai, entao ele herdou o gene da mae.",

        "O (ii) x AB (IA IB): o filho recebe i de um e IA ou IB do "
        "outro. Ou seja, tipo A (IA i) ou tipo B (IB i).",

        "Rr x rr: metade dos filhos recebe r dos dois (rr, Rh negativo) "
        "e metade recebe R (Rr, Rh positivo). Chance de 50%.",

        "Aa x Aa gera AA, Aa, Aa e aa. Somente aa e albino: "
        "1 em 4, ou seja, 25%.",

        "A mae sempre doa um X. O pai doa X ou Y. Se o espermatozoide "
        "tiver Y, nasce menino. Se tiver X, nasce menina."
    };

    // RESPOSTAS CORRETAS DAS CASAS
    int respostas_casas[NUM_CASAS] = { 2, 3, 1, 4, 1 };

    // FILA DE EVENTOS
    ALLEGRO_EVENT_QUEUE* event_queue =
        al_create_event_queue();

    if (!event_queue) {
        printf("Erro ao criar fila de eventos.\n");
        return 1;
    }

    al_register_event_source(
        event_queue,
        al_get_display_event_source(display)
    );

    al_register_event_source(
        event_queue,
        al_get_timer_event_source(timer)
    );

    al_register_event_source(
        event_queue,
        al_get_keyboard_event_source()
    );

    al_register_event_source(
        event_queue,
        al_get_mouse_event_source()
    );

    al_start_timer(timer);

    // LOOP PRINCIPAL
    while (1) {

        ALLEGRO_EVENT event;
        al_wait_for_event(event_queue, &event);

        if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            break;
        }

        // =====================================
        // TELA INICIAL
        // =====================================
        if (estado == ESTADO_TELA_INICIAL) {

            int escolhido = -1;

            // MOUSE SOBRE OS PERSONAGENS
            if (event.type == ALLEGRO_EVENT_MOUSE_AXES) {

                float mx = event.mouse.x / esc_titulo + recorte_x;
                float my = event.mouse.y / esc_titulo;

                selecao = -1;

                for (int i = 0; i < 2; i++) {

                    if (dentro(opcoes[i], mx, my)) {
                        selecao = i;
                    }
                }
            }

            // CLIQUE PARA ESCOLHER
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
                event.mouse.button == 1) {

                float mx = event.mouse.x / esc_titulo + recorte_x;
                float my = event.mouse.y / esc_titulo;

                for (int i = 0; i < 2; i++) {

                    if (dentro(opcoes[i], mx, my)) {
                        escolhido = i;
                    }
                }
            }

            // ESCOLHA PELO TECLADO
            if (event.type == ALLEGRO_EVENT_KEY_DOWN) {

                if (event.keyboard.keycode == ALLEGRO_KEY_LEFT ||
                    event.keyboard.keycode == ALLEGRO_KEY_A) {
                    selecao = 0;
                }

                if (event.keyboard.keycode == ALLEGRO_KEY_RIGHT ||
                    event.keyboard.keycode == ALLEGRO_KEY_D) {
                    selecao = 1;
                }

                if (event.keyboard.keycode == ALLEGRO_KEY_ENTER &&
                    selecao != -1) {
                    escolhido = selecao;
                }
            }

            // CARREGA PERSONAGEM ESCOLHIDO
            if (escolhido != -1) {

                if (escolhido == 0) {
                    sheet = sheet_pedro;
                }
                else {
                    sheet = sheet_amanda;
                }

                estado = ESTADO_FASE_1;
            }

            // DESENHO DA TELA INICIAL
            if (event.type == ALLEGRO_EVENT_TIMER &&
                estado == ESTADO_TELA_INICIAL) {

                al_draw_scaled_bitmap(
                    titulo,
                    recorte_x, 0,
                    recorte_w, TITULO_ALTURA,
                    0, 0,
                    LARGURA_TELA, ALTURA_TELA,
                    0
                );

                if (selecao != -1) {

                    float cx =
                        (seta_x[selecao] - recorte_x) * esc_titulo;

                    float topo = seta_y * esc_titulo;

                    al_draw_scaled_bitmap(
                        seta,
                        0, 0,
                        al_get_bitmap_width(seta),
                        al_get_bitmap_height(seta),
                        cx - seta_tam / 2,
                        topo,
                        seta_tam,
                        seta_tam,
                        0
                    );
                }

                al_flip_display();
            }
        }

        // =====================================
        // FASE 1
        // =====================================
        else if (estado == ESTADO_FASE_1) {

            // ABRIR E FECHAR POP-UP
            if (event.type == ALLEGRO_EVENT_KEY_DOWN) {

                if (event.keyboard.keycode == ALLEGRO_KEY_E) {

                    if (popup_aberto != -1) {
                        popup_aberto = -1;
                    }
                    else if (local_perto != -1) {

                        popup_aberto = local_perto;

                        // LABORATORIO: COMECA SEM ERVILHAS ESCOLHIDAS
                        if (popup_aberto == 0) {
                            lab_num = 0;
                            lab_caso = -1;
                        }
                    }
                }

                // FECHAR COM ESC
                if (event.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                    popup_aberto = -1;
                }
            }

            // =====================================
            // CLIQUE NAS ERVILHAS DA FAZENDA
            // =====================================
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
                event.mouse.button == 1 &&
                popup_aberto == 1) {

                for (int i = 0; i < NUM_ERVILHAS; i++) {

                    if (event.mouse.x >= ervilhas[i].x &&
                        event.mouse.x <= ervilhas[i].x + ERVILHA_TAM &&
                        event.mouse.y >= ervilhas[i].y &&
                        event.mouse.y <= ervilhas[i].y + ERVILHA_TAM) {

                        ervilhas[i].coletada = 1;
                        ervilha_selecionada = i;
                    }
                }
            }

            // =====================================
            // CLIQUE NAS CELULAS DA CASA
            // 1 clique = amarelo | 2 cliques = verde | 3 = volta ao cinza
            // =====================================
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
                event.mouse.button == 1 &&
                popup_aberto == 2) {

                int k = celula_clicada(TAB_X1, TAB_Y,
                    event.mouse.x, event.mouse.y);

                if (k != -1) {
                    celulas_ervilha[k] = (celulas_ervilha[k] + 1) % 3;
                }

                k = celula_clicada(TAB_X2, TAB_Y,
                    event.mouse.x, event.mouse.y);

                if (k != -1) {
                    celulas_vagem[k] = (celulas_vagem[k] + 1) % 3;
                }
            }

            // =====================================
            // CLIQUE NAS ERVILHAS DO LABORATORIO
            // =====================================
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
                event.mouse.button == 1 &&
                popup_aberto == 0 &&
                contar_coletadas(ervilhas, NUM_ERVILHAS) == NUM_ERVILHAS) {

                for (int i = 0; i < NUM_ERVILHAS; i++) {

                    float px = LAB_X + i * LAB_PASSO;

                    if (event.mouse.x >= px &&
                        event.mouse.x <= px + LAB_TAM &&
                        event.mouse.y >= LAB_Y &&
                        event.mouse.y <= LAB_Y + LAB_TAM) {

                        int ja_escolhida =
                            (lab_num >= 1 && lab_sel[0] == i) ||
                            (lab_num == 2 && lab_sel[1] == i);

                        if (ja_escolhida) {
                            // CLICAR DE NOVO LIMPA A ESCOLHA
                            lab_num = 0;
                            lab_caso = -1;
                        }
                        else {
                            // COMECA UMA NOVA ESCOLHA SE JA TINHA 2
                            if (lab_num == 2) {
                                lab_num = 0;
                                lab_caso = -1;
                            }

                            lab_sel[lab_num] = i;
                            lab_num++;

                            // DUAS ESCOLHIDAS: DESCOBRE O CRUZAMENTO
                            if (lab_num == 2) {

                                int dominantes =
                                    ervilhas[lab_sel[0]].dominante +
                                    ervilhas[lab_sel[1]].dominante;

                                // 2 verdes (VV) = 0 | verde e amarela = 1 | 2 amarelas (vv) = 2
                                lab_caso = 2 - dominantes;
                                caso_visto[lab_caso] = 1;

                                if (caso_visto[0] && caso_visto[1] &&
                                    caso_visto[2]) {
                                    fase2_liberada = 1;
                                }
                            }
                        }
                    }
                }
            }

            // =====================================
            // ATUALIZACAO DO JOGO
            // =====================================
            if (event.type == ALLEGRO_EVENT_TIMER) {

                andando = 0;

                // MOVIMENTACAO
                if (popup_aberto == -1) {
                    mover_personagem(
                        &x, &y,
                        &direcao,
                        &andando,
                        velocidade,
                        largura,
                        altura,
                        obstaculos_fase1,
                        5
                    );
                }

                // ANIMACAO
                animar(andando, &contador, &passo);

                // CHEGOU PERTO DA SETA: VAI PARA A FASE 2
                if (fase2_liberada &&
                    popup_aberto == -1 &&
                    x + largura > SETA_FASE2_X - DISTANCIA_PERTO &&
                    x < SETA_FASE2_X + SETA_FASE2_TAM + DISTANCIA_PERTO &&
                    y + altura > SETA_FASE2_Y - DISTANCIA_PERTO &&
                    y < SETA_FASE2_Y + SETA_FASE2_TAM + DISTANCIA_PERTO) {

                    estado = ESTADO_FASE_2;

                    x = 860;
                    y = 380;
                    direcao = COL_ESQUERDA;
                    popup_casa = -1;

                    continue;
                }

                // VERIFICA SE ESTA PERTO DE ALGUM LOCAL
                local_perto = -1;

                for (int i = 0; i < NUM_LOCAIS; i++) {

                    if (x + largura >
                        locais[i].x1 - DISTANCIA_PERTO &&

                        x < locais[i].x2 + DISTANCIA_PERTO &&

                        y + altura >
                        locais[i].y1 - DISTANCIA_PERTO &&

                        y < locais[i].y2 + DISTANCIA_PERTO) {

                        local_perto = i;
                    }
                }

                // =====================================
                // DESENHO DO MAPA
                // =====================================
                al_draw_bitmap(fundo, 0, 0, 0);

                // DESENHO DO PERSONAGEM
                int linha = andando ? ciclo[passo] : LIN_PARADO;

                al_draw_scaled_bitmap(
                    sheet,
                    direcao * TAM_SPRITE,
                    linha * TAM_SPRITE,
                    TAM_SPRITE,
                    TAM_SPRITE,
                    x,
                    y,
                    largura,
                    altura,
                    0
                );
                // SETA PARA A PROXIMA FASE (FICA PARADA)
                if (fase2_liberada) {

                    al_draw_scaled_rotated_bitmap(
                        seta,
                        al_get_bitmap_width(seta) / 2.0f,
                        al_get_bitmap_height(seta) / 2.0f,
                        SETA_FASE2_X + SETA_FASE2_TAM / 2.0f,
                        SETA_FASE2_Y + SETA_FASE2_TAM / 2.0f,
                        SETA_FASE2_TAM / (float)al_get_bitmap_width(seta),
                        SETA_FASE2_TAM / (float)al_get_bitmap_height(seta),
                        1.5707963f,
                        0
                    );
                }

                // DICA PARA ENTRAR NOS LOCAIS
                if (local_perto != -1 &&
                    popup_aberto == -1) {

                    al_draw_filled_rectangle(
                        262, 740, 762, 780,
                        al_map_rgba(0, 0, 0, 180)
                    );

                    al_draw_text(
                        font,
                        al_map_rgb(255, 255, 255),
                        LARGURA_TELA / 2,
                        756,
                        ALLEGRO_ALIGN_CENTRE,
                        "Aperte E para entrar"
                    );
                }

                // =====================================
                // POP-UP
                // =====================================
                if (popup_aberto != -1) {

                    al_draw_filled_rectangle(
                        0, 0,
                        LARGURA_TELA,
                        ALTURA_TELA,
                        al_map_rgba(0, 0, 0, 150)
                    );

                    // =================================
                    // FAZENDA DE ERVILHAS
                    // =================================
                    if (popup_aberto == 1) {

                        al_draw_bitmap(
                            fundo_fazenda,
                            FAZ_X,
                            FAZ_Y,
                            0
                        );

                        int total_coletadas =
                            contar_coletadas(ervilhas, NUM_ERVILHAS);

                        // DESENHA AS ERVILHAS
                        for (int i = 0; i < NUM_ERVILHAS; i++) {

                            if (ervilhas[i].coletada) {

                                al_draw_tinted_bitmap(
                                    ervilhas[i].imagem,
                                    al_map_rgba(120, 120, 120, 255),
                                    ervilhas[i].x,
                                    ervilhas[i].y,
                                    0
                                );
                            }
                            else {

                                al_draw_bitmap(
                                    ervilhas[i].imagem,
                                    ervilhas[i].x,
                                    ervilhas[i].y,
                                    0
                                );
                            }
                        }

                        // RESULTADO DA ERVILHA CLICADA
                        if (ervilha_selecionada == -1) {

                            al_draw_text(
                                font,
                                al_map_rgb(255, 255, 255),
                                LARGURA_TELA / 2,
                                590,
                                ALLEGRO_ALIGN_CENTRE,
                                "Clique em uma ervilha!"
                            );
                        }
                        else if (ervilhas[ervilha_selecionada].dominante) {

                            al_draw_text(
                                font,
                                al_map_rgb(168, 230, 29),
                                LARGURA_TELA / 2,
                                590,
                                ALLEGRO_ALIGN_CENTRE,
                                "DOMINANTE"
                            );
                        }
                        else {

                            al_draw_text(
                                font,
                                al_map_rgb(255, 194, 14),
                                LARGURA_TELA / 2,
                                590,
                                ALLEGRO_ALIGN_CENTRE,
                                "RECESSIVA"
                            );
                        }

                        // CONTAGEM
                        char contagem[40];

                        snprintf(
                            contagem,
                            sizeof(contagem),
                            "Coletadas: %d/%d",
                            total_coletadas,
                            NUM_ERVILHAS
                        );

                        al_draw_text(
                            font,
                            al_map_rgb(255, 255, 255),
                            LARGURA_TELA / 2,
                            620,
                            ALLEGRO_ALIGN_CENTRE,
                            contagem
                        );

                        al_draw_text(
                            font,
                            al_map_rgb(255, 255, 255),
                            LARGURA_TELA / 2,
                            650,
                            ALLEGRO_ALIGN_CENTRE,
                            "Aperte E ou ESC para fechar"
                        );
                    }

                    // =================================
                    // CASA - JOGO DAS ERVILHAS E VAGENS
                    // =================================
                    else if (popup_aberto == 2) {

                        ALLEGRO_COLOR texto = al_map_rgb(35, 65, 43);

                        // PAINEL
                        al_draw_filled_rounded_rectangle(
                            112, 105, 912, 695,
                            18, 18,
                            al_map_rgb(230, 239, 226)
                        );

                        al_draw_rounded_rectangle(
                            112, 105, 912, 695,
                            18, 18,
                            al_map_rgb(53, 92, 62),
                            5
                        );

                        al_draw_text(
                            font, texto,
                            LARGURA_TELA / 2, 125,
                            ALLEGRO_ALIGN_CENTRE,
                            "CASA - JOGO DAS ERVILHAS"
                        );

                        // INSTRUCOES E DICAS
                        al_draw_multiline_text(
                            font, texto,
                            LARGURA_TELA / 2, 150,
                            740, 18,
                            ALLEGRO_ALIGN_CENTRE,
                            "Monte as duas tabelas do cruzamento de dois hibridos "
                            "(Ee x Ee e Vv x Vv). Clique 1 vez para deixar a "
                            "celula amarela e 2 vezes para deixar verde.\n"
                            "ERVILHA: amarela (E) e dominante e verde (e) e recessiva.\n"
                            "VAGEM: verde (V) e dominante e amarela (v) e recessiva."
                        );

                        // TABELAS
                        int ok_ervilha = tabela_certa(celulas_ervilha,
                            gabarito_ervilha);
                        int ok_vagem = tabela_certa(celulas_vagem,
                            gabarito_vagem);

                        desenhar_tabela(font, TAB_X1, TAB_Y,
                            "ERVILHAS (E / e)", "E", "e",
                            0, celulas_ervilha, ok_ervilha, NULL);

                        desenhar_tabela(font, TAB_X2, TAB_Y,
                            "VAGENS (V / v)", "V", "v",
                            1, celulas_vagem, ok_vagem, img_vagem);

                        // LEMBRETE
                        al_draw_text(
                            font, texto,
                            LARGURA_TELA / 2, 580,
                            ALLEGRO_ALIGN_CENTRE,
                            "LEMBRETE: nos dois casos, a proporcao fenotipica e 3:1."
                        );

                        al_draw_text(
                            font, texto,
                            LARGURA_TELA / 2, 660,
                            ALLEGRO_ALIGN_CENTRE,
                            "Aperte E ou ESC para fechar"
                        );
                    }

                    // =================================
                    // LABORATORIO - CRUZAMENTO DE ERVILHAS
                    // =================================
                    else if (popup_aberto == 0) {

                        ALLEGRO_COLOR texto = al_map_rgb(35, 65, 43);

                        // PAINEL PRINCIPAL
                        al_draw_filled_rounded_rectangle(
                            112, 105, 912, 695,
                            18, 18,
                            al_map_rgb(230, 239, 226)
                        );

                        al_draw_rounded_rectangle(
                            112, 105, 912, 695,
                            18, 18,
                            al_map_rgb(53, 92, 62),
                            5
                        );

                        al_draw_text(
                            font, texto,
                            LARGURA_TELA / 2, 130,
                            ALLEGRO_ALIGN_CENTRE,
                            "LABORATORIO DE GENETICA"
                        );

                        al_draw_text(
                            font, texto,
                            LARGURA_TELA / 2, 155,
                            ALLEGRO_ALIGN_CENTRE,
                            "CRUZAMENTO DE VAGENS"
                        );

                        int total_coletadas =
                            contar_coletadas(ervilhas, NUM_ERVILHAS);

                        // BLOQUEIO DO LABORATORIO
                        if (total_coletadas < NUM_ERVILHAS) {

                            al_draw_text(
                                font,
                                al_map_rgb(145, 55, 45),
                                LARGURA_TELA / 2,
                                285,
                                ALLEGRO_ALIGN_CENTRE,
                                "LABORATORIO BLOQUEADO!"
                            );

                            al_draw_text(
                                font, texto,
                                LARGURA_TELA / 2, 330,
                                ALLEGRO_ALIGN_CENTRE,
                                "Voce precisa colher as 8 ervilhas na Fazenda."
                            );

                            al_draw_textf(
                                font, texto,
                                LARGURA_TELA / 2, 365,
                                ALLEGRO_ALIGN_CENTRE,
                                "Ervilhas coletadas: %d/%d",
                                total_coletadas,
                                NUM_ERVILHAS
                            );

                            al_draw_text(
                                font, texto,
                                LARGURA_TELA / 2, 430,
                                ALLEGRO_ALIGN_CENTRE,
                                "Volte a Fazenda e colete todas para liberar o laboratorio!"
                            );
                        }
                        else {

                            al_draw_multiline_text(
                                font, texto,
                                LARGURA_TELA / 2, 185,
                                740, 18,
                                ALLEGRO_ALIGN_CENTRE,
                                "Escolha duas vagens para cruzar.\n"
                                "Linhagens puras: verde = VV (dominante) e "
                                "amarela = vv (recessiva)."
                            );

                            // ERVILHAS PARA ESCOLHER
                            for (int i = 0; i < NUM_ERVILHAS; i++) {

                                float px = LAB_X + i * LAB_PASSO;

                                al_draw_scaled_bitmap(
                                    ervilhas[i].imagem,
                                    0, 0,
                                    al_get_bitmap_width(ervilhas[i].imagem),
                                    al_get_bitmap_height(ervilhas[i].imagem),
                                    px, LAB_Y,
                                    LAB_TAM, LAB_TAM,
                                    0
                                );

                                al_draw_text(
                                    font, texto,
                                    px + LAB_TAM / 2, LAB_Y + LAB_TAM + 8,
                                    ALLEGRO_ALIGN_CENTRE,
                                    ervilhas[i].dominante ? "VV" : "vv"
                                );

                                // BORDA NAS ERVILHAS ESCOLHIDAS
                                int escolhida =
                                    (lab_num >= 1 && lab_sel[0] == i) ||
                                    (lab_num == 2 && lab_sel[1] == i);

                                if (escolhida) {
                                    al_draw_rectangle(
                                        px - 3, LAB_Y - 3,
                                        px + LAB_TAM + 3, LAB_Y + LAB_TAM + 3,
                                        al_map_rgb(53, 92, 62), 4
                                    );
                                }
                            }

                            // RESULTADO DO CRUZAMENTO
                            if (lab_num < 2) {

                                al_draw_text(
                                    font, texto,
                                    LARGURA_TELA / 2, 380,
                                    ALLEGRO_ALIGN_CENTRE,
                                    "Escolha duas vagens para ver o resultado."
                                );
                            }
                            else {

                                const char* geno_pai1 =
                                    ervilhas[lab_sel[0]].dominante ? "VV" : "vv";
                                const char* geno_pai2 =
                                    ervilhas[lab_sel[1]].dominante ? "VV" : "vv";

                                // CASO 0: VV x VV | CASO 1: VV x vv | CASO 2: vv x vv
                                int filho_verde = (lab_caso != 2);

                                // IMAGEM DA VAGEM DOS FILHOS (VERDE OU AMARELA)
                                int img = lab_sel[0];

                                if (!ervilhas[img].dominante &&
                                    ervilhas[lab_sel[1]].dominante) {
                                    img = lab_sel[1];
                                }

                                float tx = 160;
                                float ty = 340;

                                // LETRAS DA TABELA (GAMETAS DOS PAIS)
                                for (int j = 0; j < 2; j++) {

                                    al_draw_textf(
                                        font, texto,
                                        tx + 40 + j * 80 + 40, ty + 10,
                                        ALLEGRO_ALIGN_CENTRE,
                                        "%c", geno_pai1[j]
                                    );

                                    al_draw_textf(
                                        font, texto,
                                        tx + 16, ty + 32 + j * 80 + 36,
                                        ALLEGRO_ALIGN_CENTRE,
                                        "%c", geno_pai2[j]
                                    );
                                }

                                // 4 CELULAS COM A VAGEM E O GENOTIPO
                                for (int k = 0; k < 4; k++) {

                                    float x1 = tx + 40 + (k % 2) * 80;
                                    float y1 = ty + 32 + (k / 2) * 80;

                                    char a = geno_pai1[k % 2];
                                    char b = geno_pai2[k / 2];
                                    char g[3];

                                    // ESCREVE O ALELO MAIUSCULO PRIMEIRO (Vv, NAO vV)
                                    if (a == 'v' && b == 'V') {
                                        g[0] = 'V';
                                        g[1] = 'v';
                                    }
                                    else {
                                        g[0] = a;
                                        g[1] = b;
                                    }
                                    g[2] = '\0';

                                    al_draw_filled_rectangle(
                                        x1, y1, x1 + 80, y1 + 80,
                                        al_map_rgb(255, 255, 255)
                                    );

                                    al_draw_rectangle(
                                        x1, y1, x1 + 80, y1 + 80,
                                        al_map_rgb(60, 60, 60), 2
                                    );

                                    al_draw_scaled_bitmap(
                                        ervilhas[img].imagem,
                                        0, 0,
                                        al_get_bitmap_width(ervilhas[img].imagem),
                                        al_get_bitmap_height(ervilhas[img].imagem),
                                        x1 + 12, y1 + 4,
                                        56, 56,
                                        0
                                    );

                                    al_draw_text(
                                        font, texto,
                                        x1 + 40, y1 + 65,
                                        ALLEGRO_ALIGN_CENTRE, g
                                    );
                                }

                                // TEXTO DO RESULTADO
                                al_draw_textf(
                                    font, texto,
                                    440, 350,
                                    ALLEGRO_ALIGN_LEFT,
                                    "Cruzamento: %s x %s",
                                    geno_pai1, geno_pai2
                                );

                                if (lab_caso == 0) {
                                    al_draw_text(font, texto, 440, 380,
                                        ALLEGRO_ALIGN_LEFT,
                                        "Genotipo: 100% VV (homozigotas dominantes)");
                                }
                                else if (lab_caso == 1) {
                                    al_draw_text(font, texto, 440, 380,
                                        ALLEGRO_ALIGN_LEFT,
                                        "Genotipo: 100% Vv (heterozigotas)");
                                }
                                else {
                                    al_draw_text(font, texto, 440, 380,
                                        ALLEGRO_ALIGN_LEFT,
                                        "Genotipo: 100% vv (homozigotas recessivas)");
                                }

                                al_draw_textf(
                                    font, texto,
                                    440, 410,
                                    ALLEGRO_ALIGN_LEFT,
                                    "Fenotipo: 100%% vagens %s",
                                    filho_verde ? "verdes" : "amarelas"
                                );

                                // EXPLICACAO
                                al_draw_multiline_text(
                                    font, texto,
                                    440, 450, 460, 18,
                                    ALLEGRO_ALIGN_LEFT,
                                    (lab_caso == 0) ?
                                    "Verde pura x verde pura: so existe o alelo V, "
                                    "entao todos os filhos sao VV e verdes." :
                                    (lab_caso == 1) ?
                                    "Ao cruzar linhagens puras diferentes (VV x vv), "
                                    "todos os filhos da F1 mostram a caracteristica "
                                    "dominante (verde), mas sao heterozigotos (Vv)." :
                                    "Amarela pura x amarela pura: so existe o alelo v, "
                                    "entao todos os filhos sao vv e amarelos."
                                );
                            }

                            // PROGRESSO
                            int vistos = caso_visto[0] + caso_visto[1] +
                                caso_visto[2];

                            al_draw_textf(
                                font, texto,
                                LARGURA_TELA / 2, 575,
                                ALLEGRO_ALIGN_CENTRE,
                                "Cruzamentos descobertos: %d/3",
                                vistos
                            );

                            if (fase2_liberada) {
                                al_draw_text(
                                    font,
                                    al_map_rgb(40, 120, 55),
                                    LARGURA_TELA / 2, 610,
                                    ALLEGRO_ALIGN_CENTRE,
                                    "PARABENS! Fase 2 liberada: siga a seta no lado direito do mapa."
                                );
                            }
                        }

                        // INSTRUCAO PARA FECHAR
                        al_draw_text(
                            font, texto,
                            LARGURA_TELA / 2, 660,
                            ALLEGRO_ALIGN_CENTRE,
                            "Aperte E ou ESC para fechar"
                        );
                    }
                }

                al_flip_display();
            }
        }
        // =====================================
        // FASE 2
        // =====================================
        else if (estado == ESTADO_FASE_2) {

            // ATUALIZA POSICAO DO MOUSE
            if (event.type == ALLEGRO_EVENT_MOUSE_AXES) {

                mouse_x = event.mouse.x;
                mouse_y = event.mouse.y;
            }

            // PEGAR CROMOSSOMO COM O BOTAO ESQUERDO
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
                event.mouse.button == 1 &&
                popup_casa == 0 &&
                !casa_ok[0]) {

                mouse_x = event.mouse.x;
                mouse_y = event.mouse.y;

                // PEGAR O X DA MAE
                if (mouse_x >= 357 && mouse_x <= 437 &&
                    mouse_y >= 390 && mouse_y <= 460) {

                    cromossomo_selecionado = 1;
                    arrastando_cromossomo = 1;
                }

                // PEGAR O Y DO PAI
                else if (mouse_x >= 587 && mouse_x <= 667 &&
                    mouse_y >= 390 && mouse_y <= 460) {

                    cromossomo_selecionado = 2;
                    arrastando_cromossomo = 1;
                }
            }
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP &&
                event.mouse.button == 1 &&
                arrastando_cromossomo == 1) {

                mouse_x = event.mouse.x;
                mouse_y = event.mouse.y;

                // VERIFICA SE SOLTOU NO CAMPO DE RESPOSTA
                if (mouse_x >= 390 && mouse_x <= 630 &&
                    mouse_y >= 520 && mouse_y <= 590) {

                    // X DA MAE - RESPOSTA CORRETA
                    if (cromossomo_selecionado == 1) {

                        casa_ok[0] = 1;

                        definir_mensagem(
                            mensagem_casa,
                            sizeof(mensagem_casa),
                            "Correto! O menino herdou o X da mae."
                        );
                    }

                    // Y DO PAI - RESPOSTA INCORRETA
                    else {

                        definir_mensagem(
                            mensagem_casa,
                            sizeof(mensagem_casa),
                            "Incorreto! Tente novamente."
                        );
                    }
                }

                // FINALIZA O ARRASTE
                arrastando_cromossomo = 0;
                cromossomo_selecionado = 0;
            }

            // TECLADO
            if (event.type == ALLEGRO_EVENT_KEY_DOWN) {

                int tecla = event.keyboard.keycode;

                // FECHAR COM E OU ESC
                if (popup_casa == -1) {
                    if (tecla == ALLEGRO_KEY_E &&
                        casa_perto != -1 &&
                        !casa_ok[casa_perto]) {
                        popup_casa = casa_perto;

                        definir_mensagem(
                            mensagem_casa,
                            sizeof(mensagem_casa),
                            "Digite 1, 2, 3 ou 4 para responder"
                        );
                    }

                }
                // SE O POP-UP ESTIVER ABERTO
                else {
                    if (tecla == ALLEGRO_KEY_E ||
                        tecla == ALLEGRO_KEY_ESCAPE) {
                        popup_casa = -1;
                    }

                    //RESPONDER COM 1, 2, 3 ou 4
                    else if (!casa_ok[popup_casa]) {
                        int resposta = tecla_resposta(tecla);

                        if (resposta != 0) {
                            if (resposta == respostas_casas[popup_casa]) {
                                casa_ok[popup_casa] = 1;

                                definir_mensagem(
                                    mensagem_casa,
                                    sizeof(mensagem_casa),
                                    "Resposta correta!"
                                );
                            }
                            else {
                                definir_mensagem(
                                    mensagem_casa,
                                    sizeof(mensagem_casa),
                                    "Resposta incorreta! Tente novamente."
                                );

                            }
                        }
                    }
                }
            }

            // ATUALIZACAO E DESENHO
            if (event.type == ALLEGRO_EVENT_TIMER) {

                andando = 0;

                if (popup_casa == -1) {
                    mover_personagem(
                        &x, &y,
                        &direcao,
                        &andando,
                        velocidade,
                        largura,
                        altura,
                        obstaculos_fase2,
                        NUM_CASAS
                    );
                }

                animar(andando, &contador, &passo);

                // VERIFICA SE ESTA PERTO DE ALGUMA CASA
                casa_perto = -1;

                for (int i = 0; i < NUM_CASAS; i++) {
                    if (x + largura > casas[i].x1 - DISTANCIA_PERTO &&
                        x < casas[i].x2 + DISTANCIA_PERTO &&
                        y + altura > casas[i].y1 - DISTANCIA_PERTO &&
                        y < casas[i].y2 + DISTANCIA_PERTO) {

                        casa_perto = i;
                        break;
                    }

                }

                int total_casas = 0;

                for (int i = 0; i < NUM_CASAS; i++) {
                    if (casa_ok[i]) {
                        total_casas++;
                    }
                }

                // MAPA E PERSONAGEM
                al_draw_bitmap(fundo_fase2, 0, 0, 0);

                desenhar_personagem(sheet, direcao, andando,
                    ciclo[passo], x, y, largura, altura);

                // PLACAR
                al_draw_filled_rectangle(
                    10, 10, 250, 40,
                    al_map_rgba(0, 0, 0, 170)
                );

                al_draw_textf(
                    font,
                    al_map_rgb(255, 255, 255),
                    20, 21,
                    ALLEGRO_ALIGN_LEFT,
                    "Casas concluidas: %d/%d",
                    total_casas,
                    NUM_CASAS
                );

                if (total_casas == NUM_CASAS && popup_casa == -1) {

                    al_draw_filled_rectangle(
                        162, 740, 862, 780,
                        al_map_rgba(0, 0, 0, 180)
                    );

                    al_draw_text(
                        font,
                        al_map_rgb(168, 230, 29),
                        LARGURA_TELA / 2,
                        756,
                        ALLEGRO_ALIGN_CENTRE,
                        "PARABENS! Voce concluiu a Fase 2!"
                    );
                }

                // POP-UP DO MINI JOGO
                if (popup_casa != -1) {

                    al_draw_filled_rectangle(
                        0, 0,
                        LARGURA_TELA,
                        ALTURA_TELA,
                        al_map_rgba(0, 0, 0, 150)
                    );

                    al_draw_filled_rounded_rectangle(
                        112, 105, 912, 695,
                        18, 18,
                        al_map_rgb(230, 239, 226)
                    );

                    al_draw_rounded_rectangle(
                        112, 105, 912, 695,
                        18, 18,
                        al_map_rgb(53, 92, 62),
                        5
                    );

                    al_draw_textf(
                        font,
                        al_map_rgb(35, 65, 43),
                        LARGURA_TELA / 2,
                        130,
                        ALLEGRO_ALIGN_CENTRE,
                        "%s",
                        casas[popup_casa].nome
                    );

                    al_draw_textf(
                        font,
                        al_map_rgb(35, 65, 43),
                        LARGURA_TELA / 2,
                        155,
                        ALLEGRO_ALIGN_CENTRE,
                        "MINI JOGO: %s",
                        casas[popup_casa].descricao
                    );

                    al_draw_multiline_text(
                        font,
                        al_map_rgb(35, 65, 43),
                        170, 230,
                        680,
                        25,
                        ALLEGRO_ALIGN_LEFT,
                        perguntas_casas[popup_casa]
                    );

                    if (!casa_ok[popup_casa]) {
                        // CASA AMARELA - DALTONISMO
                        if (popup_casa == 0) {

                            // CARTAO DA MAE
                            al_draw_filled_rounded_rectangle(
                                367, 395, 427, 455,
                                8, 8,
                                al_map_rgb(236, 150, 190)
                            );

                            al_draw_rounded_rectangle(
                                367, 395, 427, 455,
                                8, 8,
                                al_map_rgb(157, 23, 77),
                                3
                            );

                            al_draw_text(
                                font,
                                al_map_rgb(255, 255, 255),
                                397, 415,
                                ALLEGRO_ALIGN_CENTRE, "X"
                            );

                            // CARTAO DO PAI
                            al_draw_filled_rounded_rectangle(
                                597, 395, 657, 455,
                                8, 8,
                                al_map_rgb(120, 170, 230)
                            );

                            al_draw_rounded_rectangle(
                                597, 395, 657, 455,
                                8, 8,
                                al_map_rgb(29, 78, 216),
                                3
                            );

                            al_draw_text(
                                font,
                                al_map_rgb(255, 255, 255),
                                627, 415,
                                ALLEGRO_ALIGN_CENTRE,
                                "Y"
                            );

                            // CAMPO DE RESPOSTA
                            al_draw_filled_rounded_rectangle(
                                390, 520, 630, 590,
                                10, 10,
                                al_map_rgb(255, 255, 255)
                            );

                            al_draw_rounded_rectangle(
                                390, 520, 630, 590,
                                10, 10,
                                al_map_rgb(22, 163, 74),
                                3
                            );

                            al_draw_text(
                                font,
                                al_map_rgb(35, 65, 43),
                                510, 540,
                                ALLEGRO_ALIGN_CENTRE,
                                "CAMPO DE RESPOSTA"
                            );

                            // CROMOSSOMO ACOMPANHA O MOUSE
                            if (arrastando_cromossomo == 1) {

                                // ARRASTANDO O X DA MAE
                                if (cromossomo_selecionado == 1) {

                                    al_draw_filled_rounded_rectangle(
                                        mouse_x - 30, mouse_y - 30,
                                        mouse_x + 30, mouse_y + 30,
                                        8, 8,
                                        al_map_rgb(236, 150, 190)
                                    );

                                    al_draw_rounded_rectangle(
                                        mouse_x - 30, mouse_y - 30,
                                        mouse_x + 30, mouse_y + 30,
                                        8, 8,
                                        al_map_rgb(157, 23, 77),
                                        3
                                    );

                                    al_draw_text(
                                        font,
                                        al_map_rgb(255, 255, 255),
                                        mouse_x, mouse_y - 10,
                                        ALLEGRO_ALIGN_CENTRE,
                                        "X"
                                    );
                                }

                                // ARRASTANDO O Y DO PAI
                                else if (cromossomo_selecionado == 2) {

                                    al_draw_filled_rounded_rectangle(
                                        mouse_x - 30, mouse_y - 30,
                                        mouse_x + 30, mouse_y + 30,
                                        8, 8,
                                        al_map_rgb(120, 170, 230)
                                    );

                                    al_draw_rounded_rectangle(
                                        mouse_x - 30, mouse_y - 30,
                                        mouse_x + 30, mouse_y + 30,
                                        8, 8,
                                        al_map_rgb(29, 78, 216),
                                        3
                                    );

                                    al_draw_text(
                                        font,
                                        al_map_rgb(255, 255, 255),
                                        mouse_x, mouse_y - 10,
                                        ALLEGRO_ALIGN_CENTRE,
                                        "Y"
                                    );
                                }

                            }
                        }
                    

                        // OUTRAS CASAS - MANTEM AS ALTERNATIVAS ANTIGAS
                        else {

                            for (int i = 0; i < 4; i++) {

                                float y_alt = 370 + i * 48;

                                al_draw_filled_rounded_rectangle(
                                    190, y_alt,
                                    834, y_alt + 36,
                                    7, 7,
                                    al_map_rgb(255, 255, 255)
                                );

                                al_draw_rounded_rectangle(
                                    190, y_alt,
                                    834, y_alt + 36,
                                    7, 7,
                                    al_map_rgb(130, 160, 125),
                                    2
                                );

                                al_draw_text(
                                    font,
                                    al_map_rgb(35, 65, 43),
                                    215,
                                    y_alt + 11,
                                    ALLEGRO_ALIGN_LEFT,
                                    alternativas_casas[popup_casa][i]
                                );
                            }
                        }
                    }
                     
                    else {

                        // EXPLICACAO DEPOIS DE ACERTAR
                        al_draw_text(
                            font,
                            al_map_rgb(40, 120, 55),
                            LARGURA_TELA / 2,
                            370,
                            ALLEGRO_ALIGN_CENTRE,
                            "RESPOSTA CORRETA!"
                        );

                        al_draw_multiline_text(
                            font,
                            al_map_rgb(35, 65, 43),
                            170, 410,
                            680,
                            25,
                            ALLEGRO_ALIGN_LEFT,
                            explicacoes_casas[popup_casa]
                        );
                    }

                    al_draw_text(
                        font,
                        al_map_rgb(35, 65, 43),
                        LARGURA_TELA / 2,
                        600,
                        ALLEGRO_ALIGN_CENTRE,
                        mensagem_casa
                    );

                    al_draw_text(
                        font,
                        al_map_rgb(35, 65, 43),
                        LARGURA_TELA / 2,
                        660,
                        ALLEGRO_ALIGN_CENTRE,
                        "Aperte E ou ESC para fechar"
                    );
                }

                al_flip_display();
            }
        }
    }

    // =====================================
    // LIBERAR MEMORIA
    // =====================================
    al_destroy_bitmap(titulo);
    al_destroy_bitmap(seta);
    al_destroy_bitmap(sheet_pedro);
    al_destroy_bitmap(sheet_amanda);
    al_destroy_bitmap(fundo);
    al_destroy_bitmap(fundo_fazenda);
    al_destroy_bitmap(fundo_fase2);
    al_destroy_bitmap(img_vagem[0]);

    for (int i = 0; i < NUM_ERVILHAS; i++) {
        al_destroy_bitmap(ervilhas[i].imagem);
    }

    al_destroy_font(font);
    al_destroy_timer(timer);
    al_destroy_event_queue(event_queue);
    al_destroy_display(display);

    return 0;
}