#include "includes.h"

static bool audio_disponivel = false;

static ALLEGRO_SAMPLE *sfx_shoot = NULL;
static ALLEGRO_SAMPLE *sfx_jump = NULL;
static ALLEGRO_SAMPLE *sfx_dash = NULL;
static ALLEGRO_SAMPLE *sfx_hit = NULL;
static ALLEGRO_SAMPLE *sfx_player_hit = NULL;
static ALLEGRO_SAMPLE *sfx_powerup = NULL;
static ALLEGRO_SAMPLE *sfx_victory = NULL;
static ALLEGRO_SAMPLE *sfx_gameover = NULL;
static ALLEGRO_SAMPLE *bgm_sample = NULL;
static ALLEGRO_SAMPLE_INSTANCE *bgm_instance = NULL;

void init_audio()
{
    if (!al_install_audio())
    {
        fprintf(stderr, "Aviso: audio nao disponivel.\n");
        audio_disponivel = false;
        return;
    }

    if (!al_init_acodec_addon())
    {
        fprintf(stderr, "Aviso: acodec addon nao disponivel.\n");
        audio_disponivel = false;
        return;
    }

    if (!al_reserve_samples(16))
    {
        fprintf(stderr, "Aviso: nao foi possivel reservar samples de audio.\n");
        audio_disponivel = false;
        return;
    }

    audio_disponivel = true;

    sfx_shoot = al_load_sample("./assets/sfx/shoot.wav");
    sfx_jump = al_load_sample("./assets/sfx/jump.wav");
    sfx_dash = al_load_sample("./assets/sfx/dash.wav");
    sfx_hit = al_load_sample("./assets/sfx/hit.wav");
    sfx_player_hit = al_load_sample("./assets/sfx/player_hit.wav");
    sfx_powerup = al_load_sample("./assets/sfx/powerup.wav");
    sfx_victory = al_load_sample("./assets/sfx/victory.wav");
    sfx_gameover = al_load_sample("./assets/sfx/gameover.wav");
    bgm_sample = al_load_sample("./assets/sfx/bgm.wav");

    if (bgm_sample)
    {
        bgm_instance = al_create_sample_instance(bgm_sample);
        if (bgm_instance)
        {
            al_set_sample_instance_playmode(bgm_instance, ALLEGRO_PLAYMODE_LOOP);
            al_set_sample_instance_gain(bgm_instance, 0.55f);
            al_attach_sample_instance_to_mixer(bgm_instance, al_get_default_mixer());
        }
    }
}

void destroy_audio()
{
    if (bgm_instance)
    {
        al_stop_sample_instance(bgm_instance);
        al_destroy_sample_instance(bgm_instance);
        bgm_instance = NULL;
    }
    if (bgm_sample) { al_destroy_sample(bgm_sample); bgm_sample = NULL; }
    if (sfx_shoot) { al_destroy_sample(sfx_shoot); sfx_shoot = NULL; }
    if (sfx_jump) { al_destroy_sample(sfx_jump); sfx_jump = NULL; }
    if (sfx_dash) { al_destroy_sample(sfx_dash); sfx_dash = NULL; }
    if (sfx_hit) { al_destroy_sample(sfx_hit); sfx_hit = NULL; }
    if (sfx_player_hit) { al_destroy_sample(sfx_player_hit); sfx_player_hit = NULL; }
    if (sfx_powerup) { al_destroy_sample(sfx_powerup); sfx_powerup = NULL; }
    if (sfx_victory) { al_destroy_sample(sfx_victory); sfx_victory = NULL; }
    if (sfx_gameover) { al_destroy_sample(sfx_gameover); sfx_gameover = NULL; }

    if (audio_disponivel)
    {
        al_uninstall_audio();
        audio_disponivel = false;
    }
}

void start_bgm()
{
    if (audio_disponivel && bgm_instance && !al_get_sample_instance_playing(bgm_instance))
        al_play_sample_instance(bgm_instance);
}

void stop_bgm()
{
    if (audio_disponivel && bgm_instance)
        al_stop_sample_instance(bgm_instance);
}

static void play_sfx(ALLEGRO_SAMPLE *s, float gain)
{
    if (audio_disponivel && s)
        al_play_sample(s, gain, 0.0f, 1.0f, ALLEGRO_PLAYMODE_ONCE, NULL);
}

void play_sfx_shoot()      { play_sfx(sfx_shoot, 0.7f); }
void play_sfx_jump()       { play_sfx(sfx_jump, 0.7f); }
void play_sfx_dash()       { play_sfx(sfx_dash, 0.7f); }
void play_sfx_hit()        { play_sfx(sfx_hit, 0.75f); }
void play_sfx_player_hit() { play_sfx(sfx_player_hit, 0.85f); }
void play_sfx_powerup()    { play_sfx(sfx_powerup, 0.8f); }
void play_sfx_victory()    { play_sfx(sfx_victory, 0.85f); }
void play_sfx_gameover()   { play_sfx(sfx_gameover, 0.85f); }
