#include <roki_gl/roki_glut.h>

rkglCamera cam;
rkglLight light;

/* polished floor */
rkglMirror mirror;
zOpticalInfo floor_oi[2]; /* materials of the checkerboard */
int floor_id = -1;

#define MIRROR_MODE_NUM 3
struct{
  const char *name;
  double reflectivity;
  double roughness;
} mirror_mode[] = {
  { "perfect mirror", 1.0, 0.0 },
  { "polished tile", 0.05, 0.1 },
  { "glossy tile", 0.05, 0.2 },
};
int mode = 1;

double theta = 0;

/* objects other than the mirror */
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

/* surface of the mirror */
void surface(void){ glCallList( floor_id ); }

void display(void)
{
  rkglMirrorDrawGLSL( &mirror, &cam, &light, objects, surface );
  glutSwapBuffers();
  theta += zDeg2Rad(0.5);
}

/* floor: checkerboard on the xy-plane */
#define FLOOR_SIZE 10.0
void create_floor(void)
{
  zVec3D pc0, pc1, pc2;

  if( floor_id >= 0 ) glDeleteLists( floor_id, 1 );
  zVec3DCreate( &pc0, -FLOOR_SIZE, -FLOOR_SIZE, 0 );
  zVec3DCreate( &pc1,  FLOOR_SIZE, -FLOOR_SIZE, 0 );
  zVec3DCreate( &pc2, -FLOOR_SIZE,  FLOOR_SIZE, 0 );
  floor_id = rkglBeginList();
  rkglCheckerBoard( &pc0, &pc1, &pc2, 10, 10, &floor_oi[0], &floor_oi[1] );
  glEndList();
}

/* set the reflectivity and the roughness of the floor, and apply them to the mirror */
void set_floor_optic(double reflectivity, double roughness)
{
  int i;

  for( i=0; i<2; i++ ){
    zOpticalInfoSetReflectivity( &floor_oi[i], reflectivity, reflectivity, reflectivity );
    zOpticalInfoSetRoughness( &floor_oi[i], roughness );
  }
  create_floor(); /* the specular reflection depends on the roughness */
  rkglMirrorSetOpticalInfo( &mirror, &floor_oi[0] );
  eprintf( "reflectivity=%g, roughness=%g\n", mirror.reflectivity.r, mirror.roughness );
}

void set_mode(void)
{
  eprintf( "%s: ", mirror_mode[mode].name );
  set_floor_optic( mirror_mode[mode].reflectivity, mirror_mode[mode].roughness );
}

void keyboard(unsigned char key, int x, int y)
{
  switch( key ){
  case 'm':
    if( ++mode >= MIRROR_MODE_NUM ) mode = 0;
    set_mode();
    break;
  case '+':
    set_floor_optic( floor_oi[0].reflectivity.r, floor_oi[0].roughness + 0.01 );
    break;
  case '-':
    set_floor_optic( floor_oi[0].reflectivity.r, floor_oi[0].roughness - 0.01 );
    break;
  case 'p': /* switch the light source between point and parallel ones */
    if( light.pos[3] == 0 )
      rkglLightSetPos( &light, light.pos[0], light.pos[1], light.pos[2] );
    else
      rkglLightSetPosParallel( &light, light.pos[0], light.pos[1], light.pos[2] );
    eprintf( "%s light\n", light.pos[3] == 0 ? "parallel" : "point" );
    break;
  case 'q': case 'Q': case '\033':
    rkglMirrorDestroy( &mirror );
    exit( EXIT_SUCCESS );
  default: ;
  }
}

void init_floor(void)
{
  zVec3D point, norm;

  zOpticalInfoCreate( &floor_oi[0], 0.3, 0.3, 0.3, 0.6, 0.6, 0.6, 1.0, 1.0, 1.0, 0, 1.0, NULL );
  zOpticalInfoCreate( &floor_oi[1], 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 1.0, 1.0, 1.0, 0, 1.0, NULL );
  if( !rkglMirrorCreate( &mirror, 0, 0 ) ) exit( EXIT_FAILURE );
  /* the mirror plane has to contain the surface */
  zVec3DCreate( &point, 0, 0, 0 );
  zVec3DCreate( &norm, 0, 0, 1 );
  rkglMirrorSetPlane( &mirror, &point, &norm );
  set_mode();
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
