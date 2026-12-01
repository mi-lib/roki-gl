/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_optic - optics
 */

#ifndef __RKGL_OPTIC_H__
#define __RKGL_OPTIC_H__

#include <zeo/zeo_render_optic.h>
#include <roki_gl/rkgl_misc.h>

__BEGIN_DECLS

/* color material */

#define rkglRGB(rgb)    glColor3f( (rgb)->r, (rgb)->g, (rgb)->b )
#define rkglRGBA(rgb,a) glColor4f( (rgb)->r, (rgb)->g, (rgb)->b, (a) )

__ROKI_GL_EXPORT void rkglRGBIntensify(GLfloat dr, GLfloat dg, GLfloat db);

__ROKI_GL_EXPORT void rkglRGBByStr(const char *str);

__ROKI_GL_EXPORT void rkglColor24(unsigned int color);

__ROKI_GL_EXPORT void rkglMaterialRGBA(zRGB *rgb, float alpha);
__ROKI_GL_EXPORT void rkglMaterialWhite(void);
__ROKI_GL_EXPORT void rkglMaterialOpticalInfo(zOpticalInfo *oi);
__ROKI_GL_EXPORT void rkglMaterial(zOpticalInfo *oi);

__END_DECLS

/*! \brief save the currently enabled lighting information. */
#define rkglSaveLighting( __flag ) do{\
  if( ( *(__flag) = glIsEnabled( GL_LIGHTING ) ) ) glDisable( GL_LIGHTING );\
} while(0)
/*! \brief load the previously enabled lighting information. */
#define rkglLoadLighting( __flag ) do{\
  if( __flag ) glEnable( GL_LIGHTING );\
} while(0)

/*! \struct rkglLight
 * \brief light source class.
 */
ZDEF_STRUCT( __ROKI_GL_CLASS_EXPORT, rkglLight ){
  Z_NAMED_CLASS;
  GLenum id;
  GLfloat pos[4];
  GLfloat ambient[4];
  GLfloat diffuse[4];
  GLfloat specular[4];
  bool is_spotlight;
  GLfloat direction[4];
  GLfloat cutoffangle;
  GLfloat exponent;
  bool is_attenuated;
  GLfloat attenuation[3];
#ifdef __cplusplus
  rkglLight();
  ~rkglLight();
  void setPos(GLdouble x, GLdouble y, GLdouble z);
  void setPosParallel(GLdouble x, GLdouble y, GLdouble z);
  void setAmbient(GLdouble red, GLdouble green, GLdouble blue);
  void setDiffuse(GLdouble red, GLdouble green, GLdouble blue);
  void setSpecular(GLdouble red, GLdouble green, GLdouble blue);
  void setDirection(double x, double y, double z);
  bool create(GLfloat ar, GLfloat ag, GLfloat ab, GLfloat dr, GLfloat dg, GLfloat db, GLfloat sr, GLfloat sg, GLfloat sb, const char *name=NULL);
  void setAttenuation(GLfloat att_const, GLfloat att_lin, GLfloat att_quad);
  void setAttenuationConst(GLfloat att_const);
  void setAttenuationLinear(GLfloat att_linear);
  void setAttenuationQuad(GLfloat att_quad);
  void setSpot(double lx, double ly, double lz, double cutoffangle, double exponent);
  void put();
  void move(GLfloat x, GLfloat y, GLfloat z);
#endif /* __cplusplus */
};

__BEGIN_DECLS

/*! \brief set parameters of a light source.
 *
 * rkglLightSetPos() sets the position of a point light source \a light.
 * rkglLightSetPosParallel() sets the position of a parallel light source \a light. Actually, the
 * light source is regarded as to be located at infinity in the direction (\a x, \a y, \a z). The
 * attenuation coefficients are ignored in this case.
 *
 * rkglLightSetAmbient(), rkglLightSetDiffuse() and rkglLightSetSpecular() set the ambient, diffuse
 * and specular colors of \a light, respectively.
 * \notes
 * These macros only set parameters of a light source \a light. They are sent to the GL server when
 * rkglLightPut() is called.
 */
#define rkglLightSetPos(light,x,y,z)         rkglFloat3To4( (light)->pos, x, y, z )
#define rkglLightSetPosParallel(light,x,y,z) rkglFloat4( (light)->pos, x, y, z, 0 )
#define rkglLightSetAmbient(light,r,g,b)     rkglFloat3To4( (light)->ambient, r, g, b )
#define rkglLightSetDiffuse(light,r,g,b)     rkglFloat3To4( (light)->diffuse, r, g, b )
#define rkglLightSetSpecular(light,r,g,b)    rkglFloat3To4( (light)->specular, r, g, b )

/*! \brief direction, cut-off angle, and exponent of a spot light source.
 *
 * rkglLightSetDirection(), rkglLightSetCutoffAngle() and rkglLightSetExponent() set the direction,
 * the cut-off angle (in degree) and the exponent of \a light as a spot light, respectively.
 * rkglLightSetSpot() sets all of them at once.
 * \notes
 * These macros only set parameters of a light source \a light. They are sent to the GL server when
 * rkglLightPut() is called.
 */
#define rkglLightSetDirection(light,x,y,z) do{ \
  rkglFloat3To4( (light)->direction, x, y, z ); \
  (light)->is_spotlight = true; \
} while(0)
#define rkglLightSetCutoffAngle(light,val) do{ \
  (light)->cutoffangle = (val); \
  (light)->is_spotlight = true; \
} while(0)
#define rkglLightSetExponent(light,val) do{ \
  (light)->exponent = (val); \
  (light)->is_spotlight = true; \
} while(0)
#define rkglLightSetSpot(light,dx,dy,dz,cutoffangle,exponent) do{ \
  rkglLightSetDirection( light, dx, dy, dz ); \
  rkglLightSetCutoffAngle( light, cutoffangle ); \
  rkglLightSetExponent( light, exponent ); \
} while(0)

/*! \brief attenuation of a light source.
 *
 * rkglLightSetAttenuation() sets the constant, linear and quadratic coefficients of attenuation of
 * \a light. The linear and quadratic coefficients are normalized by the distance of the light
 * source from the origin (in Manhattan and Euclidean norm, respectively), so that they are
 * rates at the origin.
 * rkglLightSetAttenuationConst(), rkglLightSetAttenuationLinear() and rkglLightSetAttenuationQuad()
 * set one of the coefficients and zero the others.
 * \notes
 * These macros only set parameters of a light source \a light. They are sent to the GL server when
 * rkglLightPut() is called.
 */
#define rkglLightSetAttenuation(light,att_const,att_lin,att_quad) do{ \
  rkglFloat3( (light)->attenuation, att_const, att_lin, att_quad ); \
  (light)->is_attenuated = true; \
} while(0)
#define rkglLightSetAttenuationConst(light,a)  rkglLightSetAttenuation( light, a, 0, 0 )
#define rkglLightSetAttenuationLinear(light,a) rkglLightSetAttenuation( light, 0, a, 0 )
#define rkglLightSetAttenuationQuad(light,a)   rkglLightSetAttenuation( light, 0, 0, a )

/*! \brief load colors of a light source to the GL server. */
#define rkglLightLoad(light) do{ \
  glLightfv( (light)->id, GL_AMBIENT,  (light)->ambient ); \
  glLightfv( (light)->id, GL_DIFFUSE,  (light)->diffuse ); \
  glLightfv( (light)->id, GL_SPECULAR, (light)->specular ); \
} while(0)

/*! \brief initialize a light source.
 *
 * rkglLightInit() initializes a light source \a light with the default values of OpenGL for
 * GL_LIGHT0. The name of \a light is initialized to be null.
 * No identifier of the GL server is assigned to \a light, and no GL function is called.
 */
__ROKI_GL_EXPORT rkglLight *rkglLightInit(rkglLight *light);

/*! \brief create a light source.
 *
 * rkglLightCreate() initializes a light source \a light, assigns an identifier of the GL server
 * to it, and sets its ambient (\a ar, \a ag, \a ab), diffuse (\a dr, \a dg, \a db), and specular
 * (\a sr, \a sg, \a sb).
 * \a name is the name to be assigned to \a light. It is permitted to give the null pointer for
 * \a name, where an unnamed light can be created with it. The name of \a light can be set by
 * zNameSet() later on.
 * \return
 * rkglLightCreate() returns the false value if no more light source is available, or the true
 * value otherwise.
 */
__ROKI_GL_EXPORT bool rkglLightCreate(rkglLight *light, GLfloat ar, GLfloat ag, GLfloat ab, GLfloat dr, GLfloat dg, GLfloat db, GLfloat sr, GLfloat sg, GLfloat sb, const char *name);

/*! \brief destroy a light source.
 *
 * rkglLightDestroy() disables a light source \a light and releases its identifier, which can be
 * assigned to another light source afterward. The name of \a light is also freed.
 */
__ROKI_GL_EXPORT void rkglLightDestroy(rkglLight *light);

/*! \brief number of light sources.
 *
 * rkglLightNum() returns the number of identifiers of light sources from GL_LIGHT0 to the last one
 * in use, which includes released ones in between.
 */
__ROKI_GL_EXPORT int rkglLightNum(void);

/*! \brief put a light source.
 *
 * rkglLightPut() sends all parameters of a light source \a light to the GL server. If no identifier
 * has been assigned to \a light yet, it assigns one. The position and the direction are transformed
 * by the current model-view matrix, so that it has to be called after the camera is put.
 */
__ROKI_GL_EXPORT void rkglLightPut(rkglLight *light);

/*! \brief move a light source. */
__ROKI_GL_EXPORT void rkglLightMove(rkglLight *light, GLfloat x, GLfloat y, GLfloat z);

/* parse ZTK format */

#define ZTK_TAG_ROKIGL_LIGHT             "roki-gl::light"

#define ZTK_KEY_ROKIGL_LIGHT_NAME        "name"
#define ZTK_KEY_ROKIGL_LIGHT_POS         "pos"
#define ZTK_KEY_ROKIGL_LIGHT_AMBIENT     "ambient"
#define ZTK_KEY_ROKIGL_LIGHT_DIFFUSE     "diffuse"
#define ZTK_KEY_ROKIGL_LIGHT_SPECULAR    "specular"
#define ZTK_KEY_ROKIGL_LIGHT_DIRECTION   "direction"
#define ZTK_KEY_ROKIGL_LIGHT_CUTOFFANGLE "cutoffangle"
#define ZTK_KEY_ROKIGL_LIGHT_EXPONENT    "exponent"
#define ZTK_KEY_ROKIGL_LIGHT_ATTENUATION "attenuation"

/*! \brief read a lighting information from a ZTK format processor.
 *
 * rkglLightFromZTK() reads a lighting information \a light from a ZTK format processor \a ztk.
 * The position of the light source is given in either of the following forms:
 *  pos: <x>, <y>, <z>
 *  pos: <x>, <y>, <z>, parallel
 * The former is for a point light source, and the latter for a directional light source (see
 * rkglLightSetPosParallel()). If another string than parallel follows the coordinates, it is
 * ignored with a warning, and the light source is regarded as a point light source.
 */
__ROKI_GL_EXPORT rkglLight *rkglLightFromZTK(rkglLight *light, ZTK *ztk);

/*! \brief print out a lighting information to a file. */
__ROKI_GL_EXPORT void rkglLightFPrintZTK(FILE *fp, const rkglLight *light);

__END_DECLS

/* light array */
ZEDA_DEF_ARRAY_CLASS( rkglLightArray, rkglLight );

__BEGIN_DECLS

/*! \brief allocate an array of lights. */
__ROKI_GL_EXPORT bool rkglLightArrayAlloc(rkglLightArray *lightarray, int num);
/*! \brief free an array of lights after destroying all of them. */
__ROKI_GL_EXPORT void rkglLightArrayFree(rkglLightArray *lightarray);

/*! \brief find a light from an array by name.
 *
 * rkglLightArrayFindByName() finds a light with a name \a name from an array of lights \a lightarray.
 * \return
 * rkglLightArrayFindByName() returns a pointer to the first light with the name \a name found in
 * \a lightarray. If no light is found, the null pointer is returned.
 */
__ROKI_GL_EXPORT rkglLight *rkglLightArrayFindByName(const rkglLightArray *lightarray, const char *name);

/*! \brief read properties of lights from a ZTK format processor.
 *
 * rkglLightArrayFromZTK() reads properties of lights from [roki-gl::light] tags of a ZTK format
 * processor \a ztk. If more than one light have the same name, a warning is shown.
 */
__ROKI_GL_EXPORT bool rkglLightArrayFromZTK(rkglLightArray *lightarray, ZTK *ztk);
/*! \brief print properties of lights out to a file. */
__ROKI_GL_EXPORT void rkglLightArrayFPrintZTK(FILE *fp, const rkglLightArray *lightarray);
/*! \brief read multiple lights from a ZTK format file. */
__ROKI_GL_EXPORT rkglLightArray *rkglLightArrayReadZTK(rkglLightArray *lightarray, const char filename[]);
/*! \brief write multiple lights to a ZTK format file. */
__ROKI_GL_EXPORT bool rkglLightArrayWriteZTK(const rkglLightArray *lightarray, const char filename[]);

__END_DECLS

#ifdef __cplusplus
inline rkglLight::rkglLight(){ rkglLightInit( this ); }
inline rkglLight::~rkglLight(){}
inline void rkglLight::setPos(GLdouble x, GLdouble y, GLdouble z){ rkglLightSetPos( this, x, y, z ); }
inline void rkglLight::setPosParallel(GLdouble x, GLdouble y, GLdouble z){ rkglLightSetPosParallel( this, x, y, z ); }
inline void rkglLight::setAmbient(GLdouble red, GLdouble green, GLdouble blue){ rkglLightSetAmbient( this, red, green, blue ); }
inline void rkglLight::setDiffuse(GLdouble red, GLdouble green, GLdouble blue){ rkglLightSetDiffuse( this, red, green, blue ); }
inline void rkglLight::setSpecular(GLdouble red, GLdouble green, GLdouble blue){ rkglLightSetSpecular( this, red, green, blue ); }
inline void rkglLight::setDirection(double x, double y, double z){ rkglLightSetDirection( this, x, y, z ); }
inline bool rkglLight::create(GLfloat ar, GLfloat ag, GLfloat ab, GLfloat dr, GLfloat dg, GLfloat db, GLfloat sr, GLfloat sg, GLfloat sb, const char *name){ return rkglLightCreate( this, ar, ag, ab, dr, dg, db, sr, sg, sb, name ); }
inline void rkglLight::setAttenuation(GLfloat att_const, GLfloat att_lin, GLfloat att_quad){ rkglLightSetAttenuation( this, att_const, att_lin, att_quad ); }
inline void rkglLight::setAttenuationConst(GLfloat att_const){ rkglLightSetAttenuationConst( this, att_const ); }
inline void rkglLight::setAttenuationLinear(GLfloat att_lin){ rkglLightSetAttenuationLinear( this, att_lin ); }
inline void rkglLight::setAttenuationQuad(GLfloat att_quad){ rkglLightSetAttenuationQuad( this, att_quad ); }
inline void rkglLight::setSpot(double lx, double ly, double lz, double cutoffangle, double exponent){ rkglLightSetSpot( this, lx, ly, lz, cutoffangle, exponent ); }
inline void rkglLight::put(){ rkglLightPut( this ); }
inline void rkglLight::move(GLfloat x, GLfloat y, GLfloat z){ rkglLightMove( this, x, y, z ); }
#endif /* __cplusplus */

/* fog effect */

/*! \struct rkglFog
 * \brief fog effect class.
 */
ZDEF_STRUCT( __ROKI_GL_CLASS_EXPORT, rkglFog ){
  GLint mode;       /*!< GL_EXP, GL_EXP2 or GL_LINEAR */
  GLfloat color[4];
  union{
    GLfloat density;  /*!< for GL_EXP and GL_EXP2 */
    struct{
      GLfloat start;
      GLfloat end;
    } range;          /*!< for GL_LINEAR */
  } param;
#ifdef __cplusplus
  rkglFog();
  ~rkglFog();
  rkglFog *init();
  void setColor(GLfloat r, GLfloat g, GLfloat b);
  void setExp(GLfloat density);
  void setExp2(GLfloat density);
  void setLinear(GLfloat start, GLfloat end);
  void enable() const;
  void disable() const;
  rkglFog *fromZTK(ZTK *ztk);
  void fprintZTK(FILE *fp) const;
  rkglFog *readZTK(const char filename[]);
  bool writeZTK(const char filename[]) const;
#endif /* __cplusplus */
};

__BEGIN_DECLS

/*! \brief initialize a fog.
 *
 * rkglFogInit() initializes a fog \a fog as black exponential one with the density 1.
 * No GL function is called.
 */
__ROKI_GL_EXPORT rkglFog *rkglFogInit(rkglFog *fog);

/*! \brief set parameters of a fog.
 *
 * The following macros only set parameters of a fog \a fog. They are sent to the GL server when
 * rkglFogEnable() is called.
 *
 * rkglFogSetColor() sets the color of \a fog.
 * rkglFogSetExp() and rkglFogSetExp2() set \a fog to exponential and squared exponential ones
 * with the density \a d, respectively.
 * rkglFogSetLinear() sets \a fog to linear one, which starts at the depth \a s and ends at \a e.
 */
#define rkglFogSetColor(fog,r,g,b) rkglFloat3To4( (fog)->color, r, g, b )
#define rkglFogSetExp(fog,d)    do{ (fog)->mode = GL_EXP;  (fog)->param.density = (d); } while(0)
#define rkglFogSetExp2(fog,d)   do{ (fog)->mode = GL_EXP2; (fog)->param.density = (d); } while(0)
#define rkglFogSetLinear(fog,s,e) do{ \
  (fog)->mode = GL_LINEAR; \
  (fog)->param.range.start = (s); \
  (fog)->param.range.end = (e); \
} while(0)

/*! \brief enable and disable a fog.
 *
 * rkglFogEnable() sends all parameters of a fog \a fog to the GL server and enables it.
 * rkglFogDisable() disables the fog.
 */
__ROKI_GL_EXPORT void rkglFogEnable(const rkglFog *fog);
#define rkglFogDisable() glDisable( GL_FOG )

/* parse ZTK format */

#define ZTK_TAG_ROKIGL_FOG       "roki-gl::fog"

#define ZTK_KEY_ROKIGL_FOG_MODE  "mode"
#define ZTK_KEY_ROKIGL_FOG_COLOR "color"

/*! \brief read a fog from a ZTK format processor.
 *
 * rkglFogFromZTK() reads a fog \a fog from the first [roki-gl::fog] tag of a ZTK format processor
 * \a ztk. The mode is given in one of the following forms:
 *  mode: exp <density>
 *  mode: exp2 <density>
 *  mode: linear <start> <end>
 * The other [roki-gl::fog] tags are ignored with a warning. No GL function is called.
 * \return
 * rkglFogFromZTK() returns a pointer \a fog if it succeeds. If \a ztk has no [roki-gl::fog] tag or
 * it fails to read, the null pointer is returned.
 */
__ROKI_GL_EXPORT rkglFog *rkglFogFromZTK(rkglFog *fog, ZTK *ztk);

/*! \brief print out a fog to a file. */
__ROKI_GL_EXPORT void rkglFogFPrintZTK(FILE *fp, const rkglFog *fog);

/*! \brief read a fog from a ZTK format file. */
__ROKI_GL_EXPORT rkglFog *rkglFogReadZTK(rkglFog *fog, const char filename[]);
/*! \brief write a fog to a ZTK format file. */
__ROKI_GL_EXPORT bool rkglFogWriteZTK(const rkglFog *fog, const char filename[]);

__END_DECLS

#ifdef __cplusplus
inline rkglFog::rkglFog(){ rkglFogInit( this ); }
inline rkglFog::~rkglFog(){}
inline rkglFog *rkglFog::init(){ return rkglFogInit( this ); }
inline void rkglFog::setColor(GLfloat r, GLfloat g, GLfloat b){ rkglFogSetColor( this, r, g, b ); }
inline void rkglFog::setExp(GLfloat density){ rkglFogSetExp( this, density ); }
inline void rkglFog::setExp2(GLfloat density){ rkglFogSetExp2( this, density ); }
inline void rkglFog::setLinear(GLfloat start, GLfloat end){ rkglFogSetLinear( this, start, end ); }
inline void rkglFog::enable() const { rkglFogEnable( this ); }
inline void rkglFog::disable() const { rkglFogDisable(); }
inline rkglFog *rkglFog::fromZTK(ZTK *ztk){ return rkglFogFromZTK( this, ztk ); }
inline void rkglFog::fprintZTK(FILE *fp) const { rkglFogFPrintZTK( fp, this ); }
inline rkglFog *rkglFog::readZTK(const char filename[]){ return rkglFogReadZTK( this, filename ); }
inline bool rkglFog::writeZTK(const char filename[]) const { return rkglFogWriteZTK( this, filename ); }
#endif /* __cplusplus */

#endif /* __RKGL_OPTIC_H__ */
