/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_misc - miscellanies.
 */

#include <roki_gl/rkgl_misc.h>

void rkglEnableDefault(void)
{
  glEnable( GL_DEPTH_TEST );   /* depth buffer */
  glEnable( GL_NORMALIZE );    /* auto normalization of normal vectors */
  glEnable( GL_CULL_FACE );    /* dual face disabled */
  glEnable( GL_SCISSOR_TEST ); /* viewport scissor */
  glEnable( GL_BLEND );        /* alpha blend */
  glBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
}

/* buf has to have size of width x height x 3. */
void rkglReadBuffer(GLuint type, int x, int  y, int width, int height, ubyte *buf)
{
  glReadBuffer( GL_FRONT );
  glReadPixels( x, y, width, height, type, GL_UNSIGNED_BYTE, buf );
}

/* matrix operation */

void rkglInvTranslated(const double m[16], double *x, double *y, double *z)
{
  *x = -( m[0]*m[12] + m[1]*m[13] + m[2]*m[14] );
  *y = -( m[4]*m[12] + m[5]*m[13] + m[6]*m[14] );
  *z = -( m[8]*m[12] + m[9]*m[13] + m[10]*m[14]);
}

void rkglMultInvMatrixd(const double m[16])
{ /* NOTE: perspective transformation not considered. */
  double im[16];

  im[0] = m[0];  im[1] = m[4];  im[2] = m[8];  im[3] = m[3];
  im[4] = m[1];  im[5] = m[5];  im[6] = m[9];  im[7] = m[7];
  im[8] = m[2];  im[9] = m[6];  im[10]= m[10]; im[11]= m[11];
  rkglInvTranslated( m, &im[12], &im[13], &im[14] );
  im[15]= m[15];
  glMultMatrixd( im );
}

void rkglXformInvd(const double m[16], const double p[3], double px[3])
{
  double dp[3];

  dp[0] = p[0] - m[12];
  dp[1] = p[1] - m[13];
  dp[2] = p[2] - m[14];
  px[0] = m[0] * dp[0] + m[1] * dp[1] + m[2] * dp[2];
  px[1] = m[4] * dp[0] + m[5] * dp[1] + m[6] * dp[2];
  px[2] = m[8] * dp[0] + m[9] * dp[1] + m[10]* dp[2];
}

/* solve p x = v, where p is a projection matrix made by glFrustum or glOrtho except the third row.
 * Since the first, second, and fourth rows are sparse, x and y are eliminated by the first and
 * second rows, and z and w are solved by the remaining 2x2 equation. */
bool rkglXformInvProjectiond(const double p[16], const double v[4], double x[4])
{ /* NOTE: p[1], p[3], p[4], and p[7] are supposed to be zero. */
  double g, h, s, t, u, det;

  g = p[2] / p[0];
  h = p[6] / p[5];
  s = p[10] - g * p[8] - h * p[9];
  t = p[14] - g * p[12] - h * p[13];
  if( zIsTiny( ( det = s * p[15] - t * p[11] ) ) ) return false;
  u = v[2] - g * v[0] - h * v[1];
  x[2] = ( p[15] * u - t * v[3] ) / det;
  x[3] = ( s * v[3] - p[11] * u ) / det;
  x[0] = ( v[0] - p[8] * x[2] - p[12] * x[3] ) / p[0];
  x[1] = ( v[1] - p[9] * x[2] - p[13] * x[3] ) / p[5];
  return true;
}

/* inverse of a projection matrix made by glFrustum or glOrtho except the third row. */
bool rkglInvProjectiond(const double p[16], double inv[16])
{
  double e[4];
  int i, j;

  for( i=0; i<4; i++ ){
    for( j=0; j<4; j++ ) e[j] = i == j ? 1 : 0;
    if( !rkglXformInvProjectiond( p, e, &inv[i*4] ) ) return false;
  }
  return true;
}

/* translate coordinates. */
void rkglTranslate(zVec3D *v)
{
  glTranslated( v->e[zX], v->e[zY], v->e[zZ] );
}

/* transform coordinates. */
void rkglXform(zFrame3D *f)
{
  GLdouble m[16];

  zMat3DCol( zFrame3DAtt(f), 0, (zVec3D*)&m[0] );
  zMat3DCol( zFrame3DAtt(f), 1, (zVec3D*)&m[4] );
  zMat3DCol( zFrame3DAtt(f), 2, (zVec3D*)&m[8] );
  zVec3DCopy( zFrame3DPos(f), (zVec3D*)&m[12] );
  m[3]=m[7]=m[11]=0.0; m[15]=1.0;
  glMultMatrixd( m );
}

/* inverse transform coordinates. */
void rkglXformInv(zFrame3D *f)
{
  zFrame3D invframe;
  rkglXform( zFrame3DInv( f, &invframe ) );
}

/* display list */

int rkglBeginList(void)
{
  int result;

  result = glGenLists( 1 );
  glNewList( result, GL_COMPILE );
  return result;
}

void rkglDeleteList(int id)
{
  if( glIsList( id ) ) glDeleteLists( id, 1 );
}

/* GLEW */

#ifdef __ROKI_GL_USE_GLEW
bool rkglInitGLEW(void)
{
  GLenum err;

  if( ( err = glewInit() ) != GLEW_OK ){
    fprintf( stderr, "Error: %s\n", glewGetErrorString( err ) );
    return false;
  }
  return true;
}
#endif /* __ROKI_GL_USE_GLEW */
