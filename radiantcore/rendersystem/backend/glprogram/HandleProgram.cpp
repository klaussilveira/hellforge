#include "HandleProgram.h"

#include "itextstream.h"
#include "debugging/gl.h"
#include "../GLProgramFactory.h"

namespace render
{

namespace
{
    const char* const VP_FILENAME = "handle_vp.glsl";
    const char* const FP_FILENAME = "handle_fp.glsl";
}

HandleProgram::HandleProgram(bool hoverable) :
    _hoverable(hoverable)
{
    rMessage() << "[renderer] Creating GLSL Handle program" << std::endl;

    _programObj = GLProgramFactory::createGLSLProgram(VP_FILENAME, FP_FILENAME);

    glLinkProgram(_programObj);
    debug::assertNoGlErrors();

    _locPointer = glGetUniformLocation(_programObj, "u_pointer");
    _locViewport = glGetUniformLocation(_programObj, "u_viewport");
    _locHoverRadius = glGetUniformLocation(_programObj, "u_hover_radius");
    _locRound = glGetUniformLocation(_programObj, "u_round");

    debug::assertNoGlErrors();
}

void HandleProgram::enable()
{
    GLSLProgramBase::enable();

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_POINT_SPRITE);

    debug::assertNoGlErrors();
}

void HandleProgram::disable()
{
    GLSLProgramBase::disable();

    glDisable(GL_PROGRAM_POINT_SIZE);
    glDisable(GL_POINT_SPRITE);

    debug::assertNoGlErrors();
}

void HandleProgram::setPointer(const std::optional<Vector2>& pointer)
{
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);

    glUniform2f(_locViewport, static_cast<float>(viewport[2]), static_cast<float>(viewport[3]));

    if (pointer && _hoverable)
    {
        glUniform2f(_locPointer, static_cast<float>(pointer->x()), static_cast<float>(pointer->y()));
        glUniform1f(_locHoverRadius, getHandleHoverRadius());
    }
    else
    {
        glUniform1f(_locHoverRadius, -1.0f);
    }

    debug::assertNoGlErrors();
}

void HandleProgram::setRound(bool round)
{
    glUniform1i(_locRound, round ? 1 : 0);

    debug::assertNoGlErrors();
}

}
