#include "binding-types.h"
#include "binding-util.h"
#include "raycast/raycast.h"
#include "exception.h"
#include "sharedstate.h"
#include <cmath>

#if RAPI_FULL > 187
DEF_TYPE(RaycastObject);
#else
DEF_ALLOCFUNC(RaycastObject);
#endif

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
	GFX_GUARD_EXC(bmp = getMissingTexture(width,height));
	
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
	
	double x = rb_ary_entry(arr, 0);
	double y = rb_ary_entry(arr, 1);
	
	double s = sin(rad);
	double c = cos(rad);
	
	x = x*c+y*s;
	y = x*-s+y*c;
	
	VALUE out = rb_ary_new_capa(2);
	rb_ary_push(out,rb_float_new(x));
	rb_ary_push(out,rb_float_new(y));
	
	return out;
}
RB_METHOD_GUARD_END

// Add RaycastObject methods
static VALUE raycastObjectAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastObjectType, nullptr);
}

RB_METHOD_GUARD(raycastObjectInitialize){
	RaycastObject *obj = 0;
	
	if (argc == 0){
		obj = new RaycastObject();
	} else if (argc == 1){
		VALUE rayObj;
		RaycastObject *ogObj;
		
		rb_get_args(argc, argv, "o", &rayObj RB_ARG_END);
		
		ogObj = getPrivateDataCheck<RaycastObject>(rayObj, RaycastObjectType);
		obj = new RaycastObject(ogObj->getX(),ogObj->getY(),ogObj->getDirRad(),ogObj->getRadius());
		obj->setActive(ogObj->getActive());
	} else {
		double x, y;
		double dir = 0.0;
		double r = 0.0;
		rb_get_args(argc, argv, "ff|ff", &x, &y, &dir, &r RB_ARG_END);
		
		obj = new RaycastObject(x,y,dir,r);
	}
	
	RTYPEDDATA_DATA(self) = obj;
	return self;
}
RB_METHOD_GUARD_END

DEF_PROP(RaycastObject, double, X, float, rb_float_new);
DEF_PROP(RaycastObject, double, Y, float, rb_float_new);
DEF_PROP(RaycastObject, double, DirX, float, rb_float_new);
DEF_PROP(RaycastObject, double, DirY, float, rb_float_new);
DEF_PROP(RaycastObject, double, DirRad, float, rb_float_new);
DEF_PROP(RaycastObject, double, DirAngle, float, rb_float_new);
DEF_PROP(RaycastObject, double, Radius, float, rb_float_new);
DEF_PROP(RaycastObject, bool, Active, bool, rb_bool_new);

RB_METHOD(raycastObjectGetMapX){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	return rb_fix_new(o->getMapX());
}

RB_METHOD(raycastObjectGetMapY){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	return rb_fix_new(o->getMapY());
}

RB_METHOD_GUARD(raycastObjectSetPosition){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	double x,y;
	
	rb_get_args(argc, argv, "ff", &x, &y RB_ARG_END);
	
	o->setPosition(x,y);
	
	return *argv;
}
RB_METHOD_GUARD_END

RB_METHOD_GUARD(raycastObjectRotate){
	RB_UNUSED_PARAM;
	RaycastObject *o = getPrivateData<RaycastObject>(self);
	
	double r;
	
	rb_get_args(argc, argv, "f", &r RB_ARG_END);
	
	o->rotate(r);
	
	return *argv;
}
RB_METHOD_GUARD_END




void raycastBindingInit(){
	rb_define_global_function("angle_to_radians", RUBY_METHOD_FUNC(angleToRads), -1);
	rb_define_global_function("radians_to_angle", RUBY_METHOD_FUNC(radsToAngle), -1);
	rb_define_global_function("get_missing_texture", RUBY_METHOD_FUNC(raycastGetMissingTexture), -1);
	rb_define_global_function("rotate_vector", RUBY_METHOD_FUNC(vectorRotate), -1);
	
	VALUE raycastObjKlass = rb_define_class("RaycastObject", rb_cObject);
#if RAPI_FULL > 187
    rb_define_alloc_func(raycastObjKlass, classAllocate<&RaycastObjectType>);
#else
    rb_define_alloc_func(raycastObjKlass, raycastObjectAllocate);
#endif
	
	// Register the RaycastObject methods
	_rb_define_method(raycastObjKlass,"initialize",raycastObjectInitialize);
	_rb_define_method(raycastObjKlass,"x",RaycastObjectGetX);
	_rb_define_method(raycastObjKlass,"x=",RaycastObjectSetX);
	_rb_define_method(raycastObjKlass,"y",RaycastObjectGetY);
	_rb_define_method(raycastObjKlass,"y=",RaycastObjectSetY);
	_rb_define_method(raycastObjKlass,"dir_x",RaycastObjectGetDirX);
	_rb_define_method(raycastObjKlass,"dir_x=",RaycastObjectSetDirX);
	_rb_define_method(raycastObjKlass,"dir_y",RaycastObjectGetDirY);
	_rb_define_method(raycastObjKlass,"dir_y=",RaycastObjectSetDirY);
	_rb_define_method(raycastObjKlass,"dir_rad",RaycastObjectGetDirRad);
	_rb_define_method(raycastObjKlass,"dir_rad=",RaycastObjectSetDirRad);
	_rb_define_method(raycastObjKlass,"dir_angle",RaycastObjectGetDirAngle);
	_rb_define_method(raycastObjKlass,"dir_angle=",RaycastObjectSetDirAngle);
	_rb_define_method(raycastObjKlass,"radius",RaycastObjectGetRadius);
	_rb_define_method(raycastObjKlass,"radius=",RaycastObjectSetRadius);
	_rb_define_method(raycastObjKlass,"active?",RaycastObjectGetActive);
	_rb_define_method(raycastObjKlass,"active?=",RaycastObjectSetActive);
	_rb_define_method(raycastObjKlass,"map_x",raycastObjectGetMapX);
	_rb_define_method(raycastObjKlass,"map_y",raycastObjectGetMapY);
	_rb_define_method(raycastObjKlass,"set_position",raycastObjectSetPosition);
	_rb_define_method(raycastObjKlass,"rotate",raycastObjectRotate);
	
	
}