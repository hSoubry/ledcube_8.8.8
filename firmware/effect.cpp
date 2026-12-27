#include "effect.h"
#include "draw.h"
#include "font.h"
#include <math.h>

const unsigned char path_outer[29] = {28, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x67, 0x57, 0x47, 0x37, 0x27, 0x17, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01, 0x00, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60};
const unsigned char path_circle[17] = {16, 0x04, 0x03, 0x12, 0x21, 0x30, 0x40, 0x51, 0x62, 0x73, 0x74, 0x65, 0x56, 0x47, 0x37, 0x26, 0x15}; // circle, len 16

void effect_test(void)
{

  int x, y, i;

  for (i = 0; i < 1000; i++)
  {
    x = sin(i / 8) * 2 + 3.5;
    y = cos(i / 8) * 2 + 3.5;

    setvoxel(x, y, 1);
    setvoxel(x, y, 1);
    delay(1000);
    fill(0x00);
  }
}

void effect_stringfly2(char *str)
{
  int x, z, i;
  unsigned char chr[5];

  while (*str)
  {
    font_getchar(*str++, chr);

    // Put a character on the back of the cube
    for (x = 0; x < 5; x++)
    {
      for (z = 0; z < 8; z++)
      {
        if ((chr[x] & (0x80 >> z)))
        {
          setvoxel(x + 2, 0, z);
        }
      }
    }

    // Shift the entire contents of the cube forward by 6 steps
    // before placing the next character
    for (i = 0; i < 6; i++)
    {
      if (changePattern)
        return;
      delay(framedelay_ms);
      shift(AXIS_Y, 1);
    }
  }
  // Shift the last character out of the cube.
  for (i = 0; i < 8; i++)
  {
    delay(framedelay_ms);
    shift(AXIS_Y, 1);
  }
}

// Draw a plane on one axis and send it back and forth once.
void effect_planboing(int plane)
{
  int i;
  for (i = 0; i < 8; i++)
  {
    fill(0x00);
    setplane(plane, i);
    delay(framedelay_ms);
    if (changePattern)
      break;
  }

  for (i = 7; i >= 0; i--)
  {
    fill(0x00);
    setplane(plane, i);
    delay(framedelay_ms);
    if (changePattern)
      break;
  }
}

void effect_blinky2()
{
  int i, r;
  fill(0x00);

  for (r = 0; r < 2; r++)
  {
    i = 750;
    while ((i > 0) && !changePattern)
    {
      fill(0x00);
      delay(i);

      fill(0xff);
      delay(framedelay_ms);

      i = i - (15 + (1000 / (i / 10)));
    }

    delay(framedelay_ms * 10);

    i = 750;
    while ((i > 0) && !changePattern)
    {
      fill(0x00);
      delay(751 - i);

      fill(0xff);
      delay(framedelay_ms);

      i = i - (15 + (1000 / (i / 10)));
    }
  }
}

void effect_box_shrink_grow(int rot, int flip)
{
  int x, i, xyz;
  //	while(!changePattern)
  // {
  for (i = 0; i < 16; i++)
  {
    xyz = 7 - i; // This reverses counter i between 0 and 7.
    if (i > 7)
      xyz = i - 8; // at i > 7, i 8-15 becomes xyz 0-7.

    fill(0x00);
    // delay(1);
    cli(); // disable interrupts while the cube is being rotated
    box_wireframe(0, 0, 0, xyz, xyz, xyz);

    if (flip > 0) // upside-down
      mirror_z();

    if (rot == 1 || rot == 3)
      mirror_y();

    if (rot == 2 || rot == 3)
      mirror_x();

    sei(); // enable interrupts
    delay(framedelay_ms);
    fill(0x00);

    if (changePattern)
      break;
  }
  //  }
}

// Creates a wireframe box that shrinks or grows out from the center of the cube.
void effect_box_woopwoop(int grow)
{
  int i, ii;

  fill(0x00);
  for (i = 0; i < 4; i++)
  {
    ii = i;
    if (grow > 0)
      ii = 3 - i;

    box_wireframe(4 + ii, 4 + ii, 4 + ii, 3 - ii, 3 - ii, 3 - ii);
    delay(framedelay_ms * 2);
    fill(0x00);
  }
}

// Send a voxel flying from one side of the cube to the other
// If its at the bottom, send it to the top..
void sendvoxel_z(unsigned char x, unsigned char y, unsigned char z)
{
  int i, ii;
  for (i = 0; i < 8; i++)
  {
    if (z == 7)
    {
      ii = 7 - i;
      clrvoxel(x, y, ii + 1);
    }
    else
    {
      ii = i;
      clrvoxel(x, y, ii - 1);
    }
    setvoxel(x, y, ii);
    delay(framedelay_ms);
  }
}

// Send all the voxels from one side of the cube to the other
// Start at z and send to the opposite side.
// Sends in random order.
void sendplane_rand_z(unsigned char z, int wait)
{
  unsigned char loop = 16;
  unsigned char x, y;

  fill(0x00);

  setplane_z(z);

  // Send voxels at random untill all 16 have crossed the cube.
  while (loop)
  {
    x = rand() % 4;
    y = rand() % 4;
    if (getvoxel(x, y, z))
    {
      // Send the voxel flying
      sendvoxel_z(x, y, z);
      delay(wait);
      loop--; // one down, loop-- to go. when this hits 0, the loop exits.
    }
  }
}

// For each coordinate along X and Y, a voxel is set either at level 0 or at level 7
// for n iterations, a random voxel is sent to the opposite side of where it was.
void sendvoxels_rand_z()
{
  unsigned char x, y, last_x = 0, last_y = 0, i;

  fill(0x00);

  // Loop through all the X and Y coordinates
  for (x = 0; x < 8; x++)
  {
    for (y = 0; y < 8; y++)
    {
      // Then set a voxel either at the top or at the bottom
      // rand()%2 returns either 0 or 1. multiplying by 7 gives either 0 or 7.
      setvoxel(x, y, ((rand() % 2) * 7));
    }
  }

  while (!changePattern)
  {
    // Pick a random x,y position
    x = rand() % 8;
    y = rand() % 8;
    // but not the sameone twice in a row
    if (y != last_y && x != last_x)
    {
      // If the voxel at this x,y is at the bottom
      if (getvoxel(x, y, 0))
      {
        // send it to the top
        sendvoxel_z(x, y, 0);
      }
      else
      {
        // if its at the top, send it to the bottom
        sendvoxel_z(x, y, 7);
      }
      delay(framedelay_ms);

      // Remember the last move
      last_y = y;
      last_x = x;
    }
  }
}

// Big ugly function :p but it looks pretty
void boingboing(unsigned char mode, unsigned char drawmode)
{
  fill(0x00); // Blank the cube

  int x, y, z;    // Current coordinates for the point
  int dx, dy, dz; // Direction of movement
  int lol, i;     // lol?
  unsigned char crash_x, crash_y, crash_z;

  y = rand() % 8;
  x = rand() % 8;
  z = rand() % 8;

  // Coordinate array for the snake.
  int snake[8][3];
  for (i = 0; i < 8; i++)
  {
    snake[i][0] = x;
    snake[i][1] = y;
    snake[i][2] = z;
  }
  dx = 1;
  dy = 1;
  dz = 1;

  while (!changePattern)
  {
    crash_x = 0;
    crash_y = 0;
    crash_z = 0;

    // Let's mix things up a little:
    if (rand() % 3 == 0)
    {
      // Pick a random axis, and set the speed to a random number.
      lol = rand() % 3;
      if (lol == 0)
        dx = rand() % 3 - 1;

      if (lol == 1)
        dy = rand() % 3 - 1;

      if (lol == 2)
        dz = rand() % 3 - 1;
    }

    // The point has reached 0 on the x-axis and is trying to go to -1
    // aka a crash
    if (dx == -1 && x == 0)
    {
      crash_x = 0x01;
      if (rand() % 3 == 1)
      {
        dx = 1;
      }
      else
      {
        dx = 0;
      }
    }

    // y axis 0 crash
    if (dy == -1 && y == 0)
    {
      crash_y = 0x01;
      if (rand() % 3 == 1)
      {
        dy = 1;
      }
      else
      {
        dy = 0;
      }
    }

    // z axis 0 crash
    if (dz == -1 && z == 0)
    {
      crash_z = 0x01;
      if (rand() % 3 == 1)
      {
        dz = 1;
      }
      else
      {
        dz = 0;
      }
    }

    // x axis 7 crash
    if (dx == 1 && x == 7)
    {
      crash_x = 0x01;
      if (rand() % 3 == 1)
      {
        dx = -1;
      }
      else
      {
        dx = 0;
      }
    }

    // y axis 7 crash
    if (dy == 1 && y == 7)
    {
      crash_y = 0x01;
      if (rand() % 3 == 1)
      {
        dy = -1;
      }
      else
      {
        dy = 0;
      }
    }

    // z azis 7 crash
    if (dz == 1 && z == 7)
    {
      crash_z = 0x01;
      if (rand() % 3 == 1)
      {
        dz = -1;
      }
      else
      {
        dz = 0;
      }
    }

    // mode bit 0 sets crash action enable
    if (mode | 0x01)
    {
      if (crash_x)
      {
        if (dy == 0)
        {
          if (y == 7)
          {
            dy = -1;
          }
          else if (y == 0)
          {
            dy = +1;
          }
          else
          {
            if (rand() % 2 == 0)
            {
              dy = -1;
            }
            else
            {
              dy = 1;
            }
          }
        }
        if (dz == 0)
        {
          if (z == 7)
          {
            dz = -1;
          }
          else if (z == 0)
          {
            dz = 1;
          }
          else
          {
            if (rand() % 2 == 0)
            {
              dz = -1;
            }
            else
            {
              dz = 1;
            }
          }
        }
      }

      if (crash_y)
      {
        if (dx == 0)
        {
          if (x == 7)
          {
            dx = -1;
          }
          else if (x == 0)
          {
            dx = 1;
          }
          else
          {
            if (rand() % 2 == 0)
            {
              dx = -1;
            }
            else
            {
              dx = 1;
            }
          }
        }
        if (dz == 0)
        {
          if (z == 3)
          {
            dz = -1;
          }
          else if (z == 0)
          {
            dz = 1;
          }
          else
          {
            if (rand() % 2 == 0)
            {
              dz = -1;
            }
            else
            {
              dz = 1;
            }
          }
        }
      }

      if (crash_z)
      {
        if (dy == 0)
        {
          if (y == 7)
          {
            dy = -1;
          }
          else if (y == 0)
          {
            dy = 1;
          }
          else
          {
            if (rand() % 2 == 0)
            {
              dy = -1;
            }
            else
            {
              dy = 1;
            }
          }
        }
        if (dx == 0)
        {
          if (x == 7)
          {
            dx = -1;
          }
          else if (x == 0)
          {
            dx = 1;
          }
          else
          {
            if (rand() % 2 == 0)
            {
              dx = -1;
            }
            else
            {
              dx = 1;
            }
          }
        }
      }
    }

    // mode bit 1 sets corner avoid enable
    if (mode | 0x02)
    {
      if ( // We are in one of 8 corner positions
          (x == 0 && y == 0 && z == 0) || (x == 0 && y == 0 && z == 7) || (x == 0 && y == 7 && z == 0) || (x == 0 && y == 7 && z == 7) || (x == 7 && y == 0 && z == 0) || (x == 7 && y == 0 && z == 7) || (x == 7 && y == 7 && z == 0) || (x == 7 && y == 7 && z == 7))
      {
        // At this point, the voxel would bounce
        // back and forth between this corner,
        // and the exact opposite corner
        // We don't want that!

        // So we alter the trajectory a bit,
        // to avoid corner stickyness
        lol = rand() % 3;
        if (lol == 0)
          dx = 0;

        if (lol == 1)
          dy = 0;

        if (lol == 2)
          dz = 0;
      }
    }

    // one last sanity check
    if (x == 0 && dx == -1)
      dx = 1;

    if (y == 0 && dy == -1)
      dy = 1;

    if (z == 0 && dz == -1)
      dz = 1;

    if (x == 7 && dx == 1)
      dx = -1;

    if (y == 7 && dy == 1)
      dy = -1;

    if (z == 7 && dz == 1)
      dz = -1;

    // Finally, move the voxel.
    x = x + dx;
    y = y + dy;
    z = z + dz;

    if (drawmode == 0x01) // show one voxel at time
    {
      setvoxel(x, y, z);
      delay(framedelay_ms);
      clrvoxel(x, y, z);
    }
    else if (drawmode == 0x02) // flip the voxel in question
    {
      flpvoxel(x, y, z);
      delay(framedelay_ms);
    }
    if (drawmode == 0x03) // draw a snake
    {
      for (i = 7; i >= 0; i--)
      {
        snake[i][0] = snake[i - 1][0];
        snake[i][1] = snake[i - 1][1];
        snake[i][2] = snake[i - 1][2];
      }
      snake[0][0] = x;
      snake[0][1] = y;
      snake[0][2] = z;

      for (i = 0; i < 8; i++)
      {
        setvoxel(snake[i][0], snake[i][1], snake[i][2]);
      }
      delay(framedelay_ms);
      for (i = 0; i < 8; i++)
      {
        clrvoxel(snake[i][0], snake[i][1], snake[i][2]);
      }
    }
  }
}

// Set or clear exactly 512 voxels in a random order.
void effect_random_filler(int state)
{
  int x, y, z;
  int loop = 0;

  if (state == 1)
  {
    fill(0x00);
  }
  else
  {
    fill(0xff);
  }

  while ((loop < 511) && !changePattern)
  {
    x = rand() % 8;
    y = rand() % 8;
    z = rand() % 8;

    if ((state == 0 && getvoxel(x, y, z) == 0x01) || (state == 1 && getvoxel(x, y, z) == 0x00))
    {
      altervoxel(x, y, z, state);
      delay(framedelay_ms);
      loop++;
    }
  }
}

void effect_rain()
{
  int i, ii;
  int rnd_x;
  int rnd_y;
  int rnd_num;

  while (!changePattern)
  {
    shift(AXIS_Z, -1);
    rnd_num = rand() % 4;

    for (i = 0; i < rnd_num; i++)
    {
      rnd_x = rand() % 8;
      rnd_y = rand() % 8;
      setvoxel(rnd_x, rnd_y, 7);
    }
    delay(framedelay_ms);
  }
}

void effect_z_updown()
{
  unsigned char positions[64];
  unsigned char destinations[64];

  int i, y, move;

  for (i = 0; i < 64; i++)
  {
    positions[i] = 4;
    destinations[i] = rand() % 8;
  }

  for (i = 0; i < 8; i++)
  {
    effect_z_updown_move(positions, destinations, AXIS_Z);
    delay(framedelay_ms);
  }

  while (!changePattern)
  {
    for (move = 0; move < 8; move++)
    {
      effect_z_updown_move(positions, destinations, AXIS_Z);
      delay(framedelay_ms);
    }

    delay(framedelay_ms * 4);

    for (y = 0; y < 32; y++)
    {
      destinations[rand() % 64] = rand() % 8;
    }
  }
}

void effect_z_updown_move(unsigned char positions[64], unsigned char destinations[64], char axis)
{
  int px;
  for (px = 0; px < 64; px++)
  {
    if (positions[px] < destinations[px])
    {
      positions[px]++;
    }
    if (positions[px] > destinations[px])
    {
      positions[px]--;
    }
  }

  draw_positions_axis(AXIS_Z, positions, 0);
}

void effect_axis_updown_randsuspend(char axis, int sleep, int invert)
{
  unsigned char positions[64];
  unsigned char destinations[64];

  int i, px;

  // Set 64 random positions
  for (i = 0; i < 64; i++)
  {
    positions[i] = 0; // Set all starting positions to 0
    destinations[i] = rand() % 8;
  }

  // Loop 8 times to allow destination 7 to reach all the way
  for (i = 0; i < 8; i++)
  {
    // For every iteration, move all position one step closer to their destination
    for (px = 0; px < 64; px++)
    {
      if (positions[px] < destinations[px])
      {
        positions[px]++;
      }
    }
    // Draw the positions and take a nap
    draw_positions_axis(axis, positions, invert);

    if (changePattern)
      return;
    delay(framedelay_ms);
  }

  // Set all destinations to 7 (opposite from the side they started out)
  for (i = 0; i < 64; i++)
  {
    destinations[i] = 7;
  }

  // Suspend the positions in mid-air for a while
  delay(sleep);

  // Then do the same thing one more time
  for (i = 0; i < 8; i++)
  {
    for (px = 0; px < 64; px++)
    {
      if (positions[px] < destinations[px])
      {
        positions[px]++;
      }
      if (positions[px] > destinations[px])
      {
        positions[px]--;
      }
    }
    draw_positions_axis(axis, positions, invert);
    if (changePattern)
      return;
    delay(framedelay_ms);
  }
}

void draw_positions_axis(char axis, unsigned char positions[64], int invert)
{
  int x, y, p;

  fill(0x00);

  for (x = 0; x < 8; x++)
  {
    for (y = 0; y < 8; y++)
    {
      if (invert)
      {
        p = (7 - positions[(x * 8) + y]);
      }
      else
      {
        p = positions[(x * 8) + y];
      }

      if (axis == AXIS_Z)
        setvoxel(x, y, p);

      if (axis == AXIS_Y)
        setvoxel(x, p, y);

      if (axis == AXIS_X)
        setvoxel(p, y, x);
    }
  }
}

void effect_boxside_randsend_parallel(char axis, int origin, int mode)
{
  int i;
  int done;
  unsigned char cubepos[64];
  unsigned char pos[64];
  int notdone = 1;
  int notdone2 = 1;
  int sent = 0;

  for (i = 0; i < 64; i++)
  {
    pos[i] = 0;
  }

  while (notdone)
  {
    if (mode == 1)
    {
      notdone2 = 1;
      while (notdone2 && sent < 64)
      {
        i = rand() % 64;
        if (pos[i] == 0)
        {
          sent++;
          pos[i] += 1;
          notdone2 = 0;
        }
      }
    }
    else if (mode == 2)
    {
      if (sent < 64)
      {
        pos[sent] += 1;
        sent++;
      }
    }

    done = 0;
    for (i = 0; i < 64; i++)
    {
      if (pos[i] > 0 && pos[i] < 7)
      {
        pos[i] += 1;
      }

      if (pos[i] == 7)
        done++;
    }

    if (done == 64)
      notdone = 0;

    for (i = 0; i < 64; i++)
    {
      if (origin == 0)
      {
        cubepos[i] = pos[i];
      }
      else
      {
        cubepos[i] = (7 - pos[i]);
      }
    }

    delay(framedelay_ms);
    draw_positions_axis(axis, cubepos, 0);
  }
}

// Light all leds layer by layer,
// then unset layer by layer
void effect_loadbar(int _delay)
{
  fill(0x00);

  int z, y;

  for (z = 0; z < 8; z++)
  {
    for (y = 0; y < 8; y++)
      cube[z][y] = 0xff;

    delay(_delay);
  }

  delay(_delay * 3);

  for (z = 0; z < 8; z++)
  {
    for (y = 0; y < 8; y++)
      cube[z][y] = 0x00;

    delay(_delay);
  }
}

// Set n number of voxels at random positions
void effect_random_sparkle_flash(int iterations, int voxels)
{
  int i;
  int v;
  for (i = 0; i < iterations; i++)
  {
    for (v = 0; v <= voxels; v++)
      setvoxel(rand() % 8, rand() % 8, rand() % 8);

    delay(framedelay_ms);
    fill(0x00);
  }
}

// blink 1 random voxel, blink 2 random voxels..... blink 20 random voxels
// and back to 1 again.
void effect_random_sparkle(void)
{
  int i;

  for (i = 1; i < 20; i++)
  {
    effect_random_sparkle_flash(5, i);
    if (changePattern)
      break;
  }

  for (i = 20; i >= 1; i--)
  {
    effect_random_sparkle_flash(5, i);
    if (changePattern)
      break;
  }
}

int effect_telcstairs_do(int x, int val)
{
  int y, z;

  for (y = 0, z = x; y <= z; y++, x--)
  {
    if (x < CUBE_SIZE && y < CUBE_SIZE)
    {
      cube[x][y] = val;
    }
  }
  delay(framedelay_ms);
  return z;
}

void effect_telcstairs(int invert, int val)
{
  int x;

  if (invert)
  {
    for (x = CUBE_SIZE * 2; x >= 0; x--)
    {
      x = effect_telcstairs_do(x, val);
    }
  }
  else
  {
    for (x = 0; x < CUBE_SIZE * 2; x++)
    {
      x = effect_telcstairs_do(x, val);
    }
  }
}

void effect_wormsqueeze(int size, int axis, int direction)
{
  int x, y, i, j, k, dx, dy;
  int cube_size;
  int origin = 0;

  if (direction == -1)
    origin = 7;

  cube_size = 8 - (size - 1);

  x = rand() % cube_size;
  y = rand() % cube_size;

  while (!changePattern)
  {
    dx = ((rand() % 3) - 1);
    dy = ((rand() % 3) - 1);

    if ((x + dx) > 0 && (x + dx) < cube_size)
      x += dx;

    if ((y + dy) > 0 && (y + dy) < cube_size)
      y += dy;

    shift(axis, direction);

    for (j = 0; j < size; j++)
    {
      for (k = 0; k < size; k++)
      {
        if (axis == AXIS_Z)
          setvoxel(x + j, y + k, origin);

        if (axis == AXIS_Y)
          setvoxel(x + j, origin, y + k);

        if (axis == AXIS_X)
          setvoxel(origin, y + j, x + k);
      }
    }

    delay(framedelay_ms);
  }
}

void effect_smileyspin(char bitmap)
{
  unsigned char dybde[] = {0, 1, 2, 3, 4, 5, 6, 7, 1, 1, 2, 3, 4, 5, 6, 6, 2, 2, 3, 3, 4, 4, 5, 5, 3, 3, 3, 3, 4, 4, 4, 4};
  int d = 0;
  int flip = 0;
  int x, y, off;

  while (!changePattern)
  {
    flip = 0;
    d = 0;
    off = 0;
    // front:
    for (int s = 0; s < 7; s++)
    {
      if (!flip)
      {
        off++;
        if (off == 4)
        {
          flip = 1;
          off = 0;
        }
      }
      else
      {
        off++;
      }
      for (x = 0; x < 8; x++)
      {
        d = 0;
        for (y = 0; y < 8; y++)
        {
          if (font_getbitmappixel(bitmap, 7 - x, y))
          {
            if (!flip)
              setvoxel(y, dybde[8 * off + d++], x);
            else
              setvoxel(y, dybde[31 - 8 * off - d++], x);
          }
          else
          {
            d++;
          }
        }
      }
      if (changePattern)
        return;
      delay(framedelay_ms);
      fill(0x00);
    }

    // side:
    off = 0;
    flip = 0;
    d = 0;
    for (int s = 0; s < 7; s++)
    {
      if (!flip)
      {
        off++;
        if (off == 4)
        {
          flip = 1;
          off = 0;
        }
      }
      else
      {
        off++;
      }
      for (x = 0; x < 8; x++)
      {
        d = 0;
        for (y = 0; y < 8; y++)
        {
          if (font_getbitmappixel(bitmap, 7 - x, y))
          {
            if (!flip)
              setvoxel(dybde[8 * off + d++], 7 - y, x);
            else
              setvoxel(dybde[31 - 8 * off - d++], 7 - y, x);
          }
          else
          {
            d++;
          }
        }
      }
      delay(framedelay_ms);
      fill(0x00);
    }

    flip = 0;
    d = 0;
    off = 0;
    // back:
    for (int s = 0; s < 7; s++)
    {
      if (!flip)
      {
        off++;
        if (off == 4)
        {
          flip = 1;
          off = 0;
        }
      }
      else
      {
        off++;
      }
      for (x = 0; x < 8; x++)
      {
        d = 0;
        for (y = 0; y < 8; y++)
        {
          if (font_getbitmappixel(bitmap, 7 - x, 7 - y))
          {
            if (!flip)
              setvoxel(y, dybde[8 * off + d++], x);
            else
              setvoxel(y, dybde[31 - 8 * off - d++], x);
          }
          else
          {
            d++;
          }
        }
      }
      delay(framedelay_ms);
      fill(0x00);
    }

    // other side:
    off = 0;
    flip = 0;
    d = 0;
    for (int s = 0; s < 7; s++)
    {
      if (!flip)
      {
        off++;
        if (off == 4)
        {
          flip = 1;
          off = 0;
        }
      }
      else
      {
        off++;
      }
      for (x = 0; x < 8; x++)
      {
        d = 0;
        for (y = 0; y < 8; y++)
        {
          if (font_getbitmappixel(bitmap, 7 - x, 7 - y))
          {
            if (!flip)
              setvoxel(dybde[8 * off + d++], 7 - y, x);
            else
              setvoxel(dybde[31 - 8 * off - d++], 7 - y, x);
          }
          else
          {
            d++;
          }
        }
      }
      delay(framedelay_ms);
      fill(0x00);
    }
  }
}

void effect_pathmove(const unsigned char *path)
{
  int i, z, length;
  unsigned char state;

  length = path[0];

  for (i = (length); i >= 2; i--)
  {
    for (z = 0; z < 8; z++)
    {

      state = getvoxel(((path[(i - 1)] >> 4) & 0x0f), (path[(i - 1)] & 0x0f), z);
      altervoxel(((path[i] >> 4) & 0x0f), (path[i] & 0x0f), z, state);
    }
  }
  for (i = 0; i < 8; i++)
    clrvoxel(((path[0] >> 4) & 0x0f), (path[0] & 0x0f), i);
}

void effect_rand_patharound()
{
  int z, dz, i;
  z = 4;

  while (!changePattern)
  {
    dz = ((rand() % 3) - 1);
    z += dz;

    if (z > 7)
      z = 7;

    if (z < 0)
      z = 0;

    effect_pathmove(path_outer);
    setvoxel(7, 0, z);
    delay(framedelay_ms);
  }
}

void effect_pathspiral()
{
  int z, i;
  z = 4;
  i = 0;

  while (!changePattern)
  {
    setvoxel(4, 0, i);
    delay(framedelay_ms);
    effect_pathmove(path_circle);
    i++;
    i = i % 8;
  }
}

void effect_path_text(char *str)
{
  int z, i, ii;
  z = 4;

  unsigned char chr[5];
  unsigned char stripe;

  while (*str && !changePattern)
  {
    font_getchar(*str++, chr);

    for (ii = 0; ii < 5; ii++)
    {
      stripe = chr[ii];

      for (z = 0; z < 8; z++)
      {
        if ((stripe >> (7 - z)) & 0x01)
        {
          setvoxel(7, 0, z);
        }
        else
        {
          clrvoxel(7, 0, z);
        }
      }
      delay(framedelay_ms);
      effect_pathmove(path_outer);
    }

    for (z = 0; z < 8; z++)
    {
      clrvoxel(7, 0, z);
    }

    delay(framedelay_ms);
    effect_pathmove(path_outer);
  }
  if (!changePattern)
    for (i = 0; i < 28; i++)
    {
      delay(framedelay_ms);
      effect_pathmove(path_outer);
    }
}

void effect_path_bitmap(char bitmap)
{
  int z, i, ii;
  z = 4;

  while (!changePattern)
  {
    for (ii = 0; ii < 8; ii++)
    {
      for (z = 0; z < 8; z++)
      {
        if (font_getbitmappixel(bitmap, (7 - z), ii))
        {
          setvoxel(7, 0, z);
        }
        else
        {
          clrvoxel(7, 0, z);
        }
      }
      if (changePattern)
        return;
      delay(framedelay_ms);
      effect_pathmove(path_outer);
    }

    for (z = 0; z < 8; z++)
    {
      clrvoxel(7, 0, z);
    }

    for (ii = 0; ii < 20; ii++)
    {
      if (changePattern)
        return;
      delay(framedelay_ms);
      effect_pathmove(path_outer);
    }
  }
  for (ii = 0; ii < 10; ii++)
  {
    delay(_delay);
    if (changePattern)
      return;
    delay(framedelay_ms);
    effect_pathmove(path_outer);
  }
}

void fireworks(int n)
{
  fill(0x00);

  int i, f, e;

  float origin_x = 3;
  float origin_y = 3;
  float origin_z = 3;

  int rand_y, rand_x, rand_z;

  float slowrate, gravity;

  // Particles and their position, x,y,z and their movement, dx, dy, dz
  float particles[n][6];

  while (!changePattern)
  {

    origin_x = 2 + rand() % 4;
    origin_y = 2 + rand() % 4;
    origin_z = 5 + rand() % 2;
    // origin_z +=5;
    // origin_x +=2;
    // origin_y +=2;

    // shoot a particle up in the air
    for (e = 0; e < origin_z; ++e)
    {
      setvoxel(origin_x, origin_y, e);
      delay((framedelay_ms * 5 + framedelay_ms * e) / 5);
      fill(0x00);
    }

    // Fill particle array
    for (f = 0; f < n; ++f)
    {
      // Position
      particles[f][0] = origin_x;
      particles[f][1] = origin_y;
      particles[f][2] = origin_z;

      rand_x = rand() % 200;
      rand_y = rand() % 200;
      rand_z = rand() % 200;

      // Movement
      particles[f][3] = 1 - (float)rand_x / 100; // dx
      particles[f][4] = 1 - (float)rand_y / 100; // dy
      particles[f][5] = 1 - (float)rand_z / 100; // dz
    }

    // explode
    for (e = 0; e < 25; ++e)
    {
      slowrate = 1 + tan((e + 0.1) / 20) * 10;

      gravity = tan((e + 0.1) / 20) / 2;

      for (f = 0; f < n; ++f)
      {
        particles[f][0] += particles[f][3] / slowrate;
        particles[f][1] += particles[f][4] / slowrate;
        particles[f][2] += particles[f][5] / slowrate;
        particles[f][2] -= gravity;

        setvoxel(particles[f][0], particles[f][1], particles[f][2]);
      }
      delay(framedelay_ms);
      fill(0x00);
    }
  }
}

int totty_sin(unsigned char LUT[65], int sin_of)
{
  unsigned char inv = 0;
  if (sin_of < 0)
  {
    sin_of = -sin_of;
    inv = 1;
  }
  sin_of &= 0x7f; // 127
  if (sin_of > 64)
  {
    sin_of -= 64;
    inv = 1 - inv;
  }
  if (inv)
    return -LUT[sin_of];
  else
    return LUT[sin_of];
}

void init_LUT(unsigned char LUT[65])
{
  unsigned char i;
  float sin_of, sine;
  for (i = 0; i < 65; ++i)
  {
    sin_of = i * PI / 64; // Just need half a sin wave
    sine = sin(sin_of);
    // Use 181.0 as this squared is <32767, so we can multiply two sin or cos without overflowing an int.
    LUT[i] = sine * 181.0;
  }
}

void quad_ripples()
{
  // 16 values for square root of a^2+b^2.  index a*4+b = 10*sqrt
  // This gives the distance to 3.5,3.5 from the point
  unsigned char sqrt_LUT[] = {49, 43, 38, 35, 43, 35, 29, 26, 38, 29, 21, 16, 35, 25, 16, 7};
  // LUT_START // Macro from new tottymath.  Commented and replaced with full code
  unsigned char LUT[65];
  init_LUT(LUT);
  int i = 0;
  unsigned char x, y, height, distance;
  while (!changePattern)
  {
    fill(0x00);
    for (x = 0; x < 4; ++x)
      for (y = 0; y < 4; ++y)
      {
        // x+y*4 gives no. from 0-15 for sqrt_LUT
        distance = sqrt_LUT[x + y * 4]; // distance is 0-50 roughly
        // height is sin of distance + iteration*4
        // height=4+(LUT,distance+i)/52;
        height = (196 + totty_sin(LUT, distance + i)) / 49;
        // Use 4-way mirroring to save on calculations
        setvoxel(x, y, height);
        setvoxel(7 - x, y, height);
        setvoxel(x, 7 - y, height);
        setvoxel(7 - x, 7 - y, height);
        setvoxel(x, y, 7 - height);
        setvoxel(7 - x, y, 7 - height);
        setvoxel(x, 7 - y, 7 - height);
        setvoxel(7 - x, 7 - y, 7 - height);
        setvoxel(x, height, y);
        setvoxel(7 - x, height, y);
        setvoxel(x, height, 7 - y);
        setvoxel(7 - x, height, 7 - y);
        setvoxel(x, 7 - height, y);
        setvoxel(7 - x, 7 - height, y);
        setvoxel(x, 7 - height, 7 - y);
        setvoxel(7 - x, 7 - height, 7 - y);
      }
    delay(framedelay_ms);
    i = (i + 4) % 256;
  }
}

// ---------------------------------------------------------------
// Christmas tree
// ---------------------------------------------------------------
// A 3D tree (trunk on the bottom two layers, cone above) with a blinking
// star/tip, twinkling ornaments, a spiralling garland and falling snow.
// Everything is composed in the framebuffer (fb) and copied to the cube in
// one go with tmp2cube(), so there is no flicker while drawing.

static uint8_t xmas_tree[CUBE_SIZE][CUBE_SIZE]; // [z][y], bit x

// Radius of the cone at height z (z >= 2): 4.5 at z=2 ... 0.75 at z=7
static float xmas_radius(int z)
{
  return 4.5 - (z - 2) * 0.75;
}

static void xmas_build_tree(void)
{
  int x, y, z;
  float dx, dy, d, r;

  memset(xmas_tree, 0, sizeof(xmas_tree));

  // Trunk: 2x2 column in the middle of the two bottom layers
  for (z = 0; z < 2; z++)
    for (x = 3; x <= 4; x++)
      for (y = 3; y <= 4; y++)
        xmas_tree[z][y] |= (1 << x);

  // Cone: hollow shell on the wide layers, solid near the tip
  for (z = 2; z < CUBE_SIZE; z++)
  {
    r = xmas_radius(z);
    for (x = 0; x < CUBE_SIZE; x++)
    {
      for (y = 0; y < CUBE_SIZE; y++)
      {
        dx = x - 3.5;
        dy = y - 3.5;
        d = sqrt(dx * dx + dy * dy);
        if (d <= r && (d > r - 1.0 || r < 1.6))
          xmas_tree[z][y] |= (1 << x);
      }
    }
  }
}

static bool xmas_in_tree(int x, int y, int z)
{
  return inrange(x, y, z) && (xmas_tree[z][y] & (1 << x));
}

// Clear fb and draw the tree up to (and including) layer maxZ
static void xmas_draw_tree(int maxZ)
{
  int z, y;
  tmpfill(0x00);
  for (z = 0; z <= maxZ && z < CUBE_SIZE; z++)
    for (y = 0; y < CUBE_SIZE; y++)
      fb[z][y] = xmas_tree[z][y];
}

// Show fb on the cube and wait. Returns false if the pattern was changed.
static bool xmas_show(unsigned long ms)
{
  tmp2cube();
  unsigned long end = millis() + ms;
  while (millis() < end)
  {
    if (changePattern)
      return false;
    delay(5);
  }
  return !changePattern;
}

// 1) Tree grows layer by layer
static bool xmas_grow(void)
{
  for (int z = 0; z < CUBE_SIZE; z++)
  {
    xmas_draw_tree(z);
    if (!xmas_show(framedelay_ms * 3))
      return false;
  }
  return xmas_show(framedelay_ms * 5);
}

// 2) Blinking tip + random ornaments flickering off/on
static bool xmas_twinkle(int frames)
{
  int n, k, x, y, z;
  for (n = 0; n < frames; n++)
  {
    xmas_draw_tree(7);

    // Tip of the tree (top layer) blinks
    if ((n / 4) & 1)
      for (y = 0; y < CUBE_SIZE; y++)
        fb[7][y] = 0;

    // Random ornaments on the cone
    for (k = 0; k < 6; k++)
    {
      x = rand() % 8;
      y = rand() % 8;
      z = 2 + rand() % 5;
      if (xmas_in_tree(x, y, z))
        tmpclrvoxel(x, y, z);
    }
    if (!xmas_show(framedelay_ms))
      return false;
  }
  return true;
}

// 3) Garland: lights spiralling around the outside of the tree
static bool xmas_garland(int steps)
{
  int s, z, x, y;
  float r, a;
  for (s = 0; s < steps; s++)
  {
    xmas_draw_tree(7);
    for (z = 2; z < 7; z++)
    {
      r = xmas_radius(z) + 0.4;
      a = s * 0.35 + z * 1.0;
      x = (int)round(3.5 + r * cos(a));
      y = (int)round(3.5 + r * sin(a));
      tmpsetvoxel(constrain(x, 0, 7), constrain(y, 0, 7), z);
    }
    if (!xmas_show(framedelay_ms))
      return false;
  }
  return true;
}

// 4) Snow falling around the tree
#define XMAS_FLAKES 12

static bool xmas_snow(int steps)
{
  int8_t fx[XMAS_FLAKES], fy[XMAS_FLAKES], fz[XMAS_FLAKES];
  int i, s;

  for (i = 0; i < XMAS_FLAKES; i++)
  {
    fx[i] = rand() % 8;
    fy[i] = rand() % 8;
    fz[i] = rand() % 8;
  }

  for (s = 0; s < steps; s++)
  {
    xmas_draw_tree(7);
    for (i = 0; i < XMAS_FLAKES; i++)
    {
      if (s % 2 == 0) // fall every other frame
      {
        fz[i]--;
        if (rand() % 3 == 0)
          fx[i] = constrain(fx[i] + (rand() % 3) - 1, 0, 7);
        if (rand() % 3 == 0)
          fy[i] = constrain(fy[i] + (rand() % 3) - 1, 0, 7);
        if (fz[i] < 0) // respawn at the top
        {
          fx[i] = rand() % 8;
          fy[i] = rand() % 8;
          fz[i] = 7;
        }
      }
      if (!xmas_in_tree(fx[i], fy[i], fz[i]))
        tmpsetvoxel(fx[i], fy[i], fz[i]);
    }
    if (!xmas_show(framedelay_ms))
      return false;
  }
  return true;
}

void effect_xmas_tree(void)
{
  xmas_build_tree();

  while (!changePattern)
  {
    if (!xmas_grow())
      break;
    if (!xmas_twinkle(40))
      break;
    if (!xmas_garland(120))
      break;
    if (!xmas_snow(100))
      break;
  }
}
