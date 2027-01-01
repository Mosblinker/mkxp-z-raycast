#include "raycast-binding-types.h"

VALUE rb_cRaycastLevelLayer = Qnil;
VALUE rb_cRaycastLevelProxyList = Qnil;
VALUE rb_cRaycastLevelProxyMap = Qnil;

static void raycastLevelLayerMark(void *ptr){
	RaycastLevelLayer *layer = static_cast<RaycastLevelLayer*>(ptr);
	if (layer && !NIL_P(layer->levelRuby))
		rb_gc_mark(layer->levelRuby);
}

static void raycastLevelLayerFree(void *ptr){
	delete static_cast<RaycastLevelLayer*>(ptr);
}

const rb_data_type_t RaycastLevelLayerType = {
	"RaycastLevelLayer",
	{
		raycastLevelLayerMark,
		raycastLevelLayerFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add proxy class for lists in level data
static void raycastLevelProxyListMark(void *ptr){
	RaycastLevelProxyList *o = static_cast<RaycastLevelProxyList*>(ptr);
	if (o && !NIL_P(o->levelRuby)){
		rb_gc_mark(o->levelRuby);
	}
}

static void raycastLevelProxyListFree(void *ptr){
	delete static_cast<RaycastLevelProxyList*>(ptr);
}

const rb_data_type_t RaycastLevelProxyListType = {
	"RaycastLevelProxyList",
	{
		raycastLevelProxyListMark,
		raycastLevelProxyListFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add proxy class for maps in level data
static void raycastLevelProxyMapMark(void *ptr){
	RaycastLevelProxyMap *o = static_cast<RaycastLevelProxyMap*>(ptr);
	if (o && !NIL_P(o->levelRuby)){
		rb_gc_mark(o->levelRuby);
	}
}

static void raycastLevelProxyMapFree(void *ptr){
	delete static_cast<RaycastLevelProxyMap*>(ptr);
}

const rb_data_type_t RaycastLevelProxyMapType = {
	"RaycastLevelProxyMap",
	{
		raycastLevelProxyMapMark,
		raycastLevelProxyMapFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// RaycastLevelLayer methods
static VALUE raycastLevelLayerAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelLayerType, nullptr);
}

RB_METHOD_GUARD(raycastLevelLayerGet){
	RB_UNUSED_PARAM;
	RaycastLevelLayer *layer = getPrivateData<RaycastLevelLayer>(self);
	
	int x, y;
	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
	
	return layer->get(x,y);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelLayerSet){
	RB_UNUSED_PARAM;
	RaycastLevelLayer *layer = getPrivateData<RaycastLevelLayer>(self);
	
	int x, y;
	VALUE value;
	
	rb_get_args(argc, argv, "iio", &x, &y, &value RB_ARG_END);
	
	layer->set(x,y,value);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD(raycastLevelLayerWidth){
	RB_UNUSED_PARAM;
	RaycastLevelLayer *layer = getPrivateData<RaycastLevelLayer>(self);
	
	return rb_fix_new(layer->level->width());
}

RB_METHOD(raycastLevelLayerHeight){
	RB_UNUSED_PARAM;
	RaycastLevelLayer *layer = getPrivateData<RaycastLevelLayer>(self);
	
	return rb_fix_new(layer->level->height());
}

// Add RaycastListDataProxyList methods
static VALUE raycastLevelProxyListAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelProxyListType, nullptr);
}

RB_METHOD_GUARD(RaycastLevelProxyListGet){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	switch(o->type){
		case 0:
			return wrapRaycast(o->level->getObjects().getRuby(index));
		case 1:
			return wrapRaycast(o->level->getOneShotAudioStates().getRuby(index));
		default:
			return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListFirst){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	switch(o->type){
		case 0:
			return wrapRaycast(o->level->getObjects().first());
		case 1:
			return wrapRaycast(o->level->getOneShotAudioStates().first());
		default:
			return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListLast){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	switch(o->type){
		case 0:
			return wrapRaycast(o->level->getObjects().last());
		case 1:
			return wrapRaycast(o->level->getOneShotAudioStates().last());
		default:
			return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListSet){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	int index;
	VALUE value;
	rb_get_args(argc, argv, "io", &index, &value RB_ARG_END);
	
	if (o->type == 0){
		RaycastObject *obj = 0;
		if (NIL_P(value))
			obj = nullptr;
		else
			obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		
		o->level->getObjects().setRuby(index, obj);
	} else {
		RaycastPositionalAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
		
			o->level->getOneShotAudioStates().setRuby(index, audio);
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListAny){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	if (argc == 0){
		bool empty = true;
		switch(o->type){
			case 0:
				empty = o->level->getObjects().empty();
				break;
			case 2:
				empty = o->level->getOneShotAudioStates().empty();
		}
		return rb_bool_new(!empty);
	} else {
		VALUE value;
		rb_get_args(argc, argv, "o", &value RB_ARG_END);
		
		bool contains = false;

		if (o->type == 0){
			RaycastObject *obj = 0;
			if (NIL_P(value))
				obj = nullptr;
			else
				obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
			
			contains = o->level->getObjects().contains(obj);
		} else {
			RaycastPositionalAudioState *audio = 0;
			if (NIL_P(value))
				audio = nullptr;
			else
				audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
			
			contains = o->level->getOneShotAudioStates().contains(audio);
		}
		return rb_bool_new(contains);
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListIndexOf){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	size_t index = -1;
	size_t size = 0;
	if (o->type == 0){
		RaycastObject *obj = 0;
		if (NIL_P(value))
			obj = nullptr;
		else
			obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		
		index = o->level->getObjects().indexOf(obj);
		size = o->level->getObjects().size();
	} else {
		RaycastPositionalAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
		
		index = o->level->getOneShotAudioStates().indexOf(audio);
		size = o->level->getOneShotAudioStates().size();
	}

	if (index < 0 || index >= size)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListLastIndexOf){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	size_t index = -1;
	size_t size = 0;
	if (o->type == 0){
		RaycastObject *obj = 0;
		if (NIL_P(value))
			obj = nullptr;
		else
			obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		
		index = o->level->getObjects().lastIndexOf(obj);
		size = o->level->getObjects().size();
	} else {
		RaycastPositionalAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
		
		index = o->level->getOneShotAudioStates().lastIndexOf(audio);
		size = o->level->getOneShotAudioStates().size();
	}

	if (index < 0 || index >= size)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListEmpty){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	bool empty = true;
	switch(o->type){
		case 0:
			empty = o->level->getObjects().empty();
			break;
		case 1:
			empty = o->level->getOneShotAudioStates().empty();
	}
	return rb_bool_new(empty);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListClear){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	switch(o->type){
		case 0:
			o->level->getObjects().clear();
			break;
		case 1:
			o->level->getOneShotAudioStates().clear();
	}
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListRemoveAt){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	if (o->type == 0){
		RaycastObject *obj = o->level->getObjects().removeRuby(index);
		return wrapRaycast(obj);
	} else {
		RaycastPositionalAudioState *audio = nullptr;
		audio = o->level->getOneShotAudioStates().removeRuby(index);
		return wrapRaycast(audio);
	}
	
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListRemove){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM)){
		int index = NUM2INT(value);
		if (o->type == 0){
			RaycastObject *obj = o->level->getObjects().removeRuby(index);
			return wrapRaycast(obj);
		} else {
			RaycastPositionalAudioState *audio = nullptr;
			audio = o->level->getOneShotAudioStates().removeRuby(index);
			return wrapRaycast(audio);
		}
	}
	if (o->type == 0){
		RaycastObject *obj = 0;
		if (NIL_P(value))
			obj = nullptr;
		else if (rb_typeddata_is_kind_of(value, &RaycastObjectType))
			obj = getPrivateData<RaycastObject>(value);
		else
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Integer, RaycastObject, or nil", rb_obj_classname(value));
		return wrapRaycast(o->level->getObjects().removeRuby(obj));
	} else {
		RaycastPositionalAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else if (rb_typeddata_is_kind_of(value, &PositionalRaycastAudioType))
			audio = getPrivateData<RaycastPositionalAudioState>(value);
		else
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Integer, PositionalRaycastAudio, or nil", rb_obj_classname(value));
		return wrapRaycast(o->level->getOneShotAudioStates().removeRuby(audio));
		return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListDelete){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	if (o->type == 0){
		RaycastObject *obj = 0;
		if (NIL_P(value))
			obj = nullptr;
		else
			obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		return wrapRaycast(o->level->getObjects().removeAllRuby(obj));
	} else {
		RaycastPositionalAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
		return wrapRaycast(o->level->getOneShotAudioStates().removeAllRuby(audio));
		return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListPop){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	switch(o->type){
		case 0:
			return wrapRaycast(o->level->getObjects().pop());
		case 1:
			return wrapRaycast(o->level->getOneShotAudioStates().pop());
		default:
			return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListInsert){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	int index;
	VALUE value;
	rb_get_args(argc, argv, "io", &index, &value RB_ARG_END);

	if (o->type == 0){
		RaycastObject *obj = 0;
		if (NIL_P(value))
			obj = nullptr;
		else
			obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		o->level->getObjects().addRuby(index, obj);
	} else {
		RaycastPositionalAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
		o->level->getOneShotAudioStates().addRuby(index, audio);
	}

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListAppend){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	if (o->type == 0){
		RaycastObject *obj = 0;
		if (NIL_P(value))
			obj = nullptr;
		else
			obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		o->level->getObjects().addRuby(obj);
	} else {
		RaycastPositionalAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
		o->level->getOneShotAudioStates().addRuby(audio);
	}
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListAdd){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	size_t index = o->level->getAudioStates().size();
	VALUE value;
	
	if (argc == 1)
		rb_get_args(argc, argv, "o", &value RB_ARG_END);
	else
		rb_get_args(argc, argv, "io", &index, &value RB_ARG_END);
	
	if (o->type == 0){
		RaycastObject *obj = 0;
		if (NIL_P(value))
			obj = nullptr;
		else
			obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		o->level->getObjects().addRuby(index, obj);
	} else {
		RaycastPositionalAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
		o->level->getOneShotAudioStates().addRuby(index, audio);
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListToArray){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	VALUE arr = rb_ary_new();
	for (size_t i = 0; i < o->level->getAudioStates().size(); i++){
		VALUE value = Qnil;
		switch(o->type){
			case 0:
				value = wrapRaycast(o->level->getObjects().get(i));
				break;
			case 1:
				value = wrapRaycast(o->level->getOneShotAudioStates().get(i));
		}
		rb_ary_push(arr, value);
	}
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListToString){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	std::string str = "[";
	for (size_t i = 0; i < o->level->getAudioStates().size(); i++){
		if (i != 0)
			str += ", ";
		switch(o->type){
			case 0:
				str += rubyToString(wrapRaycast(o->level->getObjects().get(i)));
				break;
			case 1:
				str += rubyToString(wrapRaycast(o->level->getOneShotAudioStates().get(i)));
		}
	}
	str += "]";
	return rb_str_new_cstr(str.c_str());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListSize){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	size_t size = 0;
	switch(o->type){
		case 0:
			size = o->level->getObjects().size();
			break;
		case 1:
			size = o->level->getOneShotAudioStates().size();
	}
	return rb_fix_new(size);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListAddAll){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	int index = o->level->getAudioStates().size();
	VALUE arr;
	int arrayArg = (argc == 2) ? 2 : 1;
	if (argc == 2){
		rb_get_args(argc, argv, "io", &index, &arr RB_ARG_END);
	} else {
		rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	}
	
	if (RB_TYPE_P(arr, T_ARRAY)){
		long len = RARRAY_LEN(arr);
		
		o->level->getAudioStates().reserve(o->level->getAudioStates().size()+len);
		for (long i = 0; i < len; i++, index++){
			VALUE value = rb_ary_entry(arr,i);
			if (o->type == 0){
				RaycastObject *obj = 0;
				if (NIL_P(value))
					obj = nullptr;
				else
					obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
				o->level->getObjects().addRuby(index, obj);
			} else {
				RaycastPositionalAudioState *audio = 0;
				if (NIL_P(value))
					audio = nullptr;
				else
					audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
				o->level->getOneShotAudioStates().addRuby(index, audio);
				return Qnil;
			}
		}
	} else if (rb_typeddata_is_kind_of(arr, &RaycastLevelProxyListType)){
		RaycastLevelProxyList* proxy = getPrivateData<RaycastLevelProxyList>(arr);

		if (o->level == proxy->level){
			if (o->type == 0){
				std::vector<RaycastObject*> list;
				for (size_t i = 0; i < o->level->getObjects().size(); i++)
					list.push_back(o->level->getObjects().get(i));
				o->level->getObjects().addAllRuby(index, list);
			} else {
				std::vector<RaycastPositionalAudioState*> list;
				for (size_t i = 0; i < o->level->getAudioStates().size(); i++){
					list.push_back(o->level->getOneShotAudioStates().get(i));
				}
				o->level->getOneShotAudioStates().addAllRuby(index, list);
				return Qnil;
			}
		} else {
			switch(o->type){
				case 0:
					o->level->getObjects().addAllRuby(proxy->level->getObjects());
					break;
				case 1:
					o->level->getOneShotAudioStates().addAllRuby(proxy->level->getOneShotAudioStates());
			}
		}
	} else {
		throw Exception(Exception::TypeError, "Argument %d is %s, expected either Array or RaycastLevelProxyList", arrayArg, rb_obj_classname(arr));
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyListEquals){
	RB_UNUSED_PARAM;
	RaycastLevelProxyList *o = getPrivateData<RaycastLevelProxyList>(self);
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);

    if (rb_typeddata_is_kind_of(arr, &RaycastLevelProxyListType)){
        RaycastLevelProxyList *proxy = getPrivateData<RaycastLevelProxyList>(arr);
		if (o->type == proxy->type){
			switch(o->type){
				case 0:
					return rb_bool_new(o->level->getObjects() == proxy->level->getObjects());
				case 1:
					return rb_bool_new(o->level->getOneShotAudioStates() == proxy->level->getOneShotAudioStates());
			}
		}
    // } else if RB_TYPE_P(value, T_ARRAY)){

	}
	
	return Qfalse;
}
RB_METHOD_GUARD_END

// Add RaycastListDataProxyMap methods
static VALUE raycastLevelProxyMapAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelProxyMapType, nullptr);
}

RB_METHOD_GUARD(RaycastLevelProxyMapGet){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	return wrapRaycast(o->level->getAudioStates().get(key));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapSet){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE sym;
	VALUE value;
	rb_get_args(argc, argv, "oo", &sym, &value RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	RaycastPositionalAudioState* audio = nullptr;
    if (!NIL_P(value))
        audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
    o->level->getAudioStates().put(key, audio);

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapAny){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	if (argc == 0){
		return rb_bool_new(!o->level->getAudioStates().empty());
	} else {
		VALUE sym;
		rb_get_args(argc, argv, "o", &sym RB_ARG_END);
		std::string key = getSymbolOrStringKey(sym);
		return rb_bool_new(o->level->getAudioStates().containsKey(key));
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapHasKey){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);

	return rb_bool_new(o->level->getAudioStates().containsKey(key));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapHasValue){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	RaycastPositionalAudioState* audio = nullptr;
    if (!NIL_P(value))
        audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
    return rb_bool_new(o->level->getAudioStates().containsValue(audio));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapEmpty){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	return rb_bool_new(o->level->getAudioStates().empty());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapClear){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	o->level->getAudioStates().clear();

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapRemove){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE sym;
	rb_get_args(argc, argv, "o", &sym RB_ARG_END);
	std::string key = getSymbolOrStringKey(sym);
	
	return wrapRaycast(o->level->getAudioStates().remove(key));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapToHash){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE hash = rb_hash_new();
	for (auto it = o->level->getAudioStates().begin(); it != o->level->getAudioStates().end(); ++it){
        VALUE key = ID2SYM(rb_intern(it->first.c_str()));
        VALUE val = wrapRaycast(it->second);
        rb_hash_aset(hash,key,val);
    }
	return hash;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapToString){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	std::string str = "{";
    for (auto it = o->level->getAudioStates().begin(); it != o->level->getAudioStates().end(); ++it){
        if (it != o->level->getAudioStates().begin())
            str += ", ";
        str += it->first + ": "+rubyToString(wrapRaycast(it->second));
    }
	return rb_str_new_cstr((str+"}").c_str());;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapKeys){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE arr = rb_ary_new();
    for (auto it = o->level->getAudioStates().begin(); it != o->level->getAudioStates().end(); ++it){
        VALUE key = ID2SYM(rb_intern(it->first.c_str()));
        rb_ary_push(arr,key);
    }
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapValues){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE arr = rb_ary_new();
    for (auto it = o->level->getAudioStates().begin(); it != o->level->getAudioStates().end(); ++it){
        rb_ary_push(arr,wrapRaycast(it->second));
    }
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapSize){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	return rb_fix_new(o->level->getAudioStates().size());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapKey){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	RaycastPositionalAudioState* audio = nullptr;
    if (rb_typeddata_is_kind_of(value, &PositionalRaycastAudioType))
        audio = getPrivateData<RaycastPositionalAudioState>(value);
    else if (!NIL_P(value))
        return Qnil;
    std::string* key = o->level->getAudioStates().getKey(audio);

	if (key)
		return ID2SYM(rb_intern(key->c_str()));
	return Qnil;
}
RB_METHOD_GUARD_END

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

static int extractPosAudioToMapRuby(VALUE key, VALUE value, VALUE arg){
	std::unordered_map<std::string, RaycastPositionalAudioState*> *map = reinterpret_cast<std::unordered_map<std::string, RaycastPositionalAudioState*>*>(arg);

	std::string k = getSymbolOrStringKey(key);
	RaycastPositionalAudioState* v = nullptr;
	if (!NIL_P(value))
		v = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);

	if (map->count(k) != 0)
		map->at(k) = v;
	else
		map->emplace(k, v);
	
	return ST_CONTINUE;
}

RB_METHOD_GUARD(RaycastLevelProxyMapMerge){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE hash = Qnil;
	rb_get_args(argc, argv, "|o", &hash RB_ARG_END);
	std::unordered_map<std::string, VALUE> *map = new std::unordered_map<std::string, VALUE>();
	for (auto it = o->level->getAudioStates().begin(); it != o->level->getAudioStates().end(); ++it){
        map->emplace(it->first, wrapRaycast(it->second));
    }
    
    if (RB_TYPE_P(hash, T_HASH)){
		rb_hash_foreach(hash,extractNamedValuesFromHash,reinterpret_cast<VALUE>(map));
	} else if (rb_typeddata_is_kind_of(hash, &RaycastLevelProxyMapType)){
		RaycastLevelProxyMap *proxy = getPrivateData<RaycastLevelProxyMap>(hash);
        for (auto it = proxy->level->getAudioStates().begin(); it != proxy->level->getAudioStates().end(); ++it){
            if (map->count(it->first) != 0)
                map->at(it->first) = wrapRaycast(it->second);
            else
                map->emplace(it->first, wrapRaycast(it->second));
        }
	} else if (!NIL_P(hash)){
		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash, RaycastLevelProxyMap, or nil", rb_obj_classname(hash));
	}

	VALUE newHash = rb_hash_new();
	for (auto it = map->begin(); it != map->end(); ++it){
		VALUE key = ID2SYM(rb_intern(it->first.c_str()));
		rb_hash_aset(newHash,key,it->second);
	}
	
	return newHash;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapPutAll){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE hash = Qnil;
	rb_get_args(argc, argv, "|o", &hash RB_ARG_END);

	if (rb_typeddata_is_kind_of(hash, &RaycastLevelProxyMapType)){
		RaycastLevelProxyMap *proxy = getPrivateData<RaycastLevelProxyMap>(hash);

		o->level->getAudioStates().putAll(proxy->level->getAudioStates());
	} else if (RB_TYPE_P(hash, T_HASH)){
		std::unordered_map<std::string, RaycastPositionalAudioState*> *map = new std::unordered_map<std::string, RaycastPositionalAudioState*>();
        rb_hash_foreach(hash,extractPosAudioToMapRuby,reinterpret_cast<VALUE>(map));
        o->level->getAudioStates().putAll(*map);
	} else if (!NIL_P(hash))
		throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Hash, RaycastLevelProxyMap, or nil", rb_obj_classname(hash));
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyMapEquals){
	RB_UNUSED_PARAM;
	RaycastLevelProxyMap *o = getPrivateData<RaycastLevelProxyMap>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	if (rb_typeddata_is_kind_of(value, &RaycastLevelProxyMapType)){
		RaycastLevelProxyMap *proxy = getPrivateData<RaycastLevelProxyMap>(value);
		return rb_bool_new(o->level->getAudioStates() == proxy->level->getAudioStates());
	// } else if (RB_TYPE_P(value, T_HASH)){

	}

	return Qfalse;
}
RB_METHOD_GUARD_END

void raycastLevelProxyBindingsInit(){
    // Register the layer class for RaycastLevel
	rb_cRaycastLevelLayer = rb_define_class("RaycastLevelLayer", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelLayer, raycastLevelLayerAllocate);

    // Register the list class for RaycastLevel
	rb_cRaycastLevelProxyList = rb_define_class("RaycastLevelProxyList", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelProxyList, raycastLevelProxyListAllocate);

    // Register the map class for RaycastLevel
	rb_cRaycastLevelProxyMap = rb_define_class("RaycastLevelProxyMap", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelProxyMap, raycastLevelProxyMapAllocate);

    _rb_define_method(rb_cRaycastLevelLayer,"[]",raycastLevelLayerGet);
	_rb_define_method(rb_cRaycastLevelLayer,"[]=",raycastLevelLayerSet);
    _rb_define_method(rb_cRaycastLevelLayer,"width",raycastLevelLayerWidth);
    _rb_define_method(rb_cRaycastLevelLayer,"height",raycastLevelLayerHeight);

    _rb_define_method(rb_cRaycastLevelProxyList,"[]",RaycastLevelProxyListGet);
	_rb_define_method(rb_cRaycastLevelProxyList,"[]=",RaycastLevelProxyListSet);
	_rb_define_method(rb_cRaycastLevelProxyList,"at",RaycastLevelProxyListGet);
	_rb_define_method(rb_cRaycastLevelProxyList,"==",RaycastLevelProxyListEquals);
	_rb_define_method(rb_cRaycastLevelProxyList,"size",RaycastLevelProxyListSize);
	_rb_define_method(rb_cRaycastLevelProxyList,"length",RaycastLevelProxyListSize);
	_rb_define_method(rb_cRaycastLevelProxyList,"first",RaycastLevelProxyListFirst);
	_rb_define_method(rb_cRaycastLevelProxyList,"last",RaycastLevelProxyListLast);
	_rb_define_method(rb_cRaycastLevelProxyList,"to_a",RaycastLevelProxyListToArray);
	_rb_define_method(rb_cRaycastLevelProxyList,"to_ary",RaycastLevelProxyListToArray);
	_rb_define_method(rb_cRaycastLevelProxyList,"to_s",RaycastLevelProxyListToString);
	_rb_define_method(rb_cRaycastLevelProxyList,"inspect",RaycastLevelProxyListToString);
	_rb_define_method(rb_cRaycastLevelProxyList,"pop",RaycastLevelProxyListPop);
	_rb_define_method(rb_cRaycastLevelProxyList,"any",RaycastLevelProxyListAny);
	_rb_define_method(rb_cRaycastLevelProxyList,"empty?",RaycastLevelProxyListEmpty);
	_rb_define_method(rb_cRaycastLevelProxyList,"clear",RaycastLevelProxyListClear);
	_rb_define_method(rb_cRaycastLevelProxyList,"delete_at",RaycastLevelProxyListRemoveAt);
	_rb_define_method(rb_cRaycastLevelProxyList,"delete",RaycastLevelProxyListDelete);
	_rb_define_method(rb_cRaycastLevelProxyList,"remove",RaycastLevelProxyListRemove);
	_rb_define_method(rb_cRaycastLevelProxyList,"find_index",RaycastLevelProxyListIndexOf);
	_rb_define_method(rb_cRaycastLevelProxyList,"index",RaycastLevelProxyListIndexOf);
	_rb_define_method(rb_cRaycastLevelProxyList,"index_of",RaycastLevelProxyListIndexOf);
	_rb_define_method(rb_cRaycastLevelProxyList,"last_index_of",RaycastLevelProxyListLastIndexOf);
	_rb_define_method(rb_cRaycastLevelProxyList,"rindex",RaycastLevelProxyListLastIndexOf);
	_rb_define_method(rb_cRaycastLevelProxyList,"add",RaycastLevelProxyListAdd);
	_rb_define_method(rb_cRaycastLevelProxyList,"push",RaycastLevelProxyListAppend);
	_rb_define_method(rb_cRaycastLevelProxyList,"append",RaycastLevelProxyListAppend);
	_rb_define_method(rb_cRaycastLevelProxyList,"insert",RaycastLevelProxyListInsert);
	_rb_define_method(rb_cRaycastLevelProxyList,"add_all",RaycastLevelProxyListAddAll);	

    // Add the RaycastLevel map proxy
	_rb_define_method(rb_cRaycastLevelProxyMap,"[]",RaycastLevelProxyMapGet);
	_rb_define_method(rb_cRaycastLevelProxyMap,"[]=",RaycastLevelProxyMapSet);
	_rb_define_method(rb_cRaycastLevelProxyMap,"==",RaycastLevelProxyMapEquals);
	_rb_define_method(rb_cRaycastLevelProxyMap,"store",RaycastLevelProxyMapSet);
	_rb_define_method(rb_cRaycastLevelProxyMap,"size",RaycastLevelProxyMapSize);
	_rb_define_method(rb_cRaycastLevelProxyMap,"length",RaycastLevelProxyMapSize);
	_rb_define_method(rb_cRaycastLevelProxyMap,"has_value?",RaycastLevelProxyMapHasValue);
	_rb_define_method(rb_cRaycastLevelProxyMap,"value?",RaycastLevelProxyMapHasValue);
	_rb_define_method(rb_cRaycastLevelProxyMap,"include?",RaycastLevelProxyMapHasKey);
	_rb_define_method(rb_cRaycastLevelProxyMap,"key?",RaycastLevelProxyMapHasKey);
	_rb_define_method(rb_cRaycastLevelProxyMap,"has_key?",RaycastLevelProxyMapHasKey);
	_rb_define_method(rb_cRaycastLevelProxyMap,"member?",RaycastLevelProxyMapHasKey);
	_rb_define_method(rb_cRaycastLevelProxyMap,"keys",RaycastLevelProxyMapKeys);
	_rb_define_method(rb_cRaycastLevelProxyMap,"values",RaycastLevelProxyMapValues);
	_rb_define_method(rb_cRaycastLevelProxyMap,"inspect",RaycastLevelProxyMapToString);
	_rb_define_method(rb_cRaycastLevelProxyMap,"to_s",RaycastLevelProxyMapToString);
	_rb_define_method(rb_cRaycastLevelProxyMap,"remove",RaycastLevelProxyMapRemove);
	_rb_define_method(rb_cRaycastLevelProxyMap,"delete",RaycastLevelProxyMapRemove);
	_rb_define_method(rb_cRaycastLevelProxyMap,"to_hash",RaycastLevelProxyMapToHash);
	_rb_define_method(rb_cRaycastLevelProxyMap,"to_h",RaycastLevelProxyMapToHash);
	_rb_define_method(rb_cRaycastLevelProxyMap,"key",RaycastLevelProxyMapKey);
	_rb_define_method(rb_cRaycastLevelProxyMap,"merge",RaycastLevelProxyMapMerge);
	_rb_define_method(rb_cRaycastLevelProxyMap,"merge!",RaycastLevelProxyMapPutAll);
	_rb_define_method(rb_cRaycastLevelProxyMap,"update",RaycastLevelProxyMapPutAll);
	_rb_define_method(rb_cRaycastLevelProxyMap,"clear",RaycastLevelProxyMapClear);
	_rb_define_method(rb_cRaycastLevelProxyMap,"empty?",RaycastLevelProxyMapEmpty);
	_rb_define_method(rb_cRaycastLevelProxyMap,"any?",RaycastLevelProxyMapAny);
}