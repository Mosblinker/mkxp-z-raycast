#include "raycastspritecontrols.h"
#include <ruby.h>
#include "exception.h"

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