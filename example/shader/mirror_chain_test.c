/* planar mirrors in a kinematic chain read from a model file.
 * reflective planar polyhedra of the chain are registered in the array of mirrors
 * by rkglChainLoad() if the array is created in advance.
 */
#include <roki_gl/roki_glut.h>

#define MODEL_FILE "mirror_chain.ztk"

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

/* everything except the mirror surfaces, which are drawn by the array of mirrors */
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
    rkglChainUnload( &gc );
    rkglMirrorArrayDestroy();
    rkChainDestroy( &chain );
    exit( EXIT_SUCCESS );
  default: ;
  }
}

void init(void)
{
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
  /* the array of mirrors has to be created before the chain is loaded */
  if( !rkglMirrorArrayCreate( 0, 0, 0 ) ||
      !rkglChainLoad( &gc, &chain, NULL, &light ) ) exit( EXIT_FAILURE );
  eprintf( "%d mirrors registered (max. %d)\n", rkglMirrorArraySize(), rkglMirrorArrayCapacity() );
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
