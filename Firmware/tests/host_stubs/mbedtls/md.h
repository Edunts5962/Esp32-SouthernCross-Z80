#pragma once
#include <cstdint>
#include <cstddef>
#define MBEDTLS_MD_SHA256 1
struct mbedtls_md_info_t{};
inline const mbedtls_md_info_t* mbedtls_md_info_from_type(int){static mbedtls_md_info_t x;return &x;}
inline int mbedtls_md(const mbedtls_md_info_t*,const unsigned char*,size_t,unsigned char*){return -1;}
