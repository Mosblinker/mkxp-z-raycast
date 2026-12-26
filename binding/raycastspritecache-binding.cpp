#include "raycast-binding-types.h"

VALUE rb_cRaycastSpriteCache = Qnil;

// Add a proxy for the sprite cache
static void raycastSpriteCacheMark(void *ptr){
	RaycastSpriteCache *o = static_cast<RaycastSpriteCache*>(ptr);
	if (o && !NIL_P(o->objRuby)){
		rb_gc_mark(o->objRuby);
	}
}

static void raycastSpriteCacheFree(void *ptr){
	delete static_cast<RaycastSpriteCache*>(ptr);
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
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	return wrapRaycast(o->r->getSprites().get(key))
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheSet){
	RB_UNUSED_PARAM;
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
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
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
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
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);

    return rb_bool_new(o->r->getSprites().containsKey(key));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheHasValue){
	RB_UNUSED_PARAM;
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

    return rb_bool_new(o->r->getSprites().containsValue(getTextureFromRuby(value,1,false)));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheEmpty){
	RB_UNUSED_PARAM;
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
	return return rb_bool_new(o->r->getSprites().empty());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheClear){
	RB_UNUSED_PARAM;
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
    o->r->getSprites().clear();

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheRemove){
	RB_UNUSED_PARAM;
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	return wrapRaycast(o->r->getSprites().remove(key));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheToHash){
	RB_UNUSED_PARAM;
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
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
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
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
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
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
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
	VALUE arr = rb_ary_new();
    for (auto it = o->r->getSprites().begin(); it != o->r->getSprites().end(); ++it){
        rb_ary_push(arr,wrapRaycast(it->second));
    }
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheSize){
	RB_UNUSED_PARAM;
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
	return rb_fix_new(o->r->getSprites().size());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheKey){
	RB_UNUSED_PARAM;
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

    RaycastCachedTexture* texture = getTextureFromRuby(value,1,false);
	std::string* key = o->r->getSprites().getKey(path);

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
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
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
        RaycastSpriteCache *proxy = getPrivateData<RaycastSpriteCache>(hash);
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
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
	VALUE hash = Qnil;
	rb_get_args(argc, argv, "|o", &hash RB_ARG_END);

	if (rb_typeddata_is_kind_of(hash, &RaycastSpriteCacheType)){\
		RaycastSpriteCache *proxy = getPrivateData<RaycastSpriteCache>(hash);

		if (o->r != proxy->r){
			switch(o->type){
				case 0:
					o->r->getSprites().putAll(proxy->r->getSprites());
					break;
				case 1:
					o->r->getSprites().putAll(proxy->r->getSprites());
			}
		}
	} else if (RB_TYPE_P(hash, T_HASH)){
        std::unordered_map<std::string, RaycastCachedTexture*> *map = new std::unordered_map<std::string, RaycastCachedTexture*>();
        rb_hash_foreach(hash,extractCachedTextureToMapRuby,reinterpret_cast<VALUE>(map));
        o->r->getSprites().putAll(*map);
		if (o->type == 0){
	} else if (!NIL_P(hash))
		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash, RaycastSpriteCache, or nil", rb_obj_classname(hash));
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastSpriteCacheEquals){
	RB_UNUSED_PARAM;
	RaycastSpriteCache *o = getPrivateData<RaycastSpriteCache>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	if (rb_typeddata_is_kind_of(value, &RaycastSpriteCacheType)){
		RaycastSpriteCache *proxy = getPrivateData<RaycastSpriteCache>(value);
        return rb_bool_new(o->r->getSprites() == proxy->r->getSprites());
	// } else if (RB_TYPE_P(value, T_HASH)){

	}

	return Qfalse;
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
}