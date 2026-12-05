/* Fresnel shapes and planar mirrors in a kinematic chain read from a model file.
 * transmissive shapes and reflective shapes other than planar polyhedra of the chain are
 * registered in the array of Fresnel shapes by rkglChainLoad() if the array is created
 * in advance, and reflect and refract the surroundings captured by cube maps.
 * the surroundings are approximated by a box on the floor to correct the parallax.
 */
#include <roki_gl/roki_glut.h>

#define MODEL_FILE "fresnel_chain.ztk"

rkglCamera cam;
rkglLight light;

rkChain chain;
rkglChain gc;

double theta = 0;
bool paused = false;

/* rotate the turntable, and swing the hand mirror */
void move_chain(void)
{
  double dis;

  dis = theta;
  rkChainLinkJointSetDis( &chain, 1, &dis );
  dis = zDeg2Rad(30) * sin(2*theta);
  rkChainLinkJointSetDis( &chain, 2, &dis );
  rkChainUpdateFK( &chain );
}

/* everything except the surfaces of the mirrors and the Fresnel shapes, which are drawn by the arrays */
void scene(void)
{
  rkglChainDraw( &gc );
}

void display(void)
{
  if( !paused ){
    theta += zDeg2Rad(0.5);
    move_chain();
  }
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
    rkglChainUnload( &gc );
    rkglFresnelArrayDestroy();
    rkglMirrorArrayDestroy();
    rkChainDestroy( &chain );
    exit( EXIT_SUCCESS );
  default: ;
  }
}

void init(void)
{
  zAABox3D proxy;

  rkglCameraInit( &cam );
  rkglCameraSetBackground( &cam, 0.6, 0.8, 1.0 );
  rkglCameraLookAt( &cam, 12, -8, 6, 0, 0, 1, 0, 0, 1 );
  rkglCameraSetViewvolumeZFovy( &cam, 1, 100, 45.0 );
  rkglSetDefaultCamera( &cam );

  glEnable( GL_LIGHTING );
  rkglLightCreate( &light, 0.4, 0.4, 0.4, 0.8, 0.8, 0.8, 0.0, 0.0, 0.0, NULL );
  rkglLightMove( &light, 5, -3, 10 );

  if( !rkChainReadZTK( &chain, MODEL_FILE ) ) exit( EXIT_FAILURE );
  move_chain();
  /* the arrays have to be created before the chain is loaded */
  if( !rkglMirrorArrayCreate( 0, 0, 0 ) || !rkglFresnelArrayCreate( 0, 0 ) ||
      !rkglChainLoad( &gc, &chain, NULL, &light ) ) exit( EXIT_FAILURE );
  eprintf( "%d mirrors registered (max. %d)\n", rkglMirrorArraySize(), rkglMirrorArrayCapacity() );
  eprintf( "%d Fresnel shapes registered (max. %d)\n", rkglFresnelArraySize(), rkglFresnelArrayCapacity() );
  zAABox3DCreate( &proxy, -10, -10, 0, 10, 10, 3.2 );
  rkglFresnelArraySetProxy( &proxy );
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
