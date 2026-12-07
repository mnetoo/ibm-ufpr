#include "includes.h"

// Variáveis globais estáticas
static ALLEGRO_TIMER *timer;        // Timer para controle de FPS
static ALLEGRO_EVENT_QUEUE *queue;  // Fila de eventos
static ALLEGRO_FONT *font;          // Fonte principal do jogo

// Objetos do jogo
static Player player;               // Instância do jogador
static Enemy inimigos[MAX_INIMIGOS];// Array de inimigos
static Background bg;               // Plano de fundo
static Boss boss;                   // Chefão do jogo
static int ultima_pontuacao = 0;    // Pontuação da última partida

typedef enum {
    ITEM_VIDA,
    ITEM_TIRO_RAPIDO
} TipoItem;

typedef struct {
    float mundo_x;
    float y;
    TipoItem tipo;
    bool ativo;
    float anim_phase;
} ItemColetavel;

static ItemColetavel itens[MAX_INIMIGOS];
static bool novo_recorde = false;

int get_ultima_pontuacao()
{
    return ultima_pontuacao;
}

static int load_highscore()
{
    FILE *f = fopen("highscore.txt", "r");
    if (!f) return 0;
    int hs = 0;
    if (fscanf(f, "%d", &hs) != 1)
        hs = 0;
    fclose(f);
    return hs;
}

static void save_highscore(int score)
{
    int atual = load_highscore();
    if (score > atual)
    {
        FILE *f = fopen("highscore.txt", "w");
        if (f)
        {
            fprintf(f, "%d\n", score);
            fclose(f);
        }
        novo_recorde = true;
    }
    else
    {
        novo_recorde = false;
    }
}

/**
 * @brief Libera todos os recursos alocados do jogo
 * 
 * @param font_pause Fonte usada no menu de pausa
 * @param display Ponteiro para a janela do jogo
 */
void destroy_all(ALLEGRO_FONT *font_pause, ALLEGRO_DISPLAY *display)
{
    printf("\n\nComeçando destruição do jogo...\n\n");

    destroy_player(&player);

    printf("Destruindo inimigos...\n");
    for (int i = 0; i < MAX_INIMIGOS; i++) 
        destroy_enemy(&inimigos[i]);

    printf("Inimigos destruídos com sucesso...\n\n");

    destroy_background(&bg);
    destroy_boss(&boss);

    if (timer)
        al_destroy_timer(timer);
    if (queue)
        al_destroy_event_queue(queue);
    if (font)
        al_destroy_font(font);
    if (font_pause)
        al_destroy_font(font_pause);
    if (display)
        al_destroy_display(display);

    printf("Jogo destruído com sucesso!\n");
}


//===================================================================================================================================================================


/**
 * @brief Função principal que executa o loop do jogo
 * 
 * @return EstadoJogo Próximo estado a ser executado (MENU, GAMEOVER, etc)
 */
EstadoJogo run_game() 
{
    srand(time(NULL)); // Inicializa o gerador de números aleatórios
    bool primeira_vez = true;      // Flag para controle de mensagem
    bool todos_mortos = true;      // Flag para verificar se todos inimigos morreram

    // Configuração inicial da janela (desativa VSync para não conflitar com o timer de 60 FPS)
    al_set_new_display_flags(ALLEGRO_WINDOWED);
    al_set_new_display_option(ALLEGRO_VSYNC, 2, ALLEGRO_SUGGEST);
    ALLEGRO_DISPLAY *display = al_create_display(TELA_LARGURA, TELA_ALTURA);
    if (!display) 
    {
        fprintf(stderr, "Erro ao criar display.\n");
        return ESTADO_SAIR;
    }
    al_set_window_title(display, "GAME");

    // Carrega fontes
    font = al_load_ttf_font("./assets/fonts/ARCAC___.TTF", 30, 0);
    if (!font) 
    {
        fprintf(stderr, "Erro ao carregar fonte principal.\n");
        al_destroy_display(display);
        return ESTADO_SAIR;
    }

    ALLEGRO_FONT *font_pause = al_load_ttf_font("./assets/fonts/ARCAC___.TTF", 72, 0);
    if (!font_pause) 
    {
        fprintf(stderr, "Erro ao carregar fonte de pausa.\n");
        al_destroy_font(font);
        al_destroy_display(display);
        return ESTADO_SAIR;
    }    

    // Configuração de eventos e timer
    queue = al_create_event_queue();
    timer = al_create_timer(1.0 / 60.0);
    if (!queue || !timer)
    {
        fprintf(stderr, "Erro ao criar fila de eventos ou timer.\n");
        if (queue) al_destroy_event_queue(queue);
        if (timer) al_destroy_timer(timer);
        al_destroy_font(font_pause);
        al_destroy_font(font);
        al_destroy_display(display);
        return ESTADO_SAIR;
    }

    // Registra fontes de eventos
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_timer_event_source(timer));

    // Inicializa objetos do jogo
    init_player(&player);
    init_background(&bg, "./assets/bg/cyberpunk-corridor-PREVIEW.png");
    inicializa_inimigos(inimigos);
    init_boss(&boss, 99999); // Boss entra na Fase 2
    ultima_pontuacao = 0;
    novo_recorde = false;

    int fase = 1;
    int fase_banner_timer = 180;
    int transicao_fase_timer = 0;

    bool inimigo_estava_ativo[MAX_INIMIGOS];
    for (int i = 0; i < MAX_INIMIGOS; i++)
    {
        inimigo_estava_ativo[i] = inimigos[i].ativo;
        itens[i].ativo = false;
    }

    start_bgm();

    // Variáveis de controle do loop principal
    bool running = true;
    bool redraw = true;
    bool paused = false;
    ALLEGRO_EVENT ev;

    al_start_timer(timer);

    // Loop principal do jogo
    while (running) 
    {
        al_wait_for_event(queue, &ev);

        // Evento de fechar janela
        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) 
        {
            running = false;
            stop_bgm();
            destroy_all(font_pause, display);
            return ESTADO_SAIR;
        }

        // Eventos de teclado
        if (ev.type == ALLEGRO_EVENT_KEY_DOWN) 
        {
            // Pausa/despausa com P
            if (ev.keyboard.keycode == ALLEGRO_KEY_P) 
            {
                paused = !paused;
                if(paused)
                    printf("Jogo Pausado!\n\n");
            }
            
            // Ignora outros inputs se pausado
            if (paused && ev.keyboard.keycode != ALLEGRO_KEY_P) 
            {
                continue;
            }

            // Volta ao menu com ESC
            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) 
            {
                running = false;
                stop_bgm();
                destroy_all(font_pause, display);
                return ESTADO_MENU;
            }
        }

        // Atualização lógica do jogo (60 FPS) - evita acumular ticks e causar teletransporte
        if (ev.type == ALLEGRO_EVENT_TIMER && !redraw)
        {
            if (!paused)
            {
                // Atualiza todos os elementos do jogo
                update_player(&player, inimigos, &boss);
                update_background(&bg, player.player_pos_mundo_x);
                update_boss(&boss, player.player_pos_mundo_x, &player);

                // Atualiza inimigos e gera drops quando algum morre
                int inimigos_vivos = 0;
                for (int i = 0; i < MAX_INIMIGOS; i++)
                {
                    update_enemy(&inimigos[i], player.player_pos_mundo_x, &player);
                    if (inimigo_estava_ativo[i] && !inimigos[i].ativo)
                    {
                        inimigo_estava_ativo[i] = false;
                        // 65% de chance de dropar item (vida ou tiro rápido)
                        if (rand() % 100 < 65)
                        {
                            itens[i].mundo_x = inimigos[i].x + 80.0f;
                            itens[i].y = 540.0f;
                            itens[i].tipo = (rand() % 2 == 0) ? ITEM_VIDA : ITEM_TIRO_RAPIDO;
                            itens[i].ativo = true;
                            itens[i].anim_phase = 0.0f;
                        }
                    }
                    if (inimigos[i].ativo)
                        inimigos_vivos++;
                }

                // Atualiza e verifica coleta de itens
                Hitbox player_hb = get_player_hitbox(&player);
                for (int i = 0; i < MAX_INIMIGOS; i++)
                {
                    if (!itens[i].ativo) continue;
                    itens[i].anim_phase += 0.1f;
                    float screen_x = itens[i].mundo_x - player.player_pos_mundo_x;
                    if (colisao_retangulos(screen_x - 16, itens[i].y - 16, 32, 32,
                                           player_hb.x, player_hb.y, player_hb.w, player_hb.h))
                    {
                        if (itens[i].tipo == ITEM_VIDA)
                        {
                            player.vida += 20;
                            if (player.vida > VIDA_PLAYER) player.vida = VIDA_PLAYER;
                        }
                        else
                        {
                            player.rapid_fire_timer = 300; // 5 segundos de tiro rápido
                        }
                        player.pontuacao += 50;
                        play_sfx_powerup();
                        itens[i].ativo = false;
                    }
                }

                if (fase_banner_timer > 0)
                    fase_banner_timer--;

                // Verifica transição para Fase 2 com pausa dramática de 3 segundos
                todos_mortos = (inimigos_vivos == 0);
                if (todos_mortos && fase == 1 && transicao_fase_timer == 0)
                {
                    transicao_fase_timer = 180; // 3 segundos a 60 FPS
                }

                if (transicao_fase_timer > 0)
                {
                    transicao_fase_timer--;
                    if (transicao_fase_timer == 0)
                    {
                        fase = 2;
                        fase_banner_timer = 180;
                        destroy_background(&bg);
                        init_background(&bg, "./assets/bg/preview-bulkhead-walls-v2.png");

                        // Onda da Fase 2 + posiciona o Boss adiante
                        for (int i = 0; i < 4; i++)
                        {
                            destroy_enemy(&inimigos[i]);
                            float spawn_x = player.player_pos_mundo_x + 700.0f + i * 320.0f;
                            EnemyType tipo = (i % 2 == 0) ? ENEMY_WEREWOLF : ENEMY_GHOST;
                            init_enemy_typed(&inimigos[i], spawn_x, tipo);
                            inimigo_estava_ativo[i] = true;
                        }
                        boss.x = player.player_pos_mundo_x + 1500.0f;
                        boss.pos_mundo_x = boss.x - player.player_pos_mundo_x;
                        todos_mortos = false;
                        printf("Fase 2 iniciada! Boss posicionado em %.0f\n", boss.x);
                    }
                }

                ultima_pontuacao = player.pontuacao;

                // Verifica condições de fim de jogo (aguarda animação de morte do jogador)
                if (player.morto)
                {
                    stop_bgm();
                    save_highscore(ultima_pontuacao);
                    play_sfx_gameover();
                    destroy_all(font_pause, display);
                    return ESTADO_GAMEOVER;
                }

                if (boss.vida <= 0)
                {
                    stop_bgm();
                    save_highscore(ultima_pontuacao);
                    play_sfx_victory();
                    destroy_all(font_pause, display);
                    return ESTADO_VITORIA;
                }                
            }

            redraw = true; // Marca para redesenhar
        }

        // Renderização
        if (redraw && al_is_event_queue_empty(queue)) 
        {
            redraw = false;

            al_clear_to_color(al_map_rgb(0, 0, 0));

            // Desenha todos os elementos
            draw_background(&bg);
            draw_player(&player);

            if (boss.vida > 0)
                draw_boss(&boss);

            for (int i = 0; i < MAX_INIMIGOS; i++)
                draw_enemy(&inimigos[i]); 

            // Desenha itens coletáveis no mundo
            for (int i = 0; i < MAX_INIMIGOS; i++)
            {
                if (!itens[i].ativo) continue;
                float sx = itens[i].mundo_x - player.player_pos_mundo_x;
                float sy = itens[i].y + sinf(itens[i].anim_phase) * 6.0f;
                if (itens[i].tipo == ITEM_VIDA)
                {
                    al_draw_filled_circle(sx, sy, 16, al_map_rgb(30, 200, 80));
                    al_draw_filled_rectangle(sx - 9, sy - 3, sx + 9, sy + 3, al_map_rgb(255, 255, 255));
                    al_draw_filled_rectangle(sx - 3, sy - 9, sx + 3, sy + 9, al_map_rgb(255, 255, 255));
                }
                else
                {
                    al_draw_filled_circle(sx, sy, 16, al_map_rgb(0, 210, 255));
                    al_draw_circle(sx, sy, 16, al_map_rgb(255, 255, 255), 2);
                }
            }

            // HUD do jogo: Barra de vida do jogador
            float hp_ratio = (float)player.vida / (float)VIDA_PLAYER;
            if (hp_ratio < 0.0f) hp_ratio = 0.0f;
            ALLEGRO_COLOR hp_cor = (hp_ratio > 0.5f) ? al_map_rgb(40, 200, 80) :
                                   (hp_ratio > 0.25f) ? al_map_rgb(230, 180, 30) : al_map_rgb(220, 40, 40);
            al_draw_filled_rectangle(20, 20, 260, 44, al_map_rgba(0, 0, 0, 180));
            al_draw_filled_rectangle(22, 22, 22 + 236 * hp_ratio, 42, hp_cor);
            al_draw_rectangle(20, 20, 260, 44, al_map_rgb(255, 255, 255), 2);
            al_draw_textf(font, al_map_rgb(255, 255, 255), 20, 52, 0, "HP: %d   PONTOS: %d", player.vida, player.pontuacao);

            // Indicador de Dash / Tiro Rápido
            if (player.rapid_fire_timer > 0)
                al_draw_text(font, al_map_rgb(0, 220, 255), 20, 86, 0, "TIRO RAPIDO ATIVO!");
            else if (player.dash_cooldown == 0)
                al_draw_text(font, al_map_rgb(180, 255, 180), 20, 86, 0, "DASH [E]: PRONTO");
            else
                al_draw_text(font, al_map_rgb(180, 180, 180), 20, 86, 0, "DASH [E]: RECARREGANDO");

            // Barra de vida do Boss (quando na Fase 2 e visível ou inimigos mortos)
            if (fase == 2 && (todos_mortos || boss.pos_mundo_x < TELA_LARGURA))
            {
                float boss_ratio = (float)boss.vida / 400.0f;
                if (boss_ratio < 0.0f) boss_ratio = 0.0f;
                al_draw_filled_rectangle(TELA_LARGURA - 280, 20, TELA_LARGURA - 20, 44, al_map_rgba(0, 0, 0, 180));
                al_draw_filled_rectangle(TELA_LARGURA - 278, 22, TELA_LARGURA - 278 + 256 * boss_ratio, 42, al_map_rgb(180, 30, 220));
                al_draw_rectangle(TELA_LARGURA - 280, 20, TELA_LARGURA - 20, 44, al_map_rgb(255, 255, 255), 2);
                al_draw_textf(font, al_map_rgb(255, 255, 255), TELA_LARGURA - 20, 52, ALLEGRO_ALIGN_RIGHT, "BOSS: %d", boss.vida);
            }
            else
            {
                int vivos_hud = 0;
                bool algum_na_tela = false;
                float dist_mais_proximo = 999999.0f;
                float dir_mais_proximo = 0.0f;

                for (int i = 0; i < MAX_INIMIGOS; i++)
                {
                    if (inimigos[i].ativo)
                    {
                        vivos_hud++;
                        float ex = inimigos[i].enemy_pos_mundo_x;
                        if (ex >= -50.0f && ex <= TELA_LARGURA + 50.0f)
                            algum_na_tela = true;
                        float d = fabsf(ex - player.x);
                        if (d < dist_mais_proximo)
                        {
                            dist_mais_proximo = d;
                            dir_mais_proximo = ex - player.x;
                        }
                    }
                }

                al_draw_textf(font, al_map_rgb(255, 255, 255), TELA_LARGURA - 20, 20, ALLEGRO_ALIGN_RIGHT, "FASE %d   |   INIMIGOS: %d", fase, vivos_hud);

                if (vivos_hud > 0 && !algum_na_tela)
                {
                    if (dir_mais_proximo < 0)
                        al_draw_text(font, al_map_rgb(255, 220, 60), 20, TELA_ALTURA / 2, ALLEGRO_ALIGN_LEFT, "<-- INIMIGO ATRAS");
                    else
                        al_draw_text(font, al_map_rgb(255, 220, 60), TELA_LARGURA - 20, TELA_ALTURA / 2, ALLEGRO_ALIGN_RIGHT, "INIMIGO A FRENTE -->");
                }
            }

            if (transicao_fase_timer > 0)
            {
                // Escurece gradualmente nos últimos 60 frames da transição
                int alpha = (transicao_fase_timer < 60) ? (60 - transicao_fase_timer) * 3 : 80;
                al_draw_filled_rectangle(0, 0, TELA_LARGURA, TELA_ALTURA, al_map_rgba(0, 0, 0, alpha));
                al_draw_text(font_pause, al_map_rgb(255, 255, 255), TELA_LARGURA / 2, TELA_ALTURA / 3 - 30, ALLEGRO_ALIGN_CENTER, "FASE 1 CONCLUIDA!");
                al_draw_text(font, al_map_rgb(200, 140, 255), TELA_LARGURA / 2, TELA_ALTURA / 3 + 60, ALLEGRO_ALIGN_CENTER, "PREPARE-SE PARA A FASE 2...");
            }
            else if (fase_banner_timer > 0)
            {
                const char *msg = (fase == 1) ? "FASE 1" : "FASE 2 - CHEFE APROXIMANDO!";
                al_draw_text(font_pause, al_map_rgb(255, 255, 255), TELA_LARGURA / 2, TELA_ALTURA / 4, ALLEGRO_ALIGN_CENTER, msg);
            }
            
            // Menu de pausa
            if (paused) 
            {
                // Overlay escuro
                al_draw_filled_rectangle(0, 0, TELA_LARGURA, TELA_ALTURA, al_map_rgba(0, 0, 0, 200));
            
                // Texto de pausa
                al_draw_text(font_pause, al_map_rgb(255, 255, 255), 
                             TELA_LARGURA/2, TELA_ALTURA/2 - 90, 
                             ALLEGRO_ALIGN_CENTER, "PAUSE");
            
                // Instruções
                al_draw_text(font, al_map_rgb(128, 0, 170), 
                             TELA_LARGURA/2, TELA_ALTURA/2 + 40, 
                             ALLEGRO_ALIGN_CENTER, "Pressione   P   para   continuar");
            }

            // Atualiza display
            al_flip_display();
        }
    }

    destroy_all(font_pause, display);
    return ESTADO_MENU;
}



//==============================================================================================================================================================


/**
 * @brief Executa a tela de menu principal
 * 
 * @return EstadoJogo Próximo estado a ser executado (JOGO ou SAIR)
 */
EstadoJogo run_menu() 
{
    al_set_new_display_flags(ALLEGRO_WINDOWED);
    ALLEGRO_DISPLAY *display = al_create_display(TELA_LARGURA, TELA_ALTURA);
    if (!display)
        return ESTADO_SAIR;
    al_set_window_title(display, "Menu");

    ALLEGRO_BITMAP *fundo = al_load_bitmap("./assets/bg/cyberpunk-corridor-PREVIEW.png");
    ALLEGRO_FONT *font_titulo = al_load_ttf_font("./assets/fonts/04B_30__.TTF", 85, 0);
    ALLEGRO_FONT *font_opcao = al_load_ttf_font("./assets/fonts/ARCAC___.TTF", 35, 0);
    ALLEGRO_FONT *font_instrucoes = al_load_ttf_font("./assets/fonts/ARCAC___.TTF", 35, 0);

    if (!fundo || !font_titulo || !font_opcao || !font_instrucoes) 
    {
        printf("Erro ao carregar recursos.\n");
        if (fundo) al_destroy_bitmap(fundo);
        if (font_titulo) al_destroy_font(font_titulo);
        if (font_opcao) al_destroy_font(font_opcao);
        if (font_instrucoes) al_destroy_font(font_instrucoes);
        al_destroy_display(display);
        return ESTADO_SAIR;
    }

    ALLEGRO_EVENT_QUEUE *queue = al_create_event_queue();
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_display_event_source(display));

    const char* opcoes[] = { "INICIAR   JOGO", "SAIR   DO   JOGO", "COMO   JOGAR" };
    int opcao_selecionada = 0;
    const int total_opcoes = 3;
    bool mostrar_instrucoes = false;

    // Configurações do fundo
    float img_ratio = (float)al_get_bitmap_width(fundo) / (float)al_get_bitmap_height(fundo);
    float screen_ratio = (float)TELA_LARGURA / (float)TELA_ALTURA;
    float zoom_factor = 1.1f;

    bool running = true;
    while (running) 
    {
        // Desenha o fundo (comum para menu e instruções)
        int src_width = al_get_bitmap_width(fundo);
        int src_height = al_get_bitmap_height(fundo);
        
        int crop_w, crop_h;
        if (img_ratio > screen_ratio) 
        {
            crop_h = src_height;
            crop_w = src_height * screen_ratio;
        } 
        else 
        {
            crop_w = src_width;
            crop_h = src_width / screen_ratio;
        }
        
        crop_w = crop_w / zoom_factor;
        crop_h = crop_h / zoom_factor;
        
        int crop_x = (src_width - crop_w) / 2;
        int crop_y = (src_height - crop_h) / 2;

        al_draw_scaled_bitmap(fundo, crop_x, crop_y, crop_w, crop_h, 0, 0, TELA_LARGURA, TELA_ALTURA, 0);
        al_draw_filled_rectangle(0, 0, TELA_LARGURA, TELA_ALTURA, al_map_rgba(0, 0, 0, 150));

        if (mostrar_instrucoes) 
        {
            // Tela de instruções
            al_draw_text(font_titulo, al_map_rgb(255, 255, 255), TELA_LARGURA / 2, 50, ALLEGRO_ALIGN_CENTER, "COMO JOGAR");
            
            // Lista de controles
            const char* controles[] = {
                "PARA   FRENTE  -   Tecla   D",
                "PARA   TRAS  -   Tecla   A",
                "AGACHAR  -     Shift   Esquerdo   ou   Tecla   S",
                "ATIRAR  -     Setas    Direcionais ",
                "PULAR  -     Tecla   W   ou   Space   Bar",
                "DASH  -     Tecla   E",
                "PAUSAR  -     Tecla   P",
            };
            
            int start_y = TELA_ALTURA / 3 - 40;
            for (int i = 0; i < 7; i++) 
            {
                al_draw_text(font_instrucoes, al_map_rgb(255, 255, 255), 
                            TELA_LARGURA / 2, start_y + i * 42, 
                            ALLEGRO_ALIGN_CENTER, controles[i]);
            }
            
            al_draw_text(font_instrucoes, al_map_rgb(128, 0, 170), 
                        TELA_LARGURA / 2, TELA_ALTURA - 100, 
                        ALLEGRO_ALIGN_CENTER, "Pressione   ESC   para   voltar  ");
        } 
        else 
        {
            // Tela de menu normal
            al_draw_text(font_titulo, al_map_rgb(255, 255, 255), TELA_LARGURA / 2, TELA_ALTURA / 6, ALLEGRO_ALIGN_CENTER, "RUNN GUN");
            al_draw_textf(font_opcao, al_map_rgb(220, 200, 255), TELA_LARGURA / 2, TELA_ALTURA / 3 + 10, ALLEGRO_ALIGN_CENTER, "RECORDE: %d", load_highscore());

            for (int i = 0; i < total_opcoes; i++) 
            {
                ALLEGRO_COLOR cor = (i == opcao_selecionada) ? al_map_rgb(128, 0, 170) : al_map_rgb(255, 255, 255);
                al_draw_text(font_opcao, cor, TELA_LARGURA / 2, TELA_ALTURA / 2 + i * 70, ALLEGRO_ALIGN_CENTER, opcoes[i]);
            }
        }

        al_flip_display();

        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_DOWN) 
        {
            if (mostrar_instrucoes) 
            {
                // Na tela de instruções, apenas ESC tem função
                if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
                    mostrar_instrucoes = false;
            
            } 
            else 
            {
                // Na tela de menu normal
                switch (ev.keyboard.keycode) 
                {
                    case ALLEGRO_KEY_UP:
                        opcao_selecionada = (opcao_selecionada - 1 + total_opcoes) % total_opcoes;
                        break;
                    case ALLEGRO_KEY_DOWN:
                        opcao_selecionada = (opcao_selecionada + 1) % total_opcoes;
                        break;
                    case ALLEGRO_KEY_ENTER:
                        if (opcao_selecionada == 2) // COMO JOGAR
                            mostrar_instrucoes = true;
                        else
                            running = false;
                        break;
                    case ALLEGRO_KEY_ESCAPE:
                        opcao_selecionada = 1; // sair
                        running = false;
                        break;
                }
            }
        } 
        else if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) 
        {
            opcao_selecionada = 1;
            running = false;
        }
    }

    // Limpeza
    al_destroy_bitmap(fundo);
    al_destroy_event_queue(queue);
    al_destroy_font(font_titulo);
    al_destroy_font(font_opcao);
    al_destroy_font(font_instrucoes);
    al_destroy_display(display);

    return (opcao_selecionada == 0) ? ESTADO_JOGO : ESTADO_SAIR;
}



//==============================================================================================================================================================


/**
 * @brief Executa a tela de game over
 * 
 * @return EstadoJogo Próximo estado (JOGAR NOVAMENTE ou MENU)
 */
EstadoJogo run_gameover(int pontuacao) 
{
    al_set_new_display_flags(ALLEGRO_WINDOWED);
    ALLEGRO_DISPLAY *display = al_create_display(TELA_LARGURA, TELA_ALTURA);
    if (!display)
        return ESTADO_SAIR;
    al_set_window_title(display, "Game Over");

    ALLEGRO_BITMAP *fundo = al_load_bitmap("./assets/bg/cyberpunk-corridor-PREVIEW.png");
    ALLEGRO_FONT *font_titulo = al_load_ttf_font("./assets/fonts/04B_30__.TTF", 90, 0);
    ALLEGRO_FONT *font_opcao  = al_load_ttf_font("./assets/fonts/ARCAC___.TTF", 50, 0);

    if (!fundo || !font_titulo || !font_opcao) 
    {
        printf("Erro ao carregar imagem ou fontes.\n");
        if (fundo) al_destroy_bitmap(fundo);
        if (font_titulo) al_destroy_font(font_titulo);
        if (font_opcao) al_destroy_font(font_opcao);
        al_destroy_display(display);
        return ESTADO_SAIR;
    }

    ALLEGRO_EVENT_QUEUE *queue = al_create_event_queue();
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_display_event_source(display));

    const char* opcoes[] = { "TENTAR   NOVAMENTE", "VOLTAR   AO   MENU" };
    int opcao_selecionada = 0;
    const int total_opcoes = 2;

    // Configurações do fundo (mesmo estilo do menu)
    float img_ratio = (float)al_get_bitmap_width(fundo) / (float)al_get_bitmap_height(fundo);
    float screen_ratio = (float)TELA_LARGURA / (float)TELA_ALTURA;
    float zoom_factor = 1.1f;

    bool running = true;
    while (running) 
    {
        // Recorte e escala do fundo igual ao menu
        int src_width = al_get_bitmap_width(fundo);
        int src_height = al_get_bitmap_height(fundo);

        int crop_w, crop_h;
        if (img_ratio > screen_ratio) {
            crop_h = src_height;
            crop_w = src_height * screen_ratio;
        } else {
            crop_w = src_width;
            crop_h = src_width / screen_ratio;
        }

        crop_w = crop_w / zoom_factor;
        crop_h = crop_h / zoom_factor;

        int crop_x = (src_width - crop_w) / 2;
        int crop_y = (src_height - crop_h) / 2;

        al_draw_scaled_bitmap(fundo, crop_x, crop_y, crop_w, crop_h,
                              0, 0, TELA_LARGURA, TELA_ALTURA, 0);

        // Camada escura semi-transparente
        al_draw_filled_rectangle(0, 0, TELA_LARGURA, TELA_ALTURA, al_map_rgba(0, 0, 0, 150));

        // Título centralizado
        al_draw_text(font_titulo, al_map_rgb(128, 0, 170), TELA_LARGURA / 2, TELA_ALTURA / 6, ALLEGRO_ALIGN_CENTER, "GAME OVER");
        al_draw_textf(font_opcao, al_map_rgb(255, 255, 255), TELA_LARGURA / 2, TELA_ALTURA / 3, ALLEGRO_ALIGN_CENTER, "PONTOS: %d   |   RECORDE: %d", pontuacao, load_highscore());
        if (novo_recorde)
            al_draw_text(font_opcao, al_map_rgb(255, 220, 60), TELA_LARGURA / 2, TELA_ALTURA / 3 + 50, ALLEGRO_ALIGN_CENTER, "NOVO RECORDE!");

        // Opções
        for (int i = 0; i < total_opcoes; i++) 
        {
            ALLEGRO_COLOR cor = (i == opcao_selecionada) ? al_map_rgb(128, 0, 170) : al_map_rgb(255, 255, 255);
            al_draw_text(font_opcao, cor, TELA_LARGURA / 2, TELA_ALTURA / 2 + i * 70, ALLEGRO_ALIGN_CENTER, opcoes[i]);
        }

        al_flip_display();

        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_DOWN) 
        {
            switch (ev.keyboard.keycode) 
            {
                case ALLEGRO_KEY_UP:
                    opcao_selecionada = (opcao_selecionada - 1 + total_opcoes) % total_opcoes;
                    break;
                case ALLEGRO_KEY_DOWN:
                    opcao_selecionada = (opcao_selecionada + 1) % total_opcoes;
                    break;
                case ALLEGRO_KEY_ENTER:
                    running = false;
                    break;
                case ALLEGRO_KEY_ESCAPE:
                    opcao_selecionada = 1; // voltar ao menu
                    running = false;
                    break;
            }
        } 
        else if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) 
        {
            opcao_selecionada = 1;
            running = false;
        }
    }

    // Limpeza
    al_destroy_bitmap(fundo);
    al_destroy_event_queue(queue);
    al_destroy_font(font_titulo);
    al_destroy_font(font_opcao);
    al_destroy_display(display);

    return (opcao_selecionada == 0) ? ESTADO_JOGO : ESTADO_MENU;
}


//==============================================================================================================================================================


/**
 * @brief Executa a tela de vitória
 * 
 * @return EstadoJogo Próximo estado (JOGAR NOVAMENTE ou MENU)
 */
EstadoJogo run_vitoria(int pontuacao) 
{
    al_set_new_display_flags(ALLEGRO_WINDOWED);
    ALLEGRO_DISPLAY *display = al_create_display(TELA_LARGURA, TELA_ALTURA);
    if (!display)
        return ESTADO_SAIR;
    al_set_window_title(display, "Vitória");

    ALLEGRO_BITMAP *fundo = al_load_bitmap("./assets/bg/cyberpunk-corridor-PREVIEW.png");
    ALLEGRO_FONT *font_titulo = al_load_ttf_font("./assets/fonts/04B_30__.TTF", 90, 0);
    ALLEGRO_FONT *font_opcao  = al_load_ttf_font("./assets/fonts/ARCAC___.TTF", 50, 0);

    if (!fundo || !font_titulo || !font_opcao) 
    {
        printf("Erro ao carregar imagem ou fontes.\n");
        if (fundo) al_destroy_bitmap(fundo);
        if (font_titulo) al_destroy_font(font_titulo);
        if (font_opcao) al_destroy_font(font_opcao);
        al_destroy_display(display);
        return ESTADO_SAIR;
    }

    ALLEGRO_EVENT_QUEUE *queue = al_create_event_queue();
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_display_event_source(display));

    const char* opcoes[] = { "JOGAR   NOVAMENTE", "VOLTAR   AO   MENU" };
    int opcao_selecionada = 0;
    const int total_opcoes = 2;

    // Configurações do fundo (mesmo estilo do menu)
    float img_ratio = (float)al_get_bitmap_width(fundo) / (float)al_get_bitmap_height(fundo);
    float screen_ratio = (float)TELA_LARGURA / (float)TELA_ALTURA;
    float zoom_factor = 1.1f;

    bool running = true;
    while (running) 
    {
        // Recorte e escala do fundo igual ao menu
        int src_width = al_get_bitmap_width(fundo);
        int src_height = al_get_bitmap_height(fundo);

        int crop_w, crop_h;
        if (img_ratio > screen_ratio) {
            crop_h = src_height;
            crop_w = src_height * screen_ratio;
        } else {
            crop_w = src_width;
            crop_h = src_width / screen_ratio;
        }

        crop_w = crop_w / zoom_factor;
        crop_h = crop_h / zoom_factor;

        int crop_x = (src_width - crop_w) / 2;
        int crop_y = (src_height - crop_h) / 2;

        al_draw_scaled_bitmap(fundo, crop_x, crop_y, crop_w, crop_h,
                              0, 0, TELA_LARGURA, TELA_ALTURA, 0);

        // Camada escura semi-transparente
        al_draw_filled_rectangle(0, 0, TELA_LARGURA, TELA_ALTURA, al_map_rgba(0, 0, 0, 150));

        // Título centralizado
        al_draw_text(font_titulo, al_map_rgb(128, 0, 170), TELA_LARGURA / 2, TELA_ALTURA / 6, ALLEGRO_ALIGN_CENTER, "VITORIA");
        al_draw_textf(font_opcao, al_map_rgb(255, 255, 255), TELA_LARGURA / 2, TELA_ALTURA / 3, ALLEGRO_ALIGN_CENTER, "PONTOS: %d   |   RECORDE: %d", pontuacao, load_highscore());
        if (novo_recorde)
            al_draw_text(font_opcao, al_map_rgb(255, 220, 60), TELA_LARGURA / 2, TELA_ALTURA / 3 + 50, ALLEGRO_ALIGN_CENTER, "NOVO RECORDE!");

        // Opções
        for (int i = 0; i < total_opcoes; i++) 
        {
            ALLEGRO_COLOR cor = (i == opcao_selecionada) ? al_map_rgb(128, 0, 170) : al_map_rgb(255, 255, 255);
            al_draw_text(font_opcao, cor, TELA_LARGURA / 2, TELA_ALTURA / 2 + i * 70, ALLEGRO_ALIGN_CENTER, opcoes[i]);
        }

        al_flip_display();

        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);

        if (ev.type == ALLEGRO_EVENT_KEY_DOWN) 
        {
            switch (ev.keyboard.keycode) 
            {
                case ALLEGRO_KEY_UP:
                    opcao_selecionada = (opcao_selecionada - 1 + total_opcoes) % total_opcoes;
                    break;
                case ALLEGRO_KEY_DOWN:
                    opcao_selecionada = (opcao_selecionada + 1) % total_opcoes;
                    break;
                case ALLEGRO_KEY_ENTER:
                    running = false;
                    break;
                case ALLEGRO_KEY_ESCAPE:
                    opcao_selecionada = 1; // voltar ao menu
                    running = false;
                    break;
            }
        } 
        else if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) 
        {
            opcao_selecionada = 1;
            running = false;
        }
    }

    // Limpeza
    al_destroy_bitmap(fundo);
    al_destroy_event_queue(queue);
    al_destroy_font(font_titulo);
    al_destroy_font(font_opcao);
    al_destroy_display(display);

    return (opcao_selecionada == 0) ? ESTADO_JOGO : ESTADO_MENU;
}


//==============================================================================================================================================================