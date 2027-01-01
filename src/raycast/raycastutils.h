/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/
#ifndef RAYCASTUTILS_H
#define RAYCASTUTILS_H
#pragma once
#include "bitmap.h"
#include "etc.h"
#include <vector>
#include <string>

#ifndef M_PI
# define M_PI 3.14159265358979323846
#endif

#ifndef M_2_PI
# define M_2_PI 6.28318530717958647692
#endif

#ifndef M_PI_2
# define M_PI_2 1.57079632679489661923
#endif

#ifndef M_PI_4
# define M_PI_4 0.785398163397448309615
#endif

#ifndef M_PI_8
# define M_PI_8 0.3926990816987241548075
#endif

#ifndef M_SQRT2
# define M_SQRT2 1.41421356237309504880
#endif

double floatMod(double a, double b);

double angleToRadians(double a);

double radiansToAngle(double r);

Bitmap* getMissingTexture(int width, int height);

Color changeBrightness(const Color &color, double brightness, bool hasAlpha = false);

void rotateVector(double &x, double &y, double r);

struct Vec2D{
	
	double x;
	double y;
	
	Vec2D();
	
	Vec2D(double x, double y);
	
	Vec2D(const Vec2D &value);
	
	bool operator==(const Vec2D &value) const;
	
	bool operator!=(const Vec2D &value) const;
	
	Vec2D &operator+=(const Vec2D &value);
	
	Vec2D &operator-=(const Vec2D &value);
	
	Vec2D &operator*=(const Vec2D &value);
	
	Vec2D &operator/=(const Vec2D &value);
	
	Vec2D operator+(const Vec2D &value) const;
	
	Vec2D operator-(const Vec2D &value) const;
	
	Vec2D operator*(const Vec2D &value) const;
	
	Vec2D operator/(const Vec2D &value) const;
	
	void rotate(double r);
	
};

Vec2 rotateVector(const Vec2 &vector, double r);

std::string formatString(const char *format, ...);

inline std::string boolToString(bool value){
	return (value) ? "true" : "false";
};

double randDouble();

double randDouble(double min, double max);

int randInt(int min, int max);

int randInt(int max);

int getRGBIntFromHSL(double n1, double n2, double hue);

Uint32 shiftHSL(Uint32 color, double h, double s, double l);

Uint32 getPixel(int x, int y, int w, int h, const std::vector<Uint32> &pixels);

bool getIntFlag(unsigned int flags, unsigned int flag);

void setIntFlag(unsigned int &flags, unsigned int flag, bool value);

unsigned int getRaycastControlFlags(bool collision = false, bool firstHit = false);

#endif