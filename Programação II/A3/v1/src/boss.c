#include "includes.h"

// Estado atual do Boss
static BossState boss_state = BURN;

//==============================================================================


/**
 * @brief - Função que inicializa o Boss
 * 
 * @param b - Ponteiro para a estrutura Boss
 * @param pos_x - posição do boss
 */
void init_boss(Boss *b, float pos_x) 
{
    printf("Inicializando Boss...\n");

    b->x = pos_x;
    b->pos_mundo_x = pos_x;
    b->y = 200;
    b->vel_x = -2;
    b->vel_y = -2;
    b->vida = 400;

    b->frame_atual = 0;
    b->timer_animacao = 0;
    b->hit_flash_timer = 0;

    b->morto = false;

    // Carrega sprites idle
    for (int i = 0; i < NUM_FRAMES_IDLE; i++) 
    {
        char filename[100];
        sprintf(filename, "./assets/enemies/boss/Fire-Skull-Files/Sprites/NoFire/frame%d.png", i + 1);
        b->idle[i] = al_load_bitmap(filename);
        
        if (!b->idle[i])
            fprintf(stderr, "Erro ao carregar sprite idle: %s\n", filename);
    }
    
    // Carrega sprites burn
    for (int i = 0; i < NUM_FRAMES_BURN; i++) 
    {
        char filename[100];
        sprintf(filename, "./assets/enemies/boss/Fire-Skull-Files/Sprites/Fire/frame%d.png", i + 1);
        b->burn[i] = al_load_bitmap(filename);
    
        if (!b->burn[i])
            fprintf(stderr, "Erro ao carregar sprite burn: %s\n", filename);
    }

    // Carrega sprites de ataque
    for (int i = 0; i < NUM_FRAMES_PROJ; i++) 
    {
        char filename[100];
        sprintf(filename, "./assets/enemies/Hell-Beast-Files/Fireball/Sprites/frame%d.png", i + 1);
        b->ataque[i] = al_load_bitmap(filename);
    
        if (!b->ataque[i])
            fprintf(stderr, "Erro ao carregar sprite ataque: %s\n", filename);
    }

    boss_state = BURN;
    b->tempo_tiro = 0;

    // Inicializa projéteis
    for (int i = 0; i < MAX_BOSS_PROJECTILES; i++) 
    {
        b->projeteis[i].ativo = false;
        b->projeteis[i].frame_atual = 0;
        b->projeteis[i].timer_animacao = 0;
    }

    printf("Boss inicializado com sucesso.\n\n");
}


//==============================================================================


/**
 * @brief - Função que atira projétil do Boss
 * 
 * @param b - Ponteiro para a estrutura Boss
 */
void boss_shoot_projectile(Boss *b) 
{
    if(b->morto) return;

    int ajuste = (boss_state == IDLE) ? 170 : 280;

    // Na Fase 2 (vida <= 200), atira 3 projéteis em leque
    if (b->vida <= 200)
    {
        float vels_y[3] = { -3.5f, 0.0f, 3.5f };
        int disparados = 0;
        for (int i = 0; i < MAX_BOSS_PROJECTILES && disparados < 3; i++)
        {
            if (!b->projeteis[i].ativo)
            {
                b->projeteis[i].x = b->pos_mundo_x + 100;
                b->projeteis[i].y = b->y + ajuste;
                b->projeteis[i].vel_x = -20.0f;
                b->projeteis[i].vel_y = vels_y[disparados];
                b->projeteis[i].ativo = true;
                b->projeteis[i].frame_atual = 0;
                b->projeteis[i].timer_animacao = 0;
                disparados++;
            }
        }
        return;
    }

    for (int i = 0; i < MAX_BOSS_PROJECTILES; i++) 
    {
        if (!b->projeteis[i].ativo) 
        {
            b->projeteis[i].x = b->pos_mundo_x + 100;
            b->projeteis[i].y = b->y + ajuste;
            b->projeteis[i].vel_x = -25;
            b->projeteis[i].vel_y = 0;
            b->projeteis[i].ativo = true;
            b->projeteis[i].frame_atual = 0;
            b->projeteis[i].timer_animacao = 0;
            break;
        }
    }
}  


//==============================================================================


/**
 * @brief - Função de animação do Boss
 * 
 * @param b - Ponteiro para a estrutura Boss
 * @param player_mundo - deslocamento do player no mundo
 * @param p - Ponteiro para a estrutura Player
 */
void update_boss(Boss *b, float player_mundo, Player *p) 
{
    if (b->morto) return;

    if (b->hit_flash_timer > 0)
        b->hit_flash_timer--;

    // Atualiza posição mundial
    b->pos_mundo_x = b->x - player_mundo;

    // Muda estado conforme vida, resetando animação na transição
    BossState novo_estado = (b->vida > 100) ? BURN : IDLE;
    if (novo_estado != boss_state)
    {
        boss_state = novo_estado;
        b->frame_atual = 0;
        b->timer_animacao = 0;
        if (boss_state == IDLE)
            b->y = 330;
    }

    // Na Fase 2 (vida <= 200), o boss oscila verticalmente
    if (b->vida <= 200 && b->pos_mundo_x < TELA_LARGURA + 100)
    {
        static float boss_float_phase = 0.0f;
        boss_float_phase += 0.05f;
        float base_y = (boss_state == IDLE) ? 300.0f : 220.0f;
        b->y = base_y + sinf(boss_float_phase) * 80.0f;
    }

    // Atualiza animação
    b->timer_animacao++;
    if (b->timer_animacao >= 10) 
    {
        int max_frames = (boss_state == BURN) ? NUM_FRAMES_BURN : NUM_FRAMES_IDLE;
        b->frame_atual = (b->frame_atual + 1) % max_frames;
        b->timer_animacao = 0;
    }

    // Controle de tiros (apenas quando visível/próximo da tela)
    int cooldown = (b->vida <= 200) ? 70 : BOSS_SHOOT_COOLDOWN;
    if (b->pos_mundo_x < TELA_LARGURA + 100 && b->pos_mundo_x > -200)
    {
        b->tempo_tiro++;
        if (b->tempo_tiro >= cooldown) 
        {
            boss_shoot_projectile(b);
            b->tempo_tiro = 0;
        }
    }

    // Atualiza projéteis
    Hitbox hitbox_jogador = get_playerBoss_hitbox(p);
    for (int i = 0; i < MAX_BOSS_PROJECTILES; i++) 
    {
        if (b->projeteis[i].ativo)
        {
            b->projeteis[i].x += b->projeteis[i].vel_x;
            b->projeteis[i].y += b->projeteis[i].vel_y;

            // Animação do projétil
            b->projeteis[i].timer_animacao++;
            if (b->projeteis[i].timer_animacao >= 5) 
            {
                b->projeteis[i].frame_atual = (b->projeteis[i].frame_atual + 1) % NUM_FRAMES_PROJ;
                b->projeteis[i].timer_animacao = 0;
            }

            Hitbox hitbox_proj = get_projectile_hitbox(&(b->projeteis[i]), 1); // 1 = projétil inimigo (boss)
            if (p->invulneravel_timer == 0 && colisao_retangulos(hitbox_jogador.x, hitbox_jogador.y, hitbox_jogador.w, hitbox_jogador.h,
                                   hitbox_proj.x, hitbox_proj.y, hitbox_proj.w, hitbox_proj.h)) 
            {
                p->vida = p->vida - 20;
                if (p->vida < 0) p->vida = 0;
                p->invulneravel_timer = 45;
                play_sfx_player_hit();
                b->projeteis[i].ativo = false;  // Desativa o projétil
                printf("Jogador Atingido. Vida: %d\n", p->vida);
            }

            // Desativa se sair da tela
            if (b->projeteis[i].x < -50 || b->projeteis[i].x > 1300 ||
                b->projeteis[i].y < -50 || b->projeteis[i].y > TELA_ALTURA + 50)
                b->projeteis[i].ativo = false;
        }
    }
}


//==============================================================================


/**
 * @brief - Desenha o Boss e projéteis
 * 
 * @param b - Ponteiro para a estrutura Boss
 */
void draw_boss(Boss *b) 
{
    if (!b) return;

    if(b->morto) return;

    // Determina qual sprite usar (IDLE ou BURN)
    ALLEGRO_BITMAP *sprite_atual = NULL;
    if (boss_state == IDLE && b->frame_atual < NUM_FRAMES_IDLE) 
    {
        sprite_atual = b->idle[b->frame_atual];
    } 
    else if (boss_state == BURN && b->frame_atual < NUM_FRAMES_BURN)
    {
        sprite_atual = b->burn[b->frame_atual];
    }

    // Desenha o boss
    if (sprite_atual) 
    {
        float escala = 4;
        ALLEGRO_COLOR cor = (b->hit_flash_timer > 0) ? al_map_rgb(255, 100, 100) : al_map_rgb(255, 255, 255);
        al_draw_tinted_scaled_bitmap(
            sprite_atual,
            cor,
            0, 0,
            al_get_bitmap_width(sprite_atual),
            al_get_bitmap_height(sprite_atual),
            b->pos_mundo_x,
            b->y,
            al_get_bitmap_width(sprite_atual) * escala,
            al_get_bitmap_height(sprite_atual) * escala,
            0
        );
    }

    // Desenha os projéteis (mantido igual)
    for (int i = 0; i < MAX_BOSS_PROJECTILES; i++) 
    {
        if (b->projeteis[i].ativo) 
        {
            int frame = b->projeteis[i].frame_atual;
            if (frame >= 0 && frame < NUM_FRAMES_PROJ && b->ataque[frame] != NULL) 
            {
                float escala_proj = 5;
                al_draw_scaled_bitmap(
                    b->ataque[frame],
                    0, 0,
                    al_get_bitmap_width(b->ataque[frame]),
                    al_get_bitmap_height(b->ataque[frame]),
                    b->projeteis[i].x,
                    b->projeteis[i].y,
                    al_get_bitmap_width(b->ataque[frame]) * escala_proj,
                    al_get_bitmap_height(b->ataque[frame]) * escala_proj,
                    0
                );
            }
        }
    }
}


//==============================================================================


/**
 * @brief - Função que destróis Boss
 * 
 * @param b - Ponteiro para a estrutura Boss
 */
void destroy_boss(Boss *b) 
{
    printf("Destruindo Boss...\n");

    for (int i = 0; i < 4; i++) 
    {
        if (b->idle[i]) 
        {
            al_destroy_bitmap(b->idle[i]);
            b->idle[i] = NULL;
        }
    }

    for (int i = 0; i < 8; i++) 
    {
        if (b->burn[i]) 
        {
            al_destroy_bitmap(b->burn[i]);
            b->burn[i] = NULL;
        }
    }

    for (int i = 0; i < 3; i++) 
    {
        if (b->ataque[i]) 
        {
            al_destroy_bitmap(b->ataque[i]);
            b->ataque[i] = NULL;
        }
    }

    printf("Boss foi destruído com sucesso.\n\n");
}


//==============================================================================