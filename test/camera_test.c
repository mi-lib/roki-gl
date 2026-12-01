#include <roki_gl/roki_gl.h>

#define TOL ( 1.0e-10 )

/* only functions that do not call GL are tested. */

#define CAMERA_FILE "camera_test.ztk"

bool check_viewvolume_xy(rkglCamera *cam, double l, double r, double b, double t)
{
  return zIsTol( cam->left - l, TOL ) && zIsTol( cam->right - r, TOL ) &&
         zIsTol( cam->bottom - b, TOL ) && zIsTol( cam->top - t, TOL );
}

void assert_viewvolume(void)
{
  rkglCamera cam;

  memset( &cam, 0, sizeof(rkglCamera) );
  rkglCameraSetViewvolumeXYCenter( &cam, 2, 1 );
  zAssert( rkglCameraSetViewvolumeXYCenter, check_viewvolume_xy( &cam, -2, 2, -1, 1 ) );

  rkglCameraSetViewvolumeZFovy( &cam, 1, 100, 30 );
  rkglCameraSetViewvolumeOrthoXY( &cam, -3, 2, -1, 4 );
  zAssert( rkglCameraSetViewvolumeOrthoXY,
    check_viewvolume_xy( &cam, -3, 2, -1, 4 ) && cam.fovy == 0 && cam._viewvolume_f == glOrtho );

  cam.viewport[2] = 640; cam.viewport[3] = 480;
  rkglCameraSetViewvolumeXYToScaleWidth( &cam, 0.01 );
  zAssert( rkglCameraSetViewvolumeXYToScaleWidth, check_viewvolume_xy( &cam, -3.2, 3.2, -2.4, 2.4 ) );
  rkglCameraSetViewvolumeXYToScaleHeight( &cam, 0.01 );
  zAssert( rkglCameraSetViewvolumeXYToScaleHeight, check_viewvolume_xy( &cam, -3.2, 3.2, -2.4, 2.4 ) );

  rkglCameraSetViewvolumeZFovy( &cam, 2, 100, 90 );
  rkglCameraSetViewvolumeXYPerspective( &cam, 1.5 );
  zAssert( rkglCameraSetViewvolumeXYPerspective,
    check_viewvolume_xy( &cam, -3, 3, -2, 2 ) && cam._viewvolume_f == glFrustum );

  /* vertical field of view has to be consistent with rkglCameraSetViewvolumeXYPerspective() */
  rkglCameraSetViewvolumeZ( &cam, 2, 100 );
  rkglCameraSetViewvolumeFrustumXY( &cam, -3, 3, -2, 2 );
  zAssert( rkglCameraSetViewvolumeFrustumXY,
    check_viewvolume_xy( &cam, -3, 3, -2, 2 ) && zIsTol( cam.fovy - 90, TOL ) && cam._viewvolume_f == glFrustum );
}

void assert_viewframe(void)
{
  rkglCamera cam;
  zVec3D v, eye;

  memset( &cam, 0, sizeof(rkglCamera) );
  rkglCameraLookAt( &cam, 5, 3, 2, 1, 1, 0, 0, 0, 1 );
  zVec3DCreate( &v, 4, 2, 2 );
  zVec3DNormalizeDRC( &v, 0 );
  zVec3DCreate( &eye, 5, 3, 2 );
  zAssert( rkglCameraLookAt,
    zVec3DEqual( zFrame3DPos(&cam.viewframe), &eye ) &&
    zVec3DEqual( zMat3DVec(zFrame3DAtt(&cam.viewframe),zX), &v ) );
}

bool check_identity16(const GLdouble m[16])
{
  int i;

  for( i=0; i<16; i++ )
    if( m[i] != ( i % 5 == 0 ? 1 : 0 ) ) return false;
  return true;
}

void assert_init(void)
{
  rkglCamera cam;
  double y;

  memset( &cam, 0xff, sizeof(rkglCamera) );
  rkglCameraInit( &cam );
  y = RKGL_DEFAULT_VV_NEAR * tan( 0.5 * zDeg2Rad( RKGL_DEFAULT_VV_FOVY ) );
  zAssert( rkglCameraInit,
    cam.background[0] == 0 && cam.background[1] == 0 && cam.background[2] == 0 && cam.background[3] == 1 &&
    cam.viewport[0] == 0 && cam.viewport[1] == 0 && cam.viewport[2] == 0 && cam.viewport[3] == 0 &&
    cam.fovy == RKGL_DEFAULT_VV_FOVY && cam.znear == RKGL_DEFAULT_VV_NEAR && cam.zfar == RKGL_DEFAULT_VV_FAR &&
    check_viewvolume_xy( &cam, -y, y, -y, y ) && cam._viewvolume_f == glFrustum &&
    check_identity16( cam._viewvolume ) &&
    zFrame3DEqual( &cam.viewframe, ZFRAME3DIDENT ) && cam.platform == NULL && cam._depthbuffer == NULL );
  /* free internal depth buffer */
  cam.viewport[2] = 4; cam.viewport[3] = 3;
  rkglCameraAllocInternalDepthBuffer( &cam );
  rkglCameraFreeInternalDepthBuffer( &cam );
  zAssert( rkglCameraFreeInternalDepthBuffer, cam._depthbuffer == NULL );
  rkglCameraFreeInternalDepthBuffer( &cam ); /* double free should not occur */
  rkglCameraDestroy( &cam );
}

void assert_copy(void)
{
  rkglCamera src, dest;

  rkglCameraInit( &src );
  rkglCameraInit( &dest );
  rkglCameraSetBackground( &src, 0.1, 0.2, 0.3 );
  src.viewport[2] = 640; src.viewport[3] = 480;
  rkglCameraSetViewvolumeZ( &src, 2, 50 );
  rkglCameraSetViewvolumeOrthoXY( &src, -3, 2, -1, 4 );
  src._viewvolume[3] = 7;
  rkglCameraLookAt( &src, 5, 3, 2, 1, 1, 0, 0, 0, 1 );
  rkglCameraCopy( &src, &dest );
  zAssert( rkglCameraCopy,
    memcmp( src.background, dest.background, sizeof(src.background) ) == 0 &&
    memcmp( src.viewport, dest.viewport, sizeof(src.viewport) ) == 0 &&
    check_viewvolume_xy( &dest, -3, 2, -1, 4 ) && dest.fovy == 0 &&
    dest.znear == 2 && dest.zfar == 50 && dest._viewvolume_f == glOrtho &&
    memcmp( src._viewvolume, dest._viewvolume, sizeof(src._viewvolume) ) == 0 &&
    zFrame3DEqual( &src.viewframe, &dest.viewframe ) );
}

bool frame_is_tol(const zFrame3D *f1, const zFrame3D *f2, double tol)
{
  zVec3D dp;
  zMat3D dr;

  zVec3DSub( zFrame3DPos(f1), zFrame3DPos(f2), &dp );
  zMat3DSub( zFrame3DAtt(f1), zFrame3DAtt(f2), &dr );
  return zVec3DIsTol( &dp, tol ) && zMat3DIsTol( &dr, tol );
}

void write_file(const char *filename, const char *str)
{
  FILE *fp;

  fp = fopen( filename, "w" );
  fputs( str, fp );
  fclose( fp );
}

void assert_ztk(void)
{
  rkglCameraArray ca, ca2;
  rkglCamera *cam, *cam2;
  double y;
  bool result;

  /* read */
  write_file( CAMERA_FILE,
    "[roki-gl::camera]\nbackground: 0.5, 0.25, 0.125\nviewport: 0, 0, 640, 480\n"
    "fovy: 90\nnear: 2\nfar: 100\npos: ( 15, 0, 3 )\n"
    "[roki-gl::camera]\nfar: 50\n" );
  zArrayInit( &ca );
  result = rkglCameraArrayReadZTK( &ca, CAMERA_FILE ) && zArraySize(&ca) == 2;
  cam = zArrayElemNC(&ca,0);
  zAssert( rkglCameraArrayReadZTK,
    result &&
    cam->background[0] == 0.5 && cam->background[1] == 0.25 && cam->background[2] == 0.125 &&
    cam->viewport[0] == 0 && cam->viewport[1] == 0 && cam->viewport[2] == 640 && cam->viewport[3] == 480 &&
    cam->fovy == 90 && cam->znear == 2 && cam->zfar == 100 &&
    check_viewvolume_xy( cam, -2*640.0/480, 2*640.0/480, -2, 2 ) && cam->_viewvolume_f == glFrustum &&
    zFrame3DPos(&cam->viewframe)->c.x == 15 && zFrame3DPos(&cam->viewframe)->c.z == 3 );
  /* default values */
  cam = zArrayElemNC(&ca,1);
  y = RKGL_DEFAULT_VV_NEAR * tan( 0.5 * zDeg2Rad( RKGL_DEFAULT_VV_FOVY ) );
  zAssert( rkglCameraArrayReadZTK (default values),
    cam->viewport[2] == 0 && cam->viewport[3] == 0 &&
    cam->fovy == RKGL_DEFAULT_VV_FOVY && cam->znear == RKGL_DEFAULT_VV_NEAR && cam->zfar == 50 &&
    check_viewvolume_xy( cam, -y, y, -y, y ) && zFrame3DEqual( &cam->viewframe, ZFRAME3DIDENT ) );
  /* write and read */
  cam = zArrayElemNC(&ca,0);
  rkglCameraLookAt( cam, 5, 3, 2, 1, 1, 0, 0, 0, 1 );
  rkglCameraArrayWriteZTK( &ca, CAMERA_FILE );
  zArrayInit( &ca2 );
  result = rkglCameraArrayReadZTK( &ca2, CAMERA_FILE ) && zArraySize(&ca2) == 2;
  cam2 = zArrayElemNC(&ca2,0);
  zAssert( rkglCameraArrayWriteZTK + rkglCameraArrayReadZTK,
    result &&
    memcmp( cam->background, cam2->background, sizeof(cam->background) ) == 0 &&
    memcmp( cam->viewport, cam2->viewport, sizeof(cam->viewport) ) == 0 &&
    cam2->fovy == 90 && cam2->znear == 2 && cam2->zfar == 100 &&
    check_viewvolume_xy( cam2, cam->left, cam->right, cam->bottom, cam->top ) &&
    frame_is_tol( &cam->viewframe, &cam2->viewframe, 1.0e-8 ) && /* printed in 10 digits */
    zArrayElemNC(&ca2,1)->zfar == 50 );
  remove( CAMERA_FILE );
  zArrayFree( &ca );
  zArrayFree( &ca2 );
}

int main(void)
{
  assert_init();
  assert_copy();
  assert_ztk();
  assert_viewframe();
  assert_viewvolume();
  return EXIT_SUCCESS;
}
