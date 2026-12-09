#include "raycastobject.h"
#include "raycastutils.h"
#include <ruby.h>
#include <cmath>

RaycastObject::RaycastObject(double x,double y,double dir,double radius,int texture){
	flags = 0x0000000F;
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
	opacity = 255;
	scaleX = 1.0;
	scaleY = 1.0;
	z = 0.0;
	rubySelf = Qnil;
}

RaycastObject::RaycastObject() : RaycastObject(0.0,0.0) {}

RaycastObject::RaycastObject(const RaycastObject &obj): RaycastObject(obj.getX(),obj.getY(),0.0,obj.getRadius(),obj.getTexture()){
	dir.x = obj.getDirX();
	dir.y = obj.getDirY();
	flags = obj.getFlags();
	opacity = obj.getOpacity();
	scaleX = obj.getScaleX();
	scaleY = obj.getScaleY();
	z = obj.getZ();
	setHSL(obj.getHue(),obj.getSaturation(),obj.getLightness());
}

void RaycastObject::initFromArray(const VALUE &arr, const char* type, int minLength){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < minLength)
		rb_raise(rb_eArgError, "corrupted %s marshal data", type);
	x = NUM2DBL(rb_ary_entry(arr, 0));
	y = NUM2DBL(rb_ary_entry(arr, 1));
	dir.x = NUM2DBL(rb_ary_entry(arr, 2));
	dir.y = NUM2DBL(rb_ary_entry(arr, 3));
	flags = NUM2INT(rb_ary_entry(arr, 4));
	radius = NUM2DBL(rb_ary_entry(arr, 5));
	texture = NUM2INT(rb_ary_entry(arr, 6));
	opacity = NUM2DBL(rb_ary_entry(arr, 7));
	scaleX = NUM2DBL(rb_ary_entry(arr, 8));
	scaleY = NUM2DBL(rb_ary_entry(arr, 9));
	z = NUM2DBL(rb_ary_entry(arr, 10));
	hue = NUM2DBL(rb_ary_entry(arr, 11));
	saturation = NUM2DBL(rb_ary_entry(arr, 12));
	lightness = NUM2DBL(rb_ary_entry(arr, 13));
}

RaycastObject::RaycastObject(const VALUE &arr) : RaycastObject(){
	initFromArray(arr,"RaycastObject",14);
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

void RaycastObject::setOpacity(double value){
	if (value < 0 || value > 255)
		throw Exception(Exception::ArgumentError, "Opacity must be between 0 and 255");
	opacity = value;
}

double RaycastObject::getOpacity() const{
	return opacity;
}

void RaycastObject::setScaleX(double value){
	scaleX = value;
}

double RaycastObject::getScaleX() const{
	return scaleX;
}

void RaycastObject::setScaleY(double value){
	scaleY = value;
}

double RaycastObject::getScaleY() const{
	return scaleY;
}

void RaycastObject::setScale(double x, double y){
	setScaleX(x);
	setScaleY(y);
}

void RaycastObject::setScale(double scale){
	setScale(scale,scale);
}

bool RaycastObject::isHorizFlipped() const{
	return scaleX < 0;
}

bool RaycastObject::isVertFlipped() const{
	return scaleY < 0;
}

void RaycastObject::setZ(double value){
	z = value;
}

double RaycastObject::getZ() const{
	return z;
}

int RaycastObject::getFlags() const{
	return flags;
}

void RaycastObject::setFlags(int flags){
	this->flags = flags;
}

void RaycastObject::setFlag(int flag, bool value){
	if (value)
		flags |= flag;
	else
		flags &= ~flag;
}

bool RaycastObject::isFlagSet(int flag) const{
	return (flags & flag) != 0;
}

void RaycastObject::setActive(bool value){
	setFlag(0x00000001,value);
}

bool RaycastObject::getActive() const{
	return isFlagSet(0x00000001);
}

void RaycastObject::setRedChannel(bool value){
	setFlag(0x00000002,value);
}

bool RaycastObject::getRedChannel() const{
	return isFlagSet(0x00000002);
}

void RaycastObject::setGreenChannel(bool value){
	setFlag(0x00000004,value);
}

bool RaycastObject::getGreenChannel() const{
	return isFlagSet(0x00000004);
}

void RaycastObject::setBlueChannel(bool value){
	setFlag(0x00000008,value);
}

bool RaycastObject::getBlueChannel() const{
	return isFlagSet(0x00000008);
}

void RaycastObject::setInverted(bool value){
	setFlag(0x00000010,value);
}

bool RaycastObject::getInverted() const{
	return isFlagSet(0x00000010);
}

void RaycastObject::setRotated(bool value){
	setFlag(0x00000020,value);
}

bool RaycastObject::getRotated() const{
	return isFlagSet(0x00000020);
}

void RaycastObject::setXorMode(bool value){
	setFlag(0x00000040,value);
}

bool RaycastObject::getXorMode() const{
	return isFlagSet(0x00000040);
}

void RaycastObject::setNegated(bool value){
	setFlag(0x00000080,value);
}

bool RaycastObject::getNegated() const{
	return isFlagSet(0x00000080);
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
	if (NIL_P(arr))
		arr = rb_ary_new();
	rb_ary_push(arr, rb_float_new(x));
	rb_ary_push(arr, rb_float_new(y));
	rb_ary_push(arr, rb_float_new(dir.x));
	rb_ary_push(arr, rb_float_new(dir.y));
	rb_ary_push(arr, rb_fix_new(flags));
	rb_ary_push(arr, rb_float_new(radius));
	rb_ary_push(arr, rb_fix_new(texture));
	rb_ary_push(arr, rb_float_new(opacity));
	rb_ary_push(arr, rb_float_new(scaleX));
	rb_ary_push(arr, rb_float_new(scaleY));
	rb_ary_push(arr, rb_float_new(z));
	rb_ary_push(arr, rb_float_new(hue));
	rb_ary_push(arr, rb_float_new(saturation));
	rb_ary_push(arr, rb_float_new(lightness));
	return arr;
}