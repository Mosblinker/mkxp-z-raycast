#include "raycast-binding-types.h"

VALUE rb_cRaycastLevelDataLayer = Qnil;
VALUE rb_cRaycastLevelDataProxyList = Qnil;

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

// Add proxy class for lists in level data
static void raycastLevelDataProxyListMark(void *ptr){
	RaycastLevelDataProxyList *o = static_cast<RaycastLevelDataProxyList*>(ptr);
	if (o && !NIL_P(o->levelRuby)){
		rb_gc_mark(o->levelRuby);
	}
}

static void raycastLevelDataProxyListFree(void *ptr){
	delete static_cast<RaycastLevelDataProxyList*>(ptr);
}

const rb_data_type_t RaycastLevelDataProxyListType = {
	"RaycastLevelDataProxyList",
	{
		raycastLevelDataProxyListMark,
		raycastLevelDataProxyListFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add proxy class for maps in level data
static void raycastLevelDataProxyMapMark(void *ptr){
	RaycastLevelDataProxyMap *o = static_cast<RaycastLevelDataProxyMap*>(ptr);
	if (o && !NIL_P(o->levelRuby)){
		rb_gc_mark(o->levelRuby);
	}
}

static void raycastLevelDataProxyMapFree(void *ptr){
	delete static_cast<RaycastLevelDataProxyMap*>(ptr);
}

const rb_data_type_t RaycastLevelDataProxyMapType = {
	"RaycastLevelDataProxyMap",
	{
		raycastLevelDataProxyMapMark,
		raycastLevelDataProxyMapFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// RaycastLevelDataLayer methods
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

RB_METHOD(raycastLevelDataLayerWidth){
	RB_UNUSED_PARAM;
	RaycastLevelDataLayer *layer = getPrivateData<RaycastLevelDataLayer>(self);
	
	return rb_fix_new(layer->level->width());
}

RB_METHOD(raycastLevelDataLayerHeight){
	RB_UNUSED_PARAM;
	RaycastLevelDataLayer *layer = getPrivateData<RaycastLevelDataLayer>(self);
	
	return rb_fix_new(layer->level->height());
}

// Add RaycastListDataProxyList methods
static VALUE raycastLevelDataProxyListAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelDataProxyListType, nullptr);
}

RB_METHOD_GUARD(RaycastLevelDataProxyListGet){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListFirst){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListLast){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListSet){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListAny){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListIndexOf){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	size_t index = -1;
	if (o->type == 0){
		RaycastObject *obj = 0;
		if (NIL_P(value))
			obj = nullptr;
		else
			obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		
		index = o->level->getObjects().indexOf(obj);
	} else {
		RaycastPositionalAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
		
		index = o->level->getOneShotAudioStates().indexOf(audio);
	}

	if (index < 0)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataProxyListLastIndexOf){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	size_t index = -1;
	if (o->type == 0){
		RaycastObject *obj = 0;
		if (NIL_P(value))
			obj = nullptr;
		else
			obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		
		index = o->level->getObjects().lastIndexOf(obj);
	} else {
		RaycastPositionalAudioState *audio = 0;
		if (NIL_P(value))
			audio = nullptr;
		else
			audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
		
		index = o->level->getOneShotAudioStates().lastIndexOf(audio);
	}

	if (index < 0)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataProxyListEmpty){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListClear){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListRemoveAt){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListRemove){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);
	
	if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM)){
		int index = NUM2INT(value);
		if (o->type == 0){
			RaycastObject *obj = o->level->getObjects().removeRuby(index);
			return wrapRaycast(obj);
		} else {
			RaycastPositionalAudioState *audio = nullptr;
			switch(o->type){
				case 1:
					audio = o->level->getAudioStates().removeRuby(index);
					break;
				case 2:
					audio = o->level->getOneShotAudioStates().removeRuby(index);
			}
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

RB_METHOD_GUARD(RaycastLevelDataProxyListDelete){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListPop){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListInsert){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListAppend){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListAdd){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListToArray){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListToString){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListSize){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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

RB_METHOD_GUARD(RaycastLevelDataProxyListAddAll){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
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
	} else if (rb_typeddata_is_kind_of(arr, &RaycastLevelDataProxyListType)){
		RaycastLevelDataProxyList* proxy = getPrivateData<RaycastLevelDataProxyList>(arr);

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
		throw Exception(Exception::TypeError, "Argument %d is %s, expected either Array or RaycastLevelDataProxyList", arrayArg, rb_obj_classname(arr));
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataProxyListEquals){
	RB_UNUSED_PARAM;
	RaycastLevelDataProxyList *o = getPrivateData<RaycastLevelDataProxyList>(self);
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);

    if (rb_typeddata_is_kind_of(value, &RaycastLevelDataProxyListType)){
        RaycastLevelDataProxyList *proxy = getPrivateData<RaycastLevelDataProxyList>(value);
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

void raycastLevelDataProxyBindingsInit(){
    // Register the layer class for RaycastLevelData
	rb_cRaycastLevelDataLayer = rb_define_class("RaycastLevelDataLayer", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelDataLayer, raycastLevelDataLayerAllocate);

    // Register the list class for RaycastLevelData
	rb_cRaycastLevelDataProxyList = rb_define_class("RaycastLevelDataProxyList", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelDataProxyList, raycastLevelDataProxyListAllocate);


    _rb_define_method(rb_cRaycastLevelDataLayer,"[]",raycastLevelDataLayerGet);
	_rb_define_method(rb_cRaycastLevelDataLayer,"[]=",raycastLevelDataLayerSet);
    _rb_define_method(rb_cRaycastLevelDataLayer,"width",raycastLevelDataLayerWidth);
    _rb_define_method(rb_cRaycastLevelDataLayer,"height",raycastLevelDataLayerHeight);

    _rb_define_method(rb_cRaycastLevelDataProxyList,"[]",RaycastLevelDataProxyListGet);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"[]=",RaycastLevelDataProxyListSet);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"at",RaycastLevelDataProxyListGet);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"==",RaycastLevelDataProxyListEquals);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"size",RaycastLevelDataProxyListSize);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"length",RaycastLevelDataProxyListSize);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"first",RaycastLevelDataProxyListFirst);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"last",RaycastLevelDataProxyListLast);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"to_a",RaycastLevelDataProxyListToArray);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"to_ary",RaycastLevelDataProxyListToArray);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"to_s",RaycastLevelDataProxyListToString);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"inspect",RaycastLevelDataProxyListToString);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"pop",RaycastLevelDataProxyListPop);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"any",RaycastLevelDataProxyListAny);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"empty?",RaycastLevelDataProxyListEmpty);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"clear",RaycastLevelDataProxyListClear);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"delete_at",RaycastLevelDataProxyListRemoveAt);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"delete",RaycastLevelDataProxyListDelete);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"remove",RaycastLevelDataProxyListRemove);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"find_index",RaycastLevelDataProxyListIndexOf);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"index",RaycastLevelDataProxyListIndexOf);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"index_of",RaycastLevelDataProxyListIndexOf);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"last_index_of",RaycastLevelDataProxyListLastIndexOf);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"rindex",RaycastLevelDataProxyListLastIndexOf);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"add",RaycastLevelDataProxyListAdd);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"push",RaycastLevelDataProxyListAppend);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"append",RaycastLevelDataProxyListAppend);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"insert",RaycastLevelDataProxyListInsert);
	_rb_define_method(rb_cRaycastLevelDataProxyList,"add_all",RaycastLevelDataProxyListAddAll);	

}