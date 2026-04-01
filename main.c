#include <GL/glu.h>
#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define SCREEN_W 800
#define SCREEN_H 600
#define MAP_W 16
#define MAP_H 16
#define FOV (M_PI / 3.0)
#define MOVE_SPEED 0.05
#define ROT_SPEED 0.03

static int map[MAP_H][MAP_W] = {
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 1},
    {1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1},
    {1, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
};

static double posX = 2.5, posY = 2.5;
static double dirX = 1.0, dirY = 0.0;
static double planeX = 0.0, planeY = 0.5;

static int keys[256] = {0};

static void draw_ceiling_floor(void) {
  glColor3f(0.15f, 0.15f, 0.18f);
  glBegin(GL_QUADS);
  glVertex2i(0, 0);
  glVertex2i(SCREEN_W, 0);
  glVertex2i(SCREEN_W, SCREEN_H / 2);
  glVertex2i(0, SCREEN_H / 2);
  glEnd();

  glColor3f(0.25f, 0.22f, 0.18f);
  glBegin(GL_QUADS);
  glVertex2i(0, SCREEN_H / 2);
  glVertex2i(SCREEN_W, SCREEN_H / 2);
  glVertex2i(SCREEN_W, SCREEN_H);
  glVertex2i(0, SCREEN_H);
  glEnd();
}

static void cast_rays(void) {
  int x;

  for (x = 0; x < SCREEN_W; x++) {

    double cameraX = 2.0 * x / SCREEN_W - 1.0;
    double rayDirX = dirX + planeX * cameraX;
    double rayDirY = dirY + planeY * cameraX;

    int mapX = (int)posX;
    int mapY = (int)posY;

    double deltaDistX = (rayDirX == 0.0) ? 1e30 : fabs(1.0 / rayDirX);
    double deltaDistY = (rayDirY == 0.0) ? 1e30 : fabs(1.0 / rayDirY);

    int stepX, stepY;
    double sideDistX, sideDistY;

    if (rayDirX < 0) {
      stepX = -1;
      sideDistX = (posX - mapX) * deltaDistX;
    } else {
      stepX = 1;
      sideDistX = (mapX + 1.0 - posX) * deltaDistX;
    }

    if (rayDirY < 0) {
      stepY = -1;
      sideDistY = (posY - mapY) * deltaDistY;
    } else {
      stepY = 1;
      sideDistY = (mapY + 1.0 - posY) * deltaDistY;
    }

    int hit = 0;
    int side = 0;

    while (!hit) {
      if (sideDistX < sideDistY) {
        sideDistX += deltaDistX;
        mapX += stepX;
        side = 0;
      } else {
        sideDistY += deltaDistY;
        mapY += stepY;
        side = 1;
      }
      if (map[mapY][mapX] > 0)
        hit = 1;
    }

    double perpWallDist;
    if (side == 0)
      perpWallDist = sideDistX - deltaDistX;
    else
      perpWallDist = sideDistY - deltaDistY;

    int lineHeight = (int)(SCREEN_H / perpWallDist);
    int drawStart = SCREEN_H / 2 - lineHeight / 2;
    int drawEnd = SCREEN_H / 2 + lineHeight / 2;
    if (drawStart < 0)
      drawStart = 0;
    if (drawEnd >= SCREEN_H)
      drawEnd = SCREEN_H - 1;

    float brightness = (side == 1) ? 0.6f : 1.0f;
    glColor3f(0.4f * brightness, 0.4f * brightness, 0.8f * brightness);

    glBegin(GL_LINES);
    glVertex2i(x, drawStart);
    glVertex2i(x, drawEnd);
    glEnd();
  }
}

static void update_player(void) {
  if (keys['w'] || keys['W']) {
    if (!map[(int)(posY)][(int)(posX + dirX * MOVE_SPEED)])
      posX += dirX * MOVE_SPEED;
    if (!map[(int)(posY + dirY * MOVE_SPEED)][(int)(posX)])
      posY += dirY * MOVE_SPEED;
  }
  if (keys['s'] || keys['S']) {
    if (!map[(int)(posY)][(int)(posX - dirX * MOVE_SPEED)])
      posX -= dirX * MOVE_SPEED;
    if (!map[(int)(posY - dirY * MOVE_SPEED)][(int)(posX)])
      posY -= dirY * MOVE_SPEED;
  }

  if (keys['d'] || keys['D']) {
    double oldDirX = dirX;
    dirX = dirX * cos(ROT_SPEED) - dirY * sin(ROT_SPEED);
    dirY = oldDirX * sin(ROT_SPEED) + dirY * cos(ROT_SPEED);
    double oldPlaneX = planeX;
    planeX = planeX * cos(ROT_SPEED) - planeY * sin(ROT_SPEED);
    planeY = oldPlaneX * sin(ROT_SPEED) + planeY * cos(ROT_SPEED);
  }

  if (keys['a'] || keys['A']) {
    double oldDirX = dirX;
    dirX = dirX * cos(-ROT_SPEED) - dirY * sin(-ROT_SPEED);
    dirY = oldDirX * sin(-ROT_SPEED) + dirY * cos(-ROT_SPEED);
    double oldPlaneX = planeX;
    planeX = planeX * cos(-ROT_SPEED) - planeY * sin(-ROT_SPEED);
    planeY = oldPlaneX * sin(-ROT_SPEED) + planeY * cos(-ROT_SPEED);
  }
}

static void display(void) {
  glClear(GL_COLOR_BUFFER_BIT);
  draw_ceiling_floor();
  cast_rays();
  glutSwapBuffers();
}

static void timer(int value) {
  (void)value;
  update_player();
  glutPostRedisplay();
  /* Schedule next frame in ~16ms to cap ~60 FPS (vsync-like) */
  glutTimerFunc(16, timer, 0);
}

static void keydown(unsigned char key, int x, int y) {
  (void)x;
  (void)y;
  if (key == 27)
    exit(0); /* ESC to quit */
  keys[(int)key] = 1;
}

static void keyup(unsigned char key, int x, int y) {
  (void)x;
  (void)y;
  keys[(int)key] = 0;
}

int main(int argc, char **argv) {
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
  glutInitWindowSize(SCREEN_W, SCREEN_H);
  glutCreateWindow("Raycaster");

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluOrtho2D(0, SCREEN_W, SCREEN_H, 0); /* y=0 at top */
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();

  glutDisplayFunc(display);
  glutTimerFunc(16, timer, 0);
  glutKeyboardFunc(keydown);
  glutKeyboardUpFunc(keyup);

  glutMainLoop();
  return 0;
}
