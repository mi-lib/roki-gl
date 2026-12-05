/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_chain - visualization of kinematic chain
 */

#ifndef __RKGL_CHAIN_H__
#define __RKGL_CHAIN_H__

#include <roki_gl/rkgl_shape.h>
#include <roki_gl/rkgl_select.h>
#include <roki/rk_chain.h>

ZDEF_STRUCT( __ROKI_GL_CLASS_EXPORT, rkglChainAttr ){
  ubyte disptype;
  double wireframe_linewidth;
  double bone_radius;
  double link_com_radius;
  double com_radius;
  double ellips_scale;
  double frame_length;
  double frame_linewidth;
};

__BEGIN_DECLS

__ROKI_GL_EXPORT void rkglChainAttrInit(rkglChainAttr *attr);
__ROKI_GL_EXPORT void rkglChainAttrCopy(rkglChainAttr *src, rkglChainAttr *dest);

__END_DECLS

ZDEF_STRUCT( __ROKI_GL_CLASS_EXPORT, rkglLinkInfo ){
  bool visible;
  GLint list;
  GLint _list_backup; /* for alternative drawing */
  zOpticalInfo *_optic_alt; /* alternative optical information */
};

ZDEF_STRUCT( __ROKI_GL_CLASS_EXPORT, rkglChain ){
  GLuint name;
  rkChain *chain;
  rkglLinkInfo *linkinfo;
  rkglChainAttr attr; /* display attribute */
};

__BEGIN_DECLS

#define RKGL_LINK_DEFAULT_WIREFRAME_LINEWIDTH 0.5
#define RKGL_LINK_DEFAULT_BONE_RADIUS         0.006
#define RKGL_LINK_DEFAULT_LINK_COM_RADIUS     0.012
#define RKGL_LINK_DEFAULT_COM_RADIUS          0.03
#define RKGL_LINK_DEFAULT_ELLIPS_SCALE        1.0
#define RKGL_LINK_DEFAULT_FRAME_LENGTH        0.1
#define RKGL_LINK_DEFAULT_FRAME_LINEWIDTH     1.5

/*! \brief load and unload a kinematic chain for visualization.
 *
 * rkglChainLoad() makes display lists of links of a kinematic chain \a chain for
 * visualization \a gc with attributes \a attr and a light \a light.
 * If \a attr includes RKGL_FACE, planar mirrors of links are registered to the array
 * of mirrors if it is created by rkglMirrorArrayCreate() in advance, and Fresnel shapes
 * of links are registered to the array of Fresnel shapes if it is created by
 * rkglFresnelArrayCreate() in advance. Their faces are drawn by rkglMirrorArrayPutGLSL()
 * and rkglFresnelArrayPutGLSL() instead of rkglChainDraw().
 *
 * rkglChainUnload() deletes the display lists of \a gc and the mirrors and the Fresnel
 * shapes registered by rkglChainLoad().
 */
__ROKI_GL_EXPORT bool rkglChainLoad(rkglChain *gc, rkChain *chain, rkglChainAttr *attr, rkglLight *light);
__ROKI_GL_EXPORT void rkglChainUnload(rkglChain *gc);

__ROKI_GL_EXPORT bool rkglChainAlternateLinkOptic(rkglChain *gc, int id, zOpticalInfo *oi_alt, rkglLight *light);
__ROKI_GL_EXPORT void rkglChainResetLinkOptic(rkglChain *gc, int id);

__ROKI_GL_EXPORT void rkglChainSetName(rkglChain *gc, GLuint name);

__ROKI_GL_EXPORT void rkglChainDraw(rkglChain *gc);
__ROKI_GL_EXPORT void rkglChainPhantomize(rkglChain *gc, double alpha, rkglLight *light);

__ROKI_GL_EXPORT void rkglChainDrawCOM(rkglChain *gc);

__ROKI_GL_EXPORT int rkglChainLinkFindSelected(rkglChain *gc, rkglSelectionBuffer *sb);

__END_DECLS

#endif /* __RKGL_CHAIN_H__ */
