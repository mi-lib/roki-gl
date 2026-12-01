#include <roki_gl/roki_glut.h>
#include <zx11/zximage.h>

GLuint shader_program;

rkglCamera cam;
rkglLight light;

zTexture tex[2];

bool make_check_texture(zTexture *texture, int width, int height, int div)
{
  int i, j, dw, dh;
  GLubyte *pt, color;
  ubyte *buf;

  if( !( buf = zAlloc( ubyte, width*height*4 ) ) ) return false;
  dw = ( texture->width  = width  ) / div;
  dh = ( texture->height = height ) / div;
  for( pt=buf, i=0; i<texture->height; i++ ){
    for( j=0; j<texture->width; j++ ){
      color = ( i/dh + j/dw ) % 2 ? 0xff : 0;
      *pt++ = color;
      *pt++ = 0;
      *pt++ = 0xff - color;
      *pt++ = 0xff;
    }
  }
  rkglTextureInit( texture, buf );
  free( buf );
  return true;
}

#define multi_texcoord(s,t) do{\
  glMultiTexCoord2f( GL_TEXTURE0, s, t );\
  glMultiTexCoord2f( GL_TEXTURE1, s, t );\
} while(0)

void square(GLfloat norm[3], GLfloat v1[3], GLfloat v2[3], GLfloat v3[3], GLfloat v4[3])
{
  glBegin( GL_TRIANGLE_STRIP );
    glNormal3fv( norm );
    multi_texcoord( 0.0, 1.0 ); glVertex3fv( v1 );
    multi_texcoord( 1.0, 1.0 ); glVertex3fv( v2 );
    multi_texcoord( 0.0, 0.0 ); glVertex3fv( v4 );
    multi_texcoord( 1.0, 0.0 ); glVertex3fv( v3 );
  glEnd();
}

void draw(void)
{
  GLfloat vert[8][3] = {
    { 2, -2, -2 },
    { 2,  2, -2 },
    { 2,  2,  2 },
    { 2, -2,  2 },
    {-2,  2, -2 },
    {-2, -2, -2 },
    {-2, -2,  2 },
    {-2,  2,  2 },
  };
  GLfloat norm[6][3] = {
    { 1, 0, 0 },
    { 0, 1, 0 },
    { 0, 0, 1 },
    {-1, 0, 0 },
    { 0,-1, 0 },
    { 0, 0,-1 },
  };
  zOpticalInfo oi;

  zOpticalInfoCreateSimple( &oi, 0.8, 0.4, 0.4, NULL );
  rkglMaterial( &oi );
  glEnable( GL_TEXTURE_2D );
  rkglShaderSetTexture0( shader_program, 0 );
  rkglShaderSetTexture1( shader_program, 1 );
  square( norm[0], vert[0], vert[1], vert[2], vert[3] );
  square( norm[1], vert[2], vert[1], vert[4], vert[7] );
  square( norm[2], vert[3], vert[2], vert[7], vert[6] );
  square( norm[3], vert[4], vert[5], vert[6], vert[7] );
  square( norm[4], vert[0], vert[3], vert[6], vert[5] );
  square( norm[5], vert[1], vert[0], vert[5], vert[4] );
  glDisable( GL_TEXTURE_2D );
}

void display(void)
{
  rkglClear();
  rkglCameraPut( &cam );
  rkglLightPut( &light );
  glPushMatrix();

  rkglTextureAssignUnit( &tex[0], 0 );
  rkglTextureAssignUnit( &tex[1], 1 );
  glUseProgram( shader_program );
  draw();
  glUseProgram( 0 );
  glPopMatrix();
  glutSwapBuffers();
}

void init(void)
{
  rkglCameraInit( &cam );
  rkglCameraSetBackground( &cam, 0.5, 0.5, 0.5 );
  rkglCameraLookAt( &cam, 12, 0, 5, 0, 0, 0, 0, 0, 1 );
  rkglCameraSetViewvolumeZFovy( &cam, 2, 60, 30.0 );
  rkglSetDefaultCamera( &cam );

  glEnable( GL_LIGHTING );
  rkglLightCreate( &light, 0.5, 0.5, 0.5, 1, 1, 1, 0, 0, 0, NULL );
  rkglLightMove( &light, 10, 3, 10 );

  make_check_texture( &tex[0], 256, 256, 4 );
  rkglTextureReadFile( &tex[1], "../fig/lena_mini.jpg" );

  shader_program = rkglShaderCreateTexture();
  glUseProgram( shader_program );
  rkglShaderSetTextureNum( shader_program, 2 );
  rkglShaderSetTextureMixRate0( shader_program, 0.6 );
  rkglShaderSetTextureMixRate1( shader_program, 0.5 );
  glUseProgram( 0 );
}

void keyboard(unsigned char key, int x, int y)
{
  switch( key ){
  case 'p': /* switch the light source between point and parallel ones */
    if( light.pos[3] == 0 )
      rkglLightSetPos( &light, light.pos[0], light.pos[1], light.pos[2] );
    else
      rkglLightSetPosParallel( &light, light.pos[0], light.pos[1], light.pos[2] );
    eprintf( "%s light\n", light.pos[3] == 0 ? "parallel" : "point" );
    break;
  default: rkglKeyFuncGLUT( key, x, y );
  }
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
