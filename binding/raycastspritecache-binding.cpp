#include "raycast-binding-types.h"

VALUE rb_cRaycastSpriteCache = Qnil;

// Add a proxy for the sprite cache
static void raycastSpriteCacheMark(void *ptr){
	RaycastSpriteCacheProxy *o = static_cast<RaycastSpriteCacheProxy*>(ptr);
	if (o && !NIL_P(o->renderRuby)){
		rb_gc_mark(o->renderRuby);
	}
}

static void raycastSpriteCacheFree(void *ptr){
	delete static_cast<RaycastSpriteCacheProxy*>(ptr);
}

const rb_data_type_t RaycastSpriteCacheType = {
	"RaycastSpriteCache",
	{
		raycastSpriteCacheMark,
		raycastSpriteCacheFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastSpriteCache proxy methods
static VALUE raycastSpriteCacheAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastSpriteCacheType, nullptr);
}

RB_METHOD_GUARD(RaycastSpriteCacheGet){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	return wrapRaycast(o->r->getSprites().get(key));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheSet){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE sym;
	VALUE value;
	rb_get_args(argc, argv, "oo", &sym, &value RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
    o->r->getSprites().put(key, getTextureFromRuby(value, 2));

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheAny){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	if (argc == 0){
        return rb_bool_new(!o->r->getSprites().empty());
	} else {
		VALUE sym;
		rb_get_args(argc, argv, "o", &sym RB_ARG_END);
		std::string key = getSymbolOrStringKey(sym);
        return rb_bool_new(o->r->getSprites().containsKey(key));
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheHasKey){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);

    return rb_bool_new(o->r->getSprites().containsKey(key));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheHasValue){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

    return rb_bool_new(o->r->getSprites().containsValue(getTextureFromRuby(value,1,false)));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheEmpty){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	return rb_bool_new(o->r->getSprites().empty());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheClear){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
    o->r->getSprites().clear();

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheRemove){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	return wrapRaycast(o->r->getSprites().remove(key));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheToHash){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE hash = rb_hash_new();
    for (auto it = o->r->getSprites().begin(); it != o->r->getSprites().end(); ++it){
        VALUE key = ID2SYM(rb_intern(it->first.c_str()));
        VALUE val = wrapRaycast(it->second);
        rb_hash_aset(hash,key,val);
    }
	return hash;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheToString){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	std::string str = "{";
    for (auto it = o->r->getSprites().begin(); it != o->r->getSprites().end(); ++it){
        if (it != o->r->getSprites().begin())
            str += ", ";
        str += it->first + ": "+rubyToString(wrapRaycast(it->second));
    }
	return rb_str_new_cstr((str+"}").c_str());;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheKeys){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE arr = rb_ary_new();
    for (auto it = o->r->getSprites().begin(); it != o->r->getSprites().end(); ++it){
        VALUE key = ID2SYM(rb_intern(it->first.c_str()));
        rb_ary_push(arr,key);
    }
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheValues){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE arr = rb_ary_new();
    for (auto it = o->r->getSprites().begin(); it != o->r->getSprites().end(); ++it){
        rb_ary_push(arr,wrapRaycast(it->second));
    }
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheSize){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	return rb_fix_new(o->r->getSprites().size());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheKey){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	if (!NIL_P(value) && !rb_typeddata_is_kind_of(value, &BitmapType) && !rb_typeddata_is_kind_of(value, &ColorType))
		return Qnil;
    RaycastCachedTexture* texture = getTextureFromRuby(value,1,false);
	std::string* key = o->r->getSprites().getKey(texture);

	if (key)
		return ID2SYM(rb_intern(key->c_str()));
	return Qnil;
}
RB_METHOD_GUARD_END

static int extractCachedTextureToMapRuby(VALUE key, VALUE value, VALUE arg){
	std::unordered_map<std::string, RaycastCachedTexture*> *map = reinterpret_cast<std::unordered_map<std::string, RaycastCachedTexture*>*>(arg);

	std::string k = getSymbolOrStringKey(key);
	RaycastCachedTexture* v = getTextureFromRuby(value,1);

	if (map->count(k) != 0)
		map->at(k) = v;
	else
		map->emplace(k, v);
	
	return ST_CONTINUE;
}

RB_METHOD_GUARD(RaycastSpriteCacheMerge){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE hash = Qnil;
	rb_get_args(argc, argv, "|o", &hash RB_ARG_END);
	VALUE newHash = rb_hash_new();
    std::unordered_map<std::string, RaycastCachedTexture*> *map = new std::unordered_map<std::string, RaycastCachedTexture*>();
    for (auto it = o->r->getSprites().begin(); it != o->r->getSprites().end(); ++it){
        map->emplace(it->first, it->second);
    }

    if (RB_TYPE_P(hash, T_HASH)){
        rb_hash_foreach(hash,extractCachedTextureToMapRuby,reinterpret_cast<VALUE>(map));
    } else if (rb_typeddata_is_kind_of(hash, &RaycastSpriteCacheType)){
        RaycastSpriteCacheProxy *proxy = getPrivateData<RaycastSpriteCacheProxy>(hash);
        for (auto it = proxy->r->getSprites().begin(); it != proxy->r->getSprites().end(); ++it){
            if (map->count(it->first) != 0)
                map->at(it->first) = it->second;
            else
                map->emplace(it->first, it->second);
        }
    } else if (!NIL_P(hash)){
        throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash, RaycastSpriteCache, or nil", rb_obj_classname(hash));
    }

    for (auto it = map->begin(); it != map->end(); ++it){
        VALUE key = ID2SYM(rb_intern(it->first.c_str()));
        VALUE val = wrapRaycast(it->second);
        rb_hash_aset(newHash,key,val);
    }
	
	return newHash;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCachePutAll){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE hash = Qnil;
	rb_get_args(argc, argv, "|o", &hash RB_ARG_END);

	if (rb_typeddata_is_kind_of(hash, &RaycastSpriteCacheType)){
		RaycastSpriteCacheProxy *proxy = getPrivateData<RaycastSpriteCacheProxy>(hash);

		if (o->r != proxy->r){
            o->r->getSprites().putAll(proxy->r->getSprites());
		}
	} else if (RB_TYPE_P(hash, T_HASH)){
        std::unordered_map<std::string, RaycastCachedTexture*> *map = new std::unordered_map<std::string, RaycastCachedTexture*>();
        rb_hash_foreach(hash,extractCachedTextureToMapRuby,reinterpret_cast<VALUE>(map));
        o->r->getSprites().putAll(*map);
	} else if (!NIL_P(hash))
		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash, RaycastSpriteCache, or nil", rb_obj_classname(hash));
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheEquals){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	if (rb_typeddata_is_kind_of(value, &RaycastSpriteCacheType)){
		RaycastSpriteCacheProxy *proxy = getPrivateData<RaycastSpriteCacheProxy>(value);
        return rb_bool_new(o->r->getSprites() == proxy->r->getSprites());
	// } else if (RB_TYPE_P(value, T_HASH)){

	}

	return Qfalse;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheCreateVersion){
	RB_UNUSED_PARAM;
	RaycastSpriteCacheProxy *o = getPrivateData<RaycastSpriteCacheProxy>(self);

    VALUE sym;
	double h,s,l;
	bool invert = false;
	
	if (argc == 2 || argc == 3){
		VALUE arr;
		bool isInvert = false;
		if (argc == 2){
			rb_get_args(argc, argv, "oo", &sym, &arr RB_ARG_END);
			if (arr == Qtrue || arr == Qfalse){
				invert = arr == Qtrue;
				h = 0.0;
				s = 100.0;
				l = 0.0;
				isInvert = true;
			}
		} else {
			rb_get_args(argc, argv, "oob", &sym, &arr, &invert RB_ARG_END);
		}
		if (!isInvert){
            ShiftHSL* hsl = getPrivateDataCheck<ShiftHSL>(arr, ShiftHSLType);
            h = hsl->hue;
            s = hsl->saturation;
            l = hsl->lightness;
		}
	} else {
		rb_get_args(argc, argv, "offf|b", &sym, &h, &s, &l, &invert RB_ARG_END);
	}
    std::string key = getSymbolOrStringKey(sym);
	
	RaycastCachedTexture* tex = o->r->getSprites().get(key);
	if (tex)
		tex->getPixels(h,s,l,invert);
	
	return *argv;
}
RB_METHOD_GUARD_END

void raycastSpriteCacheBindingsInit(){

    rb_cRaycastSpriteCache = rb_define_class("RaycastSpriteCache", rb_cObject);
	rb_define_alloc_func(rb_cRaycastSpriteCache, raycastSpriteCacheAllocate);

    // Add the RaycastObject map proxy
	_rb_define_method(rb_cRaycastSpriteCache,"[]",RaycastSpriteCacheGet);
	_rb_define_method(rb_cRaycastSpriteCache,"[]=",RaycastSpriteCacheSet);
	_rb_define_method(rb_cRaycastSpriteCache,"==",RaycastSpriteCacheEquals);
	_rb_define_method(rb_cRaycastSpriteCache,"store",RaycastSpriteCacheSet);
	_rb_define_method(rb_cRaycastSpriteCache,"size",RaycastSpriteCacheSize);
	_rb_define_method(rb_cRaycastSpriteCache,"length",RaycastSpriteCacheSize);
	_rb_define_method(rb_cRaycastSpriteCache,"has_value?",RaycastSpriteCacheHasValue);
	_rb_define_method(rb_cRaycastSpriteCache,"value?",RaycastSpriteCacheHasValue);
	_rb_define_method(rb_cRaycastSpriteCache,"include?",RaycastSpriteCacheHasKey);
	_rb_define_method(rb_cRaycastSpriteCache,"key?",RaycastSpriteCacheHasKey);
	_rb_define_method(rb_cRaycastSpriteCache,"has_key?",RaycastSpriteCacheHasKey);
	_rb_define_method(rb_cRaycastSpriteCache,"member?",RaycastSpriteCacheHasKey);
	_rb_define_method(rb_cRaycastSpriteCache,"keys",RaycastSpriteCacheKeys);
	_rb_define_method(rb_cRaycastSpriteCache,"values",RaycastSpriteCacheValues);
	_rb_define_method(rb_cRaycastSpriteCache,"inspect",RaycastSpriteCacheToString);
	_rb_define_method(rb_cRaycastSpriteCache,"to_s",RaycastSpriteCacheToString);
	_rb_define_method(rb_cRaycastSpriteCache,"remove",RaycastSpriteCacheRemove);
	_rb_define_method(rb_cRaycastSpriteCache,"delete",RaycastSpriteCacheRemove);
	_rb_define_method(rb_cRaycastSpriteCache,"to_hash",RaycastSpriteCacheToHash);
	_rb_define_method(rb_cRaycastSpriteCache,"to_h",RaycastSpriteCacheToHash);
	_rb_define_method(rb_cRaycastSpriteCache,"key",RaycastSpriteCacheKey);
	_rb_define_method(rb_cRaycastSpriteCache,"merge",RaycastSpriteCacheMerge);
	_rb_define_method(rb_cRaycastSpriteCache,"merge!",RaycastSpriteCachePutAll);
	_rb_define_method(rb_cRaycastSpriteCache,"update",RaycastSpriteCachePutAll);
	_rb_define_method(rb_cRaycastSpriteCache,"clear",RaycastSpriteCacheClear);
	_rb_define_method(rb_cRaycastSpriteCache,"empty?",RaycastSpriteCacheEmpty);
	_rb_define_method(rb_cRaycastSpriteCache,"any?",RaycastSpriteCacheAny);
    _rb_define_method(rb_cRaycastSpriteCache,"cache_version",RaycastSpriteCacheCreateVersion);
    _rb_define_method(rb_cRaycastSpriteCache,"cache",RaycastSpriteCacheCreateVersion);
    _rb_define_method(rb_cRaycastSpriteCache,"create",RaycastSpriteCacheCreateVersion);
}