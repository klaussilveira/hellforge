#pragma once

#include "iselection.h"
#include "render/VertexCb.h"
#include "render/RenderableGeometry.h"

class Brush;

namespace brush
{

/**
 * Maintains all vertices of a brush (vertices, edges, face centroids)
 * depending on the component mode.
 */
class RenderableBrushVertices :
    public render::RenderableGeometry
{
private:
    Brush& _brush;
    const std::vector<Vector3>& _selectedVertices;

    // The mode this renderable has been configured for
    selection::ComponentSelectionMode _mode;

    bool _updateNeeded;

public:
    RenderableBrushVertices(Brush& brush, const std::vector<Vector3>& selectedVertices) :
        _brush(brush),
        _selectedVertices(selectedVertices),
        _mode(selection::ComponentSelectionMode::Default),
        _updateNeeded(true)
    {}

    void queueUpdate()
    {
        _updateNeeded = true;
    }

    // Configure this renderable to display the vertices matching the given mode
    void setComponentMode(selection::ComponentSelectionMode mode)
    {
        if (_mode == mode) return;

        _mode = mode;
        queueUpdate();
    }

protected:
    void updateGeometry() override;
};

class RenderableHoveredEdges :
    public render::RenderableGeometry
{
private:
    std::vector<Vector3> _points;
    bool _updateNeeded = true;

public:
    void queueUpdate()
    {
        _updateNeeded = true;
    }

    void setPoints(std::vector<Vector3> points)
    {
        if (points == _points)
        {
            return;
        }

        _points = std::move(points);
        queueUpdate();
    }

protected:
    void updateGeometry() override
    {
        if (!_updateNeeded)
        {
            return;
        }

        _updateNeeded = false;

        std::vector<render::RenderVertex> vertices;
        std::vector<unsigned int> indices;

        for (unsigned int i = 0; i < _points.size(); ++i)
        {
            vertices.push_back(render::RenderVertex(_points[i], { 0, 0, 0 }, { 0, 0 }, { 1, 1, 1, 1 }));
            indices.push_back(i);
        }

        updateGeometryWithData(render::GeometryType::Lines, vertices, indices);
    }
};

}
