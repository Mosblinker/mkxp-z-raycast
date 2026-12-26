#include "raycast-binding-types.h"

VALUE rb_cRaycastPlayer = Qnil;

RaycastPlayer::RaycastPlayer(VALUE arr) : RaycastPlayer(){
	initFromArrayEntity(arr, "RaycastPlayer", 3);
	
	VALUE data = rb_ary_entry(arr, 2);
	Check_Type(data, T_ARRAY);
	
	if (RARRAY_LEN(data) < 2)
		rb_raise(rb_eArgError, "Corrupted RaycastPlayer marshal data");
		
	plane.x = NUM2DBL(rb_ary_entry(data, 0));
	plane.y = NUM2DBL(rb_ary_entry(data, 1));
}

VALUE RaycastPlayer::toMarshalArray(VALUE arr) const{
	arr = entityToArray(arr);
	
	VALUE data = rb_ary_new();
	rb_ary_push(data, rb_float_new(plane.x));
	rb_ary_push(data, rb_float_new(plane.y));
	
	rb_ary_push(arr, data);
	return arr;
}

// Add RaycastPlayer
static void raycastPlayerFree(void *ptr){
	delete static_cast<RaycastPlayer*>(ptr);
}

const rb_data_type_t RaycastPlayerType = {
	"RaycastPlayer",
	{
		raycastObjectMark,
		raycastPlayerFree,
		nullptr
	},
	&RaycastEntityType,
	nullptr,
	RUBY_TYPED_FREE_IMMEDIATELY
};

// Add RaycastPlayer methods
static VALUE raycastPlayerAllocate(VALUE klass){
	return TypedData_Wrap_Struct(klass, &RaycastPlayerType, nullptr);
}

RB_METHOD_GUARD(RaycastPlayerInitialize){
	RaycastPlayer *e = 0;
	
	if (argc == 0){
		e = new RaycastPlayer();
	} else if (argc == 1){
		VALUE rayObj;
		RaycastPlayer *obj;
		
		rb_get_args(argc, argv, "o", &rayObj RB_ARG_END);
		
		obj = getPrivateDataCheck<RaycastPlayer>(rayObj, RaycastPlayerType);
		e = new RaycastPlayer(*obj);
	} else if (argc == 1){
		double fov;
		rb_get_args(argc, argv, "f", &fov RB_ARG_END);
		e = new RaycastPlayer(fov);
	} else if (argc == 2){
		double x;
		VALUE y;
		rb_get_args(argc, argv, "fo", &x, &y RB_ARG_END);
		
		if (y == Qtrue || y == Qfalse)
			e = new RaycastPlayer(x,y == Qtrue);
		else
			e = new RaycastPlayer(x,NUM2DBL(y));
	} else {
		double x, y, fov;
		bool angle = false;
		rb_get_args(argc, argv, "fff|b", &x, &y, &fov, &angle RB_ARG_END);
		
		e = new RaycastPlayer(x,y,fov,angle);
	}
	
	RTYPEDDATA_DATA(self) = e;
	e->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

DEF_PROP(RaycastPlayer, double, PlaneX, float, rb_float_new);
DEF_PROP(RaycastPlayer, double, PlaneY, float, rb_float_new);

RB_METHOD(RaycastPlayerGetPlane){
	RB_UNUSED_PARAM;
	RaycastPlayer *o = getPrivateData<RaycastPlayer>(self);
	VALUE out = rb_ary_new_capa(2);
	
	rb_ary_push(out,rb_float_new(o->getPlaneX()));
	rb_ary_push(out,rb_float_new(o->getPlaneY()));
	
	return out;
}

RB_METHOD_GUARD(RaycastPlayerEquals){
	RB_UNUSED_PARAM;
	RaycastPlayer *o = getPrivateData<RaycastPlayer>(self);
	
	VALUE value;
	rb_get_args(argc, argv, "o", &value RB_ARG_END);

	RaycastPlayer *obj;
	if (NIL_P(value))
		obj = nullptr;
	else if (rb_typeddata_is_kind_of(value, &RaycastPlayerType))
		obj = getPrivateData<RaycastPlayer>(value);
	else
		return Qnil;
	
	return rb_bool_new(areEquivalent(o,obj));
}
RB_METHOD_GUARD_END

// Save and load methods
RB_METHOD_GUARD(RaycastPlayerMarshalLoad){
	RB_UNUSED_PARAM;
	
	VALUE arr;
	rb_get_args(argc, argv, "o", &arr RB_ARG_END);
	
	RaycastPlayer *o = new RaycastPlayer(arr);
	RTYPEDDATA_DATA(self) = o;
	o->rubySelf = self;
	return self;
}
RB_METHOD_GUARD_END

void raycastPlayerBindingsInit(){
    // Register the RaycastPlayer class and methods
	rb_cRaycastPlayer = rb_define_class("RaycastPlayer", rb_cRaycastEntity);
	rb_define_alloc_func(rb_cRaycastPlayer, raycastPlayerAllocate);

	_rb_define_method(rb_cRaycastPlayer,"initialize",RaycastPlayerInitialize);
	_rb_define_method(rb_cRaycastPlayer,"plane_x",RaycastPlayerGetPlaneX);
	_rb_define_method(rb_cRaycastPlayer,"plane_x=",RaycastPlayerSetPlaneX);
	_rb_define_method(rb_cRaycastPlayer,"plane_y",RaycastPlayerGetPlaneY);
	_rb_define_method(rb_cRaycastPlayer,"plane_y=",RaycastPlayerSetPlaneY);
	_rb_define_method(rb_cRaycastPlayer,"plane",RaycastPlayerGetPlane);
	_rb_define_method(rb_cRaycastPlayer,"==",RaycastPlayerEquals);

    // Save and load methods
    _rb_define_method(rb_cRaycastPlayer,"marshal_load",RaycastPlayerMarshalLoad);
}