/* Fresnel shapes and planar mirrors in multiple shapes fixed in the world frame read from a model file.
 * transmissive shapes and reflective shapes other than planar polyhedra are registered in the array
 * of Fresnel shapes by rkglEntryMultiShape() if the array is created in advance, and reflect and
 * refract the surroundings captured by cube maps.
 * a ball moving around, which is not a part of the model, is also reflected and refracted.
 * the surroundings are approximated by the bounding box of the model to correct the parallax.
 */
#include <roki_gl/roki_glut.h>

#define MODEL_FILE "fresnel_multishape.ztk"

rkglCamera cam;
rkglLight light;

zMultiShape3D ms; /* kept while the mirrors and the Fresnel shapes are in use */
int model_id, ball_id;

double theta = 0;
bool paused = false;

/* everything except the surfaces of the mirrors and the Fresnel shapes, which are drawn by the arrays */
void scene(void)
{
  glCallList( model_id );
  glPushMatrix();
  glTranslated( 3.0 * cos(theta), 3.0 * sin(theta), 0.6 );
  glCallList( ball_id );
  glPopMatrix();
}

void display(void)
{
  if( !paused ) theta += zDeg2Rad(0.5);
  /* the cube maps have to be updated before the mirrors reflect the Fresnel shapes */
  rkglFresnelArrayUpdateGLSL( &cam, &light, scene );
  rkglMirrorArrayReflectGLSL( &cam, &light, scene );
  rkglClear();
  rkglCameraPut( &cam );
  rkglLightPut( &light );
  scene();
  rkglMirrorArrayPutGLSL();
  rkglFresnelArrayPutGLSL();
  glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y)
{
  switch( key ){
  case ' ':
    paused = !paused;
    break;
  case 'q': case 'Q': case '\033':
    rkglFresnelArrayDestroy();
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
  /* the arrays have to be created before the display list of the model is made */
  if( !rkglMirrorArrayCreate( 0, 0, 0 ) || !rkglFresnelArrayCreate( 0, 0 ) ||
      ( model_id = rkglEntryMultiShape( &ms, RKGL_FACE, &light ) ) < 0 ) exit( EXIT_FAILURE );
  eprintf( "%d mirrors registered (max. %d)\n", rkglMirrorArraySize(), rkglMirrorArrayCapacity() );
  eprintf( "%d Fresnel shapes registered (max. %d)\n", rkglFresnelArraySize(), rkglFresnelArrayCapacity() );
  rkglFresnelArraySetProxyMultiShape( &ms, 1 );

  zSphere3DCreate( &ball, ZVEC3DZERO, 0.6, 32 );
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
