#include "raycast-binding-types.h"

VALUE rb_cRaycastTextureCache = Qnil;

// RaycastTextureCacheVector proxy class
RaycastTextureCache& RaycastTextureCacheProxy::getTextures(){
    switch(type){
        case 0:
            return r->getTextures();
        case 1:
            return r->getSprites();
    }
    return r->getTextures();
}

const RaycastTextureCache& RaycastTextureCacheProxy::getTextures() const{
    switch(type){
        case 0:
            return r->getTextures();
        case 1:
            return r->getSprites();
    }
    return r->getTextures();
}

VALUE wrapRaycast(RaycastCachedTexture* texture){
    if (texture){
        if (NIL_P(texture->rubySelf)){
            if (texture->isBitmap())
                texture->rubySelf = wrapObject(texture->bitmap,BitmapType);
            else if (texture->isColor())
                texture->rubySelf = wrapObject(&texture->color, ColorType);
        }
        return texture->rubySelf;
    }
	return Qnil;
}

RaycastCachedTexture* getBitmapTextureFromRuby(VALUE texture, int argIndex, bool canBeNil, const char* additionalTypes){
	if (rb_typeddata_is_kind_of(texture, &BitmapType)){
		Bitmap *bmp = getPrivateData<Bitmap>(texture);
		if (!bmp || bmp->isDisposed())
			rb_raise(rb_eRuntimeError, "Argument %d invalid, bitmap has been disposed", argIndex);
		return new RaycastCachedTexture(bmp, texture);
    } else if (canBeNil && NIL_P(texture)){
        return nullptr;
    } else if (canBeNil)
		rb_raise(rb_eTypeError, "Argument %d is %s, expected either %sBitmap or nil", argIndex, rb_obj_classname(texture),additionalTypes);
    else
        rb_raise(rb_eTypeError, "Argument %d is %s, expected %sBitmap", argIndex, rb_obj_classname(texture),additionalTypes);
}

RaycastCachedTexture* getTextureFromRuby(VALUE texture, int argIndex, bool canBeNil, const char* additionalTypes){
	if (rb_typeddata_is_kind_of(texture, &BitmapType)){
		Bitmap *bmp = getPrivateData<Bitmap>(texture);
		if (!bmp || bmp->isDisposed())
			rb_raise(rb_eRuntimeError, "Argument %d invalid, bitmap has been disposed", argIndex);
		return RaycastCachedTexture(bmp, texture);
	} else if (rb_typeddata_is_kind_of(texture, &ColorType)){
		Color *color = getPrivateData<Color>(texture);
		return RaycastCachedTexture(*color);
    } else if (canBeNil && NIL_P(texture)){
        return nullptr;
    } else if (canBeNil)
		rb_raise(rb_eTypeError, "Argument %d is %s, expected either %sBitmap, Color, or nil", argIndex, rb_obj_classname(texture), additionalTypes);
    else
		rb_raise(rb_eTypeError, "Argument %d is %s, expected either %sBitmap or Color", argIndex, rb_obj_classname(texture), additionalTypes);
}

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
    RaycastTextureCache cache = o->getTextures();
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
    return wrapRaycast(cache.get(index));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheFirst){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();

	return wrapRaycast(cache.first());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheLast){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();

	return wrapRaycast(cache.last());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheSet){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
    int index;
	VALUE texture;
	rb_get_args(argc, argv, "io", &index, &texture RB_ARG_END);
	RaycastCachedTexture* t = getTextureFromRuby(texture, 2);
	
    cache.add(t);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheAny){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	if (argc == 0){
		return rb_bool_new(!cache.empty());
	} else {
		VALUE value;
		rb_get_args(argc, argv, "o", &value RB_ARG_END);
		RaycastCachedTexture* t = getTextureFromRuby(texture, 1);
        return rb_bool_new(cache.contains(t));
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheIndexOf){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
    RaycastCachedTexture* t = getTextureFromRuby(texture, 1);
	
	size_t index = cache.indexOf(t);
	if (index < 0)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheLastIndexOf){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	RaycastCachedTexture* t = getTextureFromRuby(texture, 1);
	
	size_t index = cache.lastIndexOf(t);
	if (index < 0)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheEmpty){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	return rb_bool_new(cache.empty());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheClear){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	cache.clear();
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheRemoveAt){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	RaycastTextureCache* t = cache.removeRuby(index);
	return wrapRaycast(t);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheRemove){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM)){
		return wrapRaycast(cache.removeRuby(NUM2INT(value)));
    } else {
        RaycastCachedTexture* t = getTextureFromRuby(value, 1, true, "Integer, ");
        return wrapRaycast(cache.removeRuby(t));
    }
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheDelete){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	RaycastCachedTexture* t = getTextureFromRuby(value, 1);
	
	return wrapRaycast(cache.removeAllRuby(t));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCachePop){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	return wrapRaycast(cache.pop());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheInsert){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	int index;
	VALUE obj;
	rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
	RaycastCachedTexture* t = getTextureFromRuby(obj, 2);

	cache.addRuby(index, t);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheAppend){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	VALUE obj;
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	RaycastCachedTexture* t = getTextureFromRuby(obj, 1);
	
	cache.addRuby(t);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheAdd){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	int index = o->obj->getAudioStates().size();
	VALUE obj;
	if (argc == 1)
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	else
		rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
    RaycastCachedTexture* t = getTextureFromRuby(texture, argc);
	
	cache.addRuby(index,t);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheToArray){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	VALUE arr = rb_ary_new();
	for (size_t i = 0; i < o->obj->getAudioStates().size(); i++){
        rb_ary_push(arr, wrapRaycast(cache.get(i)));
	}
	return arr;
}
RB_METHOD_GUARD_END

// RB_METHOD_GUARD(RaycastTextureCacheToString){
// 	RB_UNUSED_PARAM;
// 	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
//     RaycastTextureCache cache = o->getTextures();
	
// 	std::string str = "[";
// 	for (size_t i = 0; i < o->obj->getAudioStates().size(); i++){
// 		if (i != 0)
// 			str += ", ";
// 		str += o->obj->getAudioStates().get(i)->toString();
// 	}
// 	str += "]";
// 	return rb_str_new_cstr(str.c_str());
// }
// RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheSize){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	return rb_fix_new(cache.size());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheAddAll){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
	
	int index = cache.size();
	VALUE arr;
	int arrayArg = (argc == 2) ? 2 : 1;
	if (argc == 2){
		rb_get_args(argc, argv, "io", &index, &arr RB_ARG_END);
	} else {
		rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	}
	
    Check_Type(arr, T_ARRAY);

    long len = RARRAY_LEN(arr);
    
    cache.reserve(cache.size()+len);
    for (long i = 0; i < len; i++, index++){
        RaycastCachedTexture* t = getTextureFromRuby(texture, arrayArg);
        cache.addRuby(index, t);
    }
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastTextureCacheCreateVersion){
	RB_UNUSED_PARAM;
	RaycastTextureCacheProxy *o = getPrivateData<RaycastTextureCacheProxy>(self);
    RaycastTextureCache cache = o->getTextures();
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
            ShiftHSL* hsl = getPrivateDataCheck<ShiftHSL>(arr, ShiftHSLType);
            h = hsl->hue;
            s = hsl->saturation;
            l = hsl->lightness;
		}
	} else {
		rb_get_args(argc, argv, "ifff|b", &index, &h, &s, &l, &invert RB_ARG_END);
	}
	
	cache->getPixels(index,h,s,l,invert);
	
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

    _rb_define_method(rb_cRaycastTextureCache,"[]",RaycastTextureCacheListGet);
	_rb_define_method(rb_cRaycastTextureCache,"at",RaycastTextureCacheListGet);
	_rb_define_method(rb_cRaycastTextureCache,"[]=",RaycastTextureCacheListSet);
//	_rb_define_method(rb_cRaycastTextureCache,"==",RaycastTextureCacheListEquals);
	_rb_define_method(rb_cRaycastTextureCache,"size",RaycastTextureCacheListSize);
	_rb_define_method(rb_cRaycastTextureCache,"length",RaycastTextureCacheListSize);
	_rb_define_method(rb_cRaycastTextureCache,"first",RaycastTextureCacheListFirst);
	_rb_define_method(rb_cRaycastTextureCache,"last",RaycastTextureCacheListLast);
	_rb_define_method(rb_cRaycastTextureCache,"to_a",RaycastTextureCacheListToArray);
	_rb_define_method(rb_cRaycastTextureCache,"to_ary",RaycastTextureCacheListToArray);
	// _rb_define_method(rb_cRaycastTextureCache,"to_s",RaycastTextureCacheListToString);
	// _rb_define_method(rb_cRaycastTextureCache,"inspect",RaycastTextureCacheListToString);
	_rb_define_method(rb_cRaycastTextureCache,"pop",RaycastTextureCacheListPop);
	_rb_define_method(rb_cRaycastTextureCache,"any",RaycastTextureCacheListAny);
	_rb_define_method(rb_cRaycastTextureCache,"empty?",RaycastTextureCacheListEmpty);
	_rb_define_method(rb_cRaycastTextureCache,"clear",RaycastTextureCacheListClear);
	_rb_define_method(rb_cRaycastTextureCache,"delete_at",RaycastTextureCacheListRemoveAt);
	_rb_define_method(rb_cRaycastTextureCache,"delete",RaycastTextureCacheListDelete);
	_rb_define_method(rb_cRaycastTextureCache,"remove",RaycastTextureCacheListRemove);
	_rb_define_method(rb_cRaycastTextureCache,"find_index",RaycastTextureCacheListIndexOf);
	_rb_define_method(rb_cRaycastTextureCache,"index",RaycastTextureCacheListIndexOf);
	_rb_define_method(rb_cRaycastTextureCache,"index_of",RaycastTextureCacheListIndexOf);
	_rb_define_method(rb_cRaycastTextureCache,"last_index_of",RaycastTextureCacheListLastIndexOf);
	_rb_define_method(rb_cRaycastTextureCache,"rindex",RaycastTextureCacheListLastIndexOf);
	_rb_define_method(rb_cRaycastTextureCache,"add",RaycastTextureCacheListAdd);
	_rb_define_method(rb_cRaycastTextureCache,"push",RaycastTextureCacheListAppend);
	_rb_define_method(rb_cRaycastTextureCache,"append",RaycastTextureCacheListAppend);
	_rb_define_method(rb_cRaycastTextureCache,"insert",RaycastTextureCacheListInsert);
	_rb_define_method(rb_cRaycastTextureCache,"add_all",RaycastTextureCacheListAddAll);
    _rb_define_method(rb_cRaycastTextureCache,"cache_version",RaycastTextureCacheCreateVersion);
    _rb_define_method(rb_cRaycastTextureCache,"cache",RaycastTextureCacheCreateVersion);
    _rb_define_method(rb_cRaycastTextureCache,"create",RaycastTextureCacheCreateVersion);
}