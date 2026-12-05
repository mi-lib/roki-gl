/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap_cubemap - environment mapping: cube map for reflection and refraction.
 */

/* NOTE: never include this header file in user programs. */

#ifndef __RKGL_ENVMAP_CUBEMAP_H__
#define __RKGL_ENVMAP_CUBEMAP_H__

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
 * not matter. The framebuffer bound before is restored afterward. Mipmaps of the faces are
 * generated afterward.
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

#endif /* __RKGL_ENVMAP_CUBEMAP_H__ */
