#include <roki_gl/roki_gl.h>

/* NOTE: no GL context is created in this test, which also checks that
 * the tested functions do not require it. */

/* a rectangular plate on the yz-plane facing toward the x-axis, or bent if bend is not zero */
zShape3D *create_plate(zShape3D *shape, double bend, zOpticalInfo *oi)
{
  zPH3D *ph;

  zShape3DInit( shape );
  if( !zShape3DQueryAssign( shape, "polyhedron" ) ) return NULL;
  ph = zShape3DPH(shape);
  if( !zPH3DAlloc( ph, 4, 2 ) ) return NULL;
  zVec3DCreate( zPH3DVert(ph,0), 1,-1.5,-1.0 );
  zVec3DCreate( zPH3DVert(ph,1), 1, 1.5,-1.0 );
  zVec3DCreate( zPH3DVert(ph,2), 1, 1.5, 1.0 );
  zVec3DCreate( zPH3DVert(ph,3), 1+bend,-1.5, 1.0 );
  zTri3DCreate( zPH3DFace(ph,0), zPH3DVert(ph,0), zPH3DVert(ph,1), zPH3DVert(ph,2) );
  zTri3DCreate( zPH3DFace(ph,1), zPH3DVert(ph,0), zPH3DVert(ph,2), zPH3DVert(ph,3) );
  zShape3DSetOptic( shape, oi );
  return shape;
}

void assert_shape_is_mirror(void)
{
  zShape3D shape;
  zOpticalInfo oi;
  zVec3D point, norm, c;

  zOpticalInfoCreateSimple( &oi, 0.5, 0.5, 0.5, NULL );
  create_plate( &shape, 0, NULL );
  zAssert( rkglShapeIsMirror (no optical info), !rkglShapeIsMirror( &shape, NULL, NULL ) );
  zShape3DSetOptic( &shape, &oi );
  zAssert( rkglShapeIsMirror (no reflectivity), !rkglShapeIsMirror( &shape, NULL, NULL ) );
  zOpticalInfoSetReflectivity( &oi, 0, 0.1, 0 );
  zVec3DZero( &point );
  zVec3DZero( &norm );
  zAssert( rkglShapeIsMirror (planar polyhedron),
    rkglShapeIsMirror( &shape, &point, &norm ) &&
    zIsTiny( point.c.x - 1 ) && zVec3DEqual( &norm, ZVEC3DX ) );
  zAssert( rkglShapeIsMirror (null pointers), rkglShapeIsMirror( &shape, NULL, NULL ) );
  zShape3DDestroy( &shape );

  create_plate( &shape, 1.0e-9, &oi );
  zAssert( rkglShapeIsMirror (within tolerance), rkglShapeIsMirror( &shape, NULL, NULL ) );
  zShape3DDestroy( &shape );
  create_plate( &shape, 1.0e-3, &oi );
  zAssert( rkglShapeIsMirror (non-planar polyhedron), !rkglShapeIsMirror( &shape, NULL, NULL ) );
  zShape3DDestroy( &shape );

  zVec3DZero( &c );
  zShape3DBoxCreateAlign( &shape, &c, 1, 1, 1 );
  zShape3DSetOptic( &shape, &oi );
  zAssert( rkglShapeIsMirror (box), !rkglShapeIsMirror( &shape, NULL, NULL ) );
  zShape3DToPH( &shape );
  zAssert( rkglShapeIsMirror (box converted to a polyhedron), !rkglShapeIsMirror( &shape, NULL, NULL ) );
  zShape3DDestroy( &shape );

  create_plate( &shape, 0, &oi );
  zOpticalInfoSetTransmission( &oi, 0.5 );
  zAssert( rkglShapeIsMirror (transmissive plate), !rkglShapeIsMirror( &shape, NULL, NULL ) );
  zShape3DDestroy( &shape );
}

void assert_shape_is_fresnel(void)
{
  zShape3D shape;
  zOpticalInfo oi;
  zVec3D c;

  zVec3DZero( &c );
  zOpticalInfoCreateSimple( &oi, 0.5, 0.5, 0.5, NULL );
  zShape3DSphereCreate( &shape, &c, 1, 8 );
  zAssert( rkglShapeIsFresnel (no optical info), !rkglShapeIsFresnel( &shape ) );
  zShape3DSetOptic( &shape, &oi );
  zAssert( rkglShapeIsFresnel (neither reflective nor transmissive), !rkglShapeIsFresnel( &shape ) );
  zOpticalInfoSetReflectivity( &oi, 0.1, 0, 0 );
  zAssert( rkglShapeIsFresnel (reflective sphere), rkglShapeIsFresnel( &shape ) );
  zOpticalInfoSetReflectivity( &oi, 0, 0, 0 );
  zOpticalInfoSetTransmission( &oi, 0.5 );
  zAssert( rkglShapeIsFresnel (transmissive sphere), rkglShapeIsFresnel( &shape ) );
  zShape3DDestroy( &shape );

  create_plate( &shape, 0, &oi );
  zAssert( rkglShapeIsFresnel (transmissive plate), rkglShapeIsFresnel( &shape ) );
  zOpticalInfoSetTransmission( &oi, 0 );
  zOpticalInfoSetReflectivity( &oi, 0.1, 0.1, 0.1 );
  zAssert( rkglShapeIsFresnel (planar mirror), !rkglShapeIsFresnel( &shape ) );
  zShape3DDestroy( &shape );
  create_plate( &shape, 1.0e-3, &oi );
  zAssert( rkglShapeIsFresnel (reflective non-planar polyhedron), rkglShapeIsFresnel( &shape ) );
  zShape3DDestroy( &shape );
}

int main(void)
{
  assert_shape_is_mirror();
  assert_shape_is_fresnel();
  return EXIT_SUCCESS;
}
