#include "RadiantTest.h"

#include "ieclass.h"
#include "igl.h"
#include "scene/EntityNode.h"
#include "irender.h"
#include "ilightnode.h"
#include "math/Matrix4.h"
#include "render/CamRenderer.h"
#include "render/RenderableCollectionWalker.h"
#include "scenelib.h"
#include "algorithm/Primitives.h"
#include "algorithm/View.h"
#include "render/RenderableGeometry.h"
#include "render/View.h"
#include "registry/registry.h"
#include "selectionlib.h"
#include "Rectangle.h"
#include "icommandsystem.h"
#include "iundo.h"

namespace test
{

using RendererTest = RadiantTest;
using RenderSystemTest = RadiantTest;

EntityNodePtr createByClassName(const std::string& className)
{
    auto cls = GlobalEntityClassManager().findClass(className);
    return GlobalEntityModule().createEntity(cls);
}

using V4 = Vector4;
using V3 = Vector3;

TEST_F(RendererTest, ConstructRenderVertex)
{
    using render::RenderVertex;

    {
        // Default constructor
        RenderVertex deflt;
        EXPECT_EQ(deflt.vertex, Vector3f(0, 0, 0));
        EXPECT_EQ(deflt.tangent, Vector3f(0, 0, 0));
        EXPECT_EQ(deflt.bitangent, Vector3f(0, 0, 0));
        EXPECT_EQ(deflt.colour, Vector4f(1, 1, 1, 1));
    }

    {
        // Initialise without colour or tangents
        RenderVertex v(Vector3f(128, -64, 59), Vector3f(1, -1, 0), Vector2f(0.5f, 0.75f));
        EXPECT_EQ(v.vertex, Vector3f(128, -64, 59));
        EXPECT_EQ(v.normal, Vector3f(1, -1, 0));
        EXPECT_EQ(v.texcoord, Vector2f(0.5f, 0.75f));
        EXPECT_EQ(v.tangent, Vector3f(0, 0, 0));
        EXPECT_EQ(v.bitangent, Vector3f(0, 0, 0));
        EXPECT_EQ(v.colour, Vector4f(1, 1, 1, 1));
    }

    {
        // Initialise with colour but no tangents
        RenderVertex v(Vector3f(-275, -0.1f, 1.15f), Vector3f(0.5f, -0.5f, 0.8f), Vector2f(0.25f, 0.37f),
                       Vector4f(1.0f, 0.5f, 0.5f, 0.6f));
        EXPECT_EQ(v.vertex, Vector3f(-275, -0.1f, 1.15f));
        EXPECT_EQ(v.normal, Vector3f(0.5f, -0.5f, 0.8f));
        EXPECT_EQ(v.texcoord, Vector2f(0.25f, 0.37f));
        EXPECT_EQ(v.tangent, Vector3f(0, 0, 0));
        EXPECT_EQ(v.bitangent, Vector3f(0, 0, 0));
        EXPECT_EQ(v.colour, Vector4f(1.0, 0.5f, 0.5f, 0.6f));
    }

    {
        // Initialise all values
        RenderVertex v(Vector3f(-275, -0.1f, 1.15f), Vector3f(0.5f, -0.5f, 0.8f), Vector2f(0.25f, 0.37f),
                       Vector4f(1.0f, 0.5f, 0.5f, 0.6f), Vector3f(0.75f, -16, 320),
                       Vector3f(200, 800, 1056.6f));
        EXPECT_EQ(v.vertex, Vector3f(-275, -0.1f, 1.15f));
        EXPECT_EQ(v.normal, Vector3f(0.5f, -0.5f, 0.8f));
        EXPECT_EQ(v.texcoord, Vector2f(0.25f, 0.37f));
        EXPECT_EQ(v.tangent, Vector3f(0.75f, -16, 320));
        EXPECT_EQ(v.bitangent, Vector3f(200, 800, 1056.6f));
        EXPECT_EQ(v.colour, Vector4f(1.0f, 0.5f, 0.5f, 0.6f));
    }

    {
        // Initialise with double-precision (no tangents)
        RenderVertex v(Vector3(350, 8.0002, -19.15), Vector3(0.6, -0.1, 2.5), Vector2(0.15, 0.99),
                       Vector4(1.5, 16, -72.89, 0.6));
        EXPECT_EQ(v.vertex, Vector3f(350, 8.0002f, -19.15f));
        EXPECT_EQ(v.normal, Vector3f(0.6f, -0.1f, 2.5f));
        EXPECT_EQ(v.texcoord, Vector2f(0.15f, 0.99f));
        EXPECT_EQ(v.tangent, Vector3f(0, 0, 0));
        EXPECT_EQ(v.bitangent, Vector3f(0, 0, 0));
        EXPECT_EQ(v.colour, Vector4f(1.5f, 16, -72.89f, 0.6f));
    }

    {
        // Initialise all values with double-precision
        RenderVertex v(Vector3(350, 8.0002, -19.15), Vector3(0.6, -0.1, 2.5), Vector2(0.15, 0.99),
                       Vector4(1.5, 16, -72.89, 0.6), Vector3(-999, 864.2, 0.001),
                       Vector3(1, 5, 59));
        EXPECT_EQ(v.vertex, Vector3f(350, 8.0002f, -19.15f));
        EXPECT_EQ(v.normal, Vector3f(0.6f, -0.1f, 2.5f));
        EXPECT_EQ(v.texcoord, Vector2f(0.15f, 0.99f));
        EXPECT_EQ(v.tangent, Vector3f(-999, 864.2f, 0.001f));
        EXPECT_EQ(v.bitangent, Vector3f(1, 5, 59));
        EXPECT_EQ(v.colour, Vector4f(1.5f, 16, -72.89f, 0.6f));
    }
}

// Wrapper for a light entity and its respective node interfaces
struct Light
{
    EntityNodePtr node;
    ILightNodePtr iLightNode;
    Entity* entity = nullptr;

    // Construct with no properties
    Light()
    : node(createByClassName("light"))
    {
        if (node)
        {
            entity = node->tryGetEntity();
            iLightNode = Node_getLightNode(node);
        }
    }

    // Return the light texture matrix
    Matrix4 getMatrix() const
    {
        return iLightNode->getRendererLight().getLightTextureTransformation();
    }

    // Construct a light with a specified radius and default origin
    static Light withRadius(const V3& radius)
    {
        Light light;
        light.entity->setKeyValue("light_radius", string::to_string(radius));
        return light;
    }

    // Construct a projected light with specified vectors
    static Light projected(const V3& target, const V3& right,
                           const V3& up)
    {
        Light light;
        light.entity->setKeyValue("light_target", string::to_string(target));
        light.entity->setKeyValue("light_right", string::to_string(right));
        light.entity->setKeyValue("light_up", string::to_string(up));
        return light;
    }

    // Construct a projected light with vectors and origin
    static Light projected(const V3& target, const V3& right,
                           const V3& up, const V3& origin)
    {
        Light light = projected(target, right, up);
        light.entity->setKeyValue("origin", string::to_string(origin));
        return light;
    }
};

TEST_F(RendererTest, CreateLightNode)
{
    Light light;
    ASSERT_TRUE(light.node);
    ASSERT_TRUE(light.entity);
    ASSERT_TRUE(light.iLightNode);
}

TEST_F(RendererTest, GetLightTextureTransform)
{
    V3 SIZE(10, 128, 1002);
    Light light = Light::withRadius(SIZE);

    // Get the texture matrix transform
    Matrix4 texMat = light.getMatrix();

    // Radius is symmetric around the origin, so the scale factor should be
    // 0.5/SIZE, with an offset to map the resulting light-space coordinates from
    // [-0.5, 0.5] onto ST coordinates spanning [0, 1]
    EXPECT_EQ(texMat, Matrix4::byRows(0.5/SIZE.x(), 0, 0, 0.5,
                                      0, 0.5/SIZE.y(), 0, 0.5,
                                      0, 0, 0.5/SIZE.z(), 0.5,
                                      0, 0, 0, 1));
}

TEST_F(RendererTest, UpdateLightRadius)
{
    // Set initial radius
    Light light = Light::withRadius(V3(256, 64, 512));

    // Save initial matrix
    const Matrix4 initMat = light.getMatrix();

    // Change the light radius
    V3 SIZE(92, 100, 64);
    light.entity->setKeyValue("light_radius", string::to_string(SIZE));

    // Matrix should have changed from its initial value
    Matrix4 newMat = light.getMatrix();
    EXPECT_NE(newMat, initMat);

    // New value should be correct
    EXPECT_EQ(newMat, Matrix4::byRows(0.5/SIZE.x(), 0, 0, 0.5,
                                      0, 0.5/SIZE.y(), 0, 0.5,
                                      0, 0, 0.5/SIZE.z(), 0.5,
                                      0, 0, 0, 1));
}

TEST_F(RendererTest, LightCenterDoesNotAffectMatrix)
{
    V3 SIZE(100, 128, 2046);
    Light light = Light::withRadius(SIZE);

    // Store initial matrix
    const Matrix4 initMat = light.getMatrix();

    // Set a light center
    light.entity->setKeyValue("light_center", "50 64 512");

    // Matrix should not have changed
    EXPECT_EQ(light.getMatrix(), initMat);

    // Make another change just to be sure
    light.entity->setKeyValue("light_center", "0 -1000 2");
    EXPECT_EQ(light.getMatrix(), initMat);
}

TEST_F(RendererTest, LightMatrixInWorldSpace)
{
    const V3 RADIUS(32, 32, 32);
    Light light = Light::withRadius(RADIUS);

    // Set an origin
    const V3 ORIGIN(128, 64, -192);
    light.entity->setKeyValue("origin", string::to_string(ORIGIN));

    // Light matrix should subtract the origin scaled to the light bounds (twice
    // the radius), then add the 0.5 offset to get to [0, 1].
    Matrix4 texMat = light.getMatrix();
    const V3 BOUNDS = RADIUS * 2;
    EXPECT_EQ(
        texMat,
        Matrix4::byRows(0.5 / RADIUS.x(), 0, 0, 0.5 - ORIGIN.x() / BOUNDS.x(),
                        0, 0.5 / RADIUS.y(), 0, 0.5 - ORIGIN.y() / BOUNDS.y(),
                        0, 0, 0.5 / RADIUS.z(), 0.5 - ORIGIN.z() / BOUNDS.z(),
                        0, 0, 0, 1)
    );
}

TEST_F(RendererTest, SimpleProjectedLight)
{
    // Create a light at the origin, pointing directly downwards
    const V3 TARGET(0, 0, -8), UP(0, 4, 0), RIGHT(4, 0, 0);
    Light light = Light::projected(TARGET, RIGHT, UP);

    // Inspect the matrix by transforming some key points into texture space.
    // Note that we are dealing with projective geometry so we need 4 element
    // vectors to handle the W coordinate.
    Matrix4 mat = light.getMatrix();

    // At the origin (which is also the light's origin) we have a singularity:
    // the light texture image is infinitely small, which means any X or Y
    // coordinate must go to -INF or +INF in texture space. This is achieved in
    // projective space by setting the W coordinate to 0, while the X/Y/Z
    // coordinates are unchanged (and irrelevant).
    const V4 origin = mat * V4(0, 0, 0, 1);
    EXPECT_EQ(origin, V4(0, 0, 0, 0));

    // Any point on the Z=0 plane should also have the same W coordinate of 0
    EXPECT_EQ((mat * V4(128, 456, 0, 1)).w(), 0);
    EXPECT_EQ((mat * V4(9999, -500, 0, 1)).w(), 0);
    EXPECT_EQ((mat * V4(0.004, 23.3445, 0, 1)).w(), 0);

    // The W coordinate should increase linearly from 0 at the origin to 1 at
    // the target plane.
    V4 projT = mat * V4(TARGET);
    EXPECT_EQ(projT.w(), 1);
    EXPECT_EQ((mat * V4(0.25 * TARGET)).w(), 0.25);
    EXPECT_EQ((mat * V4(0.5 * TARGET)).w(), 0.5);
    EXPECT_EQ((mat * V4(0.75 * TARGET)).w(), 0.75);

    // Target vector points to the center of the projected image, so should have
    // S and T coordinates [0.5, 0.5]
    EXPECT_EQ(projT.x(), 0.5);
    EXPECT_EQ(projT.y(), 0.5);

    // Follow the target vector, then +/- RIGHT should get to the S (X) texture
    // boundaries
    EXPECT_EQ(mat * V4(TARGET + RIGHT), V4(1, 0.5, 1, 1));
    EXPECT_EQ(mat * V4(TARGET - RIGHT), V4(0, 0.5, 1, 1));

    // Likewise, TARGET +/- UP should get to the boundaries of T (Y). Currently
    // the T coordinate is inverted so 0 is at the top and 1 at the bottom.
    EXPECT_EQ(mat * V4(TARGET + UP), V4(0.5, 0, 1, 1));
    EXPECT_EQ(mat * V4(TARGET - UP), V4(0.5, 1, 1, 1));

    // Z coordinate controls the falloff; this should increase from 0 at the
    // origin to 1 at the target plane (so it basically does the same as W for
    // this example)
    EXPECT_EQ(projT.z(), 1);
    EXPECT_EQ((mat * V4(0.25 * TARGET)).z(), 0.25);
    EXPECT_EQ((mat * V4(0.5 * TARGET)).z(), 0.5);
    EXPECT_EQ((mat * V4(0.75 * TARGET)).z(), 0.75);
}

TEST_F(RendererTest, TranslatedProjectedLight)
{
    // This light points directly downwards as with SimpleProjectedLight, but it
    // is not at the origin
    const V3 TARGET(0, 0, -8), UP(0, 4, 0), RIGHT(4, 0, 0);
    const V3 ORIGIN(128, 64, -80);
    Light light = Light::projected(TARGET, RIGHT, UP, ORIGIN);

    Matrix4 mat = light.getMatrix();

    // The light's own origin should transform to [0, 0, 0, 0]
    auto origT = mat * V4(ORIGIN);
    EXPECT_EQ(origT, V4(0, 0, 0, 0));

    // Target vector is relative (it does not update when the light is moved),
    // so we add it to the light origin to get the absolute target point.
    auto targetT = mat * V4(ORIGIN + TARGET);
    EXPECT_EQ(targetT, V4(0.5, 0.5, 1, 1));
}

TEST_F(RendererTest, RotatedProjectedLight)
{
    // Light is at [-16, 0, 0] and is rotated (not targeted) to point towards
    // [16, 0, 0], so directly along the positive X axis.
    const V3 ORIGIN(-16, 0, 0), TARGET(0, 0, -32), UP(0, 8, 0), RIGHT(8, 0, 0);
    Light light = Light::projected(TARGET, RIGHT, UP, ORIGIN);

    // Apply the rotation matrix (rotation key is 3x3)
    light.entity->setKeyValue("rotation", "0 0 1 0 1 0 -1 0 0");

    Matrix4 mat = light.getMatrix();

    // Check the origin
    EXPECT_EQ(mat * V4(ORIGIN), V4(0, 0, 0, 0));

    // World space target should be [16, 0, 0], not [0, 0, -32], due to the
    // rotation
    EXPECT_EQ(mat * V4(16, 0, 0, 1), V4(0.5, 0.5, 1, 1));
}

namespace
{

std::size_t getEntityCount(RenderSystemPtr& renderSystem)
{
    std::size_t count = 0;

    renderSystem->foreachEntity([&](const IRenderEntityPtr&)
    {
        ++count;
    });

    return count;
}

std::size_t getLightCount(RenderSystemPtr& renderSystem)
{
    std::size_t count = 0;

    renderSystem->foreachLight([&](const RendererLightPtr&)
    {
        ++count;
    });

    return count;
}

}

// Ensure that any entity in the scene is connected to the rendersystem
TEST_F(RenderSystemTest, EntityRegistration)
{
    auto rootNode = GlobalMapModule().getRoot();
    auto renderSystem = rootNode->getRenderSystem();

    EXPECT_TRUE(renderSystem);
    EXPECT_EQ(getEntityCount(renderSystem), 0) << "Rendersystem should be pristine";

    auto entity = createByClassName("func_static");
    auto entity2 = createByClassName("func_static");

    scene::addNodeToContainer(entity, rootNode);
    EXPECT_EQ(getEntityCount(renderSystem), 1) << "Rendersystem should contain one entity now";

    scene::addNodeToContainer(entity2, rootNode);
    EXPECT_EQ(getEntityCount(renderSystem), 2) << "Rendersystem should contain two entities now";

    scene::removeNodeFromParent(entity);
    EXPECT_EQ(getEntityCount(renderSystem), 1) << "Rendersystem should contain one entity now";

    scene::addNodeToContainer(entity, rootNode);
    EXPECT_EQ(getEntityCount(renderSystem), 2) << "Rendersystem should contain two entities now";

    scene::removeNodeFromParent(entity);
    scene::removeNodeFromParent(entity2);
    EXPECT_EQ(getEntityCount(renderSystem), 0) << "Rendersystem should be empty again";
}

TEST_F(RenderSystemTest, DuplicateEntityRegistration)
{
    auto rootNode = GlobalMapModule().getRoot();
    auto renderSystem = rootNode->getRenderSystem();

    auto entity = createByClassName("func_static");
    scene::addNodeToContainer(entity, rootNode);
    EXPECT_EQ(getEntityCount(renderSystem), 1) << "Rendersystem should contain one entity now";

    // Manually try to register the same entity twice
    EXPECT_THROW(renderSystem->addEntity(entity), std::logic_error);
}

TEST_F(RenderSystemTest, DuplicateEntityDeregistration)
{
    auto rootNode = GlobalMapModule().getRoot();
    auto renderSystem = rootNode->getRenderSystem();

    auto entity = createByClassName("func_static");

    renderSystem->addEntity(entity);
    EXPECT_EQ(getEntityCount(renderSystem), 1) << "Rendersystem should contain one entity now";

    // Manually try to remove the entity
    renderSystem->removeEntity(entity);
    EXPECT_EQ(getEntityCount(renderSystem), 0) << "Rendersystem should be empty now";

    // Same call again should trigger an exception
    EXPECT_THROW(renderSystem->removeEntity(entity), std::logic_error);
}

TEST_F(RenderSystemTest, EntityEnumeration)
{
    auto rootNode = GlobalMapModule().getRoot();
    auto renderSystem = rootNode->getRenderSystem();

    auto entity = createByClassName("func_static");
    scene::addNodeToContainer(entity, rootNode);

    std::vector<IRenderEntityPtr> visitedEntities;
    renderSystem->foreachEntity([&](const IRenderEntityPtr& entity)
    {
        visitedEntities.push_back(entity);
    });

    EXPECT_EQ(visitedEntities.size(), 1) << "We should've hit one entity";
    EXPECT_EQ(visitedEntities.front(), entity) << "We should've hit our known entity";
}

TEST_F(RenderSystemTest, LightRegistration)
{
    auto rootNode = GlobalMapModule().getRoot();
    auto renderSystem = rootNode->getRenderSystem();

    EXPECT_TRUE(renderSystem);
    EXPECT_EQ(getEntityCount(renderSystem), 0) << "Rendersystem should be pristine";
    EXPECT_EQ(getLightCount(renderSystem), 0) << "Rendersystem should be pristine";

    auto light = createByClassName("atdm:light_base");
    auto entity = createByClassName("func_static");

    scene::addNodeToContainer(entity, rootNode);
    EXPECT_EQ(getLightCount(renderSystem), 0) << "Rendersystem should still be empty";

    scene::addNodeToContainer(light, rootNode);
    EXPECT_EQ(getLightCount(renderSystem), 1) << "Rendersystem should contain one light now";

    scene::removeNodeFromParent(entity);
    EXPECT_EQ(getLightCount(renderSystem), 1) << "Rendersystem should still contain one light";

    scene::removeNodeFromParent(light);
    EXPECT_EQ(getLightCount(renderSystem), 0) << "Rendersystem should be empty now";
}

TEST_F(RenderSystemTest, AttachmentIsRegisteredAsLight)
{
    auto renderSystem = GlobalMapModule().getRoot()->getRenderSystem();

    EXPECT_EQ(getLightCount(renderSystem), 0) << "Rendersystem should be empty at first";

    auto light = createByClassName("light");
    scene::addNodeToContainer(light, GlobalMapModule().getRoot());

    EXPECT_EQ(getLightCount(renderSystem), 1) << "Rendersystem should know of 1 light now";

    // Insert a static entity with an attached light to the scene
    auto torch = createByClassName("atdm:torch_brazier");
    scene::addNodeToContainer(torch, GlobalMapModule().getRoot());

    EXPECT_EQ(getLightCount(renderSystem), 2) << "Rendersystem should know of 2 lights now";

    // Remove the static entity again
    scene::removeNodeFromParent(torch);

    EXPECT_EQ(getLightCount(renderSystem), 1) << "Rendersystem should know of 1 light after removing the torch";
}

constexpr RenderStateFlags CameraTexturedRenderFlags = RENDER_DEPTHTEST | RENDER_MASKCOLOUR |
    RENDER_DEPTHWRITE | RENDER_ALPHATEST | RENDER_BLEND | RENDER_CULLFACE | RENDER_OFFSETLINE |
    RENDER_VERTEX_COLOUR | RENDER_FILL | RENDER_LIGHTING | RENDER_TEXTURE_2D | RENDER_SMOOTH |
    RENDER_SCALED;

TEST_F(RenderSystemTest, SceneRenderResetsTextureMatrices)
{
    auto worldspawn = GlobalMapModule().findOrInsertWorldspawn();
    auto brush = algorithm::createCubicBrush(worldspawn, Vector3(0, 0, 0), "textures/celtic_ornament_leak");

    render::View view(true);
    algorithm::constructCameraView(view, brush->worldAABB(), Vector3(0, 0, -1), Vector3(-90, 0, 0));

    glMatrixMode(GL_TEXTURE);

    for (auto unit : { GL_TEXTURE0, GL_TEXTURE1, GL_TEXTURE2 })
    {
        glActiveTexture(unit);
        glLoadMatrixd(Matrix4::getScale(Vector3(1, 0.25, 1)));
    }

    glActiveTexture(GL_TEXTURE0);
    glMatrixMode(GL_MODELVIEW);

    render::CamRenderer::HighlightShaders shaders;
    render::CamRenderer renderer(view, shaders);

    GlobalRenderSystem().startFrame();
    renderer.prepare();
    render::RenderableCollectionWalker::CollectRenderablesInScene(renderer, view);
    GlobalRenderSystem().renderFullBrightScene(RenderViewType::Camera, CameraTexturedRenderFlags, view);
    renderer.cleanup();
    GlobalRenderSystem().endFrame();

    for (auto unit : { GL_TEXTURE0, GL_TEXTURE1, GL_TEXTURE2 })
    {
        glActiveTexture(unit);

        Matrix4 textureMatrix;
        glGetDoublev(GL_TEXTURE_MATRIX, textureMatrix);

        EXPECT_EQ(textureMatrix, Matrix4::getIdentity()) << "Texture matrix of unit " << (unit - GL_TEXTURE0) << " was left dirty after rendering";
    }

    glActiveTexture(GL_TEXTURE0);
}

constexpr RenderStateFlags OrthoRenderFlags = RENDER_VERTEX_COLOUR | RENDER_BLEND | RENDER_LINE_SMOOTH | RENDER_POINT_SMOOTH | RENDER_POINT_HANDLES;

constexpr int HandleViewSize = 32;

class RenderableHandle :
    public render::RenderableGeometry
{
private:
    Vector3 _position;

public:
    RenderableHandle(const Vector3& position) :
        _position(position)
    {}

protected:
    void updateGeometry() override
    {
        std::vector<render::RenderVertex> vertices{ render::RenderVertex(_position, { 0, 0, 0 }, { 0, 0 }, { 0, 0, 1, 1 }) };
        updateGeometryWithData(render::GeometryType::Points, vertices, { 0 });
    }
};

class HandlePixels
{
private:
    std::vector<unsigned char> _pixels;

public:
    std::vector<Vector3> hovered;

    HandlePixels(std::vector<unsigned char> pixels, std::vector<Vector3> hoveredHandles) :
        _pixels(std::move(pixels)),
        hovered(std::move(hoveredHandles))
    {}

    Vector3 at(int x, int y) const
    {
        auto offset = (y * HandleViewSize + x) * 4;
        return Vector3(_pixels[offset], _pixels[offset + 1], _pixels[offset + 2]);
    }
};

class OffscreenTarget
{
private:
    GLuint _framebuffer = 0;
    GLuint _colourBuffer = 0;

public:
    OffscreenTarget(int width, int height)
    {
        glGenFramebuffers(1, &_framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
        glGenRenderbuffers(1, &_colourBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, _colourBuffer);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, _colourBuffer);
        glViewport(0, 0, width, height);
    }

    ~OffscreenTarget()
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDeleteRenderbuffers(1, &_colourBuffer);
        glDeleteFramebuffers(1, &_framebuffer);
    }
};

HandlePixels renderHandle(render::View& view, const Vector3& position = Vector3(0, 0, 0),
    BuiltInShaderType shaderType = BuiltInShaderType::BigPoint)
{
    OffscreenTarget target(HandleViewSize, HandleViewSize);

    glClearColor(64 / 255.0f, 64 / 255.0f, 64 / 255.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    view.construct(Matrix4::getIdentity(), Matrix4::getIdentity(), HandleViewSize, HandleViewSize);

    registry::setValue("user/ui/renderingQuality/vertexPointSize", 8);
    registry::setValue("user/ui/selectionEpsilon", 8.0f);

    RenderableHandle handle(position);
    handle.update(GlobalRenderSystem().capture(shaderType));

    GlobalRenderSystem().startFrame();
    GlobalRenderSystem().renderFullBrightScene(RenderViewType::OrthoView, OrthoRenderFlags, view);
    GlobalRenderSystem().endFrame();

    std::vector<unsigned char> pixels(HandleViewSize * HandleViewSize * 4);
    glReadPixels(0, 0, HandleViewSize, HandleViewSize, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

    auto hovered = GlobalRenderSystem().getHoveredHandles(view);

    handle.clear();

    return HandlePixels(std::move(pixels), std::move(hovered));
}

const Vector3 HandleBackground(64, 64, 64);
const Vector3 HandleOutline(0, 0, 0);
const Vector3 HandleFill(0, 0, 255);

TEST_F(RenderSystemTest, HandleIsSquareWithOutline)
{
    render::View view;
    auto pixels = renderHandle(view);

    EXPECT_EQ(pixels.at(11, 16), HandleBackground);
    EXPECT_EQ(pixels.at(12, 16), HandleOutline);
    EXPECT_EQ(pixels.at(12, 12), HandleOutline);
    EXPECT_EQ(pixels.at(19, 19), HandleOutline);
    EXPECT_EQ(pixels.at(13, 13), HandleFill);
    EXPECT_EQ(pixels.at(16, 16), HandleFill);
    EXPECT_EQ(pixels.at(18, 18), HandleFill);
    EXPECT_EQ(pixels.at(20, 16), HandleBackground);
}

TEST_F(RenderSystemTest, HandleIsRoundWhenSmoothPointsAreEnabled)
{
    registry::setValue("user/ui/renderingQuality/vertexPointSmooth", true);

    render::View view;
    auto pixels = renderHandle(view);

    EXPECT_EQ(pixels.at(12, 12), HandleBackground);
    EXPECT_EQ(pixels.at(19, 19), HandleBackground);
    EXPECT_EQ(pixels.at(11, 16), HandleBackground);
    EXPECT_EQ(pixels.at(16, 16), HandleFill);
    EXPECT_LT(pixels.at(12, 16).x(), 16);
    EXPECT_LT(pixels.at(12, 16).z(), 64);
    EXPECT_GT(pixels.at(13, 13).x(), 0);
    EXPECT_LT(pixels.at(13, 13).x(), 64);
}

void expectHoveredFill(const Vector3& pixel)
{
    EXPECT_NEAR(pixel.x(), 128, 1);
    EXPECT_NEAR(pixel.y(), 128, 1);
    EXPECT_EQ(pixel.z(), 255);
}

TEST_F(RenderSystemTest, HandleUnderPointerGrowsAndBrightens)
{
    render::View view;
    view.setPointer(Vector2(0.2, -0.2));
    auto pixels = renderHandle(view);

    EXPECT_EQ(pixels.at(9, 16), HandleBackground);
    EXPECT_EQ(pixels.at(10, 16), HandleOutline);
    EXPECT_EQ(pixels.at(10, 10), HandleOutline);
    EXPECT_EQ(pixels.at(21, 21), HandleOutline);
    expectHoveredFill(pixels.at(11, 11));
    expectHoveredFill(pixels.at(16, 16));
    expectHoveredFill(pixels.at(20, 20));
    EXPECT_EQ(pixels.at(22, 16), HandleBackground);
}

TEST_F(RenderSystemTest, HandleOutsidePointerRadiusIsNotHovered)
{
    render::View view;
    view.setPointer(Vector2(0.3, 0));
    auto pixels = renderHandle(view);

    EXPECT_EQ(pixels.at(11, 16), HandleBackground);
    EXPECT_EQ(pixels.at(12, 16), HandleOutline);
    EXPECT_EQ(pixels.at(16, 16), HandleFill);
    EXPECT_EQ(pixels.at(20, 16), HandleBackground);
}

TEST_F(RenderSystemTest, HandleOffPixelGridHasFullOutline)
{
    render::View view;
    auto pixels = renderHandle(view, Vector3(0.5 / HandleViewSize, 1.0 / HandleViewSize, 0));

    EXPECT_EQ(pixels.at(16, 12), HandleBackground);
    EXPECT_EQ(pixels.at(16, 13), HandleOutline);
    EXPECT_EQ(pixels.at(16, 14), HandleFill);
    EXPECT_EQ(pixels.at(16, 19), HandleFill);
    EXPECT_EQ(pixels.at(16, 20), HandleOutline);
    EXPECT_EQ(pixels.at(16, 21), HandleBackground);
    EXPECT_EQ(pixels.at(12, 16), HandleOutline);
    EXPECT_EQ(pixels.at(13, 16), HandleFill);
    EXPECT_EQ(pixels.at(18, 16), HandleFill);
    EXPECT_EQ(pixels.at(19, 16), HandleOutline);
}

TEST_F(RenderSystemTest, LightingModeCanBeEnabledAfterHandleProgramWasCreated)
{
    render::View view;
    renderHandle(view);

    EXPECT_NO_THROW(GlobalRenderSystem().setShaderProgram(RenderSystem::SHADER_PROGRAM_INTERACTION));

    auto worldspawn = GlobalMapModule().findOrInsertWorldspawn();
    algorithm::createCubicBrush(worldspawn, Vector3(0, 0, 0), "textures/numbers/1");

    EXPECT_NO_THROW(GlobalRenderSystem().capture("textures/numbers/1"));

    GlobalRenderSystem().setShaderProgram(RenderSystem::SHADER_PROGRAM_NONE);
}

TEST_F(RenderSystemTest, HoveredHandlesAreFoundWithoutRendering)
{
    registry::setValue("user/ui/selectionEpsilon", 8.0f);

    render::View view;
    view.construct(Matrix4::getIdentity(), Matrix4::getIdentity(), HandleViewSize, HandleViewSize);

    RenderableHandle handle(Vector3(0, 0, 0));
    handle.update(GlobalRenderSystem().capture(BuiltInShaderType::BigPoint));

    EXPECT_TRUE(GlobalRenderSystem().getHoveredHandles(view).empty());

    view.setPointer(Vector2(0.2, -0.2));
    EXPECT_EQ(GlobalRenderSystem().getHoveredHandles(view), std::vector<Vector3>{ Vector3(0, 0, 0) });

    view.setPointer(Vector2(0.3, 0));
    EXPECT_TRUE(GlobalRenderSystem().getHoveredHandles(view).empty());

    handle.hide();
    view.setPointer(Vector2(0, 0));
    EXPECT_TRUE(GlobalRenderSystem().getHoveredHandles(view).empty());
}

TEST_F(RenderSystemTest, HoveredHandlesMatchRenderedHover)
{
    for (int halfPixels = 0; halfPixels <= 12; ++halfPixels)
    {
        render::View view;
        view.setPointer(Vector2(halfPixels / 32.0, 0));
        auto pixels = renderHandle(view);

        bool renderedHover = pixels.at(16, 16) != HandleFill;

        EXPECT_EQ(!pixels.hovered.empty(), renderedHover) << "Pointer offset " << halfPixels / 2.0 << " pixels";
    }
}

TEST_F(RenderSystemTest, MarkerUnderPointerIsNotHovered)
{
    render::View view;
    view.setPointer(Vector2(0, 0));
    auto pixels = renderHandle(view, Vector3(0, 0, 0), BuiltInShaderType::BigMarkerPoint);

    EXPECT_EQ(pixels.at(11, 16), HandleBackground);
    EXPECT_EQ(pixels.at(12, 16), HandleOutline);
    EXPECT_EQ(pixels.at(16, 16), HandleFill);
    EXPECT_EQ(pixels.at(19, 16), HandleOutline);
    EXPECT_EQ(pixels.at(20, 16), HandleBackground);
    EXPECT_TRUE(pixels.hovered.empty());
}

TEST_F(RenderSystemTest, HoveredFaceIsTintedInCameraView)
{
    auto brush = algorithm::createCubicBrush(GlobalMapModule().findOrInsertWorldspawn());

    render::View view(true);
    algorithm::constructCameraView(view, brush->worldAABB(), Vector3(0, 0, -1), Vector3(-90, 0, 0));

    Node_setSelected(brush, true);
    GlobalSelectionSystem().setSelectionMode(selection::SelectionMode::Component);
    GlobalSelectionSystem().SetComponentMode(selection::ComponentSelectionMode::Face);

    render::View scissored(view);
    ConstructSelectionTest(scissored, selection::Rectangle::ConstructFromPoint(Vector2(0, 0),
        Vector2(8.0 / algorithm::DeviceWidth, 8.0 / algorithm::DeviceHeight)));
    SelectionVolume test(scissored);

    render::CamRenderer::HighlightShaders shaders;
    shaders.faceHoverShader = GlobalRenderSystem().capture(BuiltInShaderType::HoveredPolygonOverlay);
    render::CamRenderer renderer(view, shaders);

    OffscreenTarget target(algorithm::DeviceWidth, algorithm::DeviceHeight);

    auto renderFace = [&]()
    {
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);

        GlobalRenderSystem().startFrame();
        renderer.prepare();
        render::RenderableCollectionWalker::CollectRenderablesInScene(renderer, view);
        GlobalRenderSystem().renderFullBrightScene(RenderViewType::Camera, CameraTexturedRenderFlags, view);
        renderer.cleanup();
        GlobalRenderSystem().endFrame();

        std::vector<unsigned char> pixel(4);
        glReadPixels(algorithm::DeviceWidth / 2 + 20, algorithm::DeviceHeight / 2 + 20, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
        return Vector3(pixel[0], pixel[1], pixel[2]);
    };

    auto plain = renderFace();

    GlobalSelectionSystem().updateHoveredComponents(test);
    auto hovered = renderFace();

    EXPECT_GT(hovered.x(), plain.x());
    EXPECT_GT(hovered.y(), plain.y());
    EXPECT_GT(hovered.z(), plain.z());
}

void renderOrthoFrame(render::View& view)
{
    render::CamRenderer::HighlightShaders shaders;
    render::CamRenderer renderer(view, shaders);

    GlobalRenderSystem().startFrame();
    renderer.prepare();
    render::RenderableCollectionWalker::CollectRenderablesInScene(renderer, view);
    GlobalRenderSystem().renderFullBrightScene(RenderViewType::OrthoView, OrthoRenderFlags, view);
    renderer.cleanup();
    GlobalRenderSystem().endFrame();
}

bool hasHandleAt(render::View& view, const Vector3& position)
{
    auto projected = view.GetViewProjection().transform(Vector4(position, 1));
    view.setPointer(Vector2(projected.x() / projected.w(), projected.y() / projected.w()));

    auto hovered = GlobalRenderSystem().getHoveredHandles(view);
    return std::find(hovered.begin(), hovered.end(), position) != hovered.end();
}

TEST_F(RenderSystemTest, SelectedFaceHandleFollowsUndo)
{
    auto brush = algorithm::createCubicBrush(GlobalMapModule().findOrInsertWorldspawn());

    render::View view;
    algorithm::constructCenteredOrthoview(view, brush->worldAABB().getOrigin());

    Node_setSelected(brush, true);
    GlobalSelectionSystem().setSelectionMode(selection::SelectionMode::Component);
    GlobalSelectionSystem().SetComponentMode(selection::ComponentSelectionMode::Face);

    render::View scissored(view);
    ConstructSelectionTest(scissored, selection::Rectangle::ConstructFromPoint(Vector2(64.0 / 320, 0),
        Vector2(8.0 / algorithm::DeviceWidth, 8.0 / algorithm::DeviceHeight)));
    SelectionVolume test(scissored);
    GlobalSelectionSystem().selectPoint(test, selection::SelectionSystem::eReplace, true);
    renderOrthoFrame(view);

    GlobalCommandSystem().executeCommand("MoveSelection", cmd::Argument(Vector3(32, 0, 0)));
    renderOrthoFrame(view);
    EXPECT_TRUE(hasHandleAt(view, Vector3(96, 0, 0)));

    GlobalUndoSystem().undo();
    renderOrthoFrame(view);
    EXPECT_TRUE(hasHandleAt(view, Vector3(64, 0, 0)));
    EXPECT_FALSE(hasHandleAt(view, Vector3(96, 0, 0)));
}

class RenderableDiagonalLine :
    public render::RenderableGeometry
{
protected:
    void updateGeometry() override
    {
        std::vector<render::RenderVertex> vertices
        {
            render::RenderVertex({ -0.8, -0.3, 0 }, { 0, 0, 0 }, { 0, 0 }, { 1, 1, 1, 1 }),
            render::RenderVertex({ 0.8, 0.3, 0 }, { 0, 0, 0 }, { 0, 0 }, { 1, 1, 1, 1 })
        };
        updateGeometryWithData(render::GeometryType::Lines, vertices, { 0, 1 });
    }
};

TEST_F(RenderSystemTest, HoveredEdgeIsAntialiased)
{
    for (auto viewType : { RenderViewType::OrthoView, RenderViewType::Camera })
    {
        OffscreenTarget target(HandleViewSize, HandleViewSize);

        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);

        render::View view;
        view.construct(Matrix4::getIdentity(), Matrix4::getIdentity(), HandleViewSize, HandleViewSize);

        RenderableDiagonalLine line;
        line.update(GlobalRenderSystem().capture(BuiltInShaderType::HoveredEdge));

        GlobalRenderSystem().startFrame();
        GlobalRenderSystem().renderFullBrightScene(viewType, OrthoRenderFlags, view);
        GlobalRenderSystem().endFrame();

        std::vector<unsigned char> pixels(HandleViewSize * HandleViewSize * 4);
        glReadPixels(0, 0, HandleViewSize, HandleViewSize, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

        line.clear();

        int solid = 0;
        int partial = 0;

        for (std::size_t i = 0; i < pixels.size(); i += 4)
        {
            if (pixels[i] == 255)
            {
                ++solid;
            }
            else if (pixels[i] > 0)
            {
                ++partial;
            }
        }

        EXPECT_GT(solid, 0);
        EXPECT_GT(partial, 0);
    }
}

TEST_F(RenderSystemTest, HoveredEdgeIsDrawnAsBrightLine)
{
    auto brush = algorithm::createCubicBrush(GlobalMapModule().findOrInsertWorldspawn());

    render::View view;
    algorithm::constructCenteredOrthoview(view, brush->worldAABB().getOrigin());

    Node_setSelected(brush, true);
    GlobalSelectionSystem().setSelectionMode(selection::SelectionMode::Component);
    GlobalSelectionSystem().SetComponentMode(selection::ComponentSelectionMode::Edge);

    OffscreenTarget target(algorithm::DeviceWidth, algorithm::DeviceHeight);

    auto renderEdge = [&]()
    {
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        renderOrthoFrame(view);

        std::vector<unsigned char> pixel(4);
        glReadPixels(algorithm::DeviceWidth / 2 + 32, algorithm::DeviceHeight / 2 + 64, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
        return Vector3(pixel[0], pixel[1], pixel[2]);
    };

    auto plain = renderEdge();

    render::View scissored(view);
    ConstructSelectionTest(scissored, selection::Rectangle::ConstructFromPoint(Vector2(32.0 / 320, 64.0 / 320),
        Vector2(8.0 / algorithm::DeviceWidth, 8.0 / algorithm::DeviceHeight)));
    SelectionVolume test(scissored);
    GlobalSelectionSystem().updateHoveredComponents(test);
    auto hovered = renderEdge();

    GlobalSelectionSystem().clearHoveredComponents();
    auto cleared = renderEdge();

    EXPECT_NE(plain, Vector3(255, 255, 255));
    EXPECT_EQ(hovered, Vector3(255, 255, 255));
    EXPECT_EQ(cleared, plain);
}

constexpr RenderStateFlags CameraLightingRenderFlags = RENDER_DEPTHTEST | RENDER_MASKCOLOUR |
    RENDER_DEPTHWRITE | RENDER_ALPHATEST | RENDER_BLEND | RENDER_CULLFACE | RENDER_OFFSETLINE |
    RENDER_VERTEX_COLOUR | RENDER_FILL | RENDER_LIGHTING | RENDER_TEXTURE_2D | RENDER_TEXTURE_CUBEMAP |
    RENDER_SMOOTH | RENDER_SCALED | RENDER_BUMP | RENDER_PROGRAM;

TEST_F(RenderSystemTest, LitSceneRendersLightInteractions)
{
    ASSERT_TRUE(GlobalRenderSystem().shaderProgramsAvailable());
    GlobalRenderSystem().setShaderProgram(RenderSystem::SHADER_PROGRAM_INTERACTION);

    auto worldspawn = GlobalMapModule().findOrInsertWorldspawn();
    auto brush = algorithm::createCubicBrush(worldspawn, Vector3(0, 0, 0), "textures/numbers/1");

    Light light;
    GlobalMapModule().getRoot()->addChildNode(light.node);
    light.entity->setKeyValue("origin", "0 0 64");
    light.entity->setKeyValue("light_radius", "320 320 320");

    render::View view(true);
    algorithm::constructCameraView(view, brush->worldAABB(), Vector3(0, 0, -1), Vector3(-90, 0, 0));

    render::CamRenderer::HighlightShaders shaders;
    render::CamRenderer renderer(view, shaders);

    GlobalRenderSystem().startFrame();
    renderer.prepare();
    render::RenderableCollectionWalker::CollectRenderablesInScene(renderer, view);
    auto result = GlobalRenderSystem().renderLitScene(CameraLightingRenderFlags, view);
    renderer.cleanup();
    GlobalRenderSystem().endFrame();

    ASSERT_TRUE(result);
    EXPECT_EQ(result->toString().find("|Int=0|"), std::string::npos) << result->toString();
}

TEST_F(RenderSystemTest, FullBrightSceneRendersNullModel)
{
    auto funcEmitter = GlobalEntityModule().createEntityFromSelection("func_emitter", Vector3(0, 0, 0));
    scene::addNodeToContainer(funcEmitter, GlobalMapModule().getRoot());

    render::View view(true);
    algorithm::constructCameraView(view, funcEmitter->worldAABB(), Vector3(0, 0, -1), Vector3(-90, 0, 0));

    render::CamRenderer::HighlightShaders shaders;
    render::CamRenderer renderer(view, shaders);

    GlobalRenderSystem().startFrame();
    renderer.prepare();
    render::RenderableCollectionWalker::CollectRenderablesInScene(renderer, view);
    auto result = GlobalRenderSystem().renderFullBrightScene(RenderViewType::Camera, CameraTexturedRenderFlags, view);
    renderer.cleanup();
    GlobalRenderSystem().endFrame();

    ASSERT_TRUE(result);
}

}

