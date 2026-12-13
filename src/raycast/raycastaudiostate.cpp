#include "raycastaudiostate.h"
#include <string>
#include <ruby.h>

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

RaycastAudioState getRaycastAudioState(const VALUE &arr){
	RaycastAudioState audio;
	if (!NIL_P(arr))
		Check_Type(arr, T_ARRAY);
	else
		return audio;
	long len = RARRAY_LEN(arr);
	if (len >= 1){
		VALUE path = rb_ary_entry(arr, 0);
		if (!NIL_P(path)){
			Check_Type(path, T_STRING);
			audio.filePath = std::string(RSTRING_PTR(path), RSTRING_LEN(path));
		}
	}
	if (len >= 2)
		audio.isPlaying = RTEST(rb_ary_entry(arr, 1));
	if (len >= 3)
		audio.isLooping = RTEST(rb_ary_entry(arr, 2));
	if (len >= 4)
		audio.isGlobal = RTEST(rb_ary_entry(arr, 3));
	if (len >= 5)
		audio.volume = NUM2DBL(rb_ary_entry(arr, 4));
	if (len >= 6)
		audio.pitch = NUM2DBL(rb_ary_entry(arr, 5));
	if (len >= 7)
		audio.refDist = NUM2DBL(rb_ary_entry(arr, 6));
	if (len >= 8)
		audio.maxDist = NUM2DBL(rb_ary_entry(arr, 7));
	if (len >= 9)
		audio.timestamp = NUM2DBL(rb_ary_entry(arr, 8));
	return audio;
}