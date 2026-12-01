/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_camera - camera work.
 */

#include <roki_gl/rkgl_camera.h>

/* viewport */

/* set viewport of a camera, and load it to the current render. */
void rkglCameraAdjustViewport(rkglCamera *camera, GLint x, GLint y, GLsizei w, GLsizei h)
{
  rkglCameraSetViewport( camera, x, y, w, h );
  rkglCameraLoadViewport( camera );
}

/* load viewport of a camera to the current render. */
void rkglCameraLoadViewport(rkglCamera *camera)
{
  glViewport( camera->viewport[0], camera->viewport[1], camera->viewport[2], camera->viewport[3] );
  glScissor( camera->viewport[0], camera->viewport[1], camera->viewport[2], camera->viewport[3] );
  glClearColor( camera->background[0], camera->background[1], camera->background[2], camera->background[3] );
}

/* get and store the current viewport to a camera. */
void rkglCameraGetViewport(rkglCamera *camera)
{
  glGetIntegerv( GL_VIEWPORT, camera->viewport );
}

/* read RGB buffer of the current viewport of a camera. */
ubyte *rkglCameraReadRGBBuffer(rkglCamera *camera, ubyte *buf)
{
  rkglReadBuffer( GL_RGB, camera->viewport[0], camera->viewport[1], camera->viewport[2], camera->viewport[3], buf );
  return buf;
}

/* read depth buffer of the current viewport of a camera. */
ubyte *rkglCameraReadDepthBuffer(rkglCamera *camera, ubyte *buf)
{
  rkglReadBuffer( GL_DEPTH_COMPONENT, camera->viewport[0], camera->viewport[1], camera->viewport[2], camera->viewport[3], buf );
  return buf;
}

/* allocate internal depth buffer for the current viewport of a camera. */
bool rkglCameraAllocInternalDepthBuffer(rkglCamera *camera)
{
  if( camera->_depthbuffer ) free( camera->_depthbuffer );
  if( !( camera->_depthbuffer = zAlloc( ubyte, rkglCameraViewportSize(camera) )) ){
    ZALLOCERROR();
    return false;
  }
  return true;
}

/* free internal depth buffer for viewport of a camera. */
void rkglCameraFreeInternalDepthBuffer(rkglCamera *camera)
{
  zFree( camera->_depthbuffer );
}

/* read internal depth buffer of the current viewport of a camera. */
ubyte *rkglCameraReadInternalDepthBuffer(rkglCamera *camera)
{
  if( !camera->_depthbuffer )
    if( !rkglCameraAllocInternalDepthBuffer( camera ) ) return NULL;
  return rkglCameraReadDepthBuffer( camera, camera->_depthbuffer );
}

/* view volume */

/* reset viewvolume of the current render. */
void rkglResetViewvolume(void)
{
  glMatrixMode( GL_PROJECTION );
  glLoadIdentity();
}

/* load viewvolume of a camera to the current render. */
void rkglCameraLoadViewvolume(rkglCamera *camera)
{
  glMatrixMode( GL_PROJECTION );
  glLoadMatrixd( camera->_viewvolume );
}

/* get and store the current viewvolume to a camera. */
void rkglCameraGetViewvolume(rkglCamera *camera)
{
  glGetDoublev( GL_PROJECTION_MATRIX, camera->_viewvolume );
}

/* copy viewvolume of a camera to another. */
void rkglCameraCopyViewvolume(rkglCamera *src, rkglCamera *dest)
{
  rkglCameraSetViewvolumeXY( dest, src->left, src->right, src->bottom, src->top );
  dest->fovy = src->fovy;
  dest->znear = src->znear;
  dest->zfar = src->zfar;
  dest->_viewvolume_f = src->_viewvolume_f;
  memcpy( dest->_viewvolume, src->_viewvolume, sizeof(GLdouble)*16 );
}

/* put viewvolume of a camera. */
void rkglCameraPutViewvolume(rkglCamera *camera)
{
  rkglResetViewvolume();
  camera->_viewvolume_f( camera->left, camera->right, camera->bottom, camera->top, camera->znear, camera->zfar );
  rkglCameraGetViewvolume( camera );
}

/* set viewvolume of a camera centering a specified point. */
void rkglCameraSetViewvolumeXYCenter(rkglCamera *camera, GLdouble x, GLdouble y)
{
  rkglCameraSetViewvolumeXY( camera, -x, x, -y, y );
}

/* compute corner coordinates of viewplane of a camera that fit to width of the current viewport. */
static void _rkglCameraSetViewvolumeXYCenterToFitWidth(rkglCamera *camera, double width)
{
  double x, y;
  y = ( x = 0.5 * width ) / rkglCameraViewportAspectRatio(camera);
  rkglCameraSetViewvolumeXYCenter( camera, x, y );
}

/* compute corner coordinates of viewplane of a camera that fit to height of the current viewport. */
static void _rkglCameraSetViewvolumeXYToFitHeight(rkglCamera *camera, double height)
{
  double x, y;

  x = ( y = 0.5 * height ) * rkglCameraViewportAspectRatio(camera);
  rkglCameraSetViewvolumeXYCenter( camera, x, y );
}

/* compute corner coordinates of viewplane of a camera by scaling its width to that of viewport. */
void rkglCameraSetViewvolumeXYToScaleWidth(rkglCamera *camera, double scale)
{
  _rkglCameraSetViewvolumeXYCenterToFitWidth( camera, rkglCameraViewportWidth(camera) * scale );
}

/* compute corner coordinates of viewplane of a camera by scaling its height to that of viewport. */
void rkglCameraSetViewvolumeXYToScaleHeight(rkglCamera *camera, double scale)
{
  _rkglCameraSetViewvolumeXYToFitHeight( camera, rkglCameraViewportHeight(camera) * scale );
}

/* set viewvolume of a camera that produces a parallel projection. */
void rkglCameraSetViewvolumeOrthoXY(rkglCamera *camera, GLdouble left, GLdouble right, GLdouble bottom, GLdouble top)
{
  rkglCameraSetViewvolumeFovy( camera, 0 );
  rkglCameraSetViewvolumeXY( camera, left, right, bottom, top );
  rkglCameraSetOrtho( camera );
}

/* set viewvolume of a camera that produces a perspective projection. */
void rkglCameraSetViewvolumeFrustumXY(rkglCamera *camera, GLdouble left, GLdouble right, GLdouble bottom, GLdouble top)
{
  rkglCameraSetViewvolumeFovy( camera, zRad2Deg( 2 * atan2( fabs( 0.5 * ( top - bottom ) ), camera->znear ) ) );
  rkglCameraSetViewvolumeXY( camera, left, right, bottom, top );
  rkglCameraSetFrustum( camera );
}

/* set viewvolume of a camera that produces perspective projection from field of view and aspect ratio. */
void rkglCameraSetViewvolumeXYPerspective(rkglCamera *camera, GLdouble aspect)
{
  double x, y;

  x = ( y = camera->znear * tan( 0.5 * zDeg2Rad( camera->fovy ) ) ) * aspect;
  rkglCameraSetViewvolumeXYCenter( camera, x, y );
  rkglCameraSetFrustum( camera );
}

/* camera angle */

/* set viewframe of a camera. */
void rkglResetViewframe(void)
{
  glMatrixMode( GL_MODELVIEW );
  glLoadIdentity();
}

/* get and store viewframe matrix of the current render to an array of values. */
void rkglGetViewframe(double viewframe[16])
{
  glGetDoublev( GL_MODELVIEW_MATRIX, viewframe );
}

/* put a camera on the current render. */
void rkglCameraPut(rkglCamera *camera)
{
  GLdouble alignframe[] = {
    0, 0, 1, 0,
    1, 0, 0, 0,
    0, 1, 0, 0,
    0, 0, 0, 1,
  };
  glMatrixMode( GL_MODELVIEW );
  glLoadMatrixd( alignframe );
  rkglXformInv( &camera->viewframe );
  if( camera->platform )
    rkglXformInv( camera->platform );
}

/* set viewframe of a camera. */
void rkglCameraSetViewframe(rkglCamera *camera, double x, double y, double z, double pan, double tilt, double roll)
{
  zFrame3DFromPosZYX( &camera->viewframe, x, y, z, zDeg2Rad(pan), zDeg2Rad(tilt), zDeg2Rad(roll) );
}

/* translate viewframe of a camera. */
void rkglCameraTranslate(rkglCamera *camera, double x, double y, double z)
{
  zFrame3DTranslateView( &camera->viewframe, x, y, z );
}

/* rotate viewframe of a camera. */
void rkglCameraRotate(rkglCamera *camera, double angle, double x, double y, double z)
{
  zFrame3DRotateView( &camera->viewframe, zDeg2Rad(angle), x, y, z );
}

/* locate viewframe of a camera as to look at a specified point from another. */
void rkglCameraLookAt(rkglCamera *camera, double eyex, double eyey, double eyez, double centerx, double centery, double centerz, double upx, double upy, double upz)
{
  zFrame3DLookAtView( &camera->viewframe, eyex, eyey, eyez, centerx, centery, centerz, upx, upy, upz );
}

/* rotate viewframe of a camera as to look at a specified point at a spcified distance. */
void rkglCameraGazeAndRotate(rkglCamera *camera, double centerx, double centery, double centerz, double distance, double pan, double tilt, double roll)
{
  zFrame3DGazeAndRotateView( &camera->viewframe, centerx, centery, centerz, distance, zDeg2Rad(pan), zDeg2Rad(tilt), zDeg2Rad(roll) );
}

/* camera */

/* initialize a camera. */
rkglCamera *rkglCameraInit(rkglCamera *camera)
{
  int i;

  rkglCameraSetBackground( camera, 0, 0, 0 );
  rkglCameraSetViewport( camera, 0, 0, 0, 0 );
  rkglCameraSetViewvolumeZFovy( camera, RKGL_DEFAULT_VV_NEAR, RKGL_DEFAULT_VV_FAR, RKGL_DEFAULT_VV_FOVY );
  rkglCameraSetViewvolumeXYPerspective( camera, 1.0 );
  zFrame3DIdent( &camera->viewframe );
  for( i=0; i<16; i++ ) camera->_viewvolume[i] = i % 5 == 0 ? 1 : 0; /* identity */
  rkglCameraSetPlatform( camera, NULL );
  camera->_depthbuffer = NULL;
  return camera;
}

/* destroy a camera. */
void rkglCameraDestroy(rkglCamera *camera)
{
  rkglCameraFreeInternalDepthBuffer( camera );
  rkglCameraInit( camera );
}

/* copy properties of a camera to anotoher. */
rkglCamera *rkglCameraCopy(rkglCamera *src, rkglCamera *dest)
{
  if( !src )
    if( !( src = rkgl_default_camera ) ){
      ZRUNERROR( "default camera not assigned" );
      return NULL;
    }
  rkglCameraCopyBackground( src, dest );
  rkglCameraCopyViewport( src, dest );
  rkglCameraCopyViewframe( src, dest );
  rkglCameraCopyViewvolume( src, dest );
  return dest;
}

/* default camera */

rkglCamera *rkgl_default_camera;

/* parse ZTK format */

static void *_rkglCameraBackgroundFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double r, g, b;
  r = ZTKDouble(ztk);
  g = ZTKDouble(ztk);
  b = ZTKDouble(ztk);
  rkglCameraSetBackground( (rkglCamera*)obj, r, g, b );
  return obj;
}
static void *_rkglCameraViewportFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double x, y, w, h;
  x = ZTKDouble(ztk);
  y = ZTKDouble(ztk);
  w = ZTKDouble(ztk);
  h = ZTKDouble(ztk);
  rkglCameraSetViewport( (rkglCamera*)obj, x, y, w, h );
  return obj;
}

static void *_rkglCameraFovyFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  ((rkglCamera*)obj)->fovy = ZTKDouble(ztk);
  return obj;
}
static void *_rkglCameraNearFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  ((rkglCamera*)obj)->znear = ZTKDouble(ztk);
  return obj;
}
static void *_rkglCameraFarFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  ((rkglCamera*)obj)->zfar = ZTKDouble(ztk);
  return obj;
}

static void *_rkglCameraPosFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  zVec3DFromZTK( zFrame3DPos(&((rkglCamera*)obj)->viewframe), ztk );
  return obj;
}
static void *_rkglCameraAttFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  zMat3DFromZTK( zFrame3DAtt(&((rkglCamera*)obj)->viewframe), ztk );
  return obj;
}
static void *_rkglCameraRotFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  zVec3D aa;
  zAAFromZTK( &aa, ztk );
  zMat3DRotDRC( zFrame3DAtt(&((rkglCamera*)obj)->viewframe), &aa );
  return obj;
}
static void *_rkglCameraFrameFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  zFrame3DFromZTK( &((rkglCamera*)obj)->viewframe, ztk );
  return obj;
}

static bool _rkglCameraBackgroundFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g, %g, %g\n", ((rkglCamera*)obj)->background[0], ((rkglCamera*)obj)->background[1], ((rkglCamera*)obj)->background[2] );
  return true;
}
static bool _rkglCameraViewportFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%d, %d, %d, %d\n", ((rkglCamera*)obj)->viewport[0], ((rkglCamera*)obj)->viewport[1], ((rkglCamera*)obj)->viewport[2], ((rkglCamera*)obj)->viewport[3] );
  return true;
}

static bool _rkglCameraFovyFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g\n", ((rkglCamera*)obj)->fovy );
  return true;
}
static bool _rkglCameraNearFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g\n", ((rkglCamera*)obj)->znear );
  return true;
}
static bool _rkglCameraFarFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g\n", ((rkglCamera*)obj)->zfar );
  return true;
}

static bool _rkglCameraFrameFPrint(FILE *fp, int i, const void *obj){
  zFrame3DFPrint( fp, &((rkglCamera*)obj)->viewframe );
  return true;
}

static const ZTKPrp __ztk_prp_camera[] = {
  { ZTK_KEY_ROKIGL_CAMERA_BACKGROUND, 1, _rkglCameraBackgroundFromZTK, _rkglCameraBackgroundFPrint },
  { ZTK_KEY_ROKIGL_CAMERA_VIEWPORT,   1, _rkglCameraViewportFromZTK, _rkglCameraViewportFPrint },
};

static const ZTKPrp __ztk_prp_camera_viewvolume[] = {
  { ZTK_KEY_ROKIGL_CAMERA_FOVY, 1, _rkglCameraFovyFromZTK, _rkglCameraFovyFPrint },
  { ZTK_KEY_ROKIGL_CAMERA_NEAR, 1, _rkglCameraNearFromZTK, _rkglCameraNearFPrint },
  { ZTK_KEY_ROKIGL_CAMERA_FAR,  1, _rkglCameraFarFromZTK, _rkglCameraFarFPrint },
};

static const ZTKPrp __ztk_prp_camera_viewframe[] = {
  { ZTK_KEY_ROKIGL_CAMERA_POS,   1, _rkglCameraPosFromZTK, NULL },
  { ZTK_KEY_ROKIGL_CAMERA_ATT,   1, _rkglCameraAttFromZTK, NULL },
  { ZTK_KEY_ROKIGL_CAMERA_ROT,  -1, _rkglCameraRotFromZTK, NULL },
  { ZTK_KEY_ROKIGL_CAMERA_FRAME, 1, _rkglCameraFrameFromZTK, _rkglCameraFrameFPrint },
};

/* read a camera from a ZTK format processor. */
rkglCamera *rkglCameraFromZTK(rkglCamera *camera, ZTK *ztk)
{
  rkglCameraInit( camera );
  if( !_ZTKEvalKey( camera, NULL, ztk, __ztk_prp_camera_viewvolume ) ) return NULL;
  if( !_ZTKEvalKey( camera, NULL, ztk, __ztk_prp_camera_viewframe ) ) return NULL;
  if( !_ZTKEvalKey( camera, NULL, ztk, __ztk_prp_camera ) ) return NULL;
  /* viewplane fit to the aspect ratio of the viewport */
  rkglCameraSetViewvolumeXYPerspective( camera,
    camera->viewport[2] > 0 && camera->viewport[3] > 0 ? rkglCameraViewportAspectRatio(camera) : 1.0 );
  return camera;
}

/* print out a camera to a file. */
void rkglCameraFPrintZTK(FILE *fp, const rkglCamera *camera)
{
  if( !camera ) return;
  _ZTKPrpKeyFPrint( fp, camera, __ztk_prp_camera );
  _ZTKPrpKeyFPrint( fp, camera, __ztk_prp_camera_viewvolume );
  _ZTKPrpKeyFPrint( fp, camera, __ztk_prp_camera_viewframe );
  fprintf( fp, "\n" );
}

/* camera array */

/* allocate an array of cameras. */
bool rkglCameraArrayAlloc(rkglCameraArray *cameraarray, int num)
{
  zArrayAlloc( cameraarray, rkglCamera, num );
  return zArraySize(cameraarray) != 0 ? true : false;
}

static void *_rkglCameraArrayCameraFromZTK(void *obj, int i, void *arg, ZTK *ztk)
{
  return rkglCameraFromZTK( zArrayElemNC((rkglCameraArray*)obj,i), ztk );
}

static bool _rkglCameraArrayCameraFPrintZTK(FILE *fp, int i, const void *obj)
{
  rkglCameraFPrintZTK( fp, zArrayElemNC((rkglCameraArray*)obj,i) );
  return true;
}

static const ZTKPrp __ztk_prp_cameraarray[] = {
  { ZTK_TAG_ROKIGL_CAMERA, -1, _rkglCameraArrayCameraFromZTK, _rkglCameraArrayCameraFPrintZTK },
};

/* read properties of cameras from a ZTK format processor. */
bool rkglCameraArrayFromZTK(rkglCameraArray *cameraarray, ZTK *ztk)
{
  int num;

  if( ( num = ZTKCountTag( ztk, ZTK_TAG_ROKIGL_CAMERA ) ) == 0 ) return true;
  if( !rkglCameraArrayAlloc( cameraarray, num ) ) return false;
  _ZTKEvalTag( cameraarray, NULL, ztk, __ztk_prp_cameraarray );
  return true;
}

/* print properties of cameras out to a file. */
void rkglCameraArrayFPrintZTK(FILE *fp, const rkglCameraArray *cameraarray)
{
  ZTKPrp *prp;
  size_t prpnum;

  prpnum = _ZTKPrpNum( __ztk_prp_cameraarray );
  if( !( prp = ZTKPrpDup( __ztk_prp_cameraarray, prpnum ) ) ){
    ZALLOCERROR();
    return;
  }
  ZTKPrpSetNum( prp, prpnum, ZTK_TAG_ROKIGL_CAMERA, zArraySize(cameraarray) );
  ZTKPrpTagFPrint( fp, cameraarray, prp, prpnum );
  free( prp );
}

/* read multiple cameras from a ZTK format file. */
rkglCameraArray *rkglCameraArrayReadZTK(rkglCameraArray *cameraarray, const char filename[])
{
  ZTK ztk;

  ZTKInit( &ztk );
  ZTKParse( &ztk, filename );
  if( !rkglCameraArrayFromZTK( cameraarray, &ztk ) ) cameraarray = NULL;
  ZTKDestroy( &ztk );
  return cameraarray;
}

/* write multiple cameras to a ZTK format file. */
bool rkglCameraArrayWriteZTK(const rkglCameraArray *cameraarray, const char filename[])
{
  FILE *fp;

  if( !( fp = zOpenZTKFile( filename, "w" ) ) ){
    ZOPENERROR( filename );
    return false;
  }
  rkglCameraArrayFPrintZTK( fp, cameraarray );
  fclose( fp );
  return true;
}
