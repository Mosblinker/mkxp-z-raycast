#include "raycast-binding-types.h"

VALUE rb_cRaycastSprite = Qnil;
VALUE rb_cRaycastSpriteDurations = Qnil;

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

VALUE RaycastSpritePath::toMarshalArray(VALUE arr) const{
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);
	
	rb_ary_push(arr, rb_str_new_cstr(path.c_str()));
	rb_ary_push(arr, rb_fix_new(frames));
	rb_ary_push(arr, rb_fix_new(directions));
	VALUE dur = rb_ary_new();
	for (int i = 0; i < frames; i++){
		rb_ary_push(dur, rb_float_new(getDuration(i)));
	}
	rb_ary_push(arr, dur);
	return arr;
}

VALUE wrapRaycast(RaycastSpritePath* obj){
	if (!obj)
		return Qnil;
	if (NIL_P(obj->rubySelf))
		obj->rubySelf = TypedData_Wrap_Struct(rb_cRaycastSprite, &RaycastSpriteType, obj);
	return obj->rubySelf;
}

RaycastSpritePath* getSpritePath(VALUE value, int argIndex, bool canBeNil, const char* additionalTypes){
	if (RB_TYPE_P(value, T_STRING))
		return new RaycastSpritePath(std::string(RSTRING_PTR(value), RSTRING_LEN(value)));
	else if (rb_typeddata_is_kind_of(value, &RaycastSpriteType))
		return getPrivateData<RaycastSpritePath>(value);
	else if (NIL_P(value)){
		if (canBeNil)
			return nullptr;
		else
			throw Exception(Exception::TypeError, "Argument %d is %s, expected either %sString or RaycastSprite", argIndex, rb_obj_classname(value), additionalTypes);
	} else 
		throw Exception(Exception::TypeError, "Argument %d is %s, expected either %sString, RaycastSprite, or nil", argIndex, rb_obj_classname(value), additionalTypes);
}

RaycastSpritePath* getPathFromHashValue(VALUE value){
	if (RB_TYPE_P(value, T_STRING))
		return new RaycastSpritePath(std::string(RSTRING_PTR(value), RSTRING_LEN(value)));
	else if (rb_typeddata_is_kind_of(value, &RaycastSpriteType))
		return getPrivateData<RaycastSpritePath>(value);
	else if (NIL_P(value))
		return nullptr;
	else
		throw Exception(Exception::TypeError, "Hash value is %s, expected either String, RaycastSprite, or nil", rb_obj_classname(value));
}

// Add RaycastPath
void raycastSpriteMark(void *ptr){
	RaycastSpritePath *o = static_cast<RaycastSpritePath*>(ptr);
	if (o && !NIL_P(o->durationRuby)){
		rb_gc_mark(o->durationRuby);
	}
}

static void raycastSpriteFree(void *ptr){
	delete static_cast<RaycastSpritePath*>(ptr);
}

const rb_data_type_t RaycastSpriteType = {
	"RaycastSprite",
	{
		raycastSpriteMark,
		raycastSpriteFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static void raycastSpriteDurationsMark(void *ptr){
	RaycastSpritePathDurations *path = static_cast<RaycastSpritePathDurations*>(ptr);
	if (path && !NIL_P(path->pathRuby)){
		rb_gc_mark(path->pathRuby);
	}
}

static void raycastSpriteDurationsFree(void *ptr){
	delete static_cast<RaycastSpritePathDurations*>(ptr);
}

const rb_data_type_t RaycastSpriteDurationsType = {
	"RaycastSpriteDurations",
	{
		raycastSpriteDurationsMark,
		raycastSpriteDurationsFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastSprite methods
static VALUE raycastSpriteAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastSpriteType, nullptr);
}

// Sprite Texture Path class methods
RB_METHOD_GUARD(RaycastSpritePathInitialize){
	RaycastSpritePath *path = 0;
	
	if (argc == 1){
		VALUE obj;
		
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
		
		if (rb_typeddata_is_kind_of(obj, &RaycastSpriteType)){
			RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(obj);
			path = new RaycastSpritePath(*o);
		} else {
			Check_Type(obj, T_STRING);
			path = new RaycastSpritePath(std::string(RSTRING_PTR(obj), RSTRING_LEN(obj)));
		}
	} else{
		const char* str;
		int directions;
		int frames = 1;
		VALUE arr = Qnil;
		
		rb_get_args(argc, argv, "zi|io", &str, &directions, &frames, &arr RB_ARG_END);
		
		path = new RaycastSpritePath(std::string(str),directions,frames);
		if (!NIL_P(arr)){
			Check_Type(arr, T_ARRAY);
			long len = RARRAY_LEN(arr);
			if (len > frames)
				throw Exception(Exception::ArgumentError, "Too many frame durations provided (%ld > %d)", len, frames);
			for (int i = 0; i < len; i++){
				VALUE value = rb_ary_entry(arr, i);
				if (RB_FLOAT_TYPE_P(value) || FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
					path->setDuration(i,NUM2DBL(value));
				else
					throw Exception(Exception::TypeError, "Argument 4, index %d is %s, expected Float", i, rb_obj_classname(value));
			}
		}
	}
	
	RTYPEDDATA_DATA(self) = path;
	path->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathGetPath){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	std::string path = 0;
	GFX_GUARD_EXC(path = o->getPath(););
	
	return rb_str_new_cstr(path.c_str());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathSetPath){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	const char* path;
	rb_get_args(argc, argv, "z", &path RB_ARG_END);
	GFX_GUARD_EXC(o->setPath(path););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathGetFrames){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	int frames = 0;
	GFX_GUARD_EXC(frames = o->getFrameCount(););
	
	return rb_fix_new(frames);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathSetFrames){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	int frames;
	rb_get_args(argc, argv, "i", &frames RB_ARG_END);
	GFX_GUARD_EXC(o->setFrameCount(frames););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathGetDirections){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	int dir = 0;
	GFX_GUARD_EXC(dir = o->getDirections(););
	
	return rb_fix_new(dir);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathSetDirections){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	int dir;
	rb_get_args(argc, argv, "i", &dir RB_ARG_END);
	GFX_GUARD_EXC(o->setDirections(dir););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathGetDurations){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	if (NIL_P(o->durationRuby)){
		RaycastSpritePathDurations *dur = new RaycastSpritePathDurations();
		dur->path = o;
		dur->pathRuby = o->rubySelf;
		o->durationRuby = TypedData_Wrap_Struct(rb_cRaycastSpriteDurations, &RaycastSpriteDurationsType, dur);
	}
	
	return o->durationRuby;
}
RB_METHOD_GUARD_END

RB_METHOD(RaycastSpritePathToString){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	return rb_sprintf("#<%s path=%s, directions=%d, frames=%d>",rb_obj_classname(self), o->getPath(),o->getDirections(), o->getFrameCount());
}

RB_METHOD(RaycastSpritePathEquals){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	VALUE obj;
		
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	
	RaycastSpritePath* value = 0;
	
	if (NIL_P(obj))
		value = nullptr;
	else if (rb_typeddata_is_kind_of(obj, &RaycastSpriteType))
		value = getPrivateData<RaycastSpritePath>(obj);
	else
		return Qfalse;
	
	return rb_bool_new(areEquivalent(o,value));
}

// Save and load methods
RB_METHOD(RaycastSpritePathMarshalDump){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	return o->toMarshalArray();
}

RB_METHOD_GUARD(RaycastSpritePathMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastSpritePath *o = new RaycastSpritePath(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

static VALUE raycastSpriteDurationsAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastSpriteDurationsType, nullptr);
}

RB_METHOD_GUARD(RaycastSpritePathDurationsGet){
	RB_UNUSED_PARAM;
	RaycastSpritePathDurations *o = getPrivateData<RaycastSpritePathDurations>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	if (index < 0 || index >= o->path->getFrameCount())
		return Qnil;
	
	double value = 0;
	GFX_GUARD_EXC(value = o->path->getDuration(index););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathDurationsSet){
	RB_UNUSED_PARAM;
	RaycastSpritePathDurations *o = getPrivateData<RaycastSpritePathDurations>(self);
	
	int index;
	double dur;
	rb_get_args(argc, argv, "if", &index, &dur RB_ARG_END);
	if (index >= 0 && index < o->path->getFrameCount())
		GFX_GUARD_EXC(o->path->setDuration(index,dur););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD(RaycastSpritePathDurationsToArray){
	RB_UNUSED_PARAM;
	RaycastSpritePathDurations *o = getPrivateData<RaycastSpritePathDurations>(self);
	
	VALUE arr = rb_ary_new();
	for (int i = 0; i < o->path->getFrameCount(); i++){
		rb_ary_push(arr, rb_float_new(o->path->getDuration(i)));
	}
	
	return arr;
}

RB_METHOD(RaycastSpritePathDurationsToString){
	RB_UNUSED_PARAM;
	RaycastSpritePathDurations *o = getPrivateData<RaycastSpritePathDurations>(self);
	
	std::string str = "[";
	for (int i = 0; i < o->path->getFrameCount(); i++){
		if (i > 0)
			str+= ", ";
		str += formatString("%.6f", o->path->getDuration(i));
	}
	
	return rb_str_new_cstr((str+"]").c_str());
}

RB_METHOD(RaycastSpritePathDurationsSize){
	RB_UNUSED_PARAM;
	RaycastSpritePathDurations *o = getPrivateData<RaycastSpritePathDurations>(self);
	
	return rb_fix_new(o->path->getFrameCount());
}

void raycastSpriteBindingsInit(){
    // Register the RaycastSpritePath class and methods
	rb_cRaycastSprite = rb_define_class("RaycastSprite", rb_cObject);
	rb_define_alloc_func(rb_cRaycastSprite, raycastSpriteAllocate);
	
	rb_cRaycastSpriteDurations = rb_define_class("RaycastSpriteDurations", rb_cObject);
	rb_define_alloc_func(rb_cRaycastSpriteDurations, raycastSpriteDurationsAllocate);
	
	_rb_define_method(rb_cRaycastSprite,"initialize",RaycastSpritePathInitialize);
	_rb_define_method(rb_cRaycastSprite,"path",RaycastSpritePathGetPath);
	_rb_define_method(rb_cRaycastSprite,"path=",RaycastSpritePathSetPath);
	_rb_define_method(rb_cRaycastSprite,"frame_count",RaycastSpritePathGetFrames);
	_rb_define_method(rb_cRaycastSprite,"frame_count=",RaycastSpritePathSetFrames);
	_rb_define_method(rb_cRaycastSprite,"directions",RaycastSpritePathGetDirections);
	_rb_define_method(rb_cRaycastSprite,"directions=",RaycastSpritePathSetDirections);
	_rb_define_method(rb_cRaycastSprite,"durations",RaycastSpritePathGetDurations);
	_rb_define_method(rb_cRaycastSprite,"to_s",RaycastSpritePathToString);
	_rb_define_method(rb_cRaycastSprite,"inspect",RaycastSpritePathToString);
	_rb_define_method(rb_cRaycastSprite,"==",RaycastSpritePathEquals);

    // Save and load methods
	_rb_define_method(rb_cRaycastSprite,"marshal_dump",RaycastSpritePathMarshalDump);
	_rb_define_method(rb_cRaycastSprite,"marshal_load",RaycastSpritePathMarshalLoad);

    _rb_define_method(rb_cRaycastSpriteDurations,"[]",RaycastSpritePathDurationsGet);
	_rb_define_method(rb_cRaycastSpriteDurations,"[]=",RaycastSpritePathDurationsSet);
	_rb_define_method(rb_cRaycastSpriteDurations,"to_s",RaycastSpritePathDurationsToString);
	_rb_define_method(rb_cRaycastSpriteDurations,"inspect",RaycastSpritePathDurationsToString);
	_rb_define_method(rb_cRaycastSpriteDurations,"to_a",RaycastSpritePathDurationsToArray);
	_rb_define_method(rb_cRaycastSpriteDurations,"to_ary",RaycastSpritePathDurationsToArray);
	_rb_define_method(rb_cRaycastSpriteDurations,"size",RaycastSpritePathDurationsSize);
	_rb_define_method(rb_cRaycastSpriteDurations,"length",RaycastSpritePathDurationsSize);

}