#include "raycastsprite.h"
#include "raycastutils.h"
#include <ruby.h>
#include <string>
#include <vector>
#include "exception.h"

RaycastSpritePath::RaycastSpritePath(const std::string &path, int directions, int frames){
	rubySelf = Qnil;
	this -> path = std::string(path);
	setDirections(directions);
	setFrameCount(frames);
}

RaycastSpritePath::RaycastSpritePath(const char* path, int directions, int frames){
	rubySelf = Qnil;
	this -> path = std::string(path);
	setDirections(directions);
	setFrameCount(frames);
}

RaycastSpritePath::RaycastSpritePath(VALUE arr){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < 4)
		rb_raise(rb_eArgError, "Corrupted RaycastSpritePath marshal data");
	VALUE str = rb_ary_entry(arr, 0);
	Check_Type(str, T_STRING);
	this -> path = std::string(RSTRING_PTR(str), RSTRING_LEN(str));
	this -> frames = NUM2INT(rb_ary_entry(arr, 1));
	this -> directions = NUM2INT(rb_ary_entry(arr, 2));
	
	durations.resize(frames, ONE_SIXITH);
	VALUE dur = rb_ary_entry(arr, 3);
	Check_Type(dur, T_ARRAY);
	long len = RARRAY_LEN(dur);
	
	for (int i = 0; i < len && i < frames; i++)
		durations.at(i) = NUM2DBL(rb_ary_entry(dur, i));
}

RaycastSpritePath::RaycastSpritePath(const RaycastSpritePath &path){
	rubySelf = Qnil;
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

VALUE RaycastSpritePath::toMarshalArray(){
	return toMarshalArray(rb_ary_new());
}

VALUE RaycastSpritePath::toMarshalArray(VALUE arr){
	if (NIL_P(arr))
		arr = rb_ary_new();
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