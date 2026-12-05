/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap_fresnel - environment mapping: reflection and refraction of a shape with a cube map.
 */

/* NOTE: never include this header file in user programs. */

#ifndef __RKGL_ENVMAP_FRESNEL_H__
#define __RKGL_ENVMAP_FRESNEL_H__

/*! \struct rkglFresnel
 * \brief a shape that reflects and refracts the surroundings captured by a cube map.
 */
ZDEF_STRUCT( __ROKI_GL_CLASS_EXPORT, rkglFresnel ){
  zRGB reflectivity;     /* reflectivity at the normal incidence */
  double transmission;   /* transmission (ratio of light passing through the inside) */
  double ior;            /* index of refraction */
  double roughness;      /* roughness of the surface (0 for a smooth one, 1 for a fully rough one) */
  zVec3D center;         /* center of the cube map in the world frame */
  zFrame3D *frame;       /* frame to which the shape is attached (the world frame if null) */
  zShape3D *shape;       /* shape */
  bool proxy_enabled;    /* whether the parallax of the surroundings is corrected */
  zAABox3D proxy;        /* axis-aligned box that approximates the surroundings in the world frame */
  /*! @cond */
  zVec3D _center;        /* center of the cube map in the local frame */
  int _list;             /* display list of the surface */
  rkglCubeMap cubemap;   /* cube map of the surroundings */
  GLuint shader_program; /* shader program in GLSL */
  GLuint _back_program;  /* shader program to draw the back surface */
  GLuint _back_texid;    /* texture of the normal vector and the depth of the back surface */
  GLuint _back_rb;       /* renderbuffer for depth of the back surface */
  GLuint _back_fb;       /* framebuffer of the back surface */
  int _back_width;       /* width of the texture of the back surface */
  int _back_height;      /* height of the texture of the back surface */
  /*! @endcond */
#ifdef __cplusplus
  rkglFresnel();
  ~rkglFresnel();
  rkglFresnel *init();
  double setRoughness(double roughness);
  rkglFresnel *setOpticalInfo(const zOpticalInfo *oi);
  rkglFresnel *setShape(zFrame3D *frame, zShape3D *shape);
  void updateCenter();
  void setProxy(const zAABox3D *proxy);
#ifdef __ROKI_GL_USE_GLEW
  bool create(int size=0);
  void destroy();
  void updateGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void));
  void putGLSL(void (* surface)(void));
  void drawGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void), void (* surface)(void));
#endif /* __ROKI_GL_USE_GLEW */
#endif /* __cplusplus */
};

__BEGIN_DECLS

/*! \brief initialize a Fresnel shape.
 *
 * rkglFresnelInit() initializes a Fresnel shape \a fresnel. The proxy of the surroundings is disabled.
 * The reflectivity, the transmission and the roughness are set for zero, the index of refraction for 1, and the center of the cube map for the origin.
 * No GL function is called.
 * \return
 * rkglFresnelInit() returns a pointer \a fresnel.
 */
__ROKI_GL_EXPORT rkglFresnel *rkglFresnelInit(rkglFresnel *fresnel);

/*! \brief set optical properties of a Fresnel shape.
 *
 * rkglFresnelSetRoughness() sets the roughness of the surface of a Fresnel shape \a f for \a r, which
 * is limited within [0,1]. The reflected and refracted images are blurred according to it in the same
 * way with planar mirrors (see rkglMirrorSetRoughness()), except that the surroundings are regarded to
 * be far from the shape.
 *
 * rkglFresnelSetOpticalInfo() sets the reflectivity, the transmission, the index of refraction and the
 * roughness of a Fresnel shape \a fresnel for those of a set of optical parameters \a oi.
 * \return
 * rkglFresnelSetRoughness() returns the set roughness.
 * rkglFresnelSetOpticalInfo() returns a pointer \a fresnel.
 */
#define rkglFresnelSetRoughness(f,r) ( (f)->roughness = zLimit( r, 0, 1 ) )
__ROKI_GL_EXPORT rkglFresnel *rkglFresnelSetOpticalInfo(rkglFresnel *fresnel, const zOpticalInfo *oi);

/*! \brief set the shape of a Fresnel shape.
 *
 * rkglFresnelSetShape() sets the shape of a Fresnel shape \a fresnel for a 3D shape \a shape attached
 * to a frame \a frame, which is the world frame if it is the null pointer. \a shape has to be a Fresnel
 * shape (see rkglShapeIsFresnel()). The optical properties of \a fresnel are set for those of \a shape,
 * and the center of the cube map is set for the center of \a shape.
 * \a frame and \a shape are referred by \a fresnel afterward, so that they must not be freed while
 * \a fresnel is in use.
 *
 * rkglFresnelUpdateCenter() updates the center of the cube map of \a fresnel according to the current
 * frame. It has to be called every time the frame moves.
 * \return
 * rkglFresnelSetShape() returns a pointer \a fresnel if \a shape is a Fresnel shape. Otherwise, the
 * null pointer is returned without changing \a fresnel.
 */
__ROKI_GL_EXPORT rkglFresnel *rkglFresnelSetShape(rkglFresnel *fresnel, zFrame3D *frame, zShape3D *shape);
__ROKI_GL_EXPORT void rkglFresnelUpdateCenter(rkglFresnel *fresnel);

/*! \brief set a proxy of the surroundings of a Fresnel shape.
 *
 * rkglFresnelSetProxy() sets an axis-aligned box \a proxy in the world frame that approximates the
 * surroundings of a Fresnel shape \a fresnel, such as walls, a floor and a ceiling of a room.
 * The surroundings captured by the cube map are regarded to lie on the faces of \a proxy, so that
 * reflected and refracted images of near objects on them are placed correctly, while the surroundings
 * are regarded to be infinitely far without it. Points of the surface out of \a proxy are dealt with
 * as without it. If \a proxy is the null pointer, the proxy is disabled.
 */
__ROKI_GL_EXPORT void rkglFresnelSetProxy(rkglFresnel *fresnel, const zAABox3D *proxy);

#ifdef __ROKI_GL_USE_GLEW
/*! \brief create and destroy a Fresnel shape.
 *
 * rkglFresnelCreate() initializes a Fresnel shape \a fresnel by rkglFresnelInit(), and creates a cube
 * map, the size of each face of which is \a size, and shader programs. If \a size is not positive,
 * RKGL_CUBEMAP_TEXTURE_SIZE is applied. Buffers of the back surface for refraction are created when
 * needed. If they are not available, refraction is computed only at the front surface.
 * A Fresnel shape already created has to be destroyed by rkglFresnelDestroy() before it is created again.
 *
 * rkglFresnelDestroy() deletes the cube map, the shader programs, the buffers of the back surface and
 * the display list of the surface of \a fresnel.
 * \return
 * rkglFresnelCreate() returns the false value if the framebuffer is not available or the shader program
 * is not created. Otherwise, the true value is returned.
 */
__ROKI_GL_EXPORT bool rkglFresnelCreate(rkglFresnel *fresnel, int size);
__ROKI_GL_EXPORT void rkglFresnelDestroy(rkglFresnel *fresnel);

/*! \brief draw a scene with a Fresnel shape.
 *
 * rkglFresnelUpdateGLSL() renders the surroundings of a Fresnel shape \a fresnel drawn by \a scene to
 * the cube map of \a fresnel, viewed from its center (see rkglCubeMapUpdate()). \a scene should not
 * include the surface of \a fresnel itself.
 *
 * rkglFresnelPutGLSL() draws the surface of \a fresnel by a function \a surface on the current render
 * with the cube map made by rkglFresnelUpdateGLSL(). The material of the surface is used for the color
 * seen neither through the reflection nor the refraction. The camera and the light have to be put in
 * advance. If \a fresnel is transmissive, the back surface is drawn by \a surface in advance, and
 * refraction is computed at both the front and the back surfaces. A line of sight without the back
 * surface is regarded to pass through a thin sheet. The surroundings are approximated to be far from
 * the center unless a proxy is set by rkglFresnelSetProxy().
 *
 * rkglFresnelDrawGLSL() draws a scene with a single Fresnel shape at once. Namely, it calls
 * rkglFresnelUpdateGLSL(), draws \a scene, and calls rkglFresnelPutGLSL().
 */
__ROKI_GL_EXPORT void rkglFresnelUpdateGLSL(rkglFresnel *fresnel, rkglCamera *cam, rkglLight *light, void (* scene)(void));
__ROKI_GL_EXPORT void rkglFresnelPutGLSL(rkglFresnel *fresnel, void (* surface)(void));
__ROKI_GL_EXPORT void rkglFresnelDrawGLSL(rkglFresnel *fresnel, rkglCamera *cam, rkglLight *light, void (* scene)(void), void (* surface)(void));
#endif /* __ROKI_GL_USE_GLEW */

__END_DECLS

#ifdef __cplusplus
inline rkglFresnel::rkglFresnel(){ rkglFresnelInit( this ); }
inline rkglFresnel::~rkglFresnel(){}
inline rkglFresnel *rkglFresnel::init(){ return rkglFresnelInit( this ); }
inline double rkglFresnel::setRoughness(double roughness){ return rkglFresnelSetRoughness( this, roughness ); }
inline rkglFresnel *rkglFresnel::setOpticalInfo(const zOpticalInfo *oi){ return rkglFresnelSetOpticalInfo( this, oi ); }
inline rkglFresnel *rkglFresnel::setShape(zFrame3D *frame, zShape3D *shape){ return rkglFresnelSetShape( this, frame, shape ); }
inline void rkglFresnel::updateCenter(){ rkglFresnelUpdateCenter( this ); }
inline void rkglFresnel::setProxy(const zAABox3D *proxy){ rkglFresnelSetProxy( this, proxy ); }
#ifdef __ROKI_GL_USE_GLEW
inline bool rkglFresnel::create(int size){ return rkglFresnelCreate( this, size ); }
inline void rkglFresnel::destroy(){ rkglFresnelDestroy( this ); }
inline void rkglFresnel::updateGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void)){ rkglFresnelUpdateGLSL( this, cam, light, scene ); }
inline void rkglFresnel::putGLSL(void (* surface)(void)){ rkglFresnelPutGLSL( this, surface ); }
inline void rkglFresnel::drawGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void), void (* surface)(void)){ rkglFresnelDrawGLSL( this, cam, light, scene, surface ); }
#endif /* __ROKI_GL_USE_GLEW */
#endif /* __cplusplus */

/* array of Fresnel shapes */

ZEDA_DEF_ARRAY_CLASS( rkglFresnelArray, rkglFresnel );

/*! \brief default capacity of the array of Fresnel shapes. */
#define RKGL_FRESNEL_ARRAY_CAPACITY 4

__BEGIN_DECLS

/*! \brief the array of Fresnel shapes.
 *
 * Fresnel shapes made from 3D shapes are managed in an array, which is unique in a program, namely,
 * a single GL context is assumed, in the same way with the array of planar mirrors. Since every Fresnel
 * shape needs a cube map and six additional rendering passes of the scene, the capacity should be
 * decided according to the cost of rendering.
 *
 * rkglFresnelArrayCapacity() and rkglFresnelArraySize() return the capacity and the size of the array,
 * respectively. The capacity is zero unless the array is created by rkglFresnelArrayCreate().
 * rkglFresnelArrayElem() returns a pointer to the \a i-th Fresnel shape in the array, or the null
 * pointer if \a i is out of range.
 * rkglFresnelArrayFindShape() finds a Fresnel shape made from a 3D shape \a shape in the array, and
 * returns a pointer to it if found, or the null pointer otherwise.
 */
__ROKI_GL_EXPORT int rkglFresnelArrayCapacity(void);
__ROKI_GL_EXPORT int rkglFresnelArraySize(void);
__ROKI_GL_EXPORT rkglFresnel *rkglFresnelArrayElem(int i);
__ROKI_GL_EXPORT rkglFresnel *rkglFresnelArrayFindShape(const zShape3D *shape);

#ifdef __ROKI_GL_USE_GLEW
/*! \brief create, destroy and manipulate the array of Fresnel shapes.
 *
 * rkglFresnelArrayCreate() creates the array of Fresnel shapes with a capacity \a capacity. If
 * \a capacity is not positive, RKGL_FRESNEL_ARRAY_CAPACITY is applied. \a size is the size of each face
 * of cube maps common to all Fresnel shapes, for which RKGL_CUBEMAP_TEXTURE_SIZE is applied if it is
 * not positive.
 * rkglFresnelArrayDestroy() destroys all Fresnel shapes in the array, and frees the array.
 *
 * rkglFresnelArrayAdd() adds a Fresnel shape made from a 3D shape \a shape attached to a frame \a frame
 * to the array (see rkglFresnelSetShape()). The display list of \a shape is created for the surface,
 * so that the surface has to be excluded from the scene drawn by the user.
 * Nothing happens if the array is not created, or \a shape is not a Fresnel shape. If the array is full,
 * \a shape is not added with a warning, and it has to be drawn as a usual shape.
 * rkglFresnelArrayDelete() deletes a Fresnel shape made from \a shape from the array.
 * rkglFresnelArrayAddMultiShape() adds Fresnel shapes made from all shapes of a multishape \a ms
 * attached to \a frame to the array in the same way with rkglFresnelArrayAdd(). \a frame can be the null
 * pointer, which means that \a ms is fixed in the world frame.
 * rkglFresnelArrayDeleteMultiShape() deletes Fresnel shapes made from shapes of \a ms from the array.
 *
 * rkglFresnelArrayUpdateGLSL() updates the centers of all Fresnel shapes in the array, and renders a scene
 * drawn by \a scene lit by \a light to their cube maps. \a cam is a camera to view the whole scene (see
 * rkglCubeMapUpdate()). The surfaces of the other Fresnel shapes and the planar mirrors are drawn as
 * usual shapes in the cube map of each Fresnel shape.
 * Since the cube maps do not depend on the camera, rkglFresnelArrayUpdateGLSL() has to be called only
 * when the scene, the light or the Fresnel shapes change. It renders the scene six times for each Fresnel
 * shape, so that it should not be called every frame for a static scene.
 * rkglFresnelArrayPutGLSL() draws the surfaces of all Fresnel shapes with their cube maps on the current
 * render. It has to be called after the scene is drawn.
 * rkglFresnelArrayDrawSurface() draws the surfaces of all Fresnel shapes as usual shapes, namely, without
 * the cube maps.
 * rkglFresnelArraySetProxy() sets a proxy of the surroundings \a proxy for all Fresnel shapes in the array
 * and those added afterward (see rkglFresnelSetProxy()). If \a proxy is the null pointer, the proxy is
 * disabled.
 * rkglFresnelArraySetProxyMultiShape() sets the proxy for the axis-aligned bounding box of all shapes of
 * \a num multishapes in an array \a ms fixed in the world frame. If they include no vertex, the proxy is
 * disabled.
 *
 * When used with the array of planar mirrors, call rkglFresnelArrayUpdateGLSL() before
 * rkglMirrorArrayReflectGLSL(), and rkglFresnelArrayPutGLSL() after the scene is drawn. The Fresnel
 * shapes are reflected by the mirrors with their cube maps.
 * \return
 * rkglFresnelArrayCreate() returns the false value if it fails to allocate the array or the array is
 * already created. Otherwise, the true value is returned.
 * rkglFresnelArrayAdd() returns a pointer to the added Fresnel shape, or the null pointer if it is not
 * added. If a Fresnel shape made from \a shape is already in the array, a pointer to it is returned.
 */
__ROKI_GL_EXPORT bool rkglFresnelArrayCreate(int capacity, int size);
__ROKI_GL_EXPORT void rkglFresnelArrayDestroy(void);
__ROKI_GL_EXPORT rkglFresnel *rkglFresnelArrayAdd(zFrame3D *frame, zShape3D *shape);
__ROKI_GL_EXPORT void rkglFresnelArrayDelete(const zShape3D *shape);
__ROKI_GL_EXPORT void rkglFresnelArrayAddMultiShape(zFrame3D *frame, zMultiShape3D *ms);
__ROKI_GL_EXPORT void rkglFresnelArrayDeleteMultiShape(const zMultiShape3D *ms);
__ROKI_GL_EXPORT void rkglFresnelArrayUpdateGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void));
__ROKI_GL_EXPORT void rkglFresnelArrayPutGLSL(void);
__ROKI_GL_EXPORT void rkglFresnelArrayDrawSurface(void);
__ROKI_GL_EXPORT void rkglFresnelArraySetProxy(const zAABox3D *proxy);
__ROKI_GL_EXPORT void rkglFresnelArraySetProxyMultiShape(const zMultiShape3D *ms, int num);
#endif /* __ROKI_GL_USE_GLEW */

__END_DECLS

#endif /* __RKGL_ENVMAP_FRESNEL_H__ */
