/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap_shadowmap - environment mapping: shadow mapping.
 */

/* NOTE: never include this header file in user programs. */

#ifndef __RKGL_ENVMAP_SHADOWMAP_H__
#define __RKGL_ENVMAP_SHADOWMAP_H__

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

#endif /* __RKGL_ENVMAP_SHADOWMAP_H__ */
