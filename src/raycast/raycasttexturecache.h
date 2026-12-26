/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTTEXTURECACHE_H
#define RAYCASTTEXTURECACHE_H
#pragma once
#include "raycastpointerlist.h"
#include "bitmap.h"
#include <ruby.h>
#include <vector>
#include "etc.h"
#include <unordered_map>

struct RaycastTextureCacheKey{
	// Fixed point h, s, l. These are expected to be in the style XXX.XXXXXX
	int h;
	int s;
	int l;
	bool invert;
	RaycastTextureCacheKey(int h = 0, int s = 100000000, int l = 0, bool invert = false) : h(h),s(s),l(l),invert(invert) {}
	bool isNormal() const;
	bool getNoShift() const;
	bool operator==(const RaycastTextureCacheKey &other) const;
};

struct RaycastTextureCacheKeyHash{
	std::size_t operator()(const RaycastTextureCacheKey& s) const noexcept;
};

struct RaycastCachedTexture{
	Bitmap* bitmap = nullptr;
	VALUE rubySelf = Qnil;
	Color color;
	std::vector<Uint32> pixels;
	int width = 0;
	int height = 0;
	std::unordered_map<RaycastTextureCacheKey, std::vector<Uint32>, RaycastTextureCacheKeyHash> pixelCache;
	
	// Do not use unless needing to temporarilly create a texture
	RaycastCachedTexture(){};
	RaycastCachedTexture(Bitmap* bmp, VALUE ruby = Qnil);
	RaycastCachedTexture(const Color &c, VALUE ruby = Qnil);
	
	bool isBitmap() const;
	bool isColor() const;

	const std::vector<Uint32>& getPixels() const;
	const std::vector<Uint32>& getPixels(double h, double s = 100.0, double l = 0.0, bool invert = false);
	const std::vector<Uint32>& getPixels(const ShiftHSL &hsl, bool invert = false);
	Uint32 getPixel(int x, int y) const;
	Uint32 getPixel(int x, int y, double h, double s = 100.0, double l = 0.0, bool invert = false);
	Uint32 getPixel(int x, int y, const ShiftHSL &hsl, bool invert = false);

	bool operator==(const RaycastCachedTexture& o) const;
};

class RaycastTextureCache{
	public:
		// Keep track of this object in Ruby.
		VALUE rubyProxy;
		RaycastTextureCache();
		~RaycastTextureCache();

		RaycastCachedTexture* get(size_t index) const;
		RaycastCachedTexture* first() const;
		RaycastCachedTexture* last() const;

		RaycastCachedTexture* set(size_t index, RaycastCachedTexture *texture);

		void add(size_t index, RaycastCachedTexture *texture);
		void add(RaycastCachedTexture *texture);

		void addAll(size_t index, const std::vector<RaycastCachedTexture*> &vector);
		void addAll(size_t index, const RaycastPointerList<RaycastCachedTexture> &vector);
		void addAll(size_t index, const RaycastTextureCache &vector);

		void addAll(const std::vector<RaycastCachedTexture*> &vector);
		void addAll(const RaycastPointerList<RaycastCachedTexture> &vector);
		void addAll(const RaycastTextureCache &vector);

		RaycastCachedTexture* remove(size_t index);
		bool remove(RaycastCachedTexture *texture);
		RaycastCachedTexture* pop();

		void clear();
		
		size_t size() const;
		bool empty() const;

		size_t indexOf(RaycastCachedTexture *texture) const;
		size_t indexOf(Bitmap* bmp) const;
		size_t indexOf(const Color &color) const;

		size_t lastIndexOf(RaycastCachedTexture *texture) const;
		size_t lastIndexOf(Bitmap* bmp) const;
		size_t lastIndexOf(const Color &color) const;

		bool contains(RaycastCachedTexture *texture) const;
		bool contains(Bitmap* bmp) const;
		bool contains(const Color &color) const;

		void reserve(size_t size);

		RaycastCachedTexture* getRuby(size_t index) const;
		RaycastCachedTexture* setRuby(size_t index, RaycastCachedTexture* value);
		void addRuby(size_t index, RaycastCachedTexture* value);
		void addRuby(RaycastCachedTexture* value);
		void addAllRuby(size_t index, const std::vector<RaycastCachedTexture*> &vec);
		void addAllRuby(const std::vector<RaycastCachedTexture*> &vec);
		void addAllRuby(size_t index, const RaycastPointerList<RaycastCachedTexture> &vec);
		void addAllRuby(const RaycastPointerList<RaycastCachedTexture> &vec);
		void addAllRuby(size_t index, const RaycastTextureCache &vec);
		void addAllRuby(const RaycastTextureCache &vec);
		RaycastCachedTexture* removeRuby(size_t index);
		RaycastCachedTexture* removeRuby(RaycastCachedTexture* value);
		RaycastCachedTexture* removeAllRuby(RaycastCachedTexture* value);

		int getWidth(size_t index) const;
		int getHeight(size_t index) const;
		bool isColor(size_t index) const;
		bool isBitmap(size_t index) const;

		const std::vector<Uint32>* getPixels(size_t index, double h = 0.0, double s = 100.0, double l = 0.0, bool invert = false);
		const std::vector<Uint32>* getPixels(size_t index, const ShiftHSL &hsl, bool invert = false);
		Uint32 getPixel(size_t index, int x, int y, double h = 0.0, double s = 100.0, double l = 0.0, bool invert = false);
		Uint32 getPixel(size_t index, int x, int y, const ShiftHSL &hsl, bool invert = false);

	private:
		struct CacheTexture{
			RaycastCachedTexture texture;
			std::unordered_map<RaycastTextureCacheKey, std::vector<Uint32>, RaycastTextureCacheKeyHash> pixelCache;

			bool operator==(const CacheTexture &o) const{
				return texture == o.texture;
			}
		};

		bool areEquivalent(CacheTexture* a, RaycastCachedTexture* b) const;
		bool areEquivalent(CacheTexture* a, Bitmap* b, const Color* c) const;

		RaycastPointerList<CacheTexture> textures;
		const std::vector<Uint32>* createTextureVersion(CacheTexture& texture, const RaycastTextureCacheKey &key);
		RaycastCachedTexture* getTexture(CacheTexture* texture) const;
		CacheTexture* getCacheTexture(RaycastCachedTexture* texture){
			if (!texture)
				return nullptr;
			CacheTexture* temp = new CacheTexture();
			temp->texture = *texture;
			temp->pixelCache.emplace(RaycastTextureCacheKey(), texture->pixels);
			return temp;
		}
};

#endif