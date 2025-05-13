//
//  ONoC-ID.hpp
//  psion-sa
//
//  Created by Alexandre on 19/03/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#ifndef ONoC_ID_hpp
#define ONoC_ID_hpp

#include <memory>

template<typename C, typename E, typename I>
struct Ref {
    using Container = C;
    using Element = E;
    using ID = I;
    
    Container* c = nullptr;
    ID id = {};

    Ref(Container& c, ID id) : c(&c), id(id) {};
    Ref(Container* c, ID id) : c(c), id(id) {};
    Ref(const Element* elm) { // TODO: find something better/cleaner?
        Ref r = static_cast<Ref<C, E, I>>(*const_cast<Element*>(elm));
        c = r.c;
        id = r.id;
    };
    
    Ref() = default; // Default base constructor
    Ref(const Ref&) = default; // Default copy constructor
    Ref(Ref&&) = default; // Default move constructor
    Ref& operator=(const Ref&) = default; // Default copy assignment
    Ref& operator=(Ref&&) = default; // Default move assignment
    ~Ref() = default; // Default destructor
    
    inline operator bool() const { return c; }
    inline operator ID() const { return id; }
    inline operator Element&() const { return ((*c)[id]); }
    inline Element* operator->() const { return &((*c)[id]); } // TODO try to return T&, not T*
    int arrayIndex() const { return id; }
};

template<typename C, typename E, typename I>
inline bool operator==(const Ref<C, E, I>& lhs, const Ref<C, E, I>& rhs) { return lhs.id == rhs.id; }
template<typename C, typename E, typename I>
inline bool operator!=(const Ref<C, E, I>& lhs, const Ref<C, E, I>& rhs) { return !(lhs == rhs); }
template<typename C, typename E, typename I>
inline bool operator< (const Ref<C, E, I>& lhs, const Ref<C, E, I>& rhs) { return lhs.id < rhs.id; }
template<typename C, typename E, typename I>
inline bool operator> (const Ref<C, E, I>& lhs, const Ref<C, E, I>& rhs) { return rhs < lhs; }
template<typename C, typename E, typename I>
inline bool operator<=(const Ref<C, E, I>& lhs, const Ref<C, E, I>& rhs) { return !(lhs > rhs); }
template<typename C, typename E, typename I>
inline bool operator>=(const Ref<C, E, I>& lhs, const Ref<C, E, I>& rhs) { return !(lhs < rhs); }

namespace std {
    template<typename C, typename E, typename I>
    struct hash<Ref<C, E, I>> {
        using argument_type = Ref<C, E, I>;
        using result_type = std::size_t;
        inline result_type operator()(const Ref<C, E, I>& r) const {
            return hash<I>()(r.id);
        }
    };
}

namespace ID {
    template<typename T>
    struct Base {
        int id = -1; // Just a default value that cannot be mistaken for an actual real id
        Base(int id) : id(id) {};
        
        inline operator int() const { return id; }
        int arrayIndex() const { return id; }
        
        Base() = default; // Default base constructor
        Base(const Base&) = default; // Default copy constructor
        Base(Base&&) = default; // Default move constructor
        Base& operator=(const Base&) = default; // Default copy assignment
        Base& operator=(Base&&) = default; // Default move assignment
        ~Base() = default; // Default destructor
    };
    
    template<typename T>
    inline bool operator==(const Base<T>& lhs, const Base<T>& rhs) { return lhs.id == rhs.id && lhs.id == rhs.id; }
    template<typename T>
    inline bool operator!=(const Base<T>& lhs, const Base<T>& rhs) { return !(lhs == rhs); }
    
    struct LaserSourceType {}; using LaserSource = Base<LaserSourceType>;
    struct PDNWaveguideType {}; using PDNWaveguide = Base<PDNWaveguideType>;
    struct RouterWaveguideType {}; using RouterWaveguide = Base<RouterWaveguideType>;
    struct MessageType {}; using Message = Base<MessageType>;
    struct ModulatorArrayType {}; using ModulatorArray = Base<ModulatorArrayType>;
    struct DemodulatorArrayType {}; using DemodulatorArray = Base<DemodulatorArrayType>;
    struct SplitterType {}; using Splitter = Base<SplitterType>;
    struct GRUType {}; using GRU = Base<GRUType>;    
}

namespace std {
    template<typename T>
    struct hash<ID::Base<T>> {
        using argument_type = ID::Base<T>;
        using result_type = std::size_t;
        inline result_type operator()(const argument_type& id) const {
            return hash<int>()(id.id);
        }
    };
}

#endif /* ONoC_ID_hpp */
