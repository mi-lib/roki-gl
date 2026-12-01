#include <roki_gl/roki_gl.h>

#define TOL ( 1.0e-10 )
#define N 1000

void assert_float(void)
{
  GLfloat a[4];

  a[3] = -1;
  rkglFloat3( a, 1, 2, 3 );
  zAssert( rkglFloat3, a[0] == 1 && a[1] == 2 && a[2] == 3 && a[3] == -1 );
  rkglFloat4( a, 4, 5, 6, 7 );
  zAssert( rkglFloat4, a[0] == 4 && a[1] == 5 && a[2] == 6 && a[3] == 7 );
  rkglFloat3To4( a, 8, 9, 10 );
  zAssert( rkglFloat3To4, a[0] == 8 && a[1] == 9 && a[2] == 10 && a[3] == 1 );
}

/* a rigid transformation matrix of OpenGL (column-major) */
void frame_to_gl(zFrame3D *f, double m[16])
{
  zMat3DCol( zFrame3DAtt(f), 0, (zVec3D*)&m[0] );
  zMat3DCol( zFrame3DAtt(f), 1, (zVec3D*)&m[4] );
  zMat3DCol( zFrame3DAtt(f), 2, (zVec3D*)&m[8] );
  zVec3DCopy( zFrame3DPos(f), (zVec3D*)&m[12] );
  m[3] = m[7] = m[11] = 0; m[15] = 1;
}

void frame_rand(zFrame3D *f)
{
  zFrame3DFromPosZYX( f, zRandF(-10,10), zRandF(-10,10), zRandF(-10,10),
    zRandF(-zPI,zPI), zRandF(-zPI_2,zPI_2), zRandF(-zPI,zPI) );
}

void assert_rigid(void)
{
  zFrame3D f, fi;
  zVec3D p, pi;
  double m[16], x[3], px[3];
  int i;
  bool result_translate = true, result_xform = true;

  for( i=0; i<N; i++ ){
    frame_rand( &f );
    frame_to_gl( &f, m );
    zFrame3DInv( &f, &fi );
    rkglInvTranslated( m, &x[0], &x[1], &x[2] );
    if( !zIsTol( x[0]-zFrame3DPos(&fi)->c.x, TOL ) ||
        !zIsTol( x[1]-zFrame3DPos(&fi)->c.y, TOL ) ||
        !zIsTol( x[2]-zFrame3DPos(&fi)->c.z, TOL ) ) result_translate = false;
    zVec3DCreate( &p, zRandF(-10,10), zRandF(-10,10), zRandF(-10,10) );
    zXform3DInv( &f, &p, &pi );
    rkglXformInvd( m, p.e, px );
    if( !zIsTol( px[0]-pi.c.x, TOL ) ||
        !zIsTol( px[1]-pi.c.y, TOL ) ||
        !zIsTol( px[2]-pi.c.z, TOL ) ) result_xform = false;
  }
  zAssert( rkglInvTranslated, result_translate );
  zAssert( rkglXformInvd, result_xform );
}

/* projection matrices of OpenGL (column-major) */
void make_frustum(double l, double r, double b, double t, double n, double f, double p[16])
{
  int i;

  for( i=0; i<16; i++ ) p[i] = 0;
  p[0] = 2*n/(r-l);
  p[5] = 2*n/(t-b);
  p[8] = (r+l)/(r-l);
  p[9] = (t+b)/(t-b);
  p[10] = -(f+n)/(f-n);
  p[11] = -1;
  p[14] = -2*f*n/(f-n);
}

void make_ortho(double l, double r, double b, double t, double n, double f, double p[16])
{
  int i;

  for( i=0; i<16; i++ ) p[i] = 0;
  p[0] = 2/(r-l);
  p[5] = 2/(t-b);
  p[10] = -2/(f-n);
  p[12] = -(r+l)/(r-l);
  p[13] = -(t+b)/(t-b);
  p[14] = -(f+n)/(f-n);
  p[15] = 1;
}

void make_projection_rand(int type, double p[16])
{
  double l, r, b, t, n, f;

  l = zRandF(-5,-0.1); r = zRandF(0.1,5);
  b = zRandF(-5,-0.1); t = zRandF(0.1,5);
  n = zRandF(0.1,2); f = zRandF(10,100);
  switch( type ){
  case 0: make_frustum( l, r, b, t, n, f, p ); break;
  case 1: make_ortho( l, r, b, t, n, f, p ); break;
  default: /* oblique: the third row is arbitrary */
    make_frustum( l, r, b, t, n, f, p );
    p[2] = zRandF(-1,1); p[6] = zRandF(-1,1); p[10] = zRandF(-1,1); p[14] = zRandF(-1,1);
  }
}

/* column-major matrix-matrix and matrix-vector products */
void mat_mul(const double a[16], const double b[16], double c[16])
{
  int i, j, k;

  for( j=0; j<4; j++ )
    for( i=0; i<4; i++ )
      for( c[j*4+i]=0, k=0; k<4; k++ ) c[j*4+i] += a[k*4+i] * b[j*4+k];
}

void mat_vec(const double a[16], const double x[4], double v[4])
{
  int i, k;

  for( i=0; i<4; i++ )
    for( v[i]=0, k=0; k<4; k++ ) v[i] += a[k*4+i] * x[k];
}

bool is_ident(const double m[16], double tol)
{
  int i, j;

  for( j=0; j<4; j++ )
    for( i=0; i<4; i++ )
      if( !zIsTol( m[j*4+i] - ( i == j ? 1 : 0 ), tol ) ) return false;
  return true;
}

void assert_projection(void)
{
  const char *name[] = { "frustum", "ortho", "oblique" };
  double p[16], inv[16], pinv[16], v[4], x[4], px[4];
  int type, i, j;
  bool result_inv, result_xform;

  for( type=0; type<3; type++ ){
    result_inv = result_xform = true;
    for( i=0; i<N; i++ ){
      make_projection_rand( type, p );
      if( !rkglInvProjectiond( p, inv ) ){
        result_inv = false;
        continue;
      }
      mat_mul( p, inv, pinv );
      if( !is_ident( pinv, 1.0e-8 ) ) result_inv = false;
      for( j=0; j<4; j++ ) v[j] = zRandF(-10,10);
      if( !rkglXformInvProjectiond( p, v, x ) ){
        result_xform = false;
        continue;
      }
      mat_vec( p, x, px );
      for( j=0; j<4; j++ )
        if( !zIsTol( px[j] - v[j], 1.0e-8 ) ) result_xform = false;
    }
    eprintf( "(%s) ", name[type] );
    zAssert( rkglInvProjectiond, result_inv );
    eprintf( "(%s) ", name[type] );
    zAssert( rkglXformInvProjectiond, result_xform );
  }
  /* singular: the third row is identical with the fourth row */
  make_projection_rand( 0, p );
  p[2] = p[3]; p[6] = p[7]; p[10] = p[11]; p[14] = p[15];
  zAssert( rkglInvProjectiond (singular case), !rkglInvProjectiond( p, inv ) );
}

int main(void)
{
  zRandInit();
  assert_float();
  assert_rigid();
  assert_projection();
  return EXIT_SUCCESS;
}
