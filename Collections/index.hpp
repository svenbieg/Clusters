//===========
// index.hpp
//===========

// Implementation of a sorted list.
// Items can be inserted, removed and looked-up in constant low time.

// Copyright 2026, Sven Bieg (svenbieg@outlook.de)
// https://github.com/svenbieg/Clusters/wiki/Index

#pragma once


//=======
// Using
//=======

#include "cluster.hpp"


//===========
// Namespace
//===========

namespace Collections {


//===============
// Find-Function
//===============

enum class find_func
{
above,
above_or_equal,
any,
below,
below_or_equal,
equal
};


//======================
// Forward-Declarations
//======================

template <class _item_t, typename _size_t, uint16_t _group_size> class index;
template <class _item_t, typename _size_t, uint16_t _group_size> class index_group;
template <class _item_t, typename _size_t, uint16_t _group_size> class index_item_group;
template <class _item_t, typename _size_t, uint16_t _group_size> class index_parent_group;
template <class _traits_t, bool _is_const> class index_iterator;
template <class _traits_t, bool _is_const> class shared_index_iterator;

template <class _item_t, typename _size_t, uint16_t _group_size>
struct index_traits
{
using item_t=_item_t;
using group_t=index_group<_item_t, _size_t, _group_size>;
using item_group_t=index_item_group<_item_t, _size_t, _group_size>;
using parent_group_t=index_parent_group<_item_t, _size_t, _group_size>;
using cluster_t=index<_item_t, _size_t, _group_size>;
using iterator_t=index_iterator<index_traits, false>;
using const_iterator_t=index_iterator<index_traits, true>;
using shared_iterator_t=shared_index_iterator<index_traits, false>;
using shared_const_iterator_t=shared_index_iterator<index_traits, true>;
using size_t=_size_t;
static const uint16_t group_size=_group_size;
};


//=======
// Group
//=======

template <class _item_t, typename _size_t, uint16_t _group_size>
class index_group: public cluster_group<index_traits<_item_t, _size_t, _group_size>>
{
public:
	// Access
	virtual uint16_t find(_item_t const& item, bool* exists, find_func func)const noexcept=0;
	virtual _item_t const* get(_item_t const& item)const noexcept=0;
	virtual _item_t* get(_item_t&& item, bool* created, bool again)=0;
	virtual _item_t const& get_first()const noexcept=0;
	virtual _item_t const& get_last()const noexcept=0;
	virtual bool index_of(_item_t const& item, _size_t* pos_ptr)const noexcept=0;

	// Modification
	virtual bool remove(_item_t const& item, _item_t* item_ptr)noexcept=0;
};


//============
// Item-Group
//============

template <class _item_t, typename _size_t, uint16_t _group_size>
class index_item_group: public cluster_item_group<index_traits<_item_t, _size_t, _group_size>>
{
public:
	// Using
	using _traits_t=index_traits<_item_t, _size_t, _group_size>;
	using _base_t=cluster_item_group<_traits_t>;
	using _group_t=typename _traits_t::group_t;
	using _item_group_t=typename _traits_t::item_group_t;

	// Con-/Destructors
	using _base_t::_base_t;

	// Access
	uint16_t find(_item_t const& item, bool* exists_ptr, find_func func)const noexcept override
		{
		bool exists=false;
		uint16_t pos=get_item_pos(item, &exists);
		if(exists)
			{
			*exists_ptr=true;
			switch(func)
				{
				case find_func::above:
					{
					if(pos+1>=_base_t::m_item_count)
						return _group_size;
					return pos+1;
					}
				case find_func::below:
					{
					if(pos==0)
						return _group_size;
					return pos-1;
					}
				default:
					{
					break;
					}
				}
			return pos;
			}
		switch(func)
			{
			case find_func::above:
			case find_func::above_or_equal:
				{
				if(pos==_base_t::m_item_count)
					return _group_size;
				return pos;
				}
			case find_func::any:
				{
				if(pos>0)
					return pos-1;
				break;
				}
			case find_func::below:
			case find_func::below_or_equal:
				{
				if(pos==0)
					return _group_size;
				return pos-1;
				}
			case find_func::equal:
				{
				return _group_size;
				}
			}
		return pos;
		}
	_item_t const* get(_item_t const& item)const noexcept override
		{
		bool exists=false;
		uint16_t pos=get_item_pos(item, &exists);
		if(!exists)
			return nullptr;
		return &_base_t::get_at(pos);
		}
	_item_t* get(_item_t&& item, bool* created, bool again)override
		{
		bool exists=false;
		uint16_t pos=get_item_pos(item, &exists);
		if(exists)
			return &_base_t::get_at(pos);
		_item_t* inserted=_base_t::insert_item(pos, std::forward<_item_t>(item));
		if(inserted)
			{
			*created=true;
			return inserted;
			}
		return nullptr;
		}
	inline _item_t const& get_first()const noexcept override { return _base_t::get_first_item(); }
	inline _item_t const& get_last()const noexcept override { return _base_t::get_last_item(); }
	bool index_of(_item_t const& item, _size_t* pos_ptr)const noexcept override
		{
		bool exists=false;
		uint16_t pos=get_item_pos(item, &exists);
		if(!exists)
			return false;
		if(pos_ptr)
			*pos_ptr=pos;
		return true;
		}

	// Modification
	bool remove(_item_t const& item, _item_t* item_ptr)noexcept override
		{
		bool exists=false;
		uint16_t pos=get_item_pos(item, &exists);
		if(!exists)
			return false;
		_base_t::remove_at(pos, item_ptr);
		return true;
		}

private:
	// Access
	uint16_t get_item_pos(_item_t const& item, bool* exists)const noexcept
		{
		uint16_t item_count=_base_t::m_item_count;
		if(item_count==0)
			return 0;
		uint16_t start=0;
		uint16_t end=item_count;
		while(start<end)
			{
			uint16_t pos=(uint16_t)(start+(end-start)/2);
			_item_t const& cmp=_base_t::get_at(pos);
			if(cmp>item)
				{
				end=pos;
				continue;
				}
			if(cmp<item)
				{
				start=(uint16_t)(pos+1);
				continue;
				}
			*exists=true;
			return pos;
			}
		return start;
		}
};


//==============
// Parent-Group
//==============

template <class _item_t, typename _size_t, uint16_t _group_size>
class index_parent_group: public cluster_parent_group<index_traits<_item_t, _size_t, _group_size>>
{
public:
	// Using
	using _traits_t=index_traits<_item_t, _size_t, _group_size>;
	using _base_t=cluster_parent_group<_traits_t>;
	using _group_t=typename _traits_t::group_t;
	using _item_group_t=typename _traits_t::item_group_t;
	using _parent_group_t=typename _traits_t::parent_group_t;

	// Con-Destructors
	index_parent_group(uint16_t level=1)noexcept: _base_t(level), m_first(nullptr), m_last(nullptr) {}
	index_parent_group(_parent_group_t const& group)noexcept: _base_t(group)
		{
		uint16_t last=(uint16_t)(_base_t::m_child_count-1);
		m_first=&_base_t::m_children[0]->get_first();
		m_last=&_base_t::m_children[last]->get_last();
		}

	// Access
	uint16_t find(_item_t const& item, bool* exists_ptr, find_func func)const noexcept override
		{
		uint16_t pos=0;
		uint16_t count=get_item_pos(item, &pos, false);
		if(count==2)
			{
			switch(func)
				{
				case find_func::above:
				case find_func::above_or_equal:
					return pos+1;
				case find_func::equal:
					return _group_size;
				default:
					break;
				}
			return pos;
			}
		switch(func)
			{
			case find_func::above:
				{
				auto group=_base_t::get_child(pos);
				_item_t const& last=group->get_last();
				if(last==item)
					{
					if(pos+1>=_base_t::m_child_count)
						return _group_size;
					return pos+1;
					}
				break;
				}
			case find_func::below:
				{
				auto group=_base_t::get_child(pos);
				_item_t const& first=group->get_first();
				if(first==item)
					{
					if(pos==0)
						return _group_size;
					return pos-1;
					}
				break;
				}
			default:
				break;
			}
		return pos;
		}
	_item_t const* get(_item_t const& item)const noexcept override
		{
		uint16_t pos=0;
		uint16_t count=get_item_pos(item, &pos, true);
		for(uint16_t u=0; u<count; u++)
			{
			auto got=_base_t::m_children[pos+u]->get(item);
			if(got)
				return got;
			}
		return nullptr;
		}
	_item_t* get(_item_t&& item, bool* created_ptr, bool again)override
		{
		bool created=false;
		_item_t* got=get_internal(std::forward<_item_t>(item), &created, again);
		if(created)
			{
			_base_t::m_item_count++;
			update_bounds();
			}
		if(created_ptr)
			*created_ptr=created;
		return got;
		}
	inline _item_t const& get_first()const noexcept override { return *m_first; }
	inline _item_t const& get_last()const noexcept override { return *m_last; }
	bool index_of(_item_t const& item, _size_t* pos_ptr)const noexcept override
		{
		uint16_t group_pos=0;
		uint16_t count=get_item_pos(item, &group_pos, true);
		if(count!=1)
			return false;
		_size_t pos=0;
		if(!_base_t::m_children[group_pos]->index_of(item, &pos))
			return false;
		for(uint16_t u=0; u<group_pos; u++)
			pos+=_base_t::m_children[u]->get_item_count();
		if(pos_ptr)
			*pos_ptr=pos;
		return true;
		}

	// Modification
	_size_t insert_groups(uint16_t position, _group_t* const* groups, uint16_t count)noexcept override
		{
		_size_t item_count=_base_t::insert_groups(position, groups, count);
		update_bounds();
		return item_count;
		}
	bool remove(_item_t const& item, _item_t* item_ptr)noexcept override
		{
		uint16_t pos=0;
		uint16_t count=get_item_pos(item, &pos, true);
		if(count!=1)
			return false;
		if(!_base_t::m_children[pos]->remove(item, item_ptr))
			return false;
		_base_t::m_item_count--;
		_base_t::combine_children(pos);
		update_bounds();
		return true;
		}
	bool remove_at(_size_t position, _item_t* item_ptr)override
		{
		bool removed=_base_t::remove_at(position, item_ptr);
		if(removed)
			update_bounds();
		return removed;
		}
	void remove_groups(uint16_t position, uint16_t count, _size_t item_count)noexcept override
		{
		_base_t::remove_groups(position, count, item_count);
		update_bounds();
		}
	void set_child(_group_t* child)noexcept override
		{
		_base_t::set_child(child);
		m_first=&_base_t::m_children[0]->get_first();
		m_last=&_base_t::m_children[0]->get_last();
		}

private:
	// Access
	uint16_t get_item_pos(_item_t const& item, uint16_t* group, bool must_exist)const noexcept
		{
		uint16_t child_count=_base_t::m_child_count;
		uint16_t start=0;
		uint16_t end=child_count;
		while(start<end)
			{
			uint16_t pos=(uint16_t)(start+(end-start)/2);
			auto child=_base_t::m_children[pos];
			_item_t const& first=child->get_first();
			_item_t const& last=child->get_last();
			if(first>item)
				{
				end=pos;
				continue;
				}
			if(last<item)
				{
				start=(uint16_t)(pos+1);
				continue;
				}
			*group=pos;
			return 1;
			}
		if(must_exist)
			return 0;
		if(start>=child_count)
			start=(uint16_t)(child_count-1);
		*group=start;
		if(start>0)
			{
			auto child=_base_t::get_child(start);
			_item_t const& first=child->get_first();
			if(first>item)
				{
				*group=(uint16_t)(start-1);
				return 2;
				}
			}
		if(start+1<child_count)
			{
			auto child=_base_t::get_child(start);
			_item_t const& last=child->get_last();
			if(last<item)
				return 2;
			}
		return 1;
		}

	// Modification
	_item_t* get_internal(_item_t&& item, bool* created_ptr, bool again)
		{
		uint16_t pos=0;
		uint16_t count=get_item_pos(item, &pos, false);
		if(!again)
			{
			for(uint16_t u=0; u<count; u++)
				{
				_item_t* got=_base_t::m_children[pos+u]->get(std::forward<_item_t>(item), created_ptr, false);
				if(got)
					return got;
				}
			if(_base_t::shift_children(pos, count))
				{
				count=get_item_pos(item, &pos, false);
				for(uint16_t u=0; u<count; u++)
					{
					_item_t* got=_base_t::m_children[pos+u]->get(std::forward<_item_t>(item), created_ptr, false);
					if(got)
						return got;
					}
				}
			}
		if(!_base_t::split_child(pos))
			return nullptr;
		count=get_item_pos(item, &pos, false);
		for(uint16_t u=0; u<count; u++)
			{
			_item_t* got=_base_t::m_children[pos+u]->get(std::forward<_item_t>(item), created_ptr, false);
			if(got)
				return got;
			}
		return nullptr;
		}
	void update_bounds()noexcept
		{
		if(_base_t::m_child_count==0)
			{
			m_first=nullptr;
			m_last=nullptr;
			return;
			}
		m_first=&_base_t::m_children[0]->get_first();
		m_last=&_base_t::m_children[(uint16_t)(_base_t::m_child_count-1)]->get_last();
		}
	
	// Common
	_item_t const* m_first;
	_item_t const* m_last;
};


//=======
// Index
//=======

template <class _item_t, typename _size_t=uint32_t, uint16_t _group_size=10>
class index: public cluster<index_traits<_item_t, _size_t, _group_size>>
{
public:
	// Using
	using _traits_t=index_traits<_item_t, _size_t, _group_size>;
	using _base_t=cluster<_traits_t>;
	using _group_t=typename _traits_t::group_t;
	using _parent_group_t=typename _traits_t::parent_group_t;
	using iterator=typename _traits_t::iterator_t;
	using const_iterator=typename _traits_t::const_iterator_t;

	// Con-/Destructors
	index()noexcept: _base_t(nullptr) {}
	index(index const& index): _base_t(nullptr) { _base_t::copy_from(index); }
	index(index&& index)noexcept: _base_t(index.m_root) { index.m_root=nullptr; }

	// Access
	inline _item_t& operator[](_size_t Position) { return _base_t::get_at(Position); }
	inline _item_t const& operator[](_size_t Position)const { return _base_t::get_at(Position); }
	inline const_iterator cfind(_item_t const& item, find_func func=find_func::equal)const
		{
		const_iterator it(this);
		it.find(item, func);
		return it;
		}
	bool contains(_item_t const& item)const noexcept
		{
		auto root=_base_t::m_root;
		if(!root)
			return false;
		return root->get(item)!=nullptr;
		}
	inline iterator find(_item_t const& item, find_func func=find_func::equal)
		{
		iterator it(this);
		it.find(item, func);
		return it;
		}
	bool index_of(_item_t const& item, _size_t* pos_ptr)const noexcept
		{
		auto root=_base_t::m_root;
		if(!root)
			return false;
		return root->index_of(item, pos_ptr);
		}

	// Modification
	inline index& operator=(index const& from)
		{
		_base_t::copy_from(from);
		return *this;
		}
	inline index& operator=(index&& from)noexcept
		{
		_base_t::move_from(std::forward<index>(from));
		return *this;
		}
	template <class _item_param_t> bool add(_item_param_t const& item)
		{
		_item_t create(item);
		bool created=false;
		get_internal(std::forward<_item_t>(create), &created);
		return created;
		}
	bool remove(_item_t const& item, _item_t* item_ptr=nullptr)noexcept
		{
		auto root=_base_t::m_root;
		if(!root)
			return false;
		return root->remove(item, item_ptr);
		}
	template <class _item_param_t> bool set(_item_param_t const& item)
		{
		_item_t create(item);
		bool created=false;
		get_internal(std::forward<_item_t>(create), &created);
		return created;
		}

protected:
	// Con-/Destructors
	index(_group_t* root): _base_t(root) {}

private:
	// Common
	_item_t* get_internal(_item_t&& item, bool* created_ptr)
		{
		auto root=_base_t::create_root();
		_item_t* got=root->get(std::forward<_item_t>(item), created_ptr, false);
		if(got)
			return got;
		root=_base_t::lift_root();
		return root->get(std::forward<_item_t>(item), created_ptr, true);
		}
};


//==========
// Iterator
//==========

template <class _traits_t, bool _is_const>
class index_iterator: public cluster_iterator<_traits_t, _is_const>
{
public:
	// Using
	using _base_t=cluster_iterator<_traits_t, _is_const>;
	using _item_t=typename _traits_t::item_t;
	using _item_group_t=typename _traits_t::item_group_t;
	using _parent_group_t=typename _traits_t::parent_group_t;
	using _size_t=typename _traits_t::size_t;
	static const uint16_t _group_size=_traits_t::group_size;

	// Con-/Destructors
	using _base_t::_base_t;

	// Navigation
	bool find(_item_t const& item, find_func func=find_func::equal)
		{
		auto group=_base_t::m_cluster->get_root();
		if(!group)
			{
			_base_t::end();
			return false;
			}
		uint16_t level_count=(uint16_t)(group->get_level()+1);
		_base_t::set_level_count(level_count);
		auto it_ptr=&_base_t::m_its[0];
		_base_t::m_position=0;
		bool exists=false;
		while(group)
			{
			uint16_t group_pos=group->find(item, &exists, func);
			if(group_pos==_group_size)
				break;
			it_ptr->group=group;
			it_ptr->position=group_pos;
			it_ptr++;
			if(group->get_level()>0)
				{
				auto parent_group=(_parent_group_t*)group;
				group=parent_group->get_child(group_pos);
				for(uint16_t u=0; u<group_pos; u++)
					_base_t::m_position+=parent_group->get_child(u)->get_item_count();
				continue;
				}
			auto item_group=(_item_group_t*)group;
			_base_t::m_current=&item_group->get_at(group_pos);
			_base_t::m_position+=group_pos;
			return true;
			}
		_base_t::end();
		return false;
		}
};

}