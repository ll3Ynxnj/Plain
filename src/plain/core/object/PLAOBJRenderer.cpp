#include "plain/core/PLAPlatform.hpp"
#include "plain/core/object/PLAOBJRenderer.hpp"

PLAOBJRenderer *PLAOBJRenderer::Create(PLARendererType aType)
{
  return PLAPlatform::CreateRenderer(aType);
}

PLAOBJRenderer::PLAOBJRenderer() :
PLAObject(PLAObjectType::Renderer, "== PLAOBJRenderer ==")
{

}

PLAOBJRenderer::~PLAOBJRenderer()
{

}
