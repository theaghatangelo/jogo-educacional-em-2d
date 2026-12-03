#include <stdio.h>
#include <stdlib.h>     // rand() E srand(): NUMEROS SORTEADOS
#include <time.h>       // time(): SEMENTE DO SORTEIO
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>

// CONFIGURACOES
#define LARGURA_TELA 1024
#define ALTURA_TELA 800
#define DISTANCIA_PERTO 15
#define NUM_LOCAIS 3

// 1 = NAO GUARDA UMA SEGUNDA COPIA DAS IMAGENS NA RAM (ECONOMIZA MEMORIA NO WINDOWS)
// SE AS IMAGENS FICAREM EM BRANCO DEPOIS DE BLOQUEAR A TELA DO PC, TROQUE PARA 0
#define ECONOMIZAR_MEMORIA_VIDEO 1

// SPRITE SHEET
#define TAM_SPRITE 200                  // TAMANHO DE CADA QUADRO NO ARQUIVO .PNG
#define ESCALA_SPRITE 0.5f
#define FRAME_SPRITE 100                // TAM_SPRITE * ESCALA_SPRITE (TAMANHO NA TELA)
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

// LAGO: CHEGUE PERTO E APERTE E PARA PESCAR
#define POPUP_LAGO 3    // NUMERO DO POP-UP DO LAGO (0, 1 E 2 JA SAO USADOS)
#define LAGO_X1 31      // AREA DO LAGO NO MAPA (MESMA DA HITBOX)
#define LAGO_Y1 212
#define LAGO_X2 178
#define LAGO_Y2 305
#define NUM_PEIXES 3
#define AGUA_X1 212     // RETANGULO DA AGUA DENTRO DO POP-UP
#define AGUA_Y1 180
#define AGUA_X2 812
#define AGUA_Y2 560
#define BOIA_X 512      // POSICAO DA BOIA (MEIO DA AGUA)
#define BOIA_Y 330
#define NUM_BOLHAS 12   // BOLHINHAS DE ENFEITE SUBINDO NA AGUA
#define VARA_CABO_X 960 // VARA DE PESCA: PONTA DO CABO (FORA DA AGUA, A DIREITA)
#define VARA_CABO_Y 560
#define VARA_PONTA_X 600 // PONTA DA VARA (EM CIMA DA AGUA)
#define VARA_PONTA_Y 90

// ESTADOS DA PESCARIA
#define LAGO_ESPERA 0   // AGUA CALMA, ESPERANDO O PEIXE
#define LAGO_GLUP 1     // GLUP GLUP! HORA DE APERTAR ESPACO
#define LAGO_PESCOU 2   // MOSTRANDO O PEIXE PESCADO
#define LAGO_FALHOU 3   // O PEIXE ESCAPOU (OU APERTOU CEDO DEMAIS)

// TEMPOS (EM QUADROS: 60 QUADROS = 1 SEGUNDO)
#define ESPERA_MIN 120  // ESPERA MINIMA ATE O GLUP (2 SEGUNDOS)
#define ESPERA_SORTE 180 // + ATE 3 SEGUNDOS SORTEADOS
#define TEMPO_GLUP 50   // TEMPO PARA APERTAR ESPACO (UM POUCO MENOS DE 1 SEGUNDO)
#define TEMPO_MENSAGEM 120 // TEMPO QUE A MENSAGEM FICA NA TELA (2 SEGUNDOS)

// EASTER EGG: TRIGO ESCONDIDO NO CAMPO DE ERVILHAS + VACA
#define POPUP_VACA 4                // NUMERO DO POP-UP DA VACA
#define TRIGO_X (FAZ_X + 462)       // CANTO DE CIMA, A DIREITA DO CAMPO
#define TRIGO_Y (FAZ_Y + 14)
#define TRIGO_L 30                  // LARGURA DO TRIGO
#define TRIGO_A 46                  // ALTURA DO TRIGO
#define VACA_X1 130                 // AREA DA VACA NO MAPA (MESMA DA HITBOX)
#define VACA_Y1 640
#define VACA_X2 245
#define VACA_Y2 705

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

// SETA PARA VOLTAR A FASE 1 (BORDA ESQUERDA DA FASE 2, ENTRE AS CASAS ROSA E VERMELHA)
#define SETA_VOLTA_X 8
#define SETA_VOLTA_Y 468

// ONDE O PERSONAGEM APARECE AO MUDAR DE FASE (AFASTADO DA SETA PARA NAO VOLTAR SOZINHO)
#define ENTRADA_FASE2_X 860
#define ENTRADA_FASE2_Y 380
#define ENTRADA_FASE1_X 40
#define ENTRADA_FASE1_Y 400

// ESTADOS DO JOGO
typedef enum {
    ESTADO_TELA_INICIAL,
    ESTADO_FASE_1,
    ESTADO_FASE_2,
    ESTADO_CERTIFICADO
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

// PEIXES DO LAGO
// GENOTIPO: 0 = AA (ESCURO) | 1 = Aa (ESCURO) | 2 = aa (DOURADO)
typedef struct {
    int genotipo;
    int pescado;    // 1 = JA FOI PESCADO
} Peixe;

// BOLHINHAS DE ENFEITE NA AGUA
typedef struct {
    float x, y;     // POSICAO
    float vel;      // VELOCIDADE PARA CIMA
} Bolha;

// =====================================
// CARREGAMENTO ECONOMICO DE IMAGENS
// Carrega o PNG, copia so a parte/tamanho que o jogo usa e libera o original
// (o original grande nao fica ocupando memoria).
// =====================================

// COPIA UMA REGIAO DE "orig" PARA UM BITMAP NOVO (w x h) E LIBERA "orig"
static ALLEGRO_BITMAP* converter(ALLEGRO_BITMAP* orig,
    float sx, float sy, float sw, float sh,
    int w, int h, int dw, int dh) {

    if (!orig) return NULL;

    ALLEGRO_BITMAP* destino = al_create_bitmap(w, h);

    if (destino) {
        ALLEGRO_BITMAP* alvo_anterior = al_get_target_bitmap();
        int op, src, dst;

        // COPIA OS PIXELS (INCLUINDO A TRANSPARENCIA) SEM MISTURAR
        al_get_blender(&op, &src, &dst);
        al_set_target_bitmap(destino);
        al_clear_to_color(al_map_rgba(0, 0, 0, 0));
        al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ZERO);

        al_draw_scaled_bitmap(orig, sx, sy, sw, sh, 0, 0, dw, dh, 0);

        al_set_blender(op, src, dst);
        al_set_target_bitmap(alvo_anterior);
    }

    al_destroy_bitmap(orig);
    return destino;
}

// IMAGEM REDIMENSIONADA PARA w x h
static ALLEGRO_BITMAP* carregar_tamanho(const char* arquivo, int w, int h) {
    ALLEGRO_BITMAP* orig = al_load_bitmap(arquivo);
    if (!orig) return NULL;

    return converter(orig, 0, 0,
        al_get_bitmap_width(orig), al_get_bitmap_height(orig),
        w, h, w, h);
}

// IMAGEM MULTIPLICADA POR UM FATOR (EX.: 0.5 = METADE DO TAMANHO)
static ALLEGRO_BITMAP* carregar_fator(const char* arquivo, float fator) {
    ALLEGRO_BITMAP* orig = al_load_bitmap(arquivo);
    if (!orig) return NULL;

    int w = (int)(al_get_bitmap_width(orig) * fator + 0.5f);
    int h = (int)(al_get_bitmap_height(orig) * fator + 0.5f);

    return converter(orig, 0, 0,
        al_get_bitmap_width(orig), al_get_bitmap_height(orig),
        w, h, w, h);
}

// IMAGEM DESENHADA 1:1 NO CANTO DA TELA: GUARDA SO A PARTE QUE APARECE (w x h)
static ALLEGRO_BITMAP* carregar_recortado(const char* arquivo, int w, int h) {
    ALLEGRO_BITMAP* orig = al_load_bitmap(arquivo);
    if (!orig) return NULL;

    int ow = al_get_bitmap_width(orig);
    int oh = al_get_bitmap_height(orig);
    int cw = (ow < w) ? ow : w;
    int ch = (oh < h) ? oh : h;

    return converter(orig, 0, 0, cw, ch, w, h, cw, ch);
}

// IMAGEM QUE NUNCA PASSA DE max_w x max_h (SO REDUZ, MANTEM A PROPORCAO)
static ALLEGRO_BITMAP* carregar_limitado(const char* arquivo, int max_w, int max_h) {
    ALLEGRO_BITMAP* orig = al_load_bitmap(arquivo);
    if (!orig) return NULL;

    int ow = al_get_bitmap_width(orig);
    int oh = al_get_bitmap_height(orig);

    if (ow <= max_w && oh <= max_h) {
        return orig;
    }

    float fw = (float)max_w / ow;
    float fh = (float)max_h / oh;
    float f = (fw < fh) ? fw : fh;

    int w = (int)(ow * f + 0.5f);
    int h = (int)(oh * f + 0.5f);

    if (w < 1) w = 1;
    if (h < 1) h = 1;

    return converter(orig, 0, 0, ow, oh, w, h, w, h);
}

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
static int tabela_certa(const int celulas[4], const int gabarito[4]) {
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

// CELULAS DOS QUADROS DAS CASAS DA FASE 2
// Cada clique dentro de um quadrado altera o resultado exibido.
static int celula_casa_clicada(float mx, float my) {
    const float x = 400, y = 365, tam = 110, espaco = 10;

    for (int k = 0; k < 4; k++) {
        float x1 = x + (k % 2) * (tam + espaco);
        float y1 = y + (k / 2) * (tam + espaco);

        if (mx >= x1 && mx <= x1 + tam &&
            my >= y1 && my <= y1 + tam) {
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
// DESENHA UM TRIGO PEQUENO (EASTER EGG) COM O CANTO DE CIMA EM (x, y)
static void desenhar_trigo(float x, float y) {

    ALLEGRO_COLOR caule = al_map_rgb(150, 110, 40);
    ALLEGRO_COLOR grao = al_map_rgb(200, 140, 20);

    // CAULE (LINHA DE BAIXO PARA CIMA, NO MEIO)
    al_draw_line(x + 15, y + TRIGO_A, x + 15, y + 8, caule, 2);

    // GRAOS DOS DOIS LADOS DO CAULE
    for (int k = 0; k < 4; k++) {
        al_draw_filled_ellipse(x + 10, y + 12 + k * 7, 5, 3, grao);
        al_draw_filled_ellipse(x + 20, y + 12 + k * 7, 5, 3, grao);
    }

    // GRAO DA PONTA
    al_draw_filled_ellipse(x + 15, y + 6, 3, 5, grao);
}

// DESENHA UM PEIXE COM O CENTRO DO CORPO EM (px, py)
// lado: 1 = OLHANDO PARA A DIREITA | -1 = PARA A ESQUERDA
// esc: TAMANHO (1 = NORMAL, 2 = DOBRO)
static void desenhar_peixe(float px, float py, float lado, int genotipo, float esc) {

    ALLEGRO_COLOR cor;

    // COR: aa = DOURADO | AA OU Aa = ESCURO
    if (genotipo == 2) {
        cor = al_map_rgb(255, 190, 40);
    }
    else {
        cor = al_map_rgb(50, 60, 80);
    }

    // RABO (TRIANGULO ATRAS DO CORPO)
    al_draw_filled_triangle(
        px - lado * 20 * esc, py,
        px - lado * 42 * esc, py - 14 * esc,
        px - lado * 42 * esc, py + 14 * esc,
        cor
    );

    // CORPO
    al_draw_filled_ellipse(px, py, 28 * esc, 14 * esc, cor);

    // OLHO
    al_draw_filled_circle(px + lado * 15 * esc, py - 4 * esc, 4 * esc,
        al_map_rgb(255, 255, 255));
    al_draw_filled_circle(px + lado * 16 * esc, py - 4 * esc, 2 * esc,
        al_map_rgb(0, 0, 0));
}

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

// DESENHA O PERSONAGEM (A SPRITE SHEET JA FOI REDUZIDA PARA FRAME_SPRITE)
static void desenhar_personagem(ALLEGRO_BITMAP* sheet, int direcao,
    int andando, int frame_andando, float x, float y) {

    int linha = andando ? frame_andando : LIN_PARADO;

    al_draw_bitmap_region(
        sheet,
        direcao * FRAME_SPRITE, linha * FRAME_SPRITE,
        FRAME_SPRITE, FRAME_SPRITE,
        x, y,
        0
    );
}

// =====================================
// CERTIFICADO FINAL
// =====================================

// DESENHA UM TEXTO AUMENTADO (A FONTE PADRAO E MUITO PEQUENA)
static void texto_grande(ALLEGRO_FONT* font, ALLEGRO_COLOR cor,
    float cx, float y, int escala, const char* texto) {

    int w = al_get_text_width(font, texto);
    int h = al_get_font_line_height(font);

    if (w <= 0) return;

    ALLEGRO_BITMAP* alvo = al_get_target_bitmap();
    ALLEGRO_BITMAP* tmp = al_create_bitmap(w, h);

    if (!tmp) return;

    al_set_target_bitmap(tmp);
    al_clear_to_color(al_map_rgba(0, 0, 0, 0));
    al_draw_text(font, cor, 0, 0, ALLEGRO_ALIGN_LEFT, texto);

    al_set_target_bitmap(alvo);
    al_draw_scaled_bitmap(
        tmp,
        0, 0, w, h,
        cx - (w * escala) / 2.0f, y,
        w * escala, h * escala,
        0
    );

    al_destroy_bitmap(tmp);
}

// MONTA O CERTIFICADO UMA UNICA VEZ (FUNDO BRANCO, BORDA DOURADA E TEXTOS)
static ALLEGRO_BITMAP* criar_certificado(ALLEGRO_DISPLAY* display,
    ALLEGRO_FONT* font) {

    ALLEGRO_BITMAP* cert = al_create_bitmap(LARGURA_TELA, ALTURA_TELA);

    if (!cert) return NULL;

    ALLEGRO_COLOR texto = al_map_rgb(45, 45, 45);
    ALLEGRO_COLOR dourado = al_map_rgb(212, 175, 55);
    float cx = LARGURA_TELA / 2.0f;

    al_set_target_bitmap(cert);
    al_clear_to_color(al_map_rgb(255, 255, 255));

    // BORDA DOURADA
    al_draw_rectangle(30, 30, LARGURA_TELA - 30, ALTURA_TELA - 30,
        dourado, 10);

    texto_grande(font, texto, cx, 140, 6, "CERTIFICADO");
    texto_grande(font, texto, cx, 235, 3, "DE CONCLUSAO");

    texto_grande(font, texto, cx, 340, 4, "PixelGENETICS");

    texto_grande(font, texto, cx, 440, 2,
        "Parabens! Voce concluiu a jornada de");
    texto_grande(font, texto, cx, 474, 2,
        "descobertas sobre genetica.");

    texto_grande(font, texto, cx, 540, 2,
        "Das ervilhas de Mendel ao daltonismo,");
    texto_grande(font, texto, cx, 574, 2,
        "tipo sanguineo, fator Rh, albinismo");
    texto_grande(font, texto, cx, 608, 2,
        "e sexo do bebe.");

    texto_grande(font, texto, cx, 700, 1,
        "Aperte ENTER ou ESC para sair");

    al_set_target_backbuffer(display);

    return cert;
}

int main() {

    // INICIALIZACAO DO ALLEGRO
    if (!al_init()) {
        printf("Erro ao inicializar Allegro.\n");
        return 1;
    }

    // SEMENTE DO SORTEIO: CADA PARTIDA TEM SORTEIOS DIFERENTES
    srand((unsigned int)time(NULL));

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

    // ICONE DA JANELA (CANTO DE CIMA E BARRA DE TAREFAS)
    // SE O ARQUIVO NAO EXISTIR, O JOGO CONTINUA COM O ICONE PADRAO
    ALLEGRO_BITMAP* icone = al_load_bitmap("icone.png");

    if (icone) {
        al_set_display_icon(display, icone);
    }

#if ECONOMIZAR_MEMORIA_VIDEO
    // NAO GUARDA UMA COPIA EXTRA DE CADA IMAGEM NA MEMORIA RAM
    al_set_new_bitmap_flags(ALLEGRO_NO_PRESERVE_TEXTURE);
#endif

    ALLEGRO_FONT* font = al_create_builtin_font();
    ALLEGRO_TIMER* timer = al_create_timer(1.0 / 60.0);

    if (!font || !timer) {
        printf("Erro ao criar fonte ou temporizador.\n");
        return 1;
    }

    // AJUSTE DA IMAGEM DA TELA INICIAL
    float esc_titulo = (float)ALTURA_TELA / TITULO_ALTURA;
    float recorte_w = LARGURA_TELA / esc_titulo;
    float recorte_x = (TITULO_LARGURA - recorte_w) / 2;

    // IMAGENS
    // TELA INICIAL: JA GUARDADA RECORTADA E NO TAMANHO DA JANELA
    ALLEGRO_BITMAP* titulo = NULL;
    {
        ALLEGRO_BITMAP* original = al_load_bitmap("tela_inicial.png");
        if (!original) {
            printf("Erro: nao encontrei tela_inicial.png\n");
            return 1;
        }

        titulo = converter(original,
            recorte_x, 0, recorte_w, TITULO_ALTURA,
            LARGURA_TELA, ALTURA_TELA, LARGURA_TELA, ALTURA_TELA);

        if (!titulo) {
            printf("Erro ao preparar tela_inicial.png\n");
            return 1;
        }
    }

    // OS PERSONAGENS SO SAO CARREGADOS QUANDO O JOGADOR ESCOLHE UM
    if (!al_filename_exists("pedro_spritesheet.png")) {
        printf("Erro: nao encontrei pedro_spritesheet.png\n");
        return 1;
    }

    if (!al_filename_exists("amanda_spritesheet.png")) {
        printf("Erro: nao encontrei amanda_spritesheet.png\n");
        return 1;
    }

    ALLEGRO_BITMAP* fundo =
        carregar_recortado("tela_fundo.png", LARGURA_TELA, ALTURA_TELA);
    if (!fundo) {
        printf("Erro: nao encontrei tela_fundo.png\n");
        return 1;
    }

    // SETA: GUARDADA COM O MAIOR TAMANHO QUE O JOGO USA (64x64)
    ALLEGRO_BITMAP* seta =
        carregar_tamanho("seta.png", SETA_FASE2_TAM, SETA_FASE2_TAM);
    if (!seta) {
        printf("Erro: nao encontrei seta.png\n");
        return 1;
    }

    ALLEGRO_BITMAP* fundo_fase2 =
        carregar_recortado("fundo_fase_2.png", LARGURA_TELA, ALTURA_TELA);
    if (!fundo_fase2) {
        printf("Erro: nao encontrei fundo_fase_2.png\n");
        return 1;
    }

    // IMAGENS DOS PAIS - CASA DO DALTONISMO (FASE 2), JA NO TAMANHO USADO (80x70)
    ALLEGRO_BITMAP* img_mae = carregar_tamanho("mae.png", 80, 70);
    if (!img_mae) {
        printf("Erro: nao encontrei mae.png\n");
        return 1;
    }

    ALLEGRO_BITMAP* img_pai = carregar_tamanho("pai.png", 80, 70);
    if (!img_pai) {
        printf("Erro: nao encontrei pai.png\n");
        return 1;
    }

    // PERSONAGENS DA CASA AZUL - ALBINISMO (JA NO TAMANHO USADO: 74x74)
    // Ordem do vetor: [0] = AA | [1] = Aa | [2] = aa
    // AA = albino3.png | Aa = albino1.png | aa = albino2.png (albino)
    ALLEGRO_BITMAP* img_albino[3] = {
        carregar_tamanho("albino3.png", 74, 74),
        carregar_tamanho("albino1.png", 74, 74),
        carregar_tamanho("albino2.png", 74, 74)
    };

    for (int i = 0; i < 3; i++) {
        if (!img_albino[i]) {
            printf("Erro: nao encontrei uma das imagens albino1.png, albino2.png ou albino3.png\n");
            return 1;
        }
    }

    ALLEGRO_BITMAP* fundo_fazenda =
        al_load_bitmap("fundo_fazenda.png");

    if (!fundo_fazenda) {
        printf("Erro: nao encontrei fundo_fazenda.png\n");
        return 1;
    }

    // ESTADO DO JOGO
    Estado estado = ESTADO_TELA_INICIAL;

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

    // PERSONAGEM (A SPRITE SHEET E CARREGADA QUANDO O JOGADOR ESCOLHE)
    ALLEGRO_BITMAP* sheet = NULL;

    float largura = FRAME_SPRITE;
    float altura = FRAME_SPRITE;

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

    // PEIXES DO LAGO: { genotipo, pescado }
    // UM DE CADA: ESCURO AA, ESCURO Aa E DOURADO aa (A ORDEM DE PESCA E SORTEADA)
    Peixe peixes[NUM_PEIXES] = {
        { 0, 0 },     // ESCURO AA
        { 1, 0 },     // ESCURO Aa
        { 2, 0 }      // DOURADO aa
    };

    // ESTADO DA PESCARIA
    int lago_estado = LAGO_ESPERA;
    int lago_contador = ESPERA_MIN;     // QUADROS QUE FALTAM NO ESTADO ATUAL
    const char* lago_mensagem = "";     // MENSAGEM QUANDO O PEIXE ESCAPA
    int peixe_explicado = -1;           // PEIXE COM A EXPLICACAO ABERTA (-1 = NENHUM)

    // BOLHINHAS: COMECAM EM LUGARES SORTEADOS DENTRO DA AGUA
    Bolha bolhas[NUM_BOLHAS];

    for (int i = 0; i < NUM_BOLHAS; i++) {
        bolhas[i].x = AGUA_X1 + 20 + rand() % (AGUA_X2 - AGUA_X1 - 40);
        bolhas[i].y = AGUA_Y1 + 20 + rand() % (AGUA_Y2 - AGUA_Y1 - 40);
        bolhas[i].vel = 0.5f + (rand() % 10) / 10.0f;
    }

    int peixe_selecionado = -1;     // ULTIMO PEIXE PESCADO (-1 = NENHUM)

    // EASTER EGG: TRIGO E VACA
    int trigo_coletado = 0;         // 1 = PEGOU O TRIGO NO CAMPO
    int vaca_alimentada = 0;        // 1 = JA DEU O TRIGO PARA A VACA
    int vaca_perto = 0;             // 1 = PERSONAGEM ESTA PERTO DA VACA
    int lago_perto = 0;             // 1 = PERSONAGEM ESTA PERTO DO LAGO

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

        // NUNCA GUARDA UMA IMAGEM MAIOR QUE O TAMANHO DA ERVILHA NA TELA
        ervilhas[i].imagem =
            carregar_limitado(arq_ervilha[i], ERVILHA_TAM, ERVILHA_TAM);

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

    // MENSAGEM DE ERRO MOSTRADA NO POP-UP (VAZIA = NENHUMA)
    char mensagem_casa[120] = "";

    int arrastando_cromossomo = 0;
    int cromossomo_selecionado = 0;

    float mouse_x = 0;
    float mouse_y = 0;

    // QUADROS DA FASE 2: 0 = vazio; os outros valores sao os resultados.
    // Ordem: superior esquerdo, superior direito, inferior esquerdo, inferior direito.
    int tabela_abo[4] = { 0, 0, 0, 0 }; // 1 = IAi | 2 = IBi
    int tabela_rh[4] = { 0, 0, 0, 0 };  // 1 = Rr | 2 = rr
    int tabela_alb[4] = { 0, 0, 0, 0 }; // 1 = AA | 2 = Aa | 3 = aa
    int tabela_sexo[4] = { 0, 0, 0, 0 }; // 1 = XX | 2 = XY

    const int gabarito_abo[4] = { 1, 2, 1, 2 };
    const int gabarito_rh[4] = { 1, 2, 1, 2 };
    const int gabarito_alb[4] = { 1, 2, 2, 3 };
    const int gabarito_sexo[4] = { 1, 2, 1, 2 };

    // PERGUNTAS (SEM DICAS: A RESPOSTA SO APARECE DEPOIS QUE O JOGADOR ACERTA)
    const char* perguntas_casas[NUM_CASAS] = {
        "Um menino nasceu daltonico. O gene do daltonismo esta no cromossomo X. "
        "De quem ele herdou o X? Arraste a imagem ate o campo de resposta.",
        "Pai O (ii) e mae AB (IAIB): clique nos quadrados para montar o cruzamento.",
        "Pai Rh positivo (Rr) e mae Rh negativo (rr): monte o cruzamento.",
        "Monte o cruzamento Aa x Aa: clique nos quadrados para escolher o personagem de cada genotipo.",
        "Mae XX e pai XY: clique nos quadrados para montar as combinacoes possiveis."
    };

    const char* explicacoes_casas[NUM_CASAS] = {
        "O gene do daltonismo fica no cromossomo X. O menino recebe o X da mae e o Y do pai, entao herdou o X da mae.",
        "O cruzamento ii x IAIB produz IAi e IBi. Portanto, os tipos sanguineos possiveis sao A e B, com 50% para cada.",
        "Rr x rr produz 2 Rr e 2 rr. Assim, a chance de Rh negativo (rr) e de 50%.",
        "Aa x Aa produz AA, Aa, Aa e aa. O personagem aa e albino. A chance de albinismo e de 25%.",
        "A mae sempre fornece X. O pai pode fornecer X ou Y. O quadro mostra 50% XX e 50% XY."
    };

    // CERTIFICADO (CRIADO SO QUANDO O JOGADOR TERMINA A FASE 2)
    ALLEGRO_BITMAP* certificado = NULL;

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

            // CARREGA SOMENTE O PERSONAGEM ESCOLHIDO (JA REDUZIDO PARA O TAMANHO DA TELA)
            if (escolhido != -1) {

                sheet = carregar_fator(
                    (escolhido == 0) ? "pedro_spritesheet.png"
                    : "amanda_spritesheet.png",
                    ESCALA_SPRITE
                );

                if (!sheet) {
                    printf("Erro ao carregar a spritesheet do personagem.\n");
                    return 1;
                }

                // A TELA INICIAL NAO E MAIS NECESSARIA
                al_destroy_bitmap(titulo);
                titulo = NULL;

                estado = ESTADO_FASE_1;
            }

            // DESENHO DA TELA INICIAL
            if (event.type == ALLEGRO_EVENT_TIMER &&
                estado == ESTADO_TELA_INICIAL) {

                al_draw_bitmap(titulo, 0, 0, 0);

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
                    // LAGO: ABRE A PESCARIA COM A AGUA CALMA E UMA ESPERA SORTEADA
                    else if (lago_perto) {

                        popup_aberto = POPUP_LAGO;
                        peixe_explicado = -1;
                        lago_estado = LAGO_ESPERA;
                        lago_contador = ESPERA_MIN + rand() % ESPERA_SORTE;
                    }
                    // EASTER EGG: DA O TRIGO PARA A VACA
                    else if (vaca_perto && trigo_coletado && !vaca_alimentada) {

                        popup_aberto = POPUP_VACA;
                        vaca_alimentada = 1;
                        trigo_coletado = 0;     // O TRIGO FOI COMIDO
                    }
                }

                // FECHAR COM ESC
                if (event.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                    popup_aberto = -1;
                }
            }

            // =====================================
            // CLIQUE NOS PEIXES PESCADOS: ABRE A EXPLICACAO DO GENE
            // (SO DEPOIS DE PESCAR TODOS - AI O PEIXE i FICA NA COLUNA i)
            // =====================================
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
                event.mouse.button == 1 &&
                popup_aberto == POPUP_LAGO) {

                int pescados = 0;
                for (int i = 0; i < NUM_PEIXES; i++) {
                    if (peixes[i].pescado) pescados++;
                }

                if (pescados == NUM_PEIXES) {

                    // CLIQUE FORA DOS PEIXES FECHA A EXPLICACAO
                    peixe_explicado = -1;

                    for (int i = 0; i < NUM_PEIXES; i++) {

                        float fx = LARGURA_TELA / 2 - (NUM_PEIXES - 1) * 45 + i * 90;   // MESMA CONTA DO DESENHO

                        // AREA DO PEIXE: RABO + CORPO + GENOTIPO EM CIMA
                        if (event.mouse.x >= fx - 45 &&
                            event.mouse.x <= fx + 30 &&
                            event.mouse.y >= AGUA_Y2 - 75 &&
                            event.mouse.y <= AGUA_Y2 - 20) {

                            peixe_explicado = i;
                        }
                    }
                }
            }

            // =====================================
            // ESPACO NA PESCARIA: TENTA FISGAR O PEIXE
            // =====================================
            if (event.type == ALLEGRO_EVENT_KEY_DOWN &&
                event.keyboard.keycode == ALLEGRO_KEY_SPACE &&
                popup_aberto == POPUP_LAGO) {

                // QUANTOS PEIXES AINDA FALTAM PESCAR
                int faltam = 0;
                for (int i = 0; i < NUM_PEIXES; i++) {
                    if (!peixes[i].pescado) faltam++;
                }

                // GLUP GLUP: PESCOU! SORTEIA UM PEIXE QUE AINDA NAO FOI PESCADO
                if (lago_estado == LAGO_GLUP && faltam > 0) {

                    int sorteado = rand() % faltam;

                    for (int i = 0; i < NUM_PEIXES; i++) {
                        if (!peixes[i].pescado) {
                            if (sorteado == 0) {
                                peixes[i].pescado = 1;
                                peixe_selecionado = i;
                                break;
                            }
                            sorteado--;
                        }
                    }

                    lago_estado = LAGO_PESCOU;
                    lago_contador = TEMPO_MENSAGEM;
                }

                // APERTOU ANTES DO GLUP: O PEIXE SE ASSUSTA
                else if (lago_estado == LAGO_ESPERA && faltam > 0) {

                    lago_estado = LAGO_FALHOU;
                    lago_contador = TEMPO_MENSAGEM;
                    lago_mensagem = "Cedo demais! O peixe se assustou...";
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

                // EASTER EGG: CLIQUE NO TRIGO ESCONDIDO
                if (!trigo_coletado && !vaca_alimentada &&
                    event.mouse.x >= TRIGO_X &&
                    event.mouse.x <= TRIGO_X + TRIGO_L &&
                    event.mouse.y >= TRIGO_Y &&
                    event.mouse.y <= TRIGO_Y + TRIGO_A) {

                    trigo_coletado = 1;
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

                    x = ENTRADA_FASE2_X;
                    y = ENTRADA_FASE2_Y;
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

                // VERIFICA SE ESTA PERTO DO LAGO
                lago_perto =
                    x + largura > LAGO_X1 - DISTANCIA_PERTO &&
                    x < LAGO_X2 + DISTANCIA_PERTO &&
                    y + altura > LAGO_Y1 - DISTANCIA_PERTO &&
                    y < LAGO_Y2 + DISTANCIA_PERTO;

                // VERIFICA SE ESTA PERTO DA VACA
                vaca_perto =
                    x + largura > VACA_X1 - DISTANCIA_PERTO &&
                    x < VACA_X2 + DISTANCIA_PERTO &&
                    y + altura > VACA_Y1 - DISTANCIA_PERTO &&
                    y < VACA_Y2 + DISTANCIA_PERTO;

                // =====================================
                // DESENHO DO MAPA
                // =====================================
                al_draw_bitmap(fundo, 0, 0, 0);

                // DESENHO DO PERSONAGEM
                desenhar_personagem(sheet, direcao, andando,
                    ciclo[passo], x, y);

                // SETA PARA A PROXIMA FASE (FICA PARADA)
                if (fase2_liberada) {

                    al_draw_rotated_bitmap(
                        seta,
                        SETA_FASE2_TAM / 2.0f,
                        SETA_FASE2_TAM / 2.0f,
                        SETA_FASE2_X + SETA_FASE2_TAM / 2.0f,
                        SETA_FASE2_Y + SETA_FASE2_TAM / 2.0f,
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

                // DICA DO LAGO (QUANDO O PERSONAGEM ESTA PERTO DELE)
                if (local_perto == -1 &&
                    popup_aberto == -1 &&
                    lago_perto) {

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
                        "Aperte E para pescar"
                    );
                }

                // DICA DA VACA (SO APARECE SE O JOGADOR TIVER O TRIGO)
                if (local_perto == -1 &&
                    popup_aberto == -1 &&
                    vaca_perto &&
                    trigo_coletado &&
                    !vaca_alimentada) {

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
                        "Aperte E para dar o trigo a vaca"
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

                        // EASTER EGG: TRIGO ESCONDIDO NO CANTO DO CAMPO
                        if (!trigo_coletado && !vaca_alimentada) {
                            desenhar_trigo(TRIGO_X, TRIGO_Y);
                        }
                        else if (trigo_coletado) {

                            al_draw_text(
                                font,
                                al_map_rgb(255, 215, 80),
                                LARGURA_TELA / 2,
                                560,
                                ALLEGRO_ALIGN_CENTRE,
                                "Voce pegou um TRIGO! Quem sera que gosta de trigo?"
                            );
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

                    // =================================
                    // LAGO - PESCARIA GENETICA
                    // =================================
                    else if (popup_aberto == POPUP_LAGO) {

                        ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);
                        const char* nomes_genotipo[3] = { "AA", "Aa", "aa" };

                        // QUANTOS PEIXES JA FORAM PESCADOS
                        int total_pescados = 0;
                        for (int i = 0; i < NUM_PEIXES; i++) {
                            if (peixes[i].pescado) total_pescados++;
                        }

                        // ---------- ATUALIZA O ESTADO DA PESCARIA ----------
                        lago_contador--;

                        if (lago_contador <= 0) {

                            // AGUA CALMA ACABOU: GLUP GLUP! (SO SE AINDA TEM PEIXE)
                            if (lago_estado == LAGO_ESPERA &&
                                total_pescados < NUM_PEIXES) {

                                lago_estado = LAGO_GLUP;
                                lago_contador = TEMPO_GLUP;
                            }
                            // NAO APERTOU A TEMPO: O PEIXE ESCAPA
                            else if (lago_estado == LAGO_GLUP) {

                                lago_estado = LAGO_FALHOU;
                                lago_contador = TEMPO_MENSAGEM;
                                lago_mensagem = "O peixe escapou! Seja mais rapido.";
                            }
                            // MENSAGEM ACABOU: VOLTA A ESPERAR OUTRO PEIXE
                            else if (lago_estado == LAGO_PESCOU ||
                                lago_estado == LAGO_FALHOU) {

                                lago_estado = LAGO_ESPERA;
                                lago_contador = ESPERA_MIN + rand() % ESPERA_SORTE;
                            }
                        }

                        // ---------- AGUA ----------
                        al_draw_filled_rectangle(
                            AGUA_X1, AGUA_Y1, AGUA_X2, AGUA_Y2,
                            al_map_rgb(40, 110, 190)
                        );

                        al_draw_rectangle(
                            AGUA_X1, AGUA_Y1, AGUA_X2, AGUA_Y2,
                            branco, 4
                        );

                        // TITULO A ESQUERDA (PARA A LINHA DA VARA NAO PASSAR POR CIMA)
                        al_draw_text(
                            font, branco,
                            AGUA_X1, AGUA_Y1 - 30,
                            ALLEGRO_ALIGN_LEFT,
                            "LAGO - PESCARIA GENETICA"
                        );

                        // ---------- BOLHINHAS SUBINDO ----------
                        for (int i = 0; i < NUM_BOLHAS; i++) {

                            bolhas[i].y -= bolhas[i].vel;

                            // CHEGOU NA SUPERFICIE: VOLTA PARA O FUNDO EM OUTRO LUGAR
                            if (bolhas[i].y < AGUA_Y1 + 10) {
                                bolhas[i].y = AGUA_Y2 - 10;
                                bolhas[i].x = AGUA_X1 + 20 +
                                    rand() % (AGUA_X2 - AGUA_X1 - 40);
                            }

                            al_draw_circle(
                                bolhas[i].x, bolhas[i].y, 4,
                                al_map_rgba(200, 230, 255, 160), 1.5f
                            );
                        }

                        // ---------- VARA, LINHA E BOIA ----------
                        float boia_y = BOIA_Y;
                        float ponta_y = VARA_PONTA_Y;

                        // NO GLUP A BOIA AFUNDA E A PONTA DA VARA TREME JUNTO
                        if (lago_estado == LAGO_GLUP) {
                            float tremida = ((lago_contador / 4) % 2) * 8;
                            boia_y += tremida;
                            ponta_y += tremida;
                        }

                        // PONTOS AO LONGO DA VARA (CABO -> PONTA)
                        // 25% = FIM DO CABO E MOLINETE | 60% = ONDE A VARA AFINA
                        float dx = VARA_PONTA_X - VARA_CABO_X;
                        float dy = ponta_y - VARA_CABO_Y;
                        float cabo_fim_x = VARA_CABO_X + dx * 0.25f;
                        float cabo_fim_y = VARA_CABO_Y + dy * 0.25f;
                        float meio_x = VARA_CABO_X + dx * 0.60f;
                        float meio_y = VARA_CABO_Y + dy * 0.60f;

                        // VARA: GROSSA PERTO DO CABO E FINA NA PONTA
                        al_draw_line(cabo_fim_x, cabo_fim_y, meio_x, meio_y,
                            al_map_rgb(140, 85, 35), 6);
                        al_draw_line(meio_x, meio_y, VARA_PONTA_X, ponta_y,
                            al_map_rgb(140, 85, 35), 3);

                        // CABO (PARTE ESCURA ONDE SE SEGURA)
                        al_draw_line(VARA_CABO_X, VARA_CABO_Y, cabo_fim_x, cabo_fim_y,
                            al_map_rgb(60, 40, 20), 10);

                        // MOLINETE (CARRETILHA REDONDA NO FIM DO CABO)
                        al_draw_filled_circle(cabo_fim_x, cabo_fim_y + 12, 10,
                            al_map_rgb(150, 150, 160));
                        al_draw_filled_circle(cabo_fim_x, cabo_fim_y + 12, 4,
                            al_map_rgb(70, 70, 80));

                        if (lago_estado == LAGO_PESCOU) {

                            // PESCOU: A LINHA VAI ATE A BOCA DO PEIXE (SEM BOIA)
                            al_draw_line(
                                VARA_PONTA_X, ponta_y,
                                BOIA_X + 56, BOIA_Y - 70,
                                al_map_rgb(230, 230, 230), 1
                            );
                        }
                        else {

                            // LINHA (DA PONTA DA VARA ATE A BOIA)
                            al_draw_line(
                                VARA_PONTA_X, ponta_y,
                                BOIA_X, boia_y - 10,
                                al_map_rgb(230, 230, 230), 1
                            );

                            // BOIA: BRANCA EMBAIXO E VERMELHA EM CIMA
                            al_draw_filled_circle(BOIA_X, boia_y, 10, branco);
                            al_draw_filled_pieslice(
                                BOIA_X, boia_y, 10,
                                ALLEGRO_PI, ALLEGRO_PI,
                                al_map_rgb(220, 40, 40)
                            );
                        }

                        // ---------- O QUE APARECE EM CADA ESTADO ----------
                        if (lago_estado == LAGO_GLUP) {

                            // BOLHAS GRANDES PULSANDO EM VOLTA DA BOIA
                            float r = 14 + (TEMPO_GLUP - lago_contador) % 12;

                            al_draw_circle(BOIA_X - 30, boia_y + 6, r / 2, branco, 2);
                            al_draw_circle(BOIA_X + 28, boia_y + 2, r / 2, branco, 2);
                            al_draw_circle(BOIA_X, boia_y + 4, r + 10, branco, 2);

                            texto_grande(font, al_map_rgb(255, 230, 80),
                                BOIA_X, boia_y - 70, 3, "GLUP GLUP!");

                            texto_grande(font, branco,
                                BOIA_X, BOIA_Y + 50, 2, "APERTE ESPACO!");
                        }
                        else if (lago_estado == LAGO_PESCOU) {

                            // PEIXE PESCADO EM CIMA DA BOIA, NO DOBRO DO TAMANHO
                            desenhar_peixe(BOIA_X, BOIA_Y - 70, 1.0f,
                                peixes[peixe_selecionado].genotipo, 2.0f);

                            texto_grande(font, branco,
                                BOIA_X, BOIA_Y - 130, 2,
                                nomes_genotipo[peixes[peixe_selecionado].genotipo]);

                            al_draw_text(
                                font, al_map_rgb(168, 230, 29),
                                LARGURA_TELA / 2, BOIA_Y + 60,
                                ALLEGRO_ALIGN_CENTRE,
                                "VOCE PESCOU UM PEIXE!"
                            );
                        }
                        else if (lago_estado == LAGO_FALHOU) {

                            al_draw_text(
                                font, al_map_rgb(255, 120, 120),
                                LARGURA_TELA / 2, BOIA_Y + 60,
                                ALLEGRO_ALIGN_CENTRE,
                                lago_mensagem
                            );
                        }

                        // ---------- PEIXES JA PESCADOS (FILEIRA NO FUNDO DA AGUA) ----------
                        int coluna = 0;

                        for (int i = 0; i < NUM_PEIXES; i++) {

                            if (peixes[i].pescado) {

                                float fx = LARGURA_TELA / 2 - (NUM_PEIXES - 1) * 45 + coluna * 90;   // FILEIRA CENTRALIZADA

                                // PEIXE ESCOLHIDO PARA A EXPLICACAO: MOLDURA AMARELA
                                if (i == peixe_explicado) {
                                    al_draw_rectangle(
                                        fx - 48, AGUA_Y2 - 78,
                                        fx + 33, AGUA_Y2 - 18,
                                        al_map_rgb(255, 230, 80), 3
                                    );
                                }

                                desenhar_peixe(fx, AGUA_Y2 - 40, 1.0f,
                                    peixes[i].genotipo, 1.0f);

                                al_draw_text(
                                    font, branco,
                                    fx - 5, AGUA_Y2 - 72,
                                    ALLEGRO_ALIGN_CENTRE,
                                    nomes_genotipo[peixes[i].genotipo]
                                );

                                coluna++;
                            }
                        }

                        // ---------- CAIXA DE EXPLICACAO DO GENE ----------
                        if (peixe_explicado != -1) {

                            // 5 LINHAS DE EXPLICACAO PARA CADA GENOTIPO
                            const char* titulos[3] = {
                                "PEIXE ESCURO - AA",
                                "PEIXE ESCURO - Aa",
                                "PEIXE DOURADO - aa"
                            };

                            const char* explicacoes[3][5] = {
                                {   // AA
                                    "Recebeu um A da mae e um A do pai.",
                                    "Tem dois alelos dominantes: e HOMOZIGOTO DOMINANTE.",
                                    "Ele e escuro e so pode passar o alelo A.",
                                    "Por isso, TODOS os filhotes dele nascem escuros,",
                                    "nao importa com quem ele cruze."
                                },
                                {   // Aa
                                    "Recebeu um A de um dos pais e um a do outro.",
                                    "E HETEROZIGOTO: o A (dominante) esconde o a.",
                                    "Por fora e igual ao AA, mas guarda o a escondido.",
                                    "Ele pode passar A ou a para os filhotes.",
                                    "Com outro Aa, 25% dos filhotes nascem dourados (aa)."
                                },
                                {   // aa
                                    "Recebeu um a da mae e um a do pai.",
                                    "E HOMOZIGOTO RECESSIVO: nao tem nenhum A",
                                    "para esconder o a, entao a cor dourada aparece.",
                                    "Dois dourados (aa x aa) so tem filhotes dourados.",
                                    "No peixe-zebra de laboratorio, o dourado e recessivo!"
                                }
                            };

                            int g = peixes[peixe_explicado].genotipo;

                            // CAIXA
                            al_draw_filled_rectangle(
                                252, 200, 772, 450,
                                al_map_rgb(20, 40, 80)
                            );
                            al_draw_rectangle(
                                252, 200, 772, 450,
                                al_map_rgb(255, 230, 80), 3
                            );

                            // TITULO GRANDE
                            texto_grande(font, al_map_rgb(255, 230, 80),
                                LARGURA_TELA / 2, 215, 2, titulos[g]);

                            // LINHAS DA EXPLICACAO
                            for (int k = 0; k < 5; k++) {

                                al_draw_text(
                                    font, branco,
                                    LARGURA_TELA / 2, 260 + k * 24,
                                    ALLEGRO_ALIGN_CENTRE,
                                    explicacoes[g][k]
                                );
                            }

                            // O QUE E ALELO + COMO FECHAR
                            al_draw_text(
                                font, al_map_rgb(120, 200, 255),
                                LARGURA_TELA / 2, 395,
                                ALLEGRO_ALIGN_CENTRE,
                                "Alelo = cada versao do gene (A ou a)"
                            );

                            al_draw_text(
                                font, al_map_rgb(180, 180, 180),
                                LARGURA_TELA / 2, 425,
                                ALLEGRO_ALIGN_CENTRE,
                                "Clique fora dos peixes para fechar"
                            );
                        }

                        // ---------- TEXTOS EMBAIXO DA AGUA ----------

                        // FAIXA ESCURA COM A DICA (OU A CONCLUSAO, SE JA PESCOU TODOS)
                        al_draw_filled_rectangle(
                            AGUA_X1, 572, AGUA_X2, 604,
                            al_map_rgba(0, 0, 0, 200)
                        );

                        if (total_pescados < NUM_PEIXES) {

                            texto_grande(font, al_map_rgb(255, 230, 80),
                                LARGURA_TELA / 2, 580, 2,
                                "Aperte ESPACO no GLUP GLUP!");
                        }
                        else {

                            al_draw_text(
                                font, al_map_rgb(120, 200, 255),
                                LARGURA_TELA / 2, 584,
                                ALLEGRO_ALIGN_CENTRE,
                                "Repare: peixes escuros iguais podem ser AA ou Aa!"
                            );
                        }

                        // PESCOU TODOS: CONVIDA A CLICAR NOS PEIXES
                        if (total_pescados == NUM_PEIXES) {

                            al_draw_text(
                                font, al_map_rgb(255, 230, 80),
                                LARGURA_TELA / 2, 615,
                                ALLEGRO_ALIGN_CENTRE,
                                "Clique em um peixe para saber mais sobre o gene dele!"
                            );
                        }

                        // RESULTADO DO ULTIMO PEIXE PESCADO
                        else if (peixe_selecionado != -1) {

                            const char* resultado;
                            ALLEGRO_COLOR cor_resultado;

                            if (peixes[peixe_selecionado].genotipo == 0) {
                                resultado = "ESCURO - AA: dois genes dominantes (A)";
                                cor_resultado = al_map_rgb(168, 230, 29);
                            }
                            else if (peixes[peixe_selecionado].genotipo == 1) {
                                resultado = "ESCURO - Aa: o A (dominante) esconde o a";
                                cor_resultado = al_map_rgb(168, 230, 29);
                            }
                            else {
                                resultado = "DOURADO - aa: recessivo, so aparece com dois a";
                                cor_resultado = al_map_rgb(255, 194, 14);
                            }

                            al_draw_text(
                                font, cor_resultado,
                                LARGURA_TELA / 2, 615,
                                ALLEGRO_ALIGN_CENTRE,
                                resultado
                            );
                        }

                        // CONTAGEM
                        char contagem_peixes[40];

                        snprintf(
                            contagem_peixes,
                            sizeof(contagem_peixes),
                            "Pescados: %d/%d",
                            total_pescados,
                            NUM_PEIXES
                        );

                        al_draw_text(
                            font, branco,
                            LARGURA_TELA / 2, 640,
                            ALLEGRO_ALIGN_CENTRE,
                            contagem_peixes
                        );

                        al_draw_text(
                            font, branco,
                            LARGURA_TELA / 2, 670,
                            ALLEGRO_ALIGN_CENTRE,
                            "Aperte E ou ESC para fechar"
                        );
                    }

                    // =================================
                    // EASTER EGG - VACA COMENDO O TRIGO
                    // =================================
                    else if (popup_aberto == POPUP_VACA) {

                        ALLEGRO_COLOR branco = al_map_rgb(255, 255, 255);

                        // CAIXA DA MENSAGEM
                        al_draw_filled_rectangle(
                            162, 290, 862, 510,
                            al_map_rgb(60, 120, 40)
                        );

                        al_draw_rectangle(
                            162, 290, 862, 510,
                            branco, 4
                        );

                        // TRIGO NO MEIO, EM CIMA DO TEXTO
                        desenhar_trigo(LARGURA_TELA / 2 - TRIGO_L / 2, 305);

                        al_draw_text(
                            font, al_map_rgb(255, 215, 80),
                            LARGURA_TELA / 2, 370,
                            ALLEGRO_ALIGN_CENTRE,
                            "MUUU! A vaca adorou o trigo!"
                        );

                        al_draw_text(
                            font, branco,
                            LARGURA_TELA / 2, 410,
                            ALLEGRO_ALIGN_CENTRE,
                            "Curiosidade: nas vacas holandesas, a pelagem PRETA e dominante"
                        );

                        al_draw_text(
                            font, branco,
                            LARGURA_TELA / 2, 430,
                            ALLEGRO_ALIGN_CENTRE,
                            "e a VERMELHA e recessiva - igualzinho as ervilhas do Mendel!"
                        );

                        al_draw_text(
                            font, branco,
                            LARGURA_TELA / 2, 480,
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

            // INTERACOES COM O MOUSE NA FASE 2
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
                event.mouse.button == 1) {

                mouse_x = event.mouse.x;
                mouse_y = event.mouse.y;

                // CASA AMARELA: seleciona a mae ou o pai para arrastar.
                if (popup_casa == 0 && !casa_ok[0]) {
                    if (mouse_x >= 357 && mouse_x <= 437 &&
                        mouse_y >= 390 && mouse_y <= 460) {
                        cromossomo_selecionado = 1;
                        arrastando_cromossomo = 1;
                    }
                    else if (mouse_x >= 587 && mouse_x <= 667 &&
                        mouse_y >= 390 && mouse_y <= 460) {
                        cromossomo_selecionado = 2;
                        arrastando_cromossomo = 1;
                    }
                }

                // CASAS ROSA, VERDE, AZUL E VERMELHA: clique altera a celula.
                else if (popup_casa >= 1 && popup_casa <= 4 &&
                    !casa_ok[popup_casa]) {

                    int k = celula_casa_clicada(mouse_x, mouse_y);

                    if (k != -1) {
                        if (popup_casa == 1) {
                            tabela_abo[k] = (tabela_abo[k] + 1) % 3;
                            if (tabela_certa(tabela_abo, gabarito_abo)) {
                                casa_ok[1] = 1;
                            }
                        }
                        else if (popup_casa == 2) {
                            tabela_rh[k] = (tabela_rh[k] + 1) % 3;
                            if (tabela_certa(tabela_rh, gabarito_rh)) {
                                casa_ok[2] = 1;
                            }
                        }
                        else if (popup_casa == 3) {
                            tabela_alb[k] = (tabela_alb[k] + 1) % 4;
                            if (tabela_certa(tabela_alb, gabarito_alb)) {
                                casa_ok[3] = 1;
                            }
                        }
                        else if (popup_casa == 4) {
                            tabela_sexo[k] = (tabela_sexo[k] + 1) % 3;
                            if (tabela_certa(tabela_sexo, gabarito_sexo)) {
                                casa_ok[4] = 1;
                            }
                        }
                    }
                }
            }

            // SOLTAR A IMAGEM NA AREA DE RESPOSTA DA CASA AMARELA
            if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP &&
                event.mouse.button == 1 && arrastando_cromossomo) {

                mouse_x = event.mouse.x;
                mouse_y = event.mouse.y;

                if (mouse_x >= 390 && mouse_x <= 630 &&
                    mouse_y >= 520 && mouse_y <= 590) {
                    if (cromossomo_selecionado == 1) {
                        casa_ok[0] = 1;
                        definir_mensagem(mensagem_casa, sizeof(mensagem_casa), "");
                    }
                    else {
                        definir_mensagem(mensagem_casa, sizeof(mensagem_casa),
                            "Resposta incorreta. Tente novamente!");
                    }
                }
                arrastando_cromossomo = 0;
                cromossomo_selecionado = 0;
            }

            // TECLADO: abre e fecha as casas (tambem da para rever as ja concluidas)
            if (event.type == ALLEGRO_EVENT_KEY_DOWN) {
                int tecla = event.keyboard.keycode;

                if (popup_casa == -1) {
                    if (tecla == ALLEGRO_KEY_E && casa_perto != -1) {
                        popup_casa = casa_perto;
                        definir_mensagem(mensagem_casa, sizeof(mensagem_casa), "");
                    }
                }
                else if (tecla == ALLEGRO_KEY_E || tecla == ALLEGRO_KEY_ESCAPE) {
                    popup_casa = -1;
                    arrastando_cromossomo = 0;
                    cromossomo_selecionado = 0;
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

                // CHEGOU PERTO DA SETA DA ESQUERDA: VOLTA PARA A FASE 1
                if (popup_casa == -1 &&
                    x + largura > SETA_VOLTA_X - DISTANCIA_PERTO &&
                    x < SETA_VOLTA_X + SETA_FASE2_TAM + DISTANCIA_PERTO &&
                    y + altura > SETA_VOLTA_Y - DISTANCIA_PERTO &&
                    y < SETA_VOLTA_Y + SETA_FASE2_TAM + DISTANCIA_PERTO) {

                    estado = ESTADO_FASE_1;

                    x = ENTRADA_FASE1_X;
                    y = ENTRADA_FASE1_Y;
                    direcao = COL_DIREITA;
                    popup_aberto = -1;
                    local_perto = -1;

                    continue;
                }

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

                // TODAS AS CASAS CONCLUIDAS E POP-UP FECHADO: VAI PARA O CERTIFICADO
                if (total_casas == NUM_CASAS && popup_casa == -1) {

                    if (!certificado) {
                        certificado = criar_certificado(display, font);
                    }

                    estado = ESTADO_CERTIFICADO;

                    continue;
                }

                // MAPA E PERSONAGEM
                al_draw_bitmap(fundo_fase2, 0, 0, 0);

                desenhar_personagem(sheet, direcao, andando,
                    ciclo[passo], x, y);

                // SETA PARA VOLTAR A FASE 1 (FICA PARADA)
                al_draw_filled_rectangle(
                    SETA_VOLTA_X - 4, SETA_VOLTA_Y - 22,
                    SETA_VOLTA_X + SETA_FASE2_TAM + 4, SETA_VOLTA_Y - 4,
                    al_map_rgba(0, 0, 0, 170)
                );

                al_draw_text(
                    font,
                    al_map_rgb(255, 255, 255),
                    SETA_VOLTA_X + SETA_FASE2_TAM / 2.0f,
                    SETA_VOLTA_Y - 17,
                    ALLEGRO_ALIGN_CENTRE,
                    "Fase 1"
                );

                // SETA APONTANDO PARA A ESQUERDA (-90 GRAUS)
                al_draw_rotated_bitmap(
                    seta,
                    SETA_FASE2_TAM / 2.0f,
                    SETA_FASE2_TAM / 2.0f,
                    SETA_VOLTA_X + SETA_FASE2_TAM / 2.0f,
                    SETA_VOLTA_Y + SETA_FASE2_TAM / 2.0f,
                    -1.5707963f,
                    0
                );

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

                // DICA PARA ENTRAR NAS CASAS
                if (casa_perto != -1 && popup_casa == -1) {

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
                // POP-UP DO MINI JOGO (UMA UNICA TELA)
                // =====================================
                if (popup_casa != -1) {

                    ALLEGRO_COLOR cor_texto = al_map_rgb(35, 65, 43);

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
                        cor_texto,
                        LARGURA_TELA / 2,
                        130,
                        ALLEGRO_ALIGN_CENTRE,
                        "%s",
                        casas[popup_casa].nome
                    );

                    al_draw_textf(
                        font,
                        cor_texto,
                        LARGURA_TELA / 2,
                        155,
                        ALLEGRO_ALIGN_CENTRE,
                        "MINI JOGO: %s",
                        casas[popup_casa].descricao
                    );

                    al_draw_multiline_text(
                        font,
                        cor_texto,
                        170, 210,
                        680,
                        25,
                        ALLEGRO_ALIGN_LEFT,
                        perguntas_casas[popup_casa]
                    );

                    // CASA AMARELA - DALTONISMO
                    if (popup_casa == 0) {

                        // IMAGEM DA MAE
                        al_draw_bitmap(img_mae, 357, 390, 0);

                        // IMAGEM DO PAI
                        al_draw_bitmap(img_pai, 587, 390, 0);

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

                        if (casa_ok[0]) {
                            // RESPOSTA CERTA FICA DENTRO DO CAMPO
                            al_draw_bitmap(img_mae, 470, 520, 0);
                        }
                        else {
                            al_draw_text(
                                font,
                                cor_texto,
                                510, 551,
                                ALLEGRO_ALIGN_CENTRE,
                                "CAMPO DE RESPOSTA"
                            );
                        }

                        // IMAGEM ACOMPANHA O MOUSE ENQUANTO ARRASTA
                        if (arrastando_cromossomo == 1) {

                            if (cromossomo_selecionado == 1) {
                                al_draw_bitmap(img_mae,
                                    mouse_x - 40, mouse_y - 35, 0);
                            }
                            else if (cromossomo_selecionado == 2) {
                                al_draw_bitmap(img_pai,
                                    mouse_x - 40, mouse_y - 35, 0);
                            }
                        }
                    }

                    // CASAS ROSA, VERDE, AZUL E VERMELHA: QUADROS 2x2
                    else {
                        const float tx[4] = { 400, 520, 400, 520 };
                        const float ty[4] = { 365, 365, 485, 485 };
                        int* tabela = NULL;

                        if (popup_casa == 1) tabela = tabela_abo;
                        if (popup_casa == 2) tabela = tabela_rh;
                        if (popup_casa == 3) tabela = tabela_alb;
                        if (popup_casa == 4) tabela = tabela_sexo;

                        // CABECALHOS DOS PAIS
                        if (popup_casa == 1) {
                            al_draw_text(font, cor_texto, 455, 330, ALLEGRO_ALIGN_CENTRE, "IA");
                            al_draw_text(font, cor_texto, 575, 330, ALLEGRO_ALIGN_CENTRE, "IB");
                            al_draw_text(font, cor_texto, 365, 400, ALLEGRO_ALIGN_CENTRE, "i");
                            al_draw_text(font, cor_texto, 365, 520, ALLEGRO_ALIGN_CENTRE, "i");
                        }
                        else if (popup_casa == 2) {
                            al_draw_text(font, cor_texto, 455, 330, ALLEGRO_ALIGN_CENTRE, "R");
                            al_draw_text(font, cor_texto, 575, 330, ALLEGRO_ALIGN_CENTRE, "r");
                            al_draw_text(font, cor_texto, 365, 400, ALLEGRO_ALIGN_CENTRE, "r");
                            al_draw_text(font, cor_texto, 365, 520, ALLEGRO_ALIGN_CENTRE, "r");
                        }
                        else if (popup_casa == 3) {
                            al_draw_text(font, cor_texto, 455, 330, ALLEGRO_ALIGN_CENTRE, "A");
                            al_draw_text(font, cor_texto, 575, 330, ALLEGRO_ALIGN_CENTRE, "a");
                            al_draw_text(font, cor_texto, 365, 400, ALLEGRO_ALIGN_CENTRE, "A");
                            al_draw_text(font, cor_texto, 365, 520, ALLEGRO_ALIGN_CENTRE, "a");
                        }
                        else {
                            al_draw_text(font, cor_texto, 455, 330, ALLEGRO_ALIGN_CENTRE, "X");
                            al_draw_text(font, cor_texto, 575, 330, ALLEGRO_ALIGN_CENTRE, "Y");
                            al_draw_text(font, cor_texto, 365, 400, ALLEGRO_ALIGN_CENTRE, "X");
                            al_draw_text(font, cor_texto, 365, 520, ALLEGRO_ALIGN_CENTRE, "X");
                        }

                        // QUADRADOS CLICAVEIS
                        for (int k = 0; k < 4; k++) {
                            float x1 = tx[k % 2];
                            float y1 = ty[k];

                            al_draw_filled_rectangle(x1, y1, x1 + 110, y1 + 110,
                                al_map_rgb(255, 255, 255));
                            al_draw_rectangle(x1, y1, x1 + 110, y1 + 110,
                                al_map_rgb(60, 90, 65), 3);

                            if (popup_casa == 1 && tabela[k] != 0) {
                                al_draw_text(font, cor_texto, x1 + 55, y1 + 45,
                                    ALLEGRO_ALIGN_CENTRE,
                                    tabela[k] == 1 ? "IAi" : "IBi");
                            }
                            else if (popup_casa == 2 && tabela[k] != 0) {
                                al_draw_text(font, cor_texto, x1 + 55, y1 + 45,
                                    ALLEGRO_ALIGN_CENTRE,
                                    tabela[k] == 1 ? "Rr" : "rr");
                            }
                            else if (popup_casa == 4 && tabela[k] != 0) {
                                al_draw_text(font, cor_texto, x1 + 55, y1 + 45,
                                    ALLEGRO_ALIGN_CENTRE,
                                    tabela[k] == 1 ? "XX" : "XY");
                            }
                            else if (popup_casa == 3 && tabela[k] != 0) {
                                // 1 = AA | 2 = Aa | 3 = aa (VER ORDEM DE img_albino)
                                int personagem = tabela[k] - 1;
                                const char* legenda[3] = { "AA", "Aa", "aa" };

                                al_draw_bitmap(img_albino[personagem],
                                    x1 + 18, y1 + 5, 0);
                                al_draw_text(font, cor_texto, x1 + 55, y1 + 85,
                                    ALLEGRO_ALIGN_CENTRE, legenda[personagem]);
                            }
                        }
                    }

                    // RESULTADO NA MESMA TELA: ERRO OU EXPLICACAO DEPOIS DE ACERTAR
                    if (casa_ok[popup_casa]) {

                        al_draw_text(
                            font,
                            al_map_rgb(40, 120, 55),
                            LARGURA_TELA / 2,
                            603,
                            ALLEGRO_ALIGN_CENTRE,
                            "RESPOSTA CORRETA!"
                        );

                        al_draw_multiline_text(
                            font,
                            cor_texto,
                            170, 622,
                            680,
                            14,
                            ALLEGRO_ALIGN_LEFT,
                            explicacoes_casas[popup_casa]
                        );
                    }
                    else if (mensagem_casa[0] != '\0') {

                        al_draw_text(
                            font,
                            al_map_rgb(170, 50, 40),
                            LARGURA_TELA / 2,
                            603,
                            ALLEGRO_ALIGN_CENTRE,
                            mensagem_casa
                        );
                    }

                    al_draw_text(
                        font,
                        cor_texto,
                        LARGURA_TELA / 2,
                        675,
                        ALLEGRO_ALIGN_CENTRE,
                        "Aperte E ou ESC para fechar"
                    );
                }

                al_flip_display();
            }
        }

        // =====================================
        // CERTIFICADO FINAL
        // =====================================
        else if (estado == ESTADO_CERTIFICADO) {

            // ENTER OU ESC FECHAM O JOGO
            if (event.type == ALLEGRO_EVENT_KEY_DOWN &&
                (event.keyboard.keycode == ALLEGRO_KEY_ENTER ||
                    event.keyboard.keycode == ALLEGRO_KEY_PAD_ENTER ||
                    event.keyboard.keycode == ALLEGRO_KEY_ESCAPE)) {
                break;
            }

            if (event.type == ALLEGRO_EVENT_TIMER) {

                if (certificado) {
                    al_draw_bitmap(certificado, 0, 0, 0);
                }
                else {
                    al_clear_to_color(al_map_rgb(255, 255, 255));
                }

                al_flip_display();
            }
        }
    }

    // =====================================
    // LIBERAR MEMORIA
    // =====================================
    al_destroy_bitmap(titulo);          // JA PODE TER SIDO LIBERADO (NULL E SEGURO)
    al_destroy_bitmap(certificado);
    al_destroy_bitmap(seta);
    al_destroy_bitmap(sheet);
    al_destroy_bitmap(fundo);
    al_destroy_bitmap(fundo_fazenda);
    al_destroy_bitmap(fundo_fase2);
    al_destroy_bitmap(img_mae);
    al_destroy_bitmap(img_pai);
    for (int i = 0; i < 3; i++) {
        al_destroy_bitmap(img_albino[i]);
    }
    al_destroy_bitmap(img_vagem[0]);

    for (int i = 0; i < NUM_ERVILHAS; i++) {
        al_destroy_bitmap(ervilhas[i].imagem);
    }

    al_destroy_font(font);
    al_destroy_timer(timer);
    al_destroy_event_queue(event_queue);
    al_destroy_bitmap(icone);       // NULL E SEGURO
    al_destroy_display(display);

    return 0;
}