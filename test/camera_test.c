#include <roki_gl/roki_gl.h>

#define TOL ( 1.0e-10 )

/* only functions that do not call GL are tested. */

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

int main(void)
{
  assert_viewframe();
  assert_viewvolume();
  return EXIT_SUCCESS;
}
