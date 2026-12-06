#include "raycastobject.h"
#include "raycastutils.h"
#include "raycastspritecontrols.h"
#include <ruby.h>
#include <cmath>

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