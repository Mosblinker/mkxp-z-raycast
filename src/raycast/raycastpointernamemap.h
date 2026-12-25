/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTPOINTERNAMEMAP_H
#define RAYCASTPOINTERNAMEMAP_H
#pragma once
#include <string>
#include <unordered_map>
#include <ruby.h>
#include "exception.h"

template <typename T>
class RaycastPointerNameMap{
    using E = std::remove_pointer_t<T>;
    public:
		// Keep track of the proxy in ruby
        VALUE rubyProxy = Qnil;

		RaycastPointerNameMap() {};
		
		RaycastPointerNameMap(const std::unordererd_map<std::string, E*> &map) {
			putAll(map);
		};

		RaycastPointerNameMap(const RaycastPointerNameMap<E> &map) : RaycastPointerNameMap(map.getMap()) {};

		~RaycastPointerNameMap(){
			map.clear();
		}

		E* get(const std::string &key) const{
			if (constainsKey(key))
				return map.at(key);
			return nullptr;
		}

		E* put(const std::string &key, E* value){
			if (containsKey(key)){
				E* old = map.at(key);
				map.at(key) = value;
				return old;
			} else {
				map.emplace(key,value);
				return nullptr;
			}
		}

		void putAll(const std::unordererd_map<std::string, E*> &map){
			this->map.reserve(this->map.size()+map.size());
			for (auto it = map.begin(); it != map.end(); ++it){
				this->map.emplace(std::string(it->first),it->second);
			}
		}

		bool constainsKey(const std::string &key) const{
			return map.count(key) == 1;
		}

		bool containsValue(E* value) const{
			for (auto it = map.begin(); it != map.end(); ++it){
				if (areEquivalent(it->second, value))
					return true;
			}
			return false;
		}

		E* remove(const std::string &key){
			if (containsKey(key)){
				E* old = map.at(key);
				map.erase(key);
				return old;
			}
			return nullptr;
		}

		void reserve(size_t size){
			map.reserve(size);
		}

		void clear(){
			map.clear();
		}

		size_t size() const{
			return map.size();
		}

		bool empty() const{
			return map.empty();
		}

		std::string* getKey(E* value) const{
			for (auto it = map.begin(); it != map.end(); ++it){
				if (areEquivalent(it->second, value))
					return &it->first;
			}
			return nullptr;
		}

		std::unordererd_map<std::string, E*> getMap(){
			return map;
		}

		const std::unordererd_map<std::string, E*> getMap() const{
			return map;
		}

		bool operator==(const RaycastPointerNameMap<E> &o) const{
            if (map.size() != o.map.size())
                return false;
            for (auto it = map.begin(); it != map.end(); ++it){
                if (o.map.count(it->first) == 0 || !areEquivalent(it->second,o.map.at(it->first)))
                    return false;
            }
            return true;
        };

	protected:
        virtual bool areEquivalent(E* a, E* b) const{
            if (a == b)
                return true;
            if (!a || !b)
                return false;
            return *a == *b;
        };
	private:
		std::unordererd_map<std::string, E*> map;
};

#endif