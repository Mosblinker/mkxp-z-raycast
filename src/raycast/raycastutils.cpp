#include "raycastutils.h"
#include <cmath>
#include <cstdlib>
#include "bitmap.h"
#include "etc.h"

double floatMod(double a, double b){
	int q = floor(a / b);
	return a - q * b;
}

double angleToRadians(double a){
	return a * M_PI / 180.0;
}

double radiansToAngle(double r){
	return floatMod(360.0 + (r * 180.0 / M_PI),360.0);
}

Bitmap* getMissingTexture(int width, int height){
	Bitmap *img = new Bitmap(width,height);
	Color black(0,0,0,255);
	img->fillRect(0,0,width,height,black.norm);
	Color magenta(255,0,255,255);
	int squareW = (int) ceil(width / 8.0);
	int squareH = (int) ceil(height / 8.0);
	for (int i = 0; i < 8; i++){
		int y = i*squareH;
		if (y >= height)
			break;
		for (int x = i % 2; x < 8; x+=2){
			img->fillRect(x*squareW, y, squareW, squareH, magenta.norm);
		}
	}
	return img;
}

Color changeBrightness(const Color &color, double brightness, bool hasAlpha){
	double a = (hasAlpha) ? color.alpha : 255.0;
	if (brightness >= 1.0)
		return Color(color.red, color.green, color.blue, a);
	if (brightness <= 0.0)
		return Color(0.0,0.0,0.0,a);
	return Color(color.red*brightness,color.green*brightness,color.blue*brightness,a);
}

void rotateVector(double &x, double &y, double r){
	double s = sin(r);
	double c = cos(r);
	double temp = x;
	x = x*c+y*s;
	y = temp*-s+y*c;
}

Vec2D::Vec2D() : x(0.0), y(0.0) {}

Vec2D::Vec2D(double x, double y) : x(x), y(y) {}

Vec2D::Vec2D(const Vec2D &value) : x(value.x), y(value.y) {}

bool Vec2D::operator==(const Vec2D &value) const{
	return x == value.x && y == value.y;
}

bool Vec2D::operator!=(const Vec2D &value) const{
	return !(*this == value);
}

Vec2D &Vec2D::operator+=(const Vec2D &value){
	x += value.x;
	y += value.y;
	return *this;
}

Vec2D &Vec2D::operator-=(const Vec2D &value){
	x -= value.x;
	y -= value.y;
	return *this;
}

Vec2D &Vec2D::operator*=(const Vec2D &value){
	x *= value.x;
	y *= value.y;
	return *this;
}

Vec2D &Vec2D::operator/=(const Vec2D &value){
	x /= value.x;
	y /= value.y;
	return *this;
}

Vec2D Vec2D::operator+(const Vec2D &value) const{
	return Vec2D(x+value.x, y+value.y);
}
	
Vec2D Vec2D::operator-(const Vec2D &value) const{
	return Vec2D(x-value.x, y-value.y);
}

Vec2D Vec2D::operator*(const Vec2D &value) const{
	return Vec2D(x*value.x, y*value.y);
}

Vec2D Vec2D::operator/(const Vec2D &value) const{
	return Vec2D(x/value.x, y/value.y);
}

void Vec2D::rotate(double r){
	rotateVector(x,y,r);
}

Vec2 rotateVector(const Vec2 &vector, double r){
	double s = sin(r);
	double c = cos(r);
	return Vec2(float(vector.x*c+vector.y*s),float(vector.x*-s+vector.y*c));
}