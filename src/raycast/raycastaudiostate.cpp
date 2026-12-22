#include "raycastaudiostate.h"
#include <string>
#include <ruby.h>
#include "exception.h"

VALUE RaycastAudioState::toRubyArray(VALUE arr){
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);
	rb_ary_push(arr, rb_str_new_cstr(filePath.c_str()));
	rb_ary_push(arr, (isPlaying) ? Qtrue : Qfalse);
	rb_ary_push(arr, (isLooping) ? Qtrue : Qfalse);
	rb_ary_push(arr, (isGlobal) ? Qtrue : Qfalse);
	rb_ary_push(arr, rb_float_new(volume));
	rb_ary_push(arr, rb_float_new(pitch));
	rb_ary_push(arr, rb_float_new(refDist));
	rb_ary_push(arr, rb_float_new(maxDist));
	rb_ary_push(arr, rb_float_new(timestamp));
	return arr;
}

bool RaycastAudioState::getPlaying() const{
	return isPlaying;
}

void RaycastAudioState::setPlaying(bool value){
	isPlaying = value;
}

bool RaycastAudioState::getLooping() const{
	return isLooping;
}

void RaycastAudioState::setLooping(bool value){
	isLooping = value;
}

bool RaycastAudioState::getGlobal() const{
	return isGlobal;
}

void RaycastAudioState::setGlobal(bool value){
	isGlobal = value;
}

double RaycastAudioState::getVolume() const{
	return volume;
}

void RaycastAudioState::setVolume(double value){
	if (value < 0.0 || value > 100.0)
		throw Exception(Exception::ArgumentError, "Volume must be between 0 and 100");
	volume = value;
}

double RaycastAudioState::getPitch() const{
	return pitch;
}

void RaycastAudioState::setPitch(double value){
	if (value < 50.0 || value > 200.0)
		throw Exception(Exception::ArgumentError, "Pitch must be between 50 and 200");
	pitch = value;
}

double RaycastAudioState::getRefDist() const{
	return refDist;
}

void RaycastAudioState::setRefDist(double value){
	refDist = value;
}

double RaycastAudioState::getMaxDist() const{
	return maxDist;
}

void RaycastAudioState::setMaxDist(double value){
	maxDist = value;
}

RaycastAudioState* getRaycastAudioState(const VALUE &arr){
	RaycastAudioState* audio = new RaycastAudioState();
	if (!NIL_P(arr))
		Check_Type(arr, T_ARRAY);
	else
		return audio;
	long len = RARRAY_LEN(arr);
	if (len >= 1){
		VALUE path = rb_ary_entry(arr, 0);
		if (!NIL_P(path)){
			Check_Type(path, T_STRING);
			audio->filePath = std::string(RSTRING_PTR(path), RSTRING_LEN(path));
		}
	}
	if (len >= 2)
		audio->isPlaying = RTEST(rb_ary_entry(arr, 1));
	if (len >= 3)
		audio->isLooping = RTEST(rb_ary_entry(arr, 2));
	if (len >= 4)
		audio->isGlobal = RTEST(rb_ary_entry(arr, 3));
	if (len >= 5)
		audio->volume = NUM2DBL(rb_ary_entry(arr, 4));
	if (len >= 6)
		audio->pitch = NUM2DBL(rb_ary_entry(arr, 5));
	if (len >= 7)
		audio->refDist = NUM2DBL(rb_ary_entry(arr, 6));
	if (len >= 8)
		audio->maxDist = NUM2DBL(rb_ary_entry(arr, 7));
	if (len >= 9)
		audio->timestamp = NUM2DBL(rb_ary_entry(arr, 8));
	return audio;
}

VALUE RaycastPositionalAudioState::toRubyArrayPos(VALUE arr){
	arr = RaycastAudioState::toRubyArray(arr);
	rb_ary_push(arr, rb_float_new(x));
	rb_ary_push(arr, rb_float_new(y));
	return arr;
}

double RaycastPositionalAudioState::getX() const{
	return x;
}

void RaycastPositionalAudioState::setX(double value){
	x = value;
}

double RaycastPositionalAudioState::getY() const{
	return y;
}

void RaycastPositionalAudioState::setY(double value){
	y = value;
}

RaycastPositionalAudioState* getRaycastPositionalAudioState(const VALUE &arr){
	RaycastPositionalAudioState* audio = new RaycastPositionalAudioState();
	if (!NIL_P(arr))
		Check_Type(arr, T_ARRAY);
	else
		return audio;
	long len = RARRAY_LEN(arr);
	if (len >= 1){
		VALUE path = rb_ary_entry(arr, 0);
		if (!NIL_P(path)){
			Check_Type(path, T_STRING);
			audio->filePath = std::string(RSTRING_PTR(path), RSTRING_LEN(path));
		}
	}
	if (len >= 2)
		audio->isPlaying = RTEST(rb_ary_entry(arr, 1));
	if (len >= 3)
		audio->isLooping = RTEST(rb_ary_entry(arr, 2));
	if (len >= 4)
		audio->isGlobal = RTEST(rb_ary_entry(arr, 3));
	if (len >= 5)
		audio->volume = NUM2DBL(rb_ary_entry(arr, 4));
	if (len >= 6)
		audio->pitch = NUM2DBL(rb_ary_entry(arr, 5));
	if (len >= 7)
		audio->refDist = NUM2DBL(rb_ary_entry(arr, 6));
	if (len >= 8)
		audio->maxDist = NUM2DBL(rb_ary_entry(arr, 7));
	if (len >= 9)
		audio->timestamp = NUM2DBL(rb_ary_entry(arr, 8));
	if (len >= 10)
		audio->x = NUM2DBL(rb_ary_entry(arr, 9));
	if (len >= 11)
		audio->y = NUM2DBL(rb_ary_entry(arr, 10));
	
	return audio;
}