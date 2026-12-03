/* a planar mirror moving in a scene.
 * the mirror is a planar polyhedron attached to a moving frame. its plane is computed from
 * the polyhedron in the local frame once, and is transformed to the world frame every time
 * the frame moves.
 */
#include <roki_gl/roki_glut.h>

rkglCamera cam;
rkglLight light;

/* moving mirror */
rkglMirror mirror;
zPH3D mirror_ph;
zVec3D mirror_point_local, mirror_norm_local;
zFrame3D mirror_frame;
int mirror_id, mirror_back_id;

/* other objects */
int floor_id, sphere_id, box_id, cyl_id;

double theta = 0;
bool paused = false;

#define MIRROR_MODE_NUM 2
struct{
  const char *name;
  double reflectivity;
  double roughness;
} mirror_mode[] = {
  { "mirror", 0.9, 0.0 },
  { "tarnished mirror", 0.6, 0.1 },
};
int mode = 0;

/* plane of a planar polyhedron, which faces toward the normal vector of the first face */
#define PLANE_TOL ( 1.0e-6 )
bool ph_plane(zPH3D *ph, zVec3D *point, zVec3D *norm)
{
  zVec3D d;
  int i;

  if( zPH3DFaceNum(ph) == 0 ){
    ZRUNWARN( "no face in a polyhedron" );
    return false;
  }
  zVec3DCopy( zTri3DNorm(zPH3DFace(ph,0)), norm );
  zVec3DCopy( zTri3DVert(zPH3DFace(ph,0),0), point );
  for( i=0; i<zPH3DVertNum(ph); i++ ){
    zVec3DSub( zPH3DVert(ph,i), point, &d );
    if( !zIsTol( zVec3DInnerProd( &d, norm ), PLANE_TOL ) ){
      ZRUNWARN( "a polyhedron is not planar" );
      return false;
    }
  }
  return true;
}

/* update the mirror plane in the world frame */
void update_mirror_plane(void)
{
  zVec3D point, norm;

  zXform3D( &mirror_frame, &mirror_point_local, &point );
  zMulMat3DVec3D( zFrame3DAtt(&mirror_frame), &mirror_norm_local, &norm );
  rkglMirrorSetPlane( &mirror, &point, &norm );
}

/* motion of the mirror: swing about the vertical axis and nod */
void move_mirror(void)
{
  zFrame3DFromPosZYX( &mirror_frame, -4, 0, 2,
    zDeg2Rad(40) * sin(theta), zDeg2Rad(20) * sin(2*theta), 0 );
}

void init_mirror(void)
{
  zVec3D v[4], c;
  zBox3D box;
  zOpticalInfo oi;

  /* a rectangular plate on the yz-plane facing toward the x-axis */
  zVec3DCreate( &v[0], 0,-1.5,-1.25 );
  zVec3DCreate( &v[1], 0, 1.5,-1.25 );
  zVec3DCreate( &v[2], 0, 1.5, 1.25 );
  zVec3DCreate( &v[3], 0,-1.5, 1.25 );
  if( !zPH3DAlloc( &mirror_ph, 4, 2 ) ) exit( EXIT_FAILURE );
  zVec3DCopy( &v[0], zPH3DVert(&mirror_ph,0) );
  zVec3DCopy( &v[1], zPH3DVert(&mirror_ph,1) );
  zVec3DCopy( &v[2], zPH3DVert(&mirror_ph,2) );
  zVec3DCopy( &v[3], zPH3DVert(&mirror_ph,3) );
  zTri3DCreate( zPH3DFace(&mirror_ph,0), zPH3DVert(&mirror_ph,0), zPH3DVert(&mirror_ph,1), zPH3DVert(&mirror_ph,2) );
  zTri3DCreate( zPH3DFace(&mirror_ph,1), zPH3DVert(&mirror_ph,0), zPH3DVert(&mirror_ph,2), zPH3DVert(&mirror_ph,3) );
  if( !ph_plane( &mirror_ph, &mirror_point_local, &mirror_norm_local ) ) exit( EXIT_FAILURE );

  zOpticalInfoCreateSimple( &oi, 0.7, 0.7, 0.7, NULL );
  mirror_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglPH( &mirror_ph, RKGL_FACE );
  glEndList();

  /* back board behind the plate, which is a part of the scene */
  zVec3DCreate( &c, -0.04, 0, 0 );
  zBox3DCreateAlign( &box, &c, 0.06, 3.2, 2.7 );
  zOpticalInfoCreateSimple( &oi, 0.4, 0.25, 0.1, NULL );
  mirror_back_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglBox( &box, RKGL_FACE );
  glEndList();

  if( !rkglMirrorCreate( &mirror, 0, 0 ) ) exit( EXIT_FAILURE );
  move_mirror();
  update_mirror_plane();
}

void init_objects(void)
{
  zVec3D c1, c2, pc0, pc1, pc2;
  zOpticalInfo oi, oi2;
  zSphere3D sphere;
  zBox3D box;
  zCyl3D cyl;

  zOpticalInfoCreateSimple( &oi,  0.6, 0.6, 0.6, NULL );
  zOpticalInfoCreateSimple( &oi2, 0.1, 0.1, 0.1, NULL );
  zVec3DCreate( &pc0, -10, -10, 0 );
  zVec3DCreate( &pc1,  10, -10, 0 );
  zVec3DCreate( &pc2, -10,  10, 0 );
  floor_id = rkglBeginList();
  rkglCheckerBoard( &pc0, &pc1, &pc2, 10, 10, &oi, &oi2 );
  glEndList();

  zVec3DCreate( &c1, 0, -2.5, 1.0 );
  zSphere3DCreate( &sphere, &c1, 1.0, 32 );
  zOpticalInfoCreateSimple( &oi, 0.8, 0.1, 0.1, NULL );
  sphere_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  glEndList();

  zVec3DCreate( &c1, 0, 2.5, 1.0 );
  zBox3DCreateAlign( &box, &c1, 1.5, 1.5, 2.0 );
  zOpticalInfoCreateSimple( &oi, 0.1, 0.6, 0.9, NULL );
  box_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglBox( &box, RKGL_FACE );
  glEndList();

  zVec3DCreate( &c1, 3, -3, 0 );
  zVec3DCreate( &c2, 3, -3, 3.0 );
  zCyl3DCreate( &cyl, &c1, &c2, 0.5, 32 );
  zOpticalInfoCreateSimple( &oi, 0.9, 0.8, 0.2, NULL );
  cyl_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglCyl( &cyl, RKGL_FACE );
  glEndList();
}

/* everything except the mirror surface */
void scene(void)
{
  glCallList( floor_id );
  glCallList( sphere_id );
  glCallList( box_id );
  glCallList( cyl_id );
  glPushMatrix();
  rkglXform( &mirror_frame );
  glCallList( mirror_back_id );
  glPopMatrix();
}

/* surface of the mirror */
void surface(void)
{
  glPushMatrix();
  rkglXform( &mirror_frame );
  glCallList( mirror_id );
  glPopMatrix();
}

void display(void)
{
  if( !paused ){
    theta += zDeg2Rad(0.5);
    move_mirror();
    update_mirror_plane();
  }
  rkglMirrorDrawGLSL( &mirror, &cam, &light, scene, surface );
  glutSwapBuffers();
}

void set_mode(void)
{
  rkglMirrorSetReflectivity( &mirror, mirror_mode[mode].reflectivity, mirror_mode[mode].reflectivity, mirror_mode[mode].reflectivity );
  rkglMirrorSetRoughness( &mirror, mirror_mode[mode].roughness );
  eprintf( "%s (reflectivity=%g, roughness=%g)\n", mirror_mode[mode].name, mirror.reflectivity.r, mirror.roughness );
}

void keyboard(unsigned char key, int x, int y)
{
  switch( key ){
  case 'm':
    if( ++mode >= MIRROR_MODE_NUM ) mode = 0;
    set_mode();
    break;
  case ' ':
    paused = !paused;
    break;
  case 'q': case 'Q': case '\033':
    rkglMirrorDestroy( &mirror );
    zPH3DDestroy( &mirror_ph );
    exit( EXIT_SUCCESS );
  default: ;
  }
}

void init(void)
{
  rkglCameraInit( &cam );
  rkglCameraSetBackground( &cam, 0.6, 0.8, 1.0 );
  rkglCameraLookAt( &cam, 12, 4, 5, 0, 0, 1, 0, 0, 1 );
  rkglCameraSetViewvolumeZFovy( &cam, 1, 100, 40.0 );
  rkglSetDefaultCamera( &cam );

  glEnable( GL_LIGHTING );
  rkglLightCreate( &light, 0.4, 0.4, 0.4, 0.8, 0.8, 0.8, 0.0, 0.0, 0.0, NULL );
  rkglLightMove( &light, 5, 3, 10 );

  init_objects();
  init_mirror();
  set_mode();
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
