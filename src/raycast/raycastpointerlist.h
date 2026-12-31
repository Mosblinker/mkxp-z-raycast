/**
	Classes and methods related to processing and rendering a 3D raycasted 
	world.
	
	By Mosblinker
	
	Based off work by Lode
	https://lodev.org/cgtutor/raycasting.html
*/

#ifndef RAYCASTPOINTERLIST_H
#define RAYCASTPOINTERLIST_H
#pragma once
#include <vector>
#include <ruby.h>
#include "exception.h"

template <typename T>
class RaycastPointerList{
    using E = std::remove_pointer_t<T>;
    public:
        // Keep track of the proxy in ruby
        VALUE rubyProxy = Qnil;

        RaycastPointerList() {};

        RaycastPointerList(const std::vector<E*> &vec){
            items.reserve(vec.size());
            items.insert(items.begin(), vec.begin(), vec.end());
        };

        RaycastPointerList(const RaycastPointerList<E> &vec) : RaycastPointerList(vec.getVector()) {};

        ~RaycastPointerList(){
            items.clear();
        }

        E* get(size_t index) const{
            if (index < 0 || index >= items.size())
                throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,items.size());
            return items.at(index);
        };

        E* first() const{
            if (empty())
                return nullptr;
            return get(0);
        };

        E* last() const{
            if (empty())
                return nullptr;
            return get(items.size()-1);
        };

		virtual E* set(size_t index, E* value){
            E* old = get(index);
            items.at(index) = value;
            return old;
        };

		virtual void add(size_t index, E* value){
            if (index < 0 || index > items.size())
                throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,items.size());
            if (index == items.size())
                items.push_back(value);
            else
                items.insert(items.begin()+index, value);
        };

		virtual void add(E* value){
            add(items.size(),value);
        };

        void push_back(E* value){
            add(value);
        }

        void addAll(size_t index, const std::vector<E*> &vec){
            if (index < 0 || index > items.size())
                throw Exception(Exception::ArgumentError, "Index %d out of bounds for size %d",index,items.size());
            items.reserve(items.size()+vec.size());
            items.insert(items.begin()+index, vec.begin(), vec.end());
        }

		void addAll(const std::vector<E*> &vec){
            addAll(items.size(),vec);
        };

        void addAll(size_t index, const RaycastPointerList<E> &vec){
            addAll(index, vec.getVector());
        };

		void addAll(const RaycastPointerList<E> &vec){
            addAll(vec.getVector());
        };

		E* remove(size_t index){
            E* old = get(index);
            items.erase(items.begin()+index);
            return old;
        };

		bool remove(E* value){
            size_t index = indexOf(value);
            if (index >= 0 && index < items.size()){
                remove(index);
                return true;
            }
            return false;
        };

        E* pop(){
            if (empty())
                return nullptr;
            return remove(items.size()-1);
        };

		void clear(){
            items.clear();
        };
		
		size_t indexOf(E* value) const{
            for (size_t i = 0; i < items.size(); i++){
                if (areEquivalent(items.at(i),value))
                    return i;
            }
            return -1;
        };

		size_t lastIndexOf(E* value) const{
            for (size_t i = items.size()-1; i >= 0; i--){
                if (areEquivalent(items.at(i),value))
                    return i;
            }
            return -1;
        };

        bool contains(E* value) const{
            size_t index = indexOf(value);
            return index >= 0 && index < items.size();
        };

		void reserve(size_t size){
            items.reserve(size);
        };

		bool empty() const{
            return items.empty();
        };

		size_t size() const{
            return items.size();
        };

        std::vector<E*>& getVector(){
            return items;
        };

		const std::vector<E*>& getVector() const{
            return items;
        };

        bool operator==(const RaycastPointerList<E> &o) const{
            if (items.size() != o.items.size())
                return false;
            for (size_t i = 0; i < items.size(); i++){
                if (!areEquivalent(items.at(i),o.items.at(i)))
                    return false;
            }
            return true;
        };

        E* getRuby(long index) const{
            if (index >= items.size())
                return nullptr;
            if (index < 0)
                index = items.size()-1+index;
            return get(index);
        };

		E* setRuby(long index, E* value){
            if (index < 0)
                index = items.size()-1+index;
            if (index >= items.size())
                items.resize(index+1, nullptr);
            return set(index, value);
        };

        void addRuby(long index, E* value){
            if (index < 0)
                index = items.size()-1+index;
            if (index > items.size())
                items.resize(index, nullptr);
            add(index, value);
        };

		void addRuby(E* value){
            add(value);
        };

        void addAllRuby(long index, const std::vector<E*> &vec){
            if (index < 0)
                index = items.size()-1+index;
            if (index > items.size())
                items.resize(index, nullptr);
            addAll(index, vec);
        };

		void addAllRuby(const std::vector<E*> &vec){
            addAll(vec);
        };

        void addAllRuby(long index, const RaycastPointerList<E> &vec){
            addAllRuby(index, vec.getVector());
        };

		void addAllRuby(const RaycastPointerList<E> &vec){
            addAll(vec);
        };

        E* removeRuby(long index){
            if (index < 0 || index >= items.size())
                return nullptr;
            return remove(index);
        };

		E* removeRuby(E* value){
            return removeRuby(indexOf(value));
        };

        E* removeAllRuby(E* value){
            E* last = nullptr;
            for (size_t i = 0; i < items.size(); i++){
                if (areEquivalent(items.at(i), value)){
                    last = remove(i);
                }
            }
            return last;
        };

        void resize(size_t size){
            items.resize(size, nullptr);
        }

        auto begin() const{
            return items.begin();
        }

        auto end() const{
            return items.end();
        }
        
    protected:
        virtual bool areEquivalent(E* a, E* b) const{
            if (a == b)
                return true;
            if (!a || !b)
                return false;
            return *a == *b;
        };
    private:
        std::vector<E*> items;
};

#endif