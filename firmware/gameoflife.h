#ifndef GOL_H
#define GOL_H
#include <Arduino.h>

extern volatile uint16_t framedelay_ms;
extern volatile bool changePattern;

void gol_play ();
unsigned char gol_count_neighbors (int x, int y, int z);
void gol_nextgen (void);
int gol_count_changes (void);

#endif
