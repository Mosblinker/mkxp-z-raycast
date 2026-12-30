#include "raycast-binding-types.h"

VALUE rb_cRaycastObjectProxyMap = Qnil;

// Add a proxy for the data Map
static void raycastObjectProxyMapMark(void *ptr){
	RaycastObjectProxyMap *o = static_cast<RaycastObjectProxyMap*>(ptr);
	if (o && !NIL_P(o->objRuby)){
		rb_gc_mark(o->objRuby);
	}
}

static void raycastObjectProxyMapFree(void *ptr){
	delete static_cast<RaycastObjectProxyMap*>(ptr);
}

const rb_data_type_t RaycastObjectProxyMapType = {
	"RaycastObjectProxyMap",
	{
		raycastObjectProxyMapMark,
		raycastObjectProxyMapFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastObjectProxyMap proxy methods
static VALUE raycastObjectProxyMapAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastObjectProxyMapType, nullptr);
}

RB_METHOD_GUARD(RaycastObjectProxyMapGet){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	switch(o->type){
		case 0:
			return wrapRaycast(o->obj->getTextures().get(key));
		case 1:
			return wrapRaycast(o->obj->getAudioStates().get(key));
	}

	return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapSet){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE sym;
	VALUE value;
	rb_get_args(argc, argv, "oo", &sym, &value RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	if (o->type == 0){
		o->obj->getTextures().put(key, getSpritePath(value,2,true));
	} else if (o->type == 1){
		RaycastAudioState* audio = nullptr;
		if (!NIL_P(value))
			audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
		o->obj->getAudioStates().put(key, audio);
	}

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapAny){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	if (argc == 0){
		switch(o->type){
			case 0:
				return rb_bool_new(!o->obj->getTextures().empty());
			case 1:
				return rb_bool_new(!o->obj->getAudioStates().empty());
		}
	} else {
		VALUE sym;
		rb_get_args(argc, argv, "o", &sym RB_ARG_END);
		std::string key = getSymbolOrStringKey(sym);
		switch(o->type){
			case 0:
				return rb_bool_new(o->obj->getTextures().containsKey(key));
			case 1:
				return rb_bool_new(o->obj->getAudioStates().containsKey(key));
		}
	}

	return Qfalse;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapHasKey){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);

	switch(o->type){
		case 0:
			return rb_bool_new(o->obj->getTextures().containsKey(key));
		case 1:
			return rb_bool_new(o->obj->getAudioStates().containsKey(key));
	}
	return Qfalse;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapHasValue){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	if (o->type == 0){
		if (RB_TYPE_P(value, T_STRING)){
			std::string str = std::string(RSTRING_PTR(value), RSTRING_LEN(value));
			for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
				if (it->second->getPath() == str)
					return Qtrue;
			}
		} else if (rb_typeddata_is_kind_of(value, &RaycastSpriteType) || NIL_P(value)){
			RaycastSpritePath* path = nullptr;
			if (!NIL_P(value))
				path = getPrivateDataCheck<RaycastSpritePath>(value, RaycastSpriteType);
			return rb_bool_new(o->obj->getTextures().containsValue(path));
		} else 
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either String, RaycastSprite, or nil", rb_obj_classname(value));
	} else if (o->type == 1){
		RaycastAudioState* audio = nullptr;
		if (!NIL_P(value))
			audio = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);
		return rb_bool_new(o->obj->getAudioStates().containsValue(audio));
	}
	return Qfalse;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapEmpty){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	switch(o->type){
		case 0:
			return rb_bool_new(o->obj->getTextures().empty());
		case 1:
			return rb_bool_new(o->obj->getAudioStates().empty());
	}
	return Qtrue;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapClear){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	switch(o->type){
		case 0:
			o->obj->getTextures().clear();
			break;
		case 1:
			o->obj->getAudioStates().clear();
	}

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapRemove){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	switch(o->type){
		case 0:
			return wrapRaycast(o->obj->getTextures().remove(key));
		case 1:
			return wrapRaycast(o->obj->getAudioStates().remove(key));
	}

	return Qnil;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapToHash){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE hash = rb_hash_new();
	if (o->type == 0){
		for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
			VALUE key = ID2SYM(rb_intern(it->first.c_str()));
			VALUE val = wrapRaycast(it->second);
			rb_hash_aset(hash,key,val);
		}
	} else if (o->type == 1){
		for (auto it = o->obj->getAudioStates().begin(); it != o->obj->getAudioStates().end(); ++it){
			VALUE key = ID2SYM(rb_intern(it->first.c_str()));
			VALUE val = wrapRaycast(it->second);
			rb_hash_aset(hash,key,val);
		}
	}
	return hash;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapToString){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	std::string str = "{";
	if (o->type == 0){
		for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
			if (it != o->obj->getTextures().begin())
				str += ", ";
			str += it->first + ": "+rubyToString(wrapRaycast(it->second));
		}
	} else if (o->type == 1){
		for (auto it = o->obj->getAudioStates().begin(); it != o->obj->getAudioStates().end(); ++it){
			if (it != o->obj->getAudioStates().begin())
				str += ", ";
			str += it->first + ": "+rubyToString(wrapRaycast(it->second));
		}
	}
	return rb_str_new_cstr((str+"}").c_str());;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapKeys){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE arr = rb_ary_new();
	if (o->type == 0){
		for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
			VALUE key = ID2SYM(rb_intern(it->first.c_str()));
			rb_ary_push(arr,key);
		}
	} else if (o->type == 1){
		for (auto it = o->obj->getAudioStates().begin(); it != o->obj->getAudioStates().end(); ++it){
			VALUE key = ID2SYM(rb_intern(it->first.c_str()));
			rb_ary_push(arr,key);
		}
	}
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapValues){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE arr = rb_ary_new();
	if (o->type == 0){
		for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
			rb_ary_push(arr,wrapRaycast(it->second));
		}
	} else if (o->type == 1){
		for (auto it = o->obj->getAudioStates().begin(); it != o->obj->getAudioStates().end(); ++it){
			rb_ary_push(arr,wrapRaycast(it->second));
		}
	}
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapSize){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	switch(o->type){
		case 0:
			return rb_fix_new(o->obj->getTextures().size());
		case 1:
			return rb_fix_new(o->obj->getAudioStates().size());
	}
	return 0;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapKey){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	std::string* key = nullptr;
	if (o->type == 0){
		RaycastSpritePath* path = nullptr;
		if (rb_typeddata_is_kind_of(value, &RaycastSpriteType))
			path = getPrivateData<RaycastSpritePath>(value);
		else if (!NIL_P(value))
			return Qnil;
		key = o->obj->getTextures().getKey(path);
	} else if (o->type == 1){
		RaycastAudioState* audio = nullptr;
		if (rb_typeddata_is_kind_of(value, &RaycastAudioType))
			audio = getPrivateData<RaycastAudioState>(value);
		else if (!NIL_P(value))
			return Qnil;
		key = o->obj->getAudioStates().getKey(audio);
	}

	if (key)
		return ID2SYM(rb_intern(key->c_str()));
	return Qnil;
}
RB_METHOD_GUARD_END

static int extractTexturesToMapRuby(VALUE key, VALUE value, VALUE arg){
	std::unordered_map<std::string, RaycastSpritePath*> *map = reinterpret_cast<std::unordered_map<std::string, RaycastSpritePath*>*>(arg);

	std::string k = getSymbolOrStringKey(key);
	RaycastSpritePath* v = getPathFromHashValue(value);

	if (map->count(k) != 0)
		map->at(k) = v;
	else
		map->emplace(k, v);
	
	return ST_CONTINUE;
}

static int extractAudioToMapRuby(VALUE key, VALUE value, VALUE arg){
	std::unordered_map<std::string, RaycastAudioState*> *map = reinterpret_cast<std::unordered_map<std::string, RaycastAudioState*>*>(arg);

	std::string k = getSymbolOrStringKey(key);
	RaycastAudioState* v = nullptr;
	if (!NIL_P(value))
		v = getPrivateDataCheck<RaycastAudioState>(value, RaycastAudioType);

	if (map->count(k) != 0)
		map->at(k) = v;
	else
		map->emplace(k, v);
	
	return ST_CONTINUE;
}

RB_METHOD_GUARD(RaycastObjectProxyMapMerge){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE hash = Qnil;
	rb_get_args(argc, argv, "|o", &hash RB_ARG_END);
	VALUE newHash = rb_hash_new();
	if (o->type == 0){
		std::unordered_map<std::string, RaycastSpritePath*> *map = new std::unordered_map<std::string, RaycastSpritePath*>();
		for (auto it = o->obj->getTextures().begin(); it != o->obj->getTextures().end(); ++it){
			map->emplace(it->first, it->second);
		}

		if (RB_TYPE_P(hash, T_HASH)){
			rb_hash_foreach(hash,extractTexturesToMapRuby,reinterpret_cast<VALUE>(map));
		} else if (rb_typeddata_is_kind_of(hash, &RaycastObjectProxyMapType)){
			RaycastObjectProxyMap *proxy = getPrivateData<RaycastObjectProxyMap>(hash);
			if (proxy->type != o->type)
				throw Exception(Exception::TypeError, "Argument 1 is wrong RaycastObjectProxyMap type, expected sprite textures and got audio");
			for (auto it = proxy->obj->getTextures().begin(); it != proxy->obj->getTextures().end(); ++it){
				if (map->count(it->first) != 0)
					map->at(it->first) = it->second;
				else
					map->emplace(it->first, it->second);
			}
		} else if (!NIL_P(hash)){
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash, RaycastObjectProxyMap, or nil", rb_obj_classname(hash));
		}

		for (auto it = map->begin(); it != map->end(); ++it){
			VALUE key = ID2SYM(rb_intern(it->first.c_str()));
			VALUE val = wrapRaycast(it->second);
			rb_hash_aset(newHash,key,val);
		}
	} else if (o->type == 1){
		std::unordered_map<std::string, RaycastAudioState*> *map = new std::unordered_map<std::string, RaycastAudioState*>();
		for (auto it = o->obj->getAudioStates().begin(); it != o->obj->getAudioStates().end(); ++it){
			map->emplace(it->first, it->second);
		}

		if (RB_TYPE_P(hash, T_HASH)){
			rb_hash_foreach(hash,extractAudioToMapRuby,reinterpret_cast<VALUE>(map));
		} else if (rb_typeddata_is_kind_of(hash, &RaycastObjectProxyMapType)){
			RaycastObjectProxyMap *proxy = getPrivateData<RaycastObjectProxyMap>(hash);
			if (proxy->type != o->type)
				throw Exception(Exception::TypeError, "Argument 1 is wrong RaycastObjectProxyMap type, expected audio and got sprite textures");
			for (auto it = proxy->obj->getAudioStates().begin(); it != proxy->obj->getAudioStates().end(); ++it){
				if (map->count(it->first) != 0)
					map->at(it->first) = it->second;
				else
					map->emplace(it->first, it->second);
			}
		} else if (!NIL_P(hash)){
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash, RaycastObjectProxyMap, or nil", rb_obj_classname(hash));
		}

		for (auto it = map->begin(); it != map->end(); ++it){
			VALUE key = ID2SYM(rb_intern(it->first.c_str()));
			VALUE val = wrapRaycast(it->second);
			rb_hash_aset(newHash,key,val);
		}
	}
	
	return newHash;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapPutAll){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE hash = Qnil;
	rb_get_args(argc, argv, "|o", &hash RB_ARG_END);

	if (rb_typeddata_is_kind_of(hash, &RaycastObjectProxyMapType)){\
		RaycastObjectProxyMap *proxy = getPrivateData<RaycastObjectProxyMap>(hash);
		if (proxy->type != o->type){
			switch(o->type){
				case 0:
					throw Exception(Exception::TypeError, "Argument 1 is wrong RaycastObjectProxyMap type, expected sprite textures and got audio");
				case 1:
					throw Exception(Exception::TypeError, "Argument 1 is wrong RaycastObjectProxyMap type, expected audio and got sprite textures");
				default:
					throw Exception(Exception::TypeError, "Argument 1 is wrong RaycastObjectProxyMap type, expected UNKNOWN and got UNKNOWN");
			}
		}

		if (o->obj != proxy->obj){
			switch(o->type){
				case 0:
					o->obj->getTextures().putAll(proxy->obj->getTextures());
					break;
				case 1:
					o->obj->getAudioStates().putAll(proxy->obj->getAudioStates());
			}
		}
	} else if (RB_TYPE_P(hash, T_HASH)){
		if (o->type == 0){
			std::unordered_map<std::string, RaycastSpritePath*> *map = new std::unordered_map<std::string, RaycastSpritePath*>();
			rb_hash_foreach(hash,extractTexturesToMapRuby,reinterpret_cast<VALUE>(map));
			o->obj->getTextures().putAll(*map);
		} else if (o->type == 1){
			std::unordered_map<std::string, RaycastAudioState*> *map = new std::unordered_map<std::string, RaycastAudioState*>();
			rb_hash_foreach(hash,extractAudioToMapRuby,reinterpret_cast<VALUE>(map));
			o->obj->getAudioStates().putAll(*map);
		 }
	} else if (!NIL_P(hash))
		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash, RaycastObjectProxyMap, or nil", rb_obj_classname(hash));
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastObjectProxyMapEquals){
	RB_UNUSED_PARAM;
	RaycastObjectProxyMap *o = getPrivateData<RaycastObjectProxyMap>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	if (rb_typeddata_is_kind_of(value, &RaycastObjectProxyMapType)){
		RaycastObjectProxyMap *proxy = getPrivateData<RaycastObjectProxyMap>(value);
		if (o->type == proxy->type){
			switch(o->type){
				case 0:
					return rb_bool_new(o->obj->getTextures() == proxy->obj->getTextures());
				case 1:
					return rb_bool_new(o->obj->getAudioStates() == proxy->obj->getAudioStates());
			}
		}
	// } else if (RB_TYPE_P(value, T_HASH)){

	}

	return Qfalse;
}
RB_METHOD_GUARD_END

void raycastObjectProxyMapBindingsInit(){

    rb_cRaycastObjectProxyMap = rb_define_class("RaycastObjectProxyMap", rb_cObject);
	rb_define_alloc_func(rb_cRaycastObjectProxyMap, raycastObjectProxyMapAllocate);

    // Add the RaycastObject map proxy
	_rb_define_method(rb_cRaycastObjectProxyMap,"[]",RaycastObjectProxyMapGet);
	_rb_define_method(rb_cRaycastObjectProxyMap,"[]=",RaycastObjectProxyMapSet);
	_rb_define_method(rb_cRaycastObjectProxyMap,"==",RaycastObjectProxyMapEquals);
	_rb_define_method(rb_cRaycastObjectProxyMap,"store",RaycastObjectProxyMapSet);
	_rb_define_method(rb_cRaycastObjectProxyMap,"size",RaycastObjectProxyMapSize);
	_rb_define_method(rb_cRaycastObjectProxyMap,"length",RaycastObjectProxyMapSize);
	_rb_define_method(rb_cRaycastObjectProxyMap,"has_value?",RaycastObjectProxyMapHasValue);
	_rb_define_method(rb_cRaycastObjectProxyMap,"value?",RaycastObjectProxyMapHasValue);
	_rb_define_method(rb_cRaycastObjectProxyMap,"include?",RaycastObjectProxyMapHasKey);
	_rb_define_method(rb_cRaycastObjectProxyMap,"key?",RaycastObjectProxyMapHasKey);
	_rb_define_method(rb_cRaycastObjectProxyMap,"has_key?",RaycastObjectProxyMapHasKey);
	_rb_define_method(rb_cRaycastObjectProxyMap,"member?",RaycastObjectProxyMapHasKey);
	_rb_define_method(rb_cRaycastObjectProxyMap,"keys",RaycastObjectProxyMapKeys);
	_rb_define_method(rb_cRaycastObjectProxyMap,"values",RaycastObjectProxyMapValues);
	_rb_define_method(rb_cRaycastObjectProxyMap,"inspect",RaycastObjectProxyMapToString);
	_rb_define_method(rb_cRaycastObjectProxyMap,"to_s",RaycastObjectProxyMapToString);
	_rb_define_method(rb_cRaycastObjectProxyMap,"remove",RaycastObjectProxyMapRemove);
	_rb_define_method(rb_cRaycastObjectProxyMap,"delete",RaycastObjectProxyMapRemove);
	_rb_define_method(rb_cRaycastObjectProxyMap,"to_hash",RaycastObjectProxyMapToHash);
	_rb_define_method(rb_cRaycastObjectProxyMap,"to_h",RaycastObjectProxyMapToHash);
	_rb_define_method(rb_cRaycastObjectProxyMap,"key",RaycastObjectProxyMapKey);
	_rb_define_method(rb_cRaycastObjectProxyMap,"merge",RaycastObjectProxyMapMerge);
	_rb_define_method(rb_cRaycastObjectProxyMap,"merge!",RaycastObjectProxyMapPutAll);
	_rb_define_method(rb_cRaycastObjectProxyMap,"update",RaycastObjectProxyMapPutAll);
	_rb_define_method(rb_cRaycastObjectProxyMap,"clear",RaycastObjectProxyMapClear);
	_rb_define_method(rb_cRaycastObjectProxyMap,"empty?",RaycastObjectProxyMapEmpty);
	_rb_define_method(rb_cRaycastObjectProxyMap,"any?",RaycastObjectProxyMapAny);
}