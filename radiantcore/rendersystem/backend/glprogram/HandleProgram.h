#pragma once

#include <optional>
#include "GLSLProgramBase.h"
#include "math/Vector2.h"
#include "registry/registry.h"

namespace render
{

inline float getHandleHoverRadius()
{
    return registry::getValue<float>("user/ui/selectionEpsilon") * 0.5f;
}

class HandleProgram: public GLSLProgramBase
{
    GLint _locPointer = -1;
    GLint _locViewport = -1;
    GLint _locHoverRadius = -1;
    GLint _locRound = -1;

    bool _hoverable;

public:
    HandleProgram(bool hoverable);

    void enable() override;
    void disable() override;

    void setPointer(const std::optional<Vector2>& pointer);
    void setRound(bool round);
};

}
