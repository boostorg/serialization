/////////1/////////2/////////3/////////4/////////5/////////6/////////7/////////8
// test_aligned_pointer.cpp

// Copyright 2026 Enrique Fernandez.
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)

// should pass compilation and execution

// Objects of a type aligned beyond __STDCPP_DEFAULT_NEW_ALIGNMENT__ that are
// loaded through a pointer must be allocated with that alignment, as a C++17
// new-expression would, and be destroyable with a delete-expression.

#include <cstddef> // NULL
#include <cstdint> // std::uintptr_t
#include <cstdio> // remove
#include <fstream>
#include <memory>
#include <vector>

#include <boost/config.hpp>
#include <boost/static_assert.hpp>
#if defined(BOOST_NO_STDC_NAMESPACE)
namespace std{
    using ::remove;
}
#endif

#include <boost/serialization/nvp.hpp>
#include <boost/serialization/shared_ptr.hpp>

#include "test_tools.hpp"

#if defined(__cpp_aligned_new)

#if defined(BOOST_MSVC)
#pragma warning(disable : 4324) // structure padded due to alignas
#endif

struct alignas(64) Aligned {
    int m_value;
    explicit Aligned(int value = 0) : m_value(value) {}
    template<class Archive>
    void serialize(Archive & ar, const unsigned int /* file_version */){
        ar & BOOST_SERIALIZATION_NVP(m_value);
    }
};

template<class T>
bool is_aligned(const T * t){
    return reinterpret_cast<std::uintptr_t>(t) % alignof(T) == 0;
}

// Enough objects that a 64 byte aligned result can't happen by chance with
// an allocator that only guarantees the default alignment.
const int object_count = 100;

int test_raw_pointers(){
    const char * testfile = boost::archive::tmpnam(NULL);
    BOOST_REQUIRE(NULL != testfile);

    std::vector<Aligned *> saved;
    for(int i = 0; i < object_count; ++i){
        saved.push_back(new Aligned(i));
    }
    {
        test_ostream os(testfile, TEST_STREAM_FLAGS);
        test_oarchive oa(os, TEST_ARCHIVE_FLAGS);
        for(int i = 0; i < object_count; ++i){
            oa << boost::serialization::make_nvp("a", saved[i]);
        }
    }
    std::vector<Aligned *> loaded(object_count, static_cast<Aligned *>(NULL));
    {
        test_istream is(testfile, TEST_STREAM_FLAGS);
        test_iarchive ia(is, TEST_ARCHIVE_FLAGS);
        for(int i = 0; i < object_count; ++i){
            ia >> boost::serialization::make_nvp("a", loaded[i]);
        }
    }
    std::remove(testfile);

    int misaligned = 0;
    for(int i = 0; i < object_count; ++i){
        BOOST_REQUIRE(NULL != loaded[i]);
        if(! is_aligned(loaded[i])){
            ++misaligned;
        }
        BOOST_CHECK_EQUAL(i, loaded[i]->m_value);
        // a delete-expression calls the aligned operator delete
        delete loaded[i];
        delete saved[i];
    }
    BOOST_CHECK_EQUAL(0, misaligned);
    return misaligned == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

int test_shared_pointers(){
    const char * testfile = boost::archive::tmpnam(NULL);
    BOOST_REQUIRE(NULL != testfile);

    std::vector<std::shared_ptr<Aligned> > saved;
    for(int i = 0; i < object_count; ++i){
        saved.push_back(std::make_shared<Aligned>(i));
    }
    {
        test_ostream os(testfile, TEST_STREAM_FLAGS);
        test_oarchive oa(os, TEST_ARCHIVE_FLAGS);
        for(int i = 0; i < object_count; ++i){
            oa << boost::serialization::make_nvp("a", saved[i]);
        }
    }
    std::vector<std::shared_ptr<Aligned> > loaded(object_count);
    {
        test_istream is(testfile, TEST_STREAM_FLAGS);
        test_iarchive ia(is, TEST_ARCHIVE_FLAGS);
        for(int i = 0; i < object_count; ++i){
            ia >> boost::serialization::make_nvp("a", loaded[i]);
        }
    }
    std::remove(testfile);

    int misaligned = 0;
    for(int i = 0; i < object_count; ++i){
        BOOST_REQUIRE(loaded[i]);
        if(! is_aligned(loaded[i].get())){
            ++misaligned;
        }
        BOOST_CHECK_EQUAL(i, loaded[i]->m_value);
    }
    BOOST_CHECK_EQUAL(0, misaligned);
    return misaligned == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

int test_main( int /* argc */, char* /* argv */[] ){
    BOOST_STATIC_ASSERT(alignof(Aligned) > __STDCPP_DEFAULT_NEW_ALIGNMENT__);
    if(EXIT_SUCCESS != test_raw_pointers()){
        return EXIT_FAILURE;
    }
    if(EXIT_SUCCESS != test_shared_pointers()){
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

#else

int test_main( int /* argc */, char* /* argv */[] ){
    // aligned allocation needs C++17
    return EXIT_SUCCESS;
}

#endif

// EOF
