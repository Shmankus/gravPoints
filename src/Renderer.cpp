#include "Renderer.h"
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <cmath>
#include <mutex>

float mapNumber(float value, float inMin, float inMax, float outMin,
                float outMax) {
  return (value - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}

Renderer::Renderer(QWidget *parent) : QWidget(parent) {
  setMinimumSize(screenspace::width, screenspace::height);

  // Repaint every 50ms from whatever is in the shared array
  QTimer *timer = new QTimer(this);
  connect(timer, &QTimer::timeout, this, [this]() {
    rebuildScreenPoints();
    update();
  });
  timer->start(1); // ~60 FPS
}

void Renderer::setPoints(Point *pts, int count) {

  m_pointData = pts;
  m_numPoints = count;
}

void Renderer::rebuildScreenPoints() {
  if (!m_pointData)
    return;

  m_points.clear();
  for (int i = 0; i < m_numPoints; ++i) {
    float sx = m_pointData[i].x * m_width / screenspace::width;
    float sy = m_pointData[i].y * m_height / screenspace::height;
    float scale = std::min(float(m_width) / screenspace::width,
                           float(m_height) / screenspace::height);
    bool destroyed =
        m_pointData[i].destroyed; // Check if the point is destroyed
    if (destroyed)
      continue; // Skip destroyed points
    m_points.push_back(Point{
        sx, sy, m_pointData[i].z, m_pointData[i].gravity, m_pointData[i].xVel,
        m_pointData[i].yVel, m_pointData[i].mass, m_pointData[i].radius * scale,
        m_pointData[i].destroyed, m_pointData[i].collided,
        m_pointData[i].moveable}); // Store as Point for future properties
  }
}
void Renderer::updateSimTime(int delta) { this->simTime = delta; }

void Renderer::updateEnergy(float kinetic, float potential) {
  this->totalKineticEnergy = kinetic;
  this->totalPotentialEnergy = potential;
}

void Renderer::paintEvent(QPaintEvent *event) {
  auto start = std::chrono::steady_clock::now();

  QWidget::paintEvent(event);

  QPainter painter(this);
  painter.fillRect(rect(), QColor(18, 18, 24));

  painter.setPen(Qt::NoPen);

  for (const Point &point : m_points) {

    float colorIntensity = mapNumber(point.mass, 0.00001f, 0.5f, 0.0f, 1.0f);

    painter.setBrush(QColor(std::lerp(0, 255, colorIntensity), 0,
                            std::lerp(255, 0, colorIntensity)));
    // draw sphere with radius

    int r = std::max(1, int(point.radius));

    painter.drawEllipse(QPoint((int)point.x, (int)point.y), r, r);

    // QRectF rectangle(point.x, point.y, point.x + point.xVel,
    //                  point.y + point.yVel);
    // int startAngle = 45 * 16; // 30 degrees
    // int spanAngle = 360 * 16; // 120 degrees
    // painter.drawArc(rectangle, startAngle, spanAngle);

    // painter.setPen(QPen(QColor(255, 0, 0, 100), 1)); // faint line
    // painter.drawLine(
    //     QPointF(point.x, point.y),
    //     QPointF(point.x + point.xVel * 10,
    //             point.y + point.yVel * 10) // scale factor for visibility
    // );

    // draw gravitational pull to other points
    // for (const Point &other : m_points) {
    //   if (&point == &other)
    //     continue; // skip self
    //   float dx = other.x - point.x;
    //   float dy = other.y - point.y;
    //   float distSq = dx * dx + dy * dy + 1; // avoid div by zero
    //   float force = other.mass / distSq;
    //   painter.setPen(QPen(QColor(120, 220, 255, 100), 1)); // faint line
    //   painter.drawLine(
    //       QPointF(point.x, point.y),
    //       QPointF(point.x + dx * force * 10000000,
    //               point.y + dy * force * 10000000)); // scale for visibility
    // }
  }

  // Draw text top-left
  painter.setPen(QColor(255, 255, 255));
  painter.setFont(QFont("Arial", 12));
  painter.drawText(10, 20, QString("Sim Time: %1 ms").arg(simTime));
  auto end = std::chrono::steady_clock::now();
  frameTime = std::chrono::duration_cast<std::chrono::milliseconds>(end - start)
                  .count();
  painter.drawText(10, 40, QString("Frame Time: %1 ms").arg(frameTime));
  painter.drawText(10, 60, QString("Num Points: %1").arg(m_points.size()));
    painter.drawText(10, 80,
                     QString("Kinetic Energy: %1").arg(totalKineticEnergy));
    painter.drawText(10, 100,
                     QString("Potential Energy: %1").arg(totalPotentialEnergy));

    painter.drawText(10, 120,
                     QString("Total Energy: %1").arg(totalKineticEnergy + totalPotentialEnergy));   
}

void Renderer::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);
  m_width = event->size().width();
  m_height = event->size().height();
  rebuildScreenPoints();
  update();
}
