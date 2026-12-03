/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap - environment mapping (reflection/refraction/shadow).
 */

#ifndef __RKGL_ENVMAP_H__
#define __RKGL_ENVMAP_H__

#include <roki_gl/rkgl_optic.h>
#include <roki_gl/rkgl_camera.h>
#include <roki_gl/rkgl_texture.h>
#include <roki_gl/rkgl_shape.h>

#ifdef __ROKI_GL_USE_GLEW
#include <roki_gl/rkgl_glsl.h>
#endif /* __ROKI_GL_USE_GLEW */

/* cube map for reflection and refraction mapping */

/*! \brief default width and height of each face of a cube map. */
#define RKGL_CUBEMAP_TEXTURE_SIZE 256

/*! \struct rkglCubeMap
 * \brief cube map of the environment around a point.
 */
ZDEF_STRUCT( __ROKI_GL_CLASS_EXPORT, rkglCubeMap ){
  int size;     /*!< width and height of each face */
  /*! \cond */
  GLuint texid; /* cube map texture */
  GLuint fb;    /* framebuffer */
  GLuint rb;    /* renderbuffer for depth */
  /*! \endcond */
#ifdef __cplusplus
  rkglCubeMap();
  ~rkglCubeMap();
  rkglCubeMap *init();
  bool create(int size=0);
  void destroy();
  void update(rkglCamera *cam, rkglLight *light, const zVec3D *center, void (* draw)(void));
  void bind() const;
  void unbind() const;
#endif /* __cplusplus */
};

__BEGIN_DECLS

/*! \brief initialize, create and destroy a cube map.
 *
 * rkglCubeMapInit() initializes a cube map \a cubemap to be empty. The size of each face is
 * set for RKGL_CUBEMAP_TEXTURE_SIZE. No GL function is called.
 *
 * rkglCubeMapCreate() initializes \a cubemap, and creates a cube map texture, a framebuffer, and
 * a renderbuffer for depth of it. \a size is the width and height of each face. If \a size is
 * not positive, RKGL_CUBEMAP_TEXTURE_SIZE is applied.
 * A cube map already created has to be destroyed by rkglCubeMapDestroy() before it is created again.
 *
 * rkglCubeMapDestroy() deletes the texture, the framebuffer, and the renderbuffer of \a cubemap.
 * \return
 * rkglCubeMapInit() returns a pointer \a cubemap.
 *
 * rkglCubeMapCreate() returns the false value if the framebuffer is not available. Otherwise,
 * the true value is returned.
 */
__ROKI_GL_EXPORT rkglCubeMap *rkglCubeMapInit(rkglCubeMap *cubemap);
__ROKI_GL_EXPORT bool rkglCubeMapCreate(rkglCubeMap *cubemap, int size);
__ROKI_GL_EXPORT void rkglCubeMapDestroy(rkglCubeMap *cubemap);

/*! \brief update a cube map.
 *
 * rkglCubeMapUpdate() renders a scene drawn by \a draw to six faces of a cube map \a cubemap,
 * each of which is viewed from a point \a center with the field of view of 90 degrees.
 * \a cam is a camera to view the whole scene. Its background color and far boundary of the
 * viewvolume are used, and its viewport and viewvolume are restored afterward.
 * \a light is a light source to illuminate the scene.
 * Each face is rendered to the framebuffer of \a cubemap, so that the size of the window does
 * not matter. The framebuffer bound before is restored afterward.
 */
__ROKI_GL_EXPORT void rkglCubeMapUpdate(rkglCubeMap *cubemap, rkglCamera *cam, rkglLight *light, const zVec3D *center, void (* draw)(void));

/*! \brief bind a cube map to the active texture unit.
 *
 * rkglCubeMapBind() binds a cube map \a cubemap to the active texture unit, so that it is
 * referred by a sampler of a shader that is set for the same unit.
 * rkglCubeMapUnbind() unbinds the cube map from the active texture unit.
 */
#define rkglCubeMapBind(cubemap) glBindTexture( GL_TEXTURE_CUBE_MAP, (cubemap)->texid )
#define rkglCubeMapUnbind()      glBindTexture( GL_TEXTURE_CUBE_MAP, 0 )

__END_DECLS

#ifdef __cplusplus
inline rkglCubeMap::rkglCubeMap(){ rkglCubeMapInit( this ); }
inline rkglCubeMap::~rkglCubeMap(){}
inline rkglCubeMap *rkglCubeMap::init(){ return rkglCubeMapInit( this ); }
inline bool rkglCubeMap::create(int size){ return rkglCubeMapCreate( this, size ); }
inline void rkglCubeMap::destroy(){ rkglCubeMapDestroy( this ); }
inline void rkglCubeMap::update(rkglCamera *cam, rkglLight *light, const zVec3D *center, void (* draw)(void)){ rkglCubeMapUpdate( this, cam, light, center, draw ); }
inline void rkglCubeMap::bind() const { rkglCubeMapBind( this ); }
inline void rkglCubeMap::unbind() const { rkglCubeMapUnbind(); }
#endif /* __cplusplus */

/*! \struct rkglShadow
 * \brief parameters for shadow mapping.
 */
ZDEF_STRUCT( __ROKI_GL_CLASS_EXPORT, rkglShadow ){
  int width;             /*!< width of shadow map */
  int height;            /*!< height of shadow map */
  double radius;         /*!< radius of shadowed area */
  zVec3D center;         /*!< center of shadowed area */
  double darkness_ratio; /*!< darkness ratio */
  double blur;           /*!< blurring distance of shadow edge (only for GLSL) */
  rkglLight *source;     /*!< light source that casts shadows */
  bool antizfighting;    /*!< flag to enable anti-Z-fighting */
  /*! @cond */
  GLuint texid;          /* texture name */
  GLuint fb;             /* framebuffer name */
  GLuint shader_program; /* shader program in GLSL */
  double _lightview[16];
  /*! @endcond */
#ifdef __cplusplus
  rkglShadow();
  ~rkglShadow();
  rkglShadow *init();
  void setSize(int w, int h);
  void setRadius(double r);
  void setCenter(double x, double y, double z);
  void setDarknessRatio(double r);
  void setBlur(double b);
  void setSource(rkglLight *light);
  void enableAntiZFighting();
  void disableAntiZFighting();
  bool create();
  void destroy();
  void draw(rkglCamera *cam, void (* scene)(void));
  rkglShadow *fromZTK(const rkglLightArray *lightarray, ZTK *ztk);
  void fprintZTK(FILE *fp) const;
  rkglShadow *readZTK(const rkglLightArray *lightarray, const char filename[]);
  bool writeZTK(const char filename[]) const;
#ifdef __ROKI_GL_USE_GLEW
  bool createGLSL();
  void drawGLSL(rkglCamera *cam, void (* scene)(void));
#endif /* __ROKI_GL_USE_GLEW */
#endif /* __cplusplus */
};

__BEGIN_DECLS

/*! \brief set parameters for shadow mapping.
 *
 * rkglShadowSetSize() sets the width \a w and the height \a h of the shadow map of \a shadow.
 * rkglShadowSetRadius() and rkglShadowSetCenter() set the radius \a r and the center
 * (\a x, \a y, \a z) of the shadowed area, respectively.
 * rkglShadowSetDarknessRatio() sets the darkness ratio \a r of shadows.
 * rkglShadowSetBlur() sets the blurring distance \a b of shadow edges, which is only effective
 * for shadow mapping with GLSL.
 * rkglShadowSetSource() sets the light source \a l that casts shadows.
 * \notes
 * The size of the shadow map has to be set before rkglShadowCreate() or rkglShadowCreateGLSL()
 * is called. The others can be changed at any time.
 */
#define rkglShadowSetSize(s,w,h) do{ \
  (s)->width = (w); \
  (s)->height = (h); \
} while(0)
#define rkglShadowSetRadius(s,r)         ( (s)->radius = (r) )
#define rkglShadowSetCenter(s,x,y,z)     zVec3DCreate( &(s)->center, x, y, z )
#define rkglShadowSetDarknessRatio(s,r)  ( (s)->darkness_ratio = (r) )
#define rkglShadowSetBlur(s,b)           ( (s)->blur = (b) )
#define rkglShadowSetSource(s,l)         ( (s)->source = (l) )

#define rkglShadowEnableAntiZFighting(s)  ( (s)->antizfighting = true )
#define rkglShadowDisableAntiZFighting(s) ( (s)->antizfighting = false )

/*! \brief initialize parameters for shadow mapping.
 *
 * rkglShadowInit() initializes parameters for shadow mapping \a shadow with the default values,
 * namely, a 1024x1024 shadow map, a shadowed area with the radius 1 centered at the origin, the
 * darkness ratio 0.2, no blur, no light source and anti-Z-fighting enabled.
 * No GL function is called.
 */
__ROKI_GL_EXPORT rkglShadow *rkglShadowInit(rkglShadow *shadow);

/*! \brief create and destroy a shadow map.
 *
 * rkglShadowCreate() allocates a texture and a framebuffer for a shadow map of \a shadow on the
 * GL server.
 * rkglShadowDestroy() releases them. It also deletes the shader program if \a shadow was created
 * by rkglShadowCreateGLSL(). The parameters of \a shadow are kept.
 * \return
 * rkglShadowCreate() returns the false value if the framebuffer is not available. Otherwise, the
 * true value is returned.
 */
__ROKI_GL_EXPORT bool rkglShadowCreate(rkglShadow *shadow);
__ROKI_GL_EXPORT void rkglShadowDestroy(rkglShadow *shadow);

/*! \brief draw a scene with shadows.
 *
 * rkglShadowDraw() draws a scene by a function \a scene viewed from a camera \a cam with shadows
 * cast by the light source of \a shadow. If no light source is given to \a shadow, the scene is
 * drawn without shadows.
 */
__ROKI_GL_EXPORT void rkglShadowDraw(rkglShadow *shadow, rkglCamera *cam, void (* scene)(void));

/* parse ZTK format */

#define ZTK_TAG_ROKIGL_SHADOW           "roki-gl::shadow"

#define ZTK_KEY_ROKIGL_SHADOW_SIZE      "size"
#define ZTK_KEY_ROKIGL_SHADOW_RADIUS    "radius"
#define ZTK_KEY_ROKIGL_SHADOW_CENTER    "center"
#define ZTK_KEY_ROKIGL_SHADOW_DARKNESS  "darkness"
#define ZTK_KEY_ROKIGL_SHADOW_BLUR      "blur"
#define ZTK_KEY_ROKIGL_SHADOW_LIGHT     "light"

/*! \brief read parameters for shadow mapping from a ZTK format processor.
 *
 * rkglShadowFromZTK() reads parameters for shadow mapping \a shadow from the first
 * [roki-gl::shadow] tag of a ZTK format processor \a ztk. The keys are as follows:
 *  size: <width>, <height>
 *  radius: <radius of the shadowed area>
 *  center: <x>, <y>, <z>
 *  darkness: <darkness ratio>
 *  blur: <blurring distance>
 *  light: <name of the light source>
 * The parameters not specified are set for the default values (see rkglShadowInit()).
 * The light source is chosen from an array of lights \a lightarray by name. If it is not found,
 * a warning is shown, and no light source is set. If the light key is omitted and \a lightarray
 * has only one light, it is chosen as the light source with a warning.
 * The other [roki-gl::shadow] tags are ignored with a warning. No GL function is called.
 * \return
 * rkglShadowFromZTK() returns a pointer \a shadow if it succeeds. If \a ztk has no
 * [roki-gl::shadow] tag or it fails to read, the null pointer is returned.
 */
__ROKI_GL_EXPORT rkglShadow *rkglShadowFromZTK(rkglShadow *shadow, const rkglLightArray *lightarray, ZTK *ztk);

/*! \brief print out parameters for shadow mapping to a file.
 *
 * rkglShadowFPrintZTK() prints out parameters for shadow mapping \a shadow to a file \a fp in
 * ZTK format (without the tag). The light source is printed only if it has a name.
 */
__ROKI_GL_EXPORT void rkglShadowFPrintZTK(FILE *fp, const rkglShadow *shadow);

/*! \brief read parameters for shadow mapping from a ZTK format file. */
__ROKI_GL_EXPORT rkglShadow *rkglShadowReadZTK(rkglShadow *shadow, const rkglLightArray *lightarray, const char filename[]);
/*! \brief write parameters for shadow mapping to a ZTK format file. */
__ROKI_GL_EXPORT bool rkglShadowWriteZTK(const rkglShadow *shadow, const char filename[]);

#ifdef __ROKI_GL_USE_GLEW
/*! \brief create a shadow map and a shader program for shadow mapping with GLSL.
 *
 * rkglShadowCreateGLSL() allocates a texture and a framebuffer for a shadow map of \a shadow, and
 * creates a shader program for it. They are released by rkglShadowDestroy().
 * \return
 * rkglShadowCreateGLSL() returns the false value if the framebuffer is not available or it fails
 * to create the shader program. Otherwise, the true value is returned.
 */
__ROKI_GL_EXPORT bool rkglShadowCreateGLSL(rkglShadow *shadow);
/*! \brief draw a scene with shadows by GLSL (see rkglShadowDraw()). */
__ROKI_GL_EXPORT void rkglShadowDrawGLSL(rkglShadow *shadow, rkglCamera *cam, void (* scene)(void));
#endif /* __ROKI_GL_USE_GLEW */

__END_DECLS

#ifdef __cplusplus
inline rkglShadow::rkglShadow(){ rkglShadowInit( this ); }
inline rkglShadow::~rkglShadow(){}
inline rkglShadow *rkglShadow::init(){ return rkglShadowInit( this ); }
inline void rkglShadow::setSize(int w, int h){ rkglShadowSetSize( this, w, h ); }
inline void rkglShadow::setRadius(double r){ rkglShadowSetRadius( this, r ); }
inline void rkglShadow::setCenter(double x, double y, double z){ rkglShadowSetCenter( this, x, y, z ); }
inline void rkglShadow::setDarknessRatio(double r){ rkglShadowSetDarknessRatio( this, r ); }
inline void rkglShadow::setBlur(double b){ rkglShadowSetBlur( this, b ); }
inline void rkglShadow::setSource(rkglLight *light){ rkglShadowSetSource( this, light ); }
inline void rkglShadow::enableAntiZFighting(){ rkglShadowEnableAntiZFighting( this ); }
inline void rkglShadow::disableAntiZFighting(){ rkglShadowDisableAntiZFighting( this ); }
inline bool rkglShadow::create(){ return rkglShadowCreate( this ); }
inline void rkglShadow::destroy(){ rkglShadowDestroy( this ); }
inline void rkglShadow::draw(rkglCamera *cam, void (* scene)(void)){ rkglShadowDraw( this, cam, scene ); }
inline rkglShadow *rkglShadow::fromZTK(const rkglLightArray *lightarray, ZTK *ztk){ return rkglShadowFromZTK( this, lightarray, ztk ); }
inline void rkglShadow::fprintZTK(FILE *fp) const { rkglShadowFPrintZTK( fp, this ); }
inline rkglShadow *rkglShadow::readZTK(const rkglLightArray *lightarray, const char filename[]){ return rkglShadowReadZTK( this, lightarray, filename ); }
inline bool rkglShadow::writeZTK(const char filename[]) const { return rkglShadowWriteZTK( this, filename ); }
#ifdef __ROKI_GL_USE_GLEW
inline bool rkglShadow::createGLSL(){ return rkglShadowCreateGLSL( this ); }
inline void rkglShadow::drawGLSL(rkglCamera *cam, void (* scene)(void)){ rkglShadowDrawGLSL( this, cam, scene ); }
#endif /* __ROKI_GL_USE_GLEW */
#endif /* __cplusplus */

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
  /*! @cond */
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
 * rkglMirrorDestroy() deletes the textures, the framebuffer and the shader program of \a mirror.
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
#ifdef __ROKI_GL_USE_GLEW
inline bool rkglMirror::create(int width, int height){ return rkglMirrorCreate( this, width, height ); }
inline void rkglMirror::destroy(){ rkglMirrorDestroy( this ); }
inline void rkglMirror::reflectGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void)){ rkglMirrorReflectGLSL( this, cam, light, scene ); }
inline void rkglMirror::putGLSL(void (* surface)(void)){ rkglMirrorPutGLSL( this, surface ); }
inline void rkglMirror::drawGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void), void (* surface)(void)){ rkglMirrorDrawGLSL( this, cam, light, scene, surface ); }
#endif /* __ROKI_GL_USE_GLEW */
#endif /* __cplusplus */

#endif /* __RKGL_ENVMAP_H__ */
