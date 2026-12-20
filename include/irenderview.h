#pragma once

#include "ivolumetest.h"
#include "math/Vector2.h"
#include <cstddef>
#include <optional>
#include <string>

class Frustum;

namespace render
{

// Interface used by camera views, extending the VolumeTest base
// by some accessors needed to set up and run an openGL render pass.
class IRenderView :
	public VolumeTest
{
public:
	virtual ~IRenderView() {}

	virtual void construct(const Matrix4& projection, const Matrix4& modelview, std::size_t width, std::size_t height) = 0;

	virtual Vector3 getViewer() const = 0;

	virtual const Frustum& getFrustum() const = 0;

	virtual std::string getCullStats() const = 0;

	virtual std::optional<Vector2> getPointer() const = 0;
};

}
