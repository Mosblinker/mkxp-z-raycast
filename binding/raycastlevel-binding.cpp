#include "raycast-binding-types.h"

VALUE rb_cRaycastLevel = Qnil;

static int addAudioToLevel(VALUE key, VALUE value, VALUE arg){
	RaycastLevel *obj = reinterpret_cast<RaycastLevel*>(arg);
	
	// Check the values provided
	std::string k = getSymbolOrStringKey(key);
	RaycastPositionalAudioState* audio = nullptr;
	if (!NIL_P(value))
		audio = getPrivateDataCheck<RaycastPositionalAudioState>(value, PositionalRaycastAudioType);
	
	obj->getAudioStates().put(k, audio);
	
	return ST_CONTINUE;
}

void RaycastLevel::initIntVectorFromArray(VALUE arr, int size, std::vector<int>& vector, int defaultValue){
	vector.resize(size, defaultValue);
	Check_Type(arr, T_ARRAY);
	
	long len = RARRAY_LEN(arr);
	for (long i = 0; i < len && i < size; i++){
		VALUE cell = rb_ary_entry(arr, i);
		int value = 0;
		if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
			value = NUM2INT(cell);
		else
			rb_raise(rb_eArgError, "corrupted RaycastLevel marshal data");
		vector.at(i) = value;
	}
}

void RaycastLevel::initIntVectorFromArray(VALUE arr, int size, std::vector<unsigned int>& vector, int defaultValue){
	vector.resize(size, defaultValue);
	Check_Type(arr, T_ARRAY);
	
	long len = RARRAY_LEN(arr);
	for (long i = 0; i < len && i < size; i++){
		VALUE cell = rb_ary_entry(arr, i);
		unsigned int value = 0;
		if (FIXNUM_P(cell) || RB_TYPE_P(cell, T_BIGNUM))
			value = NUM2INT(cell);
		else
			rb_raise(rb_eArgError, "corrupted RaycastLevel marshal data");
		vector.at(i) = value;
	}
}

void RaycastLevel::initAudioFromArray(VALUE arr, RaycastPointerList<RaycastPositionalAudioState>& audio){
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

RaycastLevel::RaycastLevel(VALUE arr){
	Check_Type(arr, T_ARRAY);
	
	if (RARRAY_LEN(arr) < 14)
		rb_raise(rb_eArgError, "corrupted RaycastLevel marshal data");
	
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

VALUE RaycastLevel::intVectorToArray(const std::vector<int>& vector, VALUE arr) const{
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);

	for (int i = 0; i < size(); i++){
		rb_ary_push(arr, vector.at(i));
	}
	
	return arr;
}

VALUE RaycastLevel::intVectorToArray(const std::vector<unsigned int>& vector, VALUE arr) const{
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);

	for (int i = 0; i < size(); i++){
		rb_ary_push(arr, vector.at(i));
	}
	
	return arr;
}

VALUE RaycastLevel::audioToArray(const RaycastPointerList<RaycastPositionalAudioState>& audio, VALUE arr) const{
	if (NIL_P(arr))
		arr = rb_ary_new();
	else
		Check_Type(arr, T_ARRAY);
	
	for (size_t i = 0; i < audio.size(); i++){
		rb_ary_push(arr, wrapRaycast(audio.get(i)));
	}
	return arr;
}

VALUE RaycastLevel::toMarshalArray(VALUE arr) const{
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

void RaycastLevel::setHSL(int x, int y, double h, double s, double l){
	int index = getIndex(x,y,true);
	hsl.at(index).set(h,s,l);

	if (!NIL_P(hslRuby.at(index))){
		ShiftHSL *wrapped = getPrivateDataCheck<ShiftHSL>(hslRuby.at(index), ShiftHSLType);
		hslCon.at(index).block();
		wrapped->set(h, s, l);
		hslCon.at(index).unblock();
	}
}

void RaycastLevel::updateHeapColor(const Color &color, VALUE ruby, sigslot::connection con){
	if (!NIL_P(ruby)){
		Color *wrapped = getPrivateDataCheck<Color>(ruby, ColorType);
		con.block();
		wrapped->set(color.red, color.green, color.blue, color.alpha);
		con.unblock();
	}
}

VALUE wrapRaycast(RaycastLevel *obj){
	if (!obj)
		return Qnil;
	if (!NIL_P(obj->rubySelf))
		return obj->rubySelf;
	obj->rubySelf = TypedData_Wrap_Struct(rb_cRaycastLevel, &RaycastLevelType, obj);
	return obj->rubySelf;
}

VALUE RaycastLevelLayer::get(int x, int y) const{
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

void RaycastLevelLayer::set(int x, int y, VALUE value){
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

// Add RaycastLevel class
static void raycastLevelMark(void *ptr){
	RaycastLevel *data = static_cast<RaycastLevel*>(ptr);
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

static void raycastLevelFree(void *ptr){
	delete static_cast<RaycastLevel*>(ptr);
}

const rb_data_type_t RaycastLevelType = {
	"RaycastLevel",
	{
		raycastLevelMark,
		raycastLevelFree,
		nullptr
	},
	nullptr,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

static VALUE raycastLevelAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastLevelType, nullptr);
}

// Add RaycastLevel methods
RB_METHOD_GUARD(raycastLevelInitialize){
	RaycastLevel *data = 0;
	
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
	
	data = new RaycastLevel(width,height,player,*floor,*ceil);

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

DEF_PROP(RaycastLevel, bool, DopplerEffect, bool, rb_bool_new);
DEF_PROP(RaycastLevel, double, DopplerEffectLimit, float, rb_float_new);

RB_METHOD(raycastLevelWidth){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	return rb_fix_new(o->width());
}

RB_METHOD(raycastLevelHeight){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	return rb_fix_new(o->height());
}

RB_METHOD(raycastLevelSize){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	return rb_fix_new(o->size());
}

RB_METHOD_GUARD(raycastLevelGetPlayer){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return wrapRaycast(o->getPlayer());
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelSetPlayer){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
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

RB_METHOD(raycastLevelGetFloorColor){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	// if (NIL_P(o->floorColorRuby))
	// 	o->floorColorRuby = wrapObject(&o->getFloorColor(),ColorType);
	// return o->floorColorRuby;
	return wrapObject(new Color(o->getFloorColor()),ColorType);
}

RB_METHOD_GUARD(raycastLevelSetFloorColor){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	VALUE color;
	
	rb_get_args(argc, argv, "o", &color RB_ARG_END);
	
	Color *c = getPrivateDataCheck<Color>(color, ColorType);
	o->setFloorColor(*c);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD(raycastLevelGetCeilingColor){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	// if (NIL_P(o->ceilingColorRuby))
	// 	o->ceilingColorRuby = wrapObject(&o->getCeilingColor(),ColorType);
	// return o->ceilingColorRuby;
	return wrapObject(new Color(o->getCeilingColor()),ColorType);
}

RB_METHOD_GUARD(raycastLevelSetCeilingColor){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	VALUE color;
	
	rb_get_args(argc, argv, "o", &color RB_ARG_END);
	
	Color *c = getPrivateDataCheck<Color>(color, ColorType);
	o->setCeilingColor(*c);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelContains){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	int x,y;
	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
	return rb_bool_new(o->contains(x,y));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelGetMap){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	int x,y;
	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
	return rb_fix_new(o->get(x,y));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelSetMap){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	int x,y,value;
	rb_get_args(argc, argv, "iii", &x, &y, &value RB_ARG_END);
	o->set(x,y,value);
	return *argv;
}
RB_METHOD_GUARD_END

VALUE getRaycastLevelLayer(RaycastLevel *o, RaycastLevelLayerTypeEnum type){
	if (o->hasRubyLayer(type)){
		VALUE layer = o->getRubyLayer(type);
		if (!NIL_P(layer))
			return layer;
	}
	RaycastLevelLayer *l = new RaycastLevelLayer();
	l->level = o;
	l->type = type;
	l->levelRuby = o->rubySelf;
	VALUE layer = TypedData_Wrap_Struct(rb_cRaycastLevelLayer, &RaycastLevelLayerType, l);
	o->setRubyLayer(type,layer);
	return layer;
}

//RB_METHOD_GUARD(raycastLevelGetFloor){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
//	int x,y;
//	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
//	return rb_fix_new(o->getFloor(x,y));
//}
//RB_METHOD_GUARD_END
//
//RB_METHOD_GUARD(raycastLevelSetFloor){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
//	int x,y,value;
//	rb_get_args(argc, argv, "iii", &x, &y, &value RB_ARG_END);
//	o->setFloor(x,y,value);
//	return *argv;
//}
//RB_METHOD_GUARD_END
//
//RB_METHOD_GUARD(raycastLevelGetCeiling){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
//	int x,y;
//	rb_get_args(argc, argv, "ii", &x, &y RB_ARG_END);
//	return rb_fix_new(o->getCeiling(x,y));
//}
//RB_METHOD_GUARD_END
//
//RB_METHOD_GUARD(raycastLevelSetCeiling){
//	RB_UNUSED_PARAM;
//	
//	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
//	int x,y,value;
//	rb_get_args(argc, argv, "iii", &x, &y, &value RB_ARG_END);
//	o->setCeiling(x,y,value);
//	return *argv;
//}
//RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelProxyGetMap){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelLayer(o,RAYCAST_LEVEL_DATA_MAP_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelCollision){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelLayer(o,RAYCAST_LEVEL_DATA_COLLISION_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelHorizFlipped){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelLayer(o,RAYCAST_LEVEL_DATA_HORIZ_FLIPPED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelVertFlipped){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelLayer(o,RAYCAST_LEVEL_DATA_VERT_FLIPPED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelInverted){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelLayer(o,RAYCAST_LEVEL_DATA_INVERTED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelRotated){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelLayer(o,RAYCAST_LEVEL_DATA_ROTATED_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelHSL){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelLayer(o,RAYCAST_LEVEL_DATA_HSL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelRedChannel){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelLayer(o,RAYCAST_LEVEL_DATA_RED_CHANNEL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelGreenChannel){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelLayer(o,RAYCAST_LEVEL_DATA_GREEN_CHANNEL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelBlueChannel){
	RB_UNUSED_PARAM;
	
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelLayer(o,RAYCAST_LEVEL_DATA_BLUE_CHANNEL_LAYER);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelSetHSL){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	int x,y;
	double h, s, l;
	rb_get_args(argc, argv, "iifff", &x, &y, &h, &s, &l RB_ARG_END);
	
	GFX_GUARD_EXC(o->setHSL(x,y,h,s,l););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelGetScreenHorizFlipped){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getScreenHorizFlipped(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelSetScreenHorizFlipped){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenHorizFlipped(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelGetScreenVertFlipped){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getScreenVertFlipped(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelSetScreenVertFlipped){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenVertFlipped(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelGetScreenInverted){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	bool value = false;
	GFX_GUARD_EXC(value = o->getScreenInverted(););
	
	return rb_bool_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelSetScreenInverted){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	bool value;
	rb_get_args(argc, argv, "b", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenInverted(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelGetScreenRedChannel){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getScreenRedChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelSetScreenRedChannel){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenRedChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelGetScreenGreenChannel){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getScreenGreenChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelSetScreenGreenChannel){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenGreenChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelGetScreenBlueChannel){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	double value = 0;
	GFX_GUARD_EXC(value = o->getScreenBlueChannel(););
	
	return rb_float_new(value);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelSetScreenBlueChannel){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	double value;
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	GFX_GUARD_EXC(o->setScreenBlueChannel(value););
		
	return *argv;
}
RB_METHOD_GUARD_END

VALUE getRaycastLevelProxyList(RaycastLevel *o, int type){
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
		RaycastLevelProxyList *l = new RaycastLevelProxyList();
		l->level = o;
		l->type = type;
		l->levelRuby = o->rubySelf;
		proxy = TypedData_Wrap_Struct(rb_cRaycastLevelProxyList, &RaycastLevelProxyListType, l);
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

VALUE getRaycastLevelProxyMap(RaycastLevel *o){
	VALUE proxy = o->getAudioStates().rubyProxy;
	if (NIL_P(proxy)){
		RaycastLevelProxyMap* m = new RaycastLevelProxyMap();
		m->level = o;
		m->levelRuby = o->rubySelf;
		proxy = TypedData_Wrap_Struct(rb_cRaycastLevelProxyMap, &RaycastLevelProxyMapType, m);
		o->getAudioStates().rubyProxy = proxy;
	}
	return proxy;
}

RB_METHOD_GUARD(raycastLevelObjects){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelProxyList(o, 0);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelAudio){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelProxyMap(o);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelAudioOneShot){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return getRaycastLevelProxyList(o, 1);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastLevelPlayAudioOneShot){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);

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

RB_METHOD_GUARD(raycastLevelPlayAudioOneShotGlobal){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);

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

RB_METHOD_GUARD(RaycastLevelRaycast){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);

	double dirX, dirY;
	double x = 0;
	double y = 0;
	double dist = -1;
	unsigned int flags = 0;

	if (argc == 6){
		rb_get_args(argc, argv, "fffffi", &x, &y, &dirX, &dirY, &dist, &flags RB_ARG_END);
		wrapRaycast(o->raycast(x,y,dirX,dirY,dist,flags));
	} else if (argc == 3){
		VALUE value;
		rb_get_args(argc, argv, "off", &value, &dirX, &dirY RB_ARG_END);

		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		wrapRaycast(o->raycast(*obj,dirX,dirY));
	} else {
		VALUE objOrX;
		VALUE distOrFlags = Qnil;
		rb_get_args(argc, argv, "off|fo", &objOrX, &y, &dirX, &dirY, &distOrFlags RB_ARG_END);

		if (RB_FLOAT_TYPE_P(objOrX) || FIXNUM_P(objOrX) || RB_TYPE_P(objOrX, T_BIGNUM)){
			if (!(RB_FLOAT_TYPE_P(distOrFlags) || FIXNUM_P(distOrFlags) || RB_TYPE_P(distOrFlags, T_BIGNUM)))
				throw Exception(Exception::TypeError, "Argument 5 is %s, expected Float", rb_obj_classname(distOrFlags));
			wrapRaycast(o->raycast(NUM2DBL(objOrX),y,dirX,dirY,NUM2DBL(distOrFlags)));
		} else if (rb_typeddata_is_kind_of(objOrX, &RaycastObjectType)){
			RaycastObject *obj = getPrivateData<RaycastObject>(objOrX);
			if (!(FIXNUM_P(distOrFlags) || RB_TYPE_P(distOrFlags, T_BIGNUM)))
				throw Exception(Exception::TypeError, "Argument 5 is %s, expected Integer", rb_obj_classname(distOrFlags));
			wrapRaycast(o->raycast(*obj,y,dirX,dirY,NUM2INT(distOrFlags)));
		} else {
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Float or RaycastObject", rb_obj_classname(objOrX));
		}
	}
}
RB_METHOD_GUARD_END


RB_METHOD_GUARD(RaycastLevelRaycastRadians){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	double rad;
	double x = 0;
	double y = 0;
	double dist = -1;
	unsigned int flags = 0;

	if (argc == 5){
		rb_get_args(argc, argv, "ffffi", &x, &y, &rad, &dist, &flags RB_ARG_END);
		wrapRaycast(o->raycastRad(x,y,rad,dist,flags));
	} else if (argc == 2){
		VALUE value;
		rb_get_args(argc, argv, "of", &value, &rad RB_ARG_END);

		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		wrapRaycast(o->raycastRad(*obj,rad));
	} else {
		VALUE objOrX;
		VALUE distOrFlags = Qnil;
		rb_get_args(argc, argv, "off|fo", &objOrX, &y, &rad, &distOrFlags RB_ARG_END);

		if (RB_FLOAT_TYPE_P(objOrX) || FIXNUM_P(objOrX) || RB_TYPE_P(objOrX, T_BIGNUM)){
			if (!(RB_FLOAT_TYPE_P(distOrFlags) || FIXNUM_P(distOrFlags) || RB_TYPE_P(distOrFlags, T_BIGNUM)))
				throw Exception(Exception::TypeError, "Argument 4 is %s, expected Float", rb_obj_classname(distOrFlags));
			wrapRaycast(o->raycastRad(NUM2DBL(objOrX),y,rad,NUM2DBL(distOrFlags)));
		} else if (rb_typeddata_is_kind_of(objOrX, &RaycastObjectType)){
			RaycastObject *obj = getPrivateData<RaycastObject>(objOrX);
			if (!(FIXNUM_P(distOrFlags) || RB_TYPE_P(distOrFlags, T_BIGNUM)))
				throw Exception(Exception::TypeError, "Argument 4 is %s, expected Integer", rb_obj_classname(distOrFlags));
			wrapRaycast(o->raycastRad(*obj,y,rad,NUM2INT(distOrFlags)));
		} else {
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Float or RaycastObject", rb_obj_classname(objOrX));
		}
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelRaycastForward){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	VALUE objRuby;
	double dist = -1;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "o|fi", &objRuby, &dist, &flags RB_ARG_END);
	RaycastObject *obj = getPrivateDataCheck<RaycastObject>(objRuby, RaycastObjectType);

	return wrapRaycast(o->raycastForward(*obj,dist,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelRaycastPoints){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	double x1, y1, x2, y2;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "ffff|i", &x1, &y1, &x2, &y2, &flags RB_ARG_END);

	return wrapRaycast(o->raycastPoints(x1,y1,x2,y2,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelRaycastFromObj){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	VALUE objRuby;
	double x2, y2;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "off|i", &objRuby, &x2, &y2, &flags RB_ARG_END);
	RaycastObject *obj = getPrivateDataCheck<RaycastObject>(objRuby, RaycastObjectType);

	return wrapRaycast(o->raycastPoints(*obj,x2,y2,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelRaycastToObj){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	VALUE objRuby;
	double x1, y1;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "off|i", &objRuby, &x1, &y1, &flags RB_ARG_END);
	RaycastObject *obj = getPrivateDataCheck<RaycastObject>(objRuby, RaycastObjectType);

	return wrapRaycast(o->raycastPoints(x1,y1,*obj,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelRaycastBetweenObj){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	VALUE obj1Ruby;
	VALUE obj2Ruby;
	unsigned int flags = 0;

	rb_get_args(argc, argv, "oo|i", &obj1Ruby, &obj2Ruby, &flags RB_ARG_END);
	RaycastObject *obj1 = getPrivateDataCheck<RaycastObject>(obj1Ruby, RaycastObjectType);
	RaycastObject *obj2 = getPrivateDataCheck<RaycastObject>(obj2Ruby, RaycastObjectType);

	return wrapRaycast(o->raycastPoints(*obj1,*obj2,flags));
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelRaycastToPlayer){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	unsigned int flags = 0;

	if (argc == 3){
		double x, y;
		rb_get_args(argc, argv, "ffi", &x, &y, &flags RB_ARG_END);
		wrapRaycast(o->raycastToPlayer(x,y,flags));
	} else if (argc == 1){
		VALUE value;
		rb_get_args(argc, argv, "o", &value RB_ARG_END);

		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		wrapRaycast(o->raycastToPlayer(*obj));
	} else {
		VALUE objOrX;
		VALUE yOrFlags = Qnil;
		rb_get_args(argc, argv, "oo", &objOrX, &yOrFlags RB_ARG_END);

		if (RB_FLOAT_TYPE_P(objOrX) || FIXNUM_P(objOrX) || RB_TYPE_P(objOrX, T_BIGNUM)){
			if (!(RB_FLOAT_TYPE_P(yOrFlags) || FIXNUM_P(yOrFlags) || RB_TYPE_P(yOrFlags, T_BIGNUM)))
				throw Exception(Exception::TypeError, "Argument 2 is %s, expected Float", rb_obj_classname(yOrFlags));
			wrapRaycast(o->raycastToPlayer(NUM2DBL(objOrX),NUM2DBL(yOrFlags)));
		} else if (rb_typeddata_is_kind_of(objOrX, &RaycastObjectType)){
			RaycastObject *obj = getPrivateData<RaycastObject>(objOrX);
			if (!(FIXNUM_P(yOrFlags) || RB_TYPE_P(yOrFlags, T_BIGNUM)))
				throw Exception(Exception::TypeError, "Argument 2 is %s, expected Integer", rb_obj_classname(yOrFlags));
			wrapRaycast(o->raycastToPlayer(*obj,NUM2INT(yOrFlags)));
		} else {
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Float or RaycastObject", rb_obj_classname(objOrX));
		}
	}
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(RaycastLevelRaycastFromPlayer){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	unsigned int flags = 0;

	if (argc == 3){
		double x, y;
		rb_get_args(argc, argv, "ffi", &x, &y, &flags RB_ARG_END);
		wrapRaycast(o->raycastFromPlayer(x,y,flags));
	} else if (argc == 1){
		VALUE value;
		rb_get_args(argc, argv, "o", &value RB_ARG_END);

		RaycastObject *obj = getPrivateDataCheck<RaycastObject>(value, RaycastObjectType);
		wrapRaycast(o->raycastFromPlayer(*obj));
	} else {
		VALUE objOrX;
		VALUE yOrFlags = Qnil;
		rb_get_args(argc, argv, "oo", &objOrX, &yOrFlags RB_ARG_END);

		if (RB_FLOAT_TYPE_P(objOrX) || FIXNUM_P(objOrX) || RB_TYPE_P(objOrX, T_BIGNUM)){
			if (!(RB_FLOAT_TYPE_P(yOrFlags) || FIXNUM_P(yOrFlags) || RB_TYPE_P(yOrFlags, T_BIGNUM)))
				throw Exception(Exception::TypeError, "Argument 2 is %s, expected Float", rb_obj_classname(yOrFlags));
			wrapRaycast(o->raycastFromPlayer(NUM2DBL(objOrX),NUM2DBL(yOrFlags)));
		} else if (rb_typeddata_is_kind_of(objOrX, &RaycastObjectType)){
			RaycastObject *obj = getPrivateData<RaycastObject>(objOrX);
			if (!(FIXNUM_P(yOrFlags) || RB_TYPE_P(yOrFlags, T_BIGNUM)))
				throw Exception(Exception::TypeError, "Argument 2 is %s, expected Integer", rb_obj_classname(yOrFlags));
			wrapRaycast(o->raycastFromPlayer(*obj,NUM2INT(yOrFlags)));
		} else {
			throw Exception(Exception::TypeError, "Argument 1 is %s, expected either Float or RaycastObject", rb_obj_classname(objOrX));
		}
	}
}
RB_METHOD_GUARD_END

// Save and load methods
RB_METHOD(RaycastLevelMarshalDump){
	RB_UNUSED_PARAM;
	RaycastLevel *o = getPrivateData<RaycastLevel>(self);
	
	return o->toMarshalArray();
}

RB_METHOD_GUARD(RaycastLevelMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastLevel* o = new RaycastLevel(arr);
	
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

void raycastLevelBindingsInit(){
    // Register the RaycastLevel class and methods
	rb_cRaycastLevel = rb_define_class("RaycastLevel", rb_cObject);
	rb_define_alloc_func(rb_cRaycastLevel, raycastLevelAllocate);

    _rb_define_method(rb_cRaycastLevel,"initialize",raycastLevelInitialize);
	_rb_define_method(rb_cRaycastLevel,"width",raycastLevelWidth);
	_rb_define_method(rb_cRaycastLevel,"height",raycastLevelHeight);
	_rb_define_method(rb_cRaycastLevel,"size",raycastLevelSize);
	_rb_define_method(rb_cRaycastLevel,"player",raycastLevelGetPlayer);
	_rb_define_method(rb_cRaycastLevel,"player=",raycastLevelSetPlayer);
	_rb_define_method(rb_cRaycastLevel,"floor_color",raycastLevelGetFloorColor);
	_rb_define_method(rb_cRaycastLevel,"floor_color=",raycastLevelSetFloorColor);
	_rb_define_method(rb_cRaycastLevel,"ceiling_color",raycastLevelGetCeilingColor);
	_rb_define_method(rb_cRaycastLevel,"ceiling_color=",raycastLevelSetCeilingColor);
	_rb_define_method(rb_cRaycastLevel,"contains?",raycastLevelContains);

	_rb_define_method(rb_cRaycastLevel,"[]",raycastLevelGetMap);
	_rb_define_method(rb_cRaycastLevel,"[]=",raycastLevelSetMap);

	_rb_define_method(rb_cRaycastLevel,"map",RaycastLevelProxyGetMap);
//	_rb_define_method(rb_cRaycastLevel,"floor",raycastLevelFloor);
//	_rb_define_method(rb_cRaycastLevel,"ceiling",raycastLevelCeiling);
	_rb_define_method(rb_cRaycastLevel,"collision",raycastLevelCollision);
	_rb_define_method(rb_cRaycastLevel,"flipped_horizontally",raycastLevelHorizFlipped);
	_rb_define_method(rb_cRaycastLevel,"flipped_vertically",raycastLevelVertFlipped);
	_rb_define_method(rb_cRaycastLevel,"rotated",raycastLevelRotated);
	_rb_define_method(rb_cRaycastLevel,"inverted",raycastLevelInverted);
	_rb_define_method(rb_cRaycastLevel,"hsl",raycastLevelHSL);
	_rb_define_method(rb_cRaycastLevel,"set_hsl",raycastLevelSetHSL);
	_rb_define_method(rb_cRaycastLevel,"red_channel",raycastLevelRedChannel);
	_rb_define_method(rb_cRaycastLevel,"green_channel",raycastLevelGreenChannel);
	_rb_define_method(rb_cRaycastLevel,"blue_channel",raycastLevelBlueChannel);

	_rb_define_method(rb_cRaycastLevel,"screen_flipped_horizontally?",raycastLevelGetScreenHorizFlipped);
	_rb_define_method(rb_cRaycastLevel,"screen_flipped_horizontally=",raycastLevelGetScreenHorizFlipped);
	_rb_define_method(rb_cRaycastLevel,"screen_flipped_vertically?",raycastLevelGetScreenVertFlipped);
	_rb_define_method(rb_cRaycastLevel,"screen_flipped_vertically=",raycastLevelGetScreenVertFlipped);
	_rb_define_method(rb_cRaycastLevel,"screen_inverted?",raycastLevelGetScreenInverted);
	_rb_define_method(rb_cRaycastLevel,"screen_inverted=",raycastLevelSetScreenInverted);
	_rb_define_method(rb_cRaycastLevel,"screen_red_channel",raycastLevelGetScreenRedChannel);
	_rb_define_method(rb_cRaycastLevel,"screen_red_channel=",raycastLevelSetScreenRedChannel);
	_rb_define_method(rb_cRaycastLevel,"screen_green_channel",raycastLevelGetScreenGreenChannel);
	_rb_define_method(rb_cRaycastLevel,"screen_green_channel=",raycastLevelSetScreenGreenChannel);
	_rb_define_method(rb_cRaycastLevel,"screen_blue_channel",raycastLevelGetScreenBlueChannel);
	_rb_define_method(rb_cRaycastLevel,"screen_blue_channel=",raycastLevelSetScreenBlueChannel);
	_rb_define_method(rb_cRaycastLevel,"doppler_effect?",RaycastLevelGetDopplerEffect);
	_rb_define_method(rb_cRaycastLevel,"doppler_effect=",RaycastLevelSetDopplerEffect);
	_rb_define_method(rb_cRaycastLevel,"doppler_effect_limit",RaycastLevelGetDopplerEffectLimit);
	_rb_define_method(rb_cRaycastLevel,"doppler_effect_limit=",RaycastLevelSetDopplerEffectLimit);

	_rb_define_method(rb_cRaycastLevel,"play_one_shot",raycastLevelPlayAudioOneShot);
	_rb_define_method(rb_cRaycastLevel,"play_one_shot_global",raycastLevelPlayAudioOneShotGlobal);

	_rb_define_method(rb_cRaycastLevel,"objects",raycastLevelObjects);
	_rb_define_method(rb_cRaycastLevel,"audio",raycastLevelAudio);
	// _rb_define_method(rb_cRaycastLevel,"one_shot_audio",raycastLevelAudioOneShot);

	// Raycast methods
	_rb_define_method(rb_cRaycastLevel,"raycast",RaycastLevelRaycast);
	_rb_define_method(rb_cRaycastLevel,"raycast_rad",RaycastLevelRaycastRadians);
	_rb_define_method(rb_cRaycastLevel,"raycast_forward",RaycastLevelRaycastForward);
	_rb_define_method(rb_cRaycastLevel,"raycast_between_points",RaycastLevelRaycastPoints);
	_rb_define_method(rb_cRaycastLevel,"raycast_from_object",RaycastLevelRaycastFromObj);
	_rb_define_method(rb_cRaycastLevel,"raycast_to_object",RaycastLevelRaycastToObj);
	_rb_define_method(rb_cRaycastLevel,"raycast_between_objects",RaycastLevelRaycastBetweenObj);
	_rb_define_method(rb_cRaycastLevel,"raycast_to_player",RaycastLevelRaycastToPlayer);
	_rb_define_method(rb_cRaycastLevel,"raycast_from_player",RaycastLevelRaycastFromPlayer);

    // Save and load methods
    _rb_define_method(rb_cRaycastLevel,"marshal_dump",RaycastLevelMarshalDump);
	_rb_define_method(rb_cRaycastLevel,"marshal_load",RaycastLevelMarshalLoad);

}