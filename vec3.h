#pragma once

const double kPi = 3.14159265358979323846;
inline double Radians(double deg) { return deg * kPi / 180.0; }

struct vec3 {
    double e[3];
    vec3() : e{0,0,0} {}
    vec3(double x, double y, double z) : e{x,y,z} {}
    double x() const { return e[0]; }
    double y() const { return e[1]; }
    double z() const { return e[2]; }
    vec3 operator+(const vec3& o) const { return {e[0]+o.e[0], e[1]+o.e[1], e[2]+o.e[2]}; }
    vec3 operator-(const vec3& o) const { return {e[0]-o.e[0], e[1]-o.e[1], e[2]-o.e[2]}; }
    vec3 operator*(double s) const { return {e[0]*s, e[1]*s, e[2]*s}; }
    vec3 operator-() const { return {-e[0], -e[1], -e[2]}; }
};
