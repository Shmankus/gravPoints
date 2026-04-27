#include "Renderer.h"
#include "structs.h"
#include <QApplication>
#include <atomic>
#include <chrono>
#include <cmath>
#include <iostream>
#include <mutex>
#include <random>
#include <thread>
std::mutex pointsMutex;
std::atomic<bool> running(true);

constexpr float kGravityStrength = 100.0f;
constexpr float kSofteningSquared = 1.0f;

int totalPoints =
    0; // For future use, to track total number of points in the system

float totalKineticEnergy =
    0.0f; // For future use, to track total kinetic energy in the system
float totalPotentialEnergy =
    0.0f; // For future use, to track total potential energy in the system

// collide circle radius based on mass
bool isColliding(Point *a, Point *b) {
  float dx = a->x - b->x;
  float dy = a->y - b->y;
  float distanceSquared = (dx * dx) + (dy * dy);
  float radiusSum = a->radius + b->radius;

  return distanceSquared <= (radiusSum * radiusSum);
}

void resolveCollision(Point &a, Point &b) {

  float dx = b.x - a.x;
  float dy = b.y - a.y;
  float distanceSquared = dx * dx + dy * dy;
  float minDistance = a.radius + b.radius;

  if (distanceSquared > minDistance * minDistance) {
    return;
  }

  float distance = std::sqrt(distanceSquared);
  float normalX = 1.0f;
  float normalY = 0.0f;

  if (distance > 0.0001f) {
    normalX = dx / distance;
    normalY = dy / distance;
  }

  float overlap = minDistance - distance;
  if (overlap > 0.0f) {
    float totalMass = a.mass + b.mass;
    float aShare = b.moveable ? (b.mass / totalMass) : 0.0f;
    float bShare = a.moveable ? (a.mass / totalMass) : 0.0f;

    if (!a.moveable && b.moveable) {
      bShare = 1.0f;
    } else if (a.moveable && !b.moveable) {
      aShare = 1.0f;
    }

    if (a.moveable) {
      a.x -= normalX * overlap * aShare;
      a.y -= normalY * overlap * aShare;
    }
    if (b.moveable) {
      b.x += normalX * overlap * bShare;
      b.y += normalY * overlap * bShare;
    }
  }

  float relativeVelX = b.xVel - a.xVel;
  float relativeVelY = b.yVel - a.yVel;
  float velocityAlongNormal = relativeVelX * normalX + relativeVelY * normalY;

  if (velocityAlongNormal >= 0.0f) {
    return;
  }

  float inverseMassA = a.moveable ? 1.0f / a.mass : 0.0f;
  float inverseMassB = b.moveable ? 1.0f / b.mass : 0.0f;
  float inverseMassSum = inverseMassA + inverseMassB;
  if (inverseMassSum <= 0.0f) {
    return;
  }

  float impulse = -(2.0f * velocityAlongNormal) / inverseMassSum;
  float impulseX = impulse * normalX;
  float impulseY = impulse * normalY;

  if (a.moveable) {
    a.xVel -= impulseX * inverseMassA * a.energyLossFactor;
    a.yVel -= impulseY * inverseMassA * a.energyLossFactor;
  }
  if (b.moveable) {
    b.xVel += impulseX * inverseMassB * a.energyLossFactor;
    b.yVel += impulseY * inverseMassB * a.energyLossFactor;
  }

  a.collided = true;
  b.collided = true;
}

void handleWallCollision(Point &point) {
  if (point.x - point.radius < 0.0f) {
    point.x = point.radius;
    point.xVel = std::abs(point.xVel) * point.energyLossFactor;
  } else if (point.x + point.radius > screenspace::width) {
    point.x = screenspace::width - point.radius;
    point.xVel = -std::abs(point.xVel) * point.energyLossFactor;
  }

  if (point.y - point.radius < 0.0f) {
    point.y = point.radius;
    point.yVel = std::abs(point.yVel) * point.energyLossFactor;
  } else if (point.y + point.radius > screenspace::height) {
    point.y = screenspace::height - point.radius;
    point.yVel = -std::abs(point.yVel) * point.energyLossFactor;
  }
}

void generateMovingPoints(Point *points, int numPoints, Renderer *renderer) {

  std::uniform_int_distribution<> disX(0, screenspace::width);
  std::uniform_int_distribution<> disY(0, screenspace::height);

  while (running) {
    auto start = std::chrono::steady_clock::now();

    totalKineticEnergy = 0.0f;   // Reset total kinetic energy for this frame
    totalPotentialEnergy = 0.0f; // Reset total potential energy for this frame

    for (int i = 0; i < numPoints; ++i) {
      points[i].collided = false;
      points[i].gravity = 0.0f;
      points[i].potential = 0.0f;
      points[i].kinetic = 0.0f;
    }

    for (int i = 0; i < numPoints; ++i) {

      if (points[i].destroyed)
        continue; // Skip destroyed points

      for (int j = i + 1; j < numPoints; ++j) {
        if (points[j].destroyed)
          continue;

        if (isColliding(&points[i], &points[j])) {
          resolveCollision(points[i], points[j]);
        }

        float dx = points[j].x - points[i].x;
        float dy = points[j].y - points[i].y;
        float distSq = dx * dx + dy * dy + kSofteningSquared;
        float dist = std::sqrt(distSq);
        float invDistCubed = 1.0f / (distSq * dist);
        float pairPotential =
            -kGravityStrength * points[i].mass * points[j].mass / dist;

        if (points[i].moveable) {
          float accelScale = kGravityStrength * points[j].mass * invDistCubed;
          points[i].xVel += accelScale * dx;
          points[i].yVel += accelScale * dy;
          points[i].gravity += kGravityStrength * points[j].mass / distSq;
        }

        if (points[j].moveable) {
          float accelScale = kGravityStrength * points[i].mass * invDistCubed;
          points[j].xVel -= accelScale * dx;
          points[j].yVel -= accelScale * dy;
          points[j].gravity += kGravityStrength * points[i].mass / distSq;
        }

        points[i].potential += 0.5f * pairPotential;
        points[j].potential += 0.5f * pairPotential;
        totalPotentialEnergy += pairPotential;

        // Collision handling, destroy points based on mass
        // if (!points[i].destroyed && !points[j].destroyed &&
        //     isColliding(points[i], points[j])) {

        //   // delete the smaller one
        //   if (points[i].mass < points[j].mass) {
        //     points[i].destroyed = true;
        //     points[j].mass += points[i].mass; // Absorb mass
        //     break;
        //   } else if (points[j].mass == points[i].mass) {
        //     int randPoint = std::rand() % 2;
        //     if (randPoint == 0) {
        //       points[i].destroyed = true;
        //       points[j].mass += points[i].mass; // Absorb mass
        //       break;
        //     } else {
        //       points[j].destroyed = true;
        //       points[i].mass += points[j].mass; // Absorb mass
        //       break;
        //     }
        //   }
        // }
      }

      // Update positions based on velocity

      points[i].kinetic = 0.5f * points[i].mass *
                          (points[i].xVel * points[i].xVel +
                           points[i].yVel * points[i].yVel); // For future use
      totalKineticEnergy +=
          points[i].kinetic; // For future use, accumulate total kinetic energy
      points[i].x += points[i].xVel;
      points[i].y += points[i].yVel;
      handleWallCollision(points[i]);
    }

    auto end = std::chrono::steady_clock::now();

    auto duration =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    if (duration.count() < 16) {
      std::this_thread::sleep_for(
          std::chrono::milliseconds(16 - duration.count())); // Cap at ~60 FPS
    }

    renderer->updateSimTime(duration.count());
    renderer->updateEnergy(
        totalKineticEnergy,
        totalPotentialEnergy); // For future use, update energy display
  }
}

int main(int argc, char *argv[]) {

  std::srand(time(0));
  QApplication app(argc, argv);

  Renderer window;

  Point points[NUM_POINTS];

  // for (int i = 0; i < NUM_POINTS; ++i) {
  //  points[i] = Point{.x       = float(std::rand() % screenspace::width),
  //                 .y       = float(std::rand() % screenspace::height),
  //                 .z       = 0,
  //                 .gravity = 0.0f,
  //                 .xVel    = 0.0f,
  //                 .yVel    = 0.0f,
  //                 .mass    = std::rand() / float(RAND_MAX) * 0.5f + 0.00001f,
  //                 .radius  = std::rand() / float(RAND_MAX) * 5.0f + 1.0f};
  // }

  // cluster 1
  for (int i = 0; i < NUM_POINTS / 2; ++i) {
    float radius;
    float x;
    float y;

    while (true) {
      radius = std::rand() / float(RAND_MAX) * 5.0f + 1.0f;
      x = float(std::rand() % screenspace::width / 3);
      y = float(std::rand() % screenspace::height / 3);
      bool collision = false;

      for (int j = 0; j < i; j++) {

        Point tempPoint = Point{.x = x,
                                .y = y,
                                .z = 0,
                                .gravity = 0.0f,
                                .xVel = 0.0f,
                                .yVel = 0.0f,
                                .mass = 0.0f,
                                .radius = radius};
        if (isColliding(&tempPoint, &points[j])) {
          collision = true;
          break;
        }
      }

      if (!collision)
        break; // If no collision, we can place the point
    }
    points[i] = Point{.x = x,
                      .y = y,
                      .z = 0,
                      .gravity = 0.0f,
                      .xVel = 0.0f,
                      .yVel = 0.0f,
                      .mass = std::rand() / float(RAND_MAX) * 0.5f + 0.00001f,
                      .radius = radius,
                      .moveable = true};

    std::cout << "Total Points Placed: " << i + 1 << std::endl;
  }

  // cluster 2
  for (int i = NUM_POINTS / 2; i < NUM_POINTS; ++i) {
    float radius;
    float x;
    float y;

    while (true) {
      radius = std::rand() / float(RAND_MAX) * 5.0f + 1.0f;
      x = float(std::rand() % screenspace::width / 3) + screenspace::width / 2;
      y = y = float(std::rand() % screenspace::height / 3) +
              screenspace::height / 2;

      bool collision = false;

      for (int j = 0; j < i; j++) {

        Point tempPoint = Point{.x = x,
                                .y = y,
                                .z = 0,
                                .gravity = 0.0f,
                                .xVel = 0.0f,
                                .yVel = 0.0f,
                                .mass = 0.0f,
                                .radius = radius};
        if (isColliding(&tempPoint, &points[j])) {
          collision = true;
          break;
        }
      }

      if (!collision)
        break; // If no collision, we can place the point
    }
    points[i] = Point{.x = x,
                      .y = y,
                      .z = 0,
                      .gravity = 0.0f,
                      .xVel = 0.0f,
                      .yVel = 0.0f,
                      .mass = std::rand() / float(RAND_MAX) * 0.5f + 0.00001f,
                      .radius = radius,
                      .moveable = true};

    std::cout << "Total Points Placed: " << i + 1 << std::endl;
  }

  // points[0] = Point{
  //     .x = screenspace::width / 2,
  //     .y = screenspace::height / 2,
  //     .z = 0,
  //     .gravity = 10.0, // Strong attraction for the first point
  //     .xVel = 0.0f,
  //     .yVel = 0.0f,
  //     .mass = 0.5f,
  //     .radius = 10.0f, // Larger radius for the central point
  //     .destroyed = false,
  //     .moveable = true // The central point is immovable
  // };

  // points[1] = Point{
  //     .x = screenspace::width / 2 + 200,
  //     .y = screenspace::height / 2,
  //     .z = 0,
  //     .gravity = 1.0, // Normal attraction for the second point
  //     .xVel = 0.0f,
  //     .yVel = 0.5f,
  //     .mass = 0.00001f,
  //     .radius = 5.0f, // Smaller radius for the second point
  //     .destroyed = false,
  //     .moveable = true // The second point is moveable
  // };

  // points[0] = Point{
  //     .x = screenspace::width / 2,
  //     .y = screenspace::height / 2,
  //     .z = 0,
  //     .gravity = 10.0, // Strong attraction for the first point
  //     .xVel = 0.0f,
  //     .yVel = 0.0f,
  //     .mass = 1.0f,
  //     .destroyed = false,
  //     .moveable = false // The central point is immovable
  // };

  // points[1] = Point{
  //     .x = screenspace::width / 2 + 100,
  //     .y = screenspace::height / 2,
  //     .z = 0,
  //     .gravity = 1.0, // Normal attraction for the second point
  //     .xVel = 0.4f,
  //     .yVel = 1.0f,
  //     .mass = 0.5f,
  //     .destroyed = false,
  //     .moveable = true // The second point is moveable
  // };

  std::thread t(generateMovingPoints, points, NUM_POINTS, &window);
  t.detach();

  // Give the renderer a pointer so it always reads the latest data
  window.setPoints(points, NUM_POINTS);

  window.setWindowTitle("Random Qt Points");
  window.show();

  int result = app.exec();
  running = false;
  return result;
}
