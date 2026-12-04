/* planar mirrors in multiple shapes fixed in the world frame read from a model file.
 * reflective planar polyhedra of the shapes are registered in the array of mirrors
 * by rkglEntryMultiShape() if the array is created in advance.
 * a sphere moving around, which is not a part of the model, is also reflected.
 */
#include <roki_gl/roki_glut.h>

#define MODEL_FILE "mirror_multishape.ztk"

rkglCamera cam;
rkglLight light;

zMultiShape3D ms; /* kept while the mirrors are in use */
int model_id, ball_id;

double theta = 0;
bool paused = false;

/* everything except the mirror surfaces, which are drawn by the array of mirrors */
void scene(void)
{
  glCallList( model_id );
  glPushMatrix();
  glTranslated( 2.5 * cos(theta), 2.5 * sin(theta), 1.0 );
  glCallList( ball_id );
  glPopMatrix();
}

void display(void)
{
  if( !paused ) theta += zDeg2Rad(0.5);
  rkglMirrorArrayReflectGLSL( &cam, &light, scene );
  rkglClear();
  rkglCameraPut( &cam );
  rkglLightPut( &light );
  scene();
  rkglMirrorArrayPutGLSL();
  glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y)
{
  switch( key ){
  case ' ':
    paused = !paused;
    break;
  case 'q': case 'Q': case '\033':
    rkglMirrorArrayDestroy();
    zMultiShape3DDestroy( &ms );
    exit( EXIT_SUCCESS );
  default: ;
  }
}

void init(void)
{
  zSphere3D ball;
  zOpticalInfo oi;

  rkglCameraInit( &cam );
  rkglCameraSetBackground( &cam, 0.6, 0.8, 1.0 );
  rkglCameraLookAt( &cam, 12, -8, 6, 0, 0, 1, 0, 0, 1 );
  rkglCameraSetViewvolumeZFovy( &cam, 1, 100, 45.0 );
  rkglSetDefaultCamera( &cam );

  glEnable( GL_LIGHTING );
  rkglLightCreate( &light, 0.4, 0.4, 0.4, 0.8, 0.8, 0.8, 0.0, 0.0, 0.0, NULL );
  rkglLightMove( &light, 5, -3, 10 );

  if( !zMultiShape3DReadZTK( &ms, MODEL_FILE ) ) exit( EXIT_FAILURE );
  /* the array of mirrors has to be created before the display list of the model is made */
  if( !rkglMirrorArrayCreate( 0, 0, 0 ) ||
      ( model_id = rkglEntryMultiShape( &ms, RKGL_FACE, &light ) ) < 0 ) exit( EXIT_FAILURE );
  eprintf( "%d mirrors registered (max. %d)\n", rkglMirrorArraySize(), rkglMirrorArrayCapacity() );

  zSphere3DCreate( &ball, ZVEC3DZERO, 0.8, 32 );
  zOpticalInfoCreateSimple( &oi, 0.8, 0.1, 0.1, NULL );
  ball_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglSphere( &ball, RKGL_FACE );
  glEndList();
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
