#include "raycast.h"
#include <cmath>
#include <cstdlib>
#include "bitmap.h"
#include "etc.h"
#include <vector>
#include <cstring>
#include <ruby.h>
#include "exception.h"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_rect.h>
#include <SDL_surface.h>
#include <string>
#include <unordered_map>

#ifndef M_PI
# define M_PI 3.14159265358979323846
#endif

#ifndef M_2_PI
# define M_2_PI (M_PI*2.0)
#endif

#ifndef M_PI_2
# define M_PI_2 (M_PI/2.0)
#endif

#ifndef M_PI_4
# define M_PI_4 (M_PI/4.0)
#endif

#ifndef M_PI_8
# define M_PI_8 (M_PI/8.0)
#endif

#ifndef ONE_SIXITH
# define ONE_SIXITH (1/60.0)
#endif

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
	double s = sin(r);
	double c = cos(r);
	double temp = x;
	x = x*c+y*s;
	y = temp*-s+y*c;
}

Vec2 rotateVector(const Vec2 &vector, double r){
	double s = sin(r);
	double c = cos(r);
	return Vec2(float(vector.x*c+vector.y*s),float(vector.x*-s+vector.y*c));
}

RaycastSpriteControls::RaycastSpriteControls(){
	rubySelf = Qnil;
}

void RaycastSpriteControls::initFromArray(const VALUE &arr, const char* type, int minLength){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < minLength)
		rb_raise(rb_eArgError, "corrupted %s marshal data", type);
	flags = NUM2INT(rb_ary_entry(arr, 0));
	opacity = NUM2DBL(rb_ary_entry(arr, 1));
	scaleX = NUM2DBL(rb_ary_entry(arr, 2));
	scaleY = NUM2DBL(rb_ary_entry(arr, 3));
	z = NUM2DBL(rb_ary_entry(arr, 4));
}

int RaycastSpriteControls::getFlags() const{
	return flags;
}

void RaycastSpriteControls::setFlags(int flags){
	this->flags = flags;
}

bool RaycastSpriteControls::isFlagSet(int flag) const{
	return (flags & flag) != 0;
}

void RaycastSpriteControls::setFlag(int flag, bool value){
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
}

bool RaycastSpriteControls::getXor() const{
	return isFlagSet(0x00000001);
}

void RaycastSpriteControls::setXor(bool value){
	setFlag(0x00000003,value);
}

bool RaycastSpriteControls::isXorSet() const{
	return isFlagSet(0x00000002);
}

void RaycastSpriteControls::clearXor(){
	setFlag(0x00000002,false);
}

bool RaycastSpriteControls::getNegated() const{
	return isFlagSet(0x00000004);
}

void RaycastSpriteControls::setNegated(bool value){
	setFlag(0x0000000C,value);
}

bool RaycastSpriteControls::isNegatedSet() const{
	return isFlagSet(0x00000008);
}

void RaycastSpriteControls::clearNegated(){
	setFlag(0x00000008,false);
}

void RaycastSpriteControls::setOpacity(double value){
	if (value < 0 || value > 255)
		throw Exception(Exception::ArgumentError, "Opacity must be between 0 and 255");
	opacity = value;
	setFlag(0x00000010, true);
}

double RaycastSpriteControls::getOpacity() const{
	return opacity;
}

bool RaycastSpriteControls::isOpacitySet() const{
	return isFlagSet(0x00000010);
}

void RaycastSpriteControls::clearOpacity(){
	setFlag(0x00000010, false);
}

void RaycastSpriteControls::setScaleX(double value){
	scaleX = value;
	setFlag(0x00000020, true);
}

double RaycastSpriteControls::getScaleX() const{
	return scaleX;
}

bool RaycastSpriteControls::isScaleXSet() const{
	return isFlagSet(0x00000020);
}

void RaycastSpriteControls::clearScaleX(){
	setFlag(0x00000020, false);
}

bool RaycastSpriteControls::isHorizFlipped() const{
	return isScaleXSet() && scaleX < 0;
}

void RaycastSpriteControls::setScaleY(double value){
	scaleY = value;
	setFlag(0x00000040, true);
}

double RaycastSpriteControls::getScaleY() const{
	return scaleY;
}

bool RaycastSpriteControls::isScaleYSet() const{
	return isFlagSet(0x00000040);
}

void RaycastSpriteControls::clearScaleY(){
	setFlag(0x00000040, false);
}

bool RaycastSpriteControls::isVertFlipped() const{
	return isScaleYSet() && scaleY < 0;
}

void RaycastSpriteControls::setScale(double x, double y){
	setScaleX(x);
	setScaleY(y);
}

void RaycastSpriteControls::setScale(double scale){
	setScale(scale,scale);
}

void RaycastSpriteControls::setZ(double value){
	z = value;
	setFlag(0x00000080, true);
}

double RaycastSpriteControls::getZ() const{
	return z;
}

bool RaycastSpriteControls::isZSet() const{
	return isFlagSet(0x00000080);
}

void RaycastSpriteControls::clearZ(){
	setFlag(0x00000080, false);
}

VALUE RaycastSpriteControls::spriteToArray(VALUE arr){
	if (NIL_P(arr))
		arr = rb_ary_new();
	rb_ary_push(arr, rb_fix_new(flags));
	rb_ary_push(arr, rb_float_new(opacity));
	rb_ary_push(arr, rb_float_new(scaleX));
	rb_ary_push(arr, rb_float_new(scaleY));
	rb_ary_push(arr, rb_float_new(z));
	return arr;
}

VALUE RaycastSpriteControls::toRubyArray(){
	return toRubyArray(rb_ary_new());
}

RaycastSpritePath::RaycastSpritePath(const std::string &path, int directions, int frames){
	this -> path = std::string(path);
	setDirections(directions);
	setFrameCount(frames);
}

RaycastSpritePath::RaycastSpritePath(const char* path, int directions, int frames){
	this -> path = std::string(path);
	setDirections(directions);
	setFrameCount(frames);
}

RaycastSpritePath::RaycastSpritePath(const VALUE &arr){
	initFromArray(arr,"RaycastSpritePath",9);
	VALUE str = rb_ary_entry(arr, 5);
	Check_Type(str, T_STRING);
	this -> path = std::string(RSTRING_PTR(str), RSTRING_LEN(str));
	this -> frames = NUM2INT(rb_ary_entry(arr, 6));
	this -> directions = NUM2INT(rb_ary_entry(arr, 7));
	
	durations.resize(frames, ONE_SIXITH);
	VALUE dur = rb_ary_entry(arr, 8);
	Check_Type(dur, T_ARRAY);
	long len = RARRAY_LEN(dur);
	
	for (int i = 0; i < len && i < frames; i++)
		durations.at(i) = NUM2DBL(rb_ary_entry(dur, i));
}

RaycastSpritePath::RaycastSpritePath(const RaycastSpritePath &path){
	setFlags(path.getFlags());
	setOpacity(path.getOpacity());
	setScale(path.getScaleX(),path.getScaleY());
	setZ(path.getZ());
	this -> path = std::string(path.getPath());
	this -> directions = path.getDirections();
	setFrameCount(path.getFrameCount());
	for (int i = 0; i < frames; i++)
		durations.at(i) = path.getDuration(i);
}

RaycastSpritePath::RaycastSpritePath() : RaycastSpritePath(""){
	
}

std::string RaycastSpritePath::getPath() const{
	return std::string(path);
}

void RaycastSpritePath::setPath(const std::string &path){
	this -> path = std::string(path);
}

void RaycastSpritePath::setPath(const char* path){
	this -> path = std::string(path);
}

void RaycastSpritePath::setDirections(int dir){
	if (dir <= 0)
		throw Exception(Exception::ArgumentError, "Directions must be a positive, non-zero power of two");
	int bits = 0;
	for (int i = 0; i < sizeof(int); i++){
		int mask = 1 << i;
		if ((dir & mask) != 0)
			bits++;
		if (bits > 1)
			throw Exception(Exception::ArgumentError, "Directions must be a positive, non-zero power of two");
	}
	this -> directions = dir;
}

int RaycastSpritePath::getDirections() const{
	return directions;
}

void RaycastSpritePath::setFrameCount(int size){
	if (size <= 0)
		throw Exception(Exception::ArgumentError, "Frame count must be a positive, non-zero integer");
	this -> frames = size;
	durations.resize(frames, ONE_SIXITH);
}

int RaycastSpritePath::getFrameCount() const{
	return frames;
}

double RaycastSpritePath::getDuration(int index) const{
	if (index < 0 || index >= frames)
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,frames);
	return durations.at(index);
}

void RaycastSpritePath::setDuration(int index, double duration){
	if (index < 0 || index >= frames)
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,frames);
	if (duration <= 0)
		throw Exception(Exception::ArgumentError, "Duration must be a positive, non-zero value");
	durations.at(index) = duration;
}

VALUE RaycastSpritePath::toRubyArray(){
	return toRubyArray(rb_ary_new());
}

VALUE RaycastSpritePath::toRubyArray(VALUE arr){
	arr = spriteToArray(arr);
	rb_ary_push(arr, rb_str_new_cstr(path.c_str()));
	rb_ary_push(arr, rb_fix_new(frames));
	rb_ary_push(arr, rb_fix_new(directions));
	VALUE dur = rb_ary_new();
	for (int i = 0; i < frames; i++){
		rb_ary_push(dur, rb_float_new(durations.at(i)));
	}
	rb_ary_push(arr, dur);
	return arr;
}

RaycastObject::RaycastObject(double x,double y,double dir,double radius,int texture) : RaycastSpriteControls(){
	this -> x = x;
	this -> y = y;
	this -> dir = Vec2D(1.0,0.0);
	if (dir != 0.0 && floatMod(dir, M_2_PI) != 0.0)
		this->dir.rotate(dir);
	this -> radius = radius;
	this->texture = texture;
	hue = 0.0;
	saturation = 100.0;
	lightness = 0.0;
	setActive(true);
	setRedChannel(true);
	setGreenChannel(true);
	setBlueChannel(true);
}

RaycastObject::RaycastObject() : RaycastObject(0.0,0.0) {}

RaycastObject::RaycastObject(const RaycastObject &obj): RaycastObject(obj.getX(),obj.getY(),0.0,obj.getRadius(),obj.getTexture()){
	dir.x = obj.getDirX();
	dir.y = obj.getDirY();
	setFlags(obj.getFlags());
	setOpacity(obj.getOpacity());
	setScale(obj.getScaleX(),obj.getScaleY());
	setZ(obj.getZ());
	setHSL(obj.getHue(),obj.getSaturation(),obj.getLightness());
}

void RaycastObject::initFromArrayObj(const VALUE &arr, const char* type, int minLength){
	initFromArray(arr,type,minLength);
	
	x = NUM2DBL(rb_ary_entry(arr, 5));
	y = NUM2DBL(rb_ary_entry(arr, 6));
	dir.x = NUM2DBL(rb_ary_entry(arr, 7));
	dir.y = NUM2DBL(rb_ary_entry(arr, 8));
	radius = NUM2DBL(rb_ary_entry(arr, 9));
	texture = NUM2INT(rb_ary_entry(arr, 10));
	hue = NUM2DBL(rb_ary_entry(arr, 11));
	saturation = NUM2DBL(rb_ary_entry(arr, 12));
	lightness = NUM2DBL(rb_ary_entry(arr, 13));
}

RaycastObject::RaycastObject(const VALUE &arr) : RaycastSpriteControls(){
	initFromArrayObj(arr,"RaycastObject");
}

RaycastObject::~RaycastObject(){
	
}

void RaycastObject::setX(double x){
	this -> x = x;
}

double RaycastObject::getX() const{
	return x;
}

void RaycastObject::setY(double y){
	this -> y = y;
}

double RaycastObject::getY() const{
	return y;
}

void RaycastObject::setPosition(double x, double y){
	this -> x = x;
	this -> y = y;
}

int RaycastObject::getMapX() const{
	return (int)x;
}

int RaycastObject::getMapY() const{
	return (int)y;
}

void RaycastObject::setDirX(double x){
	dir.x = x;
}

double RaycastObject::getDirX() const{
	return dir.x;
}

void RaycastObject::setDirY(double y){
	dir.y = y;
}

double RaycastObject::getDirY() const{
	return dir.y;
}

void RaycastObject::setDirRad(double rad){
	rotate(getDirRad() - rad);
}

double RaycastObject::getDirRad() const{
	return atan2(dir.y,dir.x);
}

void RaycastObject::setDirAngle(double angle){
	setDirRad(angleToRadians(angle));
}

double RaycastObject::getDirAngle() const{
	return radiansToAngle(getDirRad());
}

void RaycastObject::rotate(double r){
	dir.rotate(r);
}

void RaycastObject::setActive(bool value){
	setFlag(0x00000100,value);
}

bool RaycastObject::getActive() const{
	return isFlagSet(0x00000100);
}

void RaycastObject::setRadius(double value){
	radius = value;
}

double RaycastObject::getRadius() const{
	return radius;
}

int RaycastObject::getTexture() const{
	return texture;
}

void RaycastObject::setTexture(int texture){
	this -> texture = texture;
}

void RaycastObject::setHue(double value){
	if (value < 0 || value > 360)
		throw Exception(Exception::ArgumentError, "Hue must be between 0 and 360");
	hue = value;
}

double RaycastObject::getHue() const{
	return hue;
}

void RaycastObject::setSaturation(double value){
	if (value < 0 || value > 200)
		throw Exception(Exception::ArgumentError, "Saturation must be between 0 and 200");
	saturation = value;
}

double RaycastObject::getSaturation() const{
	return saturation;
}

void RaycastObject::setLightness(double value){
	if (value < -255 || value > 255)
		throw Exception(Exception::ArgumentError, "Lightness must be between -255 and 255");
	lightness = value;
}

double RaycastObject::getLightness() const{
	return lightness;
}

void RaycastObject::setHSL(double h, double s, double l){
	if (h < 0 || h > 360)
		throw Exception(Exception::ArgumentError, "Hue must be between 0 and 360");
	if (s < 0 || s > 200)
		throw Exception(Exception::ArgumentError, "Saturation must be between 0 and 200");
	if (l < -255 || l > 255)
		throw Exception(Exception::ArgumentError, "Lightness must be between -255 and 255");
	hue = h;
	saturation = s;
	lightness = l;
}

void RaycastObject::setInverted(bool value){
	setFlag(0x00000200,value);
}

bool RaycastObject::getInverted() const{
	return isFlagSet(0x00000200);
}

void RaycastObject::setRotated(bool value){
	setFlag(0x00000400,value);
}

bool RaycastObject::getRotated() const{
	return isFlagSet(0x00000400);
}

void RaycastObject::setRedChannel(bool value){
	setFlag(0x00000800,value);
}

bool RaycastObject::getRedChannel() const{
	return isFlagSet(0x00000800);
}

void RaycastObject::setGreenChannel(bool value){
	setFlag(0x00001000,value);
}

bool RaycastObject::getGreenChannel() const{
	return isFlagSet(0x00001000);
}

void RaycastObject::setBlueChannel(bool value){
	setFlag(0x00002000,value);
}

bool RaycastObject::getBlueChannel() const{
	return isFlagSet(0x00002000);
}

RaycastObjectType RaycastObject::type(){
	return RAYCAST_OBJECT;
}

VALUE RaycastObject::toRubyArray(){
	return toRubyArray(rb_ary_new());
}

VALUE RaycastObject::toRubyArray(VALUE arr){
	return objToArray(arr);
}

VALUE RaycastObject::objToArray(VALUE arr){
	arr = spriteToArray(arr);
	rb_ary_push(arr, rb_float_new(x));
	rb_ary_push(arr, rb_float_new(y));
	rb_ary_push(arr, rb_float_new(dir.x));
	rb_ary_push(arr, rb_float_new(dir.y));
	rb_ary_push(arr, rb_float_new(radius));
	rb_ary_push(arr, rb_fix_new(texture));
	rb_ary_push(arr, rb_float_new(hue));
	rb_ary_push(arr, rb_float_new(saturation));
	rb_ary_push(arr, rb_float_new(lightness));
	return arr;
}

double RaycastHit::getDirRad() const{
	return atan2(dirY,dirX);
}

double RaycastHit::getDirAngle() const{
	return radiansToAngle(getDirRad());
}

void RaycastHit::setWallHit(int x, int y, int side){
	obj = nullptr;
	mapX = x;
	mapY = y;
	this->side = side;
}

void RaycastHit::setObjectHit(RaycastObject* obj){
	this-> obj = obj;
	mapX = obj->getMapX();
	mapY = obj->getMapY();
	side = -1;
}

bool RaycastHit::isWallHit() const{
	return !obj;
}

bool RaycastHit::isObjectHit() const{
	return !isWallHit();
}

RaycastLevelData::RaycastLevelData(int width, int height, double fr, double fg, double fb, double cr, double cg, double cb){
	w = width;
	h = height;
	this -> floorC = Color(fr,fg,fb);
	this -> ceilingC = Color(cr,cg,cb);
	int size = w*h;
	map.resize(size, 0);
	mapFlags.resize(size, 0x00000070);
	mapCollision.resize(size, 0);
	hue.resize(size, 0.0);
	saturation.resize(size, 100.0);
	lightness.resize(size, 0.0);
//	floor.resize(size, 0);
//	ceiling.resize(size, 0);
	rubySelf = Qnil;
	objArrRuby = Qnil;
}

RaycastLevelData::RaycastLevelData(int width, int height, const Color &floor, const Color &ceiling) : 
		RaycastLevelData(width,height,floor.red,floor.green,floor.blue,ceiling.red,ceiling.green,ceiling.blue){
	
}

RaycastLevelData::RaycastLevelData(int width, int height, int floor, int ceiling)  : 
		RaycastLevelData(width,height,(floor >> 16) & 0xFF,(floor >> 8) & 0xFF,floor & 0xFF,(ceiling >> 16) & 0xFF,(ceiling >> 8) & 0xFF,ceiling & 0xFF){
	
}

RaycastLevelData::~RaycastLevelData(){
	objects.clear();
}

int RaycastLevelData::width() const{
	return w;
}

int RaycastLevelData::height() const{
	return h;
}

int RaycastLevelData::size() const{
	return w * h;
}

Color RaycastLevelData::getFloorColor() const{
	return floorC;
}

void RaycastLevelData::setFloorColor(const Color &color){
	floorC = Color(color.red,color.green,color.blue);
}

void RaycastLevelData::setFloorColor(int color){
	floorC = Color((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

void RaycastLevelData::setFloorColor(unsigned char r, unsigned char g, unsigned char b){
	floorC = Color(r, g, b);
}

Color RaycastLevelData::getCeilingColor() const{
	return ceilingC;
}

void RaycastLevelData::setCeilingColor(const Color &color){
	ceilingC = Color(color.red,color.green,color.blue);
}

void RaycastLevelData::setCeilingColor(int color){
	ceilingC = Color((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

void RaycastLevelData::setCeilingColor(unsigned char r, unsigned char g, unsigned char b){
	ceilingC = Color(r, g, b);
}

bool RaycastLevelData::contains(int x, int y) const{
	return x >= 0 && x < w && y >= 0 && y < h;
}

int RaycastLevelData::getIndex(int x, int y, bool check) const{
	if (check && !contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	return y*w+x;
}

int RaycastLevelData::get(int x, int y) const{
	if (!contains(x,y))
		return 1;
	return map.at(getIndex(x,y));
}

void RaycastLevelData::set(int x, int y, int value){
	map.at(getIndex(x,y,true)) = value;
}

int RaycastLevelData::getFlags(int x, int y) const{
	if (!contains(x,y))
		return 0;
	return mapFlags.at(getIndex(x,y));
}

void RaycastLevelData::setFlags(int x, int y, int value){
	mapFlags.at(getIndex(x,y,true)) = value;
}

bool RaycastLevelData::getFlag(int x, int y, int flag) const{
	return (getFlags(x,y) & flag) != 0;
}

void RaycastLevelData::setFlag(int x, int y, int flag, bool value){
	if (!contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	int flags = getFlags(x,y);
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
	setFlags(x,y,flags);
}

bool RaycastLevelData::getHorizFlipped(int x, int y) const{
	return getFlag(x,y,0x00000001);
}

void RaycastLevelData::setHorizFlipped(int x, int y, bool value){
	setFlag(x,y,0x00000001,value);
}

bool RaycastLevelData::getVertFlipped(int x, int y) const{
	return getFlag(x,y,0x00000002);
}

void RaycastLevelData::setVertFlipped(int x, int y, bool value){
	setFlag(x,y,0x00000002,value);
}

bool RaycastLevelData::getInverted(int x, int y) const{
	return getFlag(x,y,0x00000004);
}

void RaycastLevelData::setInverted(int x, int y, bool value){
	setFlag(x,y,0x00000004,value);
}

bool RaycastLevelData::getRotated(int x, int y) const{
	return getFlag(x,y,0x00000008);
}

void RaycastLevelData::setRotated(int x, int y, bool value){
	setFlag(x,y,0x00000008,value);
}

bool RaycastLevelData::getRedChannel(int x, int y) const{
	return getFlag(x,y,0x00000010);
}

void RaycastLevelData::setRedChannel(int x, int y, bool value){
	setFlag(x,y,0x00000010,value);
}

bool RaycastLevelData::getGreenChannel(int x, int y) const{
	return getFlag(x,y,0x00000020);
}

void RaycastLevelData::setGreenChannel(int x, int y, bool value){
	setFlag(x,y,0x00000020,value);
}

bool RaycastLevelData::getBlueChannel(int x, int y) const{
	return getFlag(x,y,0x00000040);
}

void RaycastLevelData::setBlueChannel(int x, int y, bool value){
	setFlag(x,y,0x00000040,value);
}

void RaycastLevelData::setHue(int x, int y, double value){
	if (!contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	if (value < 0 || value > 360)
		throw Exception(Exception::ArgumentError, "Hue must be between 0 and 360");
	hue.at(getIndex(x,y)) = value;
}

double RaycastLevelData::getHue(int x, int y) const{
	if (!contains(x,y))
		return 0.0;
	return hue.at(getIndex(x,y));
}

void RaycastLevelData::setSaturation(int x, int y, double value){
	if (!contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	if (value < 0 || value > 200)
		throw Exception(Exception::ArgumentError, "Saturation must be between 0 and 200");
	saturation.at(getIndex(x,y)) = value;
}

double RaycastLevelData::getSaturation(int x, int y) const{
	if (!contains(x,y))
		return 100.0;
	return saturation.at(getIndex(x,y));
}

void RaycastLevelData::setLightness(int x, int y, double value){
	if (!contains(x,y))
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map %d x %d", x, y, w, h);
	if (value < -255 || value > 255)
		throw Exception(Exception::ArgumentError, "Lightness must be between -255 and 255");
	lightness.at(getIndex(x,y)) = value;
}

double RaycastLevelData::getLightness(int x, int y) const{
	if (!contains(x,y))
		return 0.0;
	return lightness.at(getIndex(x,y));
}

void RaycastLevelData::setHSL(int x, int y, double h, double s, double l){
	int index = getIndex(x,y,true);
	if (h < 0 || h > 360)
		throw Exception(Exception::ArgumentError, "Hue must be between 0 and 360");
	if (s < 0 || s > 200)
		throw Exception(Exception::ArgumentError, "Saturation must be between 0 and 200");
	if (l < -255 || l > 255)
		throw Exception(Exception::ArgumentError, "Lightness must be between -255 and 255");
	hue.at(index) = h;
	saturation.at(index) = s;
	lightness.at(index) = l;
}

int RaycastLevelData::getCollision(int x, int y) const{
	if (!contains(x,y))
		return 1;
	return mapCollision.at(getIndex(x,y));
}

void RaycastLevelData::setCollision(int x, int y, int collision){
	if (contains(x,y))
		mapCollision.at(getIndex(x,y)) = collision;
	else
		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map", x, y);
}

//int RaycastLevelData::getFloor(int x, int y) const{
//	if (!contains(x,y))
//		return 0;
//	return floor.at(getIndex(x,y));
//}
//
//void RaycastLevelData::setFloor(int x, int y, int value){
//	if (contains(x,y))
//		floor.at(getIndex(x,y)) = value;
//	else
//		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map", x, y);
//}
//
//int RaycastLevelData::getCeiling(int x, int y) const{
//	if (!contains(x,y))
//		return 0;
//	return ceiling.at(getIndex(x,y));
//}
//
//void RaycastLevelData::setCeiling(int x, int y, int value){
//	if (contains(x,y))
//		ceiling.at(getIndex(x,y)) = value;
//	else
//		throw Exception(Exception::ArgumentError, "(%d, %d) out of range for map", x, y);
//}

RaycastObject* RaycastLevelData::getObject(int index) const{
	if (index < 0 || index >= objects.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,objects.size());
	return objects.at(index);
}

RaycastObject* RaycastLevelData::setObject(int index, RaycastObject* object){
	RaycastObject* old = getObject(index);
	objects.at(index) = object;
	return old;
}

void RaycastLevelData::addObject(int index, RaycastObject* object){
	if (index < 0 || index > objects.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,objects.size());
	if (index == objects.size())
		objects.push_back(object);
	else
		objects.insert(objects.begin()+index, object);
}

void RaycastLevelData::addObject(RaycastObject* object){
	addObject(objects.size(),object);
}

RaycastObject* RaycastLevelData::removeObject(int index){
	RaycastObject* old = getObject(index);
	objects.erase(objects.begin()+index);
	return old;
}

void RaycastLevelData::removeAllObjects(){
	objects.clear();
}

int RaycastLevelData::getObjectCount() const{
	return objects.size();
}

VALUE RaycastLevelData::getRubyLayer(int type){
	if (hasRubyLayer(type))
		return layers.at(type);
	return Qnil;
}

void RaycastLevelData::setRubyLayer(int type, VALUE layer){
	if (hasRubyLayer(type))
		layers.at(type) = layer;
	else
		layers.insert({type,layer});
}

bool RaycastLevelData::hasRubyLayer(int type){
	return layers.count(type);
}

const std::unordered_map<int, VALUE>* RaycastLevelData::getRubyLayers(){
	return &layers;
}

RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, double dirX, double dirY, double limit, int ctrlFlags){
	// TODO: Add code to handle hitting objects and determining what can be hit by the raycast
	// TODO: Also maybe code to handle walkthrough walls
	// TODO: Also add code for varying wall thicknesses.
	
	// Get which box the raycast starts in
	int mapX = (int)x;
	int mapY = (int)y;
	
	bool collision = (ctrlFlags & 0x00000001) != 0;
	
	// The length of the ray from the current position to the next x or y-side of the box
	double sideDistX, sideDistY;
	
	// The length of the ray from one x or y-side to the next x or y-side of the box
	double deltaDistX = 1.0 / dirX;
	if (!std::isinf(deltaDistX))
		deltaDistX = std::abs(deltaDistX);
	double deltaDistY = 1.0 / dirY;
	if (!std::isinf(deltaDistY))
		deltaDistY = std::abs(deltaDistY);
	double distance;
	
	// What direction to step in the x or y-direction (either +1 or -1)
	int stepX, stepY;
	
	// Was there a wall hit?
	int hit = 0;
	// Was it a North/South wall or an East/West wal that was hit?
	int side;
	
	// Calculate the step and intitial sideDist
	if (dirX < 0){
		stepX = -1;
		sideDistX = (x - mapX) * deltaDistX;
	} else {
		stepX = 1;
		sideDistX = (mapX + 1.0 - x) * deltaDistX;
	}
	if (dirY < 0){
		stepY = -1;
		sideDistY = (y - mapY) * deltaDistY;
	} else {
		stepY = 1;
		sideDistY = (mapY + 1.0 - y) * deltaDistY;
	}
	
	// Perform the Digital Difference Analysis algorithm
	while (hit == 0){
		// Jump to the next map square, either in the x or y direction
		if (sideDistX < sideDistY){
			sideDistX += deltaDistX;
			mapX += stepX;
			side = 1;
		} else {
			sideDistY += deltaDistY;
			mapY += stepY;
            side = 0;
		}
		// Check if the ray has hit a wall
		if (collision){
			if (level.getCollision(mapX,mapY) > 0)
				hit = 1;
		} else if (level.get(mapX,mapY) > 0)
			hit = 1;
		// If the ray has hit the limit in distance before we 
		if (limit > 0 && !std::isinf(limit) && ((side == 1 && sideDistX - deltaDistX > limit) || (side == 0 && sideDistY - deltaDistY > limit)))
			break;
	}
	
	// Calculate the distance
    if (side == 1)
        distance = sideDistX - deltaDistX;
    else
        distance = sideDistY - deltaDistY;

    if (hit == 1 && (limit <= 0 || std::isinf(limit) || distance <= limit)){
    	RaycastHit* target = new RaycastHit(x,y,dirX,dirY,distance);
    	target->setWallHit(mapX,mapY,side);
    	return target;
	} else
        return nullptr;
        
}

RaycastHit* raycastFromPoint(const RaycastLevelData &level, double x, double y, const Vec2D &dir, double limit, int ctrlFlags){
	return raycastFromPoint(level,x,y,dir.x,dir.y,limit,ctrlFlags);
}

RaycastEntity::RaycastEntity(double x,double y,double dir,double radius,int texture,double moveSpeed,double turnSpeed,double reach) : RaycastObject(x,y,dir,radius,texture){
	this -> moveSpeed = moveSpeed;
	this -> turnSpeed = turnSpeed;
	sprintSpeed = 0.0;
	this -> reach = reach;
}

RaycastEntity::RaycastEntity(double x,double y,double dir,double radius,int texture,double moveSpeed, double turnSpeed,double reach,double sprintSpeed) : RaycastEntity(x,y,dir,radius,texture,moveSpeed,turnSpeed,reach){
	setSprintSpeed(sprintSpeed);
}

RaycastEntity::RaycastEntity() : RaycastEntity(0.0,0.0) {}

RaycastEntity::RaycastEntity(const RaycastEntity &entity) : RaycastEntity(entity.getX(),entity.getY(),0.0,entity.getRadius(),entity.getTexture(),entity.getMoveSpeed(),entity.getTurnSpeed(),entity.getReach()){
	setDirX(entity.getDirX());
	setDirY(entity.getDirY());
	setSprintSpeed(entity.getSprintSpeed());
	setReach(entity.getReach());
	setFlags(entity.getFlags());
	setOpacity(entity.getOpacity());
	setScale(entity.getScaleX(),entity.getScaleY());
	setZ(entity.getZ());
	setHSL(entity.getHue(),entity.getSaturation(),entity.getLightness());
}

void RaycastEntity::initFromArrayEntity(const VALUE &arr, const char* type, int minLength){
	initFromArrayObj(arr,type,minLength);
	this -> moveSpeed = NUM2DBL(rb_ary_entry(arr, 14));
	this -> turnSpeed = NUM2DBL(rb_ary_entry(arr, 15));
	VALUE sprint = rb_ary_entry(arr, 16);
	if (!NIL_P(sprint))
		this -> sprintSpeed = NUM2DBL(sprint);
	else
		clearSprintSpeed();
	this -> reach = NUM2DBL(rb_ary_entry(arr, 17));
}

RaycastEntity::RaycastEntity(const VALUE &arr) : RaycastEntity(){
	initFromArrayEntity(arr,"RaycastEntity");
}

RaycastEntity::~RaycastEntity(){
	
}

void RaycastEntity::setMoveSpeed(double speed){
	moveSpeed = speed;
}

double RaycastEntity::getMoveSpeed() const{
	return moveSpeed;
}

void RaycastEntity::setTurnSpeed(double speed){
	turnSpeed = speed;
}

double RaycastEntity::getTurnSpeed() const{
	return turnSpeed;
}

void RaycastEntity::setReach(double value){
	reach = value;
}

double RaycastEntity::getReach() const{
	return reach;
}

void RaycastEntity::setSprintSpeed(double speed){
	sprintSpeed = speed;
	setFlag(0x00000800,true);
}

bool RaycastEntity::isSprintSpeedSet() const{
	return isFlagSet(0x00000800);
}


double RaycastEntity::getSprintSpeed() const{
	if (!isSprintSpeedSet())
		return moveSpeed * 1.5;
	return sprintSpeed;
}

void RaycastEntity::clearSprintSpeed(){
	sprintSpeed = 0.0;
	setFlag(0x00000800,false);
}

void RaycastEntity::turn(double r, double delta, double analog){
	rotate(r * delta * analog * -1);
}

RaycastHit* RaycastEntity::raycast(const RaycastLevelData &level, double dirX, double dirY, double limit, int ctrlFlags){
	return raycastFromPoint(level,getX(),getY(),dirX,dirY,limit,ctrlFlags);
}

RaycastHit* RaycastEntity::raycast(const RaycastLevelData &level, Vec2D dir, double limit, int ctrlFlags){
	return raycast(level,dir.x,dir.y,limit,ctrlFlags);
}

RaycastHit* RaycastEntity::raycastForward(const RaycastLevelData &level, double limit, int ctrlFlags){
	return raycast(level,getDirX(),getDirY(),limit,ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReach(const RaycastLevelData &level, double dirX, double dirY, int ctrlFlags){
	return raycast(level,dirX,dirY,getReach(),ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReach(const RaycastLevelData &level, Vec2D dir, int ctrlFlags){
	return raycastReach(level, dir.x, dir.y, ctrlFlags);
}

RaycastHit* RaycastEntity::raycastReachForward(const RaycastLevelData &level, int ctrlFlags){
	return raycastReach(level, getDirX(),getDirY(), ctrlFlags);
}

RaycastHit* RaycastEntity::move(const RaycastLevelData &level, double dir, double delta, double analog, double speed){
	Vec2D direction = Vec2D(getDirX(),getDirY());
	if (dir != 0.0)
		direction.rotate(dir);
		
	double movement = speed * delta * analog;
	if (movement == 0.0)
		return nullptr;
	
	// Do collision detection
	Vec2D rayDir = Vec2D(direction);
	if (movement < 0.0)
		rayDir.rotate(M_PI);
	
    RaycastHit* hit = raycast(level,rayDir,-1,0x00000001);
    
    if (!hit || hit->distance > std::abs(movement)){
    	setX(getX() + direction.x*movement);
    	setY(getY() + direction.y*movement);
    	if (hit)
    		delete hit;
    	return nullptr;
	} else
		return hit;
}

RaycastHit* RaycastEntity::move(const RaycastLevelData &level, double dir, double delta, double analog){
	return move(level,dir,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::moveForward(const RaycastLevelData &level, double delta, double analog, double speed){
	return move(level,0.0,delta,analog,speed);
}

RaycastHit* RaycastEntity::moveForward(const RaycastLevelData &level, double delta, double analog){
	return moveForward(level,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::moveCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog, double speed){
	double dir = 0.0;
	// Bound x and y directions to within -1 and 1
	dirX = std::max(std::min(dirX,1),-1);
	dirY = std::max(std::min(dirY,1),-1);
	// If moving left or right
	if (dirX != 0 && dirY == 0){
		speed *= -dirX;
		dir = M_PI_2;
	} 	// If moving forward or backwards
	else if (dirX == 0 && dirY != 0){
		speed *= dirY;
	}	// If moving Forward and Right
	else if (dirX == 1 && dirY == 1){
		dir = M_PI_4 * 3.0;
		speed = -speed;
	}	// If moving Backwards and Left
	else if (dirX == -1 && dirY == -1){
		dir = M_PI_4 * 3.0;
	}	// If moving Backward and Right
	else if (dirX == -1 && dirY == 1){
		dir = M_PI_4;
		speed = -speed;
	}	// If moving Forward and Left
	else if (dirX == 1 && dirY == -1){
		dir = M_PI_4;
	} else {
		return nullptr;
	}
	return move(level,dir,delta,analog,speed);
}

RaycastHit* RaycastEntity::moveCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog){
	return moveCardinal(level,dirX,dirY,delta,analog,getMoveSpeed());
}

RaycastHit* RaycastEntity::sprint(const RaycastLevelData &level, double dir, double delta, double analog){
	return move(level,dir,delta,analog,getSprintSpeed());
}

RaycastHit* RaycastEntity::sprintForward(const RaycastLevelData &level, double delta, double analog){
	return sprint(level,0.0,delta,analog);
}

RaycastHit* RaycastEntity::sprintCardinal(const RaycastLevelData &level, int dirX, int dirY, double delta, double analog){
	return moveCardinal(level,dirX,dirY,delta,analog,getSprintSpeed());
}

RaycastObjectType RaycastEntity::type(){
	return RAYCAST_ENTITY;
}

VALUE RaycastEntity::entityToArray(VALUE arr){
	arr = objToArray(arr);
	rb_ary_push(arr, rb_float_new(moveSpeed));
	rb_ary_push(arr, rb_float_new(turnSpeed));
	if (isSprintSpeedSet())
		rb_ary_push(arr, rb_float_new(sprintSpeed));
	else
		rb_ary_push(arr, Qnil);
	rb_ary_push(arr, rb_float_new(reach));
}

VALUE RaycastEntity::toRubyArray(VALUE arr){
	return entityToArray(arr);
}

RaycastPlayer::RaycastPlayer(double x, double y) : RaycastEntity(x,y,0.0,0.0,-1,255,5.0,3.0,1.0){
	plane = Vec2D(0, 0.66);
}

RaycastPlayer::RaycastPlayer(double x, double y, double fov, bool angle) : RaycastPlayer(x,y){
	if (angle)
		fov = angleToRadians(fov);
	plane.y = tan(fov / 2.0);
}

RaycastPlayer::RaycastPlayer() : RaycastPlayer(0.0,0.0){}

RaycastPlayer::RaycastPlayer(double fov,bool angle) : RaycastPlayer(0.0,0.0,fov,angle){}

RaycastPlayer::RaycastPlayer(const RaycastPlayer &player) : RaycastPlayer(player.getX(),player.getY()){
	setDirX(player.getDirX());
	setDirY(player.getDirY());
	plane.x = player.getPlaneX();
	plane.y = player.getPlaneY();
	setActive(player.getActive());
	setRadius(player.getRadius());
	setMoveSpeed(player.getMoveSpeed());
	setTurnSpeed(player.getTurnSpeed());
	setTexture(player.getTexture());
	setFlags(player.getFlags());
	setOpacity(player.getOpacity());
	setScale(player.getScaleX(),player.getScaleY());
	setZ(player.getZ());
	setHSL(player.getHue(),player.getSaturation(),player.getLightness());
	if (player.isSprintSpeedSet())
		setSprintSpeed(player.getSprintSpeed());
	setReach(player.getReach());
}

RaycastPlayer::RaycastPlayer(const VALUE &arr) : RaycastPlayer(){
	initFromArrayEntity(arr, "RaycastPlayer", 20);
	plane.x = NUM2DBL(rb_ary_entry(arr, 18));
	plane.y = NUM2DBL(rb_ary_entry(arr, 19));
}

RaycastPlayer::~RaycastPlayer(){
	
}

void RaycastPlayer::setPlaneX(double x){
	plane.x = x;
}

double RaycastPlayer::getPlaneX() const{
	return plane.x;
}

void RaycastPlayer::setPlaneY(double y){
	plane.y = y;
}

double RaycastPlayer::getPlaneY() const{
	return plane.y;
}

void RaycastPlayer::rotate(double r){
	RaycastObject::rotate(r);
	plane.rotate(r);
}

RaycastObjectType RaycastPlayer::type(){
	return RAYCAST_PLAYER;
}

VALUE RaycastPlayer::toRubyArray(VALUE arr){
	arr = entityToArray(arr);
	rb_ary_push(arr, rb_float_new(plane.x));
	rb_ary_push(arr, rb_float_new(plane.y));
	
	return arr;
}

RaycastCachedTexture::RaycastCachedTexture(Bitmap* bmp, VALUE ruby) : bitmap(bmp),bitmapRuby(ruby) {
	if (bmp){
		width = bmp->width();
		height = bmp->height();
		SDL_Surface *surface = bmp->surface();
		if (surface){
			SDL_Surface *conv = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_ABGR8888, 0);
			int pitch;
			if (conv){
				pixels.resize(width*height);
				for (int y = 0; y < height; y++){
					const Uint32 *row = reinterpret_cast<const Uint32*>(static_cast<const Uint8*>(conv->pixels) + y * conv->pitch);
					std::memcpy(&pixels[y*width], row, width*sizeof(Uint32));
				}
				SDL_FreeSurface(conv);
			} else {
				pixels.reserve(width*height);
				int pitch = surface->pitch / 4;
				Uint32 *p = static_cast<Uint32*>(surface->pixels);
				for (int y = 0; y < height; y++){
					for (int x = 0; x < width; x++){
						pixels.push_back(p[x+y*pitch]);
					}
				}
			}
		} else {
			pixels.resize(width*height);
			bmp->getRaw(pixels.data(),pixels.size()*sizeof(Uint32));
		}
	}
}

RaycastCachedTexture::RaycastCachedTexture(const Color &c){
	color = Color(c.red,c.green,c.blue,c.alpha);
	pixels.push_back(((int(color.alpha + 0.5) & 0xFF) << 24) | (int(color.red + 0.5) & 0xFF) | ((int(color.green + 0.5) & 0xFF) << 8) | ((int(color.blue + 0.5) & 0xFF) << 16));
}
	
bool RaycastCachedTexture::isBitmap() const{
	return !isColor();
}

bool RaycastCachedTexture::isColor() const{
	return !bitmap;
}

Uint32 RaycastCachedTexture::getPixel(int x, int y) const{
	if (isColor())
		return pixels.at(0);
	if (x < 0 || x >= width || y < 0 || y >= height)
		throw Exception(Exception::ArgumentError, "Pixel (%d, %d) out of bounds for size %d x %d",x,y,width,height);
	return pixels.at(x + y*width);
}

Uint32 getPixel(int x, int y, int w, int h, const std::vector<Uint32> &pixels){
	if (x < 0 || x >= w || y < 0 || y >= h)
		throw Exception(Exception::ArgumentError, "Pixel (%d, %d) out of bounds for size %d x %d",x,y,w,h);
	int i = x + y*w;
	if (i >= pixels.size())
		throw Exception(Exception::RuntimeError, "Size Mismatch (%d x %d != %d) in getPixel(x,y,w,h,pixels)",w,h,pixels.size());
	return pixels.at(x + y*w);
}

bool RaycastTextureCacheKey::operator==(const RaycastTextureCacheKey &other) const{
	return h == other.h && s == other.s && l == other.l && invert == other.invert;
}

inline void combineHash(std::size_t &hash, std::size_t value) noexcept{
	hash ^= value + 0x9e3779b97f4a7c15ULL + (hash << 6) + (hash >> 2);
}

std::size_t RaycastTextureCacheKeyHash::operator()(const RaycastTextureCacheKey& key) const noexcept{
	std::size_t hash = std::hash<int>{}(key.h);
	combineHash(hash,std::hash<int>{}(key.s));
	combineHash(hash,std::hash<int>{}(key.l));
	combineHash(hash,std::hash<bool>{}(key.invert));
	return hash;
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

RaycastTextureCacheVector::RaycastTextureCacheVector(){
	rubyProxy = Qnil;
}

RaycastCachedTexture RaycastTextureCacheVector::get(int index) const{
	if (index < 0 || index >= textures.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,textures.size());
	return textures.at(index);
}

RaycastCachedTexture RaycastTextureCacheVector::set(int index, const RaycastCachedTexture &texture){
	RaycastCachedTexture old = get(index);
	textures.at(index) = texture;
	pixelCache.at(index).clear();
	return old;
}

RaycastCachedTexture RaycastTextureCacheVector::set(int index, Bitmap* bmp, VALUE ruby){
	return set(index,RaycastCachedTexture(bmp,ruby));
}

RaycastCachedTexture RaycastTextureCacheVector::set(int index, const Color &color){
	return set(index,RaycastCachedTexture(color));
}

void RaycastTextureCacheVector::add(int index, const RaycastCachedTexture &texture){
	if (index < 0 || index > textures.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,textures.size());
	std::unordered_map<RaycastTextureCacheKey, std::vector<Uint32>, RaycastTextureCacheKeyHash> newCache;
	if (index == textures.size()){
		textures.push_back(texture);
		pixelCache.push_back(newCache);
	} else {
		textures.insert(textures.begin()+index, texture);
		pixelCache.insert(pixelCache.begin()+index, newCache);
	}
}

void RaycastTextureCacheVector::add(int index, Bitmap* bmp, VALUE ruby){
	add(index,RaycastCachedTexture(bmp,ruby));
}

void RaycastTextureCacheVector::add(int index, const Color &color){
	add(index,RaycastCachedTexture(color));
}

void RaycastTextureCacheVector::add(const RaycastCachedTexture &texture){
	add(textures.size(),texture);
}

void RaycastTextureCacheVector::add(Bitmap* bmp, VALUE ruby){
	add(textures.size(),bmp,ruby);
}

void RaycastTextureCacheVector::add(const Color &color){
	add(textures.size(),color);
}

RaycastCachedTexture RaycastTextureCacheVector::remove(int index){
	RaycastCachedTexture old = get(index);
	textures.erase(textures.begin()+index);
	pixelCache.erase(pixelCache.begin()+index);
	return old;
}

void RaycastTextureCacheVector::clear(){
	textures.clear();
	pixelCache.clear();
}

int RaycastTextureCacheVector::size() const{
	return textures.size();
}

int RaycastTextureCacheVector::getWidth(int index) const{
	if (index < 0 || index >= textures.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,textures.size());
	return textures.at(index).width;
}

int RaycastTextureCacheVector::getHeight(int index) const{
	if (index < 0 || index >= textures.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,textures.size());
	return textures.at(index).height;
}

bool RaycastTextureCacheVector::isColor(int index) const{
	if (index < 0 || index >= textures.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,textures.size());
	return textures.at(index).isColor();
}

bool RaycastTextureCacheVector::isBitmap(int index) const{
	if (index < 0 || index >= textures.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,textures.size());
	return textures.at(index).isBitmap();
}

const std::vector<Uint32>* RaycastTextureCacheVector::getPixels(int index, double h, double s, double l, bool invert){
	if (index < 0 || index >= textures.size())
		throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,textures.size());
	int hFixed = int(h * 1000000);
	int sFixed = int(s * 1000000);
	int lFixed = int(l * 1000000);
	if (hFixed == 0 && sFixed == 100000000 && lFixed == 0 && !invert)
		return &textures.at(index).pixels;
	RaycastTextureCacheKey key = RaycastTextureCacheKey(hFixed,sFixed,lFixed,invert);
	if (!pixelCache.at(index).count(key))
		createTextureVersion(index,key);
	return &pixelCache.at(index).at(key);
}

Uint32 RaycastTextureCacheVector::getPixel(int index, int x, int y, double h, double s, double l, bool invert){
	const std::vector<Uint32> *pixels = getPixels(index, h, s, l, invert);
	int width = getWidth(index);
	int height = getHeight(index);
	int i = x + y*width;
	if (isColor(index))
		i = 0;
	else if (x < 0 || x >= width || y < 0 || y >= height)
		throw Exception(Exception::ArgumentError, "Pixel (%d, %d) out of bounds for size %d x %d",x,y,width,height);
	else if (i >= pixels->size())
		throw Exception(Exception::RuntimeError, "Size Mismatch (%d x %d != %d) in RaycastTextureCacheVector::getPixel(), cache may be outdated",width,height,pixels->size());
	return pixels->at(i);
}

const std::vector<Uint32>* RaycastTextureCacheVector::createTextureVersion(int index, const RaycastTextureCacheKey &key){
	std::vector<Uint32> pixels;
	// Copy the texture into the pixels array
	pixels.assign(textures.at(index).pixels.begin(),textures.at(index).pixels.end());
	if (key.h == 0.0 && key.s == 100.0 && key.l == 0.0 && key.invert){
		for (int i = 0; i < pixels.size(); i++){
			Uint32 color = pixels.at(i);
			pixels.at(i) = (~color & 0x00FFFFFF) | (color & 0xFF000000);
		}
	} else {
		double h = key.h / 1000000.0;
		if (h > 180)
			h -= 360;
		double s = key.s / 100000000.0;
		double l = key.l / 255000000.0;
		std::unordered_map<Uint32, Uint32> cache;
		for (int i = 0; i < pixels.size(); i++){
			Uint32 color = pixels.at(i);
			if ((color & 0xFF000000) != 0){
				if (cache.count(color))
					pixels.at(i) = cache.at(color);
				else{
					Uint32 rgb = color;
					if (key.invert)
						rgb = (~color & 0x00FFFFFF) | (color & 0xFF000000);
					rgb = shiftHSL(rgb,h,s,l);
					cache.insert({color, rgb});
					pixels.at(i) = rgb;
				}
			}
		}
	}
	
	pixelCache.at(index).insert({key,pixels});
	return &pixels;
}

RaycastTextureCache::RaycastTextureCache(Bitmap* defaultTexture, VALUE rubyDefault){
	if (!defaultTexture)
		this -> defaultTexture = RaycastCachedTexture(getMissingTexture(64,64), rubyDefault);
	else
		this -> defaultTexture = RaycastCachedTexture(defaultTexture, rubyDefault);
	rubySelf = Qnil;
}

RaycastTextureCacheVector* RaycastTextureCache::getTextures(){
	return &textures;
}

RaycastTextureCacheVector* RaycastTextureCache::getSprites(){
	return &sprites;
}

Bitmap* RaycastTextureCache::getDefaultTexture() const{
	return defaultTexture.bitmap;
}

void RaycastTextureCache::setDefaultTexture(Bitmap* bmp, VALUE ruby){
	if (bmp)
		defaultTexture = RaycastCachedTexture(bmp, ruby);
	else
		defaultTexture = RaycastCachedTexture(Color(255,0,255));
}

VALUE RaycastTextureCache::getDefaultTextureRuby() const{
	return defaultTexture.bitmapRuby;
}

void RaycastTextureCache::setDefaultTextureRuby(VALUE ruby){
	defaultTexture.bitmapRuby = ruby;
}

RaycastCachedTexture RaycastTextureCache::getDefaultCachedTexture() const{
	return defaultTexture;
}

RaycastRenderer::RaycastRenderer(Bitmap *bmp, RaycastPlayer* player, RaycastLevelData* level, RaycastTextureCache* textures, VALUE ruby){
	image = bmp;
	imageRuby = ruby;
	buffer = SDL_CreateRGBSurfaceWithFormat(0,image->width(),image->height(),32,SDL_PIXELFORMAT_ABGR8888);
	rubySelf = Qnil;
	if (!textures)
		this -> textures = new RaycastTextureCache();
	else
		this -> textures = textures;
	if (!player)
		throw Exception(Exception::ArgumentError, "Player cannot be null");
	if (!level)
		throw Exception(Exception::ArgumentError, "Level data cannot be null");
	this -> player = player;
	this -> level = level;
}

RaycastRenderer::RaycastRenderer(int width, int height, RaycastPlayer* player, RaycastLevelData* level, RaycastTextureCache* textures) : RaycastRenderer(new Bitmap(width, height), player, level,textures) {
	
}

RaycastRenderer::~RaycastRenderer(){
	dispose();
}

int RaycastRenderer::width() const{
	return image->width();
}

int RaycastRenderer::height() const{
	return image->height();
}

SDL_Surface* RaycastRenderer::surface() const{
	guardDisposed();
	return buffer;
}

Bitmap* RaycastRenderer::getBuffer() const{
	return image;
}

VALUE RaycastRenderer::getBufferRuby() const{
	return imageRuby;
}

void RaycastRenderer::setBufferRuby(VALUE ruby){
	imageRuby = ruby;
}

RaycastTextureCache* RaycastRenderer::getTextureCache() const{
	return textures;
}

RaycastPlayer* RaycastRenderer::getPlayer() const{
	return player;
}

void RaycastRenderer::setPlayer(RaycastPlayer* player){
	if (!player)
		throw Exception(Exception::ArgumentError, "Player cannot be null");
	this->player = player;
}

RaycastLevelData* RaycastRenderer::getLevel() const{
	return level;
}

void RaycastRenderer::setLevel(RaycastLevelData* level){
	if (!level)
		throw Exception(Exception::ArgumentError, "Level data cannot be null");
	this->level = level;
}

int RaycastRenderer::getFlags() const{
	return flags;
}

void RaycastRenderer::setFlags(int flags){
	this -> flags = flags;
}

bool RaycastRenderer::getFlag(int flag) const{
	return (flags & flag) != 0;
}

void RaycastRenderer::setFlag(int flag, bool value){
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
}

double RaycastRenderer::getRedChannel() const{
	return redChannel;
}

void RaycastRenderer::setRedChannel(double value){
	redChannel = value;
}

double RaycastRenderer::getGreenChannel() const{
	return greenChannel;
}

void RaycastRenderer::setGreenChannel(double value){
	greenChannel = value;
}

double RaycastRenderer::getBlueChannel() const{
	return blueChannel;
}

void RaycastRenderer::setBlueChannel(double value){
	blueChannel = value;
}

bool RaycastRenderer::getInverted() const{
	return getFlag(0x00000001);
}

void RaycastRenderer::setInverted(bool value){
	return setFlag(0x00000001, value);
}

bool RaycastRenderer::getHorizFlipped() const{
	return getFlag(0x00000010);
}

void RaycastRenderer::setHorizFlipped(bool value){
	return setFlag(0x00000002, value);
}

bool RaycastRenderer::getVertFlipped() const{
	return getFlag(0x00000004);
}

void RaycastRenderer::setVertFlipped(bool value){
	return setFlag(0x00000004, value);
}

bool RaycastRenderer::isTextureChanged(double h, double s, double l, bool invert){
	return h != 0 || s != 100.0 || l != 0.0 || invert;
}

void RaycastRenderer::createTextures(){
	for (int y = 0; y < level->height(); y++){
		for (int x = 0; x < level->width(); x++){
			int index = level->get(x,y)-1;
			if (index >= 0 && index < textures->getTextures()->size() && 
				isTextureChanged(level->getHue(x,y),level->getSaturation(x,y),
					level->getLightness(x,y),level->getInverted(x,y)))
				textures->getTextures()->getPixels(index,level->getHue(x,y),
					level->getSaturation(x,y),level->getLightness(x,y),
					level->getInverted(x,y));
		}
	}
	for (int i = 0; i < level->getObjectCount(); i++){
		RaycastObject *obj = level->getObject(i);
		int index = obj->getTexture()-1;
		if (index >= 0 && index < textures->getSprites()->size() && 
			isTextureChanged(obj->getHue(),obj->getSaturation(),
				obj->getLightness(),obj->getInverted()))
			textures->getSprites()->getPixels(index,obj->getHue(),
			obj->getSaturation(),obj->getLightness(),obj->getInverted());
	}
}

Uint32 RaycastRenderer::getSDLColor(int r, int g, int b, int a){
	r = std::max(std::min(r,255),0);
	g = std::max(std::min(g,255),0);
	b = std::max(std::min(b,255),0);
	a = std::max(std::min(a,255),0);
	return SDL_MapRGBA(buffer->format,Uint8(r),Uint8(g),Uint8(b),Uint8(a));
}

Uint32 RaycastRenderer::getSDLColor(unsigned int rgb, bool hasAlpha){
	int a = 255;
	if (hasAlpha)
		a = (rgb >> 24) & 0xFF;
	return getSDLColor((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, a);
}

Uint32 RaycastRenderer::getSDLColor(const Color &color, bool hasAlpha){
	int a = 255;
	if (hasAlpha)
		a = int(color.alpha+0.5);
	return getSDLColor(int(color.red+0.5),int(color.green+0.5),int(color.blue+0.5),a);
}

void RaycastRenderer::fillRect(int x, int y, int w, int h, Uint32 color){
	SDL_Rect rect {x,y,w,h};
	if (SDL_FillRect(buffer, &rect, color) != 0){
		const char* errorStr = SDL_GetError();
		if (strlen(errorStr) > 0)
			throw Exception(Exception::SDLError, "Error drawing rectangle (%d, %d), %d x %d - Cause: %s", x, y, w, h, errorStr);
		else
			throw Exception(Exception::SDLError, "Error drawing rectangle (%d, %d), %d x %d", x, y, w, h);
	}
}

void RaycastRenderer::vertLine(int x, int y1, int y2, Uint32 color){
	if (y1 > y2){
		int temp = y1;
		y1 = y2;
		y2 = temp;
	}
	fillRect(x,y1,1,std::min(y2-y1+1,height()),color);
}

void RaycastRenderer::horizLine(int y, int x1, int x2, Uint32 color){
	if (x1 > x2){
		int temp = x1;
		x1 = x2;
		x2 = temp;
	}
	fillRect(x1,y,std::min(x2-x1+1,width()),1,color);
}

Uint32 RaycastRenderer::changeBrightness(Uint32 color, Uint32 shade, bool invert, bool red, bool green, bool blue, Uint32 red1, Uint32 green1, Uint32 blue1){
	if (getInverted())
		color = (~color & 0x00FFFFFF) | (color & 0xFF000000);
	if (!red)
		color &= 0xFFFFFF00;
	if (!green)
		color &= 0xFFFF00FF;
	if (!blue)
		color &= 0xFF00FFFF;
	if (shade >= 256){
		if (invert)
			color = (~color & 0x00FFFFFF) | (color & 0xFF000000);
		if (red1 == 0)
			color &= 0xFFFFFF00;
		else if (red1 < 256){
			int value = color & 0x000000FF;
			color &= 0xFFFFFF00;
			color |= ((value * red1) >> 8) & 0x000000FF;
		}
		if (green1 == 0)
			color &= 0xFFFF00FF;
		else if (green1 < 256){
			int value = color & 0x0000FF00;
			color &= 0xFFFF00FF;
			color |= ((value * green1) >> 8) & 0x0000FF00;
		}
		if (blue1 == 0)
			color &= 0xFF00FFFF;
		else if (blue1 < 256){
			int value = color & 0x00FF0000;
			color &= 0xFF00FFFF;
			color |= ((value * blue1) >> 8) & 0x00FF0000;
		}
		return color;
	}
	Uint32 rgb = color & 0xFF000000;
	if (invert)
		color = ~color & 0x00FFFFFF;
	if (red1 == 0)
		color &= 0xFFFFFF00;
	else if (red1 < 256){
		int value = color & 0x000000FF;
		color &= 0xFFFFFF00;
		color |= ((value * red1) >> 8) & 0x000000FF;
	}
	if (green1 == 0)
		color &= 0xFFFF00FF;
	else if (green1 < 256){
		int value = color & 0x0000FF00;
		color &= 0xFFFF00FF;
		color |= ((value * green1) >> 8) & 0x0000FF00;
	}
	if (blue1 == 0)
		color &= 0xFF00FFFF;
	else if (blue1 < 256){
		int value = color & 0x00FF0000;
		color &= 0xFF00FFFF;
		color |= ((value * blue1) >> 8) & 0x00FF0000;
	}
	rgb |= (((color & 0x000000FF) * shade) >> 8) & 0x000000FF;
	rgb |= (((color & 0x0000FF00) * shade) >> 8) & 0x0000FF00;
	rgb |= (((color & 0x00FF0000) * shade) >> 8) & 0x00FF0000;
	return rgb;
}

Uint32 RaycastRenderer::changeBrightness(Uint32 color, double brightness, bool invert, bool red, bool green, bool blue, Uint32 red1, Uint32 green1, Uint32 blue1){
	return changeBrightness(color,getShade(brightness),invert,red,green,blue,red1,green1,blue1);
}

Uint32 RaycastRenderer::getShade(double brightness){
	return static_cast<Uint32>(brightness * 256.0);
}

Uint32 RaycastRenderer::applyPixel(Uint32 color, Uint32 baseColor, Uint32 opacity, Uint32 shade, bool doXor, bool negate, bool red, bool green, bool blue, Uint32 red1, Uint32 green1, Uint32 blue1){
	Uint32 a = ((((color & 0xFF000000) >> 24) * opacity)>>8) & 0xFF;
	if (a == 0)
		return baseColor;
	Uint32 aTemp = color & 0xFF000000;
	color = changeBrightness(color,shade,false,red,green,blue,red1,green1,blue1);
	if (negate){
		int r = (0xFF - ((baseColor >> 16) & 0xFF)) / 2 + ((color >> 16) & 0xFF) / 2;
		int g = (0xFF - ((baseColor >> 8) & 0xFF)) / 2 + ((color >> 8) & 0xFF) / 2;
		int b = (0xFF - (baseColor & 0xFF)) / 2 + (color & 0xFF) / 2;
		color = ((r & 0xFF) << 16) | ((b & 0xFF) << 8) | (b & 0xFF);
	}
	if (doXor)
		color = baseColor ^ color;
	double a1 = ((baseColor & 0xFF000000) >> 24) * 1.0;
	if (a == 0xFF || a1 == 0)
		return (color & 0x00FFFFFF) | aTemp;
	// Blend the two colors
	a1 /= 255.0;
	double a2 = a / 255.0;
	double w1 = a1 * (1 - a2);
	double ao = a2 + w1;
	if (ao <= 0)
		return 0x00000000;
	double r = (((color >> 16) & 0xFF)*a2 + ((baseColor >> 16) & 0xFF)*w1) / ao;
	double g = (((color >> 8) & 0xFF)*a2 + ((baseColor >> 8) & 0xFF)*w1) / ao;
	double b = ((color & 0xFF)*a2 + (baseColor & 0xFF)*w1) / ao;
	Uint32 rgb = (int((ao * 255) + 0.5) & 0xFF) << 24;
	rgb |= (int(r + 0.5) & 0xFF) << 16;
	rgb |= (int(g + 0.5) & 0xFF) << 8;
	rgb |= int(b + 0.5) & 0xFF;
	return rgb;
}

void RaycastRenderer::renderTest(){
	guardDisposed();
	SDL_ClearError();
	int w = width();
	int h = height();
	fillRect(0,0,w,h/2,getSDLColor(level->getCeilingColor()));
	fillRect(0,h/2,w,h-h/2,getSDLColor(level->getFloorColor()));
	Uint32 red1 = getShade(redChannel / 255.0);
	Uint32 green1 = getShade(greenChannel / 255.0);
	Uint32 blue1 = getShade(blueChannel / 255.0);
	
//	Uint32 floorColor = getSDLColor(level->getFloorColor());
//	Uint32 ceilingColor = getSDLColor(level->getCeilingColor());
	Uint32 magenta = getSDLColor(255,0,255);
	RaycastCachedTexture defaultTexture = textures->getDefaultCachedTexture();
	
	Uint32 *pixels = static_cast<Uint32*>(buffer->pixels);
	int pitch = buffer->pitch / 4;
	
	// 1 Dimensional z-buffer
	std::vector<double> zBuffer;
	zBuffer.resize(w);
	
	// Arrays used to sort the sprites
//	std::vector<int> spriteOrder;
//	spriteOrder.reserve(level->getObjectCount());
//	std::vector
	std::vector<std::pair<double, int>>spriteOrder;
	spriteOrder.reserve(level->getObjectCount());
	
//	// Vertical position of the camera
//	double posZ = 0.5 * h;
//	// Raycast direction for leftmost ray (x = 0 and rightmost ray (x = w)
//	double rayDirX0 = player->getDirX() - player->getPlaneX();
//	double rayDirY0 = player->getDirY() - player->getPlaneY();
//	double rayDirX1 = player->getDirX() + player->getPlaneX();
//	double rayDirY1 = player->getDirY() + player->getPlaneY();
//	
//	// Floor and ceiling Casting
//	for (int y = h/2; y < h; y++){
//		// Current y position compared to the center of the screen
//		int p = y-h/2;
//		
//		// Horizontal distance from the camera to the floor for the current row.
//		// 0.5 is the z position exactly in the middle between floor and ceiling.
//		double rowDistance = posZ / p;
//		
//		// Calculate the real world step vector we have to add for each x 
//		// (parallel to the camera plane). Adding step by step avoids 
//		// multiplications with a weight in the inner loop.
//		double floorStepX = rowDistance * (rayDirX1 - rayDirX0) / w;
//		double floorStepY = rowDistance * (rayDirY1 - rayDirY0) / w;
//		
//		// Real world coordinates of the leftmost column. This will be updated as we step to the right.
//		double floorX = player->getX() + rowDistance * rayDirX0;
//		double floorY = player->getY() + rowDistance * rayDirY0;
//		
//		Uint32 halfBright = getShade(0.5);
//		
//		int screenY = h - y - 1;
//		
//		for (int x = 0; x < w; x++){
//			int cellX = int(floorX);
//			int cellY = int(floorY);
//			bool inverted = level->getInverted(cellX,cellY);
//			bool hFlipped = level->getHorizFlipped(cellX,cellY);
//			bool vFlipped = level->getVertFlipped(cellX,cellY);
//			
//			// Choose the textures
//			int floorIndex = level->getFloor(cellX,cellY) - 1;
//			int ceilIndex = level->getCeiling(cellX,cellY) - 1;
//			
//			
//			if (floorIndex >= 0){
//				RaycastCachedTexture texture;
//				if (floorIndex < textures->getTextures()->size()){
//					texture = textures->getTextures()->get(floorIndex);
//					if (!texture.isColor()&&!texture.isBitmap())
//						texture = textures->getDefaultCachedTexture();
//				} else {
//					texture = textures->getDefaultCachedTexture();
//				}
//				
//				if (!texture.isBitmap())
//					pixels[pitch * y + x] = changeBrightness(getSDLColor(texture.color),halfBright,inverted);
//				else{
//					int tx = std::max(std::min(int(texture.width * (floorX - cellX)),texture.width-1),0);
//					if (hFlipped)
//						tx = texture.width - tx - 1;
//					int ty = std::max(std::min(int(texture.height * (floorY - cellY)),texture.height-1),0);
//					if (vFlipped)
//						ty = texture.height - ty - 1;
//					pixels[pitch * y + x] = changeBrightness(texture.getPixel(tx,ty),halfBright,inverted);
//				}
//			} else {
//				pixels[pitch * y + x] = floorColor;
//			}
//			
//			if (ceilIndex >= 0){
//				RaycastCachedTexture texture;
//				if (ceilIndex < textures->getTextures()->size()){
//					texture = textures->getTextures()->get(ceilIndex);
//					if (!texture.isColor()&&!texture.isBitmap())
//						texture = textures->getDefaultCachedTexture();
//				} else {
//					texture = textures->getDefaultCachedTexture();
//				}
//				
//				if (!texture.isBitmap())
//					pixels[pitch * screenY + x] = changeBrightness(getSDLColor(texture.color),halfBright,inverted);
//				else{
//					int tx = std::max(std::min(int(texture.width * (floorX - cellX)),texture.width-1),0);
//					if (hFlipped)
//						tx = texture.width - tx - 1;
//					int ty = std::max(std::min(int(texture.height * (floorY - cellY)),texture.height-1),0);
//					if (vFlipped)
//						ty = texture.height - ty - 1;
//					pixels[pitch * screenY + x] = changeBrightness(texture.getPixel(tx,ty),halfBright,inverted);
//				}
//			} else
//				pixels[pitch * screenY + x] = ceilingColor;
//			
//			floorX += floorStepX;
//			floorY += floorStepY;
//		}
//	}

	int texW,texH,texIndex;
	int lastMapX = -2;
	int lastMapY = -2;
	const std::vector<Uint32> *texturePixels = nullptr;
	bool textured;
	
	// Iterate through each column in the bitmap
	for (int x = 0; x < w; x++){
		int drawX = x;
		if (getHorizFlipped())
			drawX = w - x - 1;
		// Calculate the ray position and direction
		double cameraX = 2.0 * x / double(w) - 1;
		
		double rayDirX = player->getDirX() + player->getPlaneX() * cameraX;
		double rayDirY = player->getDirY() + player->getPlaneY() * cameraX;
		
		RaycastHit *hit = player->raycast(*level, rayDirX, rayDirY);
		
		// Calculate the height of the line to draw on the screen
		double lh = h / hit->distance;
		
		int lineHeight;
		if (std::isinf(lh))
			lineHeight = h;
		else
			lineHeight = int(lh);
		
		// Calculate the lowest and highest pixel to fill in the current stripe
		int drawStart = -lineHeight / 2 + h/2;
		if (drawStart < 0)
			drawStart = 0;
			
		int drawEnd = lineHeight / 2 + h/2;
		if (drawEnd >= h)
			drawEnd = h-1;
		
		// Give the x and y sides different brightness
		double brightness = 1.0;
		if (hit->side == 1)
			brightness = 0.5;
		Uint32 shade = getShade(brightness);
		
		// Choose the wall color or texture
		if (hit->mapX != lastMapX || hit->mapY != lastMapY){
			lastMapX = hit->mapX;
			lastMapY = hit->mapY;
			texIndex = (level->get(hit->mapX,hit->mapY)) - 1;
			textured = texIndex >= 0 && texIndex < textures->getTextures()->size();
			if (textured)
				textured = textures->getTextures()->isColor(texIndex) || textures->getTextures()->isBitmap(texIndex);
			if (textured){
				texturePixels = textures->getTextures()->getPixels(texIndex,level->getHue(hit->mapX,hit->mapY),
					level->getSaturation(hit->mapX,hit->mapY),level->getLightness(hit->mapX,hit->mapY),
					level->getInverted(hit->mapX,hit->mapY));
			}
			if (textured && texturePixels){
				texW = textures->getTextures()->getWidth(texIndex);
				texH = textures->getTextures()->getHeight(texIndex);
			} else {
				texturePixels = &defaultTexture.pixels;
				texW = defaultTexture.width;
				texH = defaultTexture.height;
				textured = false;
			}
		}
		bool red = level->getRedChannel(hit->mapX,hit->mapY) || !textured;
		bool green = level->getGreenChannel(hit->mapX,hit->mapY) || !textured;
		bool blue = level->getBlueChannel(hit->mapX,hit->mapY) || !textured;
		
		if (textured && (textures->getTextures()->isColor(texIndex) || (texH == 1 && texW == 1))){
			vertLine(drawX,drawStart,drawEnd,changeBrightness(texturePixels->at(0),shade,false,red,green,blue,red1,green1,blue1));
		} else if (!textured && (defaultTexture.isColor() || (texH == 1 && texW == 1))){
			vertLine(drawX,drawStart,drawEnd,changeBrightness(defaultTexture.getPixel(0,0),shade,false,red,green,blue,red1,green1,blue1));
		} else if (textured || defaultTexture.isBitmap()){
			int tw = texW;
			int th = texH;
			bool rotated = level->getRotated(hit->mapX,hit->mapY);
			if (rotated){
				tw = texH;
				th = texW;
			}
			
			// Calculate where exactly the wall was hit
			double wallX;
			if (hit->side == 0)
				wallX = hit->startX + hit->distance * hit->dirX;
			else
				wallX = hit->startY + hit->distance * hit->dirY;
			wallX -= floor(wallX);
			
			// Calculate the x-coordinate on the texture
			int texX = int(wallX * double(tw));
			if ((hit->side == 1 && hit->dirX > 0) || (hit->side == 0 && hit->dirY < 0))
				texX = tw - texX - 1;
			if (!level->getHorizFlipped(hit->mapX,hit->mapY))
				texX = tw - texX - 1;
			
			// How much to increase the texture coordinate per screen pixel
		    double step = 1.0 * th / lineHeight;
		    // Starting texture y-coordinate
		    double texPos = (drawStart - h / 2.0 + lineHeight / 2.0) * step;
		    
		    for (int y = drawStart; y <= drawEnd; y++){
		    	double temp = texPos;
		    	// Add 0.5 around the center of the screen to avoid some noise caused by rounding
		    	if (y >= h/2-2 && y <= h/2+2)
		    		temp += 0.5;
		    	// Cast the texture coordinate to an integer and make sure it stays within texture height - 1 in case of overflow
		    	int texY = std::max(std::min(int(temp),th-1),0);
		    	if (level->getVertFlipped(hit->mapX,hit->mapY))
		    		texY = th - texY - 1;
		    		
		    	texPos += step;
		    	int tx = texX;
		    	int ty = texY;
		    	if (rotated){
		    		tx = texY;
		    		ty = texX;
				}
		    	
		    	Uint32 color;
		    	if (textured)
		    		color = getPixel(tx,ty,tw,th,*texturePixels);
		    	else
		    		color = defaultTexture.getPixel(tx,ty);
		    	int drawY = y;
		    	if (getVertFlipped())
		    		drawY = h - y - 1;
		    	pixels[pitch * drawY + drawX] = changeBrightness(color,shade,false,red,green,blue,red1,green1,blue1);
			}
		} else {
			vertLine(drawX,drawStart,drawEnd,changeBrightness(magenta,shade,false,true,true,true,red1,green1,blue1));
		}
		
		// Set the z-buffer for the sprite casting
		// The perpendicular distance is used
		zBuffer.at(x) = hit->distance;
		delete hit;
	}
	
	// Sprite casting
	
	// Sort the sprites from far to close
	for (int i = 0; i < level->getObjectCount(); i++){
		RaycastObject* obj = level->getObject(i);
		// If the current object either doesn't have a texture or is the player
		if (obj && obj->getTexture() >= 0 && obj != player && obj->getActive()){
			double distanceX = (player->getX() - obj->getX());
			double distanceY = (player->getY() - obj->getY());
			double distance = distanceX*distanceX + distanceY*distanceY;
			std::pair<double, int> order;
			order.first = distance;
			order.second = i;
			spriteOrder.push_back(order);
		}
	}
	spriteOrder.shrink_to_fit();
	
	// Sort the sprites based on distance and reverse the order (from farthest to nearest)
	std::sort(spriteOrder.begin(), spriteOrder.end());
	std::reverse(spriteOrder.begin(), spriteOrder.end());
	
	// After sorting the sprites, do the projection and draw them
	for (int i = 0; i < spriteOrder.size(); i++){
		RaycastObject *obj = level->getObject(spriteOrder.at(i).second);
		// Translate the sprite position relative to the camera
		double spriteX = obj->getX() - player->getX();
		double spriteY = obj->getY() - player->getY();
		
		texIndex = obj->getTexture();
		textured = texIndex >= 0 && texIndex < textures->getSprites()->size();
		if (textured)
			textured = textures->getSprites()->isColor(texIndex) || textures->getSprites()->isBitmap(texIndex);
		if (textured)
			texturePixels = textures->getSprites()->getPixels(texIndex,obj->getHue(),obj->getSaturation(),obj->getLightness(),obj->getInverted());
		if (textured && texturePixels){
			texW = textures->getSprites()->getWidth(texIndex);
			texH = textures->getSprites()->getHeight(texIndex);
		} else {
			texturePixels = &defaultTexture.pixels;
			texW = defaultTexture.width;
			texH = defaultTexture.height;
			textured = false;
		}
		
		if (texW == 0 || texH == 0)
			continue;
		
		double scaleX = 1.0;
		if (obj->isScaleXSet())
			scaleX = obj->getScaleX();
		
		double scaleY = 1.0;
		if (obj->isScaleYSet())
			scaleY = obj->getScaleY();
		
		if (scaleX == 0 || scaleY == 0)
			continue;
		
		bool rotated = obj->getRotated();
		int tw = (rotated) ? texH : texW;
		int th = (rotated) ? texW : texH;
		
		double op = 255.0;
		if (obj->isOpacitySet())
			op = obj->getOpacity();
		Uint32 opacity = getShade(op / 255.0);
		
		bool invert = obj->getInverted();
		
		bool doXor = false;
		if (obj->isXorSet())
			doXor = obj->getXor();
		doXor &= textured;
		
		bool negate = false;
		if (obj->isNegatedSet())
			negate = obj->getNegated();
		negate &= textured;
		
		bool hFlipped = scaleX < 0;
		bool vFlipped = scaleY < 0;
		
		double spriteZ = 0.0;
		if (obj->isZSet())
			spriteZ = obj->getZ();
		spriteZ *= th;
		spriteZ = -spriteZ;
		
		bool red = obj->getRedChannel() || !textured;
		bool green = obj->getGreenChannel() || !textured;
		bool blue = obj->getBlueChannel() || !textured;
		
		Uint32 shade = 256;
		
		// Transform the sprite with the inverse camera matrix
		
		// Required for correct matrix multiplication
		double invDet = 1.0 / (player->getPlaneX() * player->getDirY() - player->getDirX() * player->getPlaneY());
		
		double transformX = invDet * (player->getDirY() * spriteX - player->getDirX() * spriteY);
		// This is actually the depth inside the screen, what Z is in 3D
		double transformY = invDet * (-player->getPlaneY() * spriteX + player->getPlaneX() * spriteY);
		
		int spriteScreenX = int((w / 2.0) * (1 + transformX / transformY));
		
		// Calculate the heigth of the sprite on the screen
		int vMoveScreen = int(spriteZ / transformY);
		
		// Using transformY instead of the real distance prevents fisheye
		int spriteHeight = std::abs(int(h / transformY)) * std::abs(scaleY);
		// Calculate the lowest and highest pixel to fill in current stripe
		int drawStartY = -spriteHeight / 2 + h / 2 + vMoveScreen;
		if (drawStartY < 0)
			drawStartY = 0;
		int drawEndY = spriteHeight / 2 + h / 2 + vMoveScreen;
		if (drawEndY >= h)
			drawEndY = h - 1;
			
		// Calculate the width of the sprite
		// TODO: Rework to make sprites not have to be square
		int spriteWidth = std::abs(int(h / transformY * double(tw)/th)) * std::abs(scaleX);
		int drawStartX = -spriteWidth / 2 + spriteScreenX;
		if (drawStartX < 0)
			drawStartX = 0;
		int drawEndX = spriteWidth / 2 + spriteScreenX;
		if (drawEndX >= w)
			drawEndX = w-1;
		
		if (textures->getSprites()->isBitmap(texIndex)){
			// Loop through every vertical stripe of the sprite on screen
			for (int stripe = drawStartX; stripe <= drawEndX; stripe++){
				int drawX = stripe;
				if (getHorizFlipped())
					drawX = w - stripe - 1;
				int texX = int(256 * (stripe - (-spriteWidth / 2 + spriteScreenX)) * tw / spriteWidth) / 256;
				texX = std::max(std::min(texX,tw-1),0);
				if (hFlipped)
					texX = tw - texX - 1;
				// The conditions in the if are:
	            // 1. It's in front of the camera plane so you don't see things behind you
	            // 2. It's on the screen (left)
	            // 3. It's on the screen (right)
	            // 4. Z-buffer, with perpendicular distance
	            if (transformY > 0 && stripe >= 0 && stripe < w && transformY < zBuffer.at(stripe)){
	            	// For every pixel of the current stripe
	            	for (int y = drawStartY; y <= drawEndY; y++){
	            		// 256 and 128 factors to avoid floats
	            		int d = (y-vMoveScreen) * 256 - h * 128 + spriteHeight * 128;
	            		int texY = ((d * th) / spriteHeight) / 256;
	            		if (vFlipped)
	            			texY = th - texY - 1;
	            		texY = std::max(std::min(texY,th-1),0);
	            		int tx = texX;
	            		int ty = texY;
	            		if (rotated){
	            			tx = texY;
	            			ty = texX;
						}
						Uint32 color;
						if (textured)
							color = getPixel(tx,ty,texW,texH,*texturePixels);
						else
							color = defaultTexture.getPixel(texX,texY);
						int drawY = y;
						if (getVertFlipped())
							drawY = h - y - 1;
	            		pixels[pitch * drawY + drawX] = applyPixel(color, pixels[pitch * drawY + drawX], opacity, shade, doXor, negate,red,green,blue,red1,green1,blue1);
					}
				}
			}
		} else {
			Uint32 color = magenta;
			if (textured)
				color = texturePixels->at(0);
			// Loop through every vertical stripe of the sprite on screen
			for (int stripe = drawStartX; stripe <= drawEndX; stripe++){
				int drawX = stripe;
				if (getHorizFlipped())
					drawX = w - stripe - 1;
				// The conditions in the if are:
	            // 1. It's in front of the camera plane so you don't see things behind you
	            // 2. It's on the screen (left)
	            // 3. It's on the screen (right)
	            // 4. Z-buffer, with perpendicular distance
				if (transformY > 0 && stripe >= 0 && stripe < w && transformY < zBuffer.at(stripe)){
					if (opacity != 256 || (color & 0xFF000000) != 0xFF000000 || doXor || negate){
						// For every pixel of the current stripe
	            		for (int y = drawStartY; y <= drawEndY; y++){
	            			pixels[pitch * y + drawX] = applyPixel(pixels[pitch * y + drawX], color, opacity, shade, doXor, negate,red,green,blue,red1,green1,blue1);
	            		}
					} else{
						vertLine(drawX,drawStartY,drawEndY,changeBrightness(color, shade, false,red,green,blue,red1,green1,blue1));
					}
				}
			}
		}
	}
	
	image->replaceRaw(buffer->pixels,w*h*4);
}

void RaycastRenderer::releaseResources(){
	SDL_FreeSurface(buffer);
}

const char* RaycastRenderer::klassName() const{
	return "RaycastRenderer";
}