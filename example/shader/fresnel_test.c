#include <roki_gl/roki_glut.h>

int box_id;
int sphere_id;
int room_id;

bool disp_sphere = true;

rkglCamera cam;
rkglLight light;

rkglCubeMap cubemap;

GLuint shader_program0;
GLuint shader_program1;

zSphere3D sphere;
zBox3D box;
zOpticalInfo glass_oi; /* material of the sphere and the box */

void draw(void)
{
  glUseProgram( shader_program0 );
  glCallList( room_id );
  glUseProgram( 0 );
}

void display(void)
{
  rkglCubeMapUpdate( &cubemap, &cam, &light, zSphere3DCenter(&sphere), draw );
  rkglCameraPut( &cam );
  rkglLightPut( &light );
  glPushMatrix();
  rkglClear();
  glUseProgram( shader_program1 );
  rkglShaderSetFresnelOpticalInfo( shader_program1, &glass_oi );
  rkglShaderSetViewMatTranspose( shader_program1 );
  glActiveTexture( GL_TEXTURE0 );
  rkglCubeMapBind( &cubemap );
  rkglShaderSetFresnelEnvironmentSampler( shader_program1, 0 );
  if( disp_sphere )
    glCallList( sphere_id );
  else
    glCallList( box_id );
  rkglCubeMapUnbind();
  glUseProgram( 0 );
  draw();
  glPopMatrix();
  glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y)
{
  switch( key ){
  case 'b': disp_sphere = 1 - disp_sphere; break;
  case 'p': /* switch the light source between point and parallel ones */
    if( light.pos[3] == 0 )
      rkglLightSetPos( &light, light.pos[0], light.pos[1], light.pos[2] );
    else
      rkglLightSetPosParallel( &light, light.pos[0], light.pos[1], light.pos[2] );
    eprintf( "%s light\n", light.pos[3] == 0 ? "parallel" : "point" );
    break;
  case 'q': case 'Q': case '\033':
    glDeleteProgram( shader_program0 );
    glDeleteProgram( shader_program1 );
    rkglCubeMapDestroy( &cubemap );
    exit( EXIT_SUCCESS );
  default: ;
  }
}

void init(void)
{
  zVec3D c, pc0, pc1, pc2;
  zOpticalInfo oi, oi2;

  rkglCameraInit( &cam );
  rkglCameraSetBackground( &cam, 0.5, 0.5, 0.5 );
  rkglCameraLookAt( &cam, 18, 0, 2, 0, 0, 0, 0, 0, 1 );
  rkglCameraSetViewvolumeZFovy( &cam, 0.1, 200, 45.0 );
  rkglSetDefaultCamera( &cam );

  glEnable( GL_LIGHTING );
  rkglLightCreate( &light, 1.0, 1.0, 1.0, 0.5, 0.5, 0.5, 0, 0, 0, NULL );
  rkglLightMove( &light, 0, 0, 5 );

  room_id = rkglBeginList();
  zOpticalInfoCreateSimple( &oi2, 1.0, 1.0, 1.0, NULL ); /* white */
  zOpticalInfoCreateSimple( &oi,  1.0, 0.0, 0.0, NULL ); /* red */
  zVec3DCreate( &pc0, -10, -10, -3 );
  zVec3DCreate( &pc1,  10, -10, -3 );
  zVec3DCreate( &pc2, -10,  10, -3 );
  rkglCheckerBoard( &pc0, &pc1, &pc2, 10, 10, &oi, &oi2 );
  zOpticalInfoCreateSimple( &oi,  0.0, 1.0, 1.0, NULL ); /* cyan */
  zVec3DCreate( &pc0, -10,  10, -3 );
  zVec3DCreate( &pc1,  10,  10, -3 );
  zVec3DCreate( &pc2, -10,  10, 10 );
  rkglCheckerBoard( &pc0, &pc1, &pc2, 10, 10, &oi, &oi2 );
  zOpticalInfoCreateSimple( &oi,  1.0, 1.0, 0.0, NULL ); /* yellow */
  zVec3DCreate( &pc0,  10, -10, -3 );
  zVec3DCreate( &pc1, -10, -10, -3 );
  zVec3DCreate( &pc2,  10, -10, 10 );
  rkglCheckerBoard( &pc0, &pc1, &pc2, 10, 10, &oi, &oi2 );
  zOpticalInfoCreateSimple( &oi,  0.0, 0.0, 1.0, NULL ); /* blue */
  zVec3DCreate( &pc0,  10,  10, -3 );
  zVec3DCreate( &pc1,  10, -10, -3 );
  zVec3DCreate( &pc2,  10,  10, 10 );
  rkglCheckerBoard( &pc0, &pc1, &pc2, 10, 10, &oi, &oi2 );
  zOpticalInfoCreateSimple( &oi,  0.0, 1.0, 0.0, NULL ); /* green */
  zVec3DCreate( &pc0, -10, -10, -3 );
  zVec3DCreate( &pc1, -10,  10, -3 );
  zVec3DCreate( &pc2, -10, -10, 10 );
  rkglCheckerBoard( &pc0, &pc1, &pc2, 10, 10, &oi, &oi2 );
  zOpticalInfoCreateSimple( &oi, 1.0, 1.0, 0.0, NULL ); /* ball 1 */
  zOpticalInfoSetShininess( &oi, 3.0 );
  zVec3DCreate( &c, 7.0, 7.0, 7.0 );
  zSphere3DCreate( &sphere, &c, 1.0, 16 );
  rkglMaterialOpticalInfo( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  zVec3DCreate( &c, 7.0, 7.0,-2.0 );
  zSphere3DCreate( &sphere, &c, 1.0, 16 );
  rkglMaterialOpticalInfo( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  zOpticalInfoCreateSimple( &oi, 0.0, 0.0, 1.0, NULL ); /* ball 2 */
  zOpticalInfoSetShininess( &oi, 3.0 );
  zVec3DCreate( &c,-7.0, 7.0, 7.0 );
  zSphere3DCreate( &sphere, &c, 1.0, 16 );
  rkglMaterialOpticalInfo( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  zVec3DCreate( &c,-7.0, 7.0,-2.0 );
  zSphere3DCreate( &sphere, &c, 1.0, 16 );
  rkglMaterialOpticalInfo( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  zOpticalInfoCreateSimple( &oi, 1.0, 0.0, 0.0, NULL ); /* ball 3 */
  zOpticalInfoSetShininess( &oi, 3.0 );
  zVec3DCreate( &c,-7.0,-7.0, 7.0 );
  zSphere3DCreate( &sphere, &c, 1.0, 16 );
  rkglMaterialOpticalInfo( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  zVec3DCreate( &c,-7.0,-7.0,-2.0 );
  zSphere3DCreate( &sphere, &c, 1.0, 16 );
  rkglMaterialOpticalInfo( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  zOpticalInfoCreateSimple( &oi, 0.0, 1.0, 0.0, NULL ); /* ball 4 */
  zOpticalInfoSetShininess( &oi, 3.0 );
  zVec3DCreate( &c, 7.0,-7.0, 7.0 );
  zSphere3DCreate( &sphere, &c, 1.0, 16 );
  rkglMaterialOpticalInfo( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  zVec3DCreate( &c, 7.0,-7.0,-2.0 );
  zSphere3DCreate( &sphere, &c, 1.0, 16 );
  rkglMaterialOpticalInfo( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  glEndList();

  zOpticalInfoCreateSimple( &glass_oi, 0.0, 0.0, 1.0, NULL );
  zOpticalInfoSetReflectivity( &glass_oi, 0.3, 0.3, 0.3 );
  zOpticalInfoSetTransmission( &glass_oi, 0.8 );
  zOpticalInfoSetIOR( &glass_oi, 1.03 );
  zVec3DCreate( &c, 0, 0, 3 );
  zSphere3DCreate( &sphere, &c, 2.5, 16 );
  sphere_id = rkglBeginList();
  rkglMaterialOpticalInfo( &glass_oi );
  rkglSphere( &sphere, RKGL_FACE );
  glEndList();
  zBox3DCreateAlign( &box, &c, 4.0, 4.0, 4.0 );
  box_id = rkglBeginList();
  rkglMaterialOpticalInfo( &glass_oi );
  rkglBox( &box, RKGL_FACE );
  glEndList();

  if( !rkglCubeMapCreate( &cubemap, 0 ) ) exit( EXIT_FAILURE );
  shader_program0 = rkglShaderCreatePhong();
  shader_program1 = rkglShaderCreateFresnel();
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
