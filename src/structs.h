
#ifndef STRUCTS_H
#define STRUCTS_H



struct Point {
    float x;   // was int
    float y;   // was int
  int z;
  float gravity;

  float xVel;
  float yVel;

  float mass;

  float radius;

  bool destroyed = false;

  bool moveable = true; // For future use, currently all points are moveable

  bool collided = false; // For future use, to track if this point has collided in the current frame

  float potential = 0.0f; // For future use, to track gravitational potential
  float kinetic = 0.0f;   // For future use, to track kinetic energy

  float energyLossFactor = 0.10f;
};

namespace screenspace {
constexpr int width = 1920;
constexpr int height = 1080;
}; // namespace screenspace

const int NUM_POINTS = 1000;

#endif // STRUCTS_H