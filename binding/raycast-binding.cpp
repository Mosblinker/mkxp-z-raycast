#include "binding-types.h"
#include "binding-util.h"
#include "raycast/raycastutils.h"
#include "raycast/raycastaudiostate.h"
#include "raycast/raycastobject.h"
#include "raycast/raycasthit.h"
#include "raycast/raycastleveldata.h"
#include "raycast/raycastentity.h"
#include "raycast/raycastplayer.h"
#include "raycast/raycast.h"
#include "disposable-binding.h"
#include "exception.h"
#include "sharedstate.h"
#include <cmath>
#include <string>
#include <unordered_map>

#if RAPI_FULL > 187
DEF_TYPE(RaycastSpritePath);
#else
DEF_ALLOCFUNC(RaycastSpritePath);
#endif

RB_METHOD(angleToRads){
	RB_UNUSED_PARAM;
	
	double value;
	
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	return rb_float_new(angleToRadians(value));
}

RB_METHOD(radsToAngle){
	RB_UNUSED_PARAM;
	
	double value;
	
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	return rb_float_new(radiansToAngle(value));
}

RB_METHOD_GUARD(raycastGetMissingTexture){
	RB_UNUSED_PARAM;
	
	int width, height;
	
	rb_get_args(argc, argv, "ii", &width, &height RB_ARG_END);
	
	Bitmap *bmp = 0;
	GFX_GUARD_EXC(bmp = getMissingTexture(width,height););
	
	return wrapObject(bmp, BitmapType);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(vectorRotate){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	double rad;
	
	rb_get_args(argc, argv, "of", &arr, &rad RB_ARG_END);
	
	Check_Type(arr, T_ARRAY);
	
	long len = RARRAY_LEN(arr);
	
	if (len != 2){
		throw Exception(Exception::ArgumentError, "Vector array must have only two elements");
	}
	
	double x = NUM2DBL(rb_ary_entry(arr, 0));
	double y = NUM2DBL(rb_ary_entry(arr, 1));
	
	rotateVector(x,y,rad);
	
	VALUE out = rb_ary_new_capa(2);
	rb_ary_push(out,rb_float_new(x));
	rb_ary_push(out,rb_float_new(y));
	
	return out;
}
RB_METHOD_GUARD_END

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

VALUE wrapRaycastAudio(RaycastAudioState* obj){
	if (!obj)
		return Qnil;
	if (!NIL_P(obj->rubySelf))
		return obj->rubySelf;
	else{
		rb_data_type_t type = RaycastAudioType;
		switch(obj->type()){
			case(0):
				type = RaycastAudioType;
				break;
			case(1):
				type = PositionalRaycastAudioType;
				break;
		}
		VALUE objRuby = wrapObject(obj, type);
		obj->rubySelf = objRuby;
		return objRuby;
	}
}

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
		bool isLooping = false;
		bool isGlobal = false;
		double refDist = 2.0;
		double maxDist = 20.0;
		double rolloff = 1.0;
		
		if (argc <= 5){
			VALUE globalOrRef = Qfalse;
			rb_get_args(argc, argv, "zf|fbo", &str, &volume, &pitch, &isLooping, &globalOrRef RB_ARG_END);
			
			if (globalOrRef == Qtrue || globalOrRef == Qfalse)
				isGlobal = globalOrRef == Qtrue;
			else if (RB_FLOAT_TYPE_P(globalOrRef) || FIXNUM_P(globalOrRef) || RB_TYPE_P(globalOrRef, T_BIGNUM))
				refDist = NUM2DBL(globalOrRef);
			else
				throw Exception(Exception::TypeError, "Argument 5 is %s, expected Float, True, or False", rb_obj_classname(globalOrRef));
		} else {
			rb_get_args(argc, argv, "zffbff|f", &str, &volume, &pitch, &isLooping, &refDist, &maxDist, &rolloff RB_ARG_END);
		}
		
		audio->filePath = str;
		audio->isLooping = isLooping;
		audio->isGlobal = isGlobal;
		audio->setVolume(volume);
		audio->setPitch(pitch);
		audio->refDist = refDist;
		audio->maxDist = maxDist;
		audio->rolloff = rolloff;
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
DEF_PROP(RaycastAudioState, bool, Looping, bool, rb_bool_new);
DEF_PROP(RaycastAudioState, bool, Global, bool, rb_bool_new);

RB_METHOD(RaycastAudioGetTimestamp){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	return rb_float_new(o->timestamp);
}

RB_METHOD(RaycastAudioRestart){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	o->restart();
	return *argv;
}

RB_METHOD(RaycastAudioStart){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	o->isPlaying = true;
	return *argv;
}

RB_METHOD(RaycastAudioStop){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	o->isPlaying = false;
	return *argv;
}

RB_METHOD_GUARD(RaycastAudioToString){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	return o->toRubyString();
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastAudioEquals){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	VALUE obj;
		
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	
	RaycastAudioState* value = 0;
	
	if (NIL_P(obj))
		value = nullptr;
	else
		value = getPrivateDataCheck<RaycastAudioState>(obj, RaycastAudioType);
	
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
		bool isLooping = false;
		bool isGlobal = false;
		double refDist = 2.0;
		double maxDist = 20.0;
		double rolloff = 1.0;
		
		if (argc <= 7){
			VALUE globalOrRef = Qfalse;
			rb_get_args(argc, argv, "ffzf|fbo", &x, &y, &str, &volume, &pitch, &isLooping, &globalOrRef RB_ARG_END);
			
			if (globalOrRef == Qtrue || globalOrRef == Qfalse)
				isGlobal = globalOrRef == Qtrue;
			else if (RB_FLOAT_TYPE_P(globalOrRef) || FIXNUM_P(globalOrRef) || RB_TYPE_P(globalOrRef, T_BIGNUM))
				refDist = NUM2DBL(globalOrRef);
			else
				throw Exception(Exception::TypeError, "Argument 5 is %s, expected Float, True, or False", rb_obj_classname(globalOrRef));
		} else {
			rb_get_args(argc, argv, "ffzffbff|f", &x, &y, &str, &volume, &pitch, &isLooping, &refDist, &maxDist, &rolloff RB_ARG_END);
		}
		
		audio->x = x;
		audio->y = y;
		audio->filePath = str;
		audio->isLooping = isLooping;
		audio->isGlobal = isGlobal;
		audio->setVolume(volume);
		audio->setPitch(pitch);
		audio->refDist = refDist;
		audio->maxDist = maxDist;
		audio->rolloff = rolloff;
	}
	
	RTYPEDDATA_DATA(self) = audio;
	audio->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

DEF_PROP(RaycastPositionalAudioState, double, X, float, rb_float_new);
DEF_PROP(RaycastPositionalAudioState, double, Y, float, rb_float_new);

// Define the structure for RaycastObject and child classes

// Add RaycastObject
static void raycastObjectMark(void *ptr){
	RaycastObject *o = static_cast<RaycastObject*>(ptr);
	if (o){
		if (!NIL_P(o->textureProxy))
			rb_gc_mark(o->textureProxy);
		if (!NIL_P(o->audioProxy))
			rb_gc_mark(o->audioProxy);
		if (!NIL_P(o->hslRuby))
			rb_gc_mark(o->hslRuby);
		for (int i = 0; i < o->getAudioCount(); i++){
			RaycastAudioState* audio = o->getAudio(i);
			if (audio && !NIL_P(audio->rubySelf))
				rb_gc_mark(audio->rubySelf);
		}
	}
}

static void raycastObjectFree(void *ptr){
	delete static_cast<RaycastObject*>(ptr);
}

const rb_data_type_t RaycastObjectType = {
	"RaycastObject",
	{
		raycastObjectMark,
		raycastObjectFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add a proxy for the Texture Map
struct RaycastObjectTextureMap{
	RaycastObject* obj;
	VALUE objRuby;
};

static void RaycastObjectTextureMapMark(void *ptr){
	RaycastObjectTextureMap *o = static_cast<RaycastObjectTextureMap*>(ptr);
	if (o && !NIL_P(o->objRuby)){
		rb_gc_mark(o->objRuby);
	}
}

static void RaycastObjectTextureMapFree(void *ptr){
	delete static_cast<RaycastObjectTextureMap*>(ptr);
}

const rb_data_type_t RaycastObjectTextureMapType = {
	"RaycastObjectTextureMap",
	{
		RaycastObjectTextureMapMark,
		RaycastObjectTextureMapFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add a proxy for the audio states
struct RaycastObjectAudioList{
	RaycastObject* obj;
	VALUE objRuby;
};

static void RaycastObjectAudioListMark(void *ptr){
	RaycastObjectAudioList *o = static_cast<RaycastObjectAudioList*>(ptr);
	if (o && !NIL_P(o->objRuby)){
		rb_gc_mark(o->objRuby);
	}
}

static void RaycastObjectAudioListFree(void *ptr){
	delete static_cast<RaycastObjectAudioList*>(ptr);
}

const rb_data_type_t RaycastObjectAudioListType = {
	"RaycastObjectAudioList",
	{
		RaycastObjectAudioListMark,
		RaycastObjectAudioListFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};


// Add RaycastEntity
static void raycastEntityFree(void *ptr){
	delete static_cast<RaycastEntity*>(ptr);
}

const rb_data_type_t RaycastEntityType = {
	"RaycastEntity",
	{
		raycastObjectMark,
		raycastEntityFree,
		nullptr
	},
	&RaycastObjectType,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastPlayer
static void raycastPlayerFree(void *ptr){
	delete static_cast<RaycastPlayer*>(ptr);
}

const rb_data_type_t RaycastPlayerType = {
	"RaycastPlayer",
	{
		raycastObjectMark,
		raycastPlayerFree,
		nullptr
	},
	&RaycastEntityType,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

VALUE wrapRaycastObject(RaycastObject* obj){
	if (!obj)
		return Qnil;
	if (!NIL_P(obj->rubySelf))
		return obj->rubySelf;
	else{
		rb_data_type_t type = RaycastObjectType;
		switch(obj->type()){
			case(0):
				type = RaycastObjectType;
				break;
			case(1):
				type = RaycastEntityType;
				break;
			case(2):
				type = RaycastPlayerType;
				break;
		}
		VALUE objRuby = wrapObject(obj, type);
		obj->rubySelf = objRuby;
		return objRuby;
	}
}

// Add RaycastObject methods
static VALUE raycastObjectAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastObjectType, nullptr);
}

static int addTexturesToObject(VALUE key, VALUE value, VALUE arg){
	RaycastObject *obj = reinterpret_cast<RaycastObject*>(arg);
	
	// Check the values provided
	Check_Type(key, T_STRING);
	int v;
	if (NIL_P(value))
		v = -1;
	else if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
		v = NUM2INT(value);
	else
		throw Exception(Exception::TypeError, "Hash values must by Integers or nil");
	
	std::string k = std::string(RSTRING_PTR(key), RSTRING_LEN(key));
	obj->putTexture(k,v);
	
	return ST_CONTINUE;
}

void raycastObjectInitTexturesAndAudio(RaycastObject* obj, int argTex, int argAudio, VALUE texHash = Qnil, VALUE audioArr = Qnil, const char* additionalTypes = ""){
	if (rb_typeddata_is_kind_of(texHash, &RaycastObjectTextureMapType)){
		RaycastObjectTextureMap* proxy = getPrivateData<RaycastObjectTextureMap>(texHash);
		obj->putAllTextures(proxy->obj->getTextures());
	} else if (RB_TYPE_P(texHash, T_HASH)){
		long len = RHASH_SIZE(texHash);
		if (len > 0){
			obj->reserveTextures(len);
			rb_hash_foreach(texHash,addTexturesToObject,reinterpret_cast<VALUE>(obj));
		}
	// An array of audio was provided in the texture position
	} else if (RB_TYPE_P(texHash, T_ARRAY) || rb_typeddata_is_kind_of(texHash, &RaycastObjectAudioListType)){
		// Two audio arrays were provided
		if (!NIL_P(audioArr))
			throw Exception(Exception::ArgumentError, "Two audio arrays provided, expected one");
		// Treat the texture hash as the audio array
		audioArr = texHash;
	} else if (!NIL_P(texHash)){
		throw Exception(Exception::TypeError, "Argument %d is %s, expected either %sHash, RaycastObjectTextureMap, Array, RaycastObjectAudioList, or nil", argTex, rb_obj_classname(texHash), additionalTypes);
	}
	if (rb_typeddata_is_kind_of(audioArr, &RaycastObjectAudioListType)){
		RaycastObjectAudioList* proxy = getPrivateData<RaycastObjectAudioList>(audioArr);
		obj->addAllAudio(proxy->obj->getAudioStates());
	} else if (RB_TYPE_P(audioArr, T_ARRAY)){
		Check_Type(audioArr, T_ARRAY);
		long len = RARRAY_LEN(audioArr);
		for (long i = 0; i < len; i++){
			VALUE temp = rb_ary_entry(audioArr, i);
			RaycastAudioState* audioState = 0;
			if (NIL_P(temp))
				audioState = nullptr;
			else if (rb_typeddata_is_kind_of(temp, &RaycastAudioType))
				audioState = getPrivateData<RaycastAudioState>(temp);
			else
				throw Exception(Exception::TypeError, "Argument %d, index %ld is %s, expected either RaycastAudio or nil", argAudio, i, rb_obj_classname(temp));
			obj->addAudio(audioState);
		}
	} else {
		throw Exception(Exception::TypeError, "Argument %d is %s, expected either Array, RaycastObjectAudioList, or nil", argAudio, rb_obj_classname(audioArr));
	}
}

RB_METHOD_GUARD(RaycastObjectInitialize){
	RaycastObject *obj = 0;
	
	if (argc == 0){
		obj = new RaycastObject();
	} else if (argc == 1){
		VALUE rayObj;
		RaycastObject *ogObj;
		
		rb_get_args(argc, argv, "o", &rayObj RB_ARG_END);
		
		ogObj = getPrivateDataCheck<RaycastObject>(rayObj, RaycastObjectType);
		obj = new RaycastObject(*ogObj);
	} else {
		double x, y;
		double dir = 0.0;
		double r = 0.0;
		int texture = -1;
		VALUE texHash = Qnil;
		VALUE audioArr = Qnil;
		
		rb_get_args(argc, argv, "ff|ffioo", &x, &y, &dir, &r, &texture, &texHash, &audioArr RB_ARG_END);
		
		obj = new RaycastObject(x,y,dir,r,texture);
		
		raycastObjectInitTexturesAndAudio(obj, 6, 7, texHash, audioArr);
	}
	
	RTYPEDDATA_DATA(self) = obj;
	obj->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

DEF_PROP(RaycastObject, double, X, float, rb_float_new);
DEF_PROP(RaycastObject, double, Y, float, rb_float_new);
DEF_PROP(RaycastObject, double, DirX, float, rb_float_new);
DEF_PROP(RaycastObject, double, DirY, float, rb_float_new);
DEF_PROP(RaycastObject, double, DirRad, float, rb_float_new);
DEF_PROP(RaycastObject, double, DirAngle, float, rb_float_new);
DEF_PROP(RaycastObject, bool, Active, bool, rb_bool_new);
DEF_PROP(RaycastObject, double, Radius, float, rb_float_new);
DEF_PROP(RaycastObject, bool, Inverted, bool, rb_bool_new);
DEF_PROP(RaycastObject, bool, Rotated, bool, rb_bool_new);
DEF_PROP(RaycastObject, bool, RedChannel, bool, rb_bool_new);
DEF_PROP(RaycastObject, bool, GreenChannel, bool, rb_bool_new);
DEF_PROP(RaycastObject, bool, BlueChannel, bool, rb_bool_new);
DEF_PROP(RaycastObject, double, Opacity, float, rb_float_new);
DEF_PROP(RaycastObject, double, ScaleX, float, rb_float_new);
DEF_PROP(RaycastObject, double, ScaleY, float, rb_float_new);
DEF_PROP(RaycastObject, double, Z, float, rb_float_new);
DEF_PROP(RaycastObject, bool, XorMode, bool, rb_bool_new);
DEF_PROP(RaycastObject, bool, Negated, bool, rb_bool_new);
DEF_PROP_I(RaycastObject, Frame);

RB_METHOD(RaycastObjectGetMapX){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	return rb_fix_new(o->getMapX());
}

RB_METHOD(RaycastObjectGetMapY){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	return rb_fix_new(o->getMapY());
}

RB_METHOD(RaycastObjectGetDir){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	VALUE out = rb_ary_new_capa(2);
	
	rb_ary_push(out,rb_float_new(o->getDirX()));
	rb_ary_push(out,rb_float_new(o->getDirY()));
	
	return out;
}

RB_METHOD_GUARD(RaycastObjectRotate){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	double r;
	
	rb_get_args(argc, argv, "f", &r RB_ARG_END);
	
	o->rotate(r);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectGetTexture){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	int texture = o->getTexture();
	
	if (texture < 0)
		return Qnil;
	return rb_fix_new(texture);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectSetTexture){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	VALUE texture;
	rb_get_args(argc, argv, "o", &texture RB_ARG_END);
	
	int t;
	if (NIL_P(texture))
		t = -1;
	else if (FIXNUM_P(texture) || RB_TYPE_P(texture, T_BIGNUM))
		t = NUM2INT(texture);
	else {
		std::string key = "";
		if (SYMBOL_P(texture)){
			const char* str = rb_id2name(SYM2ID(texture));
			if (str)
				key = str;
		} else if (RB_TYPE_P(texture, T_STRING))
			key = std::string(RSTRING_PTR(texture), RSTRING_LEN(texture));
		else
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Integer, Symbol, String, or nil", rb_obj_classname(texture));
		o->setTexture(key);
		return *argv;
	}
	o->setTexture(t);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectSetScale){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	double x;
	rb_get_args(argc, argv, "f", &x RB_ARG_END);
	
	o->setScale(x);
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD(RaycastObjectGetHSL){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	if (NIL_P(o->hslRuby)){
		o->hslRuby = wrapObject(&o->getHSL(), ShiftHSLType);
	}
	return o->hslRuby;
}

RB_METHOD_GUARD(RaycastObjectSetHSL){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	VALUE hslObj;
	rb_get_args(argc, argv, "o", &hslObj RB_ARG_END);
	
	ShiftHSL *hsl = getPrivateDataCheck<ShiftHSL>(hslObj, ShiftHSLType);
	o->setHSL(*hsl);
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectSetHSL2){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	double h, s, l;
	rb_get_args(argc, argv, "fff", &h, &s, &l RB_ARG_END);
	o->setHSL(h,s,l);
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectGetHorizFlipped){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	bool value = o->isHorizFlipped();
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectGetVertFlipped){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	bool value = o->isVertFlipped();
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectGetTextures){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	if (NIL_P(o->textureProxy)){
		RaycastObjectTextureMap *proxy = new RaycastObjectTextureMap();
		proxy->obj = o;
		proxy->objRuby = wrapRaycastObject(o);
		o->textureProxy = wrapObject(proxy, RaycastObjectTextureMapType);
	}
	return o->textureProxy;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectSetTextures){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	VALUE textures;
	rb_get_args(argc, argv, "o", &textures RB_ARG_END);
	
	if (RB_TYPE_P(textures, T_HASH)){
		o->removeAllTextures();
		long len = RHASH_SIZE(textures);
		if (len > 0){
			o->reserveTextures(len);
			rb_hash_foreach(textures,addTexturesToObject,reinterpret_cast<VALUE>(o));
		}
	} else if (rb_typeddata_is_kind_of(textures, &RaycastObjectTextureMapType)){
		RaycastObjectTextureMap *texProxy = getPrivateData<RaycastObjectTextureMap>(textures);
		if (o != texProxy->obj){
			o->removeAllTextures();
			o->putAllTextures(texProxy->obj->getTextures());
		}
	} else {
		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash or RaycastObject Textures", rb_obj_classname(textures));
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

std::string getSymbolOrStringKey(VALUE sym){
	if (SYMBOL_P(sym)){
		const char* str = rb_id2name(SYM2ID(sym));
		if (str)
			return str;
	} else if (RB_TYPE_P(sym, T_STRING)){
		return std::string(RSTRING_PTR(sym), RSTRING_LEN(sym));
	} else {
		throw Exception(Exception::TypeError, "Key argument is %s, expected either Symbol or String", rb_obj_classname(sym));
	}
	return "";
}

// Add the proxy methods for the textures
static VALUE RaycastObjectTextureMapAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastObjectTextureMapType, nullptr);
}

RB_METHOD_GUARD(RaycastObjectTextureMapGet){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	if (o->obj->containsTextureKey(key))
		return Qnil;
	int value = o->obj->getTexture(key);
	if (value < 0)
		return Qnil;
	return rb_fix_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapSet){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE sym;
	VALUE value;
	rb_get_args(argc, argv, "oo", &sym, &value RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	if (NIL_P(value))
		o->obj->putTexture(key, -1);
	else if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM)){
		int v = NUM2INT(value);
		if (v < 0)
			throw Exception(Exception::ArgumentError, "Value argument must be greater than or equal to zero (%d < 0)", v);
		o->obj->putTexture(key, v);
	} else
		throw Exception(Exception::TypeError, "Value argument is %s, expected either Integer or nil", rb_obj_classname(value));
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapAny){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	if (argc == 0){
		return rb_bool_new(!o->obj->isTexturesEmpty());
	} else {
		VALUE sym;
		rb_get_args(argc, argv, "o", &sym RB_ARG_END);
		return rb_bool_new(o->obj->containsTextureKey(getSymbolOrStringKey(sym)));
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapHasKey){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	return rb_bool_new(o->obj->containsTextureKey(getSymbolOrStringKey(sym)));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapHasValue){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	if (NIL_P(value))
		return rb_bool_new(o->obj->containsTexture(-1));
	else if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM)){
		int v = NUM2INT(value);
		if (v < 0)
			return Qfalse;
		return rb_bool_new(o->obj->containsTexture(value));
	} else
		return Qfalse;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapEmpty){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	return rb_bool_new(o->obj->isTexturesEmpty());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapClear){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	o->obj->removeAllTextures();
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapRemove){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	
	std::string key = getSymbolOrStringKey(sym);
	if (o->obj->containsTextureKey(key))
		return Qnil;
	int value = o->obj->removeTexture(key);
	return rb_fix_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapToHash){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE textures = rb_hash_new();
	for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
		VALUE key = rb_str_new_cstr(it->first.c_str());
		VALUE val = Qnil;
		if (it->second >= 0)
			val = rb_fix_new(it->second);
		rb_hash_aset(textures,key,val);
	}
	return textures;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapToString){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	std::string str = "{";
	for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
		if (it != o->obj->getTextures().begin())
			str += ", ";
		str += it->first + ": ";
		if (it->second < 0)
			str += "nil";
		else
			str += it->second;
	}
	str += "}";
	return rb_str_new_cstr(str.c_str());;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapKeys){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE arr = rb_ary_new();
	for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
		VALUE key = ID2SYM(rb_intern(it->first.c_str()));
		rb_ary_push(arr,key);
	}
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapValues){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE arr = rb_ary_new();
	for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
		if (it->second < 0)
			rb_ary_push(arr,Qnil);
		else
			rb_ary_push(arr,rb_fix_new(it->second));
	}
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapSize){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	return rb_fix_new(o->obj->getTextureCount());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapKey){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	bool nil = NIL_P(value);
	int v;
	if (!nil){
		if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM)){
			v = NUM2INT(value);
			if (v < 0)
				return Qnil;
		} else
			return Qnil;
	}
	
	for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
		if ((nil && it->second < 0) || (!nil && it->second == v)){
			return ID2SYM(rb_intern(it->first.c_str()));
		}
	}
	return Qnil;
}
RB_METHOD_GUARD_END

static int extractObjectTexturesValuesToMap(VALUE key, VALUE value, VALUE arg){
	std::unordered_map<std::string, int> *map = reinterpret_cast<std::unordered_map<std::string, int>*>(arg);
	
	// Check the values provided
	Check_Type(key, T_STRING);
	int v;
	if (NIL_P(value))
		v = -1;
	else if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
		v = NUM2INT(value);
	else
		throw Exception(Exception::TypeError, "Hash values must by Integers or nil");
	
	std::string k = std::string(RSTRING_PTR(key), RSTRING_LEN(key));
	if (map->count(k) != 0)
		map->at(k) = v;
	else
		map->emplace(k, v);
	
	return ST_CONTINUE;
}

RB_METHOD_GUARD(RaycastObjectTextureMapMerge){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE textures = Qnil;
	rb_get_args(argc, argv, "|o", &textures RB_ARG_END);
	
	std::unordered_map<std::string, int> *map = new std::unordered_map<std::string, int>();
	for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
		map->emplace(it->first, it->second);
	}
	
	if (RB_TYPE_P(textures, T_HASH)){
		rb_hash_foreach(textures,extractObjectTexturesValuesToMap,reinterpret_cast<VALUE>(map));
	} else if (rb_typeddata_is_kind_of(textures, &RaycastObjectTextureMapType)){
		RaycastObjectTextureMap *texProxy = getPrivateData<RaycastObjectTextureMap>(textures);
		for (auto it = texProxy->obj->getTextures().begin(); it != texProxy->obj->getTextures().end(); ++it){
			if (map->count(it->first) != 0)
				map->at(it->first) = it->second;
			else
				map->emplace(it->first, it->second);
		}
	} else if (!NIL_P(textures)){
		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash, RaycastObject Textures, or nil", rb_obj_classname(textures));
	}
	
	VALUE hash = rb_hash_new();
	for (auto it = map->begin(); it != map->end(); ++it){
		VALUE key = rb_str_new_cstr(it->first.c_str());
		VALUE val = Qnil;
		if (it->second >= 0)
			val = rb_fix_new(it->second);
		rb_hash_aset(textures,key,val);
	}
	
	return hash;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectTextureMapPutAll){
	RB_UNUSED_PARAM;
	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
	
	VALUE textures;
	rb_get_args(argc, argv, "o", &textures RB_ARG_END);
	
	std::unordered_map<std::string, int> *map = new std::unordered_map<std::string, int>();
	
	if (RB_TYPE_P(textures, T_HASH)){
		rb_hash_foreach(textures,extractObjectTexturesValuesToMap,reinterpret_cast<VALUE>(map));
	} else if (rb_typeddata_is_kind_of(textures, &RaycastObjectTextureMapType)){
		RaycastObjectTextureMap *texProxy = getPrivateData<RaycastObjectTextureMap>(textures);
		if (o->obj != texProxy->obj){
			for (auto it = texProxy->obj->getTextures().begin(); it != texProxy->obj->getTextures().end(); ++it){
				map->emplace(it->first, it->second);
			}
		}
	} else {
		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash or RaycastObject Textures", rb_obj_classname(textures));
	}
	
	o->obj->putAllTextures(*map);
	
	return *argv;
}
RB_METHOD_GUARD_END

//RB_METHOD_GUARD(RaycastObjectTextureMapEquals){
//	RB_UNUSED_PARAM;
//	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
//	
//	VALUE textures;
//	rb_get_args(argc, argv, "o", &textures RB_ARG_END);
//	
//	if (RB_TYPE_P(textures, T_HASH)){
//		o->removeAllTextures();
//		long len = RHASH_SIZE(textures);
//		if (len > 0){
//			o->reserveTextures(len);
//			rb_hash_foreach(textures,addTexturesToObject,reinterpret_cast<VALUE>(o));
//		}
//	} else if (rb_typeddata_is_kind_of(textures, &RaycastObjectTextureMapType)){
//		RaycastObjectTextureMap *texProxy = getPrivateData<RaycastObjectTextureMap>(textures);
//		if (o != texProxy->obj){
//			o->removeAllTextures();
//			o->addAllTextures(texProxy->obj->getTextures());
//		}
//	} else {
//		throw Exception(Exception::ArgumentError, "Argument 1 is %s, expected either Hash or RaycastObject Textures", rb_obj_classname(textures));
//	}
//	
//	return argv;
//}
//RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectGetAudio){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	if (NIL_P(o->audioProxy)){
		RaycastObjectAudioList *proxy = new RaycastObjectAudioList();
		proxy->obj = o;
		proxy->objRuby = wrapRaycastObject(o);
		o->audioProxy = wrapObject(proxy, RaycastObjectAudioListType);
	}
	return o->audioProxy;
}
RB_METHOD_GUARD_END

// Add the proxy methods for the audio list
static VALUE RaycastObjectAudioListAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastObjectAudioListType, nullptr);
}

RB_METHOD_GUARD(RaycastObjectAudioListGet){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	if (index < 0 || index >= o->obj->getAudioSize())
		return Qnil;
	RaycastAudioState *audio = o->obj->getAudio(index);
	return wrapRaycastAudio(audio);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListFirst){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	if (o->obj->isAudioEmpty())
		return Qnil;
	return wrapRaycastAudio(o->obj->getAudio(0));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListLast){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	if (o->obj->isAudioEmpty())
		return Qnil;
	return wrapRaycastAudio(o->obj->getAudio(o->obj->getAudioCount()-1));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListSet){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index;
	VALUE value;
	rb_get_args(argc, argv, "io", &index, &value RB_ARG_END);
	
	while (index >= o->obj->getAudioSize()){
		o->obj->addAudio(nullptr);
	}
	if (index < 0)
		index = o->obj->getAudioSize()-1+index;
	
	if (NIL_P(value))
		o->obj->setAudio(index, nullptr);
	else{
		RaycastAudioState *audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
		o->obj->setAudio(index, audio);
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListAny){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	if (argc == 0){
		return rb_bool_new(!o->obj->isAudioEmpty());
	} else {
		VALUE value;
		rb_get_args(argc, argv, "o", &value RB_ARG_END);
		
		RaycastAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
		return rb_bool_new(o->obj->containsAudio(audio));
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListIndexOf){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	RaycastAudioState *audio = 0;
	if (NIL_P(value))
		audio = nullptr;
	else
		audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
	
	int index = o->obj->indexOfAudio(audio);
	if (index < 0)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListLastIndexOf){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	RaycastAudioState *audio = 0;
	if (NIL_P(value))
		audio = nullptr;
	else
		audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
		
	int index = o->obj->lastIndexOfAudio(audio);
	if (index < 0)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListEmpty){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	return rb_bool_new(o->obj->isAudioEmpty());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListClear){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	o->obj->removeAllAudio();
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListRemoveAt){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	if (index < 0 || index >= o->obj->getAudioSize())
		return Qnil;
	RaycastAudioState *audio = o->obj->removeAudio(index);
	return wrapRaycastAudio(audio);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListRemove){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	int index;
	if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM)){
		index = NUM2INT(value);
	} else if (NIL_P(value)){
		index = o->obj->indexOfAudio(nullptr);
	} else if (rb_typeddata_is_kind_of(value, &RaycastAudioType)){
		RaycastAudioState *audio = getPrivateData<RaycastAudioState>(value);
		index = o->obj->indexOfAudio(audio);
	} else {
		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Integer, RaycastAudio, or nil", rb_obj_classname(value));
	}
	
	if (index < 0 || index >= o->obj->getAudioSize())
		return Qnil;
	RaycastAudioState *audio = o->obj->removeAudio(index);
	return wrapRaycastAudio(audio);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListDelete){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	RaycastAudioState *remove;
	if (NIL_P(value))
		remove = nullptr;
	else
		remove = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
	
	RaycastAudioState *audio = nullptr;
	int index = o->obj->indexOfAudio(remove);
	while (index >= 0){
		audio = o->obj->removeAudio(index);
		index = o->obj->indexOfAudio(remove);
	}
	
	return wrapRaycastAudio(audio);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListPop){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	if (o->obj->isAudioEmpty())
		return Qnil;
	RaycastAudioState *audio = o->obj->removeAudio(o->obj->getAudioCount()-1);
	return wrapRaycastAudio(audio);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListInsert){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index;
	VALUE obj;
	rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
	
	while (index > o->obj->getAudioSize()){
		o->obj->addAudio(nullptr);
	}
	if (index < 0)
		index = o->obj->getAudioSize()+index;
	
	RaycastAudioState *audio;
	if (NIL_P(obj))
		audio = nullptr;
	else
		audio = getPrivateDataCheck<RaycastAudioState>(obj, RaycastAudioType);
	
	o->obj->addAudio(index, audio)
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListAppend){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	VALUE obj;
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	
	RaycastAudioState *audio;
	if (NIL_P(obj))
		audio = nullptr;
	else
		audio = getPrivateDataCheck<RaycastAudioState>(obj, RaycastAudioType);
	
	o->obj->addAudio(rayObj);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListAdd){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index = o->obj->getAudioCount();
	VALUE obj;
	
	if (argc == 1)
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	else
		rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
	
	while (index > o->obj->getAudioSize()){
		o->obj->addAudio(nullptr);
	}
	if (index < 0)
		index = o->obj->getAudioSize()+index;
	
	RaycastAudioState *audio;
	if (NIL_P(obj))
		audio = nullptr;
	else
		audio = getPrivateDataCheck<RaycastAudioState>(obj, RaycastAudioType);
	o->obj->addAudio(index,rayObj);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListToArray){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	VALUE arr = rb_ary_new();
	for (int i = 0; i < o->obj->getAudioCount(); i++){
		rb_ary_push(arr, wrapRaycastAudio(o->obj->getAudio(i)));
	}
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListToString){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	std::string str = "[";
	for (int i = 0; i < o->obj->getAudioCount(); i++){
		if (i != 0)
			str += ", ";
		str += getRaycastAudioStateString(o->obj->getAudio(i));
	}
	str += "]";
	return rb_str_new_cstr(str.c_str());;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListSize){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	return rb_fix_new(o->obj->getAudioCount());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListAddAll){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index = o->obj->getAudioCount();
	VALUE arr;
	if (argc == 2){
		rb_get_args(argc, argv, "io", &index, &arr RB_ARG_END);
	} else {
		rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	}
	
	while (index > o->obj->getAudioSize()){
		o->obj->addAudio(nullptr);
	}
	if (index < 0)
		index = o->obj->getAudioSize()+index;
	
	Check_Type(arr, T_ARRAY);
	
	long len = RARRAY_LEN(arr);
	
	o->obj->reserveAudio(o->obj->getAudioCount()+len);
	for (long i = 0; i < len; i++, index++){
		RaycastAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
		o->obj->addAudio(index, audio);
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

//RB_METHOD_GUARD(RaycastObjectAudioListEquals){
//	RB_UNUSED_PARAM;
//	RaycastObjectTextureMap *o = getPrivateData<RaycastObjectTextureMap>(self);
//	
//	VALUE textures;
//	rb_get_args(argc, argv, "o", &textures RB_ARG_END);
//	
//	if (RB_TYPE_P(textures, T_HASH)){
//		o->removeAllTextures();
//		long len = RHASH_SIZE(textures);
//		if (len > 0){
//			o->reserveTextures(len);
//			rb_hash_foreach(textures,addTexturesToObject,reinterpret_cast<VALUE>(o));
//		}
//	} else if (rb_typeddata_is_kind_of(textures, &RaycastObjectTextureMapType)){
//		RaycastObjectTextureMap *texProxy = getPrivateData<RaycastObjectTextureMap>(textures);
//		if (o != texProxy->obj){
//			o->removeAllTextures();
//			o->addAllTextures(texProxy->obj->getTextures());
//		}
//	} else {
//		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash or RaycastObject Textures", rb_obj_classname(textures));
//	}
//	
//	return argv;
//}
//RB_METHOD_GUARD_END



// Add RaycastEntity methods
static VALUE raycastEntityAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastEntityType, nullptr);
}

RB_METHOD_GUARD(RaycastEntityInitialize){
	RaycastEntity *e = 0;
	
	VALUE texHash = Qnil;
	VALUE audioArr = Qnil;
	if (argc == 0){
		e = new RaycastEntity();
	} else if (argc == 1){
		VALUE rayObj;
		RaycastEntity *obj;
		
		rb_get_args(argc, argv, "o", &rayObj RB_ARG_END);
		
		obj = getPrivateDataCheck<RaycastEntity>(rayObj, RaycastEntityType);
		e = new RaycastEntity(*obj);
	} else if (argc == 11){
		double x, y, dir, r, move, turn, reach, sprint;
		int texture;
		
		rb_get_args(argc, argv, "ffffiffffoo", &x, &y, &dir, &r, &texture, &move, &turn, &reach, &sprint, &texHash, &audioArr RB_ARG_END);
		
		e = new RaycastEntity(x,y,dir,r,texture,move,turn,reach,sprint);
		raycastObjectInitTexturesAndAudio(e, 10, 11, texHash, audioArr);
	} else {
		double x, y;
		double dir = 0.0;
		double r = 0.0;
		double move = 0.0;
		double turn = 0.0;
		double reach = 0.0;
		int texture = -1;
		rb_get_args(argc, argv, "ff|ffifffoo", &x, &y, &dir, &r, &texture, &move, &turn, &reach, &texHash, &audioArr RB_ARG_END);
		
		if (RB_FLOAT_TYPE_P(texHash) || FIXNUM_P(texHash) || RB_TYPE_P(texHash, T_BIGNUM)){
			e = new RaycastEntity(x,y,dir,r,texture,move,turn,reach,NUM2DBL(hash));
			raycastObjectInitTexturesAndAudio(e, 10, 11, audioArr, Qnil);
		else {
			e = new RaycastEntity(x,y,dir,r,texture,move,turn,reach);
			raycastObjectInitTexturesAndAudio(e, 9, 10, texHash, audioArr, "Double, ");
		}
	}
	
	RTYPEDDATA_DATA(self) = e;
	e->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

DEF_PROP(RaycastEntity, double, MoveSpeed, float, rb_float_new);
DEF_PROP(RaycastEntity, double, TurnSpeed, float, rb_float_new);
DEF_PROP(RaycastEntity, double, Reach, float, rb_float_new);

RB_METHOD(RaycastEntityIsSprintSpeedSet){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	return rb_bool_new(o->isSprintSpeedSet());
}

RB_METHOD(RaycastEntityGetSprintSpeed){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	return rb_float_new(o->getSprintSpeed());
}

RB_METHOD_GUARD(RaycastEntitySetSprintSpeed){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE speed;
	
	rb_get_args(argc, argv, "o", &speed RB_ARG_END);
	
	if (NIL_P(speed))
		o->clearSprintSpeed();
	else
		o->setSprintSpeed(NUM2DBL(speed));
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastEntityTurn){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	double r, delta;
	double analog = 1.0;
	
	rb_get_args(argc, argv, "ff|f", &r, &delta, &analog RB_ARG_END);
	
	o->turn(r,delta,analog);
	
	return *argv;
}
RB_METHOD_GUARD_END

// Add RaycastPlayer methods
static VALUE raycastPlayerAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastPlayerType, nullptr);
}

RB_METHOD_GUARD(RaycastPlayerInitialize){
	RaycastPlayer *e = 0;
	
	if (argc == 0){
		e = new RaycastPlayer();
	} else if (argc == 1){
		VALUE rayObj;
		RaycastPlayer *obj;
		
		rb_get_args(argc, argv, "o", &rayObj RB_ARG_END);
		
		obj = getPrivateDataCheck<RaycastPlayer>(rayObj, RaycastPlayerType);
		e = new RaycastPlayer(*obj);
	} else if (argc == 1){
		double fov;
		rb_get_args(argc, argv, "f", &fov RB_ARG_END);
		e = new RaycastPlayer(fov);
	} else if (argc == 2){
		double x;
		VALUE y;
		rb_get_args(argc, argv, "fo", &x, &y RB_ARG_END);
		
		if (y == Qtrue || y == Qfalse)
			e = new RaycastPlayer(x,y == Qtrue);
		else
			e = new RaycastPlayer(x,NUM2DBL(y));
	} else {
		double x, y, fov;
		bool angle = false;
		rb_get_args(argc, argv, "fff|b", &x, &y, &fov, &angle RB_ARG_END);
		
		e = new RaycastPlayer(x,y,fov,angle);
	}
	
	RTYPEDDATA_DATA(self) = e;
	e->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

DEF_PROP(RaycastPlayer, double, PlaneX, float, rb_float_new);
DEF_PROP(RaycastPlayer, double, PlaneY, float, rb_float_new);

RB_METHOD(RaycastPlayerGetPlane){
	RB_UNUSED_PARAM;
	RaycastPlayer *o = getPrivateData<RaycastPlayer>(self);
	VALUE out = rb_ary_new_capa(2);
	
	rb_ary_push(out,rb_float_new(o->getPlaneX()));
	rb_ary_push(out,rb_float_new(o->getPlaneY()));
	
	return out;
}

// Add RaycastHit class
static void raycastHitMark(void *ptr){
	RaycastHit *hit = static_cast<RaycastHit*>(ptr);
	if (hit && hit->isObjectHit() && !NIL_P(hit->objRuby))
		rb_gc_mark(hit->objRuby);
}

static void raycastHitFree(void *ptr){
	delete static_cast<RaycastHit*>(ptr);
}

const rb_data_type_t RaycastHitType = {
	"RaycastHit",
	{
		raycastHitMark,
		raycastHitFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastHitAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastHitType, nullptr);
}

RB_METHOD_GUARD(RaycastHitInitialize){
	RaycastHit *hit = 0;
	
	if (argc == 6){
		double x, y, dirX, dirY, d;
		VALUE rayObj;
		rb_get_args(argc, argv, "fffffo", &x, &y, &dirX, &dirY, &rayObj RB_ARG_END);
		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(rayObj, RaycastObjectType);
		obj->rubySelf = rayObj;
		hit = new RaycastHit(x,y,dirX,dirY,d);
		hit->setObjectHit(obj);
	} else {
		double x, y, dirX, dirY, d;
		int mapX,mapY;
		int side = 0;
		rb_get_args(argc, argv, "fffffii|i", &x, &y, &dirX, &dirY, &mapX, &mapY, &side RB_ARG_END);
		hit = new RaycastHit(x,y,dirX,dirY,d);
		hit->setWallHit(mapX,mapY,side);
	}
	
	RTYPEDDATA_DATA(self) = hit;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD(RaycastHitStartX){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->startX);
}

RB_METHOD(RaycastHitStartY){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->startY);
}

RB_METHOD(RaycastHitDirX){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->dirX);
}

RB_METHOD(RaycastHitDirY){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->dirY);
}

RB_METHOD(RaycastHitDirRad){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->getDirRad());
}

RB_METHOD(RaycastHitDirAngle){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->getDirAngle());
}

RB_METHOD(RaycastHitDistance){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_float_new(o->distance);
}

RB_METHOD(RaycastHitMapX){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_fix_new(o->mapX);
}

RB_METHOD(RaycastHitMapY){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_fix_new(o->mapY);
}

RB_METHOD(RaycastHitSide){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_fix_new(o->side);
}

RB_METHOD(RaycastHitIsWallHit){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_bool_new(o->isWallHit());
}

RB_METHOD(RaycastHitIsObjectHit){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	return rb_bool_new(o->isObjectHit());
}

RB_METHOD(RaycastHitGetObject){
	RB_UNUSED_PARAM;
	RaycastHit *o = getPrivateData<RaycastHit>(self);
	if (o->isObjectHit())
		return wrapRaycastObject(o->obj);
	return Qnil;
}

// Add RaycastLevelData class
static void raycastLevelDataMark(void *ptr){
	RaycastLevelData *data = static_cast<RaycastLevelData*>(ptr);
	if (data){
		for (auto i = data->getRubyLayers()->begin(); i != data->getRubyLayers()->end(); ++i){
			if (!NIL_P(i->second))
				rb_gc_mark(i->second);
		}
		rb_gc_mark(data->objArrRuby);
		for (int i = 0; i < data->getObjectCount(); i++){
			if (data->getObject(i) && data->getObject(i)->rubySelf)
				rb_gc_mark(data->getObject(i)->rubySelf);
		}
	}
}

static void raycastLevelDataFree(void *ptr){
	delete static_cast<RaycastLevelData*>(ptr);
}

const rb_data_type_t RaycastLevelDataType = {
	"RaycastLevelData",
	{
		raycastLevelDataMark,
		raycastLevelDataFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastLevelDataAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelDataType, nullptr);
}

// RaycastLevelData layer proxy
struct RaycastLevelDataLayer{
	RaycastLevelData *level;
	RaycastLevelDataLayerTypeEnum type;
	VALUE levelRuby;
	
	VALUE getHSL(int x, int y){
		VALUE arr = rb_ary_new();
		rb_ary_push(arr, rb_float_new(level->getHue(x,y)));
		rb_ary_push(arr, rb_float_new(level->getSaturation(x,y)));
		rb_ary_push(arr, rb_float_new(level->getLightness(x,y)));
		return arr;
	}
	
	void setHSL(int x, int y, VALUE arr){
		Check_Type(arr, T_ARRAY);
	
		long len = RARRAY_LEN(arr);
		
		if (len != 3){
			throw Exception(Exception::ArgumentError, "HSL array must have only three elements");
		}
		double h = NUM2DBL(rb_ary_entry(arr, 0));
		double s = NUM2DBL(rb_ary_entry(arr, 1));
		double l = NUM2DBL(rb_ary_entry(arr, 2));
		
		level->setHSL(x,y,h,s,l);
	}
	
	VALUE get(int x, int y){
		switch(type){
			case 0:
				return rb_fix_new(level->getCollision(x,y));
			case 1:
				return rb_bool_new(level->getHorizFlipped(x,y));
			case 2:
				return rb_bool_new(level->getVertFlipped(x,y));
			case 3:
				return rb_bool_new(level->getInverted(x,y));
			case 4:
				return rb_bool_new(level->getRotated(x,y));
			case 5:
				return rb_float_new(level->getHue(x,y));
			case 6:
				return rb_float_new(level->getSaturation(x,y));
			case 7:
				return rb_float_new(level->getLightness(x,y));
			case 8:
				return getHSL(x,y);
			case 9:
				return rb_bool_new(level->getRedChannel(x,y));
			case 10:
				return rb_bool_new(level->getGreenChannel(x,y));
			case 11:
				return rb_bool_new(level->getBlueChannel(x,y));
			default:
				return level->get(x,y);
		}
	}
	
	void set(int x, int y, VALUE value){
		int vInt = 0;
		double vDouble = 0;
		bool vBool = false;
		if ((type > 0 && type < 5) || (type >= 9 && type < 12)){
			if (value == Qtrue || value == Qfalse)
				vBool = value == Qtrue;
			else
				throw Exception(Exception::TypeError, "Argument 1 is %s, expected either true or false", rb_obj_classname(value));
		}
		else if (type >= 5 && type < 8){
			if (RB_FLOAT_TYPE_P(value) || FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
				vDouble = NUM2DBL(value);
			else
				throw Exception(Exception::TypeError, "Argument 1 is %s, expected Float", rb_obj_classname(value));
		} else if (type == 8){
			setHSL(x,y,value);
			return;
		} else {
			if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
				vInt = NUM2INT(value);
			else
				throw Exception(Exception::TypeError, "Argument 1 is %s, expected Integer", rb_obj_classname(value));
		}
		switch(type){
			case 0:
				level->setCollision(x,y,vInt);
				break;
			case 1:
				level->setHorizFlipped(x,y,vBool);
				break;
			case 2:
				level->setVertFlipped(x,y,vBool);
				break;
			case 3:
				level->setInverted(x,y,vBool);
				break;
			case 4:
				level->setRotated(x,y,vBool);
				break;
			case 5:
				level->setHue(x,y,vDouble);
				break;
			case 6:
				level->setSaturation(x,y,vDouble);
				break;
			case 7:
				level->setLightness(x,y,vDouble);
				break;
			case 9:
				level->setRedChannel(x,y,vBool);
				break;
			case 10:
				level->setGreenChannel(x,y,vBool);
				break;
			case 11:
				level->setBlueChannel(x,y,vBool);
				break;
			default:
				level->set(x,y,vInt);
		}
	}
};

static void raycastLevelDataLayerMark(void *ptr){
	RaycastLevelDataLayer *layer = static_cast<RaycastLevelDataLayer*>(ptr);
	if (layer && !NIL_P(layer->levelRuby))
		rb_gc_mark(layer->levelRuby);
}

static void raycastLevelDataLayerFree(void *ptr){
	delete static_cast<RaycastLevelDataLayer*>(ptr);
}

const rb_data_type_t RaycastLevelDataLayerType = {
	"RaycastLevelDataLayer",
	{
		raycastLevelDataLayerMark,
		raycastLevelDataLayerFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastLevelDataLayerAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelDataLayerType, nullptr);
}

RB_METHOD_GUARD(raycastLevelDataLayerGet){
	RB_UNUSED_PARAM;
	RaycastLevelDataLayer *layer = getPrivateData<RaycastLevelDataLayer>(self);
	
	int x, y;
	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
	
	return layer->get(x,y);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataLayerSet){
	RB_UNUSED_PARAM;
	RaycastLevelDataLayer *layer = getPrivateData<RaycastLevelDataLayer>(self);
	
	int x, y;
	VALUE value;
	
	rb_get_args(argc, argv, "iio", &x, &y, &value RB_ARG_END);
	
	layer->set(x,y,value);
	
	return *argv;
}
RB_METHOD_GUARD_END

// Add proxy class for objects in level data
struct RaycastLevelDataObjects{
	RaycastLevelData *level;
	VALUE levelRuby;
};

static void raycastLevelDataObjectsMark(void *ptr){
	RaycastLevelDataObjects *o = static_cast<RaycastLevelDataObjects*>(ptr);
	if (o && !NIL_P(o->levelRuby)){
		rb_gc_mark(o->levelRuby);
	}
}

static void raycastLevelDataObjectsFree(void *ptr){
	delete static_cast<RaycastLevelDataObjects*>(ptr);
}

const rb_data_type_t RaycastLevelDataObjectsType = {
	"RaycastLevelDataObjects",
	{
		raycastLevelDataObjectsMark,
		raycastLevelDataObjectsFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastLevelDataObjectsAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelDataObjectsType, nullptr);
}

RB_METHOD_GUARD(RaycastLevelDataObjectsGet){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	return wrapRaycastObject(o->level->getObject(index));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsSet){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	int index;
	VALUE obj;
	rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
	RaycastObject *rayObj = getPrivateDataCheck<RaycastObject>(obj, RaycastObjectType);
	
	o->level->setObject(index,rayObj);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsInsert){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	int index;
	VALUE obj;
	rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
	RaycastObject *rayObj = getPrivateDataCheck<RaycastObject>(obj, RaycastObjectType);
	
	o->level->addObject(index, rayObj);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsAppend){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	VALUE obj;
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	RaycastObject *rayObj = getPrivateDataCheck<RaycastObject>(obj, RaycastObjectType);
	
	o->level->addObject(rayObj);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsAdd){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	if (argc == 1){
		VALUE obj;
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
		RaycastObject *rayObj = getPrivateDataCheck<RaycastObject>(obj, RaycastObjectType);
		o->level->addObject(rayObj);
	} else {
		int index;
		VALUE obj;
		rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
		RaycastObject *rayObj = getPrivateDataCheck<RaycastObject>(obj, RaycastObjectType);
		o->level->addObject(index,rayObj);
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsRemove){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	o->level->removeObject(index);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsClear){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	o->level->removeAllObjects();
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsSize){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	return rb_fix_new(o->level->getObjectCount());
}
RB_METHOD_GUARD_END

// Add RaycastLevelData methods
RB_METHOD_GUARD(raycastLevelDataInitialize){
	RaycastLevelData *data = 0;
	
	int width, height;
	VALUE arr;
	VALUE color1 = Qnil;
	VALUE color2 = Qnil;
//	VALUE floorArr = Qnil;
//	VALUE ceilingArr = Qnil;
	VALUE collisionArr = Qnil;
	
	rb_get_args(argc, argv, "iio|ooo", &width, &height, &arr, &color1, &color2, &collisionArr RB_ARG_END);
	
	Check_Type(arr, T_ARRAY);
	
	long rows = RARRAY_LEN(arr);
	
	Color *floor = 0;
	Color *ceil = 0;
	
	if (NIL_P(color1))
		floor = new Color(0,0,0);
	else if (FIXNUM_P(color1) || RB_TYPE_P(color1, T_BIGNUM)){
		int i = NUM2INT(color1);
		floor = new Color((i >> 16) & 0xFF,(i >> 8) & 0xFF, i & 0xFF);
	} else {
		floor = getPrivateDataCheck<Color>(color1, ColorType);
	}
	
	if (NIL_P(color2))
		ceil = new Color(0,0,0,255.0);
	else if (FIXNUM_P(color2) || RB_TYPE_P(color2, T_BIGNUM)){
		int i = NUM2INT(color2);
		ceil = new Color((i >> 16) & 0xFF,(i >> 8) & 0xFF, i & 0xFF);
	} else {
		ceil = getPrivateDataCheck<Color>(color2, ColorType);
	}
	
	data = new RaycastLevelData(width,height,*floor,*ceil);
	
	for (long y = 0; y < rows && y < height; y++){
		VALUE row = rb_ary_entry(arr, y);
		Check_Type(row, T_ARRAY);
		
		long columns = RARRAY_LEN(row);
		
		for (long x = 0; x < columns && x < width; x++){
			VALUE cell = rb_ary_entry(row, x);
			int value = 0;
			if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
				value = NUM2INT(cell);
			else
				throw Exception(Exception::TypeError, "Map value at [%ld][%ld] must be an Integer", x, y);
			data->set(x,y,value);
			if (value != 0)
				data->setCollision(x,y,1);
		}
	}
	
//	if (!NIL_P(floorArr)){
//		Check_Type(floorArr, T_ARRAY);
//		
//		long rows1 = RARRAY_LEN(floorArr);
//		for (long y = 0; y < rows1 && y < height; y++){
//			VALUE row = rb_ary_entry(floorArr, y);
//			Check_Type(row, T_ARRAY);
//			
//			long columns = RARRAY_LEN(row);
//			
//			for (long x = 0; x < columns && x < width; x++){
//				VALUE cell = rb_ary_entry(row, x);
//				int value = 0;
//				if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
//					value = NUM2INT(cell);
//				else
//					throw Exception(Exception::TypeError, "Floor value at [%ld][%ld] must be an Integer", x, y);
//				data->setFloor(x,y,value);
//			}
//		}
//	}
//	
//	if (!NIL_P(ceilingArr)){
//		Check_Type(ceilingArr, T_ARRAY);
//		
//		long rows1 = RARRAY_LEN(ceilingArr);
//		for (long y = 0; y < rows1 && y < height; y++){
//			VALUE row = rb_ary_entry(ceilingArr, y);
//			Check_Type(row, T_ARRAY);
//			
//			long columns = RARRAY_LEN(row);
//			
//			for (long x = 0; x < columns && x < width; x++){
//				VALUE cell = rb_ary_entry(row, x);
//				int value = 0;
//				if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
//					value = NUM2INT(cell);
//				else
//					throw Exception(Exception::TypeError, "Ceiling value at [%ld][%ld] must be an Integer", x, y);
//				data->setCeiling(x,y,value);
//			}
//		}
//	}
	
	if (!NIL_P(collisionArr)){
		Check_Type(collisionArr, T_ARRAY);
		
		long rows1 = RARRAY_LEN(collisionArr);
		for (long y = 0; y < rows1 && y < height; y++){
			VALUE row = rb_ary_entry(collisionArr, y);
			Check_Type(row, T_ARRAY);
			
			long columns = RARRAY_LEN(row);
			
			for (long x = 0; x < columns && x < width; x++){
				VALUE cell = rb_ary_entry(row, x);
				int value = 0;
				if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
					value = NUM2INT(cell);
				else
					throw Exception(Exception::TypeError, "Collision value at [%ld][%ld] must be an Integer", x, y);
				data->setCollision(x,y,value);
			}
		}
	}
	
	RTYPEDDATA_DATA(self) = data;
	data->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD(raycastLevelDataWidth){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	return rb_fix_new(o->width());
}

RB_METHOD(raycastLevelDataHeight){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	return rb_fix_new(o->height());
}

RB_METHOD(raycastLevelDataSize){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	return rb_fix_new(o->size());
}

RB_METHOD(raycastLevelDataGetFloorColor){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	Color *color = new Color(o->getFloorColor());
	return wrapObject(color,ColorType);
}

RB_METHOD_GUARD(raycastLevelDataSetFloorColor){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	VALUE color;
	
	rb_get_args(argc, argv, "o", &color RB_ARG_END);
	
	Color *c = getPrivateDataCheck<Color>(color, ColorType);
	o->setFloorColor(*c);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetFloorColorInt){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	if (argc == 3){
		int r,g,b;
		rb_get_args(argc, argv, "iii", &r, &g, &b RB_ARG_END);
		
		if (r < 0 || r > 255)
			throw Exception(Exception::ArgumentError, "Red is out of range 0..255");
		if (g < 0 || g > 255)
			throw Exception(Exception::ArgumentError, "Green is out of range 0..255");
		if (b < 0 || b > 255)
			throw Exception(Exception::ArgumentError, "Blue is out of range 0..255");
		o->setFloorColor(r,g,b);
	} else {
		VALUE color;
		rb_get_args(argc, argv, "o", &color RB_ARG_END);
		
		if (FIXNUM_P(color) || RB_TYPE_P(color, T_BIGNUM)){
			int rgb = NUM2INT(color);
			o->setFloorColor(rgb);
		} else {
			Color *c = getPrivateDataCheck<Color>(color, ColorType);
			o->setFloorColor(*c);
		}
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD(raycastLevelDataGetCeilingColor){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	Color *color = new Color(o->getCeilingColor());
	return wrapObject(color,ColorType);
}

RB_METHOD_GUARD(raycastLevelDataSetCeilingColor){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	VALUE color;
	
	rb_get_args(argc, argv, "o", &color RB_ARG_END);
	
	Color *c = getPrivateDataCheck<Color>(color, ColorType);
	o->setCeilingColor(*c);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetCeilingColorInt){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	if (argc == 3){
		int r,g,b;
		rb_get_args(argc, argv, "iii", &r, &g, &b RB_ARG_END);
		
		if (r < 0 || r > 255)
			throw Exception(Exception::ArgumentError, "Red is out of range 0..255");
		if (g < 0 || g > 255)
			throw Exception(Exception::ArgumentError, "Green is out of range 0..255");
		if (b < 0 || b > 255)
			throw Exception(Exception::ArgumentError, "Blue is out of range 0..255");
		o->setCeilingColor(r,g,b);
	} else {
		VALUE color;
		rb_get_args(argc, argv, "o", &color RB_ARG_END);
		
		if (FIXNUM_P(color) || RB_TYPE_P(color, T_BIGNUM)){
			int rgb = NUM2INT(color);
			o->setCeilingColor(rgb);
		} else {
			Color *c = getPrivateDataCheck<Color>(color, ColorType);
			o->setCeilingColor(*c);
		}
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataContains){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	int x,y;
	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
	return rb_bool_new(o->contains(x,y));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataGetMap){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	int x,y;
	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
	return rb_fix_new(o->get(x,y));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetMap){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	int x,y,value;
	rb_get_args(argc, argv, "iii", &x, &y, &value RB_ARG_END);
	o->set(x,y,value);
	return *argv;
}
RB_METHOD_GUARD_END

VALUE getRaycastLevelDataLayer(RaycastLevelData *o, RaycastLevelDataLayerTypeEnum type){
	if (o->hasRubyLayer(type)){
		VALUE layer = o->getRubyLayer(type);
		if (!NIL_P(layer))
			return layer;
	}
	RaycastLevelDataLayer *l = new RaycastLevelDataLayer();
	l->level = o;
	l->type = type;
	l->levelRuby = o->rubySelf;
	VALUE layer = wrapObject(l,RaycastLevelDataLayerType);
	o->setRubyLayer(type,layer);
	return layer;
}

//RB_METHOD_GUARD(raycastLevelDataGetFloor){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
//	int x,y;
//	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
//	return rb_fix_new(o->getFloor(x,y));
//}
//RB_METHOD_GUARD_END
//
//RB_METHOD_GUARD(raycastLevelDataSetFloor){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
//	int x,y,value;
//	rb_get_args(argc, argv, "iii", &x, &y, &value RB_ARG_END);
//	o->setFloor(x,y,value);
//	return *argv;
//}
//RB_METHOD_GUARD_END
//
//RB_METHOD_GUARD(raycastLevelDataGetCeiling){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
//	int x,y;
//	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
//	return rb_fix_new(o->getCeiling(x,y));
//}
//RB_METHOD_GUARD_END
//
//RB_METHOD_GUARD(raycastLevelDataSetCeiling){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
//	int x,y,value;
//	rb_get_args(argc, argv, "iii", &x, &y, &value RB_ARG_END);
//	o->setCeiling(x,y,value);
//	return *argv;
//}
//RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataCollision){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_COLLISION_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataHorizFlipped){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_HORIZ_FLIPPED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataVertFlipped){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_VERT_FLIPPED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataInverted){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_INVERTED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataRotated){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_ROTATED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataHue){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_HUE_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSaturation){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_SATURATION_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataLightness){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_LIGHTNESS_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataHSL){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_HSL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataRedChannel){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_RED_CHANNEL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataGreenChannel){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_GREEN_CHANNEL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataBlueChannel){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_BLUE_CHANNEL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetHSL){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	int x,y;
	double h, s, l;
	rb_get_args(argc, argv, "iifff", &x, &y, &h, &s, &l RB_ARG_END);
	
	GFX_GUARD_EXC(o->setHSL(x,y,h,s,l););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataObjects){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	if (NIL_P(o->objArrRuby)){
		RaycastLevelDataObjects *objArr = new RaycastLevelDataObjects();
		objArr->level = o;
		objArr->levelRuby = o->rubySelf;
		o->objArrRuby = wrapObject(objArr, RaycastLevelDataObjectsType);
	}
	
	return o->objArrRuby;
}
RB_METHOD_GUARD_END

// Sprite Texture Path class methods

// Add RaycastSpritePathDuration proxy class
struct RaycastSpritePathDurations{
	RaycastSpritePath* path;
	VALUE pathRuby;
};

static void raycastSpritePathDurationsMark(void *ptr){
	RaycastSpritePathDurations *path = static_cast<RaycastSpritePathDurations*>(ptr);
	if (path && !NIL_P(path->pathRuby)){
		rb_gc_mark(path->pathRuby);
	}
}

static void raycastSpritePathDurationsFree(void *ptr){
	delete static_cast<RaycastSpritePathDurations*>(ptr);
}

const rb_data_type_t RaycastSpritePathDurationsType = {
	"RaycastSpritePathDurations",
	{
		raycastSpritePathDurationsMark,
		raycastSpritePathDurationsFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastSpritePathDurationsAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastSpritePathDurationsType, nullptr);
}

static VALUE raycastSpritePathAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastSpritePathType, nullptr);
}

RB_METHOD_GUARD(RaycastSpritePathInitialize){
	RaycastSpritePath *path = 0;
	
	if (argc == 1){
		VALUE obj;
		
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
		
		if (rb_typeddata_is_kind_of(obj, &RaycastSpritePathType)){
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
		o->durationRuby = wrapObject(dur, RaycastSpritePathDurationsType);
	}
	
	return o->durationRuby;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpritePathDurationsGet){
	RB_UNUSED_PARAM;
	RaycastSpritePathDurations *o = getPrivateData<RaycastSpritePathDurations>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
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
	GFX_GUARD_EXC(o->path->setDuration(index,dur););
	
	return *argv;
}
RB_METHOD_GUARD_END







// Raycast methods
RB_METHOD_GUARD(raycastGlobalRaycast){
	RB_UNUSED_PARAM;
	
	VALUE levelObj;
	double x, y, dirX, dirY;
	double limit = -1;
	rb_get_args(argc, argv, "offff|f", &levelObj, &x, &y, &dirX, &dirY, &limit RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = raycastFromPoint(*level,x,y,dirX,dirY,limit);
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastGlobalRaycastRadians){
	RB_UNUSED_PARAM;
	
	VALUE levelObj;
	double x, y, dir;
	double limit = -1;
	rb_get_args(argc, argv, "offf|f", &levelObj, &x, &y, &dir, &limit RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = raycastFromPoint(*level,x,y,cos(dir),sin(dir),limit);
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityRaycast){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	double dirX, dirY;
	double limit = -1;
	rb_get_args(argc, argv, "off|f", &levelObj, &dirX, &dirY, &limit RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = o->raycast(*level,dirX,dirY,limit);
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityRaycastRadians){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	double dir;
	double limit = -1;
	rb_get_args(argc, argv, "of|f", &levelObj, &dir, &limit RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = o->raycast(*level,cos(dir),sin(dir),limit);
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityRaycastForward){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	double limit = -1;
	rb_get_args(argc, argv, "o|f", &levelObj, &limit RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = o->raycastForward(*level,limit);
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityRaycastReach){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	double dirX, dirY;
	rb_get_args(argc, argv, "off", &levelObj, &dirX, &dirY RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = o->raycastReach(*level,dirX,dirY);
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityRaycastReachRadians){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	double dir;
	rb_get_args(argc, argv, "of", &levelObj, &dir RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = o->raycastReach(*level,cos(dir),sin(dir));
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityRaycastReachForward){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	rb_get_args(argc, argv, "o", &levelObj RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = o->raycastReachForward(*level);
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityMove){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	double dir, delta;
	double analog = 1.0;
	VALUE speed = Qnil;
	rb_get_args(argc, argv, "off|fo", &levelObj, &dir, &delta, &analog, &speed RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	if (NIL_P(speed))
		hit = o->move(*level,dir,delta,analog);
	else if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
		hit = o->move(*level,dir,delta,analog,NUM2DBL(speed));
	else
		throw Exception(Exception::TypeError, "Argument 5 is %s, expected either Float or nil", rb_obj_classname(speed));
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityMoveForward){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	double delta;
	double analog = 1.0;
	VALUE speed = Qnil;
	rb_get_args(argc, argv, "of|fo", &levelObj, &delta, &analog, &speed RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	if (NIL_P(speed))
		hit = o->moveForward(*level,delta,analog);
	else if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
		hit = o->moveForward(*level,delta,analog,NUM2DBL(speed));
	else
		throw Exception(Exception::TypeError, "Argument 4 is %s, expected either Float or nil", rb_obj_classname(speed));
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntityMoveCardinal){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	RaycastHit* hit = 0;
	
	VALUE levelObj;
	int dirX, dirY;
	double delta;
	double analog = 1.0;
	VALUE speed = Qnil;
	rb_get_args(argc, argv, "oiif|fo", &levelObj, &dirX, &dirY, &delta, &analog, &speed RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	if (NIL_P(speed))
		hit = o->moveCardinal(*level,dirX,dirY,delta,analog);
	else if (RB_FLOAT_TYPE_P(speed) || FIXNUM_P(speed) || RB_TYPE_P(speed, T_BIGNUM))
		hit = o->moveCardinal(*level,dirX,dirY,delta,analog,NUM2DBL(speed));
	else
		throw Exception(Exception::TypeError, "Argument 6 is %s, expected either Float or nil", rb_obj_classname(speed));
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntitySprint){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	double dir, delta;
	double analog = 1.0;
	rb_get_args(argc, argv, "off|f", &levelObj, &dir, &delta, &analog RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = o->sprint(*level,dir,delta,analog);
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntitySprintForward){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	double delta;
	double analog = 1.0;
	rb_get_args(argc, argv, "of|f", &levelObj, &delta, &analog RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = o->sprintForward(*level,delta,analog);
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastEntitySprintCardinal){
	RB_UNUSED_PARAM;
	RaycastEntity *o = getPrivateData<RaycastEntity>(self);
	
	VALUE levelObj;
	int dirX, dirY;
	double delta;
	double analog = 1.0;
	rb_get_args(argc, argv, "oiif|f", &levelObj, &dirX, &dirY, &delta, &analog RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = o->sprintCardinal(*level,dirX,dirY,delta,analog);
	if (hit)
		return wrapObject(hit,RaycastHitType);
	else
		return Qnil;
}
RB_METHOD_GUARD_END

// Add RaycastTextureCacheVector proxy class
struct RaycastTextureCacheVectorProxy{
	RaycastRenderer* r;
	VALUE renderRuby;
	int type;
	
	RaycastTextureCacheVector* getTextures(){
		switch(type){
			case 0:
				return r->getTextures();
			case 1:
				return r->getSprites();
		}
		return r->getTextures();
	}
};

static void raycastTextureCacheVectorMark(void *ptr){
	RaycastTextureCacheVectorProxy *cache = static_cast<RaycastTextureCacheVectorProxy*>(ptr);
	if (cache && !NIL_P(cache->renderRuby)){
		rb_gc_mark(cache->renderRuby);
	}
}

static void raycastTextureCacheVectorFree(void *ptr){
	delete static_cast<RaycastTextureCacheVectorProxy*>(ptr);
}

const rb_data_type_t RaycastTextureCacheVectorType = {
	"RaycastTextureCacheVector",
	{
		raycastTextureCacheVectorMark,
		raycastTextureCacheVectorFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastTextureCacheVectorAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastTextureCacheVectorType, nullptr);
}

RB_METHOD_GUARD(RaycastTextureCacheVectorGet){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	RaycastTextureCacheVector* cache = o->getTextures();
	RaycastCachedTexture texture;
	GFX_GUARD_EXC(texture = cache->get(index););
	if (texture.isBitmap()){
		if (NIL_P(texture.bitmapRuby))
			texture.bitmapRuby = wrapObject(texture.bitmap,BitmapType);
		return texture.bitmapRuby;
	} else if (texture.isColor()) {
		Color *color = new Color(texture.color);
		return wrapObject(color, ColorType);
	} else
		return Qnil;
}
RB_METHOD_GUARD_END

RaycastCachedTexture getBitmapTextureFromRuby(VALUE texture, int argIndex){
	if (rb_typeddata_is_kind_of(texture, &BitmapType)){
		Bitmap *bmp = getPrivateData<Bitmap>(texture);
		if (!bmp || bmp->isDisposed())
			rb_raise(rb_eRuntimeError, "Argument %d invalid, bitmap has been disposed", argIndex);
		return RaycastCachedTexture(bmp, texture);
	} else {
		rb_raise(rb_eTypeError, "Argument %d is %s, expected Bitmap", argIndex, rb_obj_classname(texture));
	}
}

RaycastCachedTexture getTextureFromRuby(VALUE texture, int argIndex){
	if (rb_typeddata_is_kind_of(texture, &BitmapType)){
		Bitmap *bmp = getPrivateData<Bitmap>(texture);
		if (!bmp || bmp->isDisposed())
			rb_raise(rb_eRuntimeError, "Argument %d invalid, bitmap has been disposed", argIndex);
		return RaycastCachedTexture(bmp, texture);
	} else if (rb_typeddata_is_kind_of(texture, &ColorType)){
		Color *color = getPrivateData<Color>(texture);
		return RaycastCachedTexture(*color);
	} else {
		rb_raise(rb_eTypeError, "Argument %d is %s, expected either Bitmap or Color", argIndex, rb_obj_classname(texture));
	}
}

RB_METHOD_GUARD(RaycastTextureCacheVectorSet){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	int index;
	VALUE texture;
	RaycastTextureCacheVector* cache = o->getTextures();
	rb_get_args(argc, argv, "io", &index, &texture RB_ARG_END);
	RaycastCachedTexture t = getTextureFromRuby(texture, 2);
	
	GFX_GUARD_EXC(cache->set(index, t););
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorInsert){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	int index;
	VALUE texture;
	RaycastTextureCacheVector* cache = o->getTextures();
	rb_get_args(argc, argv, "io", &index, &texture RB_ARG_END);
	RaycastCachedTexture t = getTextureFromRuby(texture, 2);
	
	GFX_GUARD_EXC(cache->add(index, t););
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorAppend){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	VALUE texture;
	RaycastTextureCacheVector* cache = o->getTextures();
	rb_get_args(argc, argv, "o", &texture RB_ARG_END);
	RaycastCachedTexture t = getTextureFromRuby(texture, 1);
	
	GFX_GUARD_EXC(cache->add(t););
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorAdd){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	RaycastTextureCacheVector* cache = o->getTextures();
	
	if (argc == 1){
		VALUE texture;
		rb_get_args(argc, argv, "o", &texture RB_ARG_END);
		RaycastCachedTexture t = getTextureFromRuby(texture, 1);
		GFX_GUARD_EXC(cache->add(t););
	} else {
		int index;
		VALUE texture;
		rb_get_args(argc, argv, "io", &index, &texture RB_ARG_END);
		RaycastCachedTexture t = getTextureFromRuby(texture, 2);
		GFX_GUARD_EXC(cache->add(index,t););
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorRemove){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	RaycastTextureCacheVector* cache = o->getTextures();
	GFX_GUARD_EXC(cache->remove(index););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorClear){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	RaycastTextureCacheVector* cache = o->getTextures();
	GFX_GUARD_EXC(cache->clear(););
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorSize){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	
	RaycastTextureCacheVector* cache = o->getTextures();
	return rb_fix_new(cache->size());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheVectorCreateVersion){
	RB_UNUSED_PARAM;
	RaycastTextureCacheVectorProxy *o = getPrivateData<RaycastTextureCacheVectorProxy>(self);
	int index;
	double h,s,l;
	bool invert = false;
	
	RaycastTextureCacheVector* cache = o->getTextures();
	
	if (argc == 2 || argc == 3){
		VALUE arr;
		bool isInvert = false;
		if (argc == 2){
			rb_get_args(argc, argv, "io", &index, &arr RB_ARG_END);
			if (arr == Qtrue || arr == Qfalse){
				invert = arr == Qtrue;
				h = 0.0;
				s = 100.0;
				l = 0.0;
				isInvert = true;
			}
		} else {
			rb_get_args(argc, argv, "iob", &index, &arr, &invert RB_ARG_END);
		}
		if (!isInvert){
			Check_Type(arr, T_ARRAY);
	
			long len = RARRAY_LEN(arr);
			
			if (len != 3){
				throw Exception(Exception::ArgumentError, "HSL array must have only three elements");
			}
			double h = NUM2DBL(rb_ary_entry(arr, 0));
			double s = NUM2DBL(rb_ary_entry(arr, 1));
			double l = NUM2DBL(rb_ary_entry(arr, 2));
		}
	} else {
		rb_get_args(argc, argv, "ifff|b", &index, &h, &s, &l, &invert RB_ARG_END);
	}
	
	cache->getPixels(index,h,s,l,invert);
	
	return *argv;
}
RB_METHOD_GUARD_END





// Add RaycastRenderer class
static void raycastRendererMark(void *ptr){
	RaycastRenderer *r = static_cast<RaycastRenderer*>(ptr);
	if (r){
		if (r->getBuffer() && !NIL_P(r->getBufferRuby()))
			rb_gc_mark(r->getBufferRuby());
		for (int i = 0; i < r->getTextures()->size(); i++){
			RaycastCachedTexture texture = r->getTextures()->get(i);
			if (texture.isBitmap() && !NIL_P(texture.bitmapRuby))
				rb_gc_mark(texture.bitmapRuby);
		}
		for (int i = 0; i < r->getSprites()->size(); i++){
			RaycastCachedTexture texture = r->getSprites()->get(i);
			if (texture.isBitmap() && !NIL_P(texture.bitmapRuby))
				rb_gc_mark(texture.bitmapRuby);
		}
		if (!NIL_P(r->getTextures()->rubyProxy))
			rb_gc_mark(r->getTextures()->rubyProxy);
		if (!NIL_P(r->getSprites()->rubyProxy))
			rb_gc_mark(r->getSprites()->rubyProxy);
		if (r->getDefaultTexture() && !NIL_P(r->getDefaultTextureRuby()))
			rb_gc_mark(r->getDefaultTextureRuby());
		if (r->getPlayer() && !NIL_P(r->getPlayer()->rubySelf))
			rb_gc_mark(r->getPlayer()->rubySelf);
		if (r->getLevel() && !NIL_P(r->getLevel()->rubySelf))
			rb_gc_mark(r->getLevel()->rubySelf);
		
	}
}

static void raycastRendererFree(void *ptr){
	delete static_cast<RaycastRenderer*>(ptr);
}

const rb_data_type_t RaycastRendererType = {
	"RaycastRenderer",
	{
		raycastRendererMark,
		raycastRendererFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastRenderer methods
static VALUE raycastRendererAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastRendererType, nullptr);
}

RB_METHOD_GUARD(raycastRendererInitialize){
	RaycastRenderer *o = 0;
	
	VALUE plr, lvl;
	if (argc == 4){
		int w, h;
		rb_get_args(argc, argv, "iioo", &w, &h, &plr, &lvl RB_ARG_END);
		
		RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(lvl, RaycastLevelDataType);
		RaycastPlayer *player = getPrivateDataCheck<RaycastPlayer>(plr, RaycastPlayerType);
		
		GFX_GUARD_EXC(o = new RaycastRenderer(w,h,player,level););
		o->setBufferRuby(wrapObject(o->getBuffer(), BitmapType));
	} else {
		VALUE bmp;
		rb_get_args(argc, argv, "ooo", &bmp, &plr, &lvl RB_ARG_END);
		
		Bitmap *bitmap = getPrivateData<Bitmap>(bmp);
		if (!bitmap || bitmap->isDisposed())
			rb_raise(rb_eRuntimeError, "Argument 1 invalid, bitmap has been disposed");
		RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(lvl, RaycastLevelDataType);
		RaycastPlayer *player = getPrivateDataCheck<RaycastPlayer>(plr, RaycastPlayerType);
		GFX_GUARD_EXC(o = new RaycastRenderer(bitmap,player,level,bmp););
	}
	
	o->setDefaultTextureRuby(wrapObject(o->getDefaultTexture(),BitmapType));
	
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererWidth){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	return rb_fix_new(o->width());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererHeight){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	return rb_fix_new(o->height());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetHorizFlipped){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getHorizFlipped(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetHorizFlipped){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setHorizFlipped(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetVertFlipped){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getVertFlipped(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetVertFlipped){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setVertFlipped(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetInverted){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getInverted(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetInverted){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setInverted(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetRedChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getRedChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetRedChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setRedChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetGreenChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getGreenChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetGreenChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setGreenChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetBlueChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getBlueChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetBlueChannel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setBlueChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

VALUE getBufferFromRenderer(RaycastRenderer *o){
	if (NIL_P(o->getBufferRuby()))
		o->setBufferRuby(wrapObject(o->getBuffer(),BitmapType));
	return o->getBufferRuby();
}

RB_METHOD_GUARD(raycastRendererGetBuffer){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	VALUE buffer;
	GFX_GUARD_EXC(buffer = getBufferFromRenderer(o););
	
	return buffer;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetPlayer){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	RaycastPlayer *player = 0;
	GFX_GUARD_EXC(player = o->getPlayer(););
	
	return wrapRaycastObject(player);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetPlayer){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	VALUE plr;
	rb_get_args(argc, argv, "o", &plr RB_ARG_END);
	RaycastPlayer *player = getPrivateDataCheck<RaycastPlayer>(plr, RaycastPlayerType);
	
	GFX_GUARD_EXC(o->setPlayer(player););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererGetLevel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	RaycastLevelData *level = 0;
	GFX_GUARD_EXC(level = o->getLevel(););
	
	if (!level)
		return Qnil;
	else if (NIL_P(level->rubySelf))
		level->rubySelf = wrapObject(level, RaycastLevelDataType);
	return level->rubySelf;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererSetLevel){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	VALUE lvl;
	rb_get_args(argc, argv, "o", &lvl RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(lvl, RaycastLevelDataType);
	
	GFX_GUARD_EXC(o->setLevel(level););
		
	return *argv;
}
RB_METHOD_GUARD_END

VALUE createTextureCacheVectorProxy(RaycastRenderer *o, int type){
	RaycastTextureCacheVectorProxy *proxy = new RaycastTextureCacheVectorProxy();
	proxy->r = o;
	proxy->renderRuby = o->rubySelf;
	proxy->type = type;
	return wrapObject(proxy,RaycastTextureCacheVectorType);
}

RB_METHOD_GUARD(RaycastRendererGetTextures){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	if (NIL_P(o->getTextures()->rubyProxy)){
		o->getTextures()->rubyProxy = createTextureCacheVectorProxy(o,0);
	}
	
	return o->getTextures()->rubyProxy;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastRendererGetSprites){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	if (NIL_P(o->getSprites()->rubyProxy)){
		o->getSprites()->rubyProxy = createTextureCacheVectorProxy(o,1);
	}
	
	return o->getSprites()->rubyProxy;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastRendererGetDefaultTexture){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	Bitmap* bmp = o->getDefaultTexture();
	
	if (!bmp)
		return Qnil;
	if (bmp && NIL_P(o->getDefaultTextureRuby()))
		o->setDefaultTextureRuby(wrapObject(bmp,BitmapType));
	
	return o->getDefaultTextureRuby();
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastRendererSetDefaultTexture){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	VALUE bmp;
	rb_get_args(argc, argv, "o", &bmp RB_ARG_END);
	
	if (NIL_P(bmp)){
		GFX_GUARD_EXC(o->setDefaultTexture(nullptr););
	}
	else{
		Bitmap *bitmap = getPrivateDataCheck<Bitmap>(bmp, BitmapType);
		if (!bitmap || bitmap->isDisposed())
			rb_raise(rb_eRuntimeError, "Default texture has been disposed");
		GFX_GUARD_EXC(o->setDefaultTexture(bitmap, bmp););
	}
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastRendererCreateTextures){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	GFX_GUARD_EXC(o->createTextures(););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastRendererRenderTest){
	RB_UNUSED_PARAM;
	RaycastRenderer *o = getPrivateData<RaycastRenderer>(self);
	
	GFX_GUARD_EXC(o->renderTest(););
		
	return *argv;
}
RB_METHOD_GUARD_END





// Save and load methods
RB_METHOD(RaycastAudioMarshalDump){
	RB_UNUSED_PARAM;
	RaycastAudioState *o = getPrivateData<RaycastAudioState>(self);
	
	return o->toRubyArray();
}

RB_METHOD_GUARD(RaycastAudioMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastAudioState *o = getRaycastAudioState(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(PositionalRaycastAudioMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastPositionalAudioState *o = getRaycastPositionalAudioState(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD(RaycastObjectMarshalDump){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	return o->toRubyArray();
}

RB_METHOD_GUARD(RaycastObjectMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastObject *o = new RaycastObject(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastEntityMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastEntity *o = new RaycastEntity(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastPlayerMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastPlayer *o = new RaycastPlayer(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD(RaycastSpritePathMarshalDump){
	RB_UNUSED_PARAM;
	RaycastSpritePath *o = getPrivateData<RaycastSpritePath>(self);
	
	return o->toRubyArray();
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

RB_METHOD(RaycastLevelDataMarshalDump){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	VALUE arr = rb_ary_new();
	rb_ary_push(arr, rb_fix_new(o->width()));
	rb_ary_push(arr, rb_fix_new(o->height()));
	rb_ary_push(arr, wrapObject(new Color(o->getFloorColor()), ColorType));
	rb_ary_push(arr, wrapObject(new Color(o->getCeilingColor()), ColorType));
	VALUE map = rb_ary_new();
	for (int y = 0; y < o->height(); y++){
		VALUE row = rb_ary_new();
		for (int x = 0; x < o->width(); x++){
			rb_ary_push(row, o->get(x,y));
		}
		rb_ary_push(map, row);
	}
	rb_ary_push(arr, map);
	
	return arr;
}

RB_METHOD_GUARD(RaycastLevelDataMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < 5)
		rb_raise(rb_eArgError, "corrupted RaycastLevelData marshal data");
	
	int width = NUM2INT(rb_ary_entry(arr, 0));
	int height = NUM2INT(rb_ary_entry(arr, 1));
	Color *floor = getPrivateDataCheck<Color>(rb_ary_entry(arr, 2), ColorType);
	Color *ceiling = getPrivateDataCheck<Color>(rb_ary_entry(arr, 3), ColorType);
	VALUE map = rb_ary_entry(arr, 4);
	Check_Type(map, T_ARRAY);
	RaycastLevelData *o = new RaycastLevelData(width,height,*floor,*ceiling);
	
	long rows = RARRAY_LEN(map);
	for (long y = 0; y < rows && y < height; y++){
		VALUE row = rb_ary_entry(map, y);
		Check_Type(row, T_ARRAY);
		
		long columns = RARRAY_LEN(row);
		
		for (long x = 0; x < columns && x < width; x++){
			VALUE cell = rb_ary_entry(row, x);
			int value = 0;
			if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
				value = NUM2INT(cell);
			else
				rb_raise(rb_eArgError, "corrupted RaycastLevelData marshal data");
			o->set(x,y,value);
		}
	}
	
//	VALUE objects = rb_ary_entry(arr, 5);
//	Check_Type(objects, T_ARRAY);
//	long objCount = RARRAY_LEN(objects);
//	for (long i = 0; i < objCount; i++){
//		VALUE obj = rb_ary_entry(objects, i);
//		for 
//	}
	
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END


void raycastBindingInit(){
	rb_define_global_function("angle_to_radians", RUBY_METHOD_FUNC(angleToRads), -1);
	rb_define_global_function("radians_to_angle", RUBY_METHOD_FUNC(radsToAngle), -1);
	rb_define_global_function("get_missing_texture", RUBY_METHOD_FUNC(raycastGetMissingTexture), -1);
	rb_define_global_function("rotate_vector", RUBY_METHOD_FUNC(vectorRotate), -1);
	
	// Register the RaycastAudioState class and methods
	VALUE rayAudioKlass = rb_define_class("RaycastAudio", rb_cObject);
	rb_define_alloc_func(rayAudioKlass, raycastAudioAllocate);
	
	_rb_define_method(rayAudioKlass,"initialize",RaycastAudioInitialize);
	_rb_define_method(rayAudioKlass,"path",RaycastAudioGetPath);
	_rb_define_method(rayAudioKlass,"path=",RaycastAudioSetPath);
	_rb_define_method(rayAudioKlass,"volume",RaycastAudioStateGetVolume);
	_rb_define_method(rayAudioKlass,"volume=",RaycastAudioStateSetVolume);
	_rb_define_method(rayAudioKlass,"pitch",RaycastAudioStateGetPitch);
	_rb_define_method(rayAudioKlass,"pitch=",RaycastAudioStateSetPitch);
	_rb_define_method(rayAudioKlass,"reference_distance",RaycastAudioStateSetRefDist);
	_rb_define_method(rayAudioKlass,"reference_distance=",RaycastAudioStateGetRefDist);
	_rb_define_method(rayAudioKlass,"maximum_distance",RaycastAudioStateGetMaxDist);
	_rb_define_method(rayAudioKlass,"maximum_distance=",RaycastAudioStateSetMaxDist);
	_rb_define_method(rayAudioKlass,"rolloff_factor",RaycastAudioStateGetRolloff);
	_rb_define_method(rayAudioKlass,"rolloff_factor=",RaycastAudioStateSetRolloff);
	_rb_define_method(rayAudioKlass,"timestamp",RaycastAudioGetTimestamp);
	_rb_define_method(rayAudioKlass,"playing?",RaycastAudioStateGetPlaying);
	_rb_define_method(rayAudioKlass,"playing=",RaycastAudioStateSetPlaying);
	_rb_define_method(rayAudioKlass,"looping?",RaycastAudioStateGetLooping);
	_rb_define_method(rayAudioKlass,"looping=",RaycastAudioStateSetLooping);
	_rb_define_method(rayAudioKlass,"global?",RaycastAudioStateSetGlobal);
	_rb_define_method(rayAudioKlass,"global=",RaycastAudioStateGetGlobal);
	_rb_define_method(rayAudioKlass,"start",RaycastAudioStart);
	_rb_define_method(rayAudioKlass,"restart",RaycastAudioRestart);
	_rb_define_method(rayAudioKlass,"stop",RaycastAudioStop);
	_rb_define_method(rayAudioKlass,"to_s",RaycastAudioToString);
	_rb_define_method(rayAudioKlass,"==",RaycastAudioEquals);
	
	VALUE rayPosAudioKlass = rb_define_class("PositionalRaycastAudio", rayAudioKlass);
	rb_define_alloc_func(rayPosAudioKlass, positionalRaycastAudioAllocate);
	
	_rb_define_method(rayAudioKlass,"initialize",PositionalRaycastAudioInitialize);
	_rb_define_method(rayAudioKlass,"x",RaycastPositionalAudioStateGetX);
	_rb_define_method(rayAudioKlass,"x=",RaycastPositionalAudioStateSetX);
	_rb_define_method(rayAudioKlass,"y",RaycastPositionalAudioStateGetY);
	_rb_define_method(rayAudioKlass,"y=",RaycastPositionalAudioStateSetY);
	
	// Register the RaycastObject class and methods
	VALUE rayObjKlass = rb_define_class("RaycastObject", rb_cObject);
	rb_define_alloc_func(rayObjKlass, raycastObjectAllocate);
	
	VALUE rayObjTexKlass = rb_define_class("RaycastObjectTextureMap", rb_cObject);
	rb_define_alloc_func(rayObjTexKlass, RaycastObjectTextureMapAllocate);
	
	VALUE rayObjAudioKlass = rb_define_class("RaycastObjectAudioList", rb_cObject);
	rb_define_alloc_func(rayObjAudioKlass, RaycastObjectAudioListAllocate);

	_rb_define_method(rayObjKlass,"initialize",RaycastObjectInitialize);
	_rb_define_method(rayObjKlass,"x",RaycastObjectGetX);
	_rb_define_method(rayObjKlass,"x=",RaycastObjectSetX);
	_rb_define_method(rayObjKlass,"y",RaycastObjectGetY);
	_rb_define_method(rayObjKlass,"y=",RaycastObjectSetY);
	_rb_define_method(rayObjKlass,"map_x",RaycastObjectGetMapX);
	_rb_define_method(rayObjKlass,"map_y",RaycastObjectGetMapY);
	
	_rb_define_method(rayObjKlass,"dir_x",RaycastObjectGetDirX);
	_rb_define_method(rayObjKlass,"dir_x=",RaycastObjectSetDirX);
	_rb_define_method(rayObjKlass,"dir_y",RaycastObjectGetDirY);
	_rb_define_method(rayObjKlass,"dir_y=",RaycastObjectSetDirY);
	_rb_define_method(rayObjKlass,"dir",RaycastObjectGetDir);
	_rb_define_method(rayObjKlass,"dir_rad",RaycastObjectGetDirRad);
	_rb_define_method(rayObjKlass,"dir_rad=",RaycastObjectSetDirRad);
	_rb_define_method(rayObjKlass,"dir_angle",RaycastObjectGetDirAngle);
	_rb_define_method(rayObjKlass,"dir_angle=",RaycastObjectSetDirAngle);
	_rb_define_method(rayObjKlass,"rotate",RaycastObjectRotate);
	
	_rb_define_method(rayObjKlass,"active?",RaycastObjectGetActive);
	_rb_define_method(rayObjKlass,"active?=",RaycastObjectSetActive);
	_rb_define_method(rayObjKlass,"red_channel?",RaycastObjectGetRedChannel);
	_rb_define_method(rayObjKlass,"red_channel=",RaycastObjectSetRedChannel);
	_rb_define_method(rayObjKlass,"green_channel?",RaycastObjectGetGreenChannel);
	_rb_define_method(rayObjKlass,"green_channel=",RaycastObjectSetGreenChannel);
	_rb_define_method(rayObjKlass,"blue_channel?",RaycastObjectGetBlueChannel);
	_rb_define_method(rayObjKlass,"blue_channel=",RaycastObjectSetBlueChannel);
	_rb_define_method(rayObjKlass,"inverted?",RaycastObjectGetInverted);
	_rb_define_method(rayObjKlass,"inverted=",RaycastObjectSetInverted);
	_rb_define_method(rayObjKlass,"rotated?",RaycastObjectGetRotated);
	_rb_define_method(rayObjKlass,"rotated=",RaycastObjectSetRotated);
	_rb_define_method(rayObjKlass,"xor_mode?",RaycastObjectGetXorMode);
	_rb_define_method(rayObjKlass,"xor_mode=",RaycastObjectSetXorMode);
	_rb_define_method(rayObjKlass,"negated?",RaycastObjectGetNegated);
	_rb_define_method(rayObjKlass,"negated=",RaycastObjectSetNegated);
	
	_rb_define_method(rayObjKlass,"radius",RaycastObjectGetRadius);
	_rb_define_method(rayObjKlass,"radius=",RaycastObjectSetRadius);
	_rb_define_method(rayObjKlass,"texture",RaycastObjectGetTexture);
	_rb_define_method(rayObjKlass,"texture=",RaycastObjectSetTexture);
	_rb_define_method(rayObjKlass,"frame",RaycastObjectGetFrame);
	_rb_define_method(rayObjKlass,"frame=",RaycastObjectSetFrame);
	_rb_define_method(rayObjKlass,"textures",RaycastObjectGetTextures);
	_rb_define_method(rayObjKlass,"textures=",RaycastObjectSetTextures);
	_rb_define_method(rayObjKlass,"opacity",RaycastObjectGetOpacity);
	_rb_define_method(rayObjKlass,"opacity=",RaycastObjectSetOpacity);
	_rb_define_method(rayObjKlass,"z",RaycastObjectGetZ);
	_rb_define_method(rayObjKlass,"z=",RaycastObjectSetZ);
	
	_rb_define_method(rayObjKlass,"scale_x",RaycastObjectGetScaleX);
	_rb_define_method(rayObjKlass,"scale_x=",RaycastObjectSetScaleX);
	_rb_define_method(rayObjKlass,"scale_y",RaycastObjectGetScaleY);
	_rb_define_method(rayObjKlass,"scale_y=",RaycastObjectSetScaleY);
	_rb_define_method(rayObjKlass,"scale=",RaycastObjectSetScale);
	_rb_define_method(rayObjKlass,"flipped_horizontally?",RaycastObjectGetHorizFlipped);
	_rb_define_method(rayObjKlass,"flipped_vertically?",RaycastObjectGetVertFlipped);
	
	_rb_define_method(rayObjKlass,"hsl",RaycastObjectGetHSL);
	_rb_define_method(rayObjKlass,"hsl=",RaycastObjectSetHSL);
	_rb_define_method(rayObjKlass,"set_hsl",RaycastObjectSetHSL2);
	
	_rb_define_method(rayObjKlass,"audio",RaycastObjectGetAudio);
	
	// Add the RaycastObject texture proxy
	_rb_define_method(rayObjTexKlass,"[]",RaycastObjectTextureMapGet);
	_rb_define_method(rayObjTexKlass,"[]=",RaycastObjectTextureMapSet);
//	_rb_define_method(rayObjTexKlass,"==",RaycastObjectTextureMapEquals);
	_rb_define_method(rayObjTexKlass,"store",RaycastObjectTextureMapSet);
	_rb_define_method(rayObjTexKlass,"size",RaycastObjectTextureMapSize);
	_rb_define_method(rayObjTexKlass,"length",RaycastObjectTextureMapSize);
	_rb_define_method(rayObjTexKlass,"has_value?",RaycastObjectTextureMapHasValue);
	_rb_define_method(rayObjTexKlass,"value?",RaycastObjectTextureMapHasValue);
	_rb_define_method(rayObjTexKlass,"include?",RaycastObjectTextureMapHasKey);
	_rb_define_method(rayObjTexKlass,"key?",RaycastObjectTextureMapHasKey);
	_rb_define_method(rayObjTexKlass,"has_key?",RaycastObjectTextureMapHasKey);
	_rb_define_method(rayObjTexKlass,"member?",RaycastObjectTextureMapHasKey);
	_rb_define_method(rayObjTexKlass,"keys",RaycastObjectTextureMapKeys);
	_rb_define_method(rayObjTexKlass,"values",RaycastObjectTextureMapValues);
	_rb_define_method(rayObjTexKlass,"inspect",RaycastObjectTextureMapToString);
	_rb_define_method(rayObjTexKlass,"to_s",RaycastObjectTextureMapToString);
	_rb_define_method(rayObjTexKlass,"remove",RaycastObjectTextureMapRemove);
	_rb_define_method(rayObjTexKlass,"delete",RaycastObjectTextureMapRemove);
	_rb_define_method(rayObjTexKlass,"to_hash",RaycastObjectTextureMapToHash);
	_rb_define_method(rayObjTexKlass,"to_h",RaycastObjectTextureMapToHash);
	_rb_define_method(rayObjTexKlass,"key",RaycastObjectTextureMapKey);
	_rb_define_method(rayObjTexKlass,"merge",RaycastObjectTextureMapMerge);
	_rb_define_method(rayObjTexKlass,"merge!",RaycastObjectTextureMapPutAll);
	_rb_define_method(rayObjTexKlass,"update",RaycastObjectTextureMapPutAll);
	_rb_define_method(rayObjTexKlass,"clear",RaycastObjectTextureMapClear);
	_rb_define_method(rayObjTexKlass,"empty?",RaycastObjectTextureMapEmpty);
	_rb_define_method(rayObjTexKlass,"any?",RaycastObjectTextureMapAny);
	
	// Add the RaycastObject audio proxy
	_rb_define_method(rayObjAudioKlass,"[]",RaycastObjectAudioListGet);
	_rb_define_method(rayObjAudioKlass,"at",RaycastObjectAudioListGet);
	_rb_define_method(rayObjAudioKlass,"[]=",RaycastObjectAudioListSet);
//	_rb_define_method(rayObjAudioKlass,"==",RaycastObjectAudioListEquals);
	_rb_define_method(rayObjAudioKlass,"size",RaycastObjectAudioListSize);
	_rb_define_method(rayObjAudioKlass,"length",RaycastObjectAudioListSize);
	_rb_define_method(rayObjAudioKlass,"first",RaycastObjectAudioListFirst);
	_rb_define_method(rayObjAudioKlass,"last",RaycastObjectAudioListLast);
	_rb_define_method(rayObjAudioKlass,"to_a",RaycastObjectAudioListToArray);
	_rb_define_method(rayObjAudioKlass,"to_ary",RaycastObjectAudioListToArray);
	_rb_define_method(rayObjAudioKlass,"to_s",RaycastObjectAudioListToString);
	_rb_define_method(rayObjAudioKlass,"inspect",RaycastObjectAudioListToString);
	_rb_define_method(rayObjAudioKlass,"pop",RaycastObjectAudioListPop);
	_rb_define_method(rayObjAudioKlass,"any",RaycastObjectAudioListAny);
	_rb_define_method(rayObjAudioKlass,"empty?",RaycastObjectAudioListEmpty);
	_rb_define_method(rayObjAudioKlass,"clear",RaycastObjectAudioListClear);
	_rb_define_method(rayObjAudioKlass,"delete_at",RaycastObjectAudioListRemoveAt);
	_rb_define_method(rayObjAudioKlass,"delete",RaycastObjectAudioListDelete);
	_rb_define_method(rayObjAudioKlass,"remove",RaycastObjectAudioListRemove);
	_rb_define_method(rayObjAudioKlass,"find_index",RaycastObjectAudioListIndexOf);
	_rb_define_method(rayObjAudioKlass,"index",RaycastObjectAudioListIndexOf);
	_rb_define_method(rayObjAudioKlass,"index_of",RaycastObjectAudioListIndexOf);
	_rb_define_method(rayObjAudioKlass,"last_index_of",RaycastObjectAudioListLastIndexOf);
	_rb_define_method(rayObjAudioKlass,"rindex",RaycastObjectAudioListLastIndexOf);
	_rb_define_method(rayObjAudioKlass,"add",RaycastObjectAudioListAdd);
	_rb_define_method(rayObjAudioKlass,"push",RaycastObjectAudioListAppend);
	_rb_define_method(rayObjAudioKlass,"append",RaycastObjectAudioListAppend);
	_rb_define_method(rayObjAudioKlass,"insert",RaycastObjectAudioListInsert);
	_rb_define_method(rayObjAudioKlass,"add_all",RaycastObjectAudioListAddAll);
	
	// Register the RaycastEntity class and methods
	VALUE rayEntKlass = rb_define_class("RaycastEntity", rayObjKlass);
	rb_define_alloc_func(rayEntKlass, raycastEntityAllocate);

	_rb_define_method(rayEntKlass,"initialize",RaycastEntityInitialize);
	_rb_define_method(rayEntKlass,"move_speed",RaycastEntityGetMoveSpeed);
	_rb_define_method(rayEntKlass,"move_speed=",RaycastEntitySetMoveSpeed);
	_rb_define_method(rayEntKlass,"turn_speed",RaycastEntityGetTurnSpeed);
	_rb_define_method(rayEntKlass,"turn_speed=",RaycastEntitySetTurnSpeed);
	_rb_define_method(rayEntKlass,"reach",RaycastEntityGetReach);
	_rb_define_method(rayEntKlass,"reach=",RaycastEntitySetReach);
	_rb_define_method(rayEntKlass,"sprint_speed",RaycastEntityGetSprintSpeed);
	_rb_define_method(rayEntKlass,"sprint_speed=",RaycastEntitySetSprintSpeed);
	_rb_define_method(rayEntKlass,"sprint_speed?",RaycastEntityIsSprintSpeedSet);
	_rb_define_method(rayEntKlass,"turn",RaycastEntityTurn);
	
	// Register the RaycastPlayer class and methods
	VALUE rayPlrKlass = rb_define_class("RaycastPlayer", rayEntKlass);
	rb_define_alloc_func(rayPlrKlass, raycastPlayerAllocate);

	_rb_define_method(rayPlrKlass,"initialize",RaycastPlayerInitialize);
	_rb_define_method(rayPlrKlass,"plane_x",RaycastPlayerGetPlaneX);
	_rb_define_method(rayPlrKlass,"plane_x=",RaycastPlayerSetPlaneX);
	_rb_define_method(rayPlrKlass,"plane_y",RaycastPlayerGetPlaneY);
	_rb_define_method(rayPlrKlass,"plane_y=",RaycastPlayerSetPlaneY);
	_rb_define_method(rayPlrKlass,"plane",RaycastPlayerGetPlane);
	
	// Register the RaycastHit class and methods
	VALUE rayHitKlass = rb_define_class("RaycastHit", rb_cObject);
	rb_define_alloc_func(rayHitKlass, raycastHitAllocate);
	
	_rb_define_method(rayHitKlass,"initialize",RaycastHitInitialize);
	_rb_define_method(rayHitKlass,"start_x",RaycastHitStartX);
	_rb_define_method(rayHitKlass,"start_y",RaycastHitStartY);
	_rb_define_method(rayHitKlass,"dir_x",RaycastHitDirX);
	_rb_define_method(rayHitKlass,"dir_y",RaycastHitDirY);
	_rb_define_method(rayHitKlass,"dir_rad",RaycastHitDirRad);
	_rb_define_method(rayHitKlass,"dir_angle",RaycastHitDirAngle);
	_rb_define_method(rayHitKlass,"map_x",RaycastHitMapX);
	_rb_define_method(rayHitKlass,"map_y",RaycastHitMapY);
	_rb_define_method(rayHitKlass,"side",RaycastHitSide);
	_rb_define_method(rayHitKlass,"wall?",RaycastHitIsWallHit);
	_rb_define_method(rayHitKlass,"object?",RaycastHitIsObjectHit);
	_rb_define_method(rayHitKlass,"object",RaycastHitGetObject);
	_rb_define_method(rayHitKlass,"distance",RaycastHitDistance);
	
	// Register the RaycastLevelData class and methods
	VALUE rayLevelKlass = rb_define_class("RaycastLevelData", rb_cObject);
	rb_define_alloc_func(rayLevelKlass, raycastLevelDataAllocate);
	
	// Register the layer class for RaycastLevelData
	VALUE rayLevelLayerKlass = rb_define_class("RaycastLevelDataLayer", rb_cObject);
	rb_define_alloc_func(rayLevelLayerKlass, raycastLevelDataLayerAllocate);
	_rb_define_method(rayLevelLayerKlass,"[]",raycastLevelDataLayerGet);
	_rb_define_method(rayLevelLayerKlass,"[]=",raycastLevelDataLayerSet);
	
	// Register the objects class for RaycastLevelData
	VALUE rayLevelObjKlass = rb_define_class("RaycastLevelDataObjects", rb_cObject);
	rb_define_alloc_func(rayLevelObjKlass, raycastLevelDataObjectsAllocate);
	_rb_define_method(rayLevelObjKlass,"[]",RaycastLevelDataObjectsGet);
	_rb_define_method(rayLevelObjKlass,"[]=",RaycastLevelDataObjectsSet);
	_rb_define_method(rayLevelObjKlass,"insert",RaycastLevelDataObjectsInsert);
	_rb_define_method(rayLevelObjKlass,"push",RaycastLevelDataObjectsAppend);
	_rb_define_method(rayLevelObjKlass,"append",RaycastLevelDataObjectsAppend);
	_rb_define_method(rayLevelObjKlass,"add",RaycastLevelDataObjectsAdd);
	_rb_define_method(rayLevelObjKlass,"remove",RaycastLevelDataObjectsRemove);
	_rb_define_method(rayLevelObjKlass,"clear",RaycastLevelDataObjectsClear);
	_rb_define_method(rayLevelObjKlass,"size",RaycastLevelDataObjectsSize);
	
	_rb_define_method(rayLevelKlass,"initialize",raycastLevelDataInitialize);
	_rb_define_method(rayLevelKlass,"width",raycastLevelDataWidth);
	_rb_define_method(rayLevelKlass,"height",raycastLevelDataHeight);
	_rb_define_method(rayLevelKlass,"size",raycastLevelDataSize);
	_rb_define_method(rayLevelKlass,"floor_color",raycastLevelDataGetFloorColor);
	_rb_define_method(rayLevelKlass,"floor_color=",raycastLevelDataSetFloorColor);
	_rb_define_method(rayLevelKlass,"set_floor_color",raycastLevelDataSetFloorColorInt);
	_rb_define_method(rayLevelKlass,"ceiling_color",raycastLevelDataGetCeilingColor);
	_rb_define_method(rayLevelKlass,"ceiling_color=",raycastLevelDataSetCeilingColor);
	_rb_define_method(rayLevelKlass,"set_ceiling_color",raycastLevelDataSetCeilingColorInt);
	_rb_define_method(rayLevelKlass,"contains?",raycastLevelDataContains);
	_rb_define_method(rayLevelKlass,"[]",raycastLevelDataGetMap);
	_rb_define_method(rayLevelKlass,"[]=",raycastLevelDataSetMap);
//	_rb_define_method(rayLevelKlass,"floor",raycastLevelDataFloor);
//	_rb_define_method(rayLevelKlass,"ceiling",raycastLevelDataCeiling);
	_rb_define_method(rayLevelKlass,"collision",raycastLevelDataCollision);
	_rb_define_method(rayLevelKlass,"flipped_horizontally",raycastLevelDataHorizFlipped);
	_rb_define_method(rayLevelKlass,"flipped_vertically",raycastLevelDataVertFlipped);
	_rb_define_method(rayLevelKlass,"rotated",raycastLevelDataRotated);
	_rb_define_method(rayLevelKlass,"inverted",raycastLevelDataInverted);
	_rb_define_method(rayLevelKlass,"hue",raycastLevelDataHue);
	_rb_define_method(rayLevelKlass,"saturation",raycastLevelDataSaturation);
	_rb_define_method(rayLevelKlass,"lightness",raycastLevelDataLightness);
	_rb_define_method(rayLevelKlass,"hsl",raycastLevelDataHSL);
	_rb_define_method(rayLevelKlass,"set_hsl",raycastLevelDataSetHSL);
	_rb_define_method(rayLevelKlass,"red_channel",raycastLevelDataRedChannel);
	_rb_define_method(rayLevelKlass,"green_channel",raycastLevelDataGreenChannel);
	_rb_define_method(rayLevelKlass,"blue_channel",raycastLevelDataBlueChannel);
	_rb_define_method(rayLevelKlass,"objects",raycastLevelDataObjects);
	
	// Raycast Methods
	rb_define_global_function("raycast", RUBY_METHOD_FUNC(raycastGlobalRaycast), -1);
	rb_define_global_function("raycast_rad", RUBY_METHOD_FUNC(raycastGlobalRaycastRadians), -1);
	
	_rb_define_method(rayEntKlass,"raycast",raycastEntityRaycast);
	_rb_define_method(rayEntKlass,"raycast_rad",raycastEntityRaycastRadians);
	_rb_define_method(rayEntKlass,"raycast_forward",raycastEntityRaycastForward);
	_rb_define_method(rayEntKlass,"raycast_reach",raycastEntityRaycastReach);
	_rb_define_method(rayEntKlass,"raycast_reach_rad",raycastEntityRaycastReachRadians);
	_rb_define_method(rayEntKlass,"raycast_reach_forward",raycastEntityRaycastReachForward);
	
	// Entity movement methods
	_rb_define_method(rayEntKlass,"move",raycastEntityMove);
	_rb_define_method(rayEntKlass,"move_forward",raycastEntityMoveForward);
	_rb_define_method(rayEntKlass,"move_cardinal",raycastEntityMoveCardinal);
	_rb_define_method(rayEntKlass,"sprint",raycastEntitySprint);
	_rb_define_method(rayEntKlass,"sprint_forward",raycastEntitySprintForward);
	_rb_define_method(rayEntKlass,"sprint_cardinal",raycastEntitySprintCardinal);
	
	// Register the RaycastSpritePath class and methods
	VALUE raySptKlass = rb_define_class("RaycastSpritePath", rb_cObject);
	rb_define_alloc_func(raySptKlass, raycastSpritePathAllocate);
	
	VALUE raySptDurKlass = rb_define_class("RaycastSpritePathDurations", rb_cObject);
	rb_define_alloc_func(raySptDurKlass, raycastSpritePathDurationsAllocate);
	_rb_define_method(raySptDurKlass,"[]",RaycastSpritePathDurationsGet);
	_rb_define_method(raySptDurKlass,"[]=",RaycastSpritePathDurationsSet);
	
	_rb_define_method(raySptKlass,"initialize",RaycastSpritePathInitialize);
	_rb_define_method(raySptKlass,"path",RaycastSpritePathGetPath);
	_rb_define_method(raySptKlass,"path=",RaycastSpritePathSetPath);
	_rb_define_method(raySptKlass,"frame_count",RaycastSpritePathGetFrames);
	_rb_define_method(raySptKlass,"frame_count=",RaycastSpritePathSetFrames);
	_rb_define_method(raySptKlass,"directions",RaycastSpritePathGetDirections);
	_rb_define_method(raySptKlass,"directions=",RaycastSpritePathSetDirections);
	_rb_define_method(raySptKlass,"durations",RaycastSpritePathGetDurations);
	
	// Register the RaycastRenderer class and methods
	VALUE rayRenderKlass = rb_define_class("RaycastRenderer", rb_cObject);
	rb_define_alloc_func(rayRenderKlass, raycastRendererAllocate);
	
	disposableBindingInit<RaycastRenderer>(rayRenderKlass);
	
	// Register the RaycastTextureCacheVector class and methods
	VALUE rayTextCacheVecKlass = rb_define_class("RaycastTextureCacheVector", rb_cObject);
	rb_define_alloc_func(rayTextCacheVecKlass, raycastTextureCacheVectorAllocate);
	
	_rb_define_method(rayTextCacheVecKlass,"[]",RaycastTextureCacheVectorGet);
	_rb_define_method(rayTextCacheVecKlass,"[]=",RaycastTextureCacheVectorSet);
	_rb_define_method(rayTextCacheVecKlass,"insert",RaycastTextureCacheVectorInsert);
	_rb_define_method(rayTextCacheVecKlass,"push",RaycastTextureCacheVectorAppend);
	_rb_define_method(rayTextCacheVecKlass,"append",RaycastTextureCacheVectorAppend);
	_rb_define_method(rayTextCacheVecKlass,"add",RaycastTextureCacheVectorAdd);
	_rb_define_method(rayTextCacheVecKlass,"remove",RaycastTextureCacheVectorRemove);
	_rb_define_method(rayTextCacheVecKlass,"clear",RaycastTextureCacheVectorClear);
	_rb_define_method(rayTextCacheVecKlass,"size",RaycastTextureCacheVectorSize);
	_rb_define_method(rayTextCacheVecKlass,"cache_version",RaycastTextureCacheVectorCreateVersion);
	
	_rb_define_method(rayRenderKlass,"initialize",raycastRendererInitialize);
	_rb_define_method(rayRenderKlass,"width",raycastRendererWidth);
	_rb_define_method(rayRenderKlass,"height",raycastRendererHeight);
	_rb_define_method(rayRenderKlass,"buffer",raycastRendererGetBuffer);
	_rb_define_method(rayRenderKlass,"player",raycastRendererGetPlayer);
	_rb_define_method(rayRenderKlass,"player=",raycastRendererSetPlayer);
	_rb_define_method(rayRenderKlass,"level",raycastRendererGetLevel);
	_rb_define_method(rayRenderKlass,"level=",raycastRendererSetLevel);
	_rb_define_method(rayRenderKlass,"cache_texture_versions",RaycastRendererCreateTextures);
	_rb_define_method(rayRenderKlass,"flipped_horizontally?",raycastRendererGetHorizFlipped);
	_rb_define_method(rayRenderKlass,"flipped_horizontally=",raycastRendererGetHorizFlipped);
	_rb_define_method(rayRenderKlass,"flipped_vertically?",raycastRendererGetVertFlipped);
	_rb_define_method(rayRenderKlass,"flipped_vertically=",raycastRendererGetVertFlipped);
	_rb_define_method(rayRenderKlass,"inverted?",raycastRendererGetInverted);
	_rb_define_method(rayRenderKlass,"inverted=",raycastRendererSetInverted);
	_rb_define_method(rayRenderKlass,"red_channel?",raycastRendererGetRedChannel);
	_rb_define_method(rayRenderKlass,"red_channel=",raycastRendererSetRedChannel);
	_rb_define_method(rayRenderKlass,"green_channel?",raycastRendererGetGreenChannel);
	_rb_define_method(rayRenderKlass,"green_channel=",raycastRendererSetGreenChannel);
	_rb_define_method(rayRenderKlass,"blue_channel?",raycastRendererGetBlueChannel);
	_rb_define_method(rayRenderKlass,"blue_channel=",raycastRendererSetBlueChannel);
	_rb_define_method(rayRenderKlass,"render_test",raycastRendererRenderTest);
	
	_rb_define_method(rayRenderKlass,"textures",RaycastRendererGetTextures);
	_rb_define_method(rayRenderKlass,"sprites",RaycastRendererGetSprites);
	_rb_define_method(rayRenderKlass,"default_texture",RaycastRendererGetDefaultTexture);
	_rb_define_method(rayRenderKlass,"default_texture=",RaycastRendererSetDefaultTexture);
	
	// Save and load methods
	_rb_define_method(rayAudioKlass,"marshal_dump",RaycastAudioMarshalDump);
	_rb_define_method(rayAudioKlass,"marshal_load",RaycastAudioMarshalLoad);
	_rb_define_method(rayPosAudioKlass,"marshal_load",PositionalRaycastAudioMarshalLoad);
	_rb_define_method(rayObjKlass,"marshal_dump",RaycastObjectMarshalDump);
	_rb_define_method(rayObjKlass,"marshal_load",RaycastObjectMarshalLoad);
	_rb_define_method(rayEntKlass,"marshal_load",RaycastEntityMarshalLoad);
	_rb_define_method(rayPlrKlass,"marshal_load",RaycastPlayerMarshalLoad);
	_rb_define_method(raySptKlass,"marshal_dump",RaycastSpritePathMarshalDump);
	_rb_define_method(raySptKlass,"marshal_load",RaycastSpritePathMarshalLoad);
	_rb_define_method(rayLevelKlass,"marshal_dump",RaycastLevelDataMarshalDump);
	_rb_define_method(rayLevelKlass,"marshal_load",RaycastLevelDataMarshalLoad);
	
}