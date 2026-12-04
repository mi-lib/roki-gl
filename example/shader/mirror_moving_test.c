/* a planar mirror moving in a scene.
 * the mirror is a reflective planar polyhedron attached to a moving frame, which is registered
 * in the array of mirrors. its plane is computed from the polyhedron in the local frame once,
 * and is transformed to the world frame every time the reflected image is drawn.
 */
#include <roki_gl/roki_glut.h>

rkglCamera cam;
rkglLight light;

/* moving mirror */
zShape3D mirror_shape;
zOpticalInfo mirror_oi;
zFrame3D mirror_frame;
int mirror_back_id;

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

/* motion of the mirror: swing about the vertical axis and nod */
void move_mirror(void)
{
  zFrame3DFromPosZYX( &mirror_frame, -4, 0, 2,
    zDeg2Rad(40) * sin(theta), zDeg2Rad(20) * sin(2*theta), 0 );
}

void init_mirror(void)
{
  zPH3D *ph;
  zVec3D c;
  zBox3D box;
  zOpticalInfo oi;

  /* a rectangular plate on the yz-plane facing toward the x-axis */
  zShape3DInit( &mirror_shape );
  if( !zShape3DQueryAssign( &mirror_shape, "polyhedron" ) ||
      !zPH3DAlloc( ( ph = zShape3DPH(&mirror_shape) ), 4, 2 ) ) exit( EXIT_FAILURE );
  zVec3DCreate( zPH3DVert(ph,0), 0,-1.5,-1.25 );
  zVec3DCreate( zPH3DVert(ph,1), 0, 1.5,-1.25 );
  zVec3DCreate( zPH3DVert(ph,2), 0, 1.5, 1.25 );
  zVec3DCreate( zPH3DVert(ph,3), 0,-1.5, 1.25 );
  zTri3DCreate( zPH3DFace(ph,0), zPH3DVert(ph,0), zPH3DVert(ph,1), zPH3DVert(ph,2) );
  zTri3DCreate( zPH3DFace(ph,1), zPH3DVert(ph,0), zPH3DVert(ph,2), zPH3DVert(ph,3) );
  /* the reflectivity makes the plate a mirror */
  zOpticalInfoCreateSimple( &mirror_oi, 0.7, 0.7, 0.7, NULL );
  zOpticalInfoSetReflectivity( &mirror_oi, mirror_mode[mode].reflectivity, mirror_mode[mode].reflectivity, mirror_mode[mode].reflectivity );
  zOpticalInfoSetRoughness( &mirror_oi, mirror_mode[mode].roughness );
  zShape3DSetOptic( &mirror_shape, &mirror_oi );

  /* back board behind the plate, which is a part of the scene */
  zVec3DCreate( &c, -0.04, 0, 0 );
  zBox3DCreateAlign( &box, &c, 0.06, 3.2, 2.7 );
  zOpticalInfoCreateSimple( &oi, 0.4, 0.25, 0.1, NULL );
  mirror_back_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglBox( &box, RKGL_FACE );
  glEndList();

  move_mirror();
  if( !rkglMirrorArrayCreate( 1, 0, 0 ) ||
      !rkglMirrorArrayAdd( &mirror_frame, &mirror_shape ) ) exit( EXIT_FAILURE );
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

/* everything except the mirror surface, which is drawn by the array of mirrors */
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

void display(void)
{
  if( !paused ){
    theta += zDeg2Rad(0.5);
    move_mirror();
  }
  rkglMirrorArrayReflectGLSL( &cam, &light, scene );
  rkglClear();
  rkglCameraPut( &cam );
  rkglLightPut( &light );
  scene();
  rkglMirrorArrayPutGLSL();
  glutSwapBuffers();
}

void set_mode(void)
{
  zOpticalInfoSetReflectivity( &mirror_oi, mirror_mode[mode].reflectivity, mirror_mode[mode].reflectivity, mirror_mode[mode].reflectivity );
  zOpticalInfoSetRoughness( &mirror_oi, mirror_mode[mode].roughness );
  rkglMirrorSetOpticalInfo( rkglMirrorArrayFindShape( &mirror_shape ), &mirror_oi );
  eprintf( "%s (reflectivity=%g, roughness=%g)\n", mirror_mode[mode].name, mirror_oi.reflectivity.r, mirror_oi.roughness );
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
    rkglMirrorArrayDestroy();
    zShape3DDestroy( &mirror_shape );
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
