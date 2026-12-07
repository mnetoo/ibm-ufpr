#ifndef AUDIO_H
#define AUDIO_H

void init_audio();
void destroy_audio();

void start_bgm();
void stop_bgm();

void play_sfx_shoot();
void play_sfx_jump();
void play_sfx_dash();
void play_sfx_hit();
void play_sfx_player_hit();
void play_sfx_powerup();
void play_sfx_victory();
void play_sfx_gameover();

#endif
