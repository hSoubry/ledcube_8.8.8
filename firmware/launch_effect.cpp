#include "launch_effect.h"
#include "effect.h"
#include "cube.h"
#include "draw.h"
#include "gameoflife.h"

void launch_effect(int effect)
{
  int i;
  unsigned char ii;

  fill(0x00);

  switch (effect)
  {
    case 0:
      effect_rain();
      break;

    case 1:
      sendvoxels_rand_z();
      break;

    case 2:
      effect_random_filler(1);
      effect_random_filler(0);
      break;

    case 3:
      effect_z_updown();
      break;

    case 4:
      effect_wormsqueeze(1, AXIS_Z, -1);
      break;

    case 5:
      effect_blinky2();
      break;

    case 6:
      for (ii = 0; ii < 8; ii++)
      {
        effect_box_shrink_grow(ii % 4, ii & 0x04);
      }
      delay(framedelay_ms);
      if (!changePattern) effect_box_woopwoop(0);
      if (!changePattern) effect_box_woopwoop(1);
      if (!changePattern) effect_box_woopwoop(0);
      if (!changePattern) effect_box_woopwoop(1);
      if (!changePattern) effect_box_woopwoop(0);
      if (!changePattern) effect_box_woopwoop(1);
      if (!changePattern) effect_box_woopwoop(0);
      if (!changePattern) effect_box_woopwoop(1);
      break;

    case 7:
      if (!changePattern) effect_planboing(AXIS_Z);
      if (!changePattern) effect_planboing(AXIS_X);
      if (!changePattern) effect_planboing(AXIS_Y);
      if (!changePattern) effect_planboing(AXIS_Z);
      if (!changePattern) effect_planboing(AXIS_X);
      if (!changePattern) effect_planboing(AXIS_Y);
      fill(0x00);
      break;

    case 8:
      fill(0x00);
      if (!changePattern) effect_telcstairs(0, 0xff);
      if (!changePattern) effect_telcstairs(0, 0x00);
      if (!changePattern) effect_telcstairs(1, 0xff);
      if (!changePattern) effect_telcstairs(1, 0x00);
      break;

    case 9:
      if (!changePattern) effect_axis_updown_randsuspend(AXIS_Z, 500, 0);
      if (!changePattern) effect_axis_updown_randsuspend(AXIS_Z, 500, 1);
      if (!changePattern) effect_axis_updown_randsuspend(AXIS_Z, 500, 0);
      if (!changePattern) effect_axis_updown_randsuspend(AXIS_Z, 500, 1);
      if (!changePattern) effect_axis_updown_randsuspend(AXIS_X, 500, 0);
      if (!changePattern) effect_axis_updown_randsuspend(AXIS_X, 500, 1);
      if (!changePattern) effect_axis_updown_randsuspend(AXIS_Y, 500, 0);
      if (!changePattern) effect_axis_updown_randsuspend(AXIS_Y, 500, 1);
      break;

    case 10:
      effect_loadbar(100);
      break;

    case 11:
      effect_wormsqueeze(1, AXIS_Z, 1);
      break;


    case 12:
      effect_stringfly2("Happy2027!");
      break;

    case 13:
      fill(0x00);
      // Create a random starting point for the Game of Life effect.
      for (i = 0; i < 20; i++)
      {
        setvoxel(rand() % 8, rand() % 8, rand() % 8);
      }
      delay(framedelay_ms);
      gol_play();
      delay(framedelay_ms * 5);
      break;

    case 14:
      if (!changePattern) effect_boxside_randsend_parallel(AXIS_Z, 0, 1);
      if (!changePattern) delay(1500);
      if (!changePattern) effect_boxside_randsend_parallel(AXIS_Z, 1, 1);
      if (!changePattern) delay(1500);

      if (!changePattern) effect_boxside_randsend_parallel(AXIS_Z, 0, 2);
      if (!changePattern) delay(1500);
      if (!changePattern) effect_boxside_randsend_parallel(AXIS_Z, 1, 2);
      if (!changePattern) delay(1500);

      if (!changePattern) effect_boxside_randsend_parallel(AXIS_Y, 0, 1);
      if (!changePattern) delay(1500);
      if (!changePattern) effect_boxside_randsend_parallel(AXIS_Y, 1, 1);
      if (!changePattern) delay(1500);
      break;

    case 15:
      boingboing(0x01, 0x02);
      break;

    case 16:
      effect_smileyspin(2, 100, 2);
      break;

    case 17:
      effect_pathspiral();
      break;

    case 18:
      effect_path_bitmap(100, 2, 3);
      break;

    case 19:
      effect_smileyspin(2, 100, 1);
      break;

    case 20:
      effect_path_text(100, "Merry Xmas!");
      break;

    case 21:
      effect_rand_patharound(200, 100);
      break;

    case 22:
      effect_smileyspin(2, 100, 2);
      break;

    case 23:
      effect_random_sparkle();
      break;

    case 24:
      boingboing(0x01, 0x03);
      break;

    case 25:
      fireworks (50);
      break;
    case 26:
      quad_ripples();
      break;

    case 27:
      effect_xmas_tree();
      break;
    // In case the effect number is out of range:
    default:
      effect_stringfly2("FAIL");
      break;
  }
}
