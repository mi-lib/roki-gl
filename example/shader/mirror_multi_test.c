#include <roki_gl/roki_glut.h>

rkglCamera cam;
rkglLight light;

/* polished floor and circular mirror on a wall */
rkglMirror floor_mirror;
rkglMirror wall_mirror;
int floor_id, wall_mirror_id;

#define FLOOR_MODE_NUM 3
struct{
  const char *name;
  double reflectivity;
  double roughness;
} floor_mode[] = {
  { "perfect mirror", 1.0, 0.0 },
  { "polished tile", 0.05, 0.1 },
  { "glossy tile", 0.05, 0.2 },
};
int mode = 1;

double theta = 0;

/* objects other than mirrors */
int sphere_id, box_id, cyl_id;

void init_objects(void)
{
  zVec3D c1, c2;
  zOpticalInfo oi;
  zSphere3D sphere;
  zBox3D box;
  zCyl3D cyl;

  zVec3DCreate( &c1, 0, 0, 0 );
  zSphere3DCreate( &sphere, &c1, 1.0, 32 );
  zOpticalInfoCreateSimple( &oi, 0.8, 0.1, 0.1, NULL );
  sphere_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  glEndList();

  zVec3DCreate( &c1, 0, 1, 1.0 );
  zBox3DCreateAlign( &box, &c1, 1.5, 1.5, 2.0 );
  zOpticalInfoCreateSimple( &oi, 0.1, 0.6, 0.9, NULL );
  box_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglBox( &box, RKGL_FACE );
  glEndList();

  zVec3DCreate( &c1, 0, 0, 0 );
  zVec3DCreate( &c2, 0, 0, 3.0 );
  zCyl3DCreate( &cyl, &c1, &c2, 0.5, 32 );
  zOpticalInfoCreateSimple( &oi, 0.9, 0.8, 0.2, NULL );
  cyl_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglCyl( &cyl, RKGL_FACE );
  glEndList();
}

void objects(void)
{
  glPushMatrix();
  glTranslated( 0, -2, 1.2 + 1.0 * sin(theta) );
  glCallList( sphere_id );
  glPopMatrix();

  glCallList( box_id );

  glPushMatrix();
  glTranslated( -3, 3 * cos(theta), 0 );
  glCallList( cyl_id );
  glPopMatrix();
}

/* surfaces of mirrors */
void floor_surface(void){ glCallList( floor_id ); }
void wall_mirror_surface(void){ glCallList( wall_mirror_id ); }

/* scenes reflected by each mirror, where the other mirror is drawn as an ordinary surface */
void floor_scene(void)
{
  objects();
  wall_mirror_surface();
}

void wall_mirror_scene(void)
{
  objects();
  floor_surface();
}

void display(void)
{
  /* make reflected images of all mirrors */
  rkglMirrorReflectGLSL( &floor_mirror, &cam, &light, floor_scene );
  rkglMirrorReflectGLSL( &wall_mirror, &cam, &light, wall_mirror_scene );
  /* draw objects */
  rkglClear();
  rkglCameraPut( &cam );
  rkglLightPut( &light );
  objects();
  /* put mirrors */
  rkglMirrorPutGLSL( &floor_mirror, floor_surface );
  rkglMirrorPutGLSL( &wall_mirror, wall_mirror_surface );
  glutSwapBuffers();
  theta += zDeg2Rad(0.5);
}

void set_mode(void)
{
  rkglMirrorSetReflectivity( &floor_mirror, floor_mode[mode].reflectivity, floor_mode[mode].reflectivity, floor_mode[mode].reflectivity );
  rkglMirrorSetRoughness( &floor_mirror, floor_mode[mode].roughness );
  eprintf( "floor: %s (reflectivity=%g, roughness=%g)\n", floor_mode[mode].name, floor_mirror.reflectivity.r, floor_mirror.roughness );
}

void keyboard(unsigned char key, int x, int y)
{
  switch( key ){
  case 'm':
    if( ++mode >= FLOOR_MODE_NUM ) mode = 0;
    set_mode();
    break;
  case '+':
    rkglMirrorSetRoughness( &floor_mirror, floor_mirror.roughness + 0.01 );
    eprintf( "floor roughness=%g\n", floor_mirror.roughness );
    break;
  case '-':
    rkglMirrorSetRoughness( &floor_mirror, floor_mirror.roughness - 0.01 );
    eprintf( "floor roughness=%g\n", floor_mirror.roughness );
    break;
  case 'p': /* switch the light source between point and parallel ones */
    if( light.pos[3] == 0 )
      rkglLightSetPos( &light, light.pos[0], light.pos[1], light.pos[2] );
    else
      rkglLightSetPosParallel( &light, light.pos[0], light.pos[1], light.pos[2] );
    eprintf( "%s light\n", light.pos[3] == 0 ? "parallel" : "point" );
    break;
  case 'q': case 'Q': case '\033':
    rkglMirrorDestroy( &floor_mirror );
    rkglMirrorDestroy( &wall_mirror );
    exit( EXIT_SUCCESS );
  default: ;
  }
}

/* floor: checkerboard on the xy-plane */
#define FLOOR_SIZE 10.0
void init_floor(void)
{
  zVec3D pc0, pc1, pc2, point, norm;
  zOpticalInfo oi, oi2;

  zOpticalInfoCreate( &oi,  0.3, 0.3, 0.3, 0.6, 0.6, 0.6, 1.0, 1.0, 1.0, 0.3, 1.0, NULL );
  zOpticalInfoCreate( &oi2, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 1.0, 1.0, 1.0, 0.3, 1.0, NULL );
  zVec3DCreate( &pc0, -FLOOR_SIZE, -FLOOR_SIZE, 0 );
  zVec3DCreate( &pc1,  FLOOR_SIZE, -FLOOR_SIZE, 0 );
  zVec3DCreate( &pc2, -FLOOR_SIZE,  FLOOR_SIZE, 0 );
  floor_id = rkglBeginList();
  rkglCheckerBoard( &pc0, &pc1, &pc2, 10, 10, &oi, &oi2 );
  glEndList();

  if( !rkglMirrorCreate( &floor_mirror, 0, 0 ) ) exit( EXIT_FAILURE );
  /* the mirror plane has to contain the surface */
  zVec3DCreate( &point, 0, 0, 0 );
  zVec3DCreate( &norm, 0, 0, 1 );
  rkglMirrorSetPlane( &floor_mirror, &point, &norm );
  set_mode();
}

/* circular mirror on the plane x = WALL_X facing to +x */
#define WALL_X        -6.0
#define WALL_MIRROR_R  2.5
#define WALL_MIRROR_Z  3.5
#define WALL_MIRROR_DIV 64
void init_wall_mirror(void)
{
  zVec3D point, norm;
  zOpticalInfo oi;
  double a;
  int i;

  zOpticalInfoCreate( &oi, 0.1, 0.1, 0.1, 0.2, 0.2, 0.2, 1.0, 1.0, 1.0, 0, 1.0, NULL );
  zOpticalInfoSetReflectivity( &oi, 0.9, 0.9, 0.9 );
  wall_mirror_id = rkglBeginList();
  rkglMaterial( &oi );
  glBegin( GL_TRIANGLE_FAN );
  glNormal3d( 1, 0, 0 );
  glVertex3d( WALL_X, 0, WALL_MIRROR_Z );
  for( i=0; i<=WALL_MIRROR_DIV; i++ ){
    a = zPIx2 * i / WALL_MIRROR_DIV;
    glVertex3d( WALL_X, WALL_MIRROR_R * cos(a), WALL_MIRROR_Z + WALL_MIRROR_R * sin(a) );
  }
  glEnd();
  glEndList();

  if( !rkglMirrorCreate( &wall_mirror, 0, 0 ) ) exit( EXIT_FAILURE );
  rkglMirrorSetOpticalInfo( &wall_mirror, &oi );
  zVec3DCreate( &point, WALL_X, 0, WALL_MIRROR_Z );
  zVec3DCreate( &norm, 1, 0, 0 );
  rkglMirrorSetPlane( &wall_mirror, &point, &norm );
}

void init(void)
{
  rkglCameraInit( &cam );
  rkglCameraSetBackground( &cam, 0.6, 0.8, 1.0 );
  rkglCameraLookAt( &cam, 12, 4, 5, 0, 0, 1, 0, 0, 1 );
  rkglCameraSetViewvolumeZFovy( &cam, 1, 100, 40.0 );
  rkglSetDefaultCamera( &cam );

  glEnable( GL_LIGHTING );
  rkglLightCreate( &light, 0.4, 0.4, 0.4, 0.8, 0.8, 0.8, 1.0, 1.0, 1.0, NULL );
  rkglLightMove( &light, 5, 3, 10 );
  rkglLightSetAttenuationConst( &light, 1.0 );

  init_objects();
  init_floor();
  init_wall_mirror();
}

int main(int argc, char *argv[])
{
  rkglInitGLUT( &argc, argv );
  rkglWindowCreateGLUT( 0, 0, 640, 480, argv[0] );
  glutDisplayFunc( display );
  glutKeyboardFunc( keyboard );
  init();
  glutMainLoop();
  return 0;
}
