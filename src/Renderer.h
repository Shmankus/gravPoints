#pragma once
#include "structs.h"
#include <QTimer>
#include <QWidget>
#include <vector>
extern std::mutex pointsMutex; // Mutex to protect access to points data
class Renderer : public QWidget {
  Q_OBJECT

public:
  explicit Renderer(QWidget *parent = nullptr);
  void setPoints(Point *pts, int count); // replaces drawPoints
  void updateSimTime(int delta);         // for future simulation timing
  void updateEnergy(float kinetic, float potential); // for future energy display

protected:
  void paintEvent(QPaintEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;

private:
  Point *m_pointData = nullptr; // pointer to shared array (no copy)
  int m_numPoints = 0;
  std::vector<Point> m_points; // scaled screen positions for painting
  int m_width = screenspace::width;
  int m_height = screenspace::height;

  void rebuildScreenPoints(); // recalculates m_points from m_pointData

  int frameTime = 0; // for future FPS calculation
  int simTime = 0;   // for future simulation timing

  float totalKineticEnergy = 0.0f; // For future use, to track total kinetic energy in the system
  float totalPotentialEnergy = 0.0f; // For future use, to track

  bool destroyed = false; // Flag to indicate if the renderer is destroyed
};