#include "raycast-binding-types.h"

std::string getSymbolOrStringKey(VALUE sym){
	if (SYMBOL_P(sym)){
		const char* str = rb_id2name(SYM2ID(sym));
		if (str)
			return str;
	} else if (RB_TYPE_P(sym, T_STRING)){
		return std::string(RSTRING_PTR(sym), RSTRING_LEN(sym));
	} else {
		throw Exception(Exception::TypeError, "Key argument is %s, expected either Symbol or String", rb_obj_classname(sym));
	}
	return "";
}

std::string rubyToString(VALUE obj){
	if (NIL_P(obj))
		return "";
	VALUE str = rb_obj_as_string(obj);
	return std::string(RSTRING_PTR(str), RSTRING_LEN(str));
}

int extractNamedValuesFromHash(VALUE key, VALUE value, VALUE arg){
	std::unordered_map<std::string, VALUE> *map = reinterpret_cast<std::unordered_map<std::string, VALUE>*>(arg);

	std::string k = getSymbolOrStringKey(key);

	if (map->count(k) != 0)
		map->at(k) = value;
	else
		map->emplace(k, value);
	
	return ST_CONTINUE;
}

RB_METHOD(angleToRads){
	RB_UNUSED_PARAM;
	
	double value;
	
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	return rb_float_new(angleToRadians(value));
}

RB_METHOD(radsToAngle){
	RB_UNUSED_PARAM;
	
	double value;
	
	rb_get_args(argc, argv, "f", &value RB_ARG_END);
	
	return rb_float_new(radiansToAngle(value));
}

RB_METHOD_GUARD(raycastGetMissingTexture){
	RB_UNUSED_PARAM;
	
	int width, height;
	
	rb_get_args(argc, argv, "ii", &width, &height RB_ARG_END);
	
	Bitmap *bmp = 0;
	GFX_GUARD_EXC(bmp = getMissingTexture(width,height););
	
	return wrapObject(bmp, BitmapType);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(vectorRotate){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	double rad;
	
	rb_get_args(argc, argv, "of", &arr, &rad RB_ARG_END);
	
	Check_Type(arr, T_ARRAY);
	
	long len = RARRAY_LEN(arr);
	
	if (len != 2){
		throw Exception(Exception::ArgumentError, "Vector array must have only two elements");
	}
	
	double x = NUM2DBL(rb_ary_entry(arr, 0));
	double y = NUM2DBL(rb_ary_entry(arr, 1));
	
	rotateVector(x,y,rad);
	
	VALUE out = rb_ary_new_capa(2);
	rb_ary_push(out,rb_float_new(x));
	rb_ary_push(out,rb_float_new(y));
	
	return out;
}
RB_METHOD_GUARD_END

// Raycast methods
RB_METHOD_GUARD(raycastGlobalRaycast){
	RB_UNUSED_PARAM;
	
	VALUE levelObj;
	double x, y, dirX, dirY;
	double limit = -1;
	rb_get_args(argc, argv, "offff|f", &levelObj, &x, &y, &dirX, &dirY, &limit RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = raycastFromPoint(*level,x,y,dirX,dirY,limit);
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastGlobalRaycastRadians){
	RB_UNUSED_PARAM;
	
	VALUE levelObj;
	double x, y, dir;
	double limit = -1;
	rb_get_args(argc, argv, "offf|f", &levelObj, &x, &y, &dir, &limit RB_ARG_END);
	RaycastLevelData *level = getPrivateDataCheck<RaycastLevelData>(levelObj, RaycastLevelDataType);
	RaycastHit* hit = raycastFromPoint(*level,x,y,cos(dir),sin(dir),limit);
	return wrapRaycast(hit);
}
RB_METHOD_GUARD_END

void raycastBindingInit(){
	rb_define_global_function("angle_to_radians", RUBY_METHOD_FUNC(angleToRads), -1);
	rb_define_global_function("radians_to_angle", RUBY_METHOD_FUNC(radsToAngle), -1);
	rb_define_global_function("get_missing_texture", RUBY_METHOD_FUNC(raycastGetMissingTexture), -1);
	rb_define_global_function("rotate_vector", RUBY_METHOD_FUNC(vectorRotate), -1);
	
	raycastAudioBindingsInit();
	raycastSpriteBindingsInit();
	raycastObjectBindingsInit();
	raycastObjectProxyMapBindingsInit();
	raycastEntityBindingsInit();
	raycastPlayerBindingsInit();
	raycastHitBindingsInit();
	raycastLevelDataBindingsInit();
	raycastLevelDataProxyBindingsInit();
	raycastRendererBindingInit();
	raycastTextureCacheBindingsInit();
	raycastSpriteCacheBindingsInit();
	raycastAudioManagerBindingsInit();
	
	// Raycast Methods
	rb_define_global_function("raycast", RUBY_METHOD_FUNC(raycastGlobalRaycast), -1);
	rb_define_global_function("raycast_rad", RUBY_METHOD_FUNC(raycastGlobalRaycastRadians), -1);
	
}