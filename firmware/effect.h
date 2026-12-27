#ifndef EFFECT_H
#define EFFECT_H

#include <Arduino.h>
#include "cube.h"

extern volatile uint16_t framedelay_ms;
extern volatile bool changePattern;

void effect_box_shrink_grow (int rot, int flip);

//void effect_hollow_1 (int iterations);
//void effect_hollow_2 (int iterations, int corner);

void sendvoxel_z (unsigned char x, unsigned char y, unsigned char z);
void sendplane_rand_z (unsigned char z, int wait);
void sendvoxels_rand_z ();
void boingboing(unsigned char mode, unsigned char drawmode);

void effect_planboing (int plane);

void effect_random_filler (int state);

void effect_z_updown ();
void effect_rain();
void effect_stringfly2(char * str);
void effect_blinky2(void);
void draw_positions_axis (char axis, unsigned char positions[64], int invert);
void effect_axis_updown_randsuspend (char axis, int sleep, int invert);

void effect_random_sparkle_flash (int iterations, int voxels);
void effect_random_sparkle (void);

void effect_box_woopwoop (int grow);
void effect_telcstairs (int invert, int val);
void effect_loadbar(int delay);

void effect_boxside_randsend_parallel (char axis, int origin, int mode);
void effect_smileyspin (int count, int delay, char bitmap);
void effect_pathmove (unsigned char *path, int length);
void effect_rand_patharound (int iterations, int delay);
void effect_pathspiral ();
void effect_path_text (int delay, char *str);
void effect_path_bitmap (int delay, char bitmap, int iterations);
void effect_wormsqueeze (int size, int axis, int direction);

void effect_z_updown ();
void effect_z_updown_move (unsigned char positions[64], unsigned char destinations[64], char axis);
void fireworks (int n);
void quad_ripples();
void effect_xmas_tree(void);

#endif

