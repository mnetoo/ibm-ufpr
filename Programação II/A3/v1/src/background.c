#include "includes.h"

//====================================================================================

/**
 * Inicializa a estrutura de background carregando a imagem e definindo propriedades
 * 
 * @param bg Ponteiro para a estrutura Background que será inicializada
 * @param caminho Caminho do arquivo de imagem a ser carregado
 */
void init_background(Background *bg, const char *caminho) 
{
    bg->imagem = al_load_bitmap(caminho);  // Carrega a imagem do background
    bg->scroll_x = 0.0f;                   // Inicializa a posição de scroll

    if (!bg->imagem)
    {
        fprintf(stderr, "Erro ao carregar background: %s\n", caminho);
        bg->largura = 0;
        bg->altura = 0;
        return;
    }

    bg->largura = al_get_bitmap_width(bg->imagem);  // Armazena largura da imagem
    bg->altura = al_get_bitmap_height(bg->imagem);  // Armazena altura da imagem
}

//====================================================================================

/**
 * Atualiza a posição de scroll do background baseado na posição do jogador
 * 
 * @param bg Ponteiro para a estrutura Background
 * @param player_pos_mundo_x Posição X atual do jogador no mundo do jogo
*/
void update_background(Background *bg, float player_pos_mundo_x)
{
    if (bg->largura <= 0 || bg->altura <= 0) return;

    float sw = (float)bg->altura * ((float)TELA_LARGURA / (float)TELA_ALTURA);
    if (sw > (float)bg->largura)
        sw = (float)bg->largura;

    // Converte o deslocamento do mundo (em pixels de tela) para pixels da imagem fonte
    bg->scroll_x = player_pos_mundo_x * (sw / (float)TELA_LARGURA);
}

//====================================================================================

/**
 * Desenha o background na tela com efeito de scroll e looping infinito
 * 
 * @param bg Ponteiro para a estrutura Background 
*/
void draw_background(Background *bg)
{
    if (!bg->imagem || bg->largura <= 0 || bg->altura <= 0) return;  // Sai se não houver imagem válida

    float screen_w = (float)TELA_LARGURA;  // Largura da tela
    float screen_h = (float)TELA_ALTURA;   // Altura da tela
    float sh = (float)bg->altura;          // Altura do background
    float sw = sh * (screen_w / screen_h); // Largura proporcional na imagem fonte
    if (sw > (float)bg->largura)
        sw = (float)bg->largura;

    // Calcula o offset com tratamento para valores negativos e looping infinito
    float offset = fmodf(bg->scroll_x, (float)bg->largura);
    if (offset < 0.0f)
        offset += (float)bg->largura;

    // Caso 1: A porção a desenhar não ultrapassa o limite direito do background
    if (offset + sw <= (float)bg->largura)
    {
        al_draw_scaled_bitmap(
            bg->imagem,
            offset, 0.0f,     // Origem (x,y) na imagem fonte
            sw, sh,           // Largura e altura da porção fonte
            0.0f, 0.0f,       // Destino (x,y) na tela
            screen_w, screen_h,  // Largura e altura no destino
            0                 // Flags (nenhuma)
        );
    }
    // Caso 2: A porção ultrapassa o limite e precisa ser desenhada em duas partes
    else
    {
        float primeira_parte = (float)bg->largura - offset;  // Parte que vai do offset até o fim
        float segunda_parte = sw - primeira_parte;           // Parte restante do começo da imagem

        // Calcula a largura na tela para cada parte (evita fenda por arredondamento)
        float largura1 = (primeira_parte / sw) * screen_w;
        float largura2 = screen_w - largura1;

        // Desenha a primeira parte (final da imagem)
        al_draw_scaled_bitmap(
            bg->imagem,
            offset, 0.0f,
            primeira_parte, sh,
            0.0f, 0.0f,
            largura1, screen_h,
            0
        );

        // Desenha a segunda parte (início da imagem)
        al_draw_scaled_bitmap(
            bg->imagem,
            0.0f, 0.0f,
            segunda_parte, sh,
            largura1, 0.0f,
            largura2, screen_h,
            0
        );
    }
}

//====================================================================================

/**
 * Libera os recursos alocados para o background
 * 
 * @param bg Ponteiro para a estrutura Background a ser destruída
 */
void destroy_background(Background *bg) 
{
    printf("Destruindo background...\n");
    if (bg->imagem)
    {
        al_destroy_bitmap(bg->imagem);  // Destroi a imagem se existir
        bg->imagem = NULL;
    }
    printf("Background destruído com sucesso!\n\n");
}