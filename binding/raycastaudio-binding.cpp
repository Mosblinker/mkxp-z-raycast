#include "raycast-binding-types.h"

VALUE rb_cRaycastAudio = Qnil;
VALUE rb_cPositionalRaycastAudio = Qnil;

void RaycastAudioState::initFromRubyCommon(VALUE arr, const char* type, int minLength){
	Check_Type(arr, T_ARRAY);

	long len = RARRAY_LEN(arr);
	if (RARRAY_LEN(arr) < minLength)
		rb_raise(rb_eArgError, "Corrupted %s marshal data", type);
	VALUE path = rb_ary_entry(arr, 0);
	if (!NIL_P(path)){
		Check_Type(path, T_STRING);
		filePath = std::string(RSTRING_PTR(path), RSTRING_LEN(path));
	}
	flags = NUM2INT(rb_ary_entry(arr, 1));
	loops = NUM2INT(rb_ary_entry(arr, 2));
	volume = NUM2DBL(rb_ary_entry(arr, 3));
	pitch = NUM2DBL(rb_ary_entry(arr, 4));
	refDist = NUM2DBL(rb_ary_entry(arr, 5));
	maxDist = NUM2DBL(rb_ary_entry(arr, 6));
	rolloff = NUM2DBL(rb_ary_entry(arr, 7));
	timestamp = NUM2DBL(rb_ary_entry(arr, 8));
	pitchRange = NUM2DBL(rb_ary_entry(arr, 9));
	currPitch = NUM2DBL(rb_ary_entry(arr, 10));
	// currentLoop = NUM2INT(rb_ary_entry(arr, 10));
}

RaycastAudioState::RaycastAudioState(VALUE arr){
	initFromRubyCommon(arr, "RaycastAudio", 11);
}

VALUE RaycastAudioState::toMarshalArray(VALUE arr) const{
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);
	rb_ary_push(arr, rb_str_new_cstr(filePath.c_str()));
	rb_ary_push(arr, rb_fix_new(flags));
	rb_ary_push(arr, rb_fix_new(loops));
	rb_ary_push(arr, rb_float_new(volume));
	rb_ary_push(arr, rb_float_new(pitch));
	rb_ary_push(arr, rb_float_new(refDist));
	rb_ary_push(arr, rb_float_new(maxDist));
	rb_ary_push(arr, rb_float_new(rolloff));
	rb_ary_push(arr, rb_float_new(timestamp));
	rb_ary_push(arr, rb_float_new(pitchRange));
	rb_ary_push(arr, rb_float_new(currPitch));
	// rb_ary_push(arr, rb_fix_new(currentLoop));
	return arr;
}

RaycastPositionalAudioState::RaycastPositionalAudioState(VALUE arr){
	initFromRubyCommon(arr, "PositionalRaycastAudio", 13);
	x = NUM2DBL(rb_ary_entry(arr, 11));
	y = NUM2DBL(rb_ary_entry(arr, 12));
}

VALUE RaycastPositionalAudioState::toMarshalArray(VALUE arr) const{
	arr = RaycastAudioState::toMarshalArray(arr);
	rb_ary_push(arr, rb_float_new(x));
	rb_ary_push(arr, rb_float_new(y));
	return arr;
}

VALUE wrapRaycast(RaycastAudioState* obj){
	if (!obj)
		return Qnil;
	if (!NIL_P(obj->rubySelf))
		return obj->rubySelf;
	else{
		VALUE rubyClass = rb_cRaycastAudio;
		rb_data_type_t type = RaycastAudioType;
		switch(obj->type()){
			case(0):
				rubyClass = rb_cRaycastAudio;
				type = RaycastAudioType;
				break;
			case(1):
				rubyClass = rb_cPositionalRaycastAudio;
				type = PositionalRaycastAudioType;
				break;
		}
		VALUE objRuby = TypedData_Wrap_Struct(rubyClass, &type, obj);
		obj->rubySelf = objRuby;
		return objRuby;
	}
}

// Define the structure for RaycastAudioState and child classes
static void raycastAudioFree(void *ptr){
	delete static_cast<RaycastAudioState*>(ptr);
}

const rb_data_type_t RaycastAudioType = {
	"RaycastAudio",
	{
		nullptr,
		raycastAudioFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add Positional RaycastAudioState
static void positionalRaycastAudioFree(void *ptr){
	delete static_cast<RaycastPositionalAudioState*>(ptr);
}

const rb_data_type_t PositionalRaycastAudioType = {
	"PositionalRaycastAudio",
	{
		nullptr,
		positionalRaycastAudioFree,
		nullptr
	},
	&RaycastAudioType,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastAudioState methods
static VALUE raycastAudioAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastAudioType, nullptr);
}

RB_METHOD_GUARD(RaycastAudioInitialize){
	RaycastAudioState *audio = 0;
	
	if (argc == 1){
		VALUE obj;
		
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
		
		if (rb_typeddata_is_kind_of(obj, &RaycastAudioType)){
			RaycastAudioState *o = getPrivateData<RaycastAudioState>(obj);
			audio = new RaycastAudioState(*o);
		} else {
			Check_Type(obj, T_STRING);
			audio = new RaycastAudioState();
			audio->filePath = std::string(RSTRING_PTR(obj), RSTRING_LEN(obj));
		}
	} else {
		audio = new RaycastAudioState();
		const char* str;
		double volume = 100.0;
		double pitch = 100.0;
		int loops = 0;
		bool isGlobal = false;
		double refDist = 2.0;
		double maxDist = 20.0;
		double rolloff = 100.0;
		double range = 16.0;
		bool blocked = true;
		bool muffle = true;
		
		if (argc <= 6){
			VALUE globalOrRef = Qfalse;
			rb_get_args(argc, argv, "zf|ffio", &str, &volume, &pitch, &range, &loops, &globalOrRef RB_ARG_END);
			
			if (globalOrRef == Qtrue || globalOrRef == Qfalse)
				isGlobal = globalOrRef == Qtrue;
			else if (RB_FLOAT_TYPE_P(globalOrRef) || FIXNUM_P(globalOrRef) || RB_TYPE_P(globalOrRef, T_BIGNUM))
				refDist = NUM2DBL(globalOrRef);
			else
				throw Exception(Exception::TypeError, "Argument 5 is %s, expected Float, True, or False", rb_obj_classname(globalOrRef));
		} else {
			rb_get_args(argc, argv, "zfffiff|fbb", &str, &volume, &pitch, &range, &loops, &refDist, &maxDist, &rolloff, &blocked, &muffle RB_ARG_END);
		}
		
		audio->filePath = str;
		audio->setGlobal(isGlobal);
		audio->setBlockedByWalls(blocked);
		audio->setProgressivelyMuffled(muffle);
		audio->setVolume(volume);
		audio->setPitch(pitch);
		audio->setLoops(loops);
		audio->setRefDist(refDist);
		audio->setMaxDist(maxDist);
		audio->setRolloff(rolloff);
		audio->setPitchRange(pitchRange);
	}
	
	RTYPEDDATA_DATA(self) = audio;
	audio->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD(RaycastAudioGetPath){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	return rb_str_new_cstr(o->filePath.c_str());
}

RB_METHOD_GUARD(RaycastAudioSetPath){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	const char* path;
	rb_get_args(argc, argv, "z", &path RB_ARG_END);
	o->filePath = path;
	
	return *argv;
}
RB_METHOD_GUARD_END

DEF_PROP(RaycastAudioState, double, Volume, float, rb_float_new);
DEF_PROP(RaycastAudioState, double, Pitch, float, rb_float_new);
DEF_PROP(RaycastAudioState, double, RefDist, float, rb_float_new);
DEF_PROP(RaycastAudioState, double, MaxDist, float, rb_float_new);
DEF_PROP(RaycastAudioState, double, Rolloff, float, rb_float_new);
DEF_PROP(RaycastAudioState, bool, Playing, bool, rb_bool_new);
DEF_PROP_I(RaycastAudioState, Loops);
DEF_PROP(RaycastAudioState, bool, Global, bool, rb_bool_new);
DEF_PROP(RaycastAudioState, double, PitchRange, float, rb_float_new);
DEF_PROP(RaycastAudioState, bool, BlockedByWalls, bool, rb_bool_new);
DEF_PROP(RaycastAudioState, bool, ProgressivelyMuffled, bool, rb_bool_new);

RB_METHOD(RaycastAudioGetLooping){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	return rb_bool_new(o->getLooping());
}

RB_METHOD(RaycastAudioGetLoopingInfinite){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	return rb_bool_new(o->isLoopingInfinite());
}

RB_METHOD(RaycastAudioSetLoopingInfinite){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	o->loops = -1;
	return *argv;
}

RB_METHOD(RaycastAudioSetLoopSingle){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	o->loops = 0;
	return *argv;
}

RB_METHOD(RaycastAudioGetTimestamp){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	return rb_float_new(o->timestamp);
}

// RB_METHOD(RaycastAudioGetCurrentLoop){
// 	RB_UNUSED_PARAM;
// 	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
// 	return rb_fix_new(o->currentLoop);
// }

RB_METHOD(RaycastAudioRestart){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	o->restart();
	return *argv;
}

RB_METHOD(RaycastAudioStart){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	o->setPlaying(true);
	return *argv;
}

RB_METHOD(RaycastAudioStop){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	o->setPlaying(false);
	return *argv;
}

RB_METHOD(RaycastAudioToString){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	return rb_sprintf("#<%s path=%s, playing=%s, loops=%d, global=%s, volume=%.6g, pitch=%.6g, reference_distance=%.6g, maximum_distance=%.6g, rolloff_factor=%.6g>",
		rb_obj_classname(self), o->filePath.c_str(), boolToString(o->getPlaying()).c_str(), o->loops, 
		boolToString(o->getGlobal()).c_str(),o->volume,o->pitch,o->refDist,o->maxDist,o->rolloff);
}

RB_METHOD_GUARD(RaycastAudioEquals){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	VALUE obj;
		
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	
	RaycastAudioState* value = 0;
	
	if (NIL_P(obj))
		value = nullptr;
	else if (rb_typeddata_is_kind_of(obj, &RaycastAudioType))
		value = getPrivateData<RaycastAudioState>(obj);
	else
		return Qfalse;
	
	return rb_bool_new(areEquivalent(o,value));
}
RB_METHOD_GUARD_END

// Add Positional RaycastAudioState methods
static VALUE positionalRaycastAudioAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &PositionalRaycastAudioType, nullptr);
}

RB_METHOD_GUARD(PositionalRaycastAudioInitialize){
	RaycastPositionalAudioState *audio = 0;
	
	if (argc == 1){
		VALUE obj;
		
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
		
		RaycastPositionalAudioState *o = getPrivateDataCheck<RaycastPositionalAudioState>(obj, PositionalRaycastAudioType);
		audio = new RaycastPositionalAudioState(*o);
	} else if (argc == 3){
		double x, y;
		VALUE obj;
		
		rb_get_args(argc, argv, "ffo", &x, &y, &obj RB_ARG_END);
		
		if (rb_typeddata_is_kind_of(obj, &RaycastAudioType)){
			RaycastAudioState *o = getPrivateData<RaycastAudioState>(obj);
			audio = new RaycastPositionalAudioState(x,y,*o);
		} else {
			audio = new RaycastPositionalAudioState();
			audio->x = x;
			audio->y = y;
			Check_Type(obj, T_STRING);
			audio->filePath = std::string(RSTRING_PTR(obj), RSTRING_LEN(obj));
		}
	} else {
		audio = new RaycastPositionalAudioState();
		double x, y;
		const char* str;
		double volume = 100.0;
		double pitch = 100.0;
		int loops = 0;
		bool isGlobal = false;
		double refDist = 2.0;
		double maxDist = 20.0;
		double rolloff = 100.0;
		double range = 16.0;
		bool blocked = true;
		bool muffle = true;
		
		if (argc <= 7){
			VALUE globalOrRef = Qfalse;
			rb_get_args(argc, argv, "ffzf|ffio", &x, &y, &str, &volume, &pitch, &range, &loops, &globalOrRef RB_ARG_END);
			
			if (globalOrRef == Qtrue || globalOrRef == Qfalse)
				isGlobal = globalOrRef == Qtrue;
			else if (RB_FLOAT_TYPE_P(globalOrRef) || FIXNUM_P(globalOrRef) || RB_TYPE_P(globalOrRef, T_BIGNUM))
				refDist = NUM2DBL(globalOrRef);
			else
				throw Exception(Exception::TypeError, "Argument 5 is %s, expected Float, True, or False", rb_obj_classname(globalOrRef));
		} else {
			rb_get_args(argc, argv, "ffzfffiff|fbb", &x, &y, &str, &volume, &pitch, &range, &loops, &refDist, &maxDist, &rolloff, &blocked, &muffle RB_ARG_END);
		}
		
		audio->x = x;
		audio->y = y;
		audio->filePath = str;
		audio->setGlobal(isGlobal);
		audio->setBlockedByWalls(blocked);
		audio->setProgressivelyMuffled(muffle);
		audio->setVolume(volume);
		audio->setPitch(pitch);
		audio->setLoops(loops);
		audio->setRefDist(refDist);
		audio->setMaxDist(maxDist);
		audio->setRolloff(rolloff);
		audio->setPitchRange(pitchRange);
	}
	
	RTYPEDDATA_DATA(self) = audio;
	audio->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

DEF_PROP(RaycastPositionalAudioState, double, X, float, rb_float_new);
DEF_PROP(RaycastPositionalAudioState, double, Y, float, rb_float_new);

RB_METHOD(RaycastPositionalAudioToString){
	RB_UNUSED_PARAM;
	RaycastPositionalAudioState *o = getPrivateData<RaycastPositionalAudioState>(self);
	
	return rb_sprintf("#<%s x=%.6g, y=%.6g, path=%s, playing=%s, loops=%d, global=%s, volume=%.6g, pitch=%.6g, reference_distance=%.6g, maximum_distance=%.6g, rolloff_factor=%.6g>",
		rb_obj_classname(self), o->x, o->y, o->filePath.c_str(), boolToString(o->getPlaying()).c_str(), o->loops, 
		boolToString(o->getGlobal()).c_str(),o->volume,o->pitch,o->refDist,o->maxDist,o->rolloff);
}

RB_METHOD_GUARD(RaycastPositionalAudioEquals){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	VALUE obj;
		
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	
	RaycastAudioState* value = 0;
	
	if (NIL_P(obj))
		value = nullptr;
	else if (rb_typeddata_is_kind_of(obj, &PositionalRaycastAudioType))
		value = getPrivateData<RaycastPositionalAudioState>(obj);
	else
		return Qfalse;
	
	return rb_bool_new(areEquivalent(o,value));
}
RB_METHOD_GUARD_END

// Save and load methods
RB_METHOD(RaycastAudioMarshalDump){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	return o->toMarshalArray();
}

RB_METHOD_GUARD(RaycastAudioMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastAudioState *o = new RaycastAudioState(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(PositionalRaycastAudioMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastPositionalAudioState *o = new RaycastPositionalAudioState(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

void raycastAudioBindingsInit(){
	// Register the RaycastAudioState class and methods
	rb_cRaycastAudio = rb_define_class("RaycastAudio", rb_cObject);
	rb_define_alloc_func(rb_cRaycastAudio, raycastAudioAllocate);
	
	_rb_define_method(rb_cRaycastAudio,"initialize",RaycastAudioInitialize);
	_rb_define_method(rb_cRaycastAudio,"path",RaycastAudioGetPath);
	_rb_define_method(rb_cRaycastAudio,"path=",RaycastAudioSetPath);
	_rb_define_method(rb_cRaycastAudio,"volume",RaycastAudioStateGetVolume);
	_rb_define_method(rb_cRaycastAudio,"volume=",RaycastAudioStateSetVolume);
	_rb_define_method(rb_cRaycastAudio,"pitch",RaycastAudioStateGetPitch);
	_rb_define_method(rb_cRaycastAudio,"pitch=",RaycastAudioStateSetPitch);
	_rb_define_method(rb_cRaycastAudio,"reference_distance",RaycastAudioStateSetRefDist);
	_rb_define_method(rb_cRaycastAudio,"reference_distance=",RaycastAudioStateGetRefDist);
	_rb_define_method(rb_cRaycastAudio,"maximum_distance",RaycastAudioStateGetMaxDist);
	_rb_define_method(rb_cRaycastAudio,"maximum_distance=",RaycastAudioStateSetMaxDist);
	_rb_define_method(rb_cRaycastAudio,"rolloff_factor",RaycastAudioStateGetRolloff);
	_rb_define_method(rb_cRaycastAudio,"rolloff_factor=",RaycastAudioStateSetRolloff);
	_rb_define_method(rb_cRaycastAudio,"pitch_range",RaycastAudioStateGetPitchRange);
	_rb_define_method(rb_cRaycastAudio,"pitch_range=",RaycastAudioStateSetPitchRange);
	_rb_define_method(rb_cRaycastAudio,"timestamp",RaycastAudioGetTimestamp);
	_rb_define_method(rb_cRaycastAudio,"playing?",RaycastAudioStateGetPlaying);
	_rb_define_method(rb_cRaycastAudio,"playing=",RaycastAudioStateSetPlaying);
	_rb_define_method(rb_cRaycastAudio,"loops?",RaycastAudioStateGetLoops);
	_rb_define_method(rb_cRaycastAudio,"loops=",RaycastAudioStateSetLoops);
	_rb_define_method(rb_cRaycastAudio,"looping?",RaycastAudioGetLooping);
	_rb_define_method(rb_cRaycastAudio,"loop_infinitely?",RaycastAudioGetLoopingInfinite);
	_rb_define_method(rb_cRaycastAudio,"loop_infinitely",RaycastAudioSetLoopingInfinite);
	_rb_define_method(rb_cRaycastAudio,"loop_none",RaycastAudioSetLoopSingle);
	_rb_define_method(rb_cRaycastAudio,"global?",RaycastAudioStateSetGlobal);
	_rb_define_method(rb_cRaycastAudio,"global=",RaycastAudioStateGetGlobal);
	_rb_define_method(rb_cRaycastAudio,"blocked_by_walls?",RaycastAudioStateSetBlockedByWalls);
	_rb_define_method(rb_cRaycastAudio,"blocked_by_walls=",RaycastAudioStateGetBlockedByWalls);
	_rb_define_method(rb_cRaycastAudio,"progressively_muffled?",RaycastAudioStateSetProgressivelyMuffled);
	_rb_define_method(rb_cRaycastAudio,"progressively_muffled=",RaycastAudioStateGetProgressivelyMuffled);
	_rb_define_method(rb_cRaycastAudio,"start",RaycastAudioStart);
	_rb_define_method(rb_cRaycastAudio,"restart",RaycastAudioRestart);
	_rb_define_method(rb_cRaycastAudio,"stop",RaycastAudioStop);
	_rb_define_method(rb_cRaycastAudio,"inspect",RaycastAudioToString);
	_rb_define_method(rb_cRaycastAudio,"to_s",RaycastAudioToString);
	_rb_define_method(rb_cRaycastAudio,"==",RaycastAudioEquals);
	
	_rb_define_method(rb_cRaycastAudio,"marshal_dump",RaycastAudioMarshalDump);
	_rb_define_method(rb_cRaycastAudio,"marshal_load",RaycastAudioMarshalLoad);
	
	// Register the RaycastPositionalAudioState class and methods
	rb_cPositionalRaycastAudio = rb_define_class("PositionalRaycastAudio", rb_cRaycastAudio);
	rb_define_alloc_func(rb_cPositionalRaycastAudio, positionalRaycastAudioAllocate);
	
	_rb_define_method(rb_cPositionalRaycastAudio,"initialize",PositionalRaycastAudioInitialize);
	_rb_define_method(rb_cPositionalRaycastAudio,"x",RaycastPositionalAudioStateGetX);
	_rb_define_method(rb_cPositionalRaycastAudio,"x=",RaycastPositionalAudioStateSetX);
	_rb_define_method(rb_cPositionalRaycastAudio,"y",RaycastPositionalAudioStateGetY);
	_rb_define_method(rb_cPositionalRaycastAudio,"y=",RaycastPositionalAudioStateSetY);
	_rb_define_method(rb_cPositionalRaycastAudio,"==",RaycastPositionalAudioEquals);
	_rb_define_method(rb_cPositionalRaycastAudio,"inspect",RaycastPositionalAudioToString);
	_rb_define_method(rb_cPositionalRaycastAudio,"to_s",RaycastPositionalAudioToString);
	
	_rb_define_method(rb_cPositionalRaycastAudio,"marshal_load",PositionalRaycastAudioMarshalLoad);
}