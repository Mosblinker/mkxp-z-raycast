#include "raycast-binding-types.h"

VALUE rb_cRaycastObject = Qnil;
VALUE rb_cRaycastObjectTextureMap = Qnil;
VALUE rb_cRaycastObjectAudioList = Qnil;

void RaycastObject::initFromArray(VALUE arr, const char* type, int minLength){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < minLength)
		rb_raise(rb_eArgError, "Corrupted %s marshal data", type);
	
	int t = NUM2INT(rb_ary_entry(arr, 0));
	if (!raycastObjectInstanceOf(t,this->type())){
		const char* actualType;
		switch(t){
			case(0):
				actualType = "RaycastObject";
				break;
			case(1):
				actualType = "RaycastEntity";
				break;
			case(2):
				actualType = "RaycastPlayer";
				break;
			default:
				actualType = "Unknown";
		}
		rb_raise(rb_eArgError, "Corrupted %s marshal data, cannot cast %s to %s", type, actualType, type);
	}
	
	VALUE data = rb_ary_entry(arr, 1);
	Check_Type(data, T_ARRAY);
	
	if (RARRAY_LEN(data) < 14)
		rb_raise(rb_eArgError, "Corrupted %s marshal data", type);
	
	x = NUM2DBL(rb_ary_entry(data, 0));
	y = NUM2DBL(rb_ary_entry(data, 1));
	dir.x = NUM2DBL(rb_ary_entry(data, 2));
	dir.y = NUM2DBL(rb_ary_entry(data, 3));
	flags = NUM2INT(rb_ary_entry(data, 4));
	radius = NUM2DBL(rb_ary_entry(data, 5));
	texture = NUM2INT(rb_ary_entry(data, 6));
	
	VALUE tex = rb_ary_entry(data, 7);
	Check_Type(tex, T_HASH);
	long len = RHASH_SIZE(tex);
	if (len > 0){
		textures.reserve(len);
		rb_hash_foreach(tex,&RaycastObject::addTextureFromRubyHash,reinterpret_cast<VALUE>(this));
	}
	
	frame = NUM2INT(rb_ary_entry(data, 8));
	opacity = NUM2DBL(rb_ary_entry(data, 9));
	scaleX = NUM2DBL(rb_ary_entry(data, 10));
	scaleY = NUM2DBL(rb_ary_entry(data, 11));
	z = NUM2DBL(rb_ary_entry(data, 12));
	setHSL(&getPrivateDataCheck<ShiftHSL>(rb_ary_entry(data, 13), ShiftHSLType));
	
	VALUE audio = rb_ary_entry(data, 14);
	long aLen = RARRAY_LEN(audio);
	if (aLen > 0){
		audioStates.reserve(aLen);
		for (long i = 0; i < aLen; i++){
			VALUE temp = rb_ary_entry(audio, i);
			if (rb_typeddata_is_kind_of(temp, &PositionalRaycastAudioType))
				audioStates.add(getPrivateData<RaycastPositionalAudioState>(temp));
			else if (rb_typeddata_is_kind_of(temp, &RaycastAudioType))
				audioStates.add(getPrivateData<RaycastAudioState>(temp));
			else if (NIL_P(temp))
				audioStates.add(nullptr);
			else
				rb_raise(rb_eArgError, "Corrupted %s marshal data", type);
		}
	}
}

VALUE RaycastObject::objToArray(VALUE arr) const{
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);
	
	rb_ary_push(arr, rb_fix_new(type()));
	
	VALUE data = rb_ary_new();
	rb_ary_push(data, rb_float_new(x));
	rb_ary_push(data, rb_float_new(y));
	rb_ary_push(data, rb_float_new(dir.x));
	rb_ary_push(data, rb_float_new(dir.y));
	rb_ary_push(data, rb_fix_new(flags));
	rb_ary_push(data, rb_float_new(radius));
	rb_ary_push(data, rb_fix_new(texture));
	VALUE tex = rb_hash_new();
	for (auto it = textures.begin(); it != textures.end(); ++it){
		VALUE key = rb_str_new_cstr(it->first.c_str());
		VALUE val = Qnil;
		if (it->second >= 0)
			val = rb_fix_new(it->second);
		rb_hash_aset(tex,key,val);
	}
	rb_ary_push(data, tex);
	rb_ary_push(data, rb_fix_new(frame));
	rb_ary_push(data, rb_float_new(opacity));
	rb_ary_push(data, rb_float_new(scaleX));
	rb_ary_push(data, rb_float_new(scaleY));
	rb_ary_push(data, rb_float_new(z));
	if (NIL_P(hslRuby))
		hslRuby = wrapObject(hsl, ShiftHSLType);
	rb_ary_push(data, hslRuby);
	
	VALUE audio = rb_ary_new();
	for (int i = 0; i < audioStates.size(); i++){
		rb_ary_push(audio, wrapRaycast(audioStates.get(i)));
	}
	rb_ary_push(data, audio);
	
	rb_ary_push(arr, data);
	
	return arr;
}

VALUE wrapRaycast(RaycastObject* obj){
	if (!obj)
		return Qnil;
	if (!NIL_P(obj->rubySelf))
		return obj->rubySelf;
	else{
        VALUE rubyClass = rb_cRaycastObject;
		rb_data_type_t type = RaycastObjectType;
		switch(obj->type()){
			case(0):
                rubyClass = rb_cRaycastObject;
				type = RaycastObjectType;
				break;
			case(1):
                rubyClass = rb_cRaycastEntity;
				type = RaycastEntityType;
				break;
			case(2):
                rubyClass = rb_cRaycastPlayer;
				type = RaycastPlayerType;
				break;
		}
		VALUE objRuby = TypedData_Wrap_Struct(rubyClass, &type, obj);
		obj->rubySelf = objRuby;
		return objRuby;
	}
}

RaycastObject* getRaycastObject(VALUE arr){
	Check_Type(arr, T_ARRAY);
	
	int type = NUM2INT(rb_ary_entry(arr, 0));
	
	switch(type){
		case(0):
			return new RaycastObject(arr);
		case(1):
			return new RaycastEntity(arr);
		case(2):
			return new RaycastPlayer(arr);
		default:
			return nullptr;
	}
}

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

void raycastObjectSetTexturesFromHash(RaycastObject* obj, int argIndex, VALUE texHash){
    if (rb_typeddata_is_kind_of(texHash, &RaycastObjectTextureMapType)){
		RaycastObjectTextureMap* proxy = getPrivateData<RaycastObjectTextureMap>(texHash);
        if (obj != proxy->obj){
            obj->removeAllTextures();
            obj->putAllTextures(proxy->obj->getTextures());
        }
	} else if (RB_TYPE_P(texHash, T_HASH)){
		long len = RHASH_SIZE(texHash);
        obj->removeAllTextures();
		if (len > 0){
			obj->reserveTextures(len);
			rb_hash_foreach(texHash,addTexturesToObject,reinterpret_cast<VALUE>(obj));
		}
    } else {
        throw Exception(Exception::TypeError, "Argument %d is %s, expected either Hash or RaycastObjectTextureMap", argIndex, rb_obj_classname(texHash));
    }
}

void raycastObjectSetAudioFromArray(RaycastObject* obj, int argIndex, VALUE audioArr, bool canBeNil = false){
    if (rb_typeddata_is_kind_of(audioArr, &RaycastObjectAudioListType)){
		RaycastObjectAudioList* proxy = getPrivateData<RaycastObjectAudioList>(audioArr);
        if (obj != proxy->obj){
            obj->getAudioStates().clear();
            obj->getAudioStates().addAll(proxy->obj->getAudioStates());
        }
	} else if (RB_TYPE_P(audioArr, T_ARRAY)){
        obj->getAudioStates().clear();
		long len = RARRAY_LEN(audioArr);
		for (long i = 0; i < len; i++){
			VALUE temp = rb_ary_entry(audioArr, i);
			RaycastAudioState* audioState = 0;
			if (NIL_P(temp))
				audioState = nullptr;
			else if (rb_typeddata_is_kind_of(temp, &RaycastAudioType))
				audioState = getPrivateData<RaycastAudioState>(temp);
			else
				throw Exception(Exception::TypeError, "Argument %d, index %ld is %s, expected either RaycastAudio or nil", argIndex, i, rb_obj_classname(temp));
			obj->getAudioStates().add(audioState);
		}
	} else if (NIL_P(audioArr)){
        if (canBeNil)
            obj->getAudioStates().clear();
        else
            throw Exception(Exception::TypeError, "Argument %d is %s, expected either Array or RaycastObjectAudioList", argIndex, rb_obj_classname(audioArr));
    } else if (canBeNil)
        throw Exception(Exception::TypeError, "Argument %d is %s, expected either Array, RaycastObjectAudioList, or nil", argIndex, rb_obj_classname(audioArr));
    else
		throw Exception(Exception::TypeError, "Argument %d is %s, expected either Array or RaycastObjectAudioList", argIndex, rb_obj_classname(audioArr));
}

void raycastObjectInitTexturesAndAudio(RaycastObject* obj, int argTex, int argAudio, VALUE texHash, VALUE audioArr, const char* additionalTypes){
	if (rb_typeddata_is_kind_of(texHash, &RaycastObjectTextureMapType) || RB_TYPE_P(texHash, T_HASH)){
        raycastObjectSetTexturesFromHash(obj, argTex, texHash);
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
    raycastObjectSetAudioFromArray(obj,argAudio,audioArr,true);
}

// Define the structure for RaycastObject

// Add RaycastObject

void raycastObjectMark(void *ptr){
	RaycastObject *o = static_cast<RaycastObject*>(ptr);
	if (o){
		if (!NIL_P(o->textureProxy))
			rb_gc_mark(o->textureProxy);
		if (!NIL_P(o->getAudioStates().rubyProxy))
			rb_gc_mark(o->getAudioStates().rubyProxy);
		if (!NIL_P(o->hslRuby))
			rb_gc_mark(o->hslRuby);
		for (int i = 0; i < o->getAudioStates().size(); i++){
			RaycastAudioState* audio = o->getAudioStates().get(i);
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

// Add RaycastObject methods
static VALUE raycastObjectAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastObjectType, nullptr);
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

RB_METHOD_GUARD(RaycastObjectToString){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
		
	return rb_str_new_cstr(o->toString().c_str());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectEquals){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	RaycastObject *obj;
	if (NIL_P(value))
		obj = nullptr;
	else if (rb_typeddata_is_kind_of(value, &RaycastObjectType))
		obj = getPrivateData<RaycastObject>(value);
	else
		return Qnil;
	
	return rb_bool_new(areEquivalent(o,obj));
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
		proxy->objRuby = wrapRaycast(o);
		o->textureProxy = TypedData_Wrap_Struct(rb_cRaycastObjectTextureMap, &RaycastObjectTextureMapType, proxy);
	}
	return o->textureProxy;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectSetTextures){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	VALUE textures;
	rb_get_args(argc, argv, "o", &textures RB_ARG_END);
	
    raycastObjectSetTexturesFromHash(o,1,textures);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectGetAudio){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	if (NIL_P(o->getAudioStates().rubyProxy)){
		RaycastObjectAudioList *proxy = new RaycastObjectAudioList();
		proxy->obj = o;
		proxy->objRuby = wrapRaycast(o);
		o->getAudioStates().rubyProxy = TypedData_Wrap_Struct(rb_cRaycastObjectAudioList, &RaycastObjectAudioListType, proxy);
	}
	return o->getAudioStates().rubyProxy;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectSetAudio){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
    raycastObjectSetAudioFromArray(o,1,arr);
    
    return *argv;
}
RB_METHOD_GUARD_END

// Save and load methods
RB_METHOD(RaycastObjectMarshalDump){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	return o->toMarshalArray();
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

// Add RaycastObjectTextureMap proxy methods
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

// Add RaycastObjectAudioList methods
static VALUE RaycastObjectAudioListAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastObjectAudioListType, nullptr);
}

RB_METHOD_GUARD(RaycastObjectAudioListGet){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	return wrapRaycast(o->obj->getAudioStates().getRuby(index));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListFirst){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	return wrapRaycast(o->obj->getAudioStates().first());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListLast){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	return wrapRaycast(o->obj->getAudioStates().last());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListSet){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index;
	VALUE value;
	rb_get_args(argc, argv, "io", &index, &value RB_ARG_END);
	
	RaycastAudioState *audio = 0;
	if (NIL_P(value))
		audio = nullptr;
	else
		audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
	
	o->obj->getAudioStates().setRuby(index, audio);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListAny){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	if (argc == 0){
		return rb_bool_new(!o->obj->getAudioStates().empty());
	} else {
		VALUE value;
		rb_get_args(argc, argv, "o", &value RB_ARG_END);
		
		RaycastAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
		return rb_bool_new(o->obj->getAudioStates().contains(audio));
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
	
	size_t index = o->obj->getAudioStates().indexOf(audio);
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
		
	size_t index = o->obj->getAudioStates().lastIndexOf(audio);
	if (index < 0)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListEmpty){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	return rb_bool_new(o->obj->getAudioStates().empty());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListClear){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	o->obj->getAudioStates().clear();
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListRemoveAt){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	RaycastAudioState *audio = o->obj->getAudioStates().removeRuby(index);
	return wrapRaycast(audio);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListRemove){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	RaycastAudioState *audio = 0;
	if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM)){
		return wrapRaycast(o->obj->getAudioStates().removeRuby(NUM2INT(value)));
	} else if (NIL_P(value)){
		audio = nullptr;
	} else if (rb_typeddata_is_kind_of(value, &RaycastAudioType)){
		audio = getPrivateData<RaycastAudioState>(value);
	} else {
		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Integer, RaycastAudio, or nil", rb_obj_classname(value));
	}

	return wrapRaycast(o->obj->getAudioStates().removeRuby(audio));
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
	
	return wrapRaycast(o->obj->getAudioStates().removeAllRuby(remove));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListPop){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	return wrapRaycast(o->obj->getAudioStates().pop());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListInsert){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index;
	VALUE obj;
	rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
	
	RaycastAudioState *audio;
	if (NIL_P(obj))
		audio = nullptr;
	else
		audio = getPrivateDataCheck<RaycastAudioState>(obj, RaycastAudioType);
	
	o->obj->getAudioStates().addRuby(index, audio);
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
	
	o->obj->getAudioStates().addRuby(audio);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListAdd){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index = o->obj->getAudioStates().size();
	VALUE obj;
	
	if (argc == 1)
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	else
		rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
	
	RaycastAudioState *audio;
	if (NIL_P(obj))
		audio = nullptr;
	else
		audio = getPrivateDataCheck<RaycastAudioState>(obj, RaycastAudioType);
	
	o->obj->getAudioStates().addRuby(index,audio);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListToArray){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	VALUE arr = rb_ary_new();
	for (size_t i = 0; i < o->obj->getAudioStates().size(); i++){
		rb_ary_push(arr, wrapRaycast(o->obj->getAudioStates().get(i)));
	}
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListToString){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	std::string str = "[";
	for (size_t i = 0; i < o->obj->getAudioStates().size(); i++){
		if (i != 0)
			str += ", ";
		str += o->obj->getAudioStates().get(i)->toString();
	}
	str += "]";
	return rb_str_new_cstr(str.c_str());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListSize){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	return rb_fix_new(o->obj->getAudioStates().size());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAudioListAddAll){
	RB_UNUSED_PARAM;
	RaycastObjectAudioList *o = getPrivateData<RaycastObjectAudioList>(self);
	
	int index = o->obj->getAudioStates().size();
	VALUE arr;
	int arrayArg = (argc == 2) ? 2 : 1;
	if (argc == 2){
		rb_get_args(argc, argv, "io", &index, &arr RB_ARG_END);
	} else {
		rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	}
	
	if (RB_TYPE_P(arr, T_ARRAY)){
		long len = RARRAY_LEN(arr);
		
		o->obj->getAudioStates().reserve(o->obj->getAudioStates().size()+len);
		for (long i = 0; i < len; i++, index++){
			RaycastAudioState *audio = 0;
			VALUE value = rb_ary_entry(arr,i);
			if (NIL_P(value))
				audio = nullptr;
			else
				audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
			o->obj->getAudioStates().addRuby(index, audio);
		}
	} else if (rb_typeddata_is_kind_of(arr, &RaycastObjectAudioListType)){
		RaycastObjectAudioList* proxy = getPrivateData<RaycastObjectAudioList>(arr);

		if (o->obj == proxy->obj){
			std::vector<RaycastAudioState*> list;
			for (size_t i = 0; i < o->obj->getAudioStates().size(); i++)
				list.push_back(o->obj->getAudioStates().get(i));
			o->obj->getAudioStates().addAllRuby(index, list);
		} else {
			o->obj->getAudioStates().addAllRuby(proxy->obj->getAudioStates());
		}
	} else {
		throw Exception(Exception::TypeError, "Argument %d is %s, expected either Array or RaycastObjectAudioList", arrayArg, rb_obj_classname(arr));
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

void raycastObjectBindingsInit(){
    // Register the RaycastObject class and methods
	rb_cRaycastObject = rb_define_class("RaycastObject", rb_cObject);
	rb_define_alloc_func(rb_cRaycastObject, raycastObjectAllocate);
	
	rb_cRaycastObjectTextureMap = rb_define_class("RaycastObjectTextureMap", rb_cObject);
	rb_define_alloc_func(rb_cRaycastObjectTextureMap, RaycastObjectTextureMapAllocate);
	
	rb_cRaycastObjectAudioList = rb_define_class("RaycastObjectAudioList", rb_cObject);
	rb_define_alloc_func(rb_cRaycastObjectAudioList, RaycastObjectAudioListAllocate);

	_rb_define_method(rb_cRaycastObject,"initialize",RaycastObjectInitialize);
	_rb_define_method(rb_cRaycastObject,"x",RaycastObjectGetX);
	_rb_define_method(rb_cRaycastObject,"x=",RaycastObjectSetX);
	_rb_define_method(rb_cRaycastObject,"y",RaycastObjectGetY);
	_rb_define_method(rb_cRaycastObject,"y=",RaycastObjectSetY);
	_rb_define_method(rb_cRaycastObject,"map_x",RaycastObjectGetMapX);
	_rb_define_method(rb_cRaycastObject,"map_y",RaycastObjectGetMapY);
	
	_rb_define_method(rb_cRaycastObject,"dir_x",RaycastObjectGetDirX);
	_rb_define_method(rb_cRaycastObject,"dir_x=",RaycastObjectSetDirX);
	_rb_define_method(rb_cRaycastObject,"dir_y",RaycastObjectGetDirY);
	_rb_define_method(rb_cRaycastObject,"dir_y=",RaycastObjectSetDirY);
	_rb_define_method(rb_cRaycastObject,"dir",RaycastObjectGetDir);
	_rb_define_method(rb_cRaycastObject,"dir_rad",RaycastObjectGetDirRad);
	_rb_define_method(rb_cRaycastObject,"dir_rad=",RaycastObjectSetDirRad);
	_rb_define_method(rb_cRaycastObject,"dir_angle",RaycastObjectGetDirAngle);
	_rb_define_method(rb_cRaycastObject,"dir_angle=",RaycastObjectSetDirAngle);
	_rb_define_method(rb_cRaycastObject,"rotate",RaycastObjectRotate);
	
	_rb_define_method(rb_cRaycastObject,"active?",RaycastObjectGetActive);
	_rb_define_method(rb_cRaycastObject,"active?=",RaycastObjectSetActive);
	_rb_define_method(rb_cRaycastObject,"red_channel?",RaycastObjectGetRedChannel);
	_rb_define_method(rb_cRaycastObject,"red_channel=",RaycastObjectSetRedChannel);
	_rb_define_method(rb_cRaycastObject,"green_channel?",RaycastObjectGetGreenChannel);
	_rb_define_method(rb_cRaycastObject,"green_channel=",RaycastObjectSetGreenChannel);
	_rb_define_method(rb_cRaycastObject,"blue_channel?",RaycastObjectGetBlueChannel);
	_rb_define_method(rb_cRaycastObject,"blue_channel=",RaycastObjectSetBlueChannel);
	_rb_define_method(rb_cRaycastObject,"inverted?",RaycastObjectGetInverted);
	_rb_define_method(rb_cRaycastObject,"inverted=",RaycastObjectSetInverted);
	_rb_define_method(rb_cRaycastObject,"rotated?",RaycastObjectGetRotated);
	_rb_define_method(rb_cRaycastObject,"rotated=",RaycastObjectSetRotated);
	_rb_define_method(rb_cRaycastObject,"xor_mode?",RaycastObjectGetXorMode);
	_rb_define_method(rb_cRaycastObject,"xor_mode=",RaycastObjectSetXorMode);
	_rb_define_method(rb_cRaycastObject,"negated?",RaycastObjectGetNegated);
	_rb_define_method(rb_cRaycastObject,"negated=",RaycastObjectSetNegated);
	
	_rb_define_method(rb_cRaycastObject,"radius",RaycastObjectGetRadius);
	_rb_define_method(rb_cRaycastObject,"radius=",RaycastObjectSetRadius);
	_rb_define_method(rb_cRaycastObject,"texture",RaycastObjectGetTexture);
	_rb_define_method(rb_cRaycastObject,"texture=",RaycastObjectSetTexture);
	_rb_define_method(rb_cRaycastObject,"frame",RaycastObjectGetFrame);
	_rb_define_method(rb_cRaycastObject,"frame=",RaycastObjectSetFrame);
	_rb_define_method(rb_cRaycastObject,"textures",RaycastObjectGetTextures);
	// _rb_define_method(rb_cRaycastObject,"textures=",RaycastObjectSetTextures);
	_rb_define_method(rb_cRaycastObject,"opacity",RaycastObjectGetOpacity);
	_rb_define_method(rb_cRaycastObject,"opacity=",RaycastObjectSetOpacity);
	_rb_define_method(rb_cRaycastObject,"z",RaycastObjectGetZ);
	_rb_define_method(rb_cRaycastObject,"z=",RaycastObjectSetZ);
	
	_rb_define_method(rb_cRaycastObject,"scale_x",RaycastObjectGetScaleX);
	_rb_define_method(rb_cRaycastObject,"scale_x=",RaycastObjectSetScaleX);
	_rb_define_method(rb_cRaycastObject,"scale_y",RaycastObjectGetScaleY);
	_rb_define_method(rb_cRaycastObject,"scale_y=",RaycastObjectSetScaleY);
	_rb_define_method(rb_cRaycastObject,"scale=",RaycastObjectSetScale);
	_rb_define_method(rb_cRaycastObject,"flipped_horizontally?",RaycastObjectGetHorizFlipped);
	_rb_define_method(rb_cRaycastObject,"flipped_vertically?",RaycastObjectGetVertFlipped);
	
	_rb_define_method(rb_cRaycastObject,"hsl",RaycastObjectGetHSL);
	_rb_define_method(rb_cRaycastObject,"hsl=",RaycastObjectSetHSL);
	_rb_define_method(rb_cRaycastObject,"set_hsl",RaycastObjectSetHSL2);
	
	_rb_define_method(rb_cRaycastObject,"audio",RaycastObjectGetAudio);
    // _rb_define_method(rb_cRaycastObject,"audio=",RaycastObjectSetAudio);

	_rb_define_method(rb_cRaycastObject,"inspect",RaycastObjectToString);
	_rb_define_method(rb_cRaycastObject,"to_s",RaycastObjectToString);
	_rb_define_method(rb_cRaycastObject,"==",RaycastObjectEquals);

    // Save and load methods
    _rb_define_method(rb_cRaycastObject,"marshal_dump",RaycastObjectMarshalDump);
	_rb_define_method(rb_cRaycastObject,"marshal_load",RaycastObjectMarshalLoad);
	
	// Add the RaycastObject texture proxy
	_rb_define_method(rb_cRaycastObjectTextureMap,"[]",RaycastObjectTextureMapGet);
	_rb_define_method(rb_cRaycastObjectTextureMap,"[]=",RaycastObjectTextureMapSet);
//	_rb_define_method(rb_cRaycastObjectTextureMap,"==",RaycastObjectTextureMapEquals);
	_rb_define_method(rb_cRaycastObjectTextureMap,"store",RaycastObjectTextureMapSet);
	_rb_define_method(rb_cRaycastObjectTextureMap,"size",RaycastObjectTextureMapSize);
	_rb_define_method(rb_cRaycastObjectTextureMap,"length",RaycastObjectTextureMapSize);
	_rb_define_method(rb_cRaycastObjectTextureMap,"has_value?",RaycastObjectTextureMapHasValue);
	_rb_define_method(rb_cRaycastObjectTextureMap,"value?",RaycastObjectTextureMapHasValue);
	_rb_define_method(rb_cRaycastObjectTextureMap,"include?",RaycastObjectTextureMapHasKey);
	_rb_define_method(rb_cRaycastObjectTextureMap,"key?",RaycastObjectTextureMapHasKey);
	_rb_define_method(rb_cRaycastObjectTextureMap,"has_key?",RaycastObjectTextureMapHasKey);
	_rb_define_method(rb_cRaycastObjectTextureMap,"member?",RaycastObjectTextureMapHasKey);
	_rb_define_method(rb_cRaycastObjectTextureMap,"keys",RaycastObjectTextureMapKeys);
	_rb_define_method(rb_cRaycastObjectTextureMap,"values",RaycastObjectTextureMapValues);
	_rb_define_method(rb_cRaycastObjectTextureMap,"inspect",RaycastObjectTextureMapToString);
	_rb_define_method(rb_cRaycastObjectTextureMap,"to_s",RaycastObjectTextureMapToString);
	_rb_define_method(rb_cRaycastObjectTextureMap,"remove",RaycastObjectTextureMapRemove);
	_rb_define_method(rb_cRaycastObjectTextureMap,"delete",RaycastObjectTextureMapRemove);
	_rb_define_method(rb_cRaycastObjectTextureMap,"to_hash",RaycastObjectTextureMapToHash);
	_rb_define_method(rb_cRaycastObjectTextureMap,"to_h",RaycastObjectTextureMapToHash);
	_rb_define_method(rb_cRaycastObjectTextureMap,"key",RaycastObjectTextureMapKey);
	_rb_define_method(rb_cRaycastObjectTextureMap,"merge",RaycastObjectTextureMapMerge);
	_rb_define_method(rb_cRaycastObjectTextureMap,"merge!",RaycastObjectTextureMapPutAll);
	_rb_define_method(rb_cRaycastObjectTextureMap,"update",RaycastObjectTextureMapPutAll);
	_rb_define_method(rb_cRaycastObjectTextureMap,"clear",RaycastObjectTextureMapClear);
	_rb_define_method(rb_cRaycastObjectTextureMap,"empty?",RaycastObjectTextureMapEmpty);
	_rb_define_method(rb_cRaycastObjectTextureMap,"any?",RaycastObjectTextureMapAny);
	
	// Add the RaycastObject audio proxy
	_rb_define_method(rb_cRaycastObjectAudioList,"[]",RaycastObjectAudioListGet);
	_rb_define_method(rb_cRaycastObjectAudioList,"at",RaycastObjectAudioListGet);
	_rb_define_method(rb_cRaycastObjectAudioList,"[]=",RaycastObjectAudioListSet);
//	_rb_define_method(rb_cRaycastObjectAudioList,"==",RaycastObjectAudioListEquals);
	_rb_define_method(rb_cRaycastObjectAudioList,"size",RaycastObjectAudioListSize);
	_rb_define_method(rb_cRaycastObjectAudioList,"length",RaycastObjectAudioListSize);
	_rb_define_method(rb_cRaycastObjectAudioList,"first",RaycastObjectAudioListFirst);
	_rb_define_method(rb_cRaycastObjectAudioList,"last",RaycastObjectAudioListLast);
	_rb_define_method(rb_cRaycastObjectAudioList,"to_a",RaycastObjectAudioListToArray);
	_rb_define_method(rb_cRaycastObjectAudioList,"to_ary",RaycastObjectAudioListToArray);
	_rb_define_method(rb_cRaycastObjectAudioList,"to_s",RaycastObjectAudioListToString);
	_rb_define_method(rb_cRaycastObjectAudioList,"inspect",RaycastObjectAudioListToString);
	_rb_define_method(rb_cRaycastObjectAudioList,"pop",RaycastObjectAudioListPop);
	_rb_define_method(rb_cRaycastObjectAudioList,"any",RaycastObjectAudioListAny);
	_rb_define_method(rb_cRaycastObjectAudioList,"empty?",RaycastObjectAudioListEmpty);
	_rb_define_method(rb_cRaycastObjectAudioList,"clear",RaycastObjectAudioListClear);
	_rb_define_method(rb_cRaycastObjectAudioList,"delete_at",RaycastObjectAudioListRemoveAt);
	_rb_define_method(rb_cRaycastObjectAudioList,"delete",RaycastObjectAudioListDelete);
	_rb_define_method(rb_cRaycastObjectAudioList,"remove",RaycastObjectAudioListRemove);
	_rb_define_method(rb_cRaycastObjectAudioList,"find_index",RaycastObjectAudioListIndexOf);
	_rb_define_method(rb_cRaycastObjectAudioList,"index",RaycastObjectAudioListIndexOf);
	_rb_define_method(rb_cRaycastObjectAudioList,"index_of",RaycastObjectAudioListIndexOf);
	_rb_define_method(rb_cRaycastObjectAudioList,"last_index_of",RaycastObjectAudioListLastIndexOf);
	_rb_define_method(rb_cRaycastObjectAudioList,"rindex",RaycastObjectAudioListLastIndexOf);
	_rb_define_method(rb_cRaycastObjectAudioList,"add",RaycastObjectAudioListAdd);
	_rb_define_method(rb_cRaycastObjectAudioList,"push",RaycastObjectAudioListAppend);
	_rb_define_method(rb_cRaycastObjectAudioList,"append",RaycastObjectAudioListAppend);
	_rb_define_method(rb_cRaycastObjectAudioList,"insert",RaycastObjectAudioListInsert);
	_rb_define_method(rb_cRaycastObjectAudioList,"add_all",RaycastObjectAudioListAddAll);


}