#include "raycast-binding-types.h"

VALUE rb_cRaycastAudioManagerType = Qnil;

// Add RaycastAudioManager class
static void raycastAudioManagerMark(void *ptr){
	RaycastAudioManager *obj = static_cast<RaycastAudioManager*>(ptr);
	if (obj){
        if (obj->getLevel() && !NIL_P(obj->getLevel()->rubySelf))
			rb_gc_mark(obj->getLevel()->rubySelf);
	}
}

static void raycastAudioManagerFree(void *ptr){
	delete static_cast<RaycastAudioManager*>(ptr);
}

const rb_data_type_t RaycastAudioManagerType = {
	"RaycastAudioManager",
	{
		raycastAudioManagerMark,
		raycastAudioManagerFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastAudioManager methods
static VALUE raycastAudioManagerAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastAudioManagerType, nullptr);
}

RB_METHOD_GUARD(raycastAudioManagerInitialize){
	RaycastAudioManager *o = 0;
	
	VALUE lvl;
    double volume = 100.0;
	rb_get_args(argc, argv, "o|f", &lvl, &volume RB_ARG_END);
	
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(lvl, RaycastLevelDataType);
	
	GFX_GUARD_EXC(o = new RaycastAudioManager(level,volume););
	
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastAudioManagerGetLevel){
	RB_UNUSED_PARAM;
	RaycastAudioManager *o = getPrivateData<RaycastAudioManager>(self);
	
	RaycastLevelData *level = 0;
	GFX_GUARD_EXC(level = o->getLevel(););
	
	return wrapRaycast(level);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastAudioManagerSetLevel){
	RB_UNUSED_PARAM;
	RaycastAudioManager *o = getPrivateData<RaycastAudioManager>(self);
	
	VALUE lvl;
	rb_get_args(argc, argv, "o", &lvl RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(lvl, RaycastLevelDataType);
	
	GFX_GUARD_EXC(o->setLevel(level););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastAudioManagerGetVolume){
	RB_UNUSED_PARAM;
	RaycastAudioManager *o = getPrivateData<RaycastAudioManager>(self);
	
	double volume = 0;
	GFX_GUARD_EXC(volume = o->getVolume(););
	
	return rb_fix_new(volume);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastAudioManagerSetVolume){
	RB_UNUSED_PARAM;
	RaycastAudioManager *o = getPrivateData<RaycastAudioManager>(self);
	
	double volume;
	rb_get_args(argc, argv, "f", &volume RB_ARG_END);
	
	GFX_GUARD_EXC(o->setVolume(volume););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastAudioManagerCacheAudio){
	RB_UNUSED_PARAM;
	RaycastAudioManager *o = getPrivateData<RaycastAudioManager>(self);
	
    if (argc == 0){
        o->cache();
    } else {
        VALUE obj;
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
		
		if (rb_typeddata_is_kind_of(obj, &RaycastAudioType)){
			RaycastAudioState *audio = getPrivateData<RaycastAudioState>(obj);
			o->cache(*audio);
		} else if (RB_TYPE_P(obj, T_STRING)){
			o->cache(std::string(RSTRING_PTR(obj), RSTRING_LEN(obj)));
		} else {
            rb_raise(rb_eTypeError, "Argument 1 is %s, expected either String or RaycastAudio", rb_obj_classname(obj));
        }
    }
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastAudioManagerIsCached){
	RB_UNUSED_PARAM;
	RaycastAudioManager *o = getPrivateData<RaycastAudioManager>(self);
	
    VALUE obj;
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);

    if (rb_typeddata_is_kind_of(obj, &RaycastAudioType)){
        RaycastAudioState *audio = getPrivateData<RaycastAudioState>(obj);
        return rb_bool_new(o->isCached(*audio));
    } else if (RB_TYPE_P(obj, T_STRING)){
        return rb_bool_new(o->isCached(std::string(RSTRING_PTR(obj), RSTRING_LEN(obj))));
    }
		
	return Qfalse;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastAudioManagerUpdate){
	RB_UNUSED_PARAM;
	RaycastAudioManager *o = getPrivateData<RaycastAudioManager>(self);
	
	double delta = 0.0;
    VALUE vol = Qnil;
	rb_get_args(argc, argv, "|fo", &delta, &vol RB_ARG_END);
    
	if (NIL_P(vol)){
        GFX_GUARD_EXC(o->update(delta););
    } else if (RB_FLOAT_TYPE_P(vol) || FIXNUM_P(vol) || RB_TYPE_P(vol, T_BIGNUM)){
        GFX_GUARD_EXC(o->update(delta,NUM2DBL(vol)););
    } else {
        throw Exception(Exception::TypeError, "Argument 2 is %s, expected Float or Nil", rb_obj_classname(vol));
    }
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastAudioManagerRestore){
	RB_UNUSED_PARAM;
	RaycastAudioManager *o = getPrivateData<RaycastAudioManager>(self);
	
	GFX_GUARD_EXC(o->restore(););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastAudioManagerStopAll){
	RB_UNUSED_PARAM;
	RaycastAudioManager *o = getPrivateData<RaycastAudioManager>(self);
	
	GFX_GUARD_EXC(o->stopAll(););
		
	return *argv;
}
RB_METHOD_GUARD_END

void raycastAudioManagerBindingsInit(){
    // Register the RaycastAudioManager class and methods
	VALUE rb_cRaycastAudioManager = rb_define_class("RaycastAudioManager", rb_cObject);
	rb_define_alloc_func(rb_cRaycastAudioManager, raycastAudioManagerAllocate);

    disposableBindingInit<RaycastAudioManager>(rb_cRaycastAudioManager);

    _rb_define_method(rb_cRaycastAudioManager,"initialize",raycastAudioManagerInitialize);

    _rb_define_method(rb_cRaycastAudioManager,"level",raycastAudioManagerGetLevel);
	_rb_define_method(rb_cRaycastAudioManager,"level=",raycastAudioManagerSetLevel);
    _rb_define_method(rb_cRaycastAudioManager,"volume",raycastAudioManagerGetVolume);
	_rb_define_method(rb_cRaycastAudioManager,"volume=",raycastAudioManagerSetVolume);

    _rb_define_method(rb_cRaycastAudioManager,"cache",raycastAudioManagerCacheAudio);
    _rb_define_method(rb_cRaycastAudioManager,"cached?",raycastAudioManagerIsCached);

    _rb_define_method(rb_cRaycastAudioManager,"update",raycastAudioManagerUpdate);
    _rb_define_method(rb_cRaycastAudioManager,"restore",raycastAudioManagerRestore);
    _rb_define_method(rb_cRaycastAudioManager,"stop_all",raycastAudioManagerStopAll);
}