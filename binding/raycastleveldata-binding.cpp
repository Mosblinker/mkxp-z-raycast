#include "raycast-binding-types.h"

VALUE rb_cRaycastLevelData = Qnil;
VALUE rb_cRaycastLevelDataLayer = Qnil;
VALUE rb_cRaycastLevelDataList = Qnil;

void RaycastLevelData::initIntVectorFromArray(VALUE arr, int size, std::vector<int>& vector, int defaultValue){
	vector.resize(size, defaultValue);
	Check_Type(arr, T_ARRAY);
	
	long len = RARRAY_LEN(arr);
	for (long i = 0; i < len && i < size; i++){
		VALUE cell = rb_ary_entry(arr, i);
		int value = 0;
		if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
			value = NUM2INT(cell);
		else
			rb_raise(rb_eArgError, "corrupted RaycastLevelData marshal data");
		vector.at(i) = value;
	}
}

void RaycastLevelData::initAudioFromArray(VALUE arr, RaycastPointerList<RaycastPositionalAudioState> audio){
	Check_Type(arr, T_ARRAY);
	
	long len = RARRAY_LEN(arr);
	audio.reserve(len);
	for (long i = 0; i < len; i++){
		VALUE temp = rb_ary_entry(arr, i);
		if (NIL_P(temp))
			audio.add(nullptr);
		else
			audio.add(getPrivateDataCheck<RaycastAudioState>(obj,RaycastAudioType))
	}
}

RaycastLevelData::RaycastLevelData(VALUE arr){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < 14)
		rb_raise(rb_eArgError, "corrupted RaycastLevelData marshal data");
	
	width = NUM2INT(rb_ary_entry(arr, 0));
	height = NUM2INT(rb_ary_entry(arr, 1));

	player = nullptr;
	if (!NIL_P(rb_ary_entry(arr, 2)))
		player = getPrivateDataCheck<RaycastPlayer>(rb_ary_entry(arr, 2), RaycastPlayerType);
	setFloorColor(&getPrivateDataCheck<Color>(rb_ary_entry(arr, 3), ColorType));
	setCeilingColor(&getPrivateDataCheck<Color>(rb_ary_entry(arr, 4), ColorType));

	int size = w*h;
	initIntVectorFromArray(rb_ary_entry(arr, 5),size,map,0);
	initIntVectorFromArray(rb_ary_entry(arr, 6),size,mapCollision,0);
	initIntVectorFromArray(rb_ary_entry(arr, 7),size,mapFlags,0x00000070);
	// initIntVectorFromArray(rb_ary_entry(arr, 8),size,floor,0);
	// initIntVectorFromArray(rb_ary_entry(arr, 9),size,ceiling,0);

	hsl.resize(size);
	hslRuby.resize(size, Qnil);

	VALUE mapArr = rb_ary_entry(arr, 10);
	Check_Type(mapArr, T_ARRAY);
	
	long len = RARRAY_LEN(mapArr);
	for (long i = 0; i < len && i < size; i++){
		VALUE cell = rb_ary_entry(mapArr, i);
		setHSL(i % width, i / width, &getPrivateDataCheck<ShiftHSL>(cell, ShiftHSLType));
	}

	VALUE objArr = rb_ary_entry(arr, 11);
	Check_Type(objArr, T_ARRAY);
	long objCount = RARRAY_LEN(objArr);
	objects.reserve(objCount);
	for (long i = 0; i < objCount; i++){
		VALUE obj = rb_ary_entry(objArr, i);
		if (NIL_P(obj))
			objects.add(nullptr);
		else
			objects.add(getPrivateDataCheck<RaycastObject>(obj,RaycastObjectType));
	}

	initAudioFromArray(rb_ary_entry(arr, 12), audioStates);
	initAudioFromArray(rb_ary_entry(arr, 13), oneShotAudio);
}

VALUE RaycastLevelData::intVectorToArray(std::vector<int>& vector, VALUE arr){
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);

	for (int i = 0; i < size(); i++){
		rb_ary_push(arr, vector.at(i));
	}
	
	return arr;
}

VALUE RaycastLevelData::audioToArray(RaycastPointerList<RaycastPositionalAudioState> audio, VALUE arr){
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);
	
	for (size_t i = 0; i < audio.size(); i++){
		rb_ary_push(arr, wrapRaycast(audio.get(i)));
	}
	return arr;
}

VALUE RaycastLevelData::toMarshalArray(VALUE arr) const{
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);

	rb_ary_push(arr, rb_fix_new(width));
	rb_ary_push(arr, rb_fix_new(height));
	rb_ary_push(arr, wrapRaycast(player));
	if (NIL_P(floorColorRuby))
		floorColorRuby = wrapObject(&floorC, ColorType);
	rb_ary_push(arr, floorColorRuby);
	if (NIL_P(ceilingColorRuby))
		ceilingColorRuby = wrapObject(&ceilingC, ColorType);
	rb_ary_push(arr, ceilingColorRuby);
	rb_ary_push(arr, intVectorToArray(map));
	rb_ary_push(arr, intVectorToArray(mapCollision));
	rb_ary_push(arr, intVectorToArray(mapFlags));
	rb_ary_push(arr, rb_ary_new());//intVectorToArray(floor));
	rb_ary_push(arr, rb_ary_new());//intVectorToArray(ceiling));

	VALUE hslArr = rb_ary_new();
	for (int i = 0; i < size(); i++){
		if (NIL_P(hslRuby.at(i)))
			hslRuby.at(i) = wrapObject(hsl.at(i), ShiftHSLType);
		rb_ary_push(hslArr, hslRuby.at(i));
	}
	rb_ary_push(arr, hslArr);

	VALUE objArr = rb_ary_new();
	for (size_t i = 0; i < objects.size(); i++){
		rb_ary_push(objArr, wrapRaycast(objects.get(i)));
	}
	rb_ary_push(arr, objArr);

	rb_ary_push(arr, audioToArray(audioStates));
	rb_ary_push(arr, audioToArray(oneShotAudio));
	return arr;
}

VALUE wrapRaycast(RaycastLevelData *obj){
	if (!obj)
		return Qnil;
	if (!NIL_P(obj->rubySelf))
		return obj->rubySelf;
	obj->rubySelf = TypedData_Wrap_Struct(rb_cRaycastLevelData, &RaycastLevelDataType, obj);
	return obj->rubySelf;
}

VALUE RaycastLevelDataLayer::get(int x, int y) const{
	if (!level->contains(x,y))
		return Qnil;
	switch(type){
		case 0:
			return rb_fix_new(level->get(x,y));
		case 1:
			return rb_fix_new(level->getCollision(x,y));
		case 2:
			return rb_bool_new(level->getHorizFlipped(x,y));
		case 3:
			return rb_bool_new(level->getVertFlipped(x,y));
		case 4:
			return rb_bool_new(level->getInverted(x,y));
		case 5:
			return rb_bool_new(level->getRotated(x,y));
		case 6:
			return rb_bool_new(level->getRedChannel(x,y));
		case 7:
			return rb_bool_new(level->getGreenChannel(x,y));
		case 8:
			return rb_bool_new(level->getBlueChannel(x,y));
		case 9:
			if (NIL_P(level->getHSLRuby(x,y))){
				level->setHSLRuby(x,y,wrapObject(&level->getHSL(x,y), ShiftHSLType));
			}
			return level->getHSLRuby(x,y);
		default:
			return rb_fix_new(level->get(x,y));
	}
}

void RaycastLevelDataLayer::set(int x, int y, VALUE value){
	int vInt = 0;
//	double vDouble = 0;
	bool vBool = false;
	if (type >= 2 && type < 9){
		if (value == Qtrue || value == Qfalse)
			vBool = value == Qtrue;
		else
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either true or false", rb_obj_classname(value));
//	} else if (type >= 5 && type < 8){
//		if (RB_FLOAT_TYPE_P(value) || FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
//			vDouble = NUM2DBL(value);
//		else
//			throw Exception(Exception::TypeError, "Argument 1 is %s, expected Float", rb_obj_classname(value));
	} else if (type != 9){
		if (FIXNUM_P(value) || RB_TYPE_P(value, T_BIGNUM))
			vInt = NUM2INT(value);
		else
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected Integer", rb_obj_classname(value));
	}
	switch(type){
		case 0:
			level->set(x,y,vInt);
			break;
		case 1:
			level->setCollision(x,y,vInt);
			break;
		case 2:
			level->setHorizFlipped(x,y,vBool);
			break;
		case 3:
			level->setVertFlipped(x,y,vBool);
			break;
		case 4:
			level->setInverted(x,y,vBool);
			break;
		case 5:
			level->setRotated(x,y,vBool);
			break;
		case 6:
			level->setRedChannel(x,y,vBool);
			break;
		case 7:
			level->setGreenChannel(x,y,vBool);
			break;
		case 8:
			level->setBlueChannel(x,y,vBool);
			break;
		case 9:
			{
				ShiftHSL *hsl = getPrivateDataCheck<ShiftHSL>(value, ShiftHSLType);
				level->setHSL(x,y,*hsl);
			}
			break;
		default:
			level->set(x,y,vInt);
	}
}

// Add RaycastLevelData class
static void raycastLevelDataMark(void *ptr){
	RaycastLevelData *data = static_cast<RaycastLevelData*>(ptr);
	if (data){
		for (auto i = data->getRubyLayers()->begin(); i != data->getRubyLayers()->end(); ++i){
			if (!NIL_P(i->second))
				rb_gc_mark(i->second);
		}
		for (int y = 0; y < data->height(); y++){
			for (int x = 0; x < data->width(); x++){
				rb_gc_mark(data->getHSLRuby(x,y));
			}
		}
		if (!NIL_P(data->getObjects().rubyProxy))
			rb_gc_mark(data->getObjects().rubyProxy);
		for (int i = 0; i < data->getObjects().size(); i++){
			if (data->getObjects().get(i) && !NIL_P(data->getObjects().get(i)->rubySelf))
				rb_gc_mark(data->getObjects().get(i)->rubySelf);
		}
		if (!NIL_P(data->getAudioStates().rubyProxy))
			rb_gc_mark(data->getAudioStates().rubyProxy);
		for (int i = 0; i < data->getAudioStates().size(); i++){
			if (data->getAudioStates().get(i) && !NIL_P(data->getAudioStates().get(i)->rubySelf))
				rb_gc_mark(data->getAudioStates().get(i)->rubySelf);
		}
		if (!NIL_P(data->getOneShotAudioStates().rubyProxy))
			rb_gc_mark(data->getOneShotAudioStates().rubyProxy);
		for (int i = 0; i < data->getOneShotAudioStates().size(); i++){
			if (data->getOneShotAudioStates().get(i) && !NIL_P(data->getOneShotAudioStates().get(i)->rubySelf))
				rb_gc_mark(data->getOneShotAudioStates().get(i)->rubySelf);
		}
		if (data->getPlayer() && !NIL_P(data->getPlayer()->rubySelf))
			rb_gc_mark(data->getPlayer()->rubySelf);
		if (!NIL_P(data->floorColorRuby))
			rb_gc_mark(data->floorColorRuby);
		if (!NIL_P(data->ceilingColorRuby))
			rb_gc_mark(data->ceilingColorRuby);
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

// Add proxy class for lists in level data
static void raycastLevelDataListMark(void *ptr){
	RaycastLevelDataList *o = static_cast<RaycastLevelDataList*>(ptr);
	if (o && !NIL_P(o->levelRuby)){
		rb_gc_mark(o->levelRuby);
	}
}

static void raycastLevelDataListFree(void *ptr){
	delete static_cast<RaycastLevelDataList*>(ptr);
}

const rb_data_type_t RaycastLevelDataListType = {
	"RaycastLevelDataList",
	{
		raycastLevelDataListMark,
		raycastLevelDataListFree,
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
	VALUE arr = Qnil;
	VALUE plr = Qnil;
	VALUE color1 = Qnil;
	VALUE color2 = Qnil;
//	VALUE floorArr = Qnil;
//	VALUE ceilingArr = Qnil;
	VALUE collisionArr = Qnil;
	
	rb_get_args(argc, argv, "iio|oooo", &width, &height, &plr, &color1, &color2, &arr, &collisionArr RB_ARG_END);
	
	RaycastPlayer* player = nullptr;
	if (!NIL_P(plr))
		player = getPrivateDataCheck<RaycastPlayer>(plr,RaycastPlayerType);
	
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
	
	data = new RaycastLevelData(width,height,player,*floor,*ceil);

	if (!NIL_P(arr)){
		Check_Type(arr, T_ARRAY);

		long rows = RARRAY_LEN(arr);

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

RB_METHOD_GUARD(raycastLevelDataGetPlayer){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return wrapRaycast(o->getPlayer());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetPlayer){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	VALUE plr;
	rb_get_args(argc, argv, "o", &plr RB_ARG_END);
	if (NIL_P(plr))
		o->setPlayer(nullptr);
	else{
		RaycastPlayer *player = getPrivateDataCheck<RaycastPlayer>(plr, RaycastPlayerType);
		o->setPlayer(player);
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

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
	VALUE layer = TypedData_Wrap_Struct(rb_cRaycastLevelDataLayer, &RaycastLevelDataLayerType, l);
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

RB_METHOD_GUARD(raycastLevelDataMap){
	RB_UNUSED_PARAM;
	
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataLayer(o,RAYCAST_LEVEL_DATA_MAP_LAYER);
}
RB_METHOD_GUARD_END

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

VALUE getRaycastLevelDataList(RaycastLevelData *o, int type){
	VALUE proxy = Qnil;
	switch(type){
		case 0:
			proxy = o->getObjects().rubyProxy;
			break;
		case 1:
			proxy = o->getAudioStates().rubyProxy;
			break;
		case 2:
			proxy = o->getOneShotAudioStates().rubyProxy;
			break;
		default:
			return Qnil;
	}
	if (NIL_P(proxy)){
		RaycastLevelDataList *l = new RaycastLevelDataList();
		l->level = o;
		l->type = type;
		l->levelRuby = o->rubySelf;
		proxy = TypedData_Wrap_Struct(rb_cRaycastLevelDataList, &RaycastLevelDataListType, l);
		switch(type){
			case 0:
				o->getObjects().rubyProxy = proxy;
				break;
			case 1:
				o->getAudioStates().rubyProxy = proxy;
				break;
			case 2:
				o->getOneShotAudioStates().rubyProxy = proxy;
				break;
		}
	}
	return proxy;
}

RB_METHOD_GUARD(raycastLevelDataObjects){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataList(o, 0);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataAudio){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataList(o, 1);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataAudioOneShot){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataList(o, 2);
}
RB_METHOD_GUARD_END

// Save and load methods
RB_METHOD(RaycastLevelDataMarshalDump){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return o->toMarshalArray();
}

RB_METHOD_GUARD(RaycastLevelDataMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastLevelData* o = new RaycastLevelData(arr);
	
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

// Add RaycastListDataList methods
static VALUE raycastLevelDataListAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelDataListType, nullptr);
}

RB_METHOD_GUARD(RaycastLevelDataListGet){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
	switch(o->type){
		case 0:
			return wrapRaycast(o->level->getObjects().getRuby(index));
		case 1:
			return wrapRaycast(o->level->getAudioStates().getRuby(index));
		case 2:
			return wrapRaycast(o->level->getOneShotAudioStates().getRuby(index));
		default:
			return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListFirst){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	switch(o->type){
		case 0:
			return wrapRaycast(o->level->getObjects().first());
		case 1:
			return wrapRaycast(o->level->getAudioStates().first());
		case 2:
			return wrapRaycast(o->level->getOneShotAudioStates().first());
		default:
			return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListLast){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	switch(o->type){
		case 0:
			return wrapRaycast(o->level->getObjects().last());
		case 1:
			return wrapRaycast(o->level->getAudioStates().last());
		case 2:
			return wrapRaycast(o->level->getOneShotAudioStates().last());
		default:
			return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListSet){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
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
		
		switch(o->type){
			case 1:
				o->level->getAudioStates().setRuby(index, audio);
				break;
			case 2:
				o->level->getOneShotAudioStates().setRuby(index, audio);
		}
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListAny){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	if (argc == 0){
		bool empty = true;
		switch(o->type){
			case 0:
				empty = o->level->getObjects().empty();
				break;
			case 1:
				empty = o->level->getAudioStates().empty();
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
			
			switch(o->type){
				case 1:
					contains = o->level->getAudioStates().contains(audio);
					break;
				case 2:
					contains = o->level->getOneShotAudioStates().contains(audio);
			}
		}
		return rb_bool_new(contains);
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListIndexOf){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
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
		
		switch(o->type){
			case 1:
				index = o->level->getAudioStates().indexOf(audio);
				break;
			case 2:
				index = o->level->getOneShotAudioStates().indexOf(audio);
		}
	}

	if (index < 0)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListLastIndexOf){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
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
		
		switch(o->type){
			case 1:
				index = o->level->getAudioStates().lastIndexOf(audio);
				break;
			case 2:
				index = o->level->getOneShotAudioStates().lastIndexOf(audio);
		}
	}

	if (index < 0)
		return Qnil;
	return rb_fix_new(index);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListEmpty){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	bool empty = true;
	switch(o->type){
		case 0:
			empty = o->level->getObjects().empty();
			break;
		case 1:
			empty = o->level->getAudioStates().empty();
			break;
		case 2:
			empty = o->level->getOneShotAudioStates().empty();
	}
	return rb_bool_new(empty);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListClear){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	switch(o->type){
		case 0:
			o->level->getObjects().clear();
			break;
		case 1:
			o->level->getAudioStates().clear();
			break;
		case 2:
			o->level->getOneShotAudioStates().clear();
	}
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListRemoveAt){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	int index;
	rb_get_args(argc, argv, "i", &index RB_ARG_END);
	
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
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListRemove){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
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
		switch(o->type){
			case 1:
				return wrapRaycast(o->level->getAudioStates().removeRuby(audio));
			case 2:
				return wrapRaycast(o->level->getOneShotAudioStates().removeRuby(audio));
		}
		return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListDelete){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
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
		switch(o->type){
			case 1:
				return wrapRaycast(o->level->getAudioStates().removeAllRuby(audio));
			case 2:
				return wrapRaycast(o->level->getOneShotAudioStates().removeAllRuby(audio));
		}
		return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListPop){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	switch(o->type){
		case 0:
			return wrapRaycast(o->level->getObjects().pop());
		case 1:
			return wrapRaycast(o->level->getAudioStates().pop());
		case 2:
			return wrapRaycast(o->level->getOneShotAudioStates().pop());
		default:
			return Qnil;
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListInsert){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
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
		switch(o->type){
			case 1:
				o->level->getAudioStates().addRuby(index, audio);
				break;
			case 2:
				o->level->getOneShotAudioStates().addRuby(index, audio);
		}
	}

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListAppend){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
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
		switch(o->type){
			case 1:
				o->level->getAudioStates().addRuby(audio);
				break;
			case 2:
				o->level->getOneShotAudioStates().addRuby(audio);
		}
	}
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListAdd){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	int index = o->level->getAudioStates().size();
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
		switch(o->type){
			case 1:
				o->level->getAudioStates().addRuby(index, audio);
				break;
			case 2:
				o->level->getOneShotAudioStates().addRuby(index, audio);
		}
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListToArray){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	VALUE arr = rb_ary_new();
	for (size_t i = 0; i < o->level->getAudioStates().size(); i++){
		VALUE value = Qnil;
		switch(o->type){
			case 0:
				value = wrapRaycast(o->level->getObjects().get(i));
				break;
			case 1:
				value = wrapRaycast(o->level->getAudioStates().get(i));
				break;
			case 2:
				value = wrapRaycast(o->level->getOneShotAudioStates().get(i));
		}
		rb_ary_push(arr, value);
	}
	return arr;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListToString){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	std::string str = "[";
	for (size_t i = 0; i < o->level->getAudioStates().size(); i++){
		if (i != 0)
			str += ", ";
		switch(o->type){
			case 0:
				str += o->level->getObjects().get(i)->toString();
				break;
			case 1:
				str += o->level->getAudioStates().get(i)->toString();
				break;
			case 2:
				str += o->level->getOneShotAudioStates().get(i)->toString();
		}
	}
	str += "]";
	return rb_str_new_cstr(str.c_str());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListSize){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
	size_t size = 0;
	switch(o->type){
		case 0:
			size = o->level->getObjects().size();
			break;
		case 1:
			size = o->level->getAudioStates().size();
			break;
		case 2:
			size = o->level->getOneShotAudioStates().size();
	}
	return rb_fix_new(size);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelDataListAddAll){
	RB_UNUSED_PARAM;
	RaycastLevelDataList *o = getPrivateData<RaycastLevelDataList>(self);
	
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
				switch(o->type){
					case 1:
						o->level->getAudioStates().addRuby(index, audio);
						break;
					case 2:
						o->level->getOneShotAudioStates().addRuby(index, audio);
				}
				return Qnil;
			}
		}
	} else if (rb_typeddata_is_kind_of(arr, &RaycastLevelDataListType)){
		RaycastLevelDataList* proxy = getPrivateData<RaycastLevelDataList>(arr);

		if (o->level == proxy->level){
			if (o->type == 0){
				std::vector<RaycastObject*> list;
				for (size_t i = 0; i < o->level->getObjects().size(); i++)
					list.push_back(o->level->getObjects().get(i));
				o->level->getObjects().addAllRuby(index, list);
			} else {
				std::vector<RaycastPositionalAudioState*> list;
				for (size_t i = 0; i < o->level->getAudioStates().size(); i++){
					switch(o->type){
						case 1:
							list.push_back(o->level->getAudioStates().get(i));
							break;
						case 2:
							list.push_back(o->level->getOneShotAudioStates().get(i));
					}
				}
				switch(o->type){
					case 1:
						o->level->getAudioStates().addAllRuby(index, list);
						break;
					case 2:
						o->level->getOneShotAudioStates().addAllRuby(index, list);
				}
				return Qnil;
			}
		} else {
			switch(o->type){
				case 0:
					o->level->getObjects().addAllRuby(proxy->level->getObjects());
					break;
				case 1:
					o->level->getAudioStates().addAllRuby(proxy->level->getAudioStates());
					break;
				case 2:
					o->level->getOneShotAudioStates().addAllRuby(proxy->level->getOneShotAudioStates());
			}
		}
	} else {
		throw Exception(Exception::TypeError, "Argument %d is %s, expected either Array or RaycastLevelDataList", arrayArg, rb_obj_classname(arr));
	}
	
	return *argv;
}
RB_METHOD_GUARD_END

//RB_METHOD_GUARD(RaycastLevelDataListEquals){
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

void raycastLevelDataBindingsInit(){
    // Register the RaycastLevelData class and methods
	rb_cRaycastLevelData = rb_define_class("RaycastLevelData", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelData, raycastLevelDataAllocate);

    // Register the layer class for RaycastLevelData
	rb_cRaycastLevelDataLayer = rb_define_class("RaycastLevelDataLayer", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelDataLayer, raycastLevelDataLayerAllocate);

    // Register the list class for RaycastLevelData
	rb_cRaycastLevelDataList = rb_define_class("RaycastLevelDataList", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelDataList, raycastLevelDataListAllocate);

    _rb_define_method(rb_cRaycastLevelData,"initialize",raycastLevelDataInitialize);
	_rb_define_method(rb_cRaycastLevelData,"width",raycastLevelDataWidth);
	_rb_define_method(rb_cRaycastLevelData,"height",raycastLevelDataHeight);
	_rb_define_method(rb_cRaycastLevelData,"size",raycastLevelDataSize);
	_rb_define_method(rb_cRaycastLevelData,"player",raycastLevelDataGetPlayer);
	_rb_define_method(rb_cRaycastLevelData,"player=",raycastLevelDataSetPlayer);
	_rb_define_method(rb_cRaycastLevelData,"floor_color",raycastLevelDataGetFloorColor);
	_rb_define_method(rb_cRaycastLevelData,"floor_color=",raycastLevelDataSetFloorColor);
	_rb_define_method(rb_cRaycastLevelData,"ceiling_color",raycastLevelDataGetCeilingColor);
	_rb_define_method(rb_cRaycastLevelData,"ceiling_color=",raycastLevelDataSetCeilingColor);
	_rb_define_method(rb_cRaycastLevelData,"contains?",raycastLevelDataContains);
	_rb_define_method(rb_cRaycastLevelData,"[]",raycastLevelDataGetMap);
	_rb_define_method(rb_cRaycastLevelData,"[]=",raycastLevelDataSetMap);

	_rb_define_method(rb_cRaycastLevelData,"map",raycastLevelDataMap);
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
	_rb_define_method(rb_cRaycastLevelData,"audio",raycastLevelDataAudio);
	_rb_define_method(rb_cRaycastLevelData,"one_shot_audio",raycastLevelDataAudioOneShot);

    // Save and load methods
    _rb_define_method(rb_cRaycastLevelData,"marshal_dump",RaycastLevelDataMarshalDump);
	_rb_define_method(rb_cRaycastLevelData,"marshal_load",RaycastLevelDataMarshalLoad);
	
	_rb_define_method(rb_cRaycastLevelDataLayer,"[]",raycastLevelDataLayerGet);
	_rb_define_method(rb_cRaycastLevelDataLayer,"[]=",raycastLevelDataLayerSet);
	
	_rb_define_method(rb_cRaycastLevelDataList,"[]",RaycastLevelDataListGet);
	_rb_define_method(rb_cRaycastLevelDataList,"at",RaycastLevelDataListGet);
	_rb_define_method(rb_cRaycastLevelDataList,"[]=",RaycastLevelDataListSet);
//	_rb_define_method(rb_cRaycastLevelDataList,"==",RaycastLevelDataListEquals);
	_rb_define_method(rb_cRaycastLevelDataList,"size",RaycastLevelDataListSize);
	_rb_define_method(rb_cRaycastLevelDataList,"length",RaycastLevelDataListSize);
	_rb_define_method(rb_cRaycastLevelDataList,"first",RaycastLevelDataListFirst);
	_rb_define_method(rb_cRaycastLevelDataList,"last",RaycastLevelDataListLast);
	_rb_define_method(rb_cRaycastLevelDataList,"to_a",RaycastLevelDataListToArray);
	_rb_define_method(rb_cRaycastLevelDataList,"to_ary",RaycastLevelDataListToArray);
	_rb_define_method(rb_cRaycastLevelDataList,"to_s",RaycastLevelDataListToString);
	_rb_define_method(rb_cRaycastLevelDataList,"inspect",RaycastLevelDataListToString);
	_rb_define_method(rb_cRaycastLevelDataList,"pop",RaycastLevelDataListPop);
	_rb_define_method(rb_cRaycastLevelDataList,"any",RaycastLevelDataListAny);
	_rb_define_method(rb_cRaycastLevelDataList,"empty?",RaycastLevelDataListEmpty);
	_rb_define_method(rb_cRaycastLevelDataList,"clear",RaycastLevelDataListClear);
	_rb_define_method(rb_cRaycastLevelDataList,"delete_at",RaycastLevelDataListRemoveAt);
	_rb_define_method(rb_cRaycastLevelDataList,"delete",RaycastLevelDataListDelete);
	_rb_define_method(rb_cRaycastLevelDataList,"remove",RaycastLevelDataListRemove);
	_rb_define_method(rb_cRaycastLevelDataList,"find_index",RaycastLevelDataListIndexOf);
	_rb_define_method(rb_cRaycastLevelDataList,"index",RaycastLevelDataListIndexOf);
	_rb_define_method(rb_cRaycastLevelDataList,"index_of",RaycastLevelDataListIndexOf);
	_rb_define_method(rb_cRaycastLevelDataList,"last_index_of",RaycastLevelDataListLastIndexOf);
	_rb_define_method(rb_cRaycastLevelDataList,"rindex",RaycastLevelDataListLastIndexOf);
	_rb_define_method(rb_cRaycastLevelDataList,"add",RaycastLevelDataListAdd);
	_rb_define_method(rb_cRaycastLevelDataList,"push",RaycastLevelDataListAppend);
	_rb_define_method(rb_cRaycastLevelDataList,"append",RaycastLevelDataListAppend);
	_rb_define_method(rb_cRaycastLevelDataList,"insert",RaycastLevelDataListInsert);
	_rb_define_method(rb_cRaycastLevelDataList,"add_all",RaycastLevelDataListAddAll);	
}