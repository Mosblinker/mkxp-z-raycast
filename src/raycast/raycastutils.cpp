#include "raycastutils.h"
#include <cmath>
#include <cstdlib>
#include "bitmap.h"
#include "etc.h"
#include <vector>
#include "exception.h"
#include <cstdio>
#include <cstdarg>
#include <string>
#include <random>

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

std::string formatString(const char *format, ...){
	va_list args1;
    va_start(args1, format);
    va_list args2;
    va_copy(args2, args1);

	// Get the exact length needed
	int length = vsnprintf(nullptr, 0, format, args1);
	va_end(args1);

	if (length <= 0){
		va_end(args2);
		return "";
	}

	// Allocate the exact length
	std::string str (static_cast<std::size_t>(length), '\0');
	vsnprintf(&str[0], static_cast<std::size_t>(length)+1, format, args2);
	va_end(args2);
	return str;
}

int getRGBIntFromHSL(double n1, double n2, double hue){
	if (hue > 1.0)
		hue -= 1.0;
	else if (hue < 0)
		hue += 1.0;
	
	double value;
	double sixth = 1/6.0;
	if (hue < sixth)
		value = n1 + (n2 - n1) * 6.0 * hue;
	else if (hue < 0.5)
		value = n2;
	else if (hue < 0.5+sixth)
		value = n1 + (n2 - n1) * (2/3.0 - hue) * 6.0;
	else
		value = n1;
		
	return std::min(std::max(int(value * 255.0 + 0.5),0),255);
}

Uint32 shiftHSL(Uint32 color, double h, double s, double l){
	Uint32 a = color & 0xFF000000;
	if (a == 0)
		return color;
	int r = color & 0xFF;
	int g = (color >> 8) & 0xFF;
	int b = (color >> 16) & 0xFF;
	double rD = r / 255.0;
	double gD = g / 255.0;
	double bD = b / 255.0;
	
	// Convert RGB to HSL
	double max = std::max(std::max(rD,gD),bD);
	double min = std::min(std::min(rD,gD),bD);
	
	double light = (max + min) / 2.0;
	double sat, hue;
	if (max == min){
		sat = 0;
		hue = 0;
	} else {
		double delta = max - min;
		if (light <= 0.5)
			sat = delta / (max+min);
		else
			sat = delta / (2.0 - max - min);
		
		if (rD == max){
			hue = (gD - bD) / delta;
			if (gD < bD)
				hue += 6;
		}
		else if (gD == max)
			hue = 2 + (bD - rD) / delta;
		else
			hue = 4 + (rD - gD) / delta;
	}
	
	hue /= 6.0;
	
	hue += (h / 360.0);
	hue -= std::floor(hue);
	
	sat = std::max(std::min(sat*s, 1.0), 0.0);
	
	if (l < 0.0)
		light = light * (1.0 + l);
	else if (l > 0.0)
		light = light + (1.0 - light) * l;
	
	// Convert HSL to RGB
	if (sat == 0){
		r = std::min(std::max(int(light*255.0+0.5),0),255);
		g = r;
		b = r;
	} else {
		double m2;
		if (light < 0.5)
			m2 = light * (1.0 + sat);
		else
			m2 = light + sat - (light * sat);
		double m1 = (light / 0.5) - m2;
		
		double third = 1/3.0;
		r = getRGBIntFromHSL(m1, m2, hue + third);
		g = getRGBIntFromHSL(m1, m2, hue);
		b = getRGBIntFromHSL(m1, m2, hue - third);
	}
	
	return a | (r & 0xFF) | ((g & 0xFF) << 8) | ((b & 0xFF) << 16);
}

Uint32 getPixel(int x, int y, int w, int h, const std::vector<Uint32> &pixels){
	if (x < 0 || x >= w || y < 0 || y >= h)
		throw Exception(Exception::ArgumentError, "Pixel (%d, %d) out of bounds for size %d x %d",x,y,w,h);
	int i = x + y*w;
	if (i >= pixels.size())
		throw Exception(Exception::RuntimeError, "Size Mismatch (%d x %d != %d) in getPixel(x,y,w,h,pixels)",w,h,pixels.size());
	return pixels.at(x + y*w);
}

static std::mt19937_64& getRNG(){
	static thread_local std::mt19937_64 rng([](){
		return std::random_device{}();
	}());
	return rng;
}

double randDouble(double min, double max){
	if (min > max){
		double temp = min;
		min = max;
		max = temp;
	}
	if (min == max)
		return min;
	static thread_local std::uniform_real_distribution<double> dist(min, max);
	return dist(getRNG());
}

double randDouble(){
	return randDouble(0.0,1.0);
}

int randInt(int min, int max){
	if (min > max){
		int temp = min;
		min = max;
		max = temp;
	}
	if (min == max)
		return min;
	static thread_local std::uniform_int_distribution<int> dist(min, max);
	return dist(getRNG());
}

int randInt(int max){
	return randInt(0,max);
}

bool getIntFlag(unsigned int flags, unsigned int flag){
	return (flags & flag) != 0;
}

void setIntFlag(unsigned int &flags, unsigned int flag, bool value){
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
}

unsigned int getRaycastControlFlags(bool collision, bool firstHit){
	unsigned int flags = 0;
	setIntFlag(flags,0x00000001,collision);
	setIntFlag(flags,0x00000002,firstHit);
	return flags;
}