#include "raycast-binding-types.h"

VALUE rb_cRaycastObject = Qnil;

static int addTexturesToObject(VALUE key, VALUE value, VALUE arg){
	RaycastObject *obj = reinterpret_cast<RaycastObject*>(arg);
	
	// Check the values provided
	std::string k = getSymbolOrStringKey(key);
	RaycastSpritePath* v = getPathFromHashValue(value);
	
	obj->getTextures().put(k,v);
	
	return ST_CONTINUE;
}

static int addAudioToObject(VALUE key, VALUE value, VALUE arg){
	RaycastObject *obj = reinterpret_cast<RaycastObject*>(arg);
	
	// Check the values provided
	std::string k = getSymbolOrStringKey(key);
	RaycastAudioState* audio = nullptr;
	if (!NIL_P(value))
		audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
	
	obj->getAudioStates().put(k, audio);
	
	return ST_CONTINUE;
}

void RaycastObject::initFromArray(VALUE arr, const char* type, int minLength){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < minLength)
		rb_raise(rb_eArgError, "Corrupted %s marshal data", type);
	
	VALUE data = rb_ary_entry(arr, 0);
	Check_Type(data, T_ARRAY);
	
	if (RARRAY_LEN(data) < 14)
		rb_raise(rb_eArgError, "Corrupted %s marshal data", type);
	
	x = NUM2DBL(rb_ary_entry(data, 0));
	y = NUM2DBL(rb_ary_entry(data, 1));
	dir.x = NUM2DBL(rb_ary_entry(data, 2));
	dir.y = NUM2DBL(rb_ary_entry(data, 3));
	flags = NUM2INT(rb_ary_entry(data, 4));
	radius = NUM2DBL(rb_ary_entry(data, 5));
	VALUE tex = rb_ary_entry(data, 6);
	if (NIL_P(tex))
		texture = nullptr;
	else{
		Check_Type(tex, T_STRING);
		texture = new std::string(RSTRING_PTR(tex), RSTRING_LEN(tex));
	}
	
	tex = rb_ary_entry(data, 7);
	Check_Type(tex, T_HASH);
	long len = RHASH_SIZE(tex);
	if (len > 0){
		textures.reserve(len);
		rb_hash_foreach(tex,addTexturesToObject,reinterpret_cast<VALUE>(this));
	}
	
	frame = NUM2INT(rb_ary_entry(data, 8));
	opacity = NUM2DBL(rb_ary_entry(data, 9));
	scaleX = NUM2DBL(rb_ary_entry(data, 10));
	scaleY = NUM2DBL(rb_ary_entry(data, 11));
	z = NUM2DBL(rb_ary_entry(data, 12));
	setHSL(*getPrivateDataCheck<ShiftHSL>(rb_ary_entry(data, 13), ShiftHSLType));
	
	VALUE audio = rb_ary_entry(data, 14);
	long aLen = RHASH_SIZE(audio);
	if (aLen > 0){
		audioStates.reserve(aLen);
		rb_hash_foreach(audio,addAudioToObject,reinterpret_cast<VALUE>(this));
	}
}

RaycastObject::RaycastObject(VALUE arr) : RaycastObject(){
	initFromArray(arr,"RaycastObject",1);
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
	if (texture)
		rb_ary_push(data, rb_str_new_cstr(texture->c_str()));
	else
		rb_ary_push(data, Qnil);
	VALUE tex = rb_hash_new();
	for (auto it = textures.begin(); it != textures.end(); ++it){
		VALUE key = rb_str_new_cstr(it->first.c_str());
		VALUE val = wrapRaycast(it->second);
		rb_hash_aset(tex,key,val);
	}
	rb_ary_push(data, tex);
	rb_ary_push(data, rb_fix_new(frame));
	rb_ary_push(data, rb_float_new(opacity));
	rb_ary_push(data, rb_float_new(scaleX));
	rb_ary_push(data, rb_float_new(scaleY));
	rb_ary_push(data, rb_float_new(z));
	rb_ary_push(data, wrapObject(new ShiftHSL(hsl), ShiftHSLType));
	
	VALUE audio = rb_hash_new();
	for (auto it = audioStates.begin(); it != audioStates.end(); ++it){
		VALUE key = rb_str_new_cstr(it->first.c_str());
		VALUE val = wrapRaycast(it->second);
		rb_hash_aset(audio, key, val);
	}
	rb_ary_push(data, audio);
	
	rb_ary_push(arr, data);
	
	return arr;
}

void RaycastObject::setHSL(double h, double s, double l){
	hsl.set(h,s,l);

	if (!NIL_P(hslRuby)){
		ShiftHSL *wrapped = getPrivateDataCheck<ShiftHSL>(hslRuby, ShiftHSLType);
		hslCon.block();
		wrapped->set(h, s, l);
		hslCon.unblock();
	}
}

struct RubyThinkArgs{
	VALUE receiver;
	ID methodID;
	VALUE argv[4];
};

static VALUE callRubyThinkCallback(VALUE arg){
	RubyThinkArgs* args = reinterpret_cast<RubyThinkArgs*>(arg);
	return rb_funcallv(args->receiver, args->methodID, 4, args->argv);
}

int RaycastObject::think(RaycastLevel &level, double delta, double currTime, bool paused){
	if (NIL_P(rubySelf))
		thinkBase(level,delta,currTime,paused);
	else{
		static ID idThink = rb_intern("think");

		RubyThinkArgs args;
		args.receiver = rubySelf;
		args.methodID = idThink;
		args.argv[0] = wrapRaycast(&level);
		args.argv[1] = rb_float_new(delta);
		args.argv[2] = rb_float_new(currTime);
		args.argv[3] = rb_bool_new(paused);

		int state = 0;
		rb_protect(callRubyThinkCallback, reinterpret_cast<VALUE>(&args), &state);

		return state;
	}
	return 0;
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

void raycastObjectSetTexturesFromHash(RaycastObject* obj, int argIndex, VALUE hash, bool canBeNil, const char* additionalTypes){
    if (rb_typeddata_is_kind_of(hash, &RaycastObjectProxyMapType)){
		RaycastObjectProxyMap* proxy = getPrivateData<RaycastObjectProxyMap>(hash);
		if (proxy->type != 0)
			throw Exception(Exception::TypeError, "Argument %d is wrong RaycastObjectProxyMap type, expected sprite textures and got audio", argIndex);
        if (obj != proxy->obj){
            obj->getTextures().clear();
            obj->getTextures().putAll(proxy->obj->getTextures());
        }
	} else if (RB_TYPE_P(hash, T_HASH)){
		long len = RHASH_SIZE(hash);
        obj->getTextures().clear();
		if (len > 0){
			obj->getTextures().reserve(len);
			rb_hash_foreach(hash,addTexturesToObject,reinterpret_cast<VALUE>(obj));
		}
	} else if (NIL_P(hash)){
		if (!canBeNil)
			throw Exception(Exception::TypeError, "Argument %d is %s, expected either %sHash or RaycastObjectProxyMap", argIndex, rb_obj_classname(hash), additionalTypes);
    } else
        throw Exception(Exception::TypeError, "Argument %d is %s, expected either %sHash, RaycastObjectProxyMap, or nil", argIndex, rb_obj_classname(hash), additionalTypes);
}

void raycastObjectSetAudioFromHash(RaycastObject* obj, int argIndex, VALUE hash, bool canBeNil, const char* additionalTypes){
	if (rb_typeddata_is_kind_of(hash, &RaycastObjectProxyMapType)){
		RaycastObjectProxyMap* proxy = getPrivateData<RaycastObjectProxyMap>(hash);
		if (proxy->type != 1)
			throw Exception(Exception::TypeError, "Argument %d is wrong RaycastObjectProxyMap type, expected audio and got sprite textures", argIndex);
        if (obj != proxy->obj){
            obj->getAudioStates().clear();
            obj->getAudioStates().putAll(proxy->obj->getAudioStates());
        }
	} else if (RB_TYPE_P(hash, T_HASH)){
		long len = RHASH_SIZE(hash);
        obj->getAudioStates().clear();
		if (len > 0){
			obj->getAudioStates().reserve(len);
			rb_hash_foreach(hash,addAudioToObject,reinterpret_cast<VALUE>(obj));
		}
	} else if (NIL_P(hash)){
		if (!canBeNil)
			throw Exception(Exception::TypeError, "Argument %d is %s, expected either %sHash or RaycastObjectProxyMap", argIndex, rb_obj_classname(hash), additionalTypes);
    } else
        throw Exception(Exception::TypeError, "Argument %d is %s, expected either %sHash, RaycastObjectProxyMap, or nil", argIndex, rb_obj_classname(hash), additionalTypes);
}

// Define the structure for RaycastObject

// Add RaycastObject

void raycastObjectMark(void *ptr){
	RaycastObject *o = static_cast<RaycastObject*>(ptr);
	if (o){
		if (!NIL_P(o->getTextures().rubyProxy))
			rb_gc_mark(o->getTextures().rubyProxy);
		for (auto it = o->getTextures().begin(); it != o->getTextures().end(); ++it){
			if (it->second && !NIL_P(it->second->rubySelf))
				rb_gc_mark(it->second->rubySelf);
		}
		if (!NIL_P(o->getAudioStates().rubyProxy))
			rb_gc_mark(o->getAudioStates().rubyProxy);
		for (auto it = o->getAudioStates().begin(); it != o->getAudioStates().end(); ++it){
			if (it->second && !NIL_P(it->second->rubySelf))
				rb_gc_mark(it->second->rubySelf);
		}
		if (!NIL_P(o->hslRuby))
			rb_gc_mark(o->hslRuby);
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
		double r = 0.25;
		VALUE texture = Qnil;
		VALUE texHash = Qnil;
		VALUE audioHash = Qnil;
		
		rb_get_args(argc, argv, "ff|ffooo", &x, &y, &dir, &r, &texture, &texHash, &audioHash RB_ARG_END);

		std::string* tex = nullptr;
		if (!NIL_P(texture)){
			Check_Type(texture, T_STRING);
			tex = new std::string(RSTRING_PTR(texture), RSTRING_LEN(texture));
		}
		obj = new RaycastObject(x,y,dir,r,tex);
		
		raycastObjectSetTexturesFromHash(obj, 6, texHash);
		raycastObjectSetAudioFromHash(obj, 7, audioHash);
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
DEF_PROP(RaycastObject, double, AnimationMultiplier, float, rb_float_new);
DEF_PROP(RaycastObject, bool, XorMode, bool, rb_bool_new);
DEF_PROP(RaycastObject, bool, Negated, bool, rb_bool_new);
DEF_PROP(RaycastObject, bool, Collision, bool, rb_bool_new);
DEF_PROP(RaycastObject, bool, Animated, bool, rb_bool_new);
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
	
	std::string* texture = o->getTexture();
	
	if (!texture)
		return Qnil;
	return rb_str_new_cstr(texture->c_str());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectSetTexture){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	VALUE texture;
	rb_get_args(argc, argv, "o", &texture RB_ARG_END);
	
	std::string* t = nullptr;
	if (!NIL_P(texture)){
		Check_Type(texture, T_STRING);
		t = new std::string(RSTRING_PTR(texture), RSTRING_LEN(texture));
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
	
	return rb_sprintf("#<%s:%p x=%.6g, y=%.6g, dir=(%.6g, %.6g, rad=%.6g), active=%s>",
		rb_obj_classname(self), reinterpret_cast<void*>(self),
		o->getX(), o->getY(), o->getDirX(), o->getDirY(), o->getDirRad(), boolToString(o->getActive()).c_str());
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
		ShiftHSL *copy = new ShiftHSL(o->getHSL());
		o->bindHSL(copy);
		o->hslRuby = wrapObject(copy, ShiftHSLType);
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

VALUE getRaycastObjectProxyMap(RaycastObject* obj, int type){
	RaycastObjectProxyMap *proxy = new RaycastObjectProxyMap();
	proxy->obj = obj;
	proxy->objRuby = wrapRaycast(obj);
	proxy->type = type;
	return TypedData_Wrap_Struct(rb_cRaycastObjectProxyMap, &RaycastObjectProxyMapType, proxy);
}

RB_METHOD_GUARD(RaycastObjectGetTextures){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	if (NIL_P(o->getTextures().rubyProxy)){
		o->getTextures().rubyProxy = getRaycastObjectProxyMap(o,0);
	}
	return o->getTextures().rubyProxy;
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
		o->getAudioStates().rubyProxy = getRaycastObjectProxyMap(o, 1);
	}
	return o->getAudioStates().rubyProxy;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectSetAudio){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
    raycastObjectSetAudioFromHash(o,1,arr);
    
    return *argv;
}
RB_METHOD_GUARD_END


RB_METHOD_GUARD(RaycastObjectRaycast){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	VALUE levelObj;
	double dirX, dirY;
	double dist = -1;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "off|fi", &levelObj, &dirX, &dirY, &dist, &flags RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);

	return wrapRaycast(o->raycast(*level,dirX,dirY,dist,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectRaycastRad){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	VALUE levelObj;
	double rad;
	double dist = -1;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "of|fi", &levelObj, &rad, &dist, &flags RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);

	return wrapRaycast(o->raycastRad(*level,rad,dist,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectRaycastForward){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	VALUE levelObj;
	double dist = -1;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "o|fi", &levelObj, &dist, &flags RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);

	return wrapRaycast(o->raycastForward(*level,dist,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectRaycastToPoint){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	VALUE levelObj;
	double x,y;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "off|i", &levelObj, &x, &y, &flags RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);

	return wrapRaycast(o->raycastToPoint(*level,x,y,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectRaycastToObj){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	VALUE levelObj;
	VALUE objRuby;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "oo|i", &levelObj, &objRuby, &flags RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);
	RaycastObject *obj = getPrivateDataCheck<RaycastObject>(objRuby, RaycastObjectType);

	return wrapRaycast(o->raycastToPoint(*level,*obj,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectRaycastFromPoint){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	VALUE levelObj;
	double x,y,dirX,dirY;
	double dist = -1;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "offff|fi", &levelObj, &x, &y, &dirX, &dirY, &dist, &flags RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);

	return wrapRaycast(o->raycastFromPoint(*level,x,y,dirX,dirY,dist,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectRaycastToPlayer){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	VALUE levelObj;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "o|i", &levelObj, &flags RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(levelObj, RaycastLevelType);

	return wrapRaycast(o->raycastToPlayer(*level,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectIsFacing){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	if (argc == 1){
		VALUE objRuby;
		rb_get_args(argc, argv, "o", &objRuby RB_ARG_END);
		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(objRuby, RaycastObjectType);
		return rb_bool_new(o->isFacing(*obj));
	} else {
		double x, y;
		rb_get_args(argc, argv, "ff", &x, &y RB_ARG_END);
		return rb_bool_new(o->isFacing(x,y));
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectIsAtPosition){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	double x, y;
	rb_get_args(argc, argv, "ff", &x, &y RB_ARG_END);
	return rb_bool_new(o->isAtPosition(x,y));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectAddAnimOffset){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	if (argc == 0){
		o->addRandomAnimationOffset();
	} else{
		double off;
		rb_get_args(argc, argv, "f", &off RB_ARG_END);
		o->addAnimationOffset(off);
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectUpdateAnimation){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	double delta, time;
	rb_get_args(argc, argv, "ff", &delta, &time RB_ARG_END);
	o->updateAnimation(delta,time);

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectThink){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);

	VALUE lvl;
	double delta, time;
	bool paused = false;

	rb_get_args(argc, argv, "off|b", &lvl, &delta, &time, &paused RB_ARG_END);
	RaycastLevel *level = getPrivateDataCheck<RaycastLevel>(lvl, RaycastLevelType);
	o->thinkBase(*level,delta,time,paused);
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

void raycastObjectBindingsInit(){
    // Register the RaycastObject class and methods
	rb_cRaycastObject = rb_define_class("RaycastObject", rb_cObject);
	rb_define_alloc_func(rb_cRaycastObject, raycastObjectAllocate);

	_rb_define_method(rb_cRaycastObject,"initialize",RaycastObjectInitialize);
	_rb_define_method(rb_cRaycastObject,"x",RaycastObjectGetX);
	_rb_define_method(rb_cRaycastObject,"x=",RaycastObjectSetX);
	_rb_define_method(rb_cRaycastObject,"y",RaycastObjectGetY);
	_rb_define_method(rb_cRaycastObject,"y=",RaycastObjectSetY);
	_rb_define_method(rb_cRaycastObject,"map_x",RaycastObjectGetMapX);
	_rb_define_method(rb_cRaycastObject,"map_y",RaycastObjectGetMapY);
	_rb_define_method(rb_cRaycastObject,"is_at?",RaycastObjectIsAtPosition);
	_rb_define_method(rb_cRaycastObject,"is_at",RaycastObjectIsAtPosition);
	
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
	_rb_define_method(rb_cRaycastObject,"active=",RaycastObjectSetActive);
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
	_rb_define_method(rb_cRaycastObject,"collision?",RaycastObjectGetCollision);
	_rb_define_method(rb_cRaycastObject,"collision=",RaycastObjectSetCollision);
	_rb_define_method(rb_cRaycastObject,"animated?",RaycastObjectGetAnimated);
	_rb_define_method(rb_cRaycastObject,"animated=",RaycastObjectSetAnimated);
	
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

	_rb_define_method(rb_cRaycastObject,"animation_multiplier",RaycastObjectGetAnimationMultiplier);
	_rb_define_method(rb_cRaycastObject,"animation_multiplier=",RaycastObjectSetAnimationMultiplier);
	_rb_define_method(rb_cRaycastObject,"add_animation_offset",RaycastObjectAddAnimOffset);
	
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

	_rb_define_method(rb_cRaycastObject,"update_animation",RaycastObjectUpdateAnimation);
	_rb_define_method(rb_cRaycastObject,"think",RaycastObjectThink);

	// Raycast methods
	_rb_define_method(rb_cRaycastObject,"raycast",RaycastObjectRaycast);
	_rb_define_method(rb_cRaycastObject,"raycast_rad",RaycastObjectRaycastRad);
	_rb_define_method(rb_cRaycastObject,"raycast_forward",RaycastObjectRaycastForward);
	_rb_define_method(rb_cRaycastObject,"raycast_to_point",RaycastObjectRaycastToPoint);
	_rb_define_method(rb_cRaycastObject,"raycast_to_object",RaycastObjectRaycastToObj);
	_rb_define_method(rb_cRaycastObject,"raycast_to_player",RaycastObjectRaycastToPlayer);
	_rb_define_method(rb_cRaycastObject,"raycast_from_point",RaycastObjectRaycastFromPoint);
	_rb_define_method(rb_cRaycastObject,"facing?",RaycastObjectIsFacing);

    // Save and load methods
    _rb_define_method(rb_cRaycastObject,"marshal_dump",RaycastObjectMarshalDump);
	_rb_define_method(rb_cRaycastObject,"marshal_load",RaycastObjectMarshalLoad);
}