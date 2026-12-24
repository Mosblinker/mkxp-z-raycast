#include "raycast-binding-types.h"

VALUE rb_cRaycastLevelData = Qnil;
VALUE rb_cRaycastLevelDataLayer = Qnil;
VALUE rb_cRaycastLevelDataObjects = Qnil;

// RaycastLevelData layer proxy
struct RaycastLevelDataLayer{
	RaycastLevelData *level;
	RaycastLevelDataLayerTypeEnum type;
	VALUE levelRuby;
	
	VALUE get(int x, int y){
		if (!level->contains(x,y))
			return Qnil;
		switch(type){
			case 0:
				return rb_bool_new(level->getHorizFlipped(x,y));
			case 1:
				return rb_bool_new(level->getVertFlipped(x,y));
			case 2:
				return rb_bool_new(level->getInverted(x,y));
			case 3:
				return rb_bool_new(level->getRotated(x,y));
			case 4:
				return rb_bool_new(level->getRedChannel(x,y));
			case 5:
				return rb_bool_new(level->getGreenChannel(x,y));
			case 6:
				return rb_bool_new(level->getBlueChannel(x,y));
			case 7:
				if (NIL_P(level->getHSLRuby(x,y))){
					level->setHSLRuby(x,y,wrapObject(&level->getHSL(x,y), ShiftHSLType));
				}
				return level->getHSLRuby(x,y);
			case 8:
				return rb_fix_new(level->getCollision(x,y));
			default:
				return rb_fix_new(level->get(x,y));
		}
	}
	
	void set(int x, int y, VALUE value){
		int vInt = 0;
//		double vDouble = 0;
		bool vBool = false;
		if (type >= 0 && type < 7){
			if (value == Qtrue || value == Qfalse)
				vBool = value == Qtrue;
			else
				throw Exception(Exception::TypeError, "Argument 1 is %s, expected either true or false", rb_obj_classname(value));
//		} else if (type >= 5 && type < 8){
//			if (RB_FLOAT_TYPE_P(value) || FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
//				vDouble = NUM2DBL(value);
//			else
//				throw Exception(Exception::TypeError, "Argument 1 is %s, expected Float", rb_obj_classname(value));
		} else if (type != 7){
			if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
				vInt = NUM2INT(value);
			else
				throw Exception(Exception::TypeError, "Argument 1 is %s, expected Integer", rb_obj_classname(value));
		}
		switch(type){
			case 0:
				level->setHorizFlipped(x,y,vBool);
				break;
			case 1:
				level->setVertFlipped(x,y,vBool);
				break;
			case 2:
				level->setInverted(x,y,vBool);
				break;
			case 3:
				level->setRotated(x,y,vBool);
				break;
			case 4:
				level->setRedChannel(x,y,vBool);
				break;
			case 5:
				level->setGreenChannel(x,y,vBool);
				break;
			case 6:
				level->setBlueChannel(x,y,vBool);
				break;
			case 7:
				{
					ShiftHSL *hsl = getPrivateDataCheck<ShiftHSL>(value, ShiftHSLType);
					level->setHSL(x,y,*hsl);
				}
				break;
			case 8:
				level->setCollision(x,y,vInt);
				break;
			default:
				level->set(x,y,vInt);
		}
	}
};

// Add proxy class for objects in level data
struct RaycastLevelDataObjects{
	RaycastLevelData *level;
	VALUE levelRuby;
};

// Add RaycastLevelData class
static void raycastLevelDataMark(void *ptr){
	RaycastLevelData *data = static_cast<RaycastLevelData*>(ptr);
	if (data){
		for (auto i = data->getRubyLayers()->begin(); i != data->getRubyLayers()->end(); ++i){
			if (!NIL_P(i->second))
				rb_gc_mark(i->second);
		}
		rb_gc_mark(data->objArrRuby);
		for (int i = 0; i < data->getObjectCount(); i++){
			if (data->getObject(i) && data->getObject(i)->rubySelf)
				rb_gc_mark(data->getObject(i)->rubySelf);
		}
	}
}

static void raycastLevelDataFree(void *ptr){
	delete static_cast<RaycastLevelData*>(ptr);
}

const rb_data_type_t RaycastLevelDataType = {
	"RaycastLevelData",
	{
		raycastLevelDataMark,
		raycastLevelDataFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastLevelDataAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelDataType, nullptr);
}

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

// Add proxy class for objects in level data
static void raycastLevelDataObjectsMark(void *ptr){
	RaycastLevelDataObjects *o = static_cast<RaycastLevelDataObjects*>(ptr);
	if (o && !NIL_P(o->levelRuby)){
		rb_gc_mark(o->levelRuby);
	}
}

static void raycastLevelDataObjectsFree(void *ptr){
	delete static_cast<RaycastLevelDataObjects*>(ptr);
}

const rb_data_type_t RaycastLevelDataObjectsType = {
	"RaycastLevelDataObjects",
	{
		raycastLevelDataObjectsMark,
		raycastLevelDataObjectsFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastLevelData methods
RB_METHOD_GUARD(raycastLevelDataInitialize){
	RaycastLevelData *data = 0;
	
	int width, height;
	VALUE arr;
	VALUE color1 = Qnil;
	VALUE color2 = Qnil;
//	VALUE floorArr = Qnil;
//	VALUE ceilingArr = Qnil;
	VALUE collisionArr = Qnil;
	
	rb_get_args(argc, argv, "iio|ooo", &width, &height, &arr, &color1, &color2, &collisionArr RB_ARG_END);
	
	Check_Type(arr, T_ARRAY);
	
	long rows = RARRAY_LEN(arr);
	
	Color *floor = 0;
	Color *ceil = 0;
	
	if (NIL_P(color1))
		floor = new Color(0,0,0);
	else if (FIXNUM_P(color1) || RB_TYPE_P(color1, T_BIGNUM)){
		int i = NUM2INT(color1);
		floor = new Color((i >> 16) & 0xFF,(i >> 8) & 0xFF, i & 0xFF);
	} else {
		floor = getPrivateDataCheck<Color>(color1, ColorType);
	}
	
	if (NIL_P(color2))
		ceil = new Color(0,0,0,255.0);
	else if (FIXNUM_P(color2) || RB_TYPE_P(color2, T_BIGNUM)){
		int i = NUM2INT(color2);
		ceil = new Color((i >> 16) & 0xFF,(i >> 8) & 0xFF, i & 0xFF);
	} else {
		ceil = getPrivateDataCheck<Color>(color2, ColorType);
	}
	
	data = new RaycastLevelData(width,height,*floor,*ceil);
	
	for (long y = 0; y < rows && y < height; y++){
		VALUE row = rb_ary_entry(arr, y);
		Check_Type(row, T_ARRAY);
		
		long columns = RARRAY_LEN(row);
		
		for (long x = 0; x < columns && x < width; x++){
			VALUE cell = rb_ary_entry(row, x);
			int value = 0;
			if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
				value = NUM2INT(cell);
			else
				throw Exception(Exception::TypeError, "Map value at [%ld][%ld] must be an Integer", x, y);
			data->set(x,y,value);
			if (value != 0)
				data->setCollision(x,y,1);
		}
	}
	
//	if (!NIL_P(floorArr)){
//		Check_Type(floorArr, T_ARRAY);
//		
//		long rows1 = RARRAY_LEN(floorArr);
//		for (long y = 0; y < rows1 && y < height; y++){
//			VALUE row = rb_ary_entry(floorArr, y);
//			Check_Type(row, T_ARRAY);
//			
//			long columns = RARRAY_LEN(row);
//			
//			for (long x = 0; x < columns && x < width; x++){
//				VALUE cell = rb_ary_entry(row, x);
//				int value = 0;
//				if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
//					value = NUM2INT(cell);
//				else
//					throw Exception(Exception::TypeError, "Floor value at [%ld][%ld] must be an Integer", x, y);
//				data->setFloor(x,y,value);
//			}
//		}
//	}
//	
//	if (!NIL_P(ceilingArr)){
//		Check_Type(ceilingArr, T_ARRAY);
//		
//		long rows1 = RARRAY_LEN(ceilingArr);
//		for (long y = 0; y < rows1 && y < height; y++){
//			VALUE row = rb_ary_entry(ceilingArr, y);
//			Check_Type(row, T_ARRAY);
//			
//			long columns = RARRAY_LEN(row);
//			
//			for (long x = 0; x < columns && x < width; x++){
//				VALUE cell = rb_ary_entry(row, x);
//				int value = 0;
//				if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
//					value = NUM2INT(cell);
//				else
//					throw Exception(Exception::TypeError, "Ceiling value at [%ld][%ld] must be an Integer", x, y);
//				data->setCeiling(x,y,value);
//			}
//		}
//	}
	
	if (!NIL_P(collisionArr)){
		Check_Type(collisionArr, T_ARRAY);
		
		long rows1 = RARRAY_LEN(collisionArr);
		for (long y = 0; y < rows1 && y < height; y++){
			VALUE row = rb_ary_entry(collisionArr, y);
			Check_Type(row, T_ARRAY);
			
			long columns = RARRAY_LEN(row);
			
			for (long x = 0; x < columns && x < width; x++){
				VALUE cell = rb_ary_entry(row, x);
				int value = 0;
				if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
					value = NUM2INT(cell);
				else
					throw Exception(Exception::TypeError, "Collision value at [%ld][%ld] must be an Integer", x, y);
				data->setCollision(x,y,value);
			}
		}
	}
	
	RTYPEDDATA_DATA(self) = data;
	data->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

RB_METHOD(raycastLevelDataWidth){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	return rb_fix_new(o->width());
}

RB_METHOD(raycastLevelDataHeight){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	return rb_fix_new(o->height());
}

RB_METHOD(raycastLevelDataSize){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	return rb_fix_new(o->size());
}

RB_METHOD(raycastLevelDataGetFloorColor){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	if (NIL_P(o->floorColorRuby))
		o->floorColorRuby = wrapObject(&o->getFloorColor(),ColorType);
	return o->floorColorRuby;
}

RB_METHOD_GUARD(raycastLevelDataSetFloorColor){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	VALUE color;
	
	rb_get_args(argc, argv, "o", &color RB_ARG_END);
	
	Color *c = getPrivateDataCheck<Color>(color, ColorType);
	o->setFloorColor(*c);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD(raycastLevelDataGetCeilingColor){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	if (NIL_P(o->ceilingColorRuby))
		o->ceilingColorRuby = wrapObject(&o->getCeilingColor(),ColorType);
	return o->ceilingColorRuby;
}

RB_METHOD_GUARD(raycastLevelDataSetCeilingColor){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	VALUE color;
	
	rb_get_args(argc, argv, "o", &color RB_ARG_END);
	
	Color *c = getPrivateDataCheck<Color>(color, ColorType);
	o->setCeilingColor(*c);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataContains){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	int x,y;
	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
	return rb_bool_new(o->contains(x,y));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataGetMap){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	int x,y;
	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
	return rb_fix_new(o->get(x,y));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetMap){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	int x,y,value;
	rb_get_args(argc, argv, "iii", &x, &y, &value RB_ARG_END);
	o->set(x,y,value);
	return *argv;
}
RB_METHOD_GUARD_END

VALUE getRaycastLevelDataLayer(RaycastLevelData *o, RaycastLevelDataLayerTypeEnum type){
	if (o->hasRubyLayer(type)){
		VALUE layer = o->getRubyLayer(type);
		if (!NIL_P(layer))
			return layer;
	}
	RaycastLevelDataLayer *l = new RaycastLevelDataLayer();
	l->level = o;
	l->type = type;
	l->levelRuby = o->rubySelf;
	VALUE layer = wrapObject(l,RaycastLevelDataLayerType);
	o->setRubyLayer(type,layer);
	return layer;
}

//RB_METHOD_GUARD(raycastLevelDataGetFloor){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
//	int x,y;
//	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
//	return rb_fix_new(o->getFloor(x,y));
//}
//RB_METHOD_GUARD_END
//
//RB_METHOD_GUARD(raycastLevelDataSetFloor){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
//	int x,y,value;
//	rb_get_args(argc, argv, "iii", &x, &y, &value RB_ARG_END);
//	o->setFloor(x,y,value);
//	return *argv;
//}
//RB_METHOD_GUARD_END
//
//RB_METHOD_GUARD(raycastLevelDataGetCeiling){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
//	int x,y;
//	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
//	return rb_fix_new(o->getCeiling(x,y));
//}
//RB_METHOD_GUARD_END
//
//RB_METHOD_GUARD(raycastLevelDataSetCeiling){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
//	int x,y,value;
//	rb_get_args(argc, argv, "iii", &x, &y, &value RB_ARG_END);
//	o->setCeiling(x,y,value);
//	return *argv;
//}
//RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataCollision){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_COLLISION_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataHorizFlipped){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_HORIZ_FLIPPED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataVertFlipped){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_VERT_FLIPPED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataInverted){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_INVERTED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataRotated){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_ROTATED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataHSL){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_HSL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataRedChannel){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_RED_CHANNEL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataGreenChannel){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_GREEN_CHANNEL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataBlueChannel){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_BLUE_CHANNEL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetHSL){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	int x,y;
	double h, s, l;
	rb_get_args(argc, argv, "iifff", &x, &y, &h, &s, &l RB_ARG_END);
	
	GFX_GUARD_EXC(o->setHSL(x,y,h,s,l););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataObjects){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	if (NIL_P(o->objArrRuby)){
		RaycastLevelDataObjects *objArr = new RaycastLevelDataObjects();
		objArr->level = o;
		objArr->levelRuby = o->rubySelf;
		o->objArrRuby = wrapObject(objArr, RaycastLevelDataObjectsType);
	}
	
	return o->objArrRuby;
}
RB_METHOD_GUARD_END

// Save and load methods
RB_METHOD(RaycastLevelDataMarshalDump){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	VALUE arr = rb_ary_new();
	rb_ary_push(arr, rb_fix_new(o->width()));
	rb_ary_push(arr, rb_fix_new(o->height()));
	rb_ary_push(arr, wrapObject(new Color(o->getFloorColor()), ColorType));
	rb_ary_push(arr, wrapObject(new Color(o->getCeilingColor()), ColorType));
	VALUE map = rb_ary_new();
	for (int y = 0; y < o->height(); y++){
		VALUE row = rb_ary_new();
		for (int x = 0; x < o->width(); x++){
			rb_ary_push(row, o->get(x,y));
		}
		rb_ary_push(map, row);
	}
	rb_ary_push(arr, map);
	
	return arr;
}

RB_METHOD_GUARD(RaycastLevelDataMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < 5)
		rb_raise(rb_eArgError, "corrupted RaycastLevelData marshal data");
	
	int width = NUM2INT(rb_ary_entry(arr, 0));
	int height = NUM2INT(rb_ary_entry(arr, 1));
	Color *floor = getPrivateDataCheck<Color>(rb_ary_entry(arr, 2), ColorType);
	Color *ceiling = getPrivateDataCheck<Color>(rb_ary_entry(arr, 3), ColorType);
	VALUE map = rb_ary_entry(arr, 4);
	Check_Type(map, T_ARRAY);
	RaycastLevelData *o = new RaycastLevelData(width,height,*floor,*ceiling);
	
	long rows = RARRAY_LEN(map);
	for (long y = 0; y < rows && y < height; y++){
		VALUE row = rb_ary_entry(map, y);
		Check_Type(row, T_ARRAY);
		
		long columns = RARRAY_LEN(row);
		
		for (long x = 0; x < columns && x < width; x++){
			VALUE cell = rb_ary_entry(row, x);
			int value = 0;
			if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
				value = NUM2INT(cell);
			else
				rb_raise(rb_eArgError, "corrupted RaycastLevelData marshal data");
			o->set(x,y,value);
		}
	}
	
//	VALUE objects = rb_ary_entry(arr, 5);
//	Check_Type(objects, T_ARRAY);
//	long objCount = RARRAY_LEN(objects);
//	for (long i = 0; i < objCount; i++){
//		VALUE obj = rb_ary_entry(objects, i);
//		for 
//	}
	
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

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

static VALUE raycastLevelDataObjectsAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelDataObjectsType, nullptr);
}

// RaycastLevelDataObjects methods
RB_METHOD_GUARD(RaycastLevelDataObjectsGet){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	return wrapRaycastObject(o->level->getObject(index));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsSet){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	int index;
	VALUE obj;
	rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
	RaycastObject *rayObj = getPrivateDataCheck<RaycastObject>(obj, RaycastObjectType);
	
	o->level->setObject(index,rayObj);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsInsert){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	int index;
	VALUE obj;
	rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
	RaycastObject *rayObj = getPrivateDataCheck<RaycastObject>(obj, RaycastObjectType);
	
	o->level->addObject(index, rayObj);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsAppend){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	VALUE obj;
	rb_get_args(argc, argv, "o", &obj RB_ARG_END);
	RaycastObject *rayObj = getPrivateDataCheck<RaycastObject>(obj, RaycastObjectType);
	
	o->level->addObject(rayObj);
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsAdd){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	if (argc == 1){
		VALUE obj;
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
		RaycastObject *rayObj = getPrivateDataCheck<RaycastObject>(obj, RaycastObjectType);
		o->level->addObject(rayObj);
	} else {
		int index;
		VALUE obj;
		rb_get_args(argc, argv, "io", &index, &obj RB_ARG_END);
		RaycastObject *rayObj = getPrivateDataCheck<RaycastObject>(obj, RaycastObjectType);
		o->level->addObject(index,rayObj);
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsRemove){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	o->level->removeObject(index);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsClear){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	o->level->removeAllObjects();
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataObjectsSize){
	RB_UNUSED_PARAM;
	RaycastLevelDataObjects *o = getPrivateData<RaycastLevelDataObjects>(self);
	
	return rb_fix_new(o->level->getObjectCount());
}
RB_METHOD_GUARD_END

void raycastLevelDataBindingsInit(){
    // Register the RaycastLevelData class and methods
	rb_cRaycastLevelData = rb_define_class("RaycastLevelData", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelData, raycastLevelDataAllocate);

    // Register the layer class for RaycastLevelData
	rb_cRaycastLevelDataLayer = rb_define_class("RaycastLevelDataLayer", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelDataLayer, raycastLevelDataLayerAllocate);

    // Register the objects class for RaycastLevelData
	rb_cRaycastLevelDataObjects = rb_define_class("RaycastLevelDataObjects", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelDataObjects, raycastLevelDataObjectsAllocate);

    _rb_define_method(rb_cRaycastLevelData,"initialize",raycastLevelDataInitialize);
	_rb_define_method(rb_cRaycastLevelData,"width",raycastLevelDataWidth);
	_rb_define_method(rb_cRaycastLevelData,"height",raycastLevelDataHeight);
	_rb_define_method(rb_cRaycastLevelData,"size",raycastLevelDataSize);
	_rb_define_method(rb_cRaycastLevelData,"floor_color",raycastLevelDataGetFloorColor);
	_rb_define_method(rb_cRaycastLevelData,"floor_color=",raycastLevelDataSetFloorColor);
	_rb_define_method(rb_cRaycastLevelData,"ceiling_color",raycastLevelDataGetCeilingColor);
	_rb_define_method(rb_cRaycastLevelData,"ceiling_color=",raycastLevelDataSetCeilingColor);
	_rb_define_method(rb_cRaycastLevelData,"contains?",raycastLevelDataContains);
	_rb_define_method(rb_cRaycastLevelData,"[]",raycastLevelDataGetMap);
	_rb_define_method(rb_cRaycastLevelData,"[]=",raycastLevelDataSetMap);
//	_rb_define_method(rb_cRaycastLevelData,"floor",raycastLevelDataFloor);
//	_rb_define_method(rb_cRaycastLevelData,"ceiling",raycastLevelDataCeiling);
	_rb_define_method(rb_cRaycastLevelData,"collision",raycastLevelDataCollision);
	_rb_define_method(rb_cRaycastLevelData,"flipped_horizontally",raycastLevelDataHorizFlipped);
	_rb_define_method(rb_cRaycastLevelData,"flipped_vertically",raycastLevelDataVertFlipped);
	_rb_define_method(rb_cRaycastLevelData,"rotated",raycastLevelDataRotated);
	_rb_define_method(rb_cRaycastLevelData,"inverted",raycastLevelDataInverted);
	_rb_define_method(rb_cRaycastLevelData,"hsl",raycastLevelDataHSL);
	_rb_define_method(rb_cRaycastLevelData,"set_hsl",raycastLevelDataSetHSL);
	_rb_define_method(rb_cRaycastLevelData,"red_channel",raycastLevelDataRedChannel);
	_rb_define_method(rb_cRaycastLevelData,"green_channel",raycastLevelDataGreenChannel);
	_rb_define_method(rb_cRaycastLevelData,"blue_channel",raycastLevelDataBlueChannel);
	_rb_define_method(rb_cRaycastLevelData,"objects",raycastLevelDataObjects);

    // Save and load methods
    _rb_define_method(rb_cRaycastLevelData,"marshal_dump",RaycastLevelDataMarshalDump);
	_rb_define_method(rb_cRaycastLevelData,"marshal_load",RaycastLevelDataMarshalLoad);
	
	
	_rb_define_method(rb_cRaycastLevelDataLayer,"[]",raycastLevelDataLayerGet);
	_rb_define_method(rb_cRaycastLevelDataLayer,"[]=",raycastLevelDataLayerSet);
	
	_rb_define_method(rb_cRaycastLevelDataObjects,"[]",RaycastLevelDataObjectsGet);
	_rb_define_method(rb_cRaycastLevelDataObjects,"[]=",RaycastLevelDataObjectsSet);
	_rb_define_method(rb_cRaycastLevelDataObjects,"insert",RaycastLevelDataObjectsInsert);
	_rb_define_method(rb_cRaycastLevelDataObjects,"push",RaycastLevelDataObjectsAppend);
	_rb_define_method(rb_cRaycastLevelDataObjects,"append",RaycastLevelDataObjectsAppend);
	_rb_define_method(rb_cRaycastLevelDataObjects,"add",RaycastLevelDataObjectsAdd);
	_rb_define_method(rb_cRaycastLevelDataObjects,"remove",RaycastLevelDataObjectsRemove);
	_rb_define_method(rb_cRaycastLevelDataObjects,"clear",RaycastLevelDataObjectsClear);
	_rb_define_method(rb_cRaycastLevelDataObjects,"size",RaycastLevelDataObjectsSize);
}