#include "../include/engine_view.h"

#include "../include/engine_sim_application.h"

#include <algorithm>
#include <cmath>

EngineView::EngineView() {
    m_pan = { 0, units::distance(-6, units::inch) };
    m_checkMouse = true;
    m_lastScroll = 0;
    m_zoom = 1.0f;
    m_drawFrame = true;
}

EngineView::~EngineView() {
    /* void */
}

void EngineView::update(float dt) {
    m_mouseBounds = m_bounds;
}

void EngineView::render() {
    if (m_drawFrame) {
        drawFrame(m_bounds, 1.0f, m_app->getForegroundColor(), m_app->getBackgroundColor(), false);
    }
}

void EngineView::onMouseDown(const Point &mouseLocal) {
    UiElement::onMouseDown(mouseLocal);
    m_dragStart = m_pan;
}

void EngineView::onDrag(const Point &p0, const Point &mouse0, const Point &mouse) {
    const Point delta = mouse - mouse0;
    const Point deltaUnits = {
        m_app->pixelsToUnits(delta.x),
        m_app->pixelsToUnits(delta.y)
    };

    const float maxPan = static_cast<float>(units::distance(1.5, units::foot));
    m_pan.x = std::clamp(m_dragStart.x + deltaUnits.x, -maxPan, maxPan);
    m_pan.y = std::clamp(m_dragStart.y + deltaUnits.y, -maxPan, maxPan);
}

void EngineView::onMouseScroll(int scroll) {
    const float f = std::pow(2.0f, static_cast<float>(scroll) / 500.0f);

    const Point prevCenter = getCenter();

    m_zoom = std::clamp(m_zoom * f, 0.4f, 2.5f);
    const Point newCenter = getCenter();

    Point diff = newCenter - prevCenter;
    m_pan += diff * m_zoom;
    m_dragStart += diff * m_zoom;
}

void EngineView::setBounds(const Bounds &bounds) {
    m_bounds = bounds;
}

Point EngineView::getCenter() const {
    return getCameraPosition();
}

Point EngineView::getCameraPosition() const {
    return Point(-m_pan / m_zoom);
}
