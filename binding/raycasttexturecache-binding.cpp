#include "raycast-binding-types.h"

VALUE rb_cRaycastTextureCache = Qnil;

// RaycastTextureCache proxy class
static void raycastTextureCacheMark(void *ptr){
	RaycastTextureCacheProxy *cache = static_cast<RaycastTextureCacheProxy*>(ptr);
	if (cache && !NIL_P(cache->renderRuby)){
		rb_gc_mark(cache->renderRuby);
	}
}

static void raycastTextureCacheFree(void *ptr){
	delete static_cast<RaycastTextureCacheProxy*>(ptr);
}

const rb_data_type_t RaycastTextureCacheType = {
	"RaycastTextureCache",
	{
		raycastTextureCacheMark,
		raycastTextureCacheFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add methods
static VALUE raycastTextureCacheAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastTextureCacheType, nullptr);
}

RB_METHOD_GUARD(RaycastTextureCacheGet){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
    return wrapRaycast(o->r->getTextures().get(index));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheFirst){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);

	return wrapRaycast(o->r->getTextures().first());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheLast){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);

	return wrapRaycast(o->r->getTextures().last());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheSet){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
    int index;
	VALUE texture;
	rb_get_args(argc, argv, "io", &index, &texture RB_ARG_END);
	RaycastCachedTexture* t = getTextureFromRuby(texture, 2);
	
    o->r->getTextures().add(t);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheAny){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	if (argc == 0){
		return rb_bool_new(!o->r->getTextures().empty());
	} else {
		VALUE value;
		rb_get_args(argc, argv, "o", &value RB_ARG_END);
		RaycastCachedTexture* t = getTextureFromRuby(value, 1, false);
        return rb_bool_new(o->r->getTextures().contains(t));
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheIndexOf){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
    RaycastCachedTexture* t = getTextureFromRuby(value, 1, false);
	
	size_t index = o->r->getTextures().indexOf(t);
	if (index < 0 || index >= o->r->getTextures().size())
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheLastIndexOf){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	RaycastCachedTexture* t = getTextureFromRuby(value, 1, false);
	
	size_t index = o->r->getTextures().lastIndexOf(t);
	if (index < 0 || index >= o->r->getTextures().size())
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheEmpty){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	return rb_bool_new(o->r->getTextures().empty());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheClear){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	o->r->getTextures().clear();
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheRemoveAt){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	RaycastCachedTexture* t = o->r->getTextures().removeRuby(index);
	return wrapRaycast(t);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheRemove){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM)){
		return wrapRaycast(o->r->getTextures().removeRuby(NUM2INT(value)));
    } else {
        RaycastCachedTexture* t = getTextureFromRuby(value, 1, false, true, "Integer, ");
        return wrapRaycast(o->r->getTextures().removeRuby(t));
    }
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheDelete){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	RaycastCachedTexture* t = getTextureFromRuby(value, 1, false);
	
	return wrapRaycast(o->r->getTextures().removeAllRuby(t));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCachePop){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	return wrapRaycast(o->r->getTextures().pop());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheInsert){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	int index;
	VALUE obj;
	rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
	RaycastCachedTexture* t = getTextureFromRuby(obj, 2);

	o->r->getTextures().addRuby(index, t);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheAppend){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	VALUE obj;
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	RaycastCachedTexture* t = getTextureFromRuby(obj, 1);
	
	o->r->getTextures().addRuby(t);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheAdd){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	int index = o->r->getTextures().size();
	VALUE obj;
	if (argc == 1)
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	else
		rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
    RaycastCachedTexture* t = getTextureFromRuby(obj, argc);
	
	o->r->getTextures().addRuby(index,t);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheToArray){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	VALUE arr = rb_ary_new();
	for (size_t i = 0; i < o->r->getTextures().size(); i++){
        rb_ary_push(arr, wrapRaycast(o->r->getTextures().get(i)));
	}
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheToString){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	std::string str = "[";
	for (size_t i = 0; i < o->r->getTextures().size(); i++){
		if (i != 0)
			str += ", ";
		str += rubyToString(wrapRaycast(o->r->getTextures().get(i)));
	}
	str += "]";
	return rb_str_new_cstr(str.c_str());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheSize){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	return rb_fix_new(o->r->getTextures().size());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheAddAll){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	
	size_t index = o->r->getTextures().size();
	VALUE arr;
	int arrayArg = (argc == 2) ? 2 : 1;
	if (argc == 2){
		rb_get_args(argc, argv, "io", &index, &arr RB_ARG_END);
	} else {
		rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	}
	
    Check_Type(arr, T_ARRAY);

    long len = RARRAY_LEN(arr);
    
    o->r->getTextures().reserve(o->r->getTextures().size()+len);
    for (long i = 0; i < len; i++, index++){
        RaycastCachedTexture* t = getTextureFromRuby(rb_ary_entry(arr, i), arrayArg);
        o->r->getTextures().addRuby(index, t);
    }
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheCreateVersion){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
	int index;
	double h,s,l;
	bool invert = false;
	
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
            ShiftHSL* hsl = getPrivateDataCheck<ShiftHSL>(arr, ShiftHSLType);
            h = hsl->hue;
            s = hsl->saturation;
            l = hsl->lightness;
		}
	} else {
		rb_get_args(argc, argv, "ifff|b", &index, &h, &s, &l, &invert RB_ARG_END);
	}
	
	RaycastCachedTexture* tex = o->r->getTextures().get(index);
	if (tex)
		tex->getPixels(h,s,l,invert);
	
	return *argv;
}
RB_METHOD_GUARD_END

//RB_METHOD_GUARD(RaycastTextureCacheEquals){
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

void raycastTextureCacheBindingsInit(){
    // Register the RaycastTextureCacheProxy class and methods
	rb_cRaycastTextureCache = rb_define_class("RaycastTextureCache", rb_cObject);
	rb_define_alloc_func(rb_cRaycastTextureCache, raycastTextureCacheAllocate);

    _rb_define_method(rb_cRaycastTextureCache,"[]",RaycastTextureCacheGet);
	_rb_define_method(rb_cRaycastTextureCache,"[]=",RaycastTextureCacheSet);
	_rb_define_method(rb_cRaycastTextureCache,"at",RaycastTextureCacheGet);
//	_rb_define_method(rb_cRaycastTextureCache,"==",RaycastTextureCacheEquals);
	_rb_define_method(rb_cRaycastTextureCache,"size",RaycastTextureCacheSize);
	_rb_define_method(rb_cRaycastTextureCache,"length",RaycastTextureCacheSize);
	_rb_define_method(rb_cRaycastTextureCache,"first",RaycastTextureCacheFirst);
	_rb_define_method(rb_cRaycastTextureCache,"last",RaycastTextureCacheLast);
	_rb_define_method(rb_cRaycastTextureCache,"to_a",RaycastTextureCacheToArray);
	_rb_define_method(rb_cRaycastTextureCache,"to_ary",RaycastTextureCacheToArray);
	_rb_define_method(rb_cRaycastTextureCache,"to_s",RaycastTextureCacheToString);
	_rb_define_method(rb_cRaycastTextureCache,"inspect",RaycastTextureCacheToString);
	_rb_define_method(rb_cRaycastTextureCache,"pop",RaycastTextureCachePop);
	_rb_define_method(rb_cRaycastTextureCache,"any",RaycastTextureCacheAny);
	_rb_define_method(rb_cRaycastTextureCache,"empty?",RaycastTextureCacheEmpty);
	_rb_define_method(rb_cRaycastTextureCache,"clear",RaycastTextureCacheClear);
	_rb_define_method(rb_cRaycastTextureCache,"delete_at",RaycastTextureCacheRemoveAt);
	_rb_define_method(rb_cRaycastTextureCache,"delete",RaycastTextureCacheDelete);
	_rb_define_method(rb_cRaycastTextureCache,"remove",RaycastTextureCacheRemove);
	_rb_define_method(rb_cRaycastTextureCache,"find_index",RaycastTextureCacheIndexOf);
	_rb_define_method(rb_cRaycastTextureCache,"index",RaycastTextureCacheIndexOf);
	_rb_define_method(rb_cRaycastTextureCache,"index_of",RaycastTextureCacheIndexOf);
	_rb_define_method(rb_cRaycastTextureCache,"last_index_of",RaycastTextureCacheLastIndexOf);
	_rb_define_method(rb_cRaycastTextureCache,"rindex",RaycastTextureCacheLastIndexOf);
	_rb_define_method(rb_cRaycastTextureCache,"add",RaycastTextureCacheAdd);
	_rb_define_method(rb_cRaycastTextureCache,"push",RaycastTextureCacheAppend);
	_rb_define_method(rb_cRaycastTextureCache,"append",RaycastTextureCacheAppend);
	_rb_define_method(rb_cRaycastTextureCache,"insert",RaycastTextureCacheInsert);
	_rb_define_method(rb_cRaycastTextureCache,"add_all",RaycastTextureCacheAddAll);
    _rb_define_method(rb_cRaycastTextureCache,"cache_version",RaycastTextureCacheCreateVersion);
    _rb_define_method(rb_cRaycastTextureCache,"cache",RaycastTextureCacheCreateVersion);
    _rb_define_method(rb_cRaycastTextureCache,"create",RaycastTextureCacheCreateVersion);
}