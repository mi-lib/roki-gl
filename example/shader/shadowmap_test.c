#include <roki_gl/roki_glut.h>

int room_id;

rkglCamera cam;
rkglLightArray lightarray;
rkglShadow shadow;

void draw(void)
{
  static zVec3D cs0 = { { 0.0, 0.0, 4.0 } };
  static zVec3D cb0 = { { 0.0, 0.0, 3.0 } };
  static double theta_s = 0, theta_b = 0;
  zOpticalInfo oi;
  zSphere3D sphere;
  zBox3D box;

  zSphere3DCreate( &sphere, &cs0, 1.5, 16 );
  zVec3DCreate( zSphere3DCenter(&sphere), cs0.c.x + 3.0 * cos(theta_s), cs0.c.y + 3.0 * sin(theta_s), cs0.c.z );
  zOpticalInfoCreateSimple( &oi, 0.0, 1.0, 0.0, NULL );
  rkglMaterialOpticalInfo( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  theta_s += zDeg2Rad(1.0);

  zBox3DCreateAlign( &box, &cb0, 3.0, 3.0, 6.0 );
  zVec3DCreate( zBox3DCenter(&box), cb0.c.x - 1.0 * cos(theta_b), cb0.c.y - 1.0 * sin(theta_b), cb0.c.z );
  zOpticalInfoCreateSimple( &oi, 1.0, 1.0, 0.0, NULL );
  rkglMaterialOpticalInfo( &oi );
  rkglBox( &box, RKGL_FACE );
  theta_b += zDeg2Rad(1.0);

  glCallList( room_id );
}

void display(void)
{
  rkglShadowDrawGLSL( &shadow, &cam, draw );
  glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y)
{
  switch( key ){
  case 'p': /* switch the light source between point and parallel ones */
    if( !shadow.source ) break;
    if( shadow.source->pos[3] == 0 )
      rkglLightSetPos( shadow.source, shadow.source->pos[0], shadow.source->pos[1], shadow.source->pos[2] );
    else
      rkglLightSetPosParallel( shadow.source, shadow.source->pos[0], shadow.source->pos[1], shadow.source->pos[2] );
    eprintf( "%s light\n", shadow.source->pos[3] == 0 ? "parallel" : "point" );
    break;
  case 'q': case 'Q': case '\033':
    rkglShadowDestroy( &shadow );
    rkglLightArrayFree( &lightarray );
    exit( EXIT_SUCCESS );
  default: ;
  }
}

/* default light and shadow, used if no ZTK file is given */
void init_light_shadow_default(void)
{
  rkglLight *light;

  rkglLightArrayFree( &lightarray );
  rkglLightArrayAlloc( &lightarray, 1 );
  light = zArrayElemNC(&lightarray,0);
  zNameSet( light, "sun" );
  rkglLightSetAmbient( light, 0.3, 0.3, 0.3 );
  rkglLightSetDiffuse( light, 1.0, 1.0, 1.0 );
  rkglLightSetSpecular( light, 0, 0, 0 );
  rkglLightSetPos( light, 5, -8, 20 );
  rkglLightSetAttenuationConst( light, 1.0 );

  rkglShadowInit( &shadow );
  rkglShadowSetSize( &shadow, 256, 256 );
  rkglShadowSetRadius( &shadow, 50.0 );
  rkglShadowSetBlur( &shadow, 0.2 );
  rkglShadowSetSource( &shadow, light );
}

void init(const char *file)
{
  zVec3D pc0, pc1, pc2;
  zOpticalInfo oi, oi2;

  rkglCameraInit( &cam );
  rkglCameraSetBackground( &cam, 0.5, 1.0, 1.0 );
  rkglCameraSetViewvolumeZFovy( &cam, 1, 100, 90.0 );
  rkglSetDefaultCamera( &cam );

  glEnable( GL_LIGHTING );
  zArrayInit( &lightarray );
  if( !file || !rkglLightArrayReadZTK( &lightarray, file ) || !rkglShadowReadZTK( &shadow, &lightarray, file ) )
    init_light_shadow_default();
  rkglShadowFPrintZTK( stdout, &shadow );

  rkglCameraSetViewframe( &cam, 8, 0, 8, 0, -30, 0 );

  room_id = rkglBeginList();
  zOpticalInfoCreateSimple( &oi,  0.0, 0.0, 1.0, NULL );
  zOpticalInfoCreateSimple( &oi2, 1.0, 0.0, 0.0, NULL );
  zVec3DCreate( &pc0, -30, -30, -3 );
  zVec3DCreate( &pc1,  30, -30, -3 );
  zVec3DCreate( &pc2, -30,  30, -3 );
  rkglCheckerBoard( &pc0, &pc1, &pc2, 10, 10, &oi, &oi2 );
  glEndList();

  rkglShadowCreateGLSL( &shadow );
}

int main(int argc, char *argv[])
{
  rkglInitGLUT( &argc, argv );
  rkglWindowCreateGLUT( 0, 0, 640, 480, argv[0] );
  glutDisplayFunc( display );
  glutKeyboardFunc( keyboard );
  init( argc > 1 ? argv[1] : NULL );
  glutMainLoop();
  return 0;
}
