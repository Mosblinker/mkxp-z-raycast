#include "raycast-binding-types.h"

VALUE rb_cRaycastLevelData = Qnil;

static int addAudioToLevel(VALUE key, VALUE value, VALUE arg){
	RaycastLevelData *obj = reinterpret_cast<RaycastLevelData*>(arg);
	
	// Check the values provided
	std::string k = getSymbolOrStringKey(key);
	RaycastPositionalAudioState* audio = nullptr;
	if (!NIL_P(value))
		audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
	
	obj->getAudioStates().put(k, audio);
	
	return ST_CONTINUE;
}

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

void RaycastLevelData::initAudioFromArray(VALUE arr, RaycastPointerList<RaycastPositionalAudioState>& audio){
	Check_Type(arr, T_ARRAY);
	
	long len = RARRAY_LEN(arr);
	audio.reserve(len);
	for (long i = 0; i < len; i++){
		VALUE temp = rb_ary_entry(arr, i);
		if (NIL_P(temp))
			audio.add(nullptr);
		else
			audio.add(getPrivateDataCheck<RaycastPositionalAudioState>(temp,PositionalRaycastAudioType));
	}
}

RaycastLevelData::RaycastLevelData(VALUE arr){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < 14)
		rb_raise(rb_eArgError, "corrupted RaycastLevelData marshal data");
	
	w = NUM2INT(rb_ary_entry(arr, 0));
	h = NUM2INT(rb_ary_entry(arr, 1));

	player = nullptr;
	if (!NIL_P(rb_ary_entry(arr, 2)))
		player = getPrivateDataCheck<RaycastPlayer>(rb_ary_entry(arr, 2), RaycastPlayerType);
	setFloorColor(*getPrivateDataCheck<Color>(rb_ary_entry(arr, 3), ColorType));
	setCeilingColor(*getPrivateDataCheck<Color>(rb_ary_entry(arr, 4), ColorType));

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
		setHSL(i % w, i / w, *getPrivateDataCheck<ShiftHSL>(cell, ShiftHSLType));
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

	VALUE audioHash = rb_ary_entry(arr, 12);
	Check_Type(audioHash, T_HASH);
	long aLen = RHASH_SIZE(audioHash);
	if (aLen > 0){
		audioStates.reserve(aLen);
		rb_hash_foreach(audioHash,addAudioToLevel,reinterpret_cast<VALUE>(this));
	}

	initAudioFromArray(rb_ary_entry(arr, 13), oneShotAudio);
}

VALUE RaycastLevelData::intVectorToArray(const std::vector<int>& vector, VALUE arr) const{
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);

	for (int i = 0; i < size(); i++){
		rb_ary_push(arr, vector.at(i));
	}
	
	return arr;
}

VALUE RaycastLevelData::audioToArray(const RaycastPointerList<RaycastPositionalAudioState>& audio, VALUE arr) const{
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

	rb_ary_push(arr, rb_fix_new(w));
	rb_ary_push(arr, rb_fix_new(h));
	rb_ary_push(arr, wrapRaycast(player));
	rb_ary_push(arr, wrapObject(new Color(floorC), ColorType));
	rb_ary_push(arr, wrapObject(new Color(ceilingC), ColorType));
	rb_ary_push(arr, intVectorToArray(map));
	rb_ary_push(arr, intVectorToArray(mapCollision));
	rb_ary_push(arr, intVectorToArray(mapFlags));
	rb_ary_push(arr, rb_ary_new());//intVectorToArray(floor));
	rb_ary_push(arr, rb_ary_new());//intVectorToArray(ceiling));

	VALUE hslArr = rb_ary_new();
	for (int i = 0; i < size(); i++){
		rb_ary_push(hslArr, wrapObject(new ShiftHSL(hsl.at(i)), ShiftHSLType));
	}
	rb_ary_push(arr, hslArr);

	VALUE objArr = rb_ary_new();
	for (size_t i = 0; i < objects.size(); i++){
		rb_ary_push(objArr, wrapRaycast(objects.get(i)));
	}
	rb_ary_push(arr, objArr);

	VALUE audio = rb_hash_new();
	for (auto it = audioStates.begin(); it != audioStates.end(); ++it){
		VALUE key = rb_str_new_cstr(it->first.c_str());
		VALUE val = wrapRaycast(it->second);
		rb_hash_aset(audio, key, val);
	}
	rb_ary_push(arr, audio);
	rb_ary_push(arr, audioToArray(oneShotAudio));
	return arr;
}

void RaycastLevelData::setHSL(int x, int y, double h, double s, double l){
	int index = getIndex(x,y,true);
	hsl.at(index).set(h,s,l);

	if (!NIL_P(hslRuby.at(index))){
		ShiftHSL *wrapped = getPrivateDataCheck<ShiftHSL>(hslRuby.at(index), ShiftHSLType);
		hslCon.at(index).block();
		wrapped->set(h, s, l);
		hslCon.at(index).unblock();
	}
}

void RaycastLevelData::updateHeapColor(const Color &color, VALUE ruby, sigslot::connection con){
	if (!NIL_P(ruby)){
		Color *wrapped = getPrivateDataCheck<Color>(ruby, ColorType);
		con.block();
		wrapped->set(color.red, color.green, color.blue, color.alpha);
		con.unblock();
	}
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
				ShiftHSL *copy = new ShiftHSL(level->getHSL(x,y));
				level->bindHSL(x,y,copy);
				level->setHSLRuby(x,y,wrapObject(copy, ShiftHSLType));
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
		for (auto it = data->getAudioStates().begin(); it != data->getAudioStates().end(); ++it){
			if (it->second && !NIL_P(it->second->rubySelf))
				rb_gc_mark(it->second->rubySelf);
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
	// if (NIL_P(o->floorColorRuby))
	// 	o->floorColorRuby = wrapObject(&o->getFloorColor(),ColorType);
	// return o->floorColorRuby;
	return wrapObject(new Color(o->getFloorColor()),ColorType);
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
	// if (NIL_P(o->ceilingColorRuby))
	// 	o->ceilingColorRuby = wrapObject(&o->getCeilingColor(),ColorType);
	// return o->ceilingColorRuby;
	return wrapObject(new Color(o->getCeilingColor()),ColorType);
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

RB_METHOD_GUARD(RaycastLevelDataProxyGetMap){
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

RB_METHOD_GUARD(raycastLevelDataGetScreenHorizFlipped){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getScreenHorizFlipped(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetScreenHorizFlipped){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenHorizFlipped(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataGetScreenVertFlipped){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getScreenVertFlipped(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetScreenVertFlipped){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenVertFlipped(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataGetScreenInverted){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getScreenInverted(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetScreenInverted){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenInverted(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataGetScreenRedChannel){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getScreenRedChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetScreenRedChannel){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenRedChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataGetScreenGreenChannel){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getScreenGreenChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetScreenGreenChannel){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenGreenChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataGetScreenBlueChannel){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getScreenBlueChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataSetScreenBlueChannel){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenBlueChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

VALUE getRaycastLevelDataProxyList(RaycastLevelData *o, int type){
	VALUE proxy = Qnil;
	switch(type){
		case 0:
			proxy = o->getObjects().rubyProxy;
			break;
		case 1:
			proxy = o->getOneShotAudioStates().rubyProxy;
			break;
		default:
			return Qnil;
	}
	if (NIL_P(proxy)){
		RaycastLevelDataProxyList *l = new RaycastLevelDataProxyList();
		l->level = o;
		l->type = type;
		l->levelRuby = o->rubySelf;
		proxy = TypedData_Wrap_Struct(rb_cRaycastLevelDataProxyList, &RaycastLevelDataProxyListType, l);
		switch(type){
			case 0:
				o->getObjects().rubyProxy = proxy;
				break;
			case 1:
				o->getOneShotAudioStates().rubyProxy = proxy;
				break;
		}
	}
	return proxy;
}

VALUE getRaycastLevelDataProxyMap(RaycastLevelData *o){
	VALUE proxy = o->getAudioStates().rubyProxy;
	if (NIL_P(proxy)){
		RaycastLevelDataProxyMap* m = new RaycastLevelDataProxyMap();
		m->level = o;
		m->levelRuby = o->rubySelf;
		proxy = TypedData_Wrap_Struct(rb_cRaycastLevelDataProxyMap, &RaycastLevelDataProxyMapType, m);
		o->getAudioStates().rubyProxy = proxy;
	}
	return proxy;
}

RB_METHOD_GUARD(raycastLevelDataObjects){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataProxyList(o, 0);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataAudio){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataProxyMap(o);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataAudioOneShot){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);
	
	return getRaycastLevelDataProxyList(o, 1);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataPlayAudioOneShot){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);

	if (argc == 1){
		VALUE obj;
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
		RaycastPositionalAudioState *audio = getPrivateDataCheck<RaycastPositionalAudioState>(obj, PositionalRaycastAudioType);
		o->playOneShotAudio(*audio);
	} else if (argc == 3){
		double x, y;
		VALUE obj;
		rb_get_args(argc, argv, "ffo", &x, &y, &obj RB_ARG_END);

		if (rb_typeddata_is_kind_of(obj, &RaycastAudioType)){
			RaycastAudioState *audio = getPrivateData<RaycastAudioState>(obj);
			o->playOneShotAudio(x,y,*audio);
		} else {
			Check_Type(obj, T_STRING);
			o->playOneShotAudio(x,y,std::string(RSTRING_PTR(obj), RSTRING_LEN(obj)));
		}
	} else{
		double x, y;
		const char* str;
		double volume = 100.0;
		double pitch = 100.0;
		int loops = 0;
		double refDist = 2.0;
		double maxDist = 20.0;
		double rolloff = 100.0;
		double range = 16.0;
		bool blocked = true;
		bool muffle = true;
		rb_get_args(argc, argv, "ffzf|ffifffbb", &x, &y, &str, &volume, &pitch, &range, &loops, &refDist, &maxDist, &rolloff, &blocked, &muffle RB_ARG_END);

		o->playOneShotAudio(x,y,str,volume,pitch,range,loops,refDist,maxDist,rolloff,blocked,muffle);
	}

	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelDataPlayAudioOneShotGlobal){
	RB_UNUSED_PARAM;
	RaycastLevelData *o = getPrivateData<RaycastLevelData>(self);

	if (argc == 1){
		VALUE obj;
		rb_get_args(argc, argv, "o", &obj RB_ARG_END);
		
		if (rb_typeddata_is_kind_of(obj, &RaycastAudioType)){
			RaycastAudioState *audio = getPrivateData<RaycastAudioState>(obj);
			o->playOneShotGlobalAudio(*audio);
		} else {
			Check_Type(obj, T_STRING);
			o->playOneShotGlobalAudio(std::string(RSTRING_PTR(obj), RSTRING_LEN(obj)));
		}
	} else {
		const char* str;
		double volume = 100.0;
		double pitch = 100.0;
		int loops = 0;
		double range = 16.0;
		rb_get_args(argc, argv, "zf|ffi", &str, &volume, &pitch, &range, &loops RB_ARG_END);
		o->playOneShotGlobalAudio(str,volume,pitch,range,loops);
	}

	return *argv;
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

void raycastLevelDataBindingsInit(){
    // Register the RaycastLevelData class and methods
	rb_cRaycastLevelData = rb_define_class("RaycastLevelData", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevelData, raycastLevelDataAllocate);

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

	_rb_define_method(rb_cRaycastLevelData,"map",RaycastLevelDataProxyGetMap);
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

	_rb_define_method(rb_cRaycastLevelData,"screen_flipped_horizontally?",raycastLevelDataGetScreenHorizFlipped);
	_rb_define_method(rb_cRaycastLevelData,"screen_flipped_horizontally=",raycastLevelDataGetScreenHorizFlipped);
	_rb_define_method(rb_cRaycastLevelData,"screen_flipped_vertically?",raycastLevelDataGetScreenVertFlipped);
	_rb_define_method(rb_cRaycastLevelData,"screen_flipped_vertically=",raycastLevelDataGetScreenVertFlipped);
	_rb_define_method(rb_cRaycastLevelData,"screen_inverted?",raycastLevelDataGetScreenInverted);
	_rb_define_method(rb_cRaycastLevelData,"screen_inverted=",raycastLevelDataSetScreenInverted);
	_rb_define_method(rb_cRaycastLevelData,"screen_red_channel",raycastLevelDataGetScreenRedChannel);
	_rb_define_method(rb_cRaycastLevelData,"screen_red_channel=",raycastLevelDataSetScreenRedChannel);
	_rb_define_method(rb_cRaycastLevelData,"screen_green_channel",raycastLevelDataGetScreenGreenChannel);
	_rb_define_method(rb_cRaycastLevelData,"screen_green_channel=",raycastLevelDataSetScreenGreenChannel);
	_rb_define_method(rb_cRaycastLevelData,"screen_blue_channel",raycastLevelDataGetScreenBlueChannel);
	_rb_define_method(rb_cRaycastLevelData,"screen_blue_channel=",raycastLevelDataSetScreenBlueChannel);

	_rb_define_method(rb_cRaycastLevelData,"play_one_shot",raycastLevelDataPlayAudioOneShot);
	_rb_define_method(rb_cRaycastLevelData,"play_one_shot_global",raycastLevelDataPlayAudioOneShotGlobal);

	_rb_define_method(rb_cRaycastLevelData,"objects",raycastLevelDataObjects);
	_rb_define_method(rb_cRaycastLevelData,"audio",raycastLevelDataAudio);
	// _rb_define_method(rb_cRaycastLevelData,"one_shot_audio",raycastLevelDataAudioOneShot);

    // Save and load methods
    _rb_define_method(rb_cRaycastLevelData,"marshal_dump",RaycastLevelDataMarshalDump);
	_rb_define_method(rb_cRaycastLevelData,"marshal_load",RaycastLevelDataMarshalLoad);

}