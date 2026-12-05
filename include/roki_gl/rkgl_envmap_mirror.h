/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap_mirror - environment mapping: planar mirror reflection.
 */

/* NOTE: never include this header file in user programs. */

#ifndef __RKGL_ENVMAP_MIRROR_H__
#define __RKGL_ENVMAP_MIRROR_H__

/*! \brief default size of the texture of a planar mirror. */
#define RKGL_MIRROR_TEXTURE_SIZE 1024

/*! \struct rkglMirror
 * \brief parameters for planar mirror reflection.
 */
ZDEF_STRUCT( __ROKI_GL_CLASS_EXPORT, rkglMirror ){
  int width;             /* texture width */
  int height;            /* texture height */
  zVec3D norm;           /* normal vector of the mirror plane */
  double offset;         /* offset of the mirror plane (norm^T x = offset) */
  zRGB reflectivity;     /* reflectivity at the normal incidence */
  double roughness;      /* roughness of the surface (0 for a perfect mirror, 1 for a fully rough one) */
  zFrame3D *frame;       /* frame to which the mirror is attached (the world frame if null) */
  zShape3D *shape;       /* shape of the mirror surface */
  /*! @cond */
  zVec3D _point;         /* a point on the mirror plane in the local frame */
  zVec3D _norm;          /* normal vector of the mirror plane in the local frame */
  int _list;             /* display list of the surface */
  GLuint texid;          /* texture name of reflected image */
  GLuint depthid;        /* texture name of depth of reflected image */
  GLuint fb;             /* framebuffer name */
  GLuint shader_program; /* shader program in GLSL */
  GLfloat _projinv[16];  /* inverse of the oblique projection matrix for reflection */
  GLfloat _plane[4];     /* mirror plane in the eye frame */
  bool _active;          /* whether the camera is on the reflective side */
  /*! @endcond */
#ifdef __cplusplus
  rkglMirror();
  ~rkglMirror();
  rkglMirror *init();
  zRGB *setReflectivity(float red, float green, float blue);
  double setRoughness(double roughness);
  rkglMirror *setOpticalInfo(const zOpticalInfo *oi);
  void setPlane(const zVec3D *point, const zVec3D *norm);
  rkglMirror *setShape(zFrame3D *frame, zShape3D *shape);
  void updatePlane();
#ifdef __ROKI_GL_USE_GLEW
  bool create(int width=0, int height=0);
  void destroy();
  void reflectGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void));
  void putGLSL(void (* surface)(void));
  void drawGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void), void (* surface)(void));
#endif /* __ROKI_GL_USE_GLEW */
#endif /* __cplusplus */
};

__BEGIN_DECLS

/*! \brief set optical properties of a mirror.
 *
 * rkglMirrorSetReflectivity() sets the reflectivity at the normal incidence of a mirror \a m for
 * \a r, \a g and \a b (0.04-0.05 for polished stones, tiles and resins, and close to 1 for a perfect
 * mirror).
 * rkglMirrorSetRoughness() sets the roughness of the surface of \a m for \a r, which is limited
 * within [0,1]. Zero means a perfect mirror. An object close to the mirror plane is reflected
 * sharply, and a distant one blurrily.
 * They are defined in the same way with those of zOpticalInfo.
 *
 * rkglMirrorSetOpticalInfo() sets the reflectivity and the roughness of \a mirror for those of a
 * set of optical parameters \a oi.
 * \return
 * rkglMirrorSetReflectivity() returns a pointer to the set reflectivity.
 * rkglMirrorSetRoughness() returns the set roughness.
 * rkglMirrorSetOpticalInfo() returns a pointer \a mirror.
 */
#define rkglMirrorSetReflectivity(m,r,g,b) zRGBSet( &(m)->reflectivity, r, g, b )
#define rkglMirrorSetRoughness(m,r)        ( (m)->roughness = zLimit( r, 0, 1 ) )
__ROKI_GL_EXPORT rkglMirror *rkglMirrorSetOpticalInfo(rkglMirror *mirror, const zOpticalInfo *oi);

/*! \brief set the plane of a mirror.
 *
 * rkglMirrorSetPlane() sets the plane of a mirror \a mirror, which passes through \a point with
 * the normal vector \a norm. The reflective side is the one to which \a norm directs.
 */
__ROKI_GL_EXPORT void rkglMirrorSetPlane(rkglMirror *mirror, const zVec3D *point, const zVec3D *norm);

/*! \brief set the shape of a mirror.
 *
 * rkglMirrorSetShape() sets the surface of a mirror \a mirror for a 3D shape \a shape attached to
 * a frame \a frame, which is the world frame if it is the null pointer. \a shape has to be a planar
 * mirror (see rkglShapeIsMirror()). The reflectivity and the roughness of \a mirror are set for those
 * of \a shape, and the mirror plane is computed from \a shape and \a frame.
 * \a frame and \a shape are referred by \a mirror afterward, so that they must not be freed while
 * \a mirror is in use.
 *
 * rkglMirrorUpdatePlane() updates the mirror plane of \a mirror according to the current frame.
 * It has to be called every time the frame moves.
 * \return
 * rkglMirrorSetShape() returns a pointer \a mirror if \a shape is a planar mirror. Otherwise, the
 * null pointer is returned without changing \a mirror.
 */
__ROKI_GL_EXPORT rkglMirror *rkglMirrorSetShape(rkglMirror *mirror, zFrame3D *frame, zShape3D *shape);
__ROKI_GL_EXPORT void rkglMirrorUpdatePlane(rkglMirror *mirror);

/*! \brief initialize a planar mirror.
 *
 * rkglMirrorInit() initializes a planar mirror \a mirror. The size of the texture of reflected images
 * is set for RKGL_MIRROR_TEXTURE_SIZE x RKGL_MIRROR_TEXTURE_SIZE. The reflectivity and the roughness
 * are set for zero. The mirror plane is set for the xy-plane facing to the z-axis.
 * \return
 * rkglMirrorInit() returns a pointer \a mirror.
 */
__ROKI_GL_EXPORT rkglMirror *rkglMirrorInit(rkglMirror *mirror);

#ifdef __ROKI_GL_USE_GLEW
/* planar mirror with GLSL */
/*! \brief create and destroy a planar mirror.
 *
 * rkglMirrorCreate() initializes a planar mirror \a mirror by rkglMirrorInit(), and creates a texture
 * of reflected images with the size \a width x \a height, a framebuffer and a shader program.
 * If \a width or \a height is not positive, RKGL_MIRROR_TEXTURE_SIZE is applied to it.
 * Optical properties and the plane of \a mirror have to be set after it is created.
 * A mirror already created has to be destroyed by rkglMirrorDestroy() before it is created again.
 *
 * rkglMirrorDestroy() deletes the textures, the framebuffer, the shader program and the display list
 * of the surface of \a mirror.
 * \return
 * rkglMirrorCreate() returns the false value if the framebuffer is not available or the shader
 * program is not created. Otherwise, the true value is returned.
 */
__ROKI_GL_EXPORT bool rkglMirrorCreate(rkglMirror *mirror, int width, int height);
__ROKI_GL_EXPORT void rkglMirrorDestroy(rkglMirror *mirror);

/*! \brief draw a scene with planar mirrors.
 *
 * rkglMirrorReflectGLSL() draws a reflected scene of a planar mirror \a mirror viewed from a camera
 * \a cam lit by \a light into the texture of \a mirror. \a scene is a function to draw objects to
 * be reflected, which should not include the surface of \a mirror itself.
 *
 * rkglMirrorPutGLSL() draws the surface of a mirror \a mirror by a function \a surface on the
 * current render with the texture made by rkglMirrorReflectGLSL(). The surface has to lie on the
 * mirror plane, while its shape is arbitrary. The material of the surface is used for the colors
 * seen through the reflection. The camera and the light have to be put in the same way with
 * those given to rkglMirrorReflectGLSL() in advance.
 *
 * rkglMirrorDrawGLSL() draws a scene with a single mirror at once. Namely, it calls
 * rkglMirrorReflectGLSL(), draws \a scene, and calls rkglMirrorPutGLSL().
 *
 * For multiple mirrors, call rkglMirrorReflectGLSL() for every mirror first, draw the objects, and
 * then call rkglMirrorPutGLSL() for every mirror. An image of a mirror reflected by another mirror
 * is not reproduced.
 */
__ROKI_GL_EXPORT void rkglMirrorReflectGLSL(rkglMirror *mirror, rkglCamera *cam, rkglLight *light, void (* scene)(void));
__ROKI_GL_EXPORT void rkglMirrorPutGLSL(rkglMirror *mirror, void (* surface)(void));
__ROKI_GL_EXPORT void rkglMirrorDrawGLSL(rkglMirror *mirror, rkglCamera *cam, rkglLight *light, void (* scene)(void), void (* surface)(void));
#endif /* __ROKI_GL_USE_GLEW */

__END_DECLS

#ifdef __cplusplus
inline rkglMirror::rkglMirror(){ rkglMirrorInit( this ); }
inline rkglMirror::~rkglMirror(){}
inline rkglMirror *rkglMirror::init(){ return rkglMirrorInit( this ); }
inline zRGB *rkglMirror::setReflectivity(float red, float green, float blue){ return rkglMirrorSetReflectivity( this, red, green, blue ); }
inline double rkglMirror::setRoughness(double roughness){ return rkglMirrorSetRoughness( this, roughness ); }
inline rkglMirror *rkglMirror::setOpticalInfo(const zOpticalInfo *oi){ return rkglMirrorSetOpticalInfo( this, oi ); }
inline void rkglMirror::setPlane(const zVec3D *point, const zVec3D *norm){ rkglMirrorSetPlane( this, point, norm ); }
inline rkglMirror *rkglMirror::setShape(zFrame3D *frame, zShape3D *shape){ return rkglMirrorSetShape( this, frame, shape ); }
inline void rkglMirror::updatePlane(){ rkglMirrorUpdatePlane( this ); }
#ifdef __ROKI_GL_USE_GLEW
inline bool rkglMirror::create(int width, int height){ return rkglMirrorCreate( this, width, height ); }
inline void rkglMirror::destroy(){ rkglMirrorDestroy( this ); }
inline void rkglMirror::reflectGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void)){ rkglMirrorReflectGLSL( this, cam, light, scene ); }
inline void rkglMirror::putGLSL(void (* surface)(void)){ rkglMirrorPutGLSL( this, surface ); }
inline void rkglMirror::drawGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void), void (* surface)(void)){ rkglMirrorDrawGLSL( this, cam, light, scene, surface ); }
#endif /* __ROKI_GL_USE_GLEW */
#endif /* __cplusplus */

/* array of planar mirrors */

ZEDA_DEF_ARRAY_CLASS( rkglMirrorArray, rkglMirror );

/*! \brief default capacity of the array of planar mirrors. */
#define RKGL_MIRROR_ARRAY_CAPACITY 4

__BEGIN_DECLS

/*! \brief the array of planar mirrors.
 *
 * Planar mirrors made from 3D shapes are managed in an array, which is unique in a program, namely,
 * a single GL context is assumed. The capacity of the array is the maximum number of mirrors, and its
 * size is the number of mirrors in use. Since every mirror needs a texture and an additional rendering
 * pass of the scene, the capacity should be decided according to the cost of rendering.
 *
 * rkglMirrorArrayCapacity() and rkglMirrorArraySize() return the capacity and the size of the array,
 * respectively. The capacity is zero unless the array is created by rkglMirrorArrayCreate().
 * rkglMirrorArrayElem() returns a pointer to the \a i-th mirror in the array, or the null pointer if
 * \a i is out of range.
 * rkglMirrorArrayFindShape() finds a mirror made from a 3D shape \a shape in the array, and returns a
 * pointer to it if found, or the null pointer otherwise.
 */
__ROKI_GL_EXPORT int rkglMirrorArrayCapacity(void);
__ROKI_GL_EXPORT int rkglMirrorArraySize(void);
__ROKI_GL_EXPORT rkglMirror *rkglMirrorArrayElem(int i);
__ROKI_GL_EXPORT rkglMirror *rkglMirrorArrayFindShape(const zShape3D *shape);

#ifdef __ROKI_GL_USE_GLEW
/*! \brief create, destroy and manipulate the array of planar mirrors.
 *
 * rkglMirrorArrayCreate() creates the array of planar mirrors with a capacity \a capacity. If
 * \a capacity is not positive, RKGL_MIRROR_ARRAY_CAPACITY is applied. \a width and \a height are the
 * size of textures of reflected images common to all mirrors, for which RKGL_MIRROR_TEXTURE_SIZE is
 * applied if they are not positive.
 * rkglMirrorArrayDestroy() destroys all mirrors in the array, and frees the array.
 *
 * rkglMirrorArrayAdd() adds a mirror made from a 3D shape \a shape attached to a frame \a frame to the
 * array (see rkglMirrorSetShape()). The display list of \a shape is created for the mirror surface,
 * so that the surface has to be excluded from the scene drawn by the user.
 * Nothing happens if the array is not created, or \a shape is not reflective. If \a shape is reflective
 * but not a planar mirror, it is not added. It is drawn by the array of Fresnel shapes if the array is
 * created (see rkglFresnelArrayCreate()). Otherwise, it is warned, and has to be drawn as a usual shape.
 * If the array is full, \a shape is not added with a warning, and it has to be drawn as a usual shape.
 * rkglMirrorArrayDelete() deletes a mirror made from \a shape from the array.
 * rkglMirrorArrayAddMultiShape() adds mirrors made from all shapes of a multishape \a ms attached to
 * \a frame to the array in the same way with rkglMirrorArrayAdd(). \a frame can be the null pointer,
 * which means that \a ms is fixed in the world frame.
 * rkglMirrorArrayDeleteMultiShape() deletes mirrors made from shapes of \a ms from the array.
 *
 * rkglMirrorArrayReflectGLSL() updates the planes of all mirrors in the array, and draws reflected
 * images of a scene drawn by \a scene viewed from a camera \a cam lit by \a light into the textures.
 * The surfaces of the other mirrors are drawn in the reflected image of each mirror, where the images
 * reflected by them are not reproduced.
 * The Fresnel shapes in the array of Fresnel shapes are drawn with their cube maps in the reflected
 * images (see rkglFresnelArrayUpdateGLSL()).
 * rkglMirrorArrayPutGLSL() draws the surfaces of all mirrors with the reflected images on the current
 * render. It has to be called after the scene is drawn.
 * rkglMirrorArrayDrawSurface() draws the surfaces of all mirrors as usual shapes, namely, without the
 * reflected images.
 * \return
 * rkglMirrorArrayCreate() returns the false value if it fails to allocate the array or the array is
 * already created. Otherwise, the true value is returned.
 * rkglMirrorArrayAdd() returns a pointer to the added mirror, or the null pointer if it is not added.
 * If a mirror made from \a shape is already in the array, a pointer to it is returned.
 */
__ROKI_GL_EXPORT bool rkglMirrorArrayCreate(int capacity, int width, int height);
__ROKI_GL_EXPORT void rkglMirrorArrayDestroy(void);
__ROKI_GL_EXPORT rkglMirror *rkglMirrorArrayAdd(zFrame3D *frame, zShape3D *shape);
__ROKI_GL_EXPORT void rkglMirrorArrayDelete(const zShape3D *shape);
__ROKI_GL_EXPORT void rkglMirrorArrayAddMultiShape(zFrame3D *frame, zMultiShape3D *ms);
__ROKI_GL_EXPORT void rkglMirrorArrayDeleteMultiShape(const zMultiShape3D *ms);
__ROKI_GL_EXPORT void rkglMirrorArrayReflectGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void));
__ROKI_GL_EXPORT void rkglMirrorArrayPutGLSL(void);
__ROKI_GL_EXPORT void rkglMirrorArrayDrawSurface(void);
#endif /* __ROKI_GL_USE_GLEW */

__END_DECLS

#endif /* __RKGL_ENVMAP_MIRROR_H__ */
